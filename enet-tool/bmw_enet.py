#!/usr/bin/env python3
"""
BMW F-Serie über ENET-Kabel auslesen (HSFZ = BMW-Diagnose über Ethernet, Port 6801).
Nur Lese-Dienste: Steuergeräte finden, Fehlerspeicher lesen, Messwerte (DIDs) lesen und loggen.

Nur Python-Standardbibliothek, läuft unter Windows mit "py bmw_enet.py ...".

    py bmw_enet.py suchen                         Auto im Netz finden (VIN, IP)
    py bmw_enet.py steuergeraete                  welche Steuergeräte antworten
    py bmw_enet.py fehler --sg 12                 Fehlerspeicher DME (Hex-Codes)
    py bmw_enet.py lesen --sg 12 --did F190       einen oder mehrere DIDs lesen
    py bmw_enet.py loggen --sg 12 --liste dme.csv Messwerte laufend in CSV schreiben
    py bmw_enet.py did-scan --sg 12 --von 4000 --bis 4FFF   vorhandene DIDs suchen

SICHERHEIT: Das Programm sendet ausschliesslich diese UDS-Dienste:
    0x22 ReadDataByIdentifier, 0x19 ReadDTCInformation, 0x3E TesterPresent.
Schreiben, Löschen, Codieren oder Steuergeräte-Reset sind im Code gesperrt (siehe ERLAUBT).

Protokoll (nach scapy.contrib.automotive.bmw.hsfz und Quantex ELM327-HSFZ-Doku):
    Rahmen = Länge (4 Byte, big endian) + Steuerwort (2 Byte) + Nutzdaten
    Länge zählt die Nutzdaten nach dem Steuerwort (bei Diagnose: Quelle + Ziel + UDS)
    Steuerwort 0x0001 = Diagnose, 0x0002 = Quittung (Echo der Anfrage), 0x0011 = Fahrzeugkennung
    Tester-Adresse 0xF4, Gateway (ZGW) 0x10, DME 0x12
    Suche: UDP-Broadcast an Port 6811, Antwort enthält DIAGADR, MAC und VIN als Text
"""
import argparse
import csv
import datetime as dt
import re
import socket
import struct
import sys
import time

TCP_PORT = 6801
UDP_PORT = 6811
TESTER = 0xF4
CTRL_DIAG, CTRL_ACK, CTRL_IDENT = 0x0001, 0x0002, 0x0011
CTRL_FEHLER = {0x40: "falsche Tester-Adresse", 0x41: "falsches Steuerwort", 0x42: "falsches Format",
               0x43: "falsche Ziel-Adresse (Steuergerät nicht vorhanden)", 0x44: "Nachricht zu gross",
               0x45: "Diagnose-Anwendung nicht bereit", 0xFF: "Speicher voll"}

ERLAUBT = {0x22, 0x19, 0x3E}   # nur lesen – alles andere wird verweigert

# Bekannte Adressen (zur Anzeige). Nicht abschliessend – "steuergeraete" zeigt, was wirklich antwortet.
SG_NAMEN = {0x10: "ZGW (Gateway)", 0x12: "DME (Motor)", 0x18: "EGS (Getriebe)", 0x19: "VTG (ATC350)", 0x29: "DSC", 0x40: "FEM/BDC",
            0x60: "KOMBI", 0x63: "Head Unit", 0x01: "ACSM (Airbag)", 0x30: "EPS (Lenkung)"}

NRC = {0x10: "allgemein abgelehnt", 0x11: "Dienst nicht unterstützt", 0x12: "Unterfunktion nicht unterstützt",
       0x13: "falsche Länge", 0x14: "Antwort zu lang", 0x22: "Bedingungen nicht erfüllt", 0x31: "DID nicht vorhanden",
       0x33: "Sicherheitszugang nötig", 0x7E: "nicht in dieser Sitzung", 0x7F: "Dienst nicht in dieser Sitzung"}


class UdsFehler(Exception):
    pass


# ----------------------------------------------------------------------------- Netzwerk
def lokale_adressen():
    try:
        return [a for a in socket.gethostbyname_ex(socket.gethostname())[2] if not a.startswith("127.")]
    except OSError:
        return []


def suchen(timeout=3.0, lokal=None):
    """UDP-Broadcast an Port 6811, gibt Liste von (ip, text) zurück."""
    anfrage = struct.pack(">IH", 0, CTRL_IDENT)
    quellen = [lokal] if lokal else ([a for a in lokale_adressen() if a.startswith("169.254.")] or [""])
    gefunden = {}
    for q in quellen:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        try:
            s.bind((q, 0))
        except OSError:
            s.bind(("", 0))
        s.settimeout(0.3)
        for ziel in ("255.255.255.255", "169.254.255.255"):
            try:
                s.sendto(anfrage, (ziel, UDP_PORT))
            except OSError:
                pass
        ende = time.time() + timeout
        while time.time() < ende:
            try:
                data, (ip, _) = s.recvfrom(1024)
            except socket.timeout:
                continue
            except OSError:
                break
            if len(data) >= 6 and data != anfrage:
                gefunden[ip] = data[6:].decode("ascii", "replace")
        s.close()
    return list(gefunden.items())


def kennung_lesbar(text):
    vin = re.search(r"BMWVIN([A-Z0-9]{17})", text)
    adr = re.search(r"DIAGADR([0-9A-Fa-f]+?)(?=BMW|$)", text)
    mac = re.search(r"BMWMAC([0-9A-Fa-f]{12})", text)
    return {"VIN": vin.group(1) if vin else "?", "DIAGADR": adr.group(1) if adr else "?",
            "MAC": mac.group(1) if mac else "?"}


class Hsfz:
    def __init__(self, ip, timeout=2.0):
        self.ip = ip
        self.timeout = timeout
        self.s = socket.create_connection((ip, TCP_PORT), timeout=timeout)
        self.s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)

    def close(self):
        self.s.close()

    def _lies(self, n):
        buf = b""
        while len(buf) < n:
            teil = self.s.recv(n - len(buf))
            if not teil:
                raise ConnectionError("Verbindung vom Auto getrennt")
            buf += teil
        return buf

    def _rahmen(self):
        laenge, ctrl = struct.unpack(">IH", self._lies(6))
        return ctrl, self._lies(laenge)

    def anfrage(self, sg, uds, timeout=None):
        if not uds or uds[0] not in ERLAUBT:
            raise PermissionError(f"Dienst 0x{uds[0]:02X} ist gesperrt – dieses Programm liest nur.")
        nutz = bytes([TESTER, sg]) + bytes(uds)
        self.s.sendall(struct.pack(">IH", len(nutz), CTRL_DIAG) + nutz)
        ende = time.time() + (timeout or self.timeout)
        while True:
            rest = ende - time.time()
            if rest <= 0:
                raise TimeoutError(f"keine Antwort von 0x{sg:02X}")
            self.s.settimeout(rest)
            try:
                ctrl, data = self._rahmen()
            except socket.timeout:
                raise TimeoutError(f"keine Antwort von 0x{sg:02X}")
            if ctrl == CTRL_ACK:
                continue                       # Quittung des Gateways (Echo der Anfrage)
            if ctrl in CTRL_FEHLER:
                raise UdsFehler(f"Gateway meldet: {CTRL_FEHLER[ctrl]}")
            if ctrl != CTRL_DIAG or len(data) < 3:
                continue
            quelle, ziel, antwort = data[0], data[1], data[2:]
            if quelle != sg or ziel != TESTER:
                continue                       # Echo oder Nachricht eines anderen Steuergeräts
            if antwort[0] == 0x7F and len(antwort) >= 3 and antwort[1] == uds[0]:
                if antwort[2] == 0x78:         # "Antwort folgt" – länger warten, aber höchstens 3 x
                    wartet = getattr(self, "_wartet", 0) + 1
                    self._wartet = wartet
                    if wartet > 3:
                        self._wartet = 0
                        raise UdsFehler("0x78 Antwort folgt – zu oft, übersprungen")
                    ende = time.time() + 2.0
                    continue
                self._wartet = 0
                raise UdsFehler(f"0x{antwort[2]:02X} {NRC.get(antwort[2], 'abgelehnt')}")
            if antwort[0] == uds[0] + 0x40:
                self._wartet = 0
                return antwort
            continue


# ----------------------------------------------------------------------------- UDS-Helfer
def lies_did(c, sg, did):
    r = c.anfrage(sg, [0x22, did >> 8, did & 0xFF])
    if len(r) < 3 or (r[1] << 8 | r[2]) != did:
        raise UdsFehler("unerwartete Antwort")
    return r[3:]


def text_oder_hex(b):
    if b and all(32 <= x < 127 for x in b):
        return f'"{b.decode()}"'
    return b.hex(" ").upper()


def hexzahl(s):
    return int(s, 16)


def ip_finden(args):
    if args.ip:
        return args.ip
    print("Suche Auto im Netz ...")
    treffer = suchen(lokal=args.lokal)
    if not treffer:
        sys.exit("Kein Auto gefunden. Zündung an? ENET-Kabel steckt? Siehe README (IP-Adresse, Firewall).")
    ip, text = treffer[0]
    k = kennung_lesbar(text)
    print(f"Gefunden: {ip}  VIN {k['VIN']}")
    return ip


# ----------------------------------------------------------------------------- Befehle
def cmd_suchen(args):
    print("Lokale Adressen dieses PCs:", ", ".join(lokale_adressen()) or "keine")
    treffer = suchen(lokal=args.lokal)
    if not treffer:
        print("Kein Auto gefunden. Zündung an? ENET-Kabel steckt? Siehe README.")
        return 1
    for ip, text in treffer:
        k = kennung_lesbar(text)
        print(f"Auto gefunden: IP {ip}   VIN {k['VIN']}   Gateway-Adresse {k['DIAGADR']}   MAC {k['MAC']}")
        print(f"   Rohtext: {text.strip()}")
    return 0


def cmd_steuergeraete(args):
    c = Hsfz(ip_finden(args), timeout=0.25)
    print("Frage alle Adressen 0x00–0xFF mit TesterPresent ab (nur lesen) ...")
    gefunden = []
    for sg in range(0x100):
        if sg == TESTER:
            continue
        try:
            c.anfrage(sg, [0x3E, 0x00])
        except (TimeoutError, UdsFehler):
            continue
        except ConnectionError:
            c.close()
            c = Hsfz(c.ip, timeout=0.25)
            continue
        name = SG_NAMEN.get(sg, "")
        # Kennungen zur Bestimmung des Steuergeräts (genormte UDS-DIDs, nur lesen): F190 VIN,
        # F187 Teilenummer, F197 Systemname. Nicht jedes Steuergerät kennt alle.
        info = {}
        for did in (0xF190, 0xF187, 0xF197):
            try:
                info[did] = text_oder_hex(lies_did(c, sg, did))
            except Exception:
                info[did] = "-"
        print(f"  0x{sg:02X}  {name:<16} F190: {info[0xF190]}  F187: {info[0xF187]}  F197: {info[0xF197]}")
        gefunden.append((sg, name, info))
    c.close()
    print(f"{len(gefunden)} Steuergeräte antworten.")
    if args.ausgabe:
        with open(args.ausgabe, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(["adresse", "name", "F190", "F187", "F197"])
            for sg, name, info in gefunden:
                w.writerow([f"{sg:02X}", name, info[0xF190], info[0xF187], info[0xF197]])
        print(f"gespeichert in {args.ausgabe}")


def cmd_fehler(args):
    """Fehlerspeicher lesen (UDS 0x19 02 = ReportDTCByStatusMask). Nur lesen – Löschen ist gesperrt."""
    ip = ip_finden(args)
    c = verbinden(ip, timeout=3.0)
    zeilen = []
    def aus(t):
        print(t)
        zeilen.append(t)
    gesamt = 0
    for sg in args.sg:
        try:
            r = c.anfrage(sg, [0x19, 0x02, 0xFF])   # alle Status-Bits
        except (TimeoutError, UdsFehler) as e:
            aus(f"0x{sg:02X} {SG_NAMEN.get(sg, '')}: {e}")
            continue
        except (ConnectionError, OSError) as e:
            aus(f"0x{sg:02X} {SG_NAMEN.get(sg, '')}: Verbindung unterbrochen ({e}) – neu verbinden")
            c = verbinden(ip, timeout=3.0)
            continue
        eintraege = [r[i:i + 4] for i in range(3, len(r) - 3, 4)]
        if not getattr(args, "alle", False):
            # nur echte Einträge: Bit 0 aktiv, Bit 2 vorgemerkt, Bit 3 bestätigt. 0x40/0x50 = Test nicht abgeschlossen
            eintraege = [e for e in eintraege if e[3] & 0x0D]
        gesamt += len(eintraege)
        aus(f"0x{sg:02X} {SG_NAMEN.get(sg, '')}: {len(eintraege)} Einträge")
        for e in eintraege:
            code = (e[0] << 16) | (e[1] << 8) | e[2]
            aktiv = "aktiv" if e[3] & 0x01 else "gespeichert" if e[3] & 0x08 else "vorgemerkt" if e[3] & 0x04 else "kein Fehler"
            aus(f"   {code:06X}   Status 0x{e[3]:02X} ({aktiv})   – Klartext in ISTA")
    c.close()
    aus(f"Total {gesamt} Einträge in {len(args.sg)} Steuergeräten.")
    if getattr(args, "ausgabe", None):
        with open(args.ausgabe, "w", encoding="utf-8") as f:
            f.write(time.strftime("Fehlerspeicher %d.%m.%Y %H:%M\n") + "\n".join(zeilen) + "\n")
        print(f"gespeichert in {args.ausgabe}")


def cmd_lesen(args):
    c = Hsfz(ip_finden(args), timeout=3.0)
    for did in args.did:
        try:
            print(f"0x{args.sg[0]:02X} DID {did:04X}: {text_oder_hex(lies_did(c, args.sg[0], did))}")
        except Exception as e:
            print(f"0x{args.sg[0]:02X} DID {did:04X}: {e}")
    c.close()


def lade_liste(pfad):
    """CSV mit Spalten: did;name;start;laenge;faktor;offset;vorzeichen (Byte-Position ab 0 im Antwort-Datenteil)."""
    zeilen = []
    with open(pfad, newline="", encoding="utf-8-sig") as f:
        for z in csv.DictReader((l for l in f if not l.startswith("#")), delimiter=";"):
            zeilen.append({"did": int(z["did"], 16), "name": z["name"].strip(),
                           "start": int(z.get("start") or 0), "laenge": int(z.get("laenge") or 0),
                           "faktor": float(z.get("faktor") or 1), "offset": float(z.get("offset") or 0),
                           "signed": (z.get("vorzeichen") or "").strip().lower() in ("1", "ja", "j", "true")})
    return zeilen


def umrechnen(e, roh):
    if not e["laenge"]:
        return roh.hex().upper()
    teil = roh[e["start"]:e["start"] + e["laenge"]]
    if len(teil) < e["laenge"]:
        return ""
    wert = int.from_bytes(teil, "big", signed=e["signed"])
    return f"{wert * e['faktor'] + e['offset']:.3f}"


def cmd_loggen(args):
    liste = lade_liste(args.liste)
    sg = args.sg[0]
    c = Hsfz(ip_finden(args), timeout=1.0)
    datei = args.ausgabe or f"enet_log_{dt.datetime.now():%Y%m%d_%H%M%S}.csv"
    pause = 1.0 / args.hz
    print(f"Logge {len(liste)} Werte von 0x{sg:02X} mit {args.hz} Hz nach {datei} – Abbrechen mit Ctrl+C")
    with open(datei, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, delimiter=";")
        w.writerow(["zeit_s"] + [e["name"] for e in liste])
        t0 = time.time()
        try:
            while True:
                start = time.time()
                zeile = [f"{start - t0:.2f}"]
                for e in liste:
                    try:
                        zeile.append(umrechnen(e, lies_did(c, sg, e["did"])))
                    except (TimeoutError, UdsFehler):
                        zeile.append("")
                w.writerow(zeile)
                f.flush()
                print("  ".join(f"{e['name']}={v}" for e, v in zip(liste, zeile[1:])), end="\r")
                time.sleep(max(0.0, pause - (time.time() - start)))
        except KeyboardInterrupt:
            print("\nBeendet.")
    c.close()


def verbinden(ip, timeout, versuche=6):
    """TCP-Verbindung zum Gateway, mit Wiederholung (WLAN-Adapter wie MHD brauchen nach einem
    Abbruch einige Sekunden, bis sie wieder eine Verbindung annehmen)."""
    for i in range(versuche):
        try:
            return Hsfz(ip, timeout=timeout)
        except OSError:
            print(f"  Verbindung fehlgeschlagen, neuer Versuch in 10 s ({i + 1}/{versuche}) ...")
            time.sleep(10)
    sys.exit("Keine Verbindung zum Auto.")


def cmd_did_scan(args):
    sg = args.sg[0]
    ip = ip_finden(args)
    c = verbinden(ip, timeout=1.0)
    datei = args.ausgabe or f"did_scan_{sg:02X}_{args.von:04X}-{args.bis:04X}.csv"
    print(f"Lese DIDs {args.von:04X}–{args.bis:04X} von 0x{sg:02X} (nur lesen, max. {args.hz} Anfragen/s) ...")
    n, ohne_antwort, did = 0, 0, args.von
    with open(datei, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, delimiter=";")
        w.writerow(["did", "laenge", "daten_hex", "als_text"])
        while did <= args.bis:
            t = time.time()
            try:
                roh = lies_did(c, sg, did)
                w.writerow([f"{did:04X}", len(roh), roh.hex().upper(), text_oder_hex(roh) if roh else ""])
                f.flush()
                n += 1
                ohne_antwort = 0
                print(f"  {did:04X}: {text_oder_hex(roh)[:70]}")
            except UdsFehler:
                ohne_antwort = 0                  # DID gibt es nicht – normal
            except (TimeoutError, ConnectionError, OSError):
                ohne_antwort += 1
                if ohne_antwort >= 3:             # Verbindung hängt: neu aufbauen und dieselbe DID nochmals
                    print(f"  {did:04X}: keine Antwort mehr – Verbindung wird neu aufgebaut")
                    try:
                        c.close()
                    except OSError:
                        pass
                    time.sleep(5)
                    c = verbinden(ip, timeout=1.0)
                    ohne_antwort = 0
                    continue
            if did % 0x40 == 0x3F:
                print(f"  ... bis {did:04X} geprüft, {n} gefunden")
            did += 1
            time.sleep(max(0.0, 1.0 / args.hz - (time.time() - t)))
    c.close()
    print(f"{n} DIDs gefunden, gespeichert in {datei}")


def main():
    p = argparse.ArgumentParser(description="BMW F-Serie über ENET auslesen (nur lesen)")
    p.add_argument("--ip", help="IP des Autos (sonst automatisch suchen)")
    p.add_argument("--lokal", help="eigene IP des ENET-Netzwerkanschlusses (falls die Suche nichts findet)")
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("suchen", help="Auto im Netz finden")
    s = sub.add_parser("steuergeraete", help="antwortende Steuergeräte auflisten")
    s.add_argument("--ausgabe", help="Liste zusätzlich als CSV speichern")
    for name in ("fehler", "lesen", "loggen", "did-scan"):
        s = sub.add_parser(name)
        s.add_argument("--sg", type=hexzahl, nargs="+", default=[0x12], help="Steuergeräte-Adresse(n) hex, z. B. 12")
        if name == "fehler":
            s.add_argument("--ausgabe", help="Ergebnis zusätzlich als Textdatei speichern")
            s.add_argument("--alle", action="store_true", help="auch Einträge ohne Fehler (Test nicht abgeschlossen)")
        if name == "lesen":
            s.add_argument("--did", type=hexzahl, nargs="+", required=True, help="DID(s) hex, z. B. F190")
        if name == "loggen":
            s.add_argument("--liste", required=True, help="CSV mit den DIDs (Vorlage: werte_vorlage.csv)")
            s.add_argument("--hz", type=float, default=5.0, help="Durchläufe pro Sekunde (Standard 5)")
            s.add_argument("--ausgabe")
        if name == "did-scan":
            s.add_argument("--von", type=hexzahl, required=True)
            s.add_argument("--bis", type=hexzahl, required=True)
            s.add_argument("--hz", type=float, default=20.0, help="max. Anfragen pro Sekunde (Standard 20)")
            s.add_argument("--ausgabe")
    args = p.parse_args()
    try:
        return {"suchen": cmd_suchen, "steuergeraete": cmd_steuergeraete, "fehler": cmd_fehler, "lesen": cmd_lesen,
                "loggen": cmd_loggen, "did-scan": cmd_did_scan}[args.cmd](args) or 0
    except (ConnectionError, OSError) as e:
        sys.exit(f"Verbindungsfehler: {e}")


if __name__ == "__main__":
    sys.exit(main())

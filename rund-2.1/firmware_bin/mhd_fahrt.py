"""Fahrt-Mitschnitt vom runden Display (Firmware rund_mhd) über USB in eine CSV-Datei.

Das Display fragt die DME über den MHD-WLAN-Adapter ab (nur lesen) und schickt jede Antwort als
Zeile "M;<ms>;<DID>;<hex>" über USB. Solange dieses Programm läuft, liest das Display zusätzlich
reihum die Suchliste (Suche nach dem Ladedruck).

  Enter      = Markierung setzen (z. B. kurz vor jedem Vollgas-Zug drücken)
  Ctrl+C     = Ende, danach Übersicht pro Kennung

Ausgabe: fahrt_<Datum>_<Zeit>.csv (+ _uebersicht.txt) im selben Ordner.
Der Laptop braucht dafür KEIN MHD-WLAN, nur das USB-Kabel zum Display.
"""
import datetime
import os
import statistics
import sys
import threading
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    print("pyserial fehlt: python -m pip install pyserial")
    sys.exit(1)

marken = []          # von der Tastatur-Thread gefüllt
marken_lock = threading.Lock()


def finde_port():
    for p in list_ports.comports():
        if (p.vid or 0) in (0x303A, 0x1A86, 0x10C4):
            return p.device
    return None


def tastatur():
    n = 0
    while True:
        try:
            input()
        except (EOFError, KeyboardInterrupt):
            return
        n += 1
        with marken_lock:
            marken.append(n)
        print(f"  >>> MARKE {n}")


def uebersicht(werte, pfad):
    """Pro Kennung: Anzahl, Min, Median, Max der ersten 2 Byte (vorzeichenlos) – grosse Spanne zuerst."""
    zeilen = []
    for did, liste in werte.items():
        if len(liste) < 3:
            continue
        lo, hi, med = min(liste), max(liste), statistics.median(liste)
        spanne = (hi - lo) / (abs(med) + 1)
        zeilen.append((spanne, did, len(liste), lo, med, hi))
    zeilen.sort(reverse=True)
    text = ["DID    Anzahl     Min    Median     Max   (Spanne/Median)"]
    for spanne, did, n, lo, med, hi in zeilen:
        text.append(f"{did}  {n:6d}  {lo:7d}  {med:8.0f}  {hi:7d}   {spanne:6.2f}")
    with open(pfad, "w", encoding="utf-8") as f:
        f.write("\n".join(text) + "\n")
    print("\n".join(text[:25]))


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else finde_port()
    if not port:
        print("Kein Display gefunden. Ports:", [p.device for p in list_ports.comports()] or "keine")
        return 1
    stempel = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    ordner = os.path.dirname(os.path.abspath(__file__))
    pfad = os.path.join(ordner, f"fahrt_{stempel}.csv")
    print(f"Lese {port} -> {pfad}")
    print("Enter = Markierung (vor jedem Vollgas-Zug), Ctrl+C = Ende\n")
    threading.Thread(target=tastatur, daemon=True).start()

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 0.5
    s.dtr, s.rts = True, False   # DTR an = Display merkt «Laptop schreibt mit»; RTS aus = kein Reset
    s.open()

    werte, n, t0, letzte, drehzahl = {}, 0, time.time(), time.time(), None
    with s, open(pfad, "w", encoding="utf-8") as f:
        f.write("zeit_pc_s;zeit_ms;did;hex\n")
        try:
            while True:
                z = s.readline().decode("utf-8", "replace").strip()
                jetzt = time.time() - t0
                with marken_lock:
                    while marken:
                        f.write(f"{jetzt:.2f};;MARKE;{marken.pop(0)}\n")
                if z.startswith("M;"):
                    teile = z.split(";")
                    if len(teile) == 4:
                        _, ms, did, hx = teile
                        f.write(f"{jetzt:.2f};{ms};{did};{hx}\n")
                        n += 1
                        if len(hx) >= 4:
                            v = int(hx[:4], 16)
                            werte.setdefault(did, []).append(v)
                            if did == "4807":
                                drehzahl = v // 4
                elif z:
                    print(z)   # Statuszeilen der Firmware, z. B. [MHD] ...
                if time.time() - letzte >= 5:
                    letzte = time.time()
                    f.flush()
                    print(f"{jetzt:6.0f} s  {n} Werte, {len(werte)} Kennungen, Drehzahl {drehzahl if drehzahl is not None else '--'}")
        except KeyboardInterrupt:
            pass
    print(f"\nFertig: {n} Werte. Datei: {pfad}\n")
    uebersicht(werte, pfad.replace(".csv", "_uebersicht.txt"))
    return 0


if __name__ == "__main__":
    sys.exit(main())

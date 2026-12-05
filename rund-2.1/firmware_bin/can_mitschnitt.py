"""CAN-Mitschnitt vom runden Display (Firmware rund_f20.bin) über USB in eine CSV-Datei.

Das Display liest den PT-CAN nur mit und schickt jede Nachricht als Zeile
"t=<ms> id=<hex> dlc=<n> data=<hex>" über USB. Dieses Programm speichert sie als
can_<Datum>_<Zeit>.csv (Spalten: zeit_ms, id, dlc, daten) und zeigt alle 5 s eine Übersicht.
Beenden mit Ctrl+C.
"""
import datetime
import os
import sys
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    print("pyserial fehlt: python -m pip install pyserial")
    sys.exit(1)


def finde_port():
    for p in list_ports.comports():
        if (p.vid or 0) in (0x303A, 0x1A86, 0x10C4):
            return p.device
    return None


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else finde_port()
    if not port:
        print("Kein Board gefunden. Ports:", [p.device for p in list_ports.comports()] or "keine")
        return 1
    name = datetime.datetime.now().strftime("can_%Y%m%d_%H%M%S.csv")
    pfad = os.path.join(os.path.dirname(os.path.abspath(__file__)), name)
    ids, n, t0 = {}, 0, time.time()
    print(f"Lese {port} -> {pfad}  (Ctrl+C = Ende)")
    with serial.Serial(port, 115200, timeout=0.5) as s, open(pfad, "w", encoding="utf-8") as f:
        f.write("zeit_ms,id,dlc,daten\n")
        letzte = time.time()
        try:
            while True:
                z = s.readline().decode("utf-8", "replace").strip()
                if z.startswith("t="):
                    try:
                        teile = dict(x.split("=", 1) for x in z.split())
                        f.write(f"{teile['t']},{teile['id']},{teile['dlc']},{teile.get('data', '')}\n")
                        ids[teile["id"]] = ids.get(teile["id"], 0) + 1
                        n += 1
                    except (ValueError, KeyError):
                        pass
                elif z:
                    print(z)  # Statuszeilen der Firmware, z. B. [CAN] ...
                if time.time() - letzte >= 5:
                    letzte = time.time()
                    f.flush()
                    print(f"{n} Nachrichten, {len(ids)} verschiedene IDs, {n / (time.time() - t0):.0f}/s")
        except KeyboardInterrupt:
            pass
    print(f"\nFertig: {n} Nachrichten, {len(ids)} IDs. Häufigste:")
    for i, c in sorted(ids.items(), key=lambda x: -x[1])[:15]:
        print(f"  0x{i}: {c}")
    print("Datei:", pfad)
    return 0


if __name__ == "__main__":
    sys.exit(main())

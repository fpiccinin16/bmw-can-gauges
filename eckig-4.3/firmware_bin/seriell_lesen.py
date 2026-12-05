"""Serielle Ausgabe des Displays mitlesen und in seriell_log.txt speichern.

Start über seriell_lesen.bat. Sucht den COM-Port des ESP32-S3 selbst, liest 40 Sekunden mit
und verbindet sich nach einem RESET automatisch neu (der USB-Anschluss verschwindet dabei kurz).
"""
import os
import sys
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    print("pyserial fehlt – bitte zuerst aufspielen.bat einmal starten (installiert esptool + pyserial).")
    sys.exit(1)

DAUER_S = 40
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "seriell_log.txt")


def finde_port():
    for p in list_ports.comports():
        vid = p.vid or 0
        # 0x303A = Espressif (USB direkt am ESP32-S3), 0x1A86 = WCH (CH340/CH343), 0x10C4 = CP210x
        if vid in (0x303A, 0x1A86, 0x10C4):
            return p.device
    ports = [p.device for p in list_ports.comports()]
    return ports[0] if len(ports) == 1 else None


def main():
    port = finde_port()
    if not port:
        print("Kein Board gefunden. Ist es per USB angeschlossen? Gefundene Ports:",
              [p.device for p in list_ports.comports()] or "keine")
        return 1
    print(f"Lese {port} mit 115200 Baud für {DAUER_S} s.")
    print(">>> Jetzt die RESET-Taste am Board drücken! <<<\n")
    ende = time.time() + DAUER_S
    with open(LOG, "w", encoding="utf-8") as log:
        while time.time() < ende:
            try:
                with serial.Serial(port, 115200, timeout=0.2) as s:
                    while time.time() < ende:
                        zeile = s.readline()
                        if zeile:
                            text = zeile.decode("utf-8", errors="replace").rstrip()
                            print(text)
                            log.write(text + "\n")
                            log.flush()
            except (serial.SerialException, OSError):
                # Port nach RESET kurz weg – neu suchen
                time.sleep(0.3)
                port = finde_port() or port
    print(f"\nFertig. Gespeichert in: {LOG}")
    print("Bitte den Inhalt dieser Datei in den Chat kopieren.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

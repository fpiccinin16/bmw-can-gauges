# Rundes Display 2,1" – für F20 und E90

Rundes Zusatzdisplay auf Basis des **Waveshare ESP32-S3-Touch-LCD-2.1** (480 × 480, ESP32-S3, 16 MB Flash,
8 MB PSRAM). Oberfläche im Punktmatrix-Look: Bogen-Skala aus Punkten, ein grosser Wert in der Mitte, zwei
kleine oben und unten. Wischen oder Tippen blättert die Seiten durch.

![Vorschau](docs/gui_rund_vorschau.png)

## Datenquellen

| Umgebung | Auto | Quelle | Was angezeigt wird |
| --- | --- | --- | --- |
| `mhd` | F20 M135i (N55) | **MHD Universal WiFi Adapter** im OBD-Stecker, WLAN + HSFZ, nur lesen | Öl, Kühlmittel, Drehzahl, Tempo; weitere Werte (Ladedruck, Getriebeöl, VTG …) sobald zugeordnet. Dazu Rohwert-Seite, Fehlerspeicher-Seite, Messprotokoll |
| `e90` | E90 330i (N52) | PT-CAN passiv mitlesen, Signale aus opendbc | Öl, Kühlmittel, Drehzahl, Gaspedal, Tempo, Bordspannung |
| `f20` | F20 | PT-CAN passiv mitlesen | nur Mitschnitt über USB (F20-IDs noch nicht entschlüsselt) |
| `demo` | – | simuliert | alle Seiten |

Fertige Dateien in [`firmware_bin/`](firmware_bin/): `rund_<umgebung>.bin` (komplett, Adresse 0x0) und
`rund_<umgebung>_ota.bin` (Update übers Handy).

## Seiten

Jeder Wert hat eine eigene Seite (gross) mit zwei passenden kleinen Werten. Es erscheinen nur Seiten, deren
Hauptwert eine bekannte Quelle hat:

Ladedruck · Öltemperatur · Kühlmittel · Öldruck · Ansaugluft · Aussentemperatur · Drehzahl · Gaspedal ·
Raildruck · Lambda · Bordspannung · Tempo · Getriebeöl · VTG-Kupplung · Gang

Farben: orange = normal, blau = noch kalt, rot blinkend = Warnung. Schwellen in `firmware/src/ui_rund.cpp` (Tabelle `INFO`).

Nur mit `mhd`: hinter den Werten eine **Rohwert-Seite** (Kennungen und Rohwerte zum Prüfen) und eine
**Fehlerspeicher-Seite** (Taste «LESEN» = alle Steuergeräte lesen, Codes wie in ISTA; Löschen gibt es bewusst nicht).

## Bedienung

| Geste | Wirkung |
| --- | --- |
| Wischen / Tippen | nächste Seite |
| Taste «LESEN» auf der Fehlerspeicher-Seite | Fehlerspeicher lesen (Tippen daneben blättert weiter) |
| 3 s drücken | Update-Modus: WLAN «F20-UPDATE» (Passwort `F20UPDATE`), Browser http://192.168.4.1 – Firmware hochladen (`*_ota.bin`), Messdaten herunterladen/löschen |
| nochmals 3 s drücken | Update-Modus abbrechen (Neustart) |

## MHD-Adapter (F20)

- In `firmware/src/config.h` bei `MHD_SSID` den WLAN-Namen des eigenen Adapters eintragen (endet bei jedem Adapter anders).
- Der Adapter erlaubt nur **eine** Verbindung: MHD-App und Laptop trennen.
- Welche DME-Kennung welcher Wert ist, steht in `firmware/src/mhd_kanaele.h` – nur aus eigenen Messungen,
  mit Quelle im Kommentar. Vorläufige Zuordnungen sind markiert.
- **Messprotokoll:** Das Display schreibt jede Antwort in den internen Flash (ca. 3,3 MB ≈ 1 Stunde) und liest
  dabei reihum alle bekannten Kennungen von DME, Getriebe, VTG und ICM mit (Suche nach weiteren Werten).
  Abholen im Update-Modus als CSV. So wurden Drehzahl, Temperaturen und Tempo gefunden.

## Hardware

| Datei | Inhalt |
| --- | --- |
| [`docs/einkaufsliste.md`](docs/einkaufsliste.md) | Teile |
| [`docs/schaltplan.pdf`](docs/schaltplan.pdf) | Schaltplan und Verdrahtung (Versorgung, Schutz, CAN-Transceiver) |
| [`docs/bauteile_im_halter.png`](docs/bauteile_im_halter.png) | Was im Halter wo sitzt |
| [`cad/`](cad/) | Gehäuse und Deckel mit Schnapphaltern für CAN-Modul und DC/DC, USB-C-Fenster, GoPro-Adapter, Lüftungsclip (STL/STEP + CadQuery-Quelle) |
| [`docs/halter_3d.html`](docs/halter_3d.html) | 3D-Vorschau zum Drehen |

Für `mhd` braucht es nur das Display und 5 V (USB). Für `e90`/`f20` (CAN) zusätzlich: SN65HVD230-Modul
(120-Ω-Widerstand auf dem Modul entfernen), 5-V-DC/DC, Verpolschutz, TVS-Diode, Sicherung.

**CAN-Sicherheit:** CTX des SN65HVD230 fest an 3,3 V legen, nicht an GPIO 43. Der ROM-Bootloader gibt beim
Start Text auf GPIO 43 aus, und so kann das Board auch hardwareseitig nichts auf den Bus senden. CRX an GPIO 44.

**Abgriff F20 (PT-CAN):** FEM im Beifahrer-Fussraum – Pin 19 CAN-H, Pin 18 CAN-L, Pin 20 Klemme 15N,
Pin 24 Masse. Vor dem Anschliessen am eigenen Auto nachmessen.

## Werkzeuge

| Datei | Zweck |
| --- | --- |
| `firmware_bin/mhd_fahrt.bat` | Messfahrt mit dem Laptop am USB mitschreiben (CSV) |
| `firmware_bin/can_mitschnitt.bat` | CAN-Frames (Umgebung `f20`) über USB mitschreiben |
| `varianten/crowpanel/` | Pin-Check für die frühere Variante Elecrow CrowPanel 2.1" |

## Selbst bauen

```
cd firmware
pio run -e mhd            # oder e90, f20, demo
pio run -e mhd -t upload
```

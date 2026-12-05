# BMW CAN Gauges

Selbstgebaute Zusatzanzeigen für den **BMW E90 330i (N52)** und den **BMW F20 M135i xDrive (N55)**:
ein eckiges 4,3"-Display und ein rundes 2,1"-Display auf Basis von ESP32-S3-Boards von Waveshare, dazu ein
kleines 2,8"-Zusatzdisplay und ein Python-Werkzeug zum Auslesen der Steuergeräte.

Alle Anzeigen **lesen nur**. Am CAN-Bus hören sie passiv mit (Listen-only), über den MHD-WLAN-Adapter
fragen sie nur Lesedienste ab (UDS 0x22 Messwerte, 0x19 Fehlerspeicher). Es wird nichts geschrieben,
codiert oder gelöscht.

![Rundes Display](rund-2.1/docs/gui_rund_vorschau.png)

## Was ist drin?

| Ordner | Inhalt |
| --- | --- |
| [`eckig-4.3/`](eckig-4.3/) | Eckiges Display **Waveshare ESP32-S3-Touch-LCD-4.3B** (800 × 480): Firmware, Stromlaufplan, Bestückungsplan der Sensorplatine, Anschlussschemas, Gehäuse (STL/STEP), Einkaufsliste, Inbetriebnahme |
| [`rund-2.1/`](rund-2.1/) | Rundes Display **Waveshare ESP32-S3-Touch-LCD-2.1** (480 × 480): Firmware, Schaltplan, Halter/Gehäuse mit USB-C-Fenster (STL/STEP), Einkaufsliste, Messfahrt-Werkzeuge |
| [`mini-2.8/`](mini-2.8/) | Kleines 2,8"-Zusatzdisplay (ES3C28P) |
| [`enet-tool/`](enet-tool/) | Python-Werkzeug für den Laptop: Steuergeräte auflisten, Fehlerspeicher lesen, Messwerte (DIDs) scannen und loggen – über ENET-Kabel oder MHD-WLAN-Adapter |

Jeder Ordner hat ein eigenes README mit Bauanleitung.

## Welches Display passt an welches Auto?

| Display | Auto | Datenquelle | PlatformIO-Umgebung | Fertige Datei | Stand |
| --- | --- | --- | --- | --- | --- |
| eckig 4.3" | E90 | PT-CAN mitlesen (Signale aus opendbc) + externe Sensoren (Öldruck, Differential, Getriebe) | `e90`, `e90_pixel` | `eckig-4.3/firmware_bin/bmw_display_e90*.bin` | Hauptprojekt |
| eckig 4.3" | F20 | MHD-WLAN-Adapter (DME, Getriebe, VTG) | `f20_mhd` | `eckig-4.3/firmware_bin/bmw_display_f20_mhd.bin` | neu, noch nicht im Auto getestet |
| rund 2.1" | F20 | MHD-WLAN-Adapter (DME, Getriebe, VTG), Messprotokoll, Fehlerspeicher | `mhd` | `rund-2.1/firmware_bin/rund_mhd.bin` | im Auto im Einsatz |
| rund 2.1" | E90 | PT-CAN mitlesen (dieselben opendbc-Signale wie das eckige) | `e90` | `rund-2.1/firmware_bin/rund_e90.bin` | neu, noch nicht im Auto getestet |
| rund 2.1" | F20 | PT-CAN mitlesen | `f20` | `rund-2.1/firmware_bin/rund_f20.bin` | nur Mitschnitt, F20-IDs noch nicht entschlüsselt |
| beide | – | simulierte Werte | `demo` | `*_demo.bin` | Schreibtisch-Test |

Der E90 hat kein Ethernet (ENET gibt es erst ab der F-Serie), darum läuft er über CAN. Beim F20 sind die
CAN-IDs nicht öffentlich dokumentiert, darum läuft er vorerst über den MHD-Adapter.

## Schnellstart

1. **Fertige Firmware aufspielen** (ohne Programmieren): Board per USB-C an den PC, dann
   ```
   python -m pip install esptool
   python -m esptool --chip esp32s3 --port COM4 write_flash 0x0 rund-2.1/firmware_bin/rund_demo.bin
   ```
   `COM4` durch den eigenen Anschluss ersetzen. Die Dateien ohne `_ota` sind komplette Images für Adresse 0x0.
   Die `_ota`-Dateien sind für das Update übers Handy (rundes Display: 3 s auf den Bildschirm drücken).
2. **Selbst bauen:** [PlatformIO](https://platformio.org/) installieren, im jeweiligen Firmware-Ordner
   `pio run -e <Umgebung>` und `pio run -e <Umgebung> -t upload`.
3. **Hardware:** Einkaufsliste, Schaltplan und Gehäuse im jeweiligen Ordner. Das Gehäuse ist mit
   [CadQuery](https://cadquery.readthedocs.io/) gezeichnet (`cad/*.py`), die fertigen STL/STEP liegen in `cad/export/`.

### MHD-Adapter (F20)

Das runde Display (und das eckige mit `f20_mhd`) verbindet sich mit dem WLAN des
**MHD Universal WiFi Adapter** im OBD-Stecker. Der Name dieses WLANs endet bei jedem Adapter anders:
in `config.h` bei `MHD_SSID` den eigenen Namen eintragen. Der Adapter erlaubt nur **eine** Verbindung –
MHD-App und Laptop vorher trennen.

## Sicherheit

- CAN: Der Treiber wird immer mit `TWAI_MODE_LISTEN_ONLY` gestartet. Beim runden Display liegt CTX des
  Transceivers fest an 3,3 V, damit das Board auch hardwareseitig nichts senden kann.
- MHD/ENET: Nur UDS 0x22 (Daten lesen), 0x19 (Fehlerspeicher lesen) und beim Laptop-Werkzeug 0x3E
  (Tester anwesend). Alle anderen Dienste sind im Code gesperrt.
- Signal-IDs und Skalierungen stammen aus [opendbc](https://github.com/dzid26/opendbc-BMW-E8x-E9x) oder
  aus eigenen Messungen (Quelle steht jeweils im Code). Vorläufige Zuordnungen sind als solche markiert.
- Einbau und Nutzung auf eigene Verantwortung. Die Anzeige darf nicht vom Verkehr ablenken.

## Rechtliches

Privates Bastelprojekt, nicht verbunden mit BMW AG oder MHD. «BMW», «M135i» und «MHD» sind Marken ihrer
Inhaber und werden nur zur Beschreibung verwendet. Code und Unterlagen stehen unter der
[MIT-Lizenz](LICENSE); eingebundene Bibliotheken (LVGL, ESP32_Display_Panel, Schriften) unter ihren eigenen Lizenzen.

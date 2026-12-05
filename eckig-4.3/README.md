# Eckiges Display 4,3" – für E90 und F20

Waveshare **ESP32-S3-Touch-LCD-4.3B** (800 × 480). Für den **E90 330i (N52)** liest das Board den PT-CAN
**passiv** mit (Listen-only), dekodiert die Signale (opendbc) und zeigt sie zusammen mit externen Sensoren
(Öldruck, Differential, Getriebeöl über ADS1115) mit LVGL an.

Für den **F20 M135i** gibt es die Umgebung `f20_mhd`: Dann holt das Board die Werte wie das runde Display über
den **MHD-WLAN-Adapter** (nur lesen, Zuordnung in `src/mhd/mhd_kanaele.h`). Der eigene Hotspot mit der
Web-Seite läuft parallel weiter. Diese Variante ist neu und noch nicht im Auto getestet; in `src/config.h`
bei `MHD_SSID` den WLAN-Namen des eigenen Adapters eintragen.

| Umgebung | Auto | Datei in `firmware_bin/` |
| --- | --- | --- |
| `e90` / `e90_pixel` | E90, CAN + Sensoren | `bmw_display_e90.bin` / `bmw_display_e90_pixel.bin` |
| `e90_diag` | E90 mit experimenteller Fehlerspeicher-Abfrage | selbst bauen |
| `f20_mhd` | F20 über MHD-Adapter | `bmw_display_f20_mhd.bin` |
| `f20` | F20 über CAN (Gerüst, IDs noch nicht bekannt) | selbst bauen |
| `demo` / `demo_pixel` | Schreibtisch | `bmw_display_demo.bin` / `bmw_display_demo_pixel.bin` |

---

## Unterlagen für den Bau

| Datei | Inhalt |
| --- | --- |
| `docs/einkaufsliste.md` | alle Teile in einer Liste |
| `docs/stromlaufplan.pdf` | Stromlaufplan, 5 Blätter |
| `docs/bestueckungsplan.pdf` | Sensorplatine Loch für Loch, Bauteil- und Lötseite |
| `docs/inbetriebnahme.md` | Schritt für Schritt vom Schreibtisch bis zur ersten Fahrt |
| `cad/README.md` | Gehäuse drucken und zusammenbauen |

---

## 1. Was ist drin?

```
bmw-can-display/
├─ platformio.ini            Umgebungen: demo, e90, e90_diag, f20, e90_pixel, demo_pixel
├─ boards/                   Board-Definition (ESP32-S3 N16R8, 16 MB Flash, 8 MB PSRAM)
├─ AGENTS.md                 Regeln für KI-Agenten (Antigravity)
├─ docs/                     Stromlaufplan, Bestückungsplan, Einkaufsliste, Inbetriebnahme, Vorschaubilder
├─ cad/                      Gehäuse (CadQuery, STL/STEP)
├─ tools/host_test/          PC-Test für CAN-Decoder und Sensor-Kennlinien
└─ src/
   ├─ main.cpp               Start: Display, LVGL, CAN oder Demo
   ├─ config.h               ALLE Einstellungen (Fahrzeug, CAN, Warngrenzen)
   ├─ vehicle_data.*         Thread-sicherer Speicher für alle Messwerte
   ├─ demo.*                 Simulierte Werte für den Schreibtisch-Test
   ├─ can/
   │  ├─ can_bus.*           TWAI-Treiber, Listen-only, CAN-Task auf Kern 0
   │  ├─ decoder_e90.cpp     E90-Signale (aus opendbc)
   │  ├─ decoder_f20.cpp     F20-Gerüst (IDs noch selbst finden)
   │  └─ bits.h              Bit-Hilfsfunktionen für DBC-Signale
   ├─ sensors/               ADS1115, MPU6050, u-blox GPS (I²C) + Kennlinien
   ├─ logging/sd_log.*       CSV-Logging auf microSD
   ├─ net/web.*              WLAN-Hotspot + Web-Seite + Update
   ├─ diag/dtc.*             Fehlerspeicher (Demo / experimentell KWP über PT-CAN)
   ├─ settings.*             Einstellungen im Flash (über Web-Seite änderbar)
   ├─ warn.h                 Warnstufen – eine Regel für Display und Web-Seite
   ├─ ui/ui.cpp              Oberfläche «Kacheln»: Startlogo, fünf Seiten im BMW-Orange
   ├─ ui/ui_pixel.cpp        Oberfläche «Pixel»: dieselben Seiten als Punktmatrix-LCD
   ├─ fonts/                 Montserrat mit Umlauten und ° (erzeugt mit lv_font_conv)
   ├─ assets/splash_logo.c   SGS-Motorsport-Startlogo (720×255, RGB565)
   └─ lvgl_v8_port.*, lv_conf.h, esp_*_conf.h   Display-Port von Espressif (nicht ändern)
```

Display- und Touch-Treiber kommen aus der Bibliothek
[ESP32_Display_Panel](https://github.com/esp-arduino-libs/ESP32_Display_Panel), die das
4.3B als fertige Board-Konfiguration kennt (Pins, Timings, CH422G-Expander, GT911-Touch).

---

## 2. Einmalig einrichten (Windows, Antigravity)

1. **Python 3.12 oder 3.13 installieren** (nicht 3.14 – damit hat PlatformIO Probleme).
   Download auf python.org, beim Installieren „Add python.exe to PATH“ anhaken.
2. **PlatformIO installieren** – im Terminal (PowerShell):
   ```powershell
   py -3.12 -m pip install --upgrade platformio
   pio --version
   ```
3. **Projekt in Antigravity öffnen:** *File → Open Folder →* `Dokumente\bmw-can-display`.
4. **Optional – Erweiterung:** In Antigravity unter Extensions „**pioarduino IDE**“
   installieren (PlatformIO-Fork, der in VS-Code-Forks läuft). Nicht nötig: alles
   funktioniert auch über das Terminal mit den Befehlen unten.
5. **USB-Treiber:** Das Board meldet sich über den nativen USB-Port des ESP32-S3.
   Unter Windows 10/11 braucht es normalerweise keinen Extra-Treiber.

Beim ersten Build lädt PlatformIO Plattform, Compiler und Bibliotheken (~1–2 GB,
dauert einige Minuten).

---

## 3. Erster Test am Schreibtisch (ohne Auto)

**Board-Schalter vorher prüfen** (Rückseite, siehe Bild im Waveshare-Wiki):

| Schalter | Stellung | Warum |
| --- | --- | --- |
| **CAN 120R** (DIP-Schalter rechts unten) | **AUS** | Der Bus im Auto ist schon terminiert. Ein zusätzlicher 120-Ω-Widerstand verfälscht die Buslast. Ab Werk ist er womöglich **eingeschaltet** – unbedingt prüfen! |
| RS485 120R | egal | wird nicht benutzt |
| Battery Switch | AUS | kein Akku angeschlossen |

Dann per USB-C an den PC und im Terminal (im Projektordner):

```powershell
pio run -e demo -t upload      # kompilieren und flashen (Demo-Modus)
pio device monitor             # serielle Ausgabe ansehen (Beenden: Ctrl+C)
```

Erwartet: nach dem Startlogo die Seite „Hauptwerte“ mit bewegten Werten, oben „DEMO“.
Ein Tipp auf die obere Leiste wechselt zur nächsten Seite.

**Upload klappt nicht?** BOOT-Taste gedrückt halten, RESET kurz drücken, BOOT loslassen,
dann nochmals `pio run -e demo -t upload`. Den COM-Port zeigt `pio device list`.

---

## 4. Im Auto (E90 zuerst)

### Klemmenbelegung (grüne Klemmenleiste)

Alles wird an der grünen Klemmenleiste des Boards angeschlossen (von links nach rechts):

| Klemme | Anschluss | Hinweis |
| --- | --- | --- |
| **VIN** | +12 V Klemme 15 | über Add-a-Fuse 2 A, Schottky-Diode, TVS-Diode, Elko |
| **GND** | Karosserie-Masse | Sensoren **nicht** hier erden, sondern an der Masse der Sensorplatine |
| **VOUT** | + für I²C-Sensoren | 3,3 V oder 5 V (auf dem Board per Widerstand gewählt) – für die Sensoren 3,3 V |
| **GND** | – für I²C-Sensoren | |
| **SDA / SCL** | I²C-Sensoren | ADS1115 (HW-198B), optional IMU und GPS parallel |
| **L / H** | PT-CAN Low / High | verdrillt, DIP-Schalter CAN 120R auf AUS |
| **B / A** | frei (RS485) | Reserve |
| **DO0 / DO1** | z. B. Warn-LED, Schaltblitz, Summer | Open-Drain, max. 450 mA: Verbraucher an +12 V, DO schaltet nach Masse |
| **COM** | Masse | dann sind DI0/DI1 aktiv bei +12 V |
| **DI0** | z. B. Licht an (Klemme 58) | für Nacht-Dimmung |
| **DI1** | z. B. Taster | Seitenwechsel ohne Touch |

Hinweise:
- **Der vollständige Stromlaufplan liegt in `docs/stromlaufplan.pdf`** (5 Blätter: Übersicht,
  Versorgung und CAN, Sensorplatine, Stecker und Stückliste, Anschluss der Sensoren).
- DI/DO werden in der Firmware nicht ausgewertet und bleiben frei.
- Die Adern werden von hinten in die Klemmen gesteckt, die Schrauben sind unten. Im Gehäuse
  sind dafür 20 mm Platz hinter dem Board.

### Verkabelung

```
 Klemme 15 ──[Add-a-Fuse 2 A]──[Schottky SB240  >|]─┬────────┬──┬───────► VIN  (7–36 V)
 (Sicherungskasten)               Ring Richtung      │        │  └─[DC/DC 5 V]─► +5 V Sensoren
                                  Board              [TVS]   [Elko]
                                                  P6KE18A  470 µF/35 V
                                                     │        │
 Karosserie-Masse ───────────────────────────────────┴────────┴──────────► GND

 PT-CAN High ─────────────┐ verdrillt ─────────────────────────────────► H
 PT-CAN Low  ─────────────┘ ───────────────────────────────────────────► L
                                                    DIP-Schalter CAN 120R: AUS

 ADS1115-Modul HW-198B ── SDA/SCL, VOUT 3,3 V, GND ──────────────────────► I²C-Klemmen
```

- TVS-Diode: Ring (Kathode) an Plus, Anode an Masse. Elko: Plus an Plus.
- Diode, TVS, Elko und das 5-V-Modul sitzen auf der Lochrasterplatine im Display-Gehäuse
  (Bestückung Loch für Loch: `docs/bestueckungsplan.pdf`).
- Das ADS1115-Modul nur mit 3,3 V (VOUT) speisen, nie mit 5 V.
- Sensormassen und Kabelschirme nur an die Masse der Sensorplatine legen, nicht an Karosserie
  oder Motor.
- I²C nur über kurze Strecken (im Gehäuse). Die Sensoren im Motorraum und am Differential
  kommen mit geschirmten Analogkabeln über den Verteiler X2 zur Sensorplatine.
- I²C-Adressen auf dem Board belegt: Touch GT911, Expander CH422G, RTC PCF85063.
  BH1750-Lichtsensor deshalb mit ADDR auf High (0x5C) betreiben.

| Board-Klemme | Auto |
| --- | --- |
| **VIN** (7–36 V) | Klemme 15 über Add-a-Fuse, 2 A, mit TVS-Diode und Verpolschutz davor |
| **GND** | Karosserie-Massepunkt |
| **H** (CAN-H) | PT-CAN High |
| **L** (CAN-L) | PT-CAN Low |

- CAN-H/L als verdrilltes Paar verlegen. Belegung im ISTA-Schaltplan nachschlagen und mit
  dem Multimeter prüfen (aktiver Bus: CAN-H ca. 2,5–3,5 V, CAN-L ca. 1,5–2,5 V).
- Die Stichleitung vom Bus bis zum Display so kurz wie möglich halten (Richtwert 0,3 m).
  Bis etwa 1 m ist es im Listen-only-Betrieb meist unkritisch. Zeigt die Seite „Bus-Diagnose“
  RX-Fehler oder entstehen Fehlerspeichereinträge: Leitung kürzen.

### Ablauf

1. **Erst mitschneiden, dann anzeigen:** In `src/config.h` `CAN_SERIAL_DUMP` auf `1`,
   flashen mit `pio run -e e90 -t upload`, Laptop am Board, Zündung an:
   ```powershell
   pio device monitor > e90_log.txt
   ```
   Jede Zeile ist ein Frame (`t=… id=1D0 dlc=8 data=…`). Für die Analyse mit SavvyCAN
   oder Python ist das Format leicht zu parsen.
2. **Werte prüfen:** Seite „Bus-Diagnose“ mit ISTA-Istwerten vergleichen – siehe die
   Prüfliste unter „Welche E90-Signale schon drin sind“.
3. **Dump wieder aus** (`CAN_SERIAL_DUMP 0`), neu flashen – fertig für den Alltag.
4. Nach dem Einbau mit ISTA den **Fehlerspeicher** prüfen. Es dürfen keine neuen
   Einträge entstehen.

### Dein E90 330i (2005, Schaltgetriebe)

- Gebaut vor 03/2007: An der OBD-Buchse liegt K-Line, nicht D-CAN – das Display hängt deshalb
  direkt am **PT-CAN** (Fahrerfussraum).
- **Gang-Anzeige:** Beim Schaltgetriebe sendet kein Steuergerät den Gang. Die Firmware berechnet
  ihn aus Drehzahl ÷ Tempo und vergleicht mit `GEAR_RPM_PER_KMH` in `config.h` (Richtwerte).
  **Kalibrieren:** In jedem Gang bei konstanter Fahrt auf der Seite „Bus-Diagnose“ den Wert
  „1/min pro km/h“ ablesen und in die Tabelle eintragen. Bei getretener Kupplung bleibt der
  letzte Gang stehen, unter 5 km/h zeigt das Display „N“.
- Der Fehlerspeicher (Variante `e90_diag`) fragt beim Schaltgetriebe nur DME und DSC ab.

### Welche E90-Signale schon drin sind

Aus [opendbc bmw_e9x_e8x.dbc](https://github.com/dzid26/opendbc-BMW-E8x-E9x):

| ID | Sender | Inhalt | Umrechnung | Bei der ersten Fahrt prüfen |
| --- | --- | --- | --- | --- |
| 0x0A8 | DME | Motor-Ist-Moment | Bit 12–23 mit Vorzeichen × 0,5 Nm | plausibel: Leerlauf klein, Volllast ca. 300 Nm |
| 0x0AA | DME | Drehzahl | Byte 4–5 × 0,25 1/min | gegen Drehzahlmesser |
| 0x0AA | DME | Gaspedal | Byte 2–3, Rohwert → % über `PEDAL_RAW_ZERO/FULL` | **kalibrieren**, siehe unten |
| 0x1A0 | DSC | Geschwindigkeit | Bit 0–11 × 0,103 km/h | gegen Tacho/GPS; über 211 km/h unbestätigt |
| 0x1A0 | DSC | Längs-/Querbeschleunigung | Bit 16–27 / 28–39 mit Vorzeichen × 0,025 m/s² | Vorzeichen beim Bremsen und in Kurven |
| 0x1D0 | DME | Kühlmittel, Öltemperatur | Byte 0 bzw. 1 minus 48 °C | gegen ISTA oder Geheimmenü im Kombi |
| 0x1D0 | DME | Umgebungsdruck | Byte 3 × 2 + 598 hPa | ca. 940–960 hPa in St. Gallen |
| 0x1D2 | EGS | Gang | nur Automatik; beim Schaltgetriebe berechnet | – |
| 0x3B4 | DME | Batteriespannung | Bit 0–11 × 0,015 V | gegen Multimeter |

Alle Umrechnungen sind mit einem Test am PC gegen die DBC geprüft
(`tools/host_test/test_decoder.cpp`). **Am Auto bestätigt ist noch nichts** – die DBC sagt nicht,
auf welchem Bus eine ID liegt, und nennt keine Sendeintervalle. Bleibt ein Wert am PT-CAN auf
„--“, liegt die ID vielleicht nur am K-CAN (100 kbit/s, `CAN_BITRATE_KBPS` in `config.h`).

**Gaspedal kalibrieren:** Die DBC nennt für das Pedal den Faktor 0,04, markiert ihn aber selbst
als „noch anzupassen“. Zündung an, Motor aus, Seite „Bus-Diagnose“: den Wert „Pedal roh“ bei
losgelassenem und bei ganz durchgetretenem Pedal ablesen und als `PEDAL_RAW_ZERO` und
`PEDAL_RAW_FULL` in `src/config.h` eintragen. Bis dahin kann die Anzeige zu früh 100 % zeigen.

---

## 5. Sensoren, Logging, WLAN, Fehlerspeicher

### Externe Sensoren (I²C)

Werden beim Start automatisch gesucht (Anzeige auf der Seite „Bus-Diagnose“):

| Sensor | Adresse | Kanal |
| --- | --- | --- |
| ADS1115-Modul HW-198B (ADDR an GND) | 0x48 | A0 Motoröldruck, A1 Differentialöl-Temperatur, A2 Druck Differential-Kühlkreis, A3 Getriebeöl-Temperatur – Kennlinien in `src/sensors/sensor_config.h` |
| MPU6050 | 0x68 | Quer-/Längsbeschleunigung, Einbaulage in `config.h` (`IMU_*_AXIS`) |
| u-blox M8/M9/M10 | 0x42 | GPS-Tempo, Satelliten, wird auf 10 Hz gestellt |

IMU und GPS sind optional: fehlen sie, steht auf der Seite „Bus-Diagnose“ „nicht gefunden“ und
ihre Kacheln bleiben auf „--“. Die IMU nimmt beim Start 1 s lang den Nullpunkt (Auto muss stehen).

**Analogsensoren:** Alle drei sind Bosch Motorsport PST-F 1 (0261.544.01F, 0–10 bar, mit NTC).
Druck 0,5–4,5 V = 0–10 bar, Temperatur nach der Tabelle aus dem Bosch-Datenblatt (−40 … 150 °C).
Anschluss mit allen Pins: `docs/stromlaufplan.pdf`, Blatt 5.

- Ist ein Sensor nicht angeschlossen oder das Kabel gebrochen, zeigt das Display „--“.
- Differentialöl und Getriebeöl: Warnung ab 120 °C (beide über die Web-Seite änderbar).
- Der Druck im Differential-Kühlkreis hat keine Warngrenze.

**Zwei Designs:** Die Oberfläche gibt es als «Kacheln» (Standard) und als «Pixel» im Stil eines
orangen Punktmatrix-LCDs mit Verlauf hinter jedem Wert (`docs/ui_pixel_alle_seiten.png`). Gleiche
Seiten, gleiche Bedienung. Das Pixel-Design flashen mit `pio run -e e90_pixel -t upload`
(Schreibtisch-Test: `demo_pixel`). Die Punktschrift ist selbst gezeichnet
(`tools/pixelfont/gen_pixelfont.py`).

**Warnbalken:** Ist ein Wert kritisch (Öldruck, Öl, Wasser, Differential, Getriebe, Batterie),
erscheint auf **jeder** Seite ein roter, pulsierender Balken über der Kopfzeile, zum Beispiel
„ÖLDRUCK 0.6 bar“ (Bild: `docs/ui_warnung.png`). Er kommt erst, wenn der Wert 1,5 s lang kritisch
ist, und bleibt mindestens 3 s stehen. Die Grenzen stellst du auf der Web-Seite ein.

**Seiten am Display** (Tipp auf die Kopfzeile, Übersicht in `docs/ui_alle_seiten.png`):
1. **Hauptwerte** – Öltemperatur, Öldruck, Wassertemperatur, Differentialöl, Differential-Druck,
   Getriebeöl (sechs grosse Kacheln)
2. **Fahrdaten** – Drehzahl, Tempo, Gang, Querbeschleunigung, Gaspedal (breit, mit Balken),
   Moment, Batterie
3. **Sensoren** – G-Kreis mit Höchstwerten, Öldruck, Längsbeschleunigung. Dazu GPS-Tempo und
   Satelliten, wenn ein GPS gefunden wird – sonst Tempo und Querbeschleunigung.
4. **Fehlerspeicher**
5. **Bus-Diagnose** – Buszustand, Sensoren, Logging, WLAN und alle Kanäle als Liste

### Logging auf microSD

- FAT32-formatierte Karte einstecken. Pro Start eine neue Datei `logs/LOG_0001.csv`, …
- Spalten: Zeit in s und alle Kanäle; standardmässig 10 Zeilen/s, nur wenn CAN-Daten kommen.
- Gespeichert wird jede Sekunde – beim Abschalten der Zündung fehlt höchstens 1 s.
- Öffnen mit Excel, Python (pandas) oder RaceChrono.

### WLAN und Web-Seite

Das Display öffnet einen Hotspot **BMW-Display** (Passwort in `config.h`, bitte ändern).
Mit dem Handy verbinden und **http://192.168.4.1** öffnen:

| Seite | Inhalt |
| --- | --- |
| Werte | Hauptwerte gross mit Warnfarben wie am Display, darunter Fahrdaten; alle übrigen Kanäle unter „Weitere Werte“ |
| Einstellungen | Warngrenzen, Schaltdrehzahl, Logging-Rate – gespeichert im Board |
| Logs | Log-Dateien herunterladen oder löschen |
| Update | neue Firmware hochladen (`.pio/build/e90/firmware.bin`) – kein USB-Kabel nötig |

### Fehlerspeicher (EXPERIMENTELL)

Dein E90 ist vor 2007 gebaut: An der OBD-Buchse liegt dann K-Line, nicht D-CAN – dafür hat
das 4.3B keine Hardware. Die Firmware fragt die Steuergeräte deshalb **direkt am PT-CAN** ab
(BMW KWP2000 über CAN, ID 0x6F1): DME und DSC, bei Automatik auch EGS.

- Flashen mit `pio run -e e90_diag -t upload`. In der normalen `e90`-Version bleibt die
  Diagnose aus.
- Das Board sendet **nur** während einer Abfrage und schaltet danach sofort zurück auf
  Listen-only.
- Ob die Steuergeräte am PT-CAN antworten, ist am eigenen Auto noch nicht getestet. Zuerst nur
  **Lesen** probieren und mit ISTA vergleichen. Kommt „Keine Antwort“, bleibt ISTA der Weg.
- Angezeigt werden BMW-Fehlercodes (Hex) mit Status – den Klartext liefert ISTA.
- Lesen nur im Stand. Löschen nur im Stand, Motor aus, nach Bestätigung.

## 6. F20

`src/can/decoder_f20.cpp` ist ein Gerüst mit Anleitung: am PT-CAN (Junction Box)
mitschneiden, IDs finden, eintragen. Ladedruck und Lambda kommen später per UDS –
dafür muss `CAN_LISTEN_ONLY` auf `0`, also erst, wenn alles andere stabil läuft.

Flashen: `pio run -e f20 -t upload`

---

## 7. Anpassen

| Was | Wo |
| --- | --- |
| Warngrenzen, Schaltdrehzahl | `src/config.h` |
| Neue Signale | `src/vehicle_data.h` (Kanal), `src/can/decoder_*.cpp` (Dekodierung), `src/ui/ui.cpp` (Anzeige) |
| Layout, Farben | `src/ui/ui.cpp` – oder mit SquareLine Studio / EEZ Studio gestalten und den exportierten Code übernehmen |

---

## 8. Fehlersuche

| Problem | Lösung |
| --- | --- |
| Build bricht beim Download von `esp32-3.1.1-h.zip` ab | In `platformio.ini` die Zeile `framework-arduinoespressif32-libs@…` mit `;` auskommentieren |
| PlatformIO startet nicht / Python-Fehler | Python 3.12/3.13 verwenden, `py -3.12 -m pip install platformio` |
| Kein Text im seriellen Monitor | Board einmal per RESET neu starten; anderen COM-Port in `pio device list` probieren |
| Display bleibt schwarz | Seriellen Monitor prüfen (`[DISPLAY] Board-Init fehlgeschlagen`?), USB-Kabel mit Datenleitungen verwenden |
| Bild wandert/flackert | Die `-h.zip`-Bibliotheken aktiv lassen (siehe oben) |
| Kopfzeile rot, 0 fr/s | CAN-H/L vertauscht, falscher Bus, falsche Bitrate oder Zündung aus |
| Fehler im Auto-Fehlerspeicher | Sofort abklemmen. Prüfen, ob `CAN_LISTEN_ONLY 1` und der 120R-Schalter AUS ist |

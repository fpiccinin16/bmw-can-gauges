# Inbetriebnahme – Schritt für Schritt

Vom Schreibtisch bis zur ersten Fahrt. Jeder Schritt hat ein klares «in Ordnung, wenn …».
Geht ein Schritt nicht, erst diesen klären und nicht weitermachen.

Die Firmware ist am PC gebaut und getestet, auf dem echten Board aber noch nicht gelaufen.
Rechne beim ersten Start mit Kleinigkeiten.

## Schritt 0 – Vorbereiten

1. Python und PlatformIO installieren (README, Abschnitt 2).
2. In `src/config.h` das WLAN-Passwort ändern (`WIFI_PASS`, mindestens 8 Zeichen).
3. Am ADS1115-Modul den Lochabstand messen und mit `MOD_HOLE_SPACING` / `MOD_HOLE_EDGE` in
   `cad/gehaeuse.py` vergleichen (23,0 mm und 2,6 mm). Erst dann den Deckel drucken.

## Schritt 1 – Board allein am USB-Kabel

1. DIP-Schalter auf der Rückseite: **CAN 120R auf AUS**.
2. microSD-Karte (FAT32) einstecken.
3. Demo-Firmware aufspielen:
   ```powershell
   pio run -e demo -t upload
   ```
4. In Ordnung, wenn:
   - das SGS-Logo erscheint und nach 2,5 s die Seite «Hauptwerte» mit bewegten Werten kommt,
   - ein Tipp auf die Kopfzeile durch alle fünf Seiten schaltet,
   - auf «Bus-Diagnose» bei Logging ein Dateiname steht (SD-Karte erkannt),
   - das Handy den Hotspot «BMW-Display» findet und `http://192.168.4.1` die Werte zeigt.

Klappt der Upload nicht: BOOT gedrückt halten, RESET kurz drücken, BOOT loslassen, nochmals.
Bleibt bei Logging «keine SD-Karte» stehen, melde dich – die Karte hängt bei diesem Board an
einem Sonderanschluss, das ist der unsicherste Teil der Firmware.

## Schritt 2 – Sensorplatine A2 löten und allein prüfen

1. Nach `bestueckungsplan.pdf` löten. Noch nichts mit dem Board verbinden.
2. Mit dem Multimeter auf Durchgang prüfen – es darf **keinen** Durchgang geben zwischen:
   - Ader 2 (+12 V geschützt) und Masse,
   - Ader 3 (+5 V) und Masse,
   - Ader 12 (3,3 V) und Masse.
3. 12 V vom Netzteil an Ader 1 (Plus) und Ader 7 (Masse) legen. In Ordnung, wenn:
   - an Ader 2 etwa 11,6–11,8 V liegen (12 V minus Diode),
   - an Ader 3 zwischen 4,9 und 5,1 V liegen,
   - das Netzteil fast keinen Strom anzeigt (unter 30 mA) und nichts warm wird.
4. Netzteil verpolt anschliessen (Plus und Minus vertauscht): an Ader 2 darf dann keine Spannung
   liegen. Damit ist der Verpolschutz geprüft.

## Schritt 3 – Alles zusammen am Schreibtisch

1. Verdrahten nach Stromlaufplan Blatt 4: A2 ↔ Klemmenleiste X1, A2 ↔ ADS-Modul, X1 SDA/SCL ↔
   ADS-Modul. Am ADS-Modul ADDR mit GND brücken.
2. Fahrzeug-Firmware aufspielen:
   ```powershell
   pio run -e e90 -t upload
   ```
3. USB abziehen, 12 V vom Netzteil anlegen. In Ordnung, wenn:
   - das Display startet (Stromaufnahme etwa 0,2–0,4 A),
   - auf «Bus-Diagnose» steht «ADS1115: OK» und «I²C-Fehler: 0»,
   - die Kopfzeile rot «keine Daten» zeigt – das ist ohne Auto richtig.
4. Eingänge ohne Sensor prüfen (Werte auf «Bus-Diagnose» oder der Web-Seite ablesen):

   | Test | Erwartet |
   | --- | --- |
   | nichts angeschlossen | Öldruck, Diff-Öl, Diff-Druck, Getriebeöl alle «--» |
   | 2,2 kΩ zwischen Ader 14 (T_DIFF) und Masse | Diff-Öl etwa 23 °C |
   | 180 Ω zwischen Ader 14 und Masse | Diff-Öl etwa 101 °C |
   | dasselbe an Ader 16 (T_GBX) | Getriebeöl gleich |
   | PST-F 1 an +5 V, Masse und Ader 8 (P_OIL), Sensor an der Luft | Öldruck 0,0 bar (±0,1) |
   | derselbe Sensor an Ader 10 (P_DIFF) | Diff-Druck 0,0 bar (±0,1) |

5. Warnung prüfen: 68 Ω zwischen Ader 14 und Masse (entspricht etwa 142 °C). Nach etwa 2 s muss
   auf jeder Seite der rote Balken «DIFFERENTIAL …» erscheinen.

## Schritt 4 – Einbau im Auto

Zündung aus. Nicht an gelb ummantelte Leitungen gehen (Airbag). Das Display so montieren, dass
es die Sicht nicht verdeckt und nicht im Entfaltungsbereich eines Airbags sitzt.

1. **Vorher** mit ISTA den Fehlerspeicher auslesen und speichern.
2. Masse an einen Karosserie-Massepunkt, Klemme 15 über den Sicherungsabgriff mit 2 A.
3. PT-CAN im Fahrerfussraum abgreifen. Belegung im ISTA-Schaltplan nachschlagen. Mit dem
   Multimeter bei Zündung an gegen Masse messen: CAN-H 2,5–3,5 V, CAN-L 1,5–2,5 V.
4. Die Stichleitung zum Display so kurz wie möglich, die zwei CAN-Adern verdrillt.
5. Sensoren einbauen und nach Stromlaufplan Blatt 5 anschliessen. Sensormassen nur an X2 Pin 2,
   nie an Karosserie oder Motor.
6. Zündung an. In Ordnung, wenn die Kopfzeile grün wird und eine Zahl «… fr/s» zeigt.

| Anzeige | Ursache |
| --- | --- |
| rot, «keine Daten» | CAN-H und CAN-L vertauscht, falscher Bus oder Zündung aus |
| grün, aber Werte «--» | diese ID liegt nicht am PT-CAN – Mitschnitt machen (README, Abschnitt 4) |
| RX-Fehler auf «Bus-Diagnose» steigen | Stichleitung zu lang oder schlechter Kontakt |

7. **Nachher** mit ISTA den Fehlerspeicher prüfen. Es dürfen keine neuen Einträge da sein. Falls
   doch: Display sofort abklemmen.

## Schritt 5 – Werte prüfen (Motor läuft, Auto steht)

| Wert | Vergleichen mit | in Ordnung, wenn |
| --- | --- | --- |
| Drehzahl | Drehzahlmesser | gleich |
| Wassertemperatur, Öltemperatur | ISTA-Istwerte | ±2 °C |
| Batterie | Multimeter an der Batterie | ±0,2 V |
| Luftdruck (Bus-Diagnose) | Wetter-App | etwa 940–960 hPa in St. Gallen |
| Öldruck | ISTA-Sollwerte für den N52 | steigt mit der Drehzahl, kalt höher als warm; Motor aus = 0,0 bar |
| Diff-Öl, Getriebeöl | Aussentemperatur bei kaltem Auto | ±3 °C |

## Schritt 6 – Kalibrieren

1. **Gaspedal** (Zündung an, Motor aus): auf «Bus-Diagnose» den Wert «Pedal roh» ablesen –
   einmal losgelassen, einmal ganz durchgetreten. In `src/config.h` als `PEDAL_RAW_ZERO` und
   `PEDAL_RAW_FULL` eintragen, neu aufspielen.
2. **Gänge** (auf der Strasse, Beifahrer liest ab): in jedem Gang bei konstanter Fahrt den Wert
   «1/min pro km/h» ablesen und in `GEAR_RPM_PER_KMH` eintragen.
3. **Warngrenzen** auf der Web-Seite unter «Einstellungen» anpassen, vor allem den Öldruck:
   Die Standardgrenze ist 1,0 bar bei laufendem Motor. Liegt dein Motor warm im Leerlauf nahe
   daran, die Grenze etwas tiefer setzen – sonst erscheint der Warnbalken an jeder Ampel.

## Schritt 7 – Erste Fahrt

- Tempo gegen Tacho oder Handy-GPS vergleichen.
- Beim Bremsen muss die Längsbeschleunigung negativ sein, in Kurven der Punkt im G-Kreis nach
  aussen wandern. Stimmt eine Richtung nicht, melde dich.
- Nach der Fahrt auf der Web-Seite unter «Logs» die Datei herunterladen und in Excel öffnen.
- Nochmals mit ISTA den Fehlerspeicher prüfen.

## Später – Fehlerspeicher am Display (experimentell)

Erst wenn alles andere läuft: `pio run -e e90_diag -t upload`. Zuerst nur «Fehler lesen» im
Stand und mit ISTA vergleichen. Details im README, Abschnitt 5.

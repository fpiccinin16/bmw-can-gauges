# Einkaufsliste – BMW CAN-Display (E90 330i)

Stand 17.11.2026. Passt zum Stromlaufplan (`stromlaufplan.pdf`) und zum Bestückungsplan
(`bestueckungsplan.pdf`). Preise sind Richtwerte aus der Recherche; wo keiner steht, habe ich
keinen geprüft.

## 1. Schon vorhanden

| Teil | Bemerkung |
| --- | --- |
| Waveshare ESP32-S3-Touch-LCD-4.3B | bestellt, Board ohne Gehäuse |
| ADS1115-Modul HW-198B | Lochabstand vor dem Druck des Deckels nachmessen |
| SN65HVD230 (CAN-Transceiver) | wird **nicht** gebraucht – das Board hat den Transceiver eingebaut |

## 2. Sensorplatine A2

| Anzahl | Teil | Bemerkung |
| --- | --- | --- |
| 1 | Lochrasterplatine, mind. 70 × 28 mm | z. B. 5 × 7 cm kaufen und auf 27 × 11 Löcher zuschneiden; 2 Löcher Ø 2,7 mm bohren |
| 1 | Schottky-Diode SB240 (2 A / 40 V, DO-15) | D1. Ein 1N5822 geht auch, braucht aber auf 1,4 mm aufgebohrte Löcher |
| 1 | TVS-Diode P6KE18A | D2 |
| 1 | Elko 470 µF / 35 V, 105 °C, Ø 10 × 16 mm | C1, wird liegend eingelötet (höchstens 17 mm lang) |
| 7 | Keramikkondensator 100 nF / 50 V | C2–C8, ein paar Reserve dazu |
| 2 | Widerstand 10 kΩ, Metallfilm 1 %, 1/4 W | R1, R4 |
| 2 | Widerstand 20 kΩ, Metallfilm 1 %, 1/4 W | R2, R5 – genau 20 kΩ, nicht 22 kΩ |
| 6 | Widerstand 1 kΩ, Metallfilm 1 %, 1/4 W | R3, R6–R10 |
| 2 | DC/DC-Modul 5 V fest (7805-Ersatz, Eingang 5,5–32 V) | U2, eines als Reserve |
| 1 | Versilberter Kupferdraht 0,5–0,6 mm | für die langen Verbindungen auf der Lötseite |
| – | Schaltlitze 0,25 mm², mehrere Farben | Verbindungen A2 ↔ ADS-Modul ↔ Board |
| – | Schaltlitze 0,5 mm², rot und schwarz | A2 → X1 VIN und X1 GND |
| – | Kapton- oder Isolierband | unter dem liegenden DC/DC-Modul |

Tipp: Ein Sortiment Metallfilmwiderstände 1 % und ein Sortiment Keramikkondensatoren kosten je
wenige Franken – vorher prüfen, ob 20 kΩ enthalten ist.

## 3. Sensoren und Anschluss

| Anzahl | Teil | Bemerkung |
| --- | --- | --- |
| 3 | Bosch Motorsport PST-F 1, **0261.544.01F** | 0–10 bar, mit Temperaturfühler, M10×1; ca. 77 € pro Stück. Nicht die ältere Ausführung 0 261 230 340 kaufen (anders belegt) |
| 3 | Gegenstecker Bosch Trapez **F02U.B00.751-01** mit Kontakten und Dichtungen | prüfen, ob er beim Sensor dabei ist |
| 1 | Verteilerblock für den Öldruck am Ölfilterhaus | z. B. BimmerWorld Oil Distribution Block, ca. 84 USD; Passung für den N52 beim Händler bestätigen lassen |
| 1 | Adapter 1/8" NPT (aussen) auf M10×1 (innen) | der Block hat 1/8"-NPT-Anschlüsse, der Sensor M10×1 |
| 1 | T-Stück oder Einschweissmuffe M10×1 für die Differential-Kühlleitung | Grösse nach deiner Leitung, Einbau nach der Pumpe |
| 1 | Adapter für die Getriebe-Ablass- oder Einfüllschraube auf M10×1 | Gewinde am eigenen Getriebe nachmessen |

Der PST-F 1 dichtet über einen Konus am Gewinde. Die Adapter brauchen den passenden Sitz
(Bosch-Massbild) – sonst mit dem Lieferanten des Adapters klären, wie gedichtet wird.

## 4. Kabel und Stecker

| Menge | Teil | Wofür |
| --- | --- | --- |
| 2 m | Leitung 4 × 0,5 mm² | W1: Klemme 15, Masse, CAN-H, CAN-L (CAN-Adern verdrillen) |
| 1,5 m | Leitung 8 × 0,25 mm² geschirmt | W2: Verteiler X2 → Display |
| 2,5 m | Leitung 3 × 0,25 mm² geschirmt, für den Motorraum (mind. 105 °C) | W3: Motoröl-Sensor |
| 5 m | Leitung 4 × 0,25 mm² geschirmt | W4: Differential-Sensor |
| 2,5 m | Leitung 2 × 0,25 mm² geschirmt | W5: Getriebe-Sensor |
| 1 | Steckverbinder Deutsch DT 8-polig, Stecker + Buchse mit Kontakten und Keilen | Verteiler X2 |
| 6 | Lötverbinder (Schrumpfschlauch mit Lotring) oder Doppel-Crimphülsen | +5 V, Masse und Schirme vor X2 zusammenführen |
| 1 | Sicherungsabgriff (Add-a-Fuse) + Flachsicherung 2 A | Sicherungstyp im Sicherungskasten vorher ansehen |
| 1 | Ringkabelschuh für den Massepunkt | Schraubengrösse am Massepunkt ansehen |
| 2 | Abzweigverbinder für 0,35–0,5 mm² oder Löten + Schrumpfschlauch | Abgriff am PT-CAN |
| – | Aderendhülsen 0,25 und 0,5 mm² | für die grüne Klemmenleiste |
| – | Gewebeschlauch oder Wellrohr, Schrumpfschlauch, Kabelbinder, Durchführungstülle | Verlegung, Spritzwand |

Die Längen sind geschätzt – vor dem Bestellen im Auto mit einer Schnur nachmessen.

## 5. Gehäuse

| Anzahl | Teil | Wofür |
| --- | --- | --- |
| – | PETG, für den Sommer besser ASA | Gehäuse, Deckel, Kugelkopf |
| 4 | Einschmelzmutter M3 (Ø 4,0 × 6 mm) + Senkkopfschraube M3 × 10 | Deckel |
| 2 | Einschmelzmutter M4 + Schraube M4 × 8 | Kugelkopf |
| 2 | Einschmelzmutter M2,5 (Ø 3,5 × 5 mm) + Schraube M2,5 × 6 | Sensorplatine A2 |
| 2 | Einschmelzmutter M2 (Ø 3,2 × 4 mm) + Schraube M2 × 6 | ADS1115-Modul |
| 1 | Kabelverschraubung M20 × 1,5 mit Gegenmutter und Zweifach-Dichteinsatz | W1 und W2 |
| – | Moosgummi- oder Silikonpads 1,5 mm, selbstklebend | Niederhalter |
| 1 | Handyhalter mit 17-mm-Kugelaufnahme | Befestigung im Auto |

## 6. Sonstiges

| Teil | Wofür |
| --- | --- |
| microSD-Karte bis 32 GB, FAT32 | Logging |
| USB-C-Kabel mit Datenleitungen | Flashen |
| Labornetzteil oder 12-V-Netzteil (1 A reicht) | Test am Schreibtisch |
| Testwiderstände 68 Ω, 180 Ω und 2,2 kΩ | Temperatur-Eingänge und Warnung ohne Sensor prüfen |

## 7. Werkzeug

Lötkolben mit feiner Spitze, Multimeter, Schieblehre, Seitenschneider, Abisolierzange,
Crimpzange für die Deutsch-DT-Kontakte und die Bosch-Kontakte, Heissluft für Schrumpfschlauch,
Lötkolben-Aufsatz oder Lötspitze für die Einschmelzmuttern.

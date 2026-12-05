# Einkaufsliste – rundes CAN-Display F20

Stand 23.11.2026. Passt zu `schaltplan.pdf`. Zwei Varianten:

- **A – Waveshare ESP32-S3-Touch-LCD-2.8C**: 2,8", 480 × 480, rund, Ø ca. 96 mm, nur Touch.
  Pinbelegung dokumentiert, 3,3 V am Stecker, dazu Beschleunigungssensor, Uhr und Summer.
- **B – Elecrow CrowPanel 2.1" Rotary**: 2,1", 480 × 480, rund, 79 × 79 mm, Drehregler und Touch.
  Stecker-Pins undokumentiert, daher Pin-Check und ein eigener 3,3-V-Regler.

Preise sind Richtwerte aus der Recherche.

## 1. Display (eines davon, oder beide zum Vergleichen)

| Var. | Teil | Preis | Bemerkung |
| --- | --- | --- | --- |
| A | Waveshare **ESP32-S3-Touch-LCD-2.1** (Flat Touch Panel) – **passt zum Halter in `cad/`** | ca. 33 USD | Die 2.5D-Version (2.1B) hat ein anderes Glas, der Halter ist für die flache gezeichnet |
| A | Waveshare **ESP32-S3-Touch-LCD-2.8C**, Ausführung **mit Touch** | ca. 33–40 USD | Es gibt auch eine Version ohne Touch, die nicht nehmen |
| B | Elecrow **CrowPanel 2.1inch-HMI ESP32 Rotary Display 480×480** | ca. 36–44 USD | Nicht das 1,28"-Modell verwechseln |

## 2. Schon vorhanden (aus dem E90-Projekt)

| Teil | Bemerkung |
| --- | --- |
| SN65HVD230-CAN-Modul (U3) | Beim E90 nicht gebraucht. 120-Ω-Widerstand auf dem Modul (SMD «121») auslöten |
| DC/DC-Synchron-Buck 5 V, 5,5–32 V, 1 A, 7805-Ersatz (U1) | **bestellt** (5 Stück). 3 Pins, Pinfolge am Aufdruck ablesen. Im Halter liegend einbauen (Pins abwinkeln) |

## 3. Versorgung und Schutz

| Anzahl | Teil | Var. | Bemerkung |
| --- | --- | --- | --- |
| 1 | Add-a-Fuse passend zum Sicherungskasten des F20 | A+B | Grösse (Mini/Mikro) am Auto nachsehen; dazu Flachsicherung 1 A |
| 1 | Schottky-Diode SB240 (2 A / 40 V) | A+B | D1, Verpolschutz |
| 1 | TVS-Diode P6KE18A | A+B | D2 |
| 1 | Elko 470 µF / 35 V, 105 °C | A+B | C1 |
| 2 | Keramikkondensator 100 nF / 50 V | A+B | C2, C3 |
| 1 | AMS1117-3.3-Modul | **nur B** | U2, 3,3 V für den Transceiver |
| 1 | USB-C-Stecker (male) mit Schraubklemmen | 2.8C, B | X1, nimmt die 5 V vom DC/DC auf. **Nicht nötig für das 2.1" im Halter** (5 V über den 12-pol. Stecker) |
| 1 | Kurzes USB-C-Kabel (C auf C, ca. 15–30 cm) oder gewinkelt | 2.8C, B | X1 → Display |

Viele Teile davon liegen nach der E90-Bestellung eventuell schon als Reserve da.

## 4. Kabel und Kleinteile

| Menge | Teil | Bemerkung |
| --- | --- | --- |
| 2 m | Leitung 4 × 0,5 mm² | W1: Klemme 15, Masse, CAN-H, CAN-L (CAN-Adern verdrillen) |
| 1 | Gegenstecker zum UART-Stecker des Displays, mit Litzen | Prüfen, ob beim Board ein Kabel beiliegt. Typ am Board ablesen (Elecrow: ZX-MX 1,25 mm, 4-polig) |
| 1 | Lochrasterplatine ca. 5 × 7 cm | für U1, D1, D2, C1–C3 (und U2) |
| – | Schrumpfschlauch, Lötverbinder | Abgriff am PT-CAN |
| – | Filament für das Gehäuse | Halter wird gedruckt, sobald das Board feststeht |

## 5. Zum Messen (falls nicht vorhanden)

| Teil | Wofür |
| --- | --- |
| LED + 1-kΩ-Widerstand | Pin-Check bei Variante B, ein Multimeter geht auch |
| ENET-Kabel | Referenzwerte für die Zuordnung der CAN-Nachrichten |

## Noch offen

- Abgriffpunkt PT-CAN am F20 mit dem ISTA-Schaltplan bestätigen.
- Welche Sicherung im F20 nur mit Zündung Strom führt: mit Multimeter suchen.
- Variante A: Die Waveshare-Seite nennt keinen Eingangsspannungsbereich, darum Versorgung über USB-C
  mit 5 V aus dem DC/DC-Modul.

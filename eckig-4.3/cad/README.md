# Gehäuse – Waveshare ESP32-S3-Touch-LCD-4.3B (Board ohne Original-Gehäuse)

Parametrisch in `gehaeuse.py` (CadQuery), aufgebaut auf den **Waveshare-Massbildern**.
Fertige Dateien in `export/`: STL zum Drucken, STEP für Fusion 360.

| Teil | Grösse | Zweck |
| --- | --- | --- |
| `gehaeuse` | 125 × 96 × 56 mm | Rahmen mit Frontlippe, Blendschutz, Seitenfenster links |
| `deckel` | 125 × 96 × 36 mm | Rückdeckel mit Niederhaltern, M20-Kabelverschraubung, Domen für ADS1115-Modul und Lochrasterplatine, Lüftung, M4-Dome |
| `kugelkopf` | 46 × 17 × 29 mm | 17-mm-Kugel für handelsübliche Auto-Handyhalter |

## Verwendete Board-Masse

| Mass | Wert |
| --- | --- |
| Glas/Modul | 112,4 × 75,1 mm, Ecken R4 |
| Gesamttiefe inkl. Klemmenleiste | 18,0 ± 0,3 mm (Gehäuse rechnet mit 18,3) |
| Glas + LCD bis Platine | 4,8 mm |
| Aktive Fläche | 95,54 × 54,36 mm, 8,43 mm vom linken und oberen Rand |
| Platine | 104 × 56 mm, mittig, ca. 3,1 mm unter der Glasoberkante |
| Seitlich links (ab Platinenoberkante) | SD 17,45 · USB-C 33,5 · BOOT +11,1 · RESET +7,5 mm |
| Klemmenleiste | 16 × 3,5 mm, erste Klemme 26,3 mm ab Platinenrand, Adern von hinten, Schrauben unten |

## Aufbau

- **Front:** Das Fenster entspricht der aktiven Fläche + 0,6 mm. Die Lippe deckt den schwarzen
  Glasrand ab (oben/seitlich ca. 7,8 mm, unten ca. 11,7 mm) und hält das Board vorne.
- **Seitenfenster links:** SD-Karte, USB-C, BOOT und RESET bleiben bei geschlossenem
  Gehäuse erreichbar – Karte wechseln und flashen ohne Aufschrauben.
- **Kabel nach hinten:** Die Adern werden von hinten in die Klemmen gesteckt und laufen direkt
  zur Kabelverschraubung im Deckel hinter der Klemmenleiste. Hinter dem Board sind 20 mm Platz
  für abisolierte Adern, Biegeradius und die Gegenmutter der Verschraubung.
- **Kabelverschraubung M20 × 1,5 mit Zweifach-Dichteinsatz:** ein Loch für das Hauptkabel
  (Strom/CAN), eins für das Sensorkabel vom Verteiler unter der Mittelkonsole.
- **ADS1115-Modul HW-198B (links aussen, von hinten gesehen):** zwei Dome 6 mm hoch mit
  M2-Einschmelzmuttern, Lochabstand 23,0 mm, Lochmitte 2,6 mm von der Längskante ohne Stiftleiste.
  Die Stiftleiste zeigt nach unten Richtung Kabelverschraubung. M2-Schrauben in den Ø-3-Löchern des
  Moduls geben ±0,5 mm Spiel. **Lochlage vor dem Druck nachmessen** und bei Bedarf
  `MOD_HOLE_SPACING` / `MOD_HOLE_EDGE` in `gehaeuse.py` anpassen.
- **Lochrasterplatine (rechts daneben):** zwei Dome 9 mm hoch mit M2,5-Einschmelzmuttern, Abstand 60 mm,
  für eine Platine 70 × 28 mm (27 × 11 Löcher) mit 5-V-Modul, Schutzbeschaltung, Teilern und Filtern.
  Bohrungen Ø 2,7 mm auf der Mittellinie, je 5 mm vom Rand. Die Platine liegt 1 mm über den M4-Domen.
  Bestückung: `docs/bestueckungsplan.pdf`. Bauteile dürfen höchstens 16 mm hoch sein – Elko und
  5-V-Modul deshalb liegend einlöten.
- **Reihenfolge:** Adern zuerst am Board anklemmen (Schrauben sind unten an der Klemmenleiste),
  dann das Board von hinten ins Gehäuse legen und den Deckel mit der Verschraubung aufsetzen.
  Tipp: Kabel vorher durch die Verschraubung im Deckel fädeln.
- Falls deine Klemmen die Adern doch von unten aufnehmen: `TERMINAL_ENTRY = "unten"` setzen,
  dann gibt es einen 14-mm-Kabelkanal unter dem Board.
- **Niederhalter am Deckel:** drücken nur auf die Modulrückseite, wo keine Platine liegt:
  L-Winkel in den oberen Ecken (3,1 mm Rand über und 4,2 mm Rand neben der Platine),
  ein Block unten rechts (freie Fläche neben der Klemmenleiste) und ein Steg unten links.
  Auf jede Kontaktfläche ein Moosgummi-/Silikonpad 1,5 mm (wird 0,5 mm gedrückt).
- **Verschraubung:** 4 Schrauben, 2 oben und 2 unten in den 10 mm dicken Wänden, nicht in den Ecken.

## Kaufteile

- 4 × M3-Einschmelzmutter (Bohrung Ø 4,0 × 6 mm, mit Pilotloch Ø 3,2 × 6 mm darunter)
- 4 × M3 × 10 Senkkopf
- 2 × M4-Einschmelzmutter (Dome im Deckel, von innen) + 2 × M4 × 8
- 1 × Kabelverschraubung M20 × 1,5 (Kunststoff, mit Gegenmutter) + Zweifach-Dichteinsatz passend zu den Kabeldurchmessern
- 2 × M2,5-Einschmelzmutter + 2 × M2,5 × 6 für die Sensorplatine, Lochraster 70 × 28 mm
- 2 × M2-Einschmelzmutter (Bohrung Ø 3,2 × 4 mm) + 2 × M2 × 6 für das ADS1115-Modul HW-198B
- Moosgummi-/Silikonpads selbstklebend, 1,5 mm
- Kabel: W1 4 × 0,5 mm² (Plus, Masse, CAN-H, CAN-L verdrillt), W2 8 × 0,25 mm² geschirmt (Sensoren) – siehe `docs/stromlaufplan.pdf`

Alternativ `SCREW_MODE = "schraube"`: Kunststoff-Schneidschrauben 3,0 × 12 mm ohne Muttern.

## Druck (PETG)

| Teil | Ausrichtung | Stützen |
| --- | --- | --- |
| Gehäuse | offene Rückseite unten, Front oben | keine |
| Deckel | glatte Aussenseite unten, Niederhalter nach oben | keine |
| Kugelkopf | Platte unten | Baumstützen nur unter der Kugel |

Schicht 0,2 mm, 4 Wände, 30 % Gyroid, Düse 235–245 °C, Bett 75–80 °C.
Tipp: Zuerst nur die Front (ca. 8 mm) drucken und die Passform des Glases prüfen.

## Hitze

PETG wird ab ca. 75–80 °C weich. Nicht oben auf dem Armaturenbrett in der Sonne montieren;
für den Dauereinsatz im Sommer in ASA drucken (gleiche Datei).

## Hinweis

Die Masse gelten für das Board **ohne** Waveshare-Gehäuse. Für die Version mit Original-Gehäuse
(116,3 × 79 × 18,9 mm, 2 × M4 hinten im Abstand 75 mm) braucht es nur einen Halter – sag Bescheid.

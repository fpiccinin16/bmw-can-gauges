# Halter Waveshare 2.1" (F20, passt auch im E90)

Masse aus dem Waveshare-Massbild (Flat Touch Panel Version):

- Glas Ø 75,00 mm, aktive Fläche Ø 53,28 mm, Platine Ø 66,00 mm.
- 4 Befestigungslöcher mit M2-Gewinde: Abstand oben–unten 40,70 mm laut Massbild. Die seitlichen
  Abstände (oben ca. 59,8 mm, unten ca. 35,8 mm) habe ich aus dem Bild abgeleitet, ± 0,5 mm.
- Alle Stecker sitzen am Platinenrand und zeigen nach aussen.

Vorschau: `../docs/halter_vorschau.png` · 3D zum Drehen: `../docs/halter_3d.html` · Was kommt wo hin: `../docs/bauteile_im_halter.png`

## Teile (`export/*.stl` und `*.step`)

| Teil | Funktion |
| --- | --- |
| `gehaeuse` | Rundes Gehäuse Ø 81 mm, Frontlippe mit Fenster Ø 54,3 mm, Sonnenblende oben, 3 Laschen für die Deckelschrauben, Tasche für den 12-pol. Stecker |
| `deckel` | Rückdeckel mit 4 Pfosten, an die das Board geschraubt wird; Schnapp-Halter für das CAN-Modul (WCMCU-230) und den DC/DC, Kabelverschraubung M12, 2 × M4 für den Adapter |
| `gopro_adapter` | Wird auf den Deckel geschraubt, 2 Finger nach GoPro-Mass |
| `lueftungsclip` | Klemmt auf eine Lamelle der Düse, Stütze unten gegen die Düse, 3 Finger |

Das Gelenk ist GoPro-kompatibel: Display mit einer M5-Schraube neigen. Statt des Clips passen auch gekaufte
GoPro-Halter. Der Lochabstand am Deckel (30 mm, M4) ist derselbe wie beim E90-Kugelkopf.

## Anschluss: alles über den 12-poligen Stecker

Der 12-pol. Stecker (Nr. 12, oben links auf der Rückseite) hat alles, was das Display braucht:

| Pin | Signal | an |
| --- | --- | --- |
| 1 | GND | Masse |
| 2 | VBus 5 V | +5 V vom DC/DC-Wandler (statt USB-C-Kabel) |
| 6 | 3V3 | SN65HVD230 3V3 |
| 9 | TXD (GPIO 43) | SN65HVD230 CTX |
| 10 | RXD (GPIO 44) | SN65HVD230 CRX |

So reicht ein Kabel, und im Gehäuse braucht es keinen Platz für einen USB-C-Stecker. Am Platinenrand gibt
es nur 4,5 mm bis zum Glasrand, ein USB-C-Stecker mit Kabel würde nicht ins Gehäuse passen.

**Vorher prüfen:** Board per USB an den PC, dann zwischen Pin 1 und Pin 2 messen. Zeigt das Multimeter
gleich viel wie am USB (ca. 5,0 V), liegt Pin 2 direkt auf der USB-Spannung und darf so gespeist werden.
Sind es nur ca. 4,6 V, sitzt eine Diode dazwischen. Dann bitte melden, dann ändere ich das.

Den USB-UART-Anschluss im Auto nicht belegen, sonst sind GPIO 43/44 belegt.

## Vor dem Druck messen

| Wert in `halter.py` | Annahme | Was messen |
| --- | --- | --- |
| `PCB_BACK` | 10,8 mm (gemessen 3.12.2026) | Glasvorderseite bis Oberkante der Messing-Gewindebuchse am Befestigungsloch (darauf liegen die Pfosten) |
| `COMP_H` | 5,0 mm | Höchstes Bauteil auf der Rückseite (USB-C, SD-Slot, Stecker) |
| `HOLE_TOP_X`, `HOLE_BOT_X` | 29,9 / 17,9 mm | Halber Lochabstand oben / unten (Mitte–Mitte mit der Schieblehre) |
| `POCKETS` | 139°, 20 mm breit | Tasche für den 12-pol. Stecker samt Gegenstecker und Adern |
| `SLAT_T` | 2,5 mm | Dicke der Lamelle in der Düse |
| `CLIP_L`, `SUPPORT_L` | 20 / 18 mm | Wie tief der Clip greifen kann, Abstand bis zur Auflage unten |
| `YAW` | 15° | Drehung zum Fahrer; falls falsch herum, Vorzeichen umdrehen |

Am wichtigsten ist `PCB_BACK`: Davon hängt ab, ob das Glas sauber an der Lippe anliegt. Ein 1-mm-Moosgummiring
gleicht ± 0,5 mm aus.

## Drucken

| Teil | Lage | Hinweis |
| --- | --- | --- |
| Gehäuse | Rückseite (offene Seite) auf dem Bett | Stützen nur unter der Frontlippe (Baumstützen, innen) |
| Deckel | Aussenseite auf dem Bett | ohne Stützen |
| GoPro-Adapter | auf der Seite, Finger flach auf dem Bett | Fasern laufen dann längs durch die Finger |
| Lüftungsclip | auf der Seite | ohne Stützen oder nur unter der Stütze |

Material **ASA oder PETG**, nicht PLA (verformt sich im Auto). 4 Wände, 30 % Füllung.

## Kleinteile

| Anzahl | Teil |
| --- | --- |
| 4 | Schraube M2 × 8 (Board an die Pfosten, das Board hat M2-Gewinde) |
| 3 | Einschmelzmutter M2,5 (Ø 3,5, L 5) + Senkschraube M2,5 × 8 (Deckel an die Laschen) |
| 2 | Einschmelzmutter M4 (Ø 5,6, L 6) + Schraube M4 × 8 (Adapter) |
| 1 | Schraube M5 × 20 mit Mutter oder GoPro-Rändelschraube (Gelenk) |
| 1 | Kabelverschraubung M12 × 1,5 (PG7), Kabel 3–6,5 mm |
| 1 | Moosgummiring 1 mm, aussen Ø 75, innen Ø 56 (aus einem Bogen schneiden), zwischen Glas und Lippe |
| 1 | Gegenstecker für den 12-pol. Stecker mit Litzen (Typ und Raster am Board ablesen, eventuell liegt ein Kabel bei) |
| – | Filz- oder Moosgummistreifen in die Clip-Backen (kein Klappern, schont die Lamelle) |

## Aufbau

1. Einschmelzmuttern setzen: M2,5 in die Gehäuselaschen, M4 und M2,5 in den Deckel.
2. CAN-Modul in den Schnapp-Halter drücken, DC/DC ebenfalls einschnappen; D1/D2 fliegend mit Schrumpfschlauch. Kabel durch die Verschraubung.
3. Board mit 4 × M2 von hinten durch die Pfosten an den Deckel schrauben, 12-pol. Stecker einstecken.
4. Moosgummiring in die Frontlippe legen. Deckel mit Board von hinten ins Gehäuse schieben, dabei läuft
   der Stecker in der Tasche. Deckel festschrauben.
5. Adapter an den Deckel, Clip mit M5 anschrauben, Neigung einstellen, festziehen.
6. Clip auf eine Lamelle der linken Düse schieben, Stütze liegt unten auf.

Zum Aufspielen neuer Firmware reicht das USB-C-Fenster im Gehäuse (oder das Update übers Handy).

## Flache Variante (6.12.2026, Standard in `halter.py`)

Nur Display + USB-C (Betrieb über den MHD-Adapter). Gehäuse 19,8 mm tief, Clip direkt am Deckel, fester Winkel
15° zum Fahrer (Display rechts vom Fahrer an der mittleren Düse; `YAW = -15`, bei falscher Richtung Vorzeichen
umdrehen). Teile: `export/gehaeuse_flach.stl`, `export/deckel_flach.stl`. Vorschau: `../docs/halter_flach_*.svg`.
Für die frühere Variante mit CAN-Modul, DC/DC und GoPro-Gelenk `VARIANTE = "gopro"` setzen.

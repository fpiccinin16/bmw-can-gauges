# F20 M135i (N55) – DME-Kennungen über MHD-WLAN (4.12.2026)

Verbindung: MHD Universal WiFi Adapter, Gateway 192.168.4.1:6801 (HSFZ), DME = 0x12. Nur UDS 0x22.
Achtung: Der Adapter erlaubt nur EINE TCP-Verbindung. Abgebrochene Python-Prozesse blockieren sie
(Desktop Commander beendet den Kindprozess nicht) -> python-Prozesse immer explizit beenden.
Unbekannte DIDs antworten mit NRC 0x31 in ~30 ms, gültige in ~30–50 ms.
Genormte OBD-DIDs 0xF4xx: alle NRC 0x31 (nicht über UDS verfügbar).

## Kandidaten aus beobachtung_1.csv (Leerlauf / 2× Drehzahl halten / Gasstösse) – NICHT bestätigt

| DID | Verhalten | Vermutung |
| --- | --- | --- |
| 4807 (2 B) | Leerlauf ~2650, gehalten ~10500 / ~13900 | Drehzahl × 4 (?) |
| 4600/4601/4602 | steigen mit Drehzahl | Last / Luftmasse (?) |
| 4612, 4614 | sinken auf ~die Hälfte bei Drehzahl ohne Last | Saugrohrdruck (?) |
| 4300, 4303, 4402, 4408/4420, 4425, 4806, 4650 | steigen langsam beim Warmlaufen | Temperaturen (?) |
| 480D/4810 ~1279, 4704 ~4100, 4653 ~3300 | fast konstant | evtl. Umgebungsdruck (?) |

Skalierungen erst mit Referenz (MHD-App / ISTA) festlegen.

## Zuordnungen nach Messfahrten (5.12.2026)

| DID | Wert | Grundlage |
| --- | --- | --- |
| 4807 | Drehzahl, Rohwert / 4 | Leerlauf 2658 ≈ 664 U/min gegen Drehzahlmesser – bestätigt |
| 4300 | Kühlmittel, x × 0,75 − 48 °C | Kaltstart: steigt schneller, regelt warm bei ~100–102 °C (Kennfeldthermostat) |
| 4408 | Öl, x / 10 °C | Kaltstart: folgt langsamer und gleichmässig; 4402/4420 laufen identisch |
| 4AB1 | Tempo, x / 100 km/h (vorläufig) | 0 im Stand, 70–109 beim Fahren |
| 480A | Kilometerstand (4 Byte) | stimmt mit dem Kombi überein |
| 4704 | Druck vor Drosselklappe? | ~4100 konstant, steigt unter Last – mit Volllast prüfen |
| 4806 | Ansaugluft? | steigt langsam (x × 0,75 − 48 = 16–35 °C) |
| 4A0E | Aussentemperatur? | 58–60 bei Kombi +5,5 °C |
| 4A85 / 4A9D | Lambda? | /32768 ≈ 1,01–1,06 |

## Weitere Steuergeräte (Scan 5.12.2026)

- 0x18 Getriebe: 209 Kennungen in 4000–4FFF und D000–DFFF, u. a. Statustexte («6.Gang», «WKgeoeffnet», «NichtGetreten»). Getriebeöltemperatur noch nicht zugeordnet (Kandidat 4301).
- 0x19 VTG: 21 Kennungen in 4000–463F, Software-Kennungen «ATC350 …» in 4100–4105.
- 0x1C: 37 Kennungen in D000–DFFF, teils Gleitkommazahlen (vermutlich Allrad-Momentenverteilung).

## Messfahrt 6.12.2026 (warm, ohne Volllast)

- Tempo 4AB1: Tacho 50 km/h = Rohwert 6600 -> Faktor 0,00758 (statt /100).
- Getriebe 0x18: 4004 = Gang als Text («1.Gang» … «8.Gang», «R-Gang»), 4003 = Wandlerkupplung, 4416 = Bremse,
  4418 = Fahrtrichtung. Getriebeöl-Kandidaten DA25 (bester), DA12, DA26 – Offset beim Kaltstart prüfen.
- VTG 0x19: 4003 und 4002 (Byte 0–1) stehen bei konstanter Fahrt auf 2500 (Kupplung offen), steigen beim
  Beschleunigen bis ~2800.
- Ladedruck-Kandidaten (steigen beim Beschleunigen): 4A24, 4A2D, 4A2F, 4A06. 4704 steigt nicht mit Last.
- Fehlerspeicher: alle Einträge Status 0x40/0x50 (Test nicht abgeschlossen) -> keine Fehler.

## Kaltstart 6.12.2026 (Zündung an ohne Motor am Anfang und Schluss, Kombi +7,0 °C -> -2,5 °C)

- 4204 = Aussentemperatur x*0,75-48: 6,8 °C / -3,0 °C – bestätigt.
- 4609 = Bordspannung /10 V: 13,0–13,4 aus, 14,6–14,8 läuft, 15,6 beim Rekuperieren (460C gleicher Verlauf, x*0,025).
- 480C = Drosselklappe (bewegt sich mit dem Gaspedal bei stehendem Motor, 0 -> 6376), /64 = %. Kein Saugrohrdruck!
- 4436 bei stehendem Motor nur 1000–1275 -> kein Drucksensor (eher Soll-/Lastwert). Echter Saugrohr-/Ladedrucksensor fehlt noch.
- Getriebe DA25 x-48 °C (24 °C kalt, 107 °C warm).

## Saugrohrdruck gefunden (6.12.2026)

- Scan DME 5000-5FFF: 395 Kennungen (scan_12_5000_5FFF.csv), davon 128 veränderlich.
- Kurzfahrt mit allen 380 (beobachtung_5xxx_fahrt.csv) war zu langsam (jeder Wert nur alle ~13 s).
- Standtest mit den 128 (stand_saugrohr.csv): Leerlauf, 5x Gasstoss mit schlagartigem Loslassen, Motor aus + Zündung an.
- **5813 (1 Byte) = Saugrohrdruck nach der Drosselklappe**: Leerlauf 21-22, Gas weg 15-16, Motor aus 81 (Umgebung),
  Fahrt max. 164. Faktor 0,94 bar / 81 = 0,0116 bar (vorläufig). 58BC verhält sich gleich.
- 4436 x 0,000367 = vermutlich Ladedruck vor der Drosselklappe: Leerlauf 0,93, Vollgas 1,90-1,96 bar abs.
  Höchstwert passt zu 5813 (164 x 0,0116 = 1,90).
- 5769 ist kein Druck (steigt im Schub mit der Drehzahl).

## Weitere Kandidaten aus Fahrt + Standtest (6.12.2026)

- **59F3 = Lambda x0,001** (vorläufig): Leerlauf pendelt 0,98-1,08, Vollgas 0,86-0,88, Motor aus 1,200. 59F7 gleich.
  Anzeige als AFR (x14,7).
- Raildruck-Kandidaten 58EF/58F0 (Leerlauf ~18100, Last bis ~39600, bleibt nach Motor aus bei ~20000). Skalierung offen.
- Öldruck-Kandidat 5837 (Leerlauf 18092, steigt mit Drehzahl bis 39987, Motor aus 0) - evtl. Sollwert.
- Gaspedal noch nicht eindeutig (Test: Motor aus, Zündung an, Pedal langsam durchdrücken).

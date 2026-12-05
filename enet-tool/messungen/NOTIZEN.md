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

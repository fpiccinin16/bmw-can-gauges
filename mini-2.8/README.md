# BMW Mini-Display – Pixel-GUI auf dem 2,8"-Board

Eigenständige Demo, unabhängig von `bmw-can-display`. Zeigt die Pixel-Oberfläche mit simulierten
Werten auf dem 2,8"-Board **ES3C28P** (HZWDONE, ESP32-S3 N16R8, ILI9341V 320 × 240, Touch FT6336G).
Kein CAN, keine Sensoren.

Vorschau: `docs/vorschau.png`

- 3 Seiten: Hauptwerte, Fahrdaten, G-Kraft. **Tipp irgendwo auf den Bildschirm = nächste Seite.**
- Öltemperatur startet kalt (blau) und wärmt in ~45 s auf.
- Das Getriebeöl wird in der Demo alle ~80 s kurz zu heiss: roter Warnbalken oben.

## Aufspielen mit Doppelklick (empfohlen)

1. Board per USB-C an den PC.
2. `aufspielen.bat` doppelklicken. Das Script installiert esptool (braucht Python 3) und spielt
   `bmw_mini_28_komplett.bin` auf. Klappt es nicht: BOOT gedrückt halten, RESET kurz drücken,
   BOOT loslassen und nochmals starten.
3. Am Ende RESET drücken.

## Aufspielen im Browser (Chrome oder Edge)

Zum Beispiel mit https://web.esphome.io → Connect → Port wählen → Install → Datei
`bmw_mini_28_komplett.bin` wählen. Webseiten dieser Art ändern sich gelegentlich; das Script oben
ist unabhängig davon.

## Aufspielen mit PlatformIO

```powershell
cd Dokumente\bmw-mini-28
pio run -t upload
```

## Wenn etwas nicht stimmt

| Problem | Lösung in `src/main.cpp` |
| --- | --- |
| Farben wie ein Negativ | `LCD_INVERT` auf `false` |
| Orange erscheint blau | `LCD_RGB_ORDER` auf `true` |
| Bild steht auf dem Kopf | `LCD_ROTATION` auf `3` |
| Bildschirm bleibt dunkel | Board einmal vom USB trennen; serielle Ausgabe mit `pio device monitor` ansehen |

Danach neu bauen (`pio run -t upload`).

Pinbelegung aus https://www.lcdwiki.com/2.8inch_ESP32-S3_Display, Einstellungen der Init-Sequenz
des Herstellers (Inversion an, BGR). Am echten Board noch nicht getestet.

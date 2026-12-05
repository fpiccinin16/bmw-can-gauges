# Firmware rundes Display

PlatformIO-Projekt für das Waveshare ESP32-S3-Touch-LCD-2.1 (ESP32_Display_Panel v1.0.4 mit der Board-Konfiguration
`BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_2_1`, LVGL 8.4). Am 3.12.2026 auf dem echten Board geprüft: Display und Touch (CST820, ID 183) starten.

| Umgebung | Datei in `../firmware_bin/` | Zweck |
| --- | --- | --- |
| `demo` | `rund_demo.bin` | Schreibtisch: simulierte Werte, CAN aus |
| `mhd` | `rund_mhd.bin` | F20 über den MHD-WLAN-Adapter (nur lesen), Messprotokoll, Fehlerspeicher |
| `e90` | `rund_e90.bin` | E90: PT-CAN nur mitlesen, Signale aus opendbc (`src/decoder_e90_rund.cpp`) |
| `f20` | `rund_f20.bin` | F20: CAN nur mitlesen (GPIO 44), Werte «--» bis die F20-IDs bekannt sind; Frames über USB |

Aufspielen (komplettes Image ab 0x0): `python -m esptool --chip esp32s3 --port COMx write-flash 0x0 rund_demo.bin`

**CAN-Sicherheit:** CTX des SN65HVD230 fest an 3,3 V, nicht an GPIO 43 – der ROM-Bootloader gibt beim Start Text auf GPIO 43 aus.

| Datei | Inhalt |
| --- | --- |
| `src/ui_rund.h/.cpp` | Runde Oberfläche 480 × 480 (LVGL 8): Bogen-Skala aus Punkten, grosser Wert, zwei kleine Werte |
| `src/fonts/font_r_*.c` | Punktmatrix-Schriften xs / s / m / xl, erzeugt mit `tools/gen_pixelfont.py` |
| `tools/sim_rund_main.cpp` | Host-Simulator für die Vorschaubilder (`../docs/gui_rund_vorschau.png`) |

## Seiten

Siehe `../README.md`. Kanäle: `src/kanaele.h`, Seitentabelle `SEITEN` und Skalen `INFO` in `src/ui_rund.cpp`.

## Farben und Warnungen

- Orange = normal, blau = noch kalt (Öl < 70 °C, Kühlmittel < 60 °C), rot blinkend = Warnung.
- Warnschwellen: Öl 130 °C, Kühlmittel 115 °C, Ladedruck 1,5 bar (in `ui_rund.cpp`, Tabelle `INFO`).
- Dunkelrote Punkte auf der Skala zeigen den Warnbereich, dunkelblaue den Kaltbereich.
- Fehlt ein Wert: «--». Ohne CAN-Daten: «KEIN CAN» oben in Rot.

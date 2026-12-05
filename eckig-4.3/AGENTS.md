# Regeln für KI-Agenten in diesem Projekt

Dieses Projekt läuft in einem echten Auto am CAN-Bus. Fehler können Fehlerspeichereinträge
oder Fehlfunktionen von Steuergeräten verursachen.

1. `CAN_LISTEN_ONLY` in `src/config.h` bleibt `1`. Nie ändern, ausser der Nutzer verlangt es
   ausdrücklich für UDS-Abfragen.
2. Nie Code schreiben, der CAN-Frames sendet (`twai_transmit`), ausser der Nutzer verlangt es
   ausdrücklich. Auch nicht „zum Testen“. Einzige Ausnahme (vom Nutzer gewünscht):
   `src/diag/dtc.cpp` über `can_transmit()`, nur bei `DIAG_ENABLED`, nur während einer vom
   Nutzer ausgelösten Fehlerspeicher-Abfrage, danach sofort zurück auf Listen-only.
3. Der TWAI-Treiber wird immer mit `TWAI_MODE_LISTEN_ONLY` installiert, solange Punkt 1 gilt.
4. Signal-IDs und Skalierungen nie erfinden. Nur aus opendbc, eigenen Mitschnitten oder
   Angaben des Nutzers übernehmen und die Quelle im Kommentar nennen.
5. LVGL-Aufrufe nur mit gesperrtem Mutex (`lvgl_port_lock` / `lvgl_port_unlock`) oder aus
   LVGL-Callbacks heraus.
6. Die Dateien `lvgl_v8_port.*`, `lv_conf.h`, `esp_panel_*_conf.h`, `esp_utils_conf.h` nur
   ändern, wenn es nötig ist – sie kommen aus dem Espressif-Beispiel.
7. Bauen und flashen: `pio run -e <demo|e90|f20>` bzw. `-t upload`. Nach jeder Änderung
   mindestens einmal bauen.
8. Kommentare und Texte auf Deutsch.

#pragma once

// Baut die Oberfläche auf. Muss mit gesperrtem LVGL-Mutex aufgerufen werden.
void ui_create();

// Aktualisiert alle Anzeigen aus vehicle_data. Mit gesperrtem LVGL-Mutex aufrufen,
// ca. alle 50–100 ms.
void ui_update();

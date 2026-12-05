// Update übers Handy: das Display öffnet ein eigenes WLAN mit einer kleinen Upload-Seite.
#pragma once
#include <stdint.h>

void ota_start();             // WLAN "F20-UPDATE" + Webseite starten
bool ota_aktiv();
const char *ota_text();       // Anleitung/Fortschritt für den Bildschirm (nur Grossbuchstaben)

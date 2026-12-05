#pragma once
#include <stdint.h>

// Fehlerspeicher (DTC) – Schnittstelle zwischen Oberfläche und Diagnose-Logik.
//
// Echte Abfragen gibt es nur in der Variante e90_diag (DIAG_ENABLED): BMW KWP2000 über den
// PT-CAN, EXPERIMENTELL. Das Board sendet nur während einer Abfrage und schaltet danach zurück
// auf Listen-only. In der normalen Variante steht der Zustand auf "nicht verfügbar", der
// Demo-Modus liefert Beispielfehler.

struct DtcEntry {
    char code[8];    // z. B. "P0171" oder BMW-Hexcode "2A82"
    char ecu[8];     // Steuergerät, z. B. "DME"
    char text[56];   // Klartext, falls bekannt
    bool active;     // true = aktuell vorhanden, false = nur gespeichert
};

enum class DtcState { Idle, Reading, Clearing, Done, Unavailable, Error };

void dtc_request_read();
void dtc_request_clear();   // Oberfläche prüft vorher: Fahrzeug steht + Bestätigung
void dtc_poll();            // regelmässig aus loop() aufrufen

DtcState dtc_state();
const char *dtc_message();   // Statuszeile für die Oberfläche
int dtc_count();
const DtcEntry &dtc_get(int i);
bool dtc_has_data();         // schon einmal erfolgreich gelesen?
uint32_t dtc_last_read_ms();

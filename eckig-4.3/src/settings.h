#pragma once
#include <stdint.h>

// Einstellungen, die zur Laufzeit über die Web-Seite geändert werden können.
// Gespeichert im Flash (NVS), Standardwerte kommen aus config.h.

struct Settings {
    float warnCoolantHigh;   // °C
    float warnOilHigh;       // °C
    float warnOilCold;       // °C
    float warnBattLow;       // V
    float warnOilPressLow;   // bar
    float warnDiffHigh;      // °C Differentialöl
    float warnGearboxHigh;   // °C Getriebeöl
    float rpmShift;          // 1/min
    float rpmMax;            // 1/min
    uint8_t logHz;           // Logging-Rate 1..20
    bool logEnabled;
};

namespace settings {
void load();                     // beim Start aufrufen
const Settings &get();           // aktuelle Werte (nur lesen)
void save(const Settings &s);    // prüfen, übernehmen, im Flash speichern
void reset();                    // auf Standardwerte aus config.h
}  // namespace settings

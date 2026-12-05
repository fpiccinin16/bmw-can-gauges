#pragma once
#include <stdint.h>

// CSV-Logging aller Kanäle auf die microSD-Karte.
// Pro Start eine neue Datei /sd/logs/LOG_0001.csv, ... Spalten: Zeit + alle Kanäle.
// Gespeichert (fflush) wird jede Sekunde – fällt die Zündung weg, fehlt höchstens 1 s.

#define SD_MOUNT "/sd"
#define LOG_DIR "/sd/logs"

struct LogStatus {
    bool cardOk;
    bool recording;
    char file[32];      // aktueller Dateiname (ohne Pfad)
    uint32_t lines;
    uint32_t cardMB;    // Kartengrösse
};

bool sd_log_start();    // Karte einbinden + Log-Task starten (nach Board-Init aufrufen)
LogStatus sd_log_status();
void sd_log_new_file(); // nächste Datei beginnen (z. B. nach Download über die Web-Seite)

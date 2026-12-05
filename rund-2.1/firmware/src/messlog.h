// Messprotokoll im Flash des Displays (LittleFS auf der Partition "spiffs", ca. 3,3 MB).
// Jede gelesene DME-Kennung wird als Zeile "<ms>;<DID>;<hex>" angehängt, jeder Start als
// "<ms>;START;<Nr>". Abholen und Löschen über die Update-Seite (3 s drücken, WLAN F20-UPDATE).
#pragma once
#include <stdint.h>

void messlog_start();                    // Dateisystem einbinden, Startzeile schreiben
void messlog_zeile(const char *z);       // eine Zeile (ohne Zeilenumbruch) puffern
void messlog_tick();                     // Puffer bei Bedarf ins Flash schreiben (aus derselben Task)
void messlog_ende();                     // Puffer schreiben und Datei schliessen (vor Update-Modus)
bool messlog_aktiv();                    // läuft und noch Platz frei
bool messlog_voll();
uint32_t messlog_kb();                   // Grösse der Messdatei in KB
uint32_t messlog_frei_kb();
bool messlog_loeschen();
const char *messlog_pfad();

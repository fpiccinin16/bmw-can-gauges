// Messprotokoll im Flash, siehe messlog.h.
// Geschrieben wird gesammelt (16 KB Puffer oder spätestens alle 30 s), damit das Flash selten
// beschrieben wird – jeder Schreibvorgang kann das RGB-Bild kurz stören. Beim Ausschalten gehen
// höchstens die letzten ~30 s verloren.

#include "messlog.h"

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

#include "config.h"

namespace {

constexpr const char *PFAD = "/messung.csv";
constexpr size_t PUFFER = 16 * 1024;
constexpr uint32_t RESERVE = 64 * 1024;          // so viel bleibt frei, dann gilt «voll»
constexpr uint32_t INTERVALL_MS = 30000;

char *puffer = nullptr;
size_t belegt = 0;
bool eingebunden = false, voll = false;
volatile uint32_t groesse = 0, frei = 0;
uint32_t letztes_schreiben = 0;

void platz_pruefen() {
    uint32_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
    frei = total > used ? total - used : 0;
    voll = frei < RESERVE;
}

void schreiben() {
    letztes_schreiben = millis();
    if (!eingebunden || belegt == 0) return;
    if (!voll) {
        File f = LittleFS.open(PFAD, FILE_APPEND);
        if (f) {
            if (f.size() == 0) f.print("zeit_ms;did;hex\n");
            f.write((const uint8_t *)puffer, belegt);
            groesse = f.size();
            f.close();
        }
        platz_pruefen();
    }
    belegt = 0;
}

}  // namespace

void messlog_start() {
    // Partition "spiffs" aus default_16MB.csv; beim ersten Mal wird sie formatiert.
    if (!LittleFS.begin(true, "/littlefs", 5, "spiffs")) {
        Serial.println("[LOG] Dateisystem nicht verfügbar");
        return;
    }
    puffer = (char *)malloc(PUFFER);
    if (!puffer) return;
    eingebunden = true;
    if (LittleFS.exists(PFAD)) {
        File f = LittleFS.open(PFAD, FILE_READ);
        groesse = f ? f.size() : 0;
        f.close();
    }
    platz_pruefen();
    char z[40];
    snprintf(z, sizeof z, "%lu;START;-", (unsigned long)millis());   // neuer Start (Zündung an)
    messlog_zeile(z);
    Serial.printf("[LOG] Messdatei %lu KB, frei %lu KB%s\n", (unsigned long)(groesse / 1024),
                  (unsigned long)(frei / 1024), voll ? " (VOLL)" : "");
}

void messlog_zeile(const char *z) {
    if (!eingebunden || voll) return;
    size_t n = strlen(z);
    if (belegt + n + 1 > PUFFER) schreiben();
    memcpy(puffer + belegt, z, n);
    belegt += n;
    puffer[belegt++] = '\n';
}

void messlog_tick() {
    if (belegt > PUFFER - 512 || (belegt && millis() - letztes_schreiben > INTERVALL_MS)) schreiben();
}

void messlog_ende() {
    schreiben();
    eingebunden = false;   // Update-Modus: nichts mehr anhängen (Datei bleibt für den Download)
}

bool messlog_aktiv() { return eingebunden && !voll; }
bool messlog_voll() { return voll; }
uint32_t messlog_kb() { return (groesse + belegt) / 1024; }
uint32_t messlog_frei_kb() { return frei / 1024; }
const char *messlog_pfad() { return PFAD; }

bool messlog_loeschen() {
    belegt = 0;
    bool ok = !LittleFS.exists(PFAD) || LittleFS.remove(PFAD);
    groesse = 0;
    platz_pruefen();
    return ok;
}

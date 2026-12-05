// Runde Oberfläche für das Waveshare ESP32-S3-Touch-LCD-2.1 (480 × 480).
// Stil: Bogen-Skala aus Punkten aussen, grosser Wert in Punktmatrix-Schrift in der Mitte,
// zwei kleine Werte oben und unten. Wischen oder Tippen = nächste Seite.
#pragma once

#include <stdint.h>

enum class CanStatus : uint8_t { Demo, Aktiv, Keine };

#include "kanaele.h"

struct RundWerte {
    float wert[N_KANAL] = {};
    bool ok[N_KANAL] = {};           // false -> "--"
    CanStatus can = CanStatus::Demo;
    const char *meldung = nullptr;   // ersetzt die Statuszeile (z. B. "KEIN WLAN"), rot
    const char *hinweis = nullptr;   // dezenter Hinweis in der Statuszeile (z. B. "OK")
    const char *roh = nullptr;       // Text für die Rohwert-Seite (nur mit UI_ROH_SEITE=1)
    const char *fehler = nullptr;    // Text für die Fehlerspeicher-Seite (nur mit UI_FEHLER_SEITE=1)
};

// sichtbar: Bit k gesetzt = Seite mit Kanal k als Hauptwert anzeigen (Reihenfolge fest, siehe ui_rund.cpp)
void ui_rund_create(uint32_t sichtbar);
// Aufruf alle 50–100 ms; LVGL-Mutex muss gesperrt sein (siehe AGENTS.md, Regel 5).
void ui_rund_update(const RundWerte &w, uint32_t now_ms);
// Seite wechseln: +1 vor, -1 zurück (auch per Wischen/Tippen auf dem Bildschirm).
void ui_rund_seite(int richtung);
int ui_rund_aktuelle_seite();
// Langes Drücken (3 s) irgendwo auf dem Bildschirm: liefert einmal true (für den Update-Modus).
bool ui_rund_langdruck_abholen();
// Tippen auf die Fehlerspeicher-Seite: liefert einmal true (Abfrage starten).
bool ui_rund_fehler_tippen_abholen();
// Ganzer Bildschirm als Text (z. B. Update-Anleitung); nullptr = zurück zur normalen Anzeige.
void ui_rund_vollbild(const char *text);

// Kopie aus rund-2.1/firmware/src – bei Änderungen beide Stellen nachführen.
// Datenquelle: DME-Werte über den MHD-WLAN-Adapter (HSFZ, nur lesen)
#pragma once
#include <stdint.h>

#include "mhd_kanaele.h"

struct MhdDaten {
    bool wlan = false, verbunden = false;
    uint32_t letzte_antwort_ms = 0;
    uint32_t anfragen_pro_s = 0;
    // Rohwerte in derselben Reihenfolge wie MHD_KANAELE / MHD_BEOBACHTEN (ok = Antwort erhalten)
    int32_t roh_k[MHD_N_KANAELE] = {};
    bool ok_k[MHD_N_KANAELE] = {};
    uint32_t zeit_k[MHD_N_KANAELE] = {};   // millis() der letzten Antwort
    int32_t roh_b[MHD_N_BEOBACHTEN] = {};
    bool ok_b[MHD_N_BEOBACHTEN] = {};
};

// Fehlerspeicher (nur lesen) aller Steuergeräte aus MHD_SG_LISTE
constexpr int MHD_FEHLER_MAX = 8;
struct MhdFehlerSg {
    uint8_t sg = 0;
    int8_t zustand = 0;       // 0 gelesen, -1 keine Antwort, -2 abgelehnt
    uint8_t anzahl = 0;       // Anzahl Einträge (gespeichert werden höchstens MHD_FEHLER_MAX)
    uint32_t code[MHD_FEHLER_MAX] = {};
    uint8_t status[MHD_FEHLER_MAX] = {};   // Bit 0 = aktuell aktiv
};
void mhd_fehler_start();                       // Abfrage anstossen (läuft in der MHD-Task)
int mhd_fehler_zustand();                      // 0 nie, 1 läuft, 2 fertig
int mhd_fehler_fortschritt();                  // Index in MHD_SG_LISTE
const MhdFehlerSg *mhd_fehler_ergebnis();      // MHD_N_SG Einträge, nullptr solange nicht fertig

void mhd_start();
// Abfragen stoppen und WLAN freigeben (für den Update-Modus). Blockiert bis zu 3 s.
void mhd_stop();
MhdDaten mhd_daten();   // Kopie, thread-sicher

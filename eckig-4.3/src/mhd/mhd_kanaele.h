// Kopie aus rund-2.1/firmware/src – bei Änderungen beide Stellen nachführen.
#pragma once
// Welche DME-Kennung (DID) welchen Anzeige-Kanal liefert – Quelle MHD-WLAN-Adapter, nur Lesen (UDS 0x22).
//
// Regel (AGENTS.md Nr. 4): nur Kennungen und Skalierungen aus eigenen Messungen eintragen und die Quelle
// nennen. Kanäle ohne Eintrag zeigen keine Seite. Noch zu finden (Messfahrt mit Suchlauf):
//   Ladedruck, Öldruck, Ansaugluft, Aussentemperatur, Gaspedal, Raildruck, Lambda, Bordspannung.
//   Getriebeöltemperatur (Getriebe-Steuergerät EGS, 0x18) und VTG-Kupplung (Verteilergetriebe, Adresse
//   noch aus der Steuergeräte-Liste bestimmen): erst Scan mit bmw-enet (Menü 7), dann hier eintragen.
//
// Wert = (Rohwert * faktor + offset); bei relativ=true zusätzlich minus P_UMGEBUNG_BAR (Ladedruck).
#include <stdint.h>

#include "kanaele.h"

constexpr uint8_t SG_DME = 0x12, SG_EGS = 0x18;   // Adressen wie in bmw_enet.py (SG_NAMEN)

struct MhdKanal {
    Kanal kanal;
    uint8_t sg;         // Steuergerät
    uint16_t did;
    uint8_t bytes;      // 1, 2 oder 4 (big endian)
    bool vorzeichen;    // Rohwert als signed lesen
    float faktor, offset;
    bool relativ;       // minus Umgebungsdruck
    bool schnell;       // jeden Durchgang (sonst jeden 10.)
    const char *kurz;   // Name auf der Rohwert-Seite
};

static const MhdKanal MHD_KANAELE[] = {
    // 4807: Leerlauf Rohwert 2658/2698 bei Drehzahlmesser knapp 700 (Fotos 4.12.2026) -> /4. Bestätigt.
    {K_DREHZ, SG_DME, 0x4807, 2, false, 0.25f, 0.0f, false, true, "DREHZ"},
    // 4300: x*0,75-48 °C. Kaltstart 5.12.2026 (aussen +5,5 °C): steigt schneller als 4408 und regelt sich
    // warm bei ~100–102 °C ein (Kennfeldthermostat) -> Kühlmittel.
    {K_KUEHL, SG_DME, 0x4300, 1, false, 0.75f, -48.0f, false, false, "KUEHL"},
    // 4408: /10 °C. Kaltstart 5.12.2026: folgt 4300 langsamer und gleichmässig (13,8 -> 93 °C) -> Öl.
    {K_OEL, SG_DME, 0x4408, 2, false, 0.1f, 0.0f, false, false, "OEL"},
    // 4AB1: 0 bei Stillstand, 7000–10890 beim Fahren (Messfahrten 5.12.2026) -> /100 km/h. VORLÄUFIG:
    // Skalierung noch mit dem Tacho vergleichen.
    {K_TEMPO, SG_DME, 0x4AB1, 2, false, 0.01f, 0.0f, false, true, "TEMPO"},
};

// Nur beobachten (Rohwert-Seite + Protokoll), noch keinem Kanal zugeordnet
struct MhdBeobachten {
    uint8_t sg;
    uint16_t did;
    uint8_t bytes;
    const char *kurz;
    bool schnell;       // jeden Durchgang lesen (Druck-Kandidaten für den Ladedruck)
};
static const MhdBeobachten MHD_BEOBACHTEN[] = {
    {SG_DME, 0x4704, 2, "4704 LD?", true},   // ~4100 konstant, steigt unter Last (4307) -> Druck vor Drosselklappe?
    {SG_DME, 0x4653, 2, "4653 ?", true},     // ~3200, fällt unter Last (2065)
    {SG_DME, 0x4612, 2, "4612 ?", true},     // fällt ohne Last auf ~die Hälfte; als Ladedruck nur negativ
    {SG_DME, 0x4806, 1, "4806 ANS?", false},  // 86 -> 111, steigt langsam -> Ansaugluft? (x*0,75-48 = 16–35 °C)
    {SG_DME, 0x4A0E, 1, "4A0E AUS?", false},  // 58–60 bei Kombi +5,5 °C, 64–65 bei der 2. Fahrt -> Aussentemp.?
    {SG_DME, 0x4A85, 2, "4A85 LAM?", true},  // 33000–34900 (/32768 = 1,01–1,06) -> Lambda?
};

constexpr int MHD_N_KANAELE = sizeof(MHD_KANAELE) / sizeof(MHD_KANAELE[0]);
constexpr int MHD_N_BEOBACHTEN = sizeof(MHD_BEOBACHTEN) / sizeof(MHD_BEOBACHTEN[0]);

// Alle Steuergeräte, die auf TesterPresent antworten (bmw-enet steuergeraete, 5.12.2026) – für die
// Fehlerspeicher-Abfrage. Namen nur, wo bekannt: aus bmw_enet.py (SG_NAMEN) bzw. 0x19 VTG («ATC350»
// in den eigenen Software-Kennungen 4100–4105).
static const uint8_t MHD_SG_LISTE[] = {0x01, 0x06, 0x10, 0x12, 0x17, 0x18, 0x19, 0x1C, 0x29, 0x30, 0x35, 0x37,
                                       0x3F, 0x40, 0x5E, 0x5F, 0x60, 0x61, 0x63, 0x67, 0x72, 0x78, 0x86};
constexpr int MHD_N_SG = sizeof(MHD_SG_LISTE);

inline const char *mhd_sg_name(uint8_t sg) {
    switch (sg) {
        case 0x01: return "AIRBAG";
        case 0x10: return "GATEWAY";
        case 0x12: return "DME";
        case 0x18: return "GETRIEBE";
        case 0x19: return "VTG";
        case 0x29: return "DSC";
        case 0x30: return "LENKUNG";
        case 0x40: return "FEM";
        case 0x60: return "KOMBI";
        case 0x63: return "HEAD UNIT";
        default: return nullptr;
    }
}

// Kopie aus rund-2.1/firmware/src – bei Änderungen beide Stellen nachführen.
#pragma once
// Welche DME-Kennung (DID) welchen Anzeige-Kanal liefert – Quelle MHD-WLAN-Adapter, nur Lesen (UDS 0x22).
//
// Regel (AGENTS.md Nr. 4): nur Kennungen und Skalierungen aus eigenen Messungen eintragen und die Quelle
// nennen. Kanäle ohne Eintrag zeigen keine Seite. Noch zu finden (Messfahrt mit Suchlauf):
//   Öldruck, Aussentemperatur, Gaspedal, Raildruck, Lambda, Bordspannung.
//   Gang (Getriebe 4004) gefunden; Getriebeöl und VTG vorläufig, siehe unten.
//   Steuergeräte aus dem Scan 5.12.2026: 0x18 Getriebe (EGS), 0x19 VTG («ATC350»).
//
// Wert = (Rohwert * faktor + offset); bei relativ=true zusätzlich minus P_UMGEBUNG_BAR (Ladedruck).
#include <stdint.h>

#include "kanaele.h"

constexpr uint8_t SG_DME = 0x12, SG_EGS = 0x18, SG_VTG = 0x19;   // Adressen wie in bmw_enet.py (SG_NAMEN)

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
    // 4AB1: 0 bei Stillstand. Skalierung mit dem Tacho (Fabio, 6.12.2026: Tacho 50 km/h -> /100 zeigte 66,
    // Tacho 80 km/h -> /100 zeigte 106) -> 0,01 * 0,756 = 0,00756. Passt zur Übersetzung (8. Gang ~59 km/h je 1000 U/min).
    {K_TEMPO, SG_DME, 0x4AB1, 2, false, 0.00756f, 0.0f, false, true, "TEMPO"},
    // 5813: Saugrohrdruck NACH der Drosselklappe (1 Byte). Standtest 6.12.2026 (stand_saugrohr.csv): Leerlauf 21–22,
    // beim schlagartigen Gaswegnehmen 15–16 (Unterdruck stärker als im Leerlauf), Gasstoss im Stand bis 75, Motor aus
    // + Zündung an konstant 81 (= Umgebungsdruck). Messfahrt 6.12.2026: höchster Wert 164.
    // Faktor aus Umgebungsdruck ~0,94 bar (ca. 670 m ü. M.) / 81 = 0,0116 bar. Gegenprobe: höchster Wert 164 ->
    // 1,90 bar absolut, gleich wie der Höchstwert von 4436 (Druck vor der Drosselklappe). VORLÄUFIG: Faktor nur über
    // den Umgebungsdruck abgeleitet. 58BC verhält sich gleich (Rohwert-Seite).
    {K_LADE, SG_DME, 0x5813, 1, false, 0.0116f, 0.0f, true, true, "SAUGR"},
    // 480C: Drosselklappe. Bei stehendem Motor und Zündung an bewegt sich der Wert beim Gasgeben 0 -> 6376
    // (Fabio, 6.12.2026), Schiebebetrieb ~500, Leerlauf ~1000, Vollgas ~6000 -> /64 = % (6376 ≈ 100 %).
    {K_DROSSEL, SG_DME, 0x480C, 2, false, 1.0f / 64.0f, 0.0f, false, true, "DK"},
    // 4204: Aussentemperatur, x*0,75-48 °C. Kaltstart 6.12.2026: 73 -> 6,8 °C bei Kombi +7,0 °C, am Schluss
    // 60 -> -3,0 °C bei Kombi -2,5 °C. Bestätigt (zwei Vergleichspunkte).
    {K_AUSSEN, SG_DME, 0x4204, 1, false, 0.75f, -48.0f, false, false, "AUSSEN"},
    // 4609: Bordspannung, /10 V. Motor aus 13,0–13,4 V, Motor läuft 14,6–14,8 V, kurz 15,6 V beim
    // Rekuperieren (Kaltstart 6.12.2026). Gleicher Verlauf wie 460C (x*0,025).
    {K_BATT, SG_DME, 0x4609, 1, false, 0.1f, 0.0f, false, false, "BATT"},
    // 4806: Ansaugluft, x*0,75-48 °C (gleiche Skalierung wie 4300). Steigt langsam mit der Fahrt, 86–117 = 16–40 °C
    // (Messfahrten 5./6.12.2026). VORLÄUFIG: beim Kaltstart prüfen (muss dann nahe der Aussentemperatur liegen).
    {K_ANSAUG, SG_DME, 0x4806, 1, false, 0.75f, -48.0f, false, false, "ANSAUG"},
    // 4600: Luftmasse, /10 kg/h. Leerlauf ~150 (15 kg/h), Vollgas 3640–3945 (365–395 kg/h) (Messfahrten 6.12.2026).
    // VORLÄUFIG: Grössenordnung passt zum N55, Faktor nicht mit einer Referenz bestätigt.
    {K_LUFTMASSE, SG_DME, 0x4600, 2, false, 0.1f, 0.0f, false, true, "LUFT"},
    // 59F3: Lambda x0,001, angezeigt als AFR (Lambda * 14,7, Anzeige-Konvention für Benzin). Leerlauf pendelt
    // 0,98–1,08 (Lambdaregelung), Vollgas 0,86–0,88 (Anfettung), Gasstoss kurz 0,65–0,85, Motor aus fest 1,200
    // (Sonde nicht bereit). Messfahrt + Standtest 6.12.2026. 59F7 läuft praktisch gleich. VORLÄUFIG.
    {K_LAMBDA, SG_DME, 0x59F3, 2, false, 0.0147f, 0.0f, false, true, "AFR"},
    // Getriebe 4004: Gang als Text "1.Gang" … "8.Gang", "R-Gang" (Messfahrt 6.12.2026, Gangfolge passt). bytes=0 = Text.
    {K_GANG, SG_EGS, 0x4004, 0, false, 1.0f, 0.0f, false, true, "GANG"},
    // Getriebe DA25: x-48 °C. Bei stehendem Motor am Morgen 72 -> 24 °C, Motoröl 19,5–23 °C, Kühlmittel 25 °C
    // (6.12.2026); warm 155 -> 107 °C wie das Motoröl. (-40 ergab 8 °C zu viel.) Kandidaten DA12/DA26 im Protokoll.
    {K_GETRIEBE, SG_EGS, 0xDA25, 2, false, 1.0f, -48.0f, false, false, "GETR"},
    // VTG 4003 (Byte 0–1): Grundwert 2500 bei konstanter Fahrt (Kupplung offen), steigt beim Beschleunigen; höchster
    // Wert bisher 3415 beim Vollgas-Anfahren (6.12.2026). Einheit unbekannt -> Anzeige RELATIV in %:
    // (Rohwert - 2500) / 10, d. h. 100 % = 1000 über dem Grundwert (knapp über dem bisherigen Höchstwert 915).
    {K_VTG, SG_VTG, 0x4003, 2, false, 0.1f, -250.0f, false, true, "VTG"},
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
    // 4436: vermutlich Ladedruck VOR der Drosselklappe, x*0,000367 bar abs. Leerlauf 0,93 (= Umgebung), Vollgas
    // 1,90–1,96 (Messfahrten 6.12.2026). Nur zum Vergleich, angezeigt wird der Saugrohrdruck 5813.
    {SG_DME, 0x4436, 2, "4436 LD VOR", true},
    {SG_DME, 0x58BC, 1, "58BC SAUGR?", true},   // gleicher Verlauf wie 5813 (Standtest 6.12.2026)
    {SG_DME, 0x4A24, 2, "4A24 ?", false},
    {SG_DME, 0x4603, 2, "4603 ?", false},
    {SG_DME, 0x4704, 2, "4704 ?", false},   // ~4100, fällt unter Volllast (4012 -> 3716) -> Druck vor dem Verdichter?
    {SG_DME, 0x4A85, 2, "4A85 LAM?", false},
    {SG_EGS, 0xDA12, 2, "DA12 GETR?", false},
    {SG_EGS, 0xDA26, 2, "DA26 GETR?", false},
    {SG_VTG, 0x4002, 2, "VTG 4002", true},   // läuft mit 4003 mit (Soll/Ist?)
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

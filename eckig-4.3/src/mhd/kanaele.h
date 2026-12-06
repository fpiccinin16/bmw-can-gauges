// Kopie aus rund-2.1/firmware/src – bei Änderungen beide Stellen nachführen.
// Anzeige-Kanäle (gemeinsam für das runde Display und die MHD-Quelle; auch im eckigen Display verwendet).
#pragma once
#include <stdint.h>

// Alle Werte, die das Display anzeigen kann. Jeder Kanal hat eine eigene Seite (gross in der Mitte,
// dazu zwei passende kleine Werte). Welche Seiten sichtbar sind, bestimmt ui_rund_create().
enum Kanal : uint8_t {
    K_LADE,       // Ladedruck, bar relativ zur Umgebung (negativ = Unterdruck)
    K_OEL,        // Motoröltemperatur °C
    K_KUEHL,      // Kühlmitteltemperatur °C
    K_OELDRUCK,   // Öldruck bar
    K_ANSAUG,     // Ansauglufttemperatur °C
    K_AUSSEN,     // Aussentemperatur °C
    K_DREHZ,      // Drehzahl U/min
    K_GASPEDAL,   // Gaspedal %
    K_RAIL,       // Raildruck (Hochdruck Benzin) bar
    K_LAMBDA,     // Lambda (1,00 = stöchiometrisch)
    K_BATT,       // Bordspannung V
    K_TEMPO,      // Geschwindigkeit km/h
    K_GETRIEBE,   // Getriebeöltemperatur °C (Steuergerät EGS)
    K_VTG,        // Verteilergetriebe: Kupplungsmoment (Rohwert über Grundwert, Einheit noch offen)
    K_GANG,       // eingelegter Gang: 1–8, -1 = R, -2 = P, 0 = N
    K_LUFTMASSE,  // Luftmasse kg/h
    K_DROSSEL,    // Drosselklappe %
    N_KANAL
};

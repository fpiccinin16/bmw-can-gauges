// Dekodierung BMW F20 PT-CAN – GERÜST.
//
// Für die F-Serie gibt es keine so gut dokumentierte DBC wie für den E90.
// Vorgehen:
//   1. CAN_SERIAL_DUMP in config.h auf 1 setzen, am PT-CAN (Junction Box) mitschneiden.
//   2. In SavvyCAN Bytes suchen, die sich mit Drehzahl, Gaspedal, Temperatur ändern.
//   3. Mit ISTA-Istwerten skalieren und hier als case eintragen (Vorlage: decoder_e90.cpp).
//   4. Werte, die nicht frei auf dem Bus liegen (z. B. Ladedruck), später per UDS
//      (Dienst 0x22, Anfrage 0x6F1, Antwort 0x612 für die DME) abfragen – dafür muss
//      CAN_LISTEN_ONLY auf 0, also erst, wenn alles andere sauber läuft.

#include "config.h"

#if VEHICLE == VEHICLE_F20

#include "can/bits.h"
#include "can/decoder.h"
#include "vehicle_data.h"

bool decode_frame(uint32_t id, uint8_t dlc, const uint8_t *d) {
    (void)dlc;
    (void)d;
    switch (id) {
        // Beispiel-Vorlage, sobald eine ID gefunden ist:
        // case 0x123:  // <- ID aus deinem Mitschnitt, Bitposition/Faktor selbst ermittelt
        //     vehicle::set(CH_RPM, le_unsigned(d, 16, 16) * 0.25f);
        //     return true;
        default:
            return false;
    }
}

#endif

// E90 (E8x/E9x, N52) PT-CAN, 500 kbit/s – Dekodierung für das runde Display.
// Gleiche Signale und Skalierungen wie eckig-4.3/src/can/decoder_e90.cpp.
// Quelle: opendbc bmw_e9x_e8x.dbc (https://github.com/dzid26/opendbc-BMW-E8x-E9x).
// Der N52 ist ein Saugmotor: kein Ladedruck. Nur mitlesen (Listen-only), es wird nichts gesendet.

#include "decoder_e90_rund.h"

#include <Arduino.h>

#include "bits.h"

namespace {

// Pedal-Rohwert: DBC-Faktor 0,04 % ("Factor to be adjusted") -> wie beim eckigen Display
constexpr float PEDAL_RAW_ZERO = 0.0f, PEDAL_RAW_FULL = 2500.0f;

volatile float wert[N_KANAL] = {};
volatile uint32_t zeit[N_KANAL] = {};
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

void setze(Kanal k, float v) {
    portENTER_CRITICAL(&mux);
    wert[k] = v;
    zeit[k] = millis();
    portEXIT_CRITICAL(&mux);
}

}  // namespace

bool e90_dekodieren(uint32_t id, uint8_t dlc, const uint8_t *d) {
    switch (id) {
        case 0x0AA: {  // AccPedal (DME): Pedal 16|16, EngineSpeed 32|16 *0,25 U/min
            if (dlc < 6) return false;
            float pct = (le_unsigned(d, 16, 16) - PEDAL_RAW_ZERO) * 100.0f / (PEDAL_RAW_FULL - PEDAL_RAW_ZERO);
            setze(K_GASPEDAL, pct < 0 ? 0 : pct > 100 ? 100 : pct);
            setze(K_DREHZ, le_unsigned(d, 32, 16) * 0.25f);
            return true;
        }
        case 0x1A0: {  // Speed (DSC): VehicleSpeed 0|12 signed *0,103 km/h (Überlauf siehe eckig-4.3)
            if (dlc < 5) return false;
            int32_t v = le_signed(d, 0, 12);
            if (v < 0 && le_unsigned(d, 12, 1)) v = (int32_t)le_unsigned(d, 0, 12);
            setze(K_TEMPO, v * 0.103f);
            return true;
        }
        case 0x1D0:  // EngineData (DME): TEMP_ENG 0|8 -48 °C, TEMP_EOI 8|8 -48 °C
            if (dlc < 4) return false;
            setze(K_KUEHL, d[0] - 48.0f);
            setze(K_OEL, d[1] - 48.0f);
            return true;
        case 0x3B4:  // PowerBatteryVoltage (DME): 0|12 *0,015 V
            if (dlc < 2) return false;
            setze(K_BATT, le_unsigned(d, 0, 12) * 0.015f);
            return true;
        default:
            return false;
    }
}

void e90_werte(RundWerte &w, uint32_t now_ms) {
    portENTER_CRITICAL(&mux);
    for (int k = 0; k < N_KANAL; ++k) {
        w.ok[k] = zeit[k] && now_ms - zeit[k] < 2000;
        if (w.ok[k]) w.wert[k] = wert[k];
    }
    portEXIT_CRITICAL(&mux);
}

uint32_t e90_sichtbar() {
    return (1u << K_OEL) | (1u << K_KUEHL) | (1u << K_DREHZ) | (1u << K_GASPEDAL) | (1u << K_TEMPO) | (1u << K_BATT);
}

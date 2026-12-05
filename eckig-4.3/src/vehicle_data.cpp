#include "vehicle_data.h"

#include <Arduino.h>

#include "config.h"

namespace {
struct Slot {
    float value = 0;
    uint32_t stampMs = 0;
    bool seen = false;
};
Slot slots[CH_COUNT];
vehicle::BusStats stats = {0, 0, 0, 0, false, "INIT"};
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Langsam gesendete Statuswerte (Temperaturen, Batterie, Luftdruck) dürfen länger alt sein,
// sonst flackert die Anzeige, falls das Steuergerät sie seltener als 1x pro Sekunde sendet.
uint32_t timeout_ms(Channel ch) {
    switch (ch) {
        case CH_COOLANT:
        case CH_OIL_TEMP:
        case CH_BATTERY:
        case CH_AMB_PRESSURE:
        case CH_GPS_SATS:
            return SIGNAL_TIMEOUT_SLOW_MS;
        default:
            return SIGNAL_TIMEOUT_MS;
    }
}
}  // namespace

namespace vehicle {

void set(Channel ch, float value) {
    if (ch >= CH_COUNT) return;
    portENTER_CRITICAL(&mux);
    slots[ch].value = value;
    slots[ch].stampMs = millis();
    slots[ch].seen = true;
    portEXIT_CRITICAL(&mux);
}

ChannelValue get(Channel ch) {
    ChannelValue out{0, false};
    if (ch >= CH_COUNT) return out;
    portENTER_CRITICAL(&mux);
    Slot s = slots[ch];
    portEXIT_CRITICAL(&mux);
    out.value = s.value;
    out.valid = s.seen && (millis() - s.stampMs) < timeout_ms(ch);
    return out;
}

void setStats(const BusStats &s) {
    portENTER_CRITICAL(&mux);
    stats = s;
    portEXIT_CRITICAL(&mux);
}

BusStats getStats() {
    portENTER_CRITICAL(&mux);
    BusStats s = stats;
    portEXIT_CRITICAL(&mux);
    return s;
}

}  // namespace vehicle

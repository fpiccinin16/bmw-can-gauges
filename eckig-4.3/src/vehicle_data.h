#pragma once
#include <stdint.h>

// Alle Messkanäle, die das Display kennt. Neue Kanäle hier ergänzen.
enum Channel : uint8_t {
    CH_RPM = 0,       // 1/min
    CH_SPEED,         // km/h
    CH_COOLANT,       // °C
    CH_OIL_TEMP,      // °C
    CH_PEDAL,         // % Gaspedal
    CH_TORQUE,        // Nm (Ist-Moment Motor)
    CH_BATTERY,       // V
    CH_LAT_ACC,       // m/s² (quer)
    CH_LONG_ACC,      // m/s² (längs)
    CH_GEAR,          // Gang (0 = N/P)
    CH_AMB_PRESSURE,  // hPa
    // ---- externe Sensoren (I²C) ----
    CH_OIL_PRESSURE,  // bar (ADS1115, z. B. Bosch PST-F1)
    CH_DIFF_TEMP,     // °C  Differentialöl (ADS1115 A1, NTC im Bosch PST-F1)
    CH_DIFF_PRESSURE, // bar Druck im Differential-Kühlkreis (ADS1115 A2)
    CH_GEARBOX_TEMP,  // °C  Getriebeöl (ADS1115 A3, NTC im Bosch PST-F1)
    CH_IMU_LAT,       // m/s² quer (IMU)
    CH_IMU_LONG,      // m/s² längs (IMU)
    CH_GPS_SPEED,     // km/h
    CH_GPS_SATS,      // Anzahl Satelliten
    CH_PEDAL_RAW,     // Rohwert Gaspedal aus 0x0AA (zum Kalibrieren, siehe config.h)
    CH_COUNT
};

struct ChannelValue {
    float value;
    bool valid;   // false = noch nie empfangen oder veraltet
};

namespace vehicle {

void set(Channel ch, float value);   // thread-sicher (CAN-Task)
ChannelValue get(Channel ch);        // thread-sicher (UI-Task)

// Statistik für die Diagnose-Seite
struct BusStats {
    uint32_t framesTotal;
    uint32_t framesPerSecond;
    uint32_t rxErrors;
    uint32_t rxMissed;
    bool busActive;      // in der letzten Sekunde Frames gesehen
    const char *state;   // "RUN", "STOP", "BUS-OFF", ...
};
void setStats(const BusStats &s);
BusStats getStats();

}  // namespace vehicle

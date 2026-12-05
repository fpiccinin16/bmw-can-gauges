#pragma once
// Warnstufen der Messwerte – eine gemeinsame Regel für Display (ui.cpp) und Web-Seite (web.cpp).
// Die Grenzen kommen aus den Einstellungen (Web-Seite), Standardwerte aus config.h.

#include "settings.h"
#include "vehicle_data.h"

enum class Warn : uint8_t { Ok = 0, Cold = 1, Crit = 2 };

// Motor läuft? Batterie- und Öldruckwarnung gelten nur dann.
inline bool engine_running() {
    ChannelValue rpm = vehicle::get(CH_RPM);
    return rpm.valid && rpm.value > 500;
}

inline Warn warn_level(Channel ch, float v, bool engineRunning, const Settings &cfg) {
    switch (ch) {
        case CH_RPM: return v >= cfg.rpmShift ? Warn::Crit : Warn::Ok;
        case CH_OIL_TEMP: return v >= cfg.warnOilHigh ? Warn::Crit : v < cfg.warnOilCold ? Warn::Cold : Warn::Ok;
        case CH_COOLANT: return v >= cfg.warnCoolantHigh ? Warn::Crit : Warn::Ok;
        case CH_BATTERY: return engineRunning && v < cfg.warnBattLow ? Warn::Crit : Warn::Ok;
        case CH_OIL_PRESSURE: return engineRunning && v < cfg.warnOilPressLow ? Warn::Crit : Warn::Ok;
        case CH_DIFF_TEMP: return v >= cfg.warnDiffHigh ? Warn::Crit : Warn::Ok;
        case CH_GEARBOX_TEMP: return v >= cfg.warnGearboxHigh ? Warn::Crit : Warn::Ok;
        default: return Warn::Ok;
    }
}

#include "settings.h"

#include <Preferences.h>

#include "config.h"

namespace {
Settings current;
const char *NS = "bmwdisp";

Settings defaults() {
    Settings s;
    s.warnCoolantHigh = WARN_COOLANT_HIGH_C;
    s.warnOilHigh = WARN_OIL_HIGH_C;
    s.warnOilCold = WARN_OIL_COLD_C;
    s.warnBattLow = WARN_BATT_LOW_V;
    s.warnOilPressLow = WARN_OIL_PRESS_LOW_BAR;
    s.warnDiffHigh = WARN_DIFF_HIGH_C;
    s.warnGearboxHigh = WARN_GEARBOX_HIGH_C;
    s.rpmShift = RPM_SHIFT;
    s.rpmMax = RPM_MAX;
    s.logHz = LOG_DEFAULT_HZ;
    s.logEnabled = LOG_DEFAULT_ON;
    return s;
}

float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

Settings sanitize(Settings s) {
    s.warnCoolantHigh = clampf(s.warnCoolantHigh, 80, 130);
    s.warnOilHigh = clampf(s.warnOilHigh, 90, 160);
    s.warnOilCold = clampf(s.warnOilCold, 20, 100);
    s.warnBattLow = clampf(s.warnBattLow, 10, 14);
    s.warnOilPressLow = clampf(s.warnOilPressLow, 0, 5);
    s.warnDiffHigh = clampf(s.warnDiffHigh, 60, 160);
    s.warnGearboxHigh = clampf(s.warnGearboxHigh, 60, 160);
    s.rpmMax = clampf(s.rpmMax, 4000, 10000);
    s.rpmShift = clampf(s.rpmShift, 2000, s.rpmMax);
    if (s.logHz < 1) s.logHz = 1;
    if (s.logHz > 20) s.logHz = 20;
    return s;
}
}  // namespace

namespace settings {

void load() {
    Settings d = defaults();
    Preferences p;
    p.begin(NS, true);
    current.warnCoolantHigh = p.getFloat("wCool", d.warnCoolantHigh);
    current.warnOilHigh = p.getFloat("wOilH", d.warnOilHigh);
    current.warnOilCold = p.getFloat("wOilC", d.warnOilCold);
    current.warnBattLow = p.getFloat("wBatt", d.warnBattLow);
    current.warnOilPressLow = p.getFloat("wOilP", d.warnOilPressLow);
    current.warnDiffHigh = p.getFloat("wDiff", d.warnDiffHigh);
    current.warnGearboxHigh = p.getFloat("wGbx", d.warnGearboxHigh);
    current.rpmShift = p.getFloat("rpmS", d.rpmShift);
    current.rpmMax = p.getFloat("rpmM", d.rpmMax);
    current.logHz = p.getUChar("logHz", d.logHz);
    current.logEnabled = p.getBool("logOn", d.logEnabled);
    p.end();
    current = sanitize(current);
}

const Settings &get() { return current; }

void save(const Settings &in) {
    current = sanitize(in);
    Preferences p;
    p.begin(NS, false);
    p.putFloat("wCool", current.warnCoolantHigh);
    p.putFloat("wOilH", current.warnOilHigh);
    p.putFloat("wOilC", current.warnOilCold);
    p.putFloat("wBatt", current.warnBattLow);
    p.putFloat("wOilP", current.warnOilPressLow);
    p.putFloat("wDiff", current.warnDiffHigh);
    p.putFloat("wGbx", current.warnGearboxHigh);
    p.putFloat("rpmS", current.rpmShift);
    p.putFloat("rpmM", current.rpmMax);
    p.putUChar("logHz", current.logHz);
    p.putBool("logOn", current.logEnabled);
    p.end();
}

void reset() {
    Preferences p;
    p.begin(NS, false);
    p.clear();
    p.end();
    current = defaults();
}

}  // namespace settings

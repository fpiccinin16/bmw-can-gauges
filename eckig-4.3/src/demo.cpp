#include "demo.h"

#include <Arduino.h>
#include <math.h>

#include "vehicle_data.h"

namespace {
void demo_task(void *) {
    uint32_t frames = 0;
    for (;;) {
        float t = millis() / 1000.0f;
        float rpm = 2500 + 2200 * sinf(t * 0.6f) + 900 * sinf(t * 2.1f);
        vehicle::set(CH_RPM, rpm < 800 ? 800 : rpm);
        vehicle::set(CH_SPEED, 80 + 40 * sinf(t * 0.2f));
        vehicle::set(CH_COOLANT, 88 + 6 * sinf(t * 0.05f));
        vehicle::set(CH_OIL_TEMP, fminf(60 + t * 0.8f, 105));  // wärmt langsam auf
        vehicle::set(CH_PEDAL, 50 + 50 * sinf(t * 0.6f));
        vehicle::set(CH_TORQUE, 150 + 120 * sinf(t * 0.6f));
        vehicle::set(CH_BATTERY, 14.1f + 0.2f * sinf(t));
        vehicle::set(CH_LAT_ACC, 6.0f * sinf(t * 0.4f));
        vehicle::set(CH_LONG_ACC, 3.0f * cosf(t * 0.6f));
        vehicle::set(CH_GEAR, 1 + ((int)(t / 4)) % 6);
        vehicle::set(CH_AMB_PRESSURE, 960);
        // externe Sensoren
        vehicle::set(CH_OIL_PRESSURE, 1.5f + rpm / 1500.0f);
        vehicle::set(CH_IMU_LAT, 6.0f * sinf(t * 0.4f));
        vehicle::set(CH_IMU_LONG, 3.0f * cosf(t * 0.6f));
        vehicle::set(CH_GPS_SPEED, 80 + 40 * sinf(t * 0.2f) - 2);
        vehicle::set(CH_GPS_SATS, 14);
        vehicle::set(CH_DIFF_TEMP, fminf(30 + t * 0.6f, 82));
        vehicle::set(CH_DIFF_PRESSURE, 1.2f + 0.3f * sinf(t * 0.3f));
        vehicle::set(CH_GEARBOX_TEMP, fminf(28 + t * 0.5f, 78));
        vehicle::set(CH_PEDAL_RAW, (50 + 50 * sinf(t * 0.6f)) * 25.0f);
        frames += 50;
        vehicle::setStats({frames, 500, 0, 0, true, "DEMO"});
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
}  // namespace

void demo_start() { xTaskCreatePinnedToCore(demo_task, "demo", 3072, nullptr, 3, nullptr, 0); }

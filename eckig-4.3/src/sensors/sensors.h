#pragma once
#include <stdint.h>

// Externe Sensoren am I²C-Bus: ADS1115 (Analog), MPU6050 (IMU), u-blox GPS.
// Ein Task auf Kern 0 fragt alle SENS_PERIOD_MS ab und schreibt in vehicle_data.

struct SensorStatus {
    bool ads;       // ADS1115 gefunden
    bool imu;       // MPU6050 gefunden
    bool gps;       // u-blox gefunden
    bool gpsFix;    // GPS hat Position
    uint32_t i2cErrors;
    char i2cFound[64];  // beim Start gefundene I²C-Adressen, z. B. "14 24 48" (hex)
};

void sensors_start();
SensorStatus sensors_status();

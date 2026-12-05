// Externe Sensoren am gemeinsamen I²C-Bus (Port 0, SDA 8 / SCL 9).
// Der Treiber wird bereits von ESP32_Display_Panel (Touch, IO-Expander) installiert –
// hier wird er nur mitbenutzt (legacy driver/i2c.h, Zugriffe sind pro Transaktion gesperrt).

#include "sensors/sensors.h"

#include <Arduino.h>
#include <driver/i2c.h>
#include <math.h>
#include <string.h>

#include "config.h"
#include "sensors/sensor_config.h"
#include "vehicle_data.h"

namespace {

const i2c_port_t PORT = I2C_NUM_0;
const TickType_t I2C_TO = pdMS_TO_TICKS(20);
SensorStatus status = {false, false, false, false, 0, ""};
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ---------------- I²C-Hilfsfunktionen ----------------
bool rd(uint8_t addr, uint8_t reg, uint8_t *buf, size_t n) {
    bool ok = i2c_master_write_read_device(PORT, addr, &reg, 1, buf, n, I2C_TO) == ESP_OK;
    if (!ok) status.i2cErrors++;
    return ok;
}
bool wr(uint8_t addr, const uint8_t *buf, size_t n) {
    bool ok = i2c_master_write_to_device(PORT, addr, buf, n, I2C_TO) == ESP_OK;
    if (!ok) status.i2cErrors++;
    return ok;
}
bool wr8(uint8_t addr, uint8_t reg, uint8_t val) {
    uint8_t b[2] = {reg, val};
    return wr(addr, b, 2);
}
// Antwortet ein Gerät auf diese Adresse? (nur Adresse senden, keine Daten)
bool ack(uint8_t addr) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_stop(cmd);
    esp_err_t e = i2c_master_cmd_begin(PORT, cmd, I2C_TO);
    i2c_cmd_link_delete(cmd);
    return e == ESP_OK;
}

// Bekannte Adressen abfragen (nicht den ganzen Bus!): Der IO-Expander CH422G auf dem Board
// benutzt die Adressen 0x20–0x3F als Befehle (u. a. LCD-Reset, SD-CS) – ein Suchlauf über
// diesen Bereich kann das Display abschalten. Darum nur diese Adressen:
//   48–4B ADS1115 · 42 u-blox GPS · 68/69 MPU6050
void i2c_scan(char *out, size_t n) {
    // Touch (14/5D) wird bewusst NICHT abgefragt – der GT911 soll nur vom Display-Treiber angesprochen werden
    static const uint8_t KNOWN[] = {0x42, 0x48, 0x49, 0x4A, 0x4B, 0x68, 0x69};
    size_t k = 0;
    out[0] = 0;
    for (uint8_t a : KNOWN) {
        if (ack(a) && k + 4 < n) k += snprintf(out + k, n - k, "%s%02X", k ? " " : "", a);
    }
    if (!k) snprintf(out, n, "keine");
}

bool probe(uint8_t addr, uint8_t reg) {
    uint8_t b[2];
    return i2c_master_write_read_device(PORT, addr, &reg, 1, b, 2, I2C_TO) == ESP_OK;
}

// ---------------- ADS1115 ----------------
const uint8_t ADS_ADDR = 0x48;

// Eine Einzelmessung an Ax gegen GND, ±4,096 V, 128 SPS. Gibt Spannung am ADC zurück.
bool ads_read(int ain, float &volts) {
    uint16_t cfg = 0x8000 | ((0x4 + ain) << 12) | (0x1 << 9) | 0x0100 | (0x4 << 5) | 0x03;
    uint8_t w[3] = {0x01, (uint8_t)(cfg >> 8), (uint8_t)(cfg & 0xFF)};
    if (!wr(ADS_ADDR, w, 3)) return false;
    vTaskDelay(pdMS_TO_TICKS(9));  // Wandlung dauert ~7,8 ms bei 128 SPS
    uint8_t r[2];
    if (!rd(ADS_ADDR, 0x00, r, 2)) return false;
    int16_t raw = (int16_t)((r[0] << 8) | r[1]);
    volts = raw * 4.096f / 32768.0f;
    return true;
}

void ads_poll() {
    for (int i = 0; i < 4; ++i) {
        const AnalogChannel &c = ANALOG_CHANNELS[i];
        if (c.type == AnaType::Off || c.target >= CH_COUNT) continue;
        float v;
        if (!ads_read(i, v)) continue;
        float val = ana_convert(c, v);
        if (!isnan(val)) vehicle::set(c.target, val);
    }
}

// ---------------- MPU6050 ----------------
const uint8_t IMU_ADDR = 0x68;
float imuZero[3] = {0, 0, 0};
float imuFilt[3] = {0, 0, 0};
int zeroSamples = 0;
float zeroSum[3] = {0, 0, 0};

bool imu_init() {
    return wr8(IMU_ADDR, 0x6B, 0x00)      // aufwecken
           && wr8(IMU_ADDR, 0x1A, 0x03)   // Tiefpass ~44 Hz
           && wr8(IMU_ADDR, 0x1C, 0x08);  // ±4 g
}

void imu_poll() {
    uint8_t b[6];
    if (!rd(IMU_ADDR, 0x3B, b, 6)) return;
    float a[3];
    for (int i = 0; i < 3; ++i) {
        int16_t raw = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]);
        a[i] = raw / 8192.0f * 9.81f;
    }
#if IMU_ZERO_ON_START
    // erste Sekunde: Nullpunkt bestimmen (Auto steht still)
    const int N = 1000 / SENS_PERIOD_MS;
    if (zeroSamples < N) {
        for (int i = 0; i < 3; ++i) zeroSum[i] += a[i];
        if (++zeroSamples == N) {
            for (int i = 0; i < 3; ++i) imuZero[i] = zeroSum[i] / N;
        }
        return;
    }
#endif
    for (int i = 0; i < 3; ++i) imuFilt[i] += 0.3f * ((a[i] - imuZero[i]) - imuFilt[i]);
    vehicle::set(CH_IMU_LAT, IMU_LAT_SIGN * imuFilt[IMU_LAT_AXIS]);
    vehicle::set(CH_IMU_LONG, IMU_LONG_SIGN * imuFilt[IMU_LONG_AXIS]);
}

// ---------------- u-blox GPS (NMEA über I²C/DDC) ----------------
const uint8_t GPS_ADDR = 0x42;
char nmea[100];
int nmeaLen = 0;

void ubx_send(uint8_t cls, uint8_t id, const uint8_t *payload, uint16_t len) {
    uint8_t pkt[32];
    if (len + 8 > sizeof(pkt)) return;
    pkt[0] = 0xB5;
    pkt[1] = 0x62;
    pkt[2] = cls;
    pkt[3] = id;
    pkt[4] = len & 0xFF;
    pkt[5] = len >> 8;
    memcpy(pkt + 6, payload, len);
    uint8_t ca = 0, cb = 0;
    for (int i = 2; i < 6 + len; ++i) {
        ca += pkt[i];
        cb += ca;
    }
    pkt[6 + len] = ca;
    pkt[7 + len] = cb;
    // u-blox DDC: Daten werden ohne Registeradresse geschrieben
    wr(GPS_ADDR, pkt, 8 + len);
}

void gps_init() {
    // 10 Hz: M10 versteht CFG-VALSET (CFG-RATE-MEAS = 100 ms), M8/M9 das ältere CFG-RATE.
    const uint8_t valset[] = {0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x21, 0x30, 100, 0};
    ubx_send(0x06, 0x8A, valset, sizeof(valset));
    const uint8_t rate[] = {100, 0, 1, 0, 1, 0};
    ubx_send(0x06, 0x08, rate, sizeof(rate));
}

// Feld n (0 = Satzname) aus einer NMEA-Zeile holen
bool nmea_field(const char *line, int n, char *out, size_t outLen) {
    const char *p = line;
    for (int i = 0; i < n; ++i) {
        p = strchr(p, ',');
        if (!p) return false;
        ++p;
    }
    size_t k = 0;
    while (*p && *p != ',' && *p != '*' && k + 1 < outLen) out[k++] = *p++;
    out[k] = 0;
    return true;
}

void nmea_line(const char *line) {
    if (strlen(line) < 7 || line[0] != '$') return;
    const char *type = line + 3;  // nach "$GP"/"$GN"
    char f[16];
    if (strncmp(type, "RMC", 3) == 0) {
        if (!nmea_field(line, 2, f, sizeof f)) return;
        bool fix = f[0] == 'A';
        portENTER_CRITICAL(&mux);
        status.gpsFix = fix;
        portEXIT_CRITICAL(&mux);
        if (fix && nmea_field(line, 7, f, sizeof f) && f[0]) {
            vehicle::set(CH_GPS_SPEED, atof(f) * 1.852f);  // Knoten -> km/h
        }
    } else if (strncmp(type, "GGA", 3) == 0) {
        if (nmea_field(line, 7, f, sizeof f) && f[0]) vehicle::set(CH_GPS_SATS, atoi(f));
    }
}

void gps_poll() {
    uint8_t av[2];
    if (!rd(GPS_ADDR, 0xFD, av, 2)) return;
    uint16_t avail = (av[0] << 8) | av[1];
    if (avail == 0 || avail == 0xFFFF) return;
    uint8_t buf[128];
    size_t n = avail > sizeof(buf) ? sizeof(buf) : avail;
    if (!rd(GPS_ADDR, 0xFF, buf, n)) return;
    for (size_t i = 0; i < n; ++i) {
        char ch = (char)buf[i];
        if (ch == '\n' || ch == '\r') {
            if (nmeaLen > 0) {
                nmea[nmeaLen] = 0;
                nmea_line(nmea);
                nmeaLen = 0;
            }
        } else if (nmeaLen < (int)sizeof(nmea) - 1 && ch != (char)0xFF) {
            nmea[nmeaLen++] = ch;
        }
    }
}

// ---------------- Task ----------------
void sensor_task(void *) {
    vTaskDelay(pdMS_TO_TICKS(500));  // Display/Touch zuerst initialisieren lassen
    SensorStatus s = {false, false, false, false, 0, ""};
    char found[64] = "aus";
#if SENS_I2C_DIAG
    i2c_scan(found, sizeof found);
    Serial.printf("[I2C] gefundene Adressen (hex): %s  – ADS1115 erwartet 48\n", found);
#endif
#if SENS_ADS1115
    s.ads = probe(ADS_ADDR, 0x01);
#endif
#if SENS_IMU_MPU6050
    s.imu = probe(IMU_ADDR, 0x75) && imu_init();
#endif
#if SENS_GPS_UBLOX
    s.gps = probe(GPS_ADDR, 0xFD);
    if (s.gps) gps_init();
#endif
    portENTER_CRITICAL(&mux);
    status.ads = s.ads;
    status.imu = s.imu;
    status.gps = s.gps;
    memcpy(status.i2cFound, found, sizeof found);
    portEXIT_CRITICAL(&mux);
    Serial.printf("[SENS] ADS1115 %s, MPU6050 %s, GPS %s\n", s.ads ? "OK" : "-", s.imu ? "OK" : "-",
                  s.gps ? "OK" : "-");

    TickType_t last = xTaskGetTickCount();
    uint32_t lastRetry = millis();
    for (;;) {
#if SENS_ADS1115 && SENS_I2C_DIAG
        // Nicht gefunden? Alle 2 s nochmals suchen (z. B. erst nach dem Start angeschlossen)
        if (!s.ads && millis() - lastRetry > 2000) {
            lastRetry = millis();
            if (probe(ADS_ADDR, 0x01)) {
                s.ads = true;
                portENTER_CRITICAL(&mux);
                status.ads = true;
                portEXIT_CRITICAL(&mux);
                Serial.println("[SENS] ADS1115 jetzt gefunden");
            }
        }
#endif
        if (s.ads) ads_poll();
        if (s.imu) imu_poll();
        if (s.gps) gps_poll();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(SENS_PERIOD_MS));
    }
}

}  // namespace

void sensors_start() {
#if DEMO_MODE
    status = {true, true, true, true, 0, "Demo"};  // Demo: Werte kommen aus demo.cpp
#else
    xTaskCreatePinnedToCore(sensor_task, "sens", 4096, nullptr, 3, nullptr, 0);
#endif
}

SensorStatus sensors_status() {
    portENTER_CRITICAL(&mux);
    SensorStatus s = status;
    portEXIT_CRITICAL(&mux);
    return s;
}

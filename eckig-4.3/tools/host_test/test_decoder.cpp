// Host-Test (läuft auf dem PC, nicht auf dem Board): Decoder E90 und Sensor-Kennlinien.
// Bauen und starten im Projektordner:
//   g++ -std=c++17 -I src -DVEHICLE=1 tools/host_test/test_decoder.cpp src/can/decoder_e90.cpp -o host_test && ./host_test
#include <cmath>
#include <cstdio>
#include <cstring>
#include "can/decoder.h"
#include "config.h"
#include "sensors/sensor_config.h"
#include "vehicle_data.h"
#include "warn.h"

static float val[CH_COUNT]; static bool seen[CH_COUNT];
namespace vehicle {
void set(Channel ch, float v) { val[ch] = v; seen[ch] = true; }
ChannelValue get(Channel ch) { return {val[ch], seen[ch]}; }
void setStats(const BusStats &) {}
BusStats getStats() { return {}; }
}
static int fails = 0;
static void expect(const char *name, float got, float want, float tol) {
    bool ok = std::fabs(got - want) <= tol;
    printf("%-34s %9.3f  soll %9.3f  %s\n", name, got, want, ok ? "OK" : "FEHLER");
    if (!ok) ++fails;
}
static void put16(uint8_t *d, int byte, uint16_t v) { d[byte] = v & 0xFF; d[byte + 1] = v >> 8; }

int main() {
    uint8_t d[8];
    // 0x0AA: 3000 1/min -> roh 12000; Pedal roh 1250 -> 50 % (Standard-Kalibrierung)
    memset(d, 0, 8); put16(d, 2, 1250); put16(d, 4, 12000);
    decode_frame(0x0AA, 8, d);
    expect("0x0AA Drehzahl 3000", val[CH_RPM], 3000, 0.01);
    expect("0x0AA Pedal 50 %", val[CH_PEDAL], 50, 0.01);
    expect("0x0AA Pedal roh", val[CH_PEDAL_RAW], 1250, 0.01);
    put16(d, 2, 65064); decode_frame(0x0AA, 8, d);
    expect("0x0AA Pedal begrenzt auf 100", val[CH_PEDAL], 100, 0.01);

    // 0x0A8: Moment 200 Nm -> roh 400 an Bit 12..23; -50 Nm -> roh -100
    memset(d, 0, 8); { uint32_t raw = 400; d[1] = (raw & 0xF) << 4; d[2] = raw >> 4; }
    decode_frame(0x0A8, 8, d); expect("0x0A8 Moment +200 Nm", val[CH_TORQUE], 200, 0.01);
    memset(d, 0, 8); { uint32_t raw = (uint32_t)(-100) & 0xFFF; d[1] = (raw & 0xF) << 4; d[2] = raw >> 4; }
    d[0] = 0xAB; d[1] |= 0x07;  // Prüfsumme/Zähler dürfen nicht stören
    decode_frame(0x0A8, 8, d); expect("0x0A8 Moment -50 Nm", val[CH_TORQUE], -50, 0.01);

    // 0x1A0: 100 km/h -> roh 971 (100.0/0.103), vorwärts; quer +4 m/s² -> 160; längs -2 m/s² -> -80
    memset(d, 0, 8);
    { uint32_t sp = 971, lo = (uint32_t)(-80) & 0xFFF, la = 160;
      d[0] = sp & 0xFF; d[1] = (sp >> 8) | 0x10;            // Bit 12 = MovingForward
      d[2] = lo & 0xFF; d[3] = (lo >> 8) | ((la & 0xF) << 4); d[4] = la >> 4; }
    val[CH_RPM] = 3000; decode_frame(0x1A0, 8, d);
    expect("0x1A0 Tempo 100 km/h", val[CH_SPEED], 100.0, 0.06);
    expect("0x1A0 längs -2,0 m/s²", val[CH_LONG_ACC], -2.0, 0.001);
    expect("0x1A0 quer +4,0 m/s²", val[CH_LAT_ACC], 4.0, 0.001);
    // 240 km/h vorwärts -> roh 2330 (> 2047): ohne Korrektur negativ
    { uint32_t sp = 2330; d[0] = sp & 0xFF; d[1] = (sp >> 8) | 0x10; }
    decode_frame(0x1A0, 8, d); expect("0x1A0 Tempo 240 km/h (Überlauf)", val[CH_SPEED], 240.0, 0.06);
    // rückwärts -5 km/h -> roh -49, Bit 13 = MovingReverse
    { uint32_t sp = (uint32_t)(-49) & 0xFFF; d[0] = sp & 0xFF; d[1] = (sp >> 8) | 0x20; }
    decode_frame(0x1A0, 8, d); expect("0x1A0 Tempo -5 km/h rückwärts", val[CH_SPEED], -5.05, 0.06);

    // 0x1D0: Kühlmittel 92 °C -> 140, Öl 105 °C -> 153, Luftdruck 960 hPa -> 181
    memset(d, 0, 8); d[0] = 140; d[1] = 153; d[3] = 181;
    decode_frame(0x1D0, 8, d);
    expect("0x1D0 Kühlmittel 92 °C", val[CH_COOLANT], 92, 0.01);
    expect("0x1D0 Öl 105 °C", val[CH_OIL_TEMP], 105, 0.01);
    expect("0x1D0 Luftdruck 960 hPa", val[CH_AMB_PRESSURE], 960, 0.01);

    // 0x3B4: 14,1 V -> roh 940; obere 4 Bit von Byte 1 gesetzt (dürfen nicht stören)
    memset(d, 0, 8); d[0] = 940 & 0xFF; d[1] = (940 >> 8) | 0xF0;
    decode_frame(0x3B4, 8, d); expect("0x3B4 Batterie 14,1 V", val[CH_BATTERY], 14.1, 0.001);

    // Gang-Erkennung Schaltgetriebe: 3. Gang = 43,7 1/min pro km/h, braucht 3 Treffer
    val[CH_RPM] = 43.7f * 100.0f; { uint32_t sp = 971; d[0] = sp & 0xFF; d[1] = (sp >> 8) | 0x10; d[2]=d[3]=d[4]=0; }
    for (int i = 0; i < 3; ++i) decode_frame(0x1A0, 8, d);
    expect("Gang aus 4370 1/min bei 100 km/h", val[CH_GEAR], 3, 0.01);

    // unbekannte ID und zu kurze Frames
    expect("unbekannte ID -> false", decode_frame(0x123, 8, d), 0, 0);
    expect("0x0AA mit dlc 4 -> false", decode_frame(0x0AA, 4, d), 0, 0);

    // ---- Sensor-Kennlinien ----
    const AnalogChannel &p = ANALOG_CHANNELS[0], &t = ANALOG_CHANNELS[1];
    expect("Druck 0,5 V -> 0 bar", ana_convert(p, 0.5f / 1.5f), 0, 0.01);
    expect("Druck 2,5 V -> 5 bar", ana_convert(p, 2.5f / 1.5f), 5, 0.01);
    expect("Druck 4,5 V -> 10 bar", ana_convert(p, 4.5f / 1.5f), 10, 0.01);
    expect("Druck 0 V (Kabelbruch) ungültig", std::isnan(ana_convert(p, 0.0f)), 1, 0);
    expect("Druck 5 V (Kurzschluss) ungültig", std::isnan(ana_convert(p, 5.0f / 1.5f)), 1, 0);
    const float T[] = {-40, -20, 0, 20, 60, 100, 120, 150}, R[] = {44864, 15067, 5784, 2480, 594, 186.6f, 113.3f, 58.1f};
    for (int i = 0; i < 8; ++i) {
        char n[48]; snprintf(n, sizeof n, "NTC PST-F1 %.1f Ohm", R[i]);
        expect(n, ana_convert(t, 3.3f * R[i] / (1000.0f + R[i])), T[i], 0.05);
    }
    expect("NTC 105 °C (zwischen Stützstellen)", ana_convert(t, 3.3f * 164.0f / 1164.0f), 105, 0.4);
    expect("NTC offen (3,3 V) ungültig", std::isnan(ana_convert(t, 3.3f)), 1, 0);
    expect("NTC Kurzschluss (0 V) ungültig", std::isnan(ana_convert(t, 0.0f)), 1, 0);
    expect("Kanal A2 -> Diff-Druck", ANALOG_CHANNELS[2].target, CH_DIFF_PRESSURE, 0);
    expect("Kanal A3 -> Getriebeöl", ANALOG_CHANNELS[3].target, CH_GEARBOX_TEMP, 0);

    // ---- Warnstufen (gemeinsam für Display und Web-Seite) ----
    Settings cfg{WARN_COOLANT_HIGH_C, WARN_OIL_HIGH_C, WARN_OIL_COLD_C, WARN_BATT_LOW_V, WARN_OIL_PRESS_LOW_BAR,
                 WARN_DIFF_HIGH_C, WARN_GEARBOX_HIGH_C, RPM_SHIFT, RPM_MAX, 10, true};
    expect("Öl 60 °C -> kalt", (int)warn_level(CH_OIL_TEMP, 60, true, cfg), 1, 0);
    expect("Öl 100 °C -> normal", (int)warn_level(CH_OIL_TEMP, 100, true, cfg), 0, 0);
    expect("Öl 131 °C -> Warnung", (int)warn_level(CH_OIL_TEMP, 131, true, cfg), 2, 0);
    expect("Wasser 113 °C -> Warnung", (int)warn_level(CH_COOLANT, 113, true, cfg), 2, 0);
    expect("Öldruck 0,5 bar, Motor läuft -> Warnung", (int)warn_level(CH_OIL_PRESSURE, 0.5f, true, cfg), 2, 0);
    expect("Öldruck 0,5 bar, Motor aus -> normal", (int)warn_level(CH_OIL_PRESSURE, 0.5f, false, cfg), 0, 0);
    expect("Batterie 11,8 V, Motor läuft -> Warnung", (int)warn_level(CH_BATTERY, 11.8f, true, cfg), 2, 0);
    expect("Diff-Öl 121 °C -> Warnung", (int)warn_level(CH_DIFF_TEMP, 121, true, cfg), 2, 0);
    expect("Getriebeöl 119 °C -> normal", (int)warn_level(CH_GEARBOX_TEMP, 119, true, cfg), 0, 0);
    expect("Getriebeöl 121 °C -> Warnung", (int)warn_level(CH_GEARBOX_TEMP, 121, true, cfg), 2, 0);
    expect("Diff-Druck ohne Warnung", (int)warn_level(CH_DIFF_PRESSURE, 9, true, cfg), 0, 0);
    val[CH_RPM] = 800; expect("Motor läuft bei 800 1/min", engine_running(), 1, 0);
    val[CH_RPM] = 0; expect("Motor aus bei 0 1/min", engine_running(), 0, 0);

    printf("\n%s (%d Fehler)\n", fails ? "FEHLGESCHLAGEN" : "ALLE TESTS OK", fails);
    return fails ? 1 : 0;
}

#pragma once
// Kennlinien der Analogsensoren am ADS1115 (Modul HW-198B, Adresse 0x48).
//
// Alle drei Sensoren sind Bosch Motorsport PST-F 1 (Bestellnummer 0261.544.01F):
//   Druck:      5 V Versorgung, Ausgang 0,5–4,5 V = 0–10 bar (400 mV/bar, ratiometrisch)
//   Temperatur: NTC zwischen Pin 5 und Masse (Pin 4)
// Quelle: Datenblatt Bosch Motorsport "Pressure Sensor Combined PST-F 1".
//
// Beschaltung (siehe docs/stromlaufplan.pdf, Blatt 3 und 5):
//   Druck: Sensorsignal -> 10 kΩ -> Knoten -> 20 kΩ nach GND; Knoten -> 1 kΩ -> Ax, 100 nF nach GND.
//          Der ADS1115 läuft mit 3,3 V und darf höchstens ~3,6 V sehen: 4,5 V -> 3,0 V, Faktor 1,5.
//   NTC:   1 kΩ von 3,3 V (VOUT) an das Sensorsignal, von dort 1 kΩ -> Ax, 100 nF nach GND.
//
// Nach dem Einbau mit einem Referenzmanometer bzw. -thermometer gegenprüfen.

#include <math.h>

#include "vehicle_data.h"

enum class AnaType : uint8_t {
    Off,
    Linear,     // Spannung v0..v1 -> Wert val0..val1
    NtcBeta,    // NTC gegen Masse, Beta-Formel (beliebiger Fühler)
    NtcPstF1,   // NTC des Bosch PST-F 1, Tabelle aus dem Datenblatt
};

struct AnalogChannel {
    AnaType type;
    Channel target;     // in welchen Kanal der Wert geschrieben wird
    float divider;      // Sensor-Spannung = ADC-Spannung × divider
    // Linear: Spannung v0..v1 -> Wert val0..val1 (z. B. 0,5–4,5 V = 0–10 bar)
    float v0, v1, val0, val1;
    // NTC: Sensor gegen Masse, Pull-up r_pullup an v_supply; r25/beta nur für NtcBeta
    float r_pullup, v_supply, r25, beta;
};

// Index = ADS1115-Eingang A0..A3
static const AnalogChannel ANALOG_CHANNELS[4] = {
    // A0: Motoröldruck, PST-F1 Pin 2
    {AnaType::Linear, CH_OIL_PRESSURE, 1.5f, 0.5f, 4.5f, 0.0f, 10.0f, 0, 0, 0, 0},
    // A1: Differentialöl-Temperatur, PST-F1 Pin 5
    {AnaType::NtcPstF1, CH_DIFF_TEMP, 1.0f, 0, 0, 0, 0, 1000.0f, 3.3f, 0, 0},
    // A2: Druck im Differential-Kühlkreis, PST-F1 Pin 2
    {AnaType::Linear, CH_DIFF_PRESSURE, 1.5f, 0.5f, 4.5f, 0.0f, 10.0f, 0, 0, 0, 0},
    // A3: Getriebeöl-Temperatur, PST-F1 Pin 5
    {AnaType::NtcPstF1, CH_GEARBOX_TEMP, 1.0f, 0, 0, 0, 0, 1000.0f, 3.3f, 0, 0},
};

// Ausserhalb dieses Bereichs um v0..v1 gilt ein Drucksensor als nicht angeschlossen bzw.
// defekt (Kabelbruch -> 0 V, Kurzschluss nach Plus -> 5 V): Anzeige "--" statt eines Fantasiewerts.
static const float LINEAR_FAULT_MARGIN_V = 0.25f;

// Kennlinie NTC Bosch PST-F 1, -40 … 150 °C in 10-K-Schritten (Datenblatt, "Characteristic 2")
static const float PSTF1_T0 = -40.0f, PSTF1_STEP = 10.0f;
static const float PSTF1_R[] = {44864.0f, 25524.0f, 15067.0f, 9195.0f, 5784.0f, 3740.0f, 2480.0f,
                                1683.0f,  1167.0f,  824.0f,   594.0f,  434.9f,  323.4f,  244.0f,
                                186.6f,   144.5f,   113.3f,   89.9f,   71.9f,   58.1f};
static const int PSTF1_N = sizeof(PSTF1_R) / sizeof(PSTF1_R[0]);

// Widerstand -> Temperatur, zwischen den Stützstellen in ln(R) interpoliert.
// NAN ausserhalb der Tabelle (Fühler nicht angeschlossen oder kurzgeschlossen).
inline float pstf1_temp(float r) {
    if (!(r <= PSTF1_R[0] * 1.3f) || !(r >= PSTF1_R[PSTF1_N - 1] * 0.8f)) return NAN;
    int i = 0;
    while (i < PSTF1_N - 2 && r < PSTF1_R[i + 1]) ++i;
    float f = (logf(PSTF1_R[i]) - logf(r)) / (logf(PSTF1_R[i]) - logf(PSTF1_R[i + 1]));
    return PSTF1_T0 + (i + f) * PSTF1_STEP;
}

// ADC-Spannung -> physikalischer Wert. NAN = ungültig (wird nicht angezeigt).
inline float ana_convert(const AnalogChannel &c, float v_adc) {
    float v = v_adc * c.divider;
    if (c.type == AnaType::Linear) {
        if (v < c.v0 - LINEAR_FAULT_MARGIN_V || v > c.v1 + LINEAR_FAULT_MARGIN_V) return NAN;
        return c.val0 + (v - c.v0) * (c.val1 - c.val0) / (c.v1 - c.v0);
    }
    // NTC gegen Masse, Pull-up an v_supply: R = Rp * V / (Vs - V)
    if (v <= 0.01f || v >= c.v_supply - 0.01f) return NAN;
    float r = c.r_pullup * v / (c.v_supply - v);
    if (c.type == AnaType::NtcPstF1) return pstf1_temp(r);
    float invT = 1.0f / 298.15f + logf(r / c.r25) / c.beta;
    return 1.0f / invT - 273.15f;
}

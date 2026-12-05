// Dekodierung BMW E90 (E8x/E9x) PT-CAN, 500 kbit/s.
// Quelle der Signaldefinitionen: opendbc bmw_e9x_e8x.dbc
// https://github.com/dzid26/opendbc-BMW-E8x-E9x
//
// WICHTIG: Die DBC sagt nicht, auf welchem Bus (PT-/K-/F-CAN) eine ID liegt.
// Jede ID am eigenen Auto mit SavvyCAN oder CAN_SERIAL_DUMP prüfen und die
// Werte mit ISTA-Istwerten vergleichen, bevor du dich darauf verlässt.

#include "config.h"

#if VEHICLE == VEHICLE_E90

#include "can/bits.h"
#include "can/decoder.h"
#include "vehicle_data.h"

#if !E90_AUTOMATIC
// Schaltgetriebe: Gang aus Verhältnis Drehzahl / Tempo bestimmen.
// Ein neuer Gang wird erst übernommen, wenn er 3 Messungen hintereinander passt
// (filtert Schaltvorgänge und gezogene Kupplung heraus).
static void estimate_gear() {
    static const float table[6] = GEAR_RPM_PER_KMH;
    static int candidate = 0, hits = 0;
    ChannelValue rpm = vehicle::get(CH_RPM), spd = vehicle::get(CH_SPEED);
    if (!rpm.valid || !spd.valid) return;
    if (spd.value < GEAR_MIN_KMH || rpm.value < 600) {
        vehicle::set(CH_GEAR, 0);  // steht / rollt -> "N"
        return;
    }
    float k = rpm.value / spd.value;
    int best = 0;
    for (int g = 0; g < 6; ++g) {
        float dev = (k - table[g]) / table[g];
        if (dev < GEAR_TOLERANCE && dev > -GEAR_TOLERANCE) best = g + 1;
    }
    if (best == 0) return;  // kein Gang passt (z. B. Kupplung getreten) -> letzten Wert behalten
    if (best == candidate) {
        if (++hits >= 3) vehicle::set(CH_GEAR, best);
    } else {
        candidate = best;
        hits = 1;
    }
}
#endif

bool decode_frame(uint32_t id, uint8_t dlc, const uint8_t *d) {
    if (dlc < 2) return false;

    switch (id) {
        case 0x0A8:  // EngineAndBrake (DME): TORQ_AVL 12|12 signed, 0.5 Nm
            if (dlc < 4) return false;
            vehicle::set(CH_TORQUE, le_signed(d, 12, 12) * 0.5f);
            return true;

        case 0x0AA: {  // AccPedal (DME): Pedal 16|16, EngineSpeed 32|16 *0.25 rpm
            if (dlc < 6) return false;
            // Pedal: DBC nennt Faktor 0,04 mit dem Vermerk "Factor to be adjusted" -> Skalierung
            // über PEDAL_RAW_ZERO/PEDAL_RAW_FULL in config.h (Standard = DBC-Faktor), Rohwert
            // zusätzlich als eigener Kanal zum Kalibrieren.
            float raw = static_cast<float>(le_unsigned(d, 16, 16));
            float pct = (raw - PEDAL_RAW_ZERO) * 100.0f / (PEDAL_RAW_FULL - PEDAL_RAW_ZERO);
            vehicle::set(CH_PEDAL_RAW, raw);
            vehicle::set(CH_PEDAL, pct < 0 ? 0 : pct > 100 ? 100 : pct);
            vehicle::set(CH_RPM, le_unsigned(d, 32, 16) * 0.25f);
            return true;
        }

        case 0x1A0: {  // Speed (DSC): VehicleSpeed 0|12 signed *0.103, LongAcc 16|12, LatAcc 28|12 *0.025
            if (dlc < 5) return false;
            // 12 Bit mit Vorzeichen reichen nur bis 211 km/h. Meldet das DSC "MovingForward"
            // (Bit 12, gleiche DBC) und der Wert wäre negativ, ist es ein Überlauf -> ohne
            // Vorzeichen lesen (bis 421 km/h). Über 211 km/h am Auto noch nicht bestätigt.
            int32_t v = le_signed(d, 0, 12);
            if (v < 0 && le_unsigned(d, 12, 1)) v = static_cast<int32_t>(le_unsigned(d, 0, 12));
            vehicle::set(CH_SPEED, v * 0.103f);
            vehicle::set(CH_LONG_ACC, le_signed(d, 16, 12) * 0.025f);
            vehicle::set(CH_LAT_ACC, le_signed(d, 28, 12) * 0.025f);
#if !E90_AUTOMATIC
            estimate_gear();
#endif
            return true;
        }

        case 0x1D0:  // EngineData (DME): TEMP_ENG 0|8 -48, TEMP_EOI 8|8 -48, AIP_ENG 24|8 *2+598 hPa
            if (dlc < 4) return false;
            vehicle::set(CH_COOLANT, d[0] - 48.0f);
            vehicle::set(CH_OIL_TEMP, d[1] - 48.0f);
            vehicle::set(CH_AMB_PRESSURE, d[3] * 2.0f + 598.0f);
            return true;

#if E90_AUTOMATIC
        case 0x1D2: {  // TransmissionDataDisplay (EGS, nur Automatik): GearAct 12|4 -4
            int gear = static_cast<int>(le_unsigned(d, 12, 4)) - 4;
            vehicle::set(CH_GEAR, gear < 0 ? 0 : gear);
            return true;
        }
#endif

        case 0x3B4:  // PowerBatteryVoltage (DME): 0|12 *0.015 V
            vehicle::set(CH_BATTERY, le_unsigned(d, 0, 12) * 0.015f);
            return true;

        default:
            return false;
    }
}

#endif

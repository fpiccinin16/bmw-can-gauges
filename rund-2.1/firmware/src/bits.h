#pragma once
// Kopie aus eckig-4.3/src/can/bits.h
#include <stdint.h>

// Hilfsfunktionen für Intel-/Little-Endian-Signale (Notation "@1" in DBC-Dateien).
// startBit = Bitposition des niederwertigsten Bits, wie in der DBC angegeben.

inline uint32_t le_unsigned(const uint8_t *d, uint8_t startBit, uint8_t length) {
    uint64_t raw = 0;
    for (int i = 7; i >= 0; --i) raw = (raw << 8) | d[i];
    raw >>= startBit;
    if (length < 32) raw &= ((1ULL << length) - 1);
    return static_cast<uint32_t>(raw);
}

inline int32_t le_signed(const uint8_t *d, uint8_t startBit, uint8_t length) {
    uint32_t u = le_unsigned(d, startBit, length);
    uint32_t sign = 1UL << (length - 1);
    return static_cast<int32_t>((u ^ sign) - sign);  // Zweierkomplement erweitern
}

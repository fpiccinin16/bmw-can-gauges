#pragma once
#include <stdint.h>

// Wird vom CAN-Task für jedes empfangene Frame aufgerufen.
// Gibt true zurück, wenn die ID bekannt war und dekodiert wurde.
bool decode_frame(uint32_t id, uint8_t dlc, const uint8_t *data);

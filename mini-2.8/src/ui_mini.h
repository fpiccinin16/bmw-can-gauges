#pragma once
#include <stdint.h>

// Pixel-GUI für 320 × 240 (quer). Werte kommen aus einer eingebauten Demo.
void ui_mini_create();
void ui_mini_update(uint32_t nowMs);   // alle ~100 ms aufrufen (LVGL-Kontext)

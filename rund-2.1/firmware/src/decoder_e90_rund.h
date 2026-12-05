// E90 (N52) PT-CAN für das runde Display: passiv mitlesen, Werte in RundWerte-Kanäle.
#pragma once
#include <stdint.h>

#include "ui_rund.h"

// Für jedes empfangene Frame aufrufen (CAN-Task). true = ID bekannt.
bool e90_dekodieren(uint32_t id, uint8_t dlc, const uint8_t *d);
// Aktuelle Werte übernehmen (Loop); ein Wert gilt 2 s nach dem letzten Frame.
void e90_werte(RundWerte &w, uint32_t now_ms);
// Welche Seiten das runde Display mit dem E90 zeigt (Bitmaske für ui_rund_create)
uint32_t e90_sichtbar();

#pragma once

// Startet den TWAI-Treiber (Listen-only) und den CAN-Task auf Kern 0.
// Gibt false zurück, wenn der Treiber nicht installiert werden konnte.
bool can_bus_start();

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <stdint.h>

// ---- Nur für die Fehlerspeicher-Diagnose (DIAG_ENABLED) ----
// Normalbetrieb ist immer Listen-only. Für eine Diagnose-Abfrage schaltet der
// CAN-Task kurz auf "normal" (sendet/bestätigt), danach sofort zurück.

struct CanFrame {
    uint32_t id;
    uint8_t dlc;
    uint8_t data[8];
};

// Modus wechseln (wird im CAN-Task ausgeführt, blockiert bis erledigt). true = ok
bool can_set_listen_only(bool listenOnly);
// Frame senden – nur möglich, wenn gerade nicht Listen-only
bool can_transmit(uint32_t id, const uint8_t *data, uint8_t len);
// Frames mit dieser ID zusätzlich in die Queue kopieren (nullptr = aus)
void can_route_id(uint32_t id, QueueHandle_t q);

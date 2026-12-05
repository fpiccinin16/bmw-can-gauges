#include "can/can_bus.h"

#include <Arduino.h>
#include <driver/twai.h>
#include <string.h>

#include "can/decoder.h"
#include "config.h"
#include "vehicle_data.h"

namespace {

// Moduswechsel-Anfrage an den CAN-Task
volatile int modeRequest = -1;  // -1 = keine, 0 = normal, 1 = listen-only
SemaphoreHandle_t modeDone = nullptr;
volatile bool modeOk = false;
volatile bool listenOnlyNow = CAN_LISTEN_ONLY;
volatile uint32_t routeId = 0;
QueueHandle_t routeQ = nullptr;

bool install(bool listenOnly) {
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)CAN_TX_PIN, (gpio_num_t)CAN_RX_PIN,
                                                          listenOnly ? TWAI_MODE_LISTEN_ONLY : TWAI_MODE_NORMAL);
    g.rx_queue_len = 64;
    g.tx_queue_len = 8;
#if CAN_BITRATE_KBPS == 500
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
#elif CAN_BITRATE_KBPS == 100
    twai_timing_config_t t = TWAI_TIMING_CONFIG_100KBITS();
#else
#error "CAN_BITRATE_KBPS: nur 500 oder 100 vorgesehen"
#endif
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (twai_driver_install(&g, &t, &f) != ESP_OK) return false;
    if (twai_start() != ESP_OK) return false;
    listenOnlyNow = listenOnly;
    return true;
}

void apply_mode_request() {
    int req = modeRequest;
    if (req < 0) return;
    modeRequest = -1;
    twai_stop();
    twai_driver_uninstall();
    modeOk = install(req == 1);
    if (!modeOk) install(true);  // im Fehlerfall sicher zurück auf Listen-only
    Serial.printf("[CAN] Modus: %s\n", listenOnlyNow ? "LISTEN-ONLY" : "NORMAL (Diagnose)");
    xSemaphoreGive(modeDone);
}

const char *state_name(twai_state_t s) {
    switch (s) {
        case TWAI_STATE_STOPPED: return "STOP";
        case TWAI_STATE_RUNNING: return "RUN";
        case TWAI_STATE_BUS_OFF: return "BUS-OFF";
        case TWAI_STATE_RECOVERING: return "RECOVER";
        default: return "?";
    }
}

[[maybe_unused]] void dump_frame(const twai_message_t &m) {
    char line[80];
    int n = snprintf(line, sizeof(line), "t=%lu id=%03lX dlc=%u data=", (unsigned long)millis(),
                     (unsigned long)m.identifier, m.data_length_code);
    for (int i = 0; i < m.data_length_code && n < (int)sizeof(line) - 3; ++i) {
        n += snprintf(line + n, sizeof(line) - n, "%02X", m.data[i]);
    }
    Serial.println(line);
}

void can_task(void *) {
    uint32_t total = 0, windowCount = 0, lastFrameMs = 0;
    uint32_t windowStart = millis();
    vehicle::BusStats stats = {0, 0, 0, 0, false, "RUN"};

    for (;;) {
        apply_mode_request();
        twai_message_t msg;
        if (twai_receive(&msg, pdMS_TO_TICKS(listenOnlyNow ? 100 : 5)) == ESP_OK) {
            if (routeQ && msg.identifier == routeId) {
                CanFrame fr{msg.identifier, msg.data_length_code, {0}};
                memcpy(fr.data, msg.data, 8);
                xQueueSend(routeQ, &fr, 0);
            }
            ++total;
            ++windowCount;
            lastFrameMs = millis();
            if (!msg.rtr) {
                decode_frame(msg.identifier, msg.data_length_code, msg.data);
            }
#if CAN_SERIAL_DUMP
            dump_frame(msg);
#endif
        }

        // Einmal pro Sekunde Statistik aktualisieren
        uint32_t now = millis();
        if (now - windowStart >= 1000) {
            twai_status_info_t info;
            if (twai_get_status_info(&info) == ESP_OK) {
                stats.rxErrors = info.rx_error_counter;
                stats.rxMissed = info.rx_missed_count;
                stats.state = state_name(info.state);
                if (info.state == TWAI_STATE_BUS_OFF) {
                    twai_initiate_recovery();  // im Listen-only praktisch nie nötig
                } else if (info.state == TWAI_STATE_STOPPED) {
                    twai_start();
                }
            }
            stats.framesTotal = total;
            stats.framesPerSecond = windowCount * 1000 / (now - windowStart);
            stats.busActive = (now - lastFrameMs) < 1000;
            vehicle::setStats(stats);
            windowCount = 0;
            windowStart = now;
        }
    }
}

}  // namespace

bool can_bus_start() {
    modeDone = xSemaphoreCreateBinary();
    if (!install(CAN_LISTEN_ONLY)) {
        Serial.println("[CAN] Treiber-Start fehlgeschlagen");
        return false;
    }
    Serial.printf("[CAN] gestartet: %d kbit/s, %s\n", CAN_BITRATE_KBPS,
                  CAN_LISTEN_ONLY ? "LISTEN-ONLY" : "NORMAL (sendet ACKs!)");

    // Kern 0, damit LVGL auf Kern 1 nicht gestört wird
    xTaskCreatePinnedToCore(can_task, "can", 4096, nullptr, 5, nullptr, 0);
    return true;
}

bool can_set_listen_only(bool listenOnly) {
    if (!modeDone) return false;
    if (listenOnlyNow == listenOnly) return true;
    modeRequest = listenOnly ? 1 : 0;
    if (xSemaphoreTake(modeDone, pdMS_TO_TICKS(1000)) != pdTRUE) return false;
    return modeOk && listenOnlyNow == listenOnly;
}

bool can_transmit(uint32_t id, const uint8_t *data, uint8_t len) {
    if (listenOnlyNow || len > 8) return false;
    twai_message_t m = {};
    m.identifier = id;
    m.data_length_code = len;
    memcpy(m.data, data, len);
    return twai_transmit(&m, pdMS_TO_TICKS(50)) == ESP_OK;
}

void can_route_id(uint32_t id, QueueHandle_t q) {
    routeId = id;
    routeQ = q;
}

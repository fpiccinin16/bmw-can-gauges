// BMW CAN-Display – Waveshare ESP32-S3-Touch-LCD-4.3B
//
// Aufbau:
//   Kern 0: CAN-Task (TWAI, Listen-only) -> decoder_<auto>.cpp -> vehicle_data
//   Kern 1: LVGL-Task (aus lvgl_v8_port) + loop() aktualisiert die Oberfläche
//
// Display-/Touch-Treiber: ESP32_Display_Panel mit der fertigen Board-Konfiguration
// BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_4_3_B (Pins, Timings, CH422G, GT911).

#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>

#include "can/can_bus.h"
#include "config.h"
#if QUELLE_MHD
#include "mhd/mhd_quelle.h"
#endif
#include "demo.h"
#include "diag/dtc.h"
#include "lvgl_v8_port.h"
#include "sensors/sensors.h"
#include "vehicle_data.h"
#include "logging/sd_log.h"
#include "net/web.h"
#include "settings.h"
#include "ui/ui.h"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.printf("\n=== BMW CAN-Display (%s) ===\n", VEHICLE_NAME);
    settings::load();  // Warngrenzen usw. aus dem Flash (Standard: config.h)

    // ---- Display und Touch ----
    Board *board = new Board();
    board->init();
#if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd = board->getLCD();
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    auto lcd_bus = lcd->getBus();
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
        // Bounce-Buffer: mehr Bandbreite aus dem PSRAM, verhindert Flackern
        static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 10);
        // Pixeltakt senken, damit WLAN und Display sich die PSRAM-Bandbreite teilen können (config.h)
        if (LCD_PCLK_HZ) static_cast<BusRGB *>(lcd_bus)->configRGB_FreqHz(LCD_PCLK_HZ);
    }
#endif
#endif
    if (!board->begin()) {
        Serial.println("[DISPLAY] Board-Init fehlgeschlagen");
        while (true) delay(1000);
    }
    lvgl_port_init(board->getLCD(), board->getTouch());

    // SD-Karte: CS hängt am IO-Expander (EXIO4) und bleibt dauerhaft aktiv (LOW)
    board->getIO_Expander()->getBase()->digitalWrite(SD_CS_EXIO, 0);

    lvgl_port_lock(-1);
    ui_create();
    lvgl_port_unlock();

    // ---- Datenquelle ----
#if DEMO_MODE
    Serial.println("[DEMO] simulierte Werte aktiv – CAN ist AUS");
    demo_start();
#elif QUELLE_MHD
    Serial.println("[MHD] Quelle MHD-WLAN, nur lesen");   // Start nach dem Hotspot, siehe unten
#else
    if (!can_bus_start()) {
        Serial.println("[CAN] nicht gestartet – Verkabelung und Pins pruefen");
    }
#endif
    sensors_start();  // ADS1115, IMU, GPS am I²C-Bus (im Demo-Modus simuliert)
    sd_log_start();   // CSV-Logging auf microSD
#if WIFI_ENABLED
    web_start();      // Hotspot + Web-Seite (http://192.168.4.1)
#endif
#if QUELLE_MHD
    mhd_start();      // nach dem Hotspot: WLAN läuft dann als AP + Client
#endif
}

#if QUELLE_MHD
// MHD-Kanäle in die Messkanäle des eckigen Displays übernehmen (Zuordnung src/mhd/mhd_kanaele.h)
static void mhd_uebernehmen() {
    MhdDaten d = mhd_daten();
    uint32_t now = millis();
    for (int i = 0; i < MHD_N_KANAELE; ++i) {
        if (!d.ok_k[i] || now - d.zeit_k[i] > 10000) continue;
        const MhdKanal &k = MHD_KANAELE[i];
        float v = d.roh_k[i] * k.faktor + k.offset;
        if (k.relativ) v -= P_UMGEBUNG_BAR;
        switch (k.kanal) {
            case K_DREHZ: vehicle::set(CH_RPM, v); break;
            case K_TEMPO: vehicle::set(CH_SPEED, v); break;
            case K_KUEHL: vehicle::set(CH_COOLANT, v); break;
            case K_OEL: vehicle::set(CH_OIL_TEMP, v); break;
            case K_GASPEDAL: vehicle::set(CH_PEDAL, v); break;
            case K_BATT: vehicle::set(CH_BATTERY, v); break;
            case K_GETRIEBE: vehicle::set(CH_GEARBOX_TEMP, v); break;
            case K_GANG: if (v >= 0) vehicle::set(CH_GEAR, v); break;   // R wird nicht angezeigt
            case K_DROSSEL: break;   // keine Kachel
            default: break;   // Ladedruck usw.: noch keine Kachel im eckigen Display
        }
    }
}
#endif

void loop() {
#if QUELLE_MHD
    mhd_uebernehmen();
#endif
    dtc_poll();  // Fehlerspeicher-Abfragen weiterführen
    // Oberfläche 10x pro Sekunde aktualisieren
    if (lvgl_port_lock(50)) {
        ui_update();
        lvgl_port_unlock();
    }
    delay(100);
}

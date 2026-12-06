// BMW F20 – rundes Display (Waveshare ESP32-S3-Touch-LCD-2.1, 480 × 480)
//
// Display, Touch und IO-Expander über ESP32_Display_Panel mit der fertigen Board-Konfiguration
// BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_2_1 (ST7701 RGB, CST820, TCA9554, Hintergrundlicht GPIO 6).
//
//   demo: simulierte Werte, CAN aus
//   e90 : E90 (N52) PT-CAN passiv mitlesen, Signale aus opendbc (decoder_e90_rund.cpp)
//   mhd : F20 über den MHD-WLAN-Adapter (DME/Getriebe/VTG, nur lesen)
//   f20 : CAN passiv mitlesen. Die F20-Signale sind noch nicht ermittelt (keine öffentlichen IDs),
//         deshalb zeigen die Werte «--». Die Frames gehen über USB an den Laptop (Mitschnitt).

#include <Arduino.h>
#include <driver/twai.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include <math.h>

#include "config.h"
#include "lvgl_v8_port.h"
#include "ui_rund.h"
#include "ota.h"
#include "messlog.h"
#if QUELLE_MHD
#include "mhd_quelle.h"
#endif
#ifndef FAHRZEUG_E90
#define FAHRZEUG_E90 0
#endif
#if FAHRZEUG_E90
#include "decoder_e90_rund.h"
#endif

using namespace esp_panel::drivers;
using namespace esp_panel::board;

namespace {

RundWerte werte;

#if !DEMO_MODE && !QUELLE_MHD
volatile uint32_t letzterFrameMs = 0;
volatile uint32_t framesGesamt = 0;

void can_task(void *) {
    uint32_t fenster = 0, fensterStart = millis();
    for (;;) {
        twai_message_t m;
        if (twai_receive(&m, pdMS_TO_TICKS(100)) == ESP_OK) {
            letzterFrameMs = millis();
            ++framesGesamt;
            ++fenster;
#if FAHRZEUG_E90
            e90_dekodieren(m.identifier, m.data_length_code, m.data);   // E90: Signale aus opendbc
#endif
            // F20: decoder_f20 kommt hierhin, sobald die IDs aus Mitschnitt + ENET-Referenz bestimmt sind.
#if CAN_SERIAL_DUMP
            if (Serial) {
                char z[64];
                int n = snprintf(z, sizeof(z), "t=%lu id=%03lX dlc=%u data=", (unsigned long)letzterFrameMs,
                                 (unsigned long)m.identifier, m.data_length_code);
                for (int i = 0; i < m.data_length_code && i < 8; ++i) n += snprintf(z + n, sizeof(z) - n, "%02X", m.data[i]);
                Serial.println(z);
            }
#endif
        }
        uint32_t jetzt = millis();
        if (jetzt - fensterStart >= 5000) {
            twai_status_info_t s;
            if (twai_get_status_info(&s) == ESP_OK) {
                Serial.printf("[CAN] %lu fr/s, gesamt %lu, RX-Fehler %lu, verpasst %lu\n",
                              (unsigned long)(fenster * 1000 / (jetzt - fensterStart)), (unsigned long)framesGesamt,
                              (unsigned long)s.rx_error_counter, (unsigned long)s.rx_missed_count);
                if (s.state == TWAI_STATE_STOPPED) twai_start();
            }
            fenster = 0;
            fensterStart = jetzt;
        }
    }
}

bool can_start() {
    // Nur mitlesen: TWAI_MODE_LISTEN_ONLY sendet weder Daten noch ACK-Bits.
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)CAN_TX_PIN, (gpio_num_t)CAN_RX_PIN,
                                                          TWAI_MODE_LISTEN_ONLY);
    g.rx_queue_len = 64;
#if CAN_BITRATE_KBPS == 500
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
#else
#error "CAN_BITRATE_KBPS: nur 500 vorgesehen"
#endif
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (twai_driver_install(&g, &t, &f) != ESP_OK) return false;
    if (twai_start() != ESP_OK) return false;
    xTaskCreatePinnedToCore(can_task, "can", 4096, nullptr, 5, nullptr, 0);
    return true;
}
#endif

void werte_aktualisieren(uint32_t now) {
#if DEMO_MODE
    // Simulierte Fahrt: Ladedruck pendelt, Temperaturen steigen langsam bis in den Warnbereich
    float t = now / 1000.0f;
    float last = 0.5f + 0.5f * sinf(t * 0.6f);
    float *w = werte.wert;
    w[K_LADE] = 0.45f + 0.9f * sinf(t * 0.6f) + 0.25f * sinf(t * 2.1f);
    w[K_OEL] = 60.0f + fmodf(t * 1.5f, 80.0f);
    w[K_KUEHL] = 50.0f + fmodf(t * 1.2f, 72.0f);
    w[K_DREHZ] = 900.0f + 5000.0f * last;
    w[K_OELDRUCK] = 1.5f + w[K_DREHZ] / 2500.0f;
    w[K_ANSAUG] = 25.0f + 15.0f * last;
    w[K_AUSSEN] = 8.0f;
    w[K_GASPEDAL] = 100.0f * last;
    w[K_RAIL] = 50.0f + 150.0f * last;
    w[K_LAMBDA] = 14.7f * (1.0f - 0.18f * last);   // als AFR
    w[K_BATT] = 14.2f;
    w[K_TEMPO] = 60.0f + 80.0f * last;
    w[K_GETRIEBE] = 45.0f + fmodf(t * 1.0f, 60.0f);
    w[K_VTG] = 10.0f + 250.0f * last;
    w[K_GANG] = 1.0f + (int)(last * 7.0f);
    w[K_LUFTMASSE] = 15.0f + 380.0f * last;
    w[K_DROSSEL] = 100.0f * last;
    for (bool &o : werte.ok) o = true;
    werte.can = CanStatus::Demo;
#elif QUELLE_MHD
    // Werte über den MHD-Adapter (Zuordnung src/mhd_kanaele.h), Rohwerte auf der letzten Seite.
    static char roh[260];
    MhdDaten d = mhd_daten();
    bool frisch = d.verbunden && now - d.letzte_antwort_ms < 2000;
    werte.meldung = !d.wlan ? "KEIN MHD-WLAN" : !d.verbunden ? "MHD BELEGT?" : !frisch ? "DME ANTWORTET NICHT" : nullptr;
    // oben: OK, sobald die DME antwortet; voller Messspeicher wird mit angezeigt
    werte.hinweis = frisch ? (MHD_MESSLOG && messlog_voll() ? "OK  LOG VOLL" : "OK") : nullptr;
    werte.can = frisch ? CanStatus::Aktiv : CanStatus::Keine;
    // Kanäle umrechnen (Tabelle src/mhd_kanaele.h); ein Wert gilt 10 s nach der letzten Antwort
    for (bool &o : werte.ok) o = false;
    for (int i = 0; i < MHD_N_KANAELE; ++i) {
        const MhdKanal &k = MHD_KANAELE[i];
        if (!frisch || !d.ok_k[i] || now - d.zeit_k[i] > 10000) continue;
        float v = d.roh_k[i] * k.faktor + k.offset;
        if (k.relativ) v -= P_UMGEBUNG_BAR;
        werte.wert[k.kanal] = v;
        werte.ok[k.kanal] = true;
    }
    int n = snprintf(roh, sizeof roh, "ROHWERTE DME  %s\n", frisch ? "OK" : "--");
    for (int i = 0; i < MHD_N_KANAELE && n < (int)sizeof roh - 40; ++i)
        n += snprintf(roh + n, sizeof roh - n, d.ok_k[i] ? "%04X %s %ld\n" : "%04X %s --\n", MHD_KANAELE[i].did,
                      MHD_KANAELE[i].kurz, (long)d.roh_k[i]);
    for (int i = 0; i < MHD_N_BEOBACHTEN && i < 4 && n < (int)sizeof roh - 40; ++i)   // höchstens 4 Zeilen
        n += snprintf(roh + n, sizeof roh - n, d.ok_b[i] ? "%s %ld\n" : "%s --\n", MHD_BEOBACHTEN[i].kurz,
                      (long)d.roh_b[i]);   // Name enthält die Kennung schon
    snprintf(roh + n, sizeof roh - n, "ANFRAGEN/S %lu\nLOG %lu KB%s", (unsigned long)d.anfragen_pro_s,
             (unsigned long)messlog_kb(), messlog_voll() ? " VOLL" : "");
    werte.roh = roh;

    // Fehlerspeicher-Seite (Taste «LESEN», nur lesen). Für das runde Display: zentriert, kurze Zeilen,
    // Steuergerät gedimmt, Codes hell, aktive Fehler rot, höchstens 12 Zeilen (der Rest steht im Messprotokoll).
    static char ftext[900];
    int fz = mhd_fehler_zustand();
    if (fz == 0) {
        werte.fehler = nullptr;
    } else if (fz == 1) {
        snprintf(ftext, sizeof ftext, "#8F4E1A FEHLERSPEICHER#\n\nLESE STEUERGERÄT\n%d / %d", mhd_fehler_fortschritt() + 1, MHD_N_SG);
        werte.fehler = ftext;
    } else {
        const MhdFehlerSg *e = mhd_fehler_ergebnis();
        int k = snprintf(ftext, sizeof ftext, "#8F4E1A FEHLERSPEICHER#\n\n");
        int ohne = 0, still = 0, mit = 0, zeilen = 0, weggelassen = 0;
        for (int i = 0; e && i < MHD_N_SG; ++i) {
            if (e[i].zustand != 0) { ++still; continue; }
            if (e[i].anzahl == 0) { ++ohne; continue; }
            ++mit;
            int codes = e[i].anzahl < MHD_FEHLER_MAX ? e[i].anzahl : MHD_FEHLER_MAX;
            int bedarf = 1 + (codes + 1) / 2;
            if (zeilen + bedarf > 12 || k > (int)sizeof ftext - 120) { ++weggelassen; continue; }
            const char *nm = mhd_sg_name(e[i].sg);
            if (nm) k += snprintf(ftext + k, sizeof ftext - k, "#8F4E1A %s  %d#\n", nm, e[i].anzahl);
            else k += snprintf(ftext + k, sizeof ftext - k, "#8F4E1A SG %02X  %d#\n", e[i].sg, e[i].anzahl);
            for (int j = 0; j < codes; ++j) {
                bool aktiv = e[i].status[j] & 0x01;
                k += snprintf(ftext + k, sizeof ftext - k, aktiv ? "#E2231A %06lX#%s" : "%06lX%s", (unsigned long)e[i].code[j],
                              (j % 2 == 1 || j + 1 == codes) ? "\n" : "  ");
            }
            zeilen += bedarf;
        }
        if (mit == 0) k += snprintf(ftext + k, sizeof ftext - k, "KEINE FEHLER\n");
        if (weggelassen) k += snprintf(ftext + k, sizeof ftext - k, "#8F4E1A +%d WEITERE (IM PROTOKOLL)#\n", weggelassen);
        k += snprintf(ftext + k, sizeof ftext - k, "\n#8F4E1A %d OHNE FEHLER", ohne);
        if (still) k += snprintf(ftext + k, sizeof ftext - k, " / %d STUMM", still);
        snprintf(ftext + k, sizeof ftext - k, "#");
        werte.fehler = ftext;
    }
#else
#if FAHRZEUG_E90
    e90_werte(werte, now);
#else
    // Noch kein Decoder für den F20 -> Werte unbekannt ("--")
    for (bool &o : werte.ok) o = false;
#endif
    werte.can = (framesGesamt && now - letzterFrameMs < 1000) ? CanStatus::Aktiv : CanStatus::Keine;
#endif
}

// Welche Seiten gezeigt werden: Demo alle; MHD die Kanäle aus src/mhd_kanaele.h (plus Ladedruck als
// Hauptseite); CAN vorerst die drei Grundwerte.
uint32_t sichtbare_seiten() {
#if DEMO_MODE
    return (1u << N_KANAL) - 1;
#elif QUELLE_MHD
    uint32_t m = 1u << K_LADE;
    for (const MhdKanal &k : MHD_KANAELE) m |= 1u << k.kanal;
    return m;
#else
#if FAHRZEUG_E90
    return e90_sichtbar();
#else
    return (1u << K_LADE) | (1u << K_OEL) | (1u << K_KUEHL);
#endif
#endif
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.printf("\n=== BMW F20 rundes Display (%s) ===\n", DEMO_MODE ? "DEMO" : QUELLE_MHD ? "MHD-WLAN" : FAHRZEUG_E90 ? "E90 CAN listen-only" : "CAN listen-only");

    Board *board = new Board();
    board->init();
#if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd = board->getLCD();
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    auto lcd_bus = lcd->getBus();
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
        static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 20);  // grösser = robuster gegen WLAN-Last
    }
#endif
#endif
    if (!board->begin()) {
        Serial.println("[DISPLAY] Board-Init fehlgeschlagen");
        while (true) delay(1000);
    }
    lvgl_port_init(board->getLCD(), board->getTouch());

    lvgl_port_lock(-1);
    ui_rund_create(sichtbare_seiten());
    lvgl_port_unlock();

#if QUELLE_MHD
    mhd_start();
    Serial.println("[MHD] Quelle MHD-WLAN, nur lesen (UDS 0x22)");
#elif !DEMO_MODE
    if (!can_start()) Serial.println("[CAN] Start fehlgeschlagen");
    else Serial.println("[CAN] Listen-only, 500 kbit/s, RX GPIO 44");
#endif
}

void loop() {
    uint32_t now = millis();
    // 3 s drücken: Update-Modus ein (nochmals 3 s: Abbruch = Neustart)
    if (ui_rund_langdruck_abholen()) {
        if (ota_aktiv()) {
            ESP.restart();
        } else {
#if QUELLE_MHD
            mhd_stop();   // WLAN freigeben (CAN läuft im Listen-only einfach weiter)
#endif
            ota_start();
        }
    }
#if QUELLE_MHD
    if (ui_rund_fehler_tippen_abholen()) mhd_fehler_start();
#endif
    if (ota_aktiv()) {
        if (lvgl_port_lock(50)) {
            ui_rund_vollbild(ota_text());
            lvgl_port_unlock();
        }
        delay(200);
        return;
    }
    werte_aktualisieren(now);
    if (lvgl_port_lock(50)) {
        ui_rund_update(werte, now);
        lvgl_port_unlock();
    }
    delay(50);
}

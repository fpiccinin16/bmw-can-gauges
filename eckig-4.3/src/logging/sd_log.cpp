#include "logging/sd_log.h"

#include <Arduino.h>
#include <dirent.h>
#include <driver/sdspi_host.h>
#include <esp_vfs_fat.h>
#include <sdmmc_cmd.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "config.h"
#include "settings.h"
#include "vehicle_data.h"

namespace {

LogStatus st = {false, false, "", 0, 0};
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
sdmmc_card_t *card = nullptr;
FILE *fp = nullptr;
volatile bool wantNewFile = false;

const char *COLS[] = {"rpm",        "speed_kmh", "coolant_c",     "oil_c",   "pedal_pct", "torque_nm", "batt_v",
                      "lat_can",    "long_can",  "gear",          "amb_hpa", "oil_bar",   "diff_oil_c",
                      "diff_bar",   "gearbox_oil_c", "lat_imu", "long_imu",  "gps_kmh",   "gps_sats",
                      "pedal_raw"};
static_assert(sizeof(COLS) / sizeof(COLS[0]) == CH_COUNT, "COLS: eine Spalte pro Kanal");

bool mount() {
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    spi_bus_config_t bus = {};
    bus.mosi_io_num = SD_PIN_MOSI;
    bus.miso_io_num = SD_PIN_MISO;
    bus.sclk_io_num = SD_PIN_SCK;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 4000;
    if (spi_bus_initialize((spi_host_device_t)host.slot, &bus, SDSPI_DEFAULT_DMA) != ESP_OK) return false;

    // CS liegt am IO-Expander und wird in main.cpp dauerhaft auf LOW gesetzt
    sdspi_device_config_t dev = SDSPI_DEVICE_CONFIG_DEFAULT();
    dev.gpio_cs = GPIO_NUM_NC;
    dev.host_id = (spi_host_device_t)host.slot;

    esp_vfs_fat_sdmmc_mount_config_t mc = {};
    mc.format_if_mount_failed = false;
    mc.max_files = 4;
    mc.allocation_unit_size = 16 * 1024;
    if (esp_vfs_fat_sdspi_mount(SD_MOUNT, &host, &dev, &mc, &card) != ESP_OK) return false;
    mkdir(LOG_DIR, 0777);
    return true;
}

// nächste freie Nummer LOG_NNNN.csv suchen
void open_next_file() {
    if (fp) {
        fclose(fp);
        fp = nullptr;
    }
    int maxNum = 0;
    DIR *d = opendir(LOG_DIR);
    if (d) {
        while (dirent *e = readdir(d)) {
            int n;
            if (sscanf(e->d_name, "LOG_%d.CSV", &n) == 1 || sscanf(e->d_name, "LOG_%d.csv", &n) == 1) {
                if (n > maxNum) maxNum = n;
            }
        }
        closedir(d);
    }
    char name[32], path[64];
    snprintf(name, sizeof name, "LOG_%04d.csv", maxNum + 1);
    snprintf(path, sizeof path, LOG_DIR "/%s", name);
    fp = fopen(path, "w");
    if (!fp) return;
    fprintf(fp, "time_s");
    for (int i = 0; i < CH_COUNT; ++i) fprintf(fp, ",%s", COLS[i]);
    fprintf(fp, "\n");
    portENTER_CRITICAL(&mux);
    strncpy(st.file, name, sizeof st.file - 1);
    st.lines = 0;
    portEXIT_CRITICAL(&mux);
}

void log_task(void *) {
    uint32_t lastFlush = millis();
    bool needFile = true;
    for (;;) {
        const Settings &cfg = settings::get();
        uint32_t period = 1000 / (cfg.logHz ? cfg.logHz : 10);
        bool active = true;
#if LOG_ONLY_WHEN_ACTIVE && !DEMO_MODE
        active = vehicle::getStats().busActive;
#endif
        bool rec = cfg.logEnabled && active;
        if (wantNewFile) {
            wantNewFile = false;
            needFile = true;
        }
        if (rec) {
            if (needFile || !fp) {
                open_next_file();
                needFile = false;
            }
            if (fp) {
                fprintf(fp, "%.2f", millis() / 1000.0f);
                for (int i = 0; i < CH_COUNT; ++i) {
                    ChannelValue c = vehicle::get((Channel)i);
                    if (c.valid) fprintf(fp, ",%.3f", c.value);
                    else fputs(",", fp);
                }
                fputc('\n', fp);
                portENTER_CRITICAL(&mux);
                st.lines++;
                portEXIT_CRITICAL(&mux);
            }
        }
        if (fp && millis() - lastFlush > 1000) {
            fflush(fp);
            fsync(fileno(fp));
            lastFlush = millis();
        }
        portENTER_CRITICAL(&mux);
        st.recording = rec && fp;
        portEXIT_CRITICAL(&mux);
        vTaskDelay(pdMS_TO_TICKS(period));
    }
}

}  // namespace

bool sd_log_start() {
    bool ok = mount();
    portENTER_CRITICAL(&mux);
    st.cardOk = ok;
    st.cardMB = ok && card ? (uint32_t)(((uint64_t)card->csd.capacity * card->csd.sector_size) >> 20) : 0;
    portEXIT_CRITICAL(&mux);
    Serial.printf("[SD] %s\n", ok ? "Karte eingebunden" : "keine Karte / Fehler");
    if (!ok) return false;
    xTaskCreatePinnedToCore(log_task, "log", 4096, nullptr, 1, nullptr, 0);
    return true;
}

LogStatus sd_log_status() {
    portENTER_CRITICAL(&mux);
    LogStatus s = st;
    portEXIT_CRITICAL(&mux);
    return s;
}

void sd_log_new_file() { wantNewFile = true; }

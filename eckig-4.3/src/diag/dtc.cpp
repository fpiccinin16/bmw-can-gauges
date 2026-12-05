#include "diag/dtc.h"

#include <Arduino.h>
#include <string.h>

#include "config.h"
#include "can/can_bus.h"

namespace {
const int MAX_DTC = 16;
DtcEntry entries[MAX_DTC];
int count = 0;
bool hasData = false;
DtcState state = DtcState::Idle;
uint32_t stateSince = 0, lastRead = 0;
const char *message = "Noch nicht gelesen";

void add(const char *code, const char *ecu, const char *text, bool active) {
    if (count >= MAX_DTC) return;
    DtcEntry &e = entries[count++];
    strncpy(e.code, code, sizeof(e.code) - 1);
    e.code[sizeof(e.code) - 1] = 0;
    strncpy(e.ecu, ecu, sizeof(e.ecu) - 1);
    e.ecu[sizeof(e.ecu) - 1] = 0;
    strncpy(e.text, text, sizeof(e.text) - 1);
    e.text[sizeof(e.text) - 1] = 0;
    e.active = active;
}

void set_state(DtcState s, const char *msg) {
    state = s;
    message = msg;
    stateSince = millis();
}

#if DIAG_ENABLED && !DEMO_MODE
// ---------------------------------------------------------------------------
// BMW E-Serie: KWP2000 über CAN (ISO-TP mit erweiterter Adressierung)
//   Anfrage:  ID 0x6F1, Byte 0 = Steuergeräte-Adresse, dann ISO-TP-PCI + Dienst
//   Antwort:  ID 0x600 + Adresse, Byte 0 = 0xF1 (Tester)
//   0x18 02 FF FF = Fehlerspeicher lesen, 0x14 FF FF = Fehlerspeicher löschen
// EXPERIMENTELL: am eigenen Auto zuerst nur "Lesen" testen und mit ISTA vergleichen.
// ---------------------------------------------------------------------------
struct Ecu {
    uint8_t addr;
    const char *name;
};
#if E90_AUTOMATIC
const Ecu ECUS[] = {{0x12, "DME"}, {0x18, "EGS"}, {0x29, "DSC"}};
#else
const Ecu ECUS[] = {{0x12, "DME"}, {0x29, "DSC"}};  // Schaltgetriebe: kein EGS
#endif

QueueHandle_t rxQ = nullptr;
volatile int job = 0;  // 1 = lesen, 2 = löschen

// Anfrage senden und Antwort (auch mehrteilig) einsammeln. Gibt Länge zurück, -1 = Fehler.
int kwp_request(uint8_t ecu, const uint8_t *req, uint8_t len, uint8_t *resp, int maxLen) {
    if (len > 6) return -1;
    can_route_id(0x600 + ecu, rxQ);
    xQueueReset(rxQ);
    uint8_t f[8] = {ecu, len};
    memcpy(f + 2, req, len);
    if (!can_transmit(0x6F1, f, 2 + len)) return -1;

    int total = -1, got = 0;
    uint8_t nextSeq = 1;
    uint32_t deadline = millis() + 1500;
    while ((int32_t)(deadline - millis()) > 0) {
        CanFrame fr;
        if (xQueueReceive(rxQ, &fr, pdMS_TO_TICKS(50)) != pdTRUE) continue;
        if (fr.dlc < 3 || fr.data[0] != 0xF1) continue;
        uint8_t pci = fr.data[1];
        uint8_t type = pci >> 4;
        if (type == 0) {  // Single Frame
            int n = pci & 0x0F;
            if (n > fr.dlc - 2) n = fr.dlc - 2;
            if (n >= 3 && fr.data[2] == 0x7F && fr.data[4] == 0x78) {  // "bitte warten"
                deadline = millis() + 3000;
                continue;
            }
            n = n > maxLen ? maxLen : n;
            memcpy(resp, fr.data + 2, n);
            return n;
        } else if (type == 1) {  // First Frame
            total = ((pci & 0x0F) << 8) | fr.data[2];
            got = fr.dlc - 3;
            if (got > maxLen) got = maxLen;
            memcpy(resp, fr.data + 3, got);
            uint8_t fc[4] = {ecu, 0x30, 0x00, 0x00};  // Flow Control: alles senden, keine Pause
            can_transmit(0x6F1, fc, 4);
            nextSeq = 1;
        } else if (type == 2 && total > 0) {  // Consecutive Frame
            if ((pci & 0x0F) != nextSeq) return -1;
            nextSeq = (nextSeq + 1) & 0x0F;
            int n = fr.dlc - 2;
            if (got + n > total) n = total - got;
            if (got + n > maxLen) n = maxLen - got;
            memcpy(resp + got, fr.data + 2, n);
            got += n;
            if (got >= total || got >= maxLen) return got;
            deadline = millis() + 1000;
        }
    }
    return -1;
}

void diag_task(void *) {
    rxQ = xQueueCreate(16, sizeof(CanFrame));
    for (;;) {
        if (!job) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        int j = job;
        if (!can_set_listen_only(false)) {
            set_state(DtcState::Error, "CAN-Modus konnte nicht gewechselt werden");
            job = 0;
            continue;
        }
        int okCount = 0;
        if (j == 1) count = 0;
        for (const Ecu &e : ECUS) {
            uint8_t resp[200];
            int n;
            if (j == 1) {
                const uint8_t req[] = {0x18, 0x02, 0xFF, 0xFF};
                n = kwp_request(e.addr, req, sizeof req, resp, sizeof resp);
                if (n >= 2 && resp[0] == 0x58) {
                    okCount++;
                    int num = resp[1];
                    for (int i = 0; i < num && 2 + 3 * i + 2 < n; ++i) {
                        const uint8_t *d = resp + 2 + 3 * i;
                        char code[8], text[56];
                        snprintf(code, sizeof code, "%02X%02X", d[0], d[1]);
                        snprintf(text, sizeof text, "Status 0x%02X - Klartext in ISTA", d[2]);
                        add(code, e.name, text, false);
                    }
                }
            } else {
                const uint8_t req[] = {0x14, 0xFF, 0xFF};
                n = kwp_request(e.addr, req, sizeof req, resp, sizeof resp);
                if (n >= 1 && resp[0] == 0x54) okCount++;
            }
        }
        can_route_id(0, nullptr);
        // immer zurück auf Listen-only; klappt das nicht, deutlich melden
        bool backToListen = can_set_listen_only(true) || can_set_listen_only(true);
        if (!backToListen) {
            set_state(DtcState::Error, "ACHTUNG: CAN noch im Sendemodus - Zündung aus/an");
            job = 0;
            continue;
        }
        if (j == 1) {
            hasData = okCount > 0;
            lastRead = millis();
            set_state(okCount ? DtcState::Done : DtcState::Error,
                      okCount ? "Fehlerspeicher gelesen" : "Keine Antwort der Steuergeräte");
        } else {
            count = 0;
            lastRead = millis();
            set_state(okCount ? DtcState::Done : DtcState::Error,
                      okCount ? "Fehlerspeicher gelöscht" : "Löschen ohne Antwort");
        }
        job = 0;
    }
}

void ensure_task() {
    static bool started = false;
    if (!started) {
        xTaskCreatePinnedToCore(diag_task, "diag", 4096, nullptr, 2, nullptr, 0);
        started = true;
    }
}
#endif
}  // namespace

void dtc_request_read() {
    if (state == DtcState::Reading || state == DtcState::Clearing) return;
#if DEMO_MODE
    set_state(DtcState::Reading, "Lese Fehlerspeicher ...");
#elif DIAG_ENABLED
    ensure_task();
    set_state(DtcState::Reading, "Lese Fehlerspeicher ...");
    job = 1;
#else
    set_state(DtcState::Unavailable, "Diagnose aus (DIAG_ENABLED in config.h), siehe README");
#endif
}

void dtc_request_clear() {
    if (state == DtcState::Reading || state == DtcState::Clearing) return;
#if DEMO_MODE
    set_state(DtcState::Clearing, "Lösche Fehlerspeicher ...");
#elif DIAG_ENABLED
    ensure_task();
    set_state(DtcState::Clearing, "Lösche Fehlerspeicher ...");
    job = 2;
#else
    set_state(DtcState::Unavailable, "Diagnose aus (DIAG_ENABLED in config.h), siehe README");
#endif
}

void dtc_poll() {
#if DEMO_MODE
    // Simulierte Antwortzeit von 1 s
    if (state == DtcState::Reading && millis() - stateSince > 1000) {
        count = 0;
        add("P0171", "DME", "Gemisch zu mager, Bank 1", true);
        add("2A82", "DME", "VANOS Einlass, Regelabweichung", false);
        add("5E20", "DSC", "Drucksensor, Plausibilität", false);
        hasData = true;
        lastRead = millis();
        set_state(DtcState::Done, "Fehlerspeicher gelesen");
    } else if (state == DtcState::Clearing && millis() - stateSince > 1000) {
        count = 0;
        hasData = true;
        lastRead = millis();
        set_state(DtcState::Done, "Fehlerspeicher gelöscht");
    }
#endif
}

DtcState dtc_state() { return state; }
const char *dtc_message() { return message; }
int dtc_count() { return count; }
const DtcEntry &dtc_get(int i) { return entries[i < 0 ? 0 : i >= count ? count - 1 : i]; }
bool dtc_has_data() { return hasData; }
uint32_t dtc_last_read_ms() { return lastRead; }

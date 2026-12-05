// Kopie aus rund-2.1/firmware/src – bei Änderungen beide Stellen nachführen.
// MHD-WLAN-Adapter als Datenquelle: WLAN-Client + HSFZ (BMW-Diagnose über TCP 6801).
// Sicherheit: Es werden ausschliesslich Lesedienste gesendet – UDS 0x22 (Daten lesen) und, nur auf
// Knopfdruck, 0x19 (Fehlerspeicher lesen); siehe uds_anfrage(). Keine Schreib-, Lösch-, Codier- oder
// Reset-Dienste (auch kein 0x14 Fehler löschen). Der Adapter erlaubt nur eine Verbindung.

#include "mhd_quelle.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config.h"
#if QUELLE_MHD   // nur in der Umgebung f20_mhd übersetzen
#if MHD_MESSLOG
#include "messlog.h"
#endif
#if MHD_LOG_SERIAL
#include "mhd_suchliste.h"
#endif

namespace {

MhdDaten daten;
volatile bool stop_angefordert = false, gestoppt = false;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
WiFiClient tcp;

constexpr uint16_t CTRL_DIAG = 0x0001, CTRL_ACK = 0x0002;

bool lies_genau(uint8_t *buf, size_t n, uint32_t ende) {
    size_t got = 0;
    while (got < n) {
        if ((int32_t)(millis() - ende) > 0 || !tcp.connected()) return false;
        int r = tcp.read(buf + got, n - got);
        if (r > 0) got += r; else delay(1);
    }
    return true;
}

// Eine UDS-Anfrage an Steuergerät sg (HSFZ). Erlaubt sind NUR Lesedienste 0x22 und 0x19 – alles andere
// wird verweigert. Rückgabe: Anzahl Bytes der positiven Antwort ab dem Antwort-Dienst (z. B. 0x62 …) in
// out, -1 = keine Antwort/Verbindungsfehler, -2 = abgelehnt (negative Antwort).
int uds_anfrage(uint8_t sg, const uint8_t *uds, size_t uds_len, uint8_t *out, size_t out_max, uint32_t timeout_ms) {
    if (uds_len < 1 || uds_len > 8 || (uds[0] != 0x22 && uds[0] != 0x19)) return -2;   // nur lesen
    uint8_t req[6 + 2 + 8];
    const uint32_t len = 2 + uds_len;
    req[0] = len >> 24; req[1] = len >> 16; req[2] = len >> 8; req[3] = len;
    req[4] = CTRL_DIAG >> 8; req[5] = CTRL_DIAG & 0xFF;
    req[6] = MHD_TESTER; req[7] = sg;
    memcpy(req + 8, uds, uds_len);
    while (tcp.available()) tcp.read();                      // alte Reste verwerfen
    if (tcp.write(req, 8 + uds_len) != 8 + uds_len) return -1;
    uint32_t ende = millis() + timeout_ms;
    uint8_t hdr[6];
    static uint8_t buf[512];
    while (true) {
        if (!lies_genau(hdr, 6, ende)) return -1;
        uint32_t n = (uint32_t)hdr[0] << 24 | (uint32_t)hdr[1] << 16 | hdr[2] << 8 | hdr[3];
        uint16_t ctrl = hdr[4] << 8 | hdr[5];
        if (n > sizeof buf) {                                // zu lang: überspringen
            for (uint32_t i = 0; i < n; ++i) { uint8_t x; if (!lies_genau(&x, 1, ende)) return -1; }
            continue;
        }
        if (!lies_genau(buf, n, ende)) return -1;
        if (ctrl == CTRL_ACK || ctrl != CTRL_DIAG || n < 3) continue;
        if (buf[0] != sg || buf[1] != MHD_TESTER) continue;
        const uint8_t *a = buf + 2;
        size_t al = n - 2;
        if (a[0] == 0x7F && al >= 3 && a[1] == uds[0]) {
            if (a[2] == 0x78) { ende = millis() + 1500; continue; }   // Antwort folgt
            return -2;
        }
        if (a[0] == uds[0] + 0x40) {
            if (uds[0] == 0x22 && (al < 3 || (a[1] << 8 | a[2]) != (uds[1] << 8 | uds[2]))) continue;
            size_t d = al < out_max ? al : out_max;
            memcpy(out, a, d);
            return (int)d;
        }
    }
}

// Liest eine DID (UDS 0x22). Rückgabe: Anzahl Datenbytes in out, -1 = keine Antwort, -2 = nicht vorhanden.
int uds_lesen(uint8_t sg, uint16_t did, uint8_t *out, size_t out_max, uint32_t timeout_ms = 400) {
    const uint8_t uds[3] = {0x22, (uint8_t)(did >> 8), (uint8_t)did};
    uint8_t a[64];
    int n = uds_anfrage(sg, uds, sizeof uds, a, sizeof a, timeout_ms);
    if (n < 3) return n < 0 ? n : -2;
    size_t d = (size_t)n - 3 < out_max ? (size_t)n - 3 : out_max;
    memcpy(out, a + 3, d);
    return (int)d;
}

// ---- Fehlerspeicher (nur lesen, UDS 0x19 02 = reportDTCByStatusMask) auf Knopfdruck
volatile bool fehler_angefordert = false, fehler_laeuft = false, fehler_fertig = false;
volatile int fehler_pos = 0;
MhdFehlerSg fehler_erg[MHD_N_SG];

void fehlerspeicher_lesen() {
    fehler_laeuft = true;
    for (int i = 0; i < MHD_N_SG && !stop_angefordert; ++i) {
        fehler_pos = i;
        MhdFehlerSg &e = fehler_erg[i];
        e = MhdFehlerSg{};
        e.sg = MHD_SG_LISTE[i];
        const uint8_t uds[3] = {0x19, 0x02, 0xFF};   // alle Status-Bits
        static uint8_t a[512];
        int n = uds_anfrage(e.sg, uds, sizeof uds, a, sizeof a, 3000);
        if (n < 0) { e.zustand = n; continue; }
        // Antwort: 59 02 <Maske> dann je 4 Byte: 3 Byte Code + 1 Byte Status
        // Nur echte Einträge zählen: Status-Bit 0 (aktiv), 2 (vorgemerkt) oder 3 (bestätigt/gespeichert).
        // Einträge mit 0x40/0x50 («Test noch nicht abgeschlossen») sind keine Fehler (Messfahrt 5.12.2026).
        e.zustand = 0;
        int alle = n >= 3 ? (n - 3) / 4 : 0;
        e.anzahl = 0;
        for (int k = 0; k < alle; ++k) {
            const uint8_t *r = a + 3 + 4 * k;
            if (!(r[3] & 0x0D)) continue;
            if (e.anzahl < MHD_FEHLER_MAX) {
                e.code[e.anzahl] = (uint32_t)r[0] << 16 | r[1] << 8 | r[2];
                e.status[e.anzahl] = r[3];
            }
            ++e.anzahl;
#if MHD_MESSLOG
            char z[40];
            snprintf(z, sizeof z, "%lu;F%02X;%02X%02X%02X%02X", (unsigned long)millis(), e.sg, r[0], r[1], r[2], r[3]);
            messlog_zeile(z);
#endif
        }
        if (Serial) Serial.printf("[DTC] 0x%02X: %d Einträge\n", e.sg, e.anzahl);
    }
    fehler_laeuft = false;
    fehler_fertig = true;
}

// Jede Antwort ins Messprotokoll (Flash) und – wenn ein Laptop mitschreibt – über USB als "M;..."-Zeile
void protokoll(uint8_t sg, uint16_t did, const uint8_t *b, int n) {
#if MHD_LOG_SERIAL
    if (n < 0) return;
    char z[64];
    // DME: "M;<ms>;<DID>;<hex>", andere Steuergeräte: "M;<ms>;<SG>:<DID>;<hex>"
    int k = sg == MHD_DME ? snprintf(z, sizeof z, "M;%lu;%04X;", (unsigned long)millis(), did)
                          : snprintf(z, sizeof z, "M;%lu;%02X:%04X;", (unsigned long)millis(), sg, did);
    for (int i = 0; i < n && k < (int)sizeof z - 3; ++i) k += snprintf(z + k, sizeof z - k, "%02X", b[i]);
    if (Serial) Serial.println(z);
#if MHD_MESSLOG
    messlog_zeile(z + 2);
#endif
#endif
}

// Eine Kennung lesen; true = Antwort mit genügend Bytes (Wert big endian, optional mit Vorzeichen)
bool wert(uint8_t sg, uint16_t did, int bytes, bool vorzeichen, int32_t &v) {
    uint8_t b[16];
    int n = uds_lesen(sg, did, b, sizeof b);
    protokoll(sg, did, b, n);
    if (n < bytes) return false;
    uint32_t u = 0;
    for (int i = 0; i < bytes; ++i) u = u << 8 | b[i];
    if (vorzeichen && bytes < 4 && (u & (1u << (bytes * 8 - 1)))) u |= ~0u << (bytes * 8);
    v = (int32_t)u;
    return true;
}

bool kanal_lesen(int i) {
    const MhdKanal &k = MHD_KANAELE[i];
    int32_t v = 0;
    bool ok;
    if (k.bytes == 0) {   // Gang als Text vom Getriebe: "1.Gang" … "8.Gang", "R-Gang"
        uint8_t b[16];
        int n = uds_lesen(k.sg, k.did, b, sizeof b);
        protokoll(k.sg, k.did, b, n);
        ok = n >= 1;
        if (ok) v = (b[0] >= '1' && b[0] <= '9') ? b[0] - '0' : b[0] == 'R' ? -1 : 0;   // 0 = N/sonst
        // In P meldet das Getriebe weiterhin «1.Gang». Darum alle paar Durchgänge zusätzlich lesen
        // (Messfahrten 6.12.2026): 4412 «Ein» im Stand vor dem Losfahren, sonst «Aus» -> Parksperre;
        // 4418 «Vorwaerts»/«Rueckwaerts», im Stand ohne Fahrstufe «notdef» -> N.
        static uint8_t zaehler = 0;
        static bool parksperre = false, keine_fahrstufe = false;
        if (ok && zaehler++ % 4 == 0) {
            uint8_t t[16];
            int m = uds_lesen(k.sg, 0x4412, t, sizeof t);
            protokoll(k.sg, 0x4412, t, m);
            if (m >= 2) parksperre = t[0] == 'E' && t[1] == 'i';
            m = uds_lesen(k.sg, 0x4418, t, sizeof t);
            protokoll(k.sg, 0x4418, t, m);
            if (m >= 1) keine_fahrstufe = t[0] == 'n';
        }
        if (ok && parksperre) v = -2;                 // P
        else if (ok && keine_fahrstufe && v > 0) v = 0;   // N
    } else {
        ok = wert(k.sg, k.did, k.bytes, k.vorzeichen, v);
    }
    portENTER_CRITICAL(&mux);
    daten.ok_k[i] = ok;
    if (ok) {
        daten.roh_k[i] = v;
        daten.zeit_k[i] = daten.letzte_antwort_ms = millis();
    }
    portEXIT_CRITICAL(&mux);
    return ok;
}

void beobachten_lesen(int i) {
    int32_t v = 0;
    bool ok = wert(MHD_BEOBACHTEN[i].sg, MHD_BEOBACHTEN[i].did, MHD_BEOBACHTEN[i].bytes, false, v);
    portENTER_CRITICAL(&mux);
    daten.ok_b[i] = ok;
    if (ok) daten.roh_b[i] = v;
    portEXIT_CRITICAL(&mux);
}

void mhd_task(void *) {
    // Läuft schon ein eigener Hotspot (Web-Seite des eckigen Displays), beides gleichzeitig betreiben
    WiFi.mode((WiFi.getMode() & WIFI_MODE_AP) ? WIFI_AP_STA : WIFI_STA);
    WiFi.setSleep(false);
    uint32_t zyklus = 0, fehler = 0, anfragen = 0, fenster = millis();
    for (;;) {
        if (stop_angefordert) {
            tcp.stop();
            WiFi.disconnect(true, false);
#if MHD_MESSLOG
            messlog_ende();                  // Puffer ins Flash, Datei bleibt für den Download
#endif
            gestoppt = true;
            vTaskDelete(nullptr);
        }
        if (WiFi.status() != WL_CONNECTED) {
            portENTER_CRITICAL(&mux); daten.wlan = false; daten.verbunden = false; portEXIT_CRITICAL(&mux);
            tcp.stop();
            // Netze in Reichweite auflisten (Diagnose)
            int nn = WiFi.scanNetworks();
            for (int i = 0; i < nn; ++i)
                Serial.printf("[MHD]   Netz \"%s\" RSSI %d Kanal %d Verschl. %d\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i),
                              WiFi.channel(i), (int)WiFi.encryptionType(i));
            WiFi.scanDelete();
            WiFi.disconnect(!(WiFi.getMode() & WIFI_MODE_AP), false);   // Hotspot nicht abschalten
            delay(200);
            Serial.printf("[MHD] verbinde WLAN \"%s\" ...\n", MHD_SSID);
            if (strlen(MHD_PASS)) WiFi.begin(MHD_SSID, MHD_PASS); else WiFi.begin(MHD_SSID);
            for (int i = 0; i < 200 && WiFi.status() != WL_CONNECTED; ++i) delay(100);
            if (WiFi.status() != WL_CONNECTED) {
                Serial.printf("[MHD] WLAN nicht verbunden (Status %d)\n", (int)WiFi.status());
                delay(2000);
                continue;
            }
            Serial.printf("[MHD] WLAN ok, IP %s\n", WiFi.localIP().toString().c_str());
        }
        portENTER_CRITICAL(&mux); daten.wlan = true; portEXIT_CRITICAL(&mux);
        if (!tcp.connected()) {
            portENTER_CRITICAL(&mux); daten.verbunden = false; portEXIT_CRITICAL(&mux);
            tcp.stop();
            if (!tcp.connect(IPAddress(MHD_GATEWAY_IP), MHD_PORT, 2000)) {
                Serial.println("[MHD] Gateway nicht erreichbar (andere Verbindung offen?)");
                delay(3000);
                continue;
            }
            tcp.setNoDelay(true);
            Serial.println("[MHD] Gateway verbunden");
            portENTER_CRITICAL(&mux); daten.verbunden = true; portEXIT_CRITICAL(&mux);
            fehler = 0;
        }
        if (fehler_angefordert) {                           // vom Bildschirm ausgelöst
            fehler_angefordert = false;
            fehlerspeicher_lesen();
        }
        // schnelle Kanäle jeden Durchgang, langsame (Temperaturen usw.) und Beobachtete jeden 10.
        int schnell = 0, schnell_ok = 0;
        for (int i = 0; i < MHD_N_KANAELE; ++i) {
            if (!MHD_KANAELE[i].schnell && zyklus % 10 != 0) continue;
            bool ok = kanal_lesen(i);
            ++anfragen;
            if (MHD_KANAELE[i].schnell) { ++schnell; schnell_ok += ok; }
        }
        for (int i = 0; i < MHD_N_BEOBACHTEN; ++i)
            if (MHD_BEOBACHTEN[i].schnell && zyklus % 10 != 0) { beobachten_lesen(i); ++anfragen; }
        if (zyklus % 10 == 0) {
            for (int i = 0; i < MHD_N_BEOBACHTEN; ++i) { beobachten_lesen(i); ++anfragen; }
#if MHD_LOG_SERIAL
            static const uint16_t extra[] = DID_EXTRA;
            for (uint16_t d : extra) { uint8_t b[16]; protokoll(MHD_DME, d, b, uds_lesen(MHD_DME, d, b, sizeof b)); ++anfragen; }
#endif
        }
#if MHD_LOG_SERIAL
        // Suchlauf nur, solange mitgeschrieben wird (Flash nicht voll oder Laptop am USB):
        // pro Durchgang ein paar Kennungen aus der Suchliste, reihum. Nur Lesen.
#if MHD_MESSLOG
        if (Serial || messlog_aktiv()) {
#else
        if (Serial) {
#endif
            static size_t pos = 0;
            constexpr size_t N = sizeof(MHD_SUCHLISTE) / sizeof(MHD_SUCHLISTE[0]);
            for (int i = 0; i < MHD_SUCHE_PRO_DURCHGANG; ++i) {
                const MhdSuche &e = MHD_SUCHLISTE[pos];
                pos = (pos + 1) % N;
                uint8_t b[16];
                protokoll(e.sg, e.did, b, uds_lesen(e.sg, e.did, b, sizeof b));
                ++anfragen;
            }
        }
#endif
        ++zyklus;
        fehler = (schnell > 0 && schnell_ok == 0) ? fehler + 1 : 0;
        if (fehler >= 3) {                                  // hängt: Verbindung neu aufbauen
            Serial.println("[MHD] keine Antwort – neu verbinden");
            tcp.stop();
            delay(2000);
        }
        if (millis() - fenster >= 1000) {
            portENTER_CRITICAL(&mux); daten.anfragen_pro_s = anfragen; portEXIT_CRITICAL(&mux);
            anfragen = 0;
            fenster = millis();
        }
#if MHD_MESSLOG
        messlog_tick();
#endif
        delay(20);
    }
}

}  // namespace

void mhd_stop() {
    stop_angefordert = true;
    for (int i = 0; i < 300 && !gestoppt; ++i) delay(10);
}

void mhd_start() {
#if MHD_MESSLOG
    messlog_start();
#endif
    xTaskCreatePinnedToCore(mhd_task, "mhd", 6144, nullptr, 4, nullptr, 0);
}

MhdDaten mhd_daten() {
    portENTER_CRITICAL(&mux);
    MhdDaten d = daten;
    portEXIT_CRITICAL(&mux);
    return d;
}

void mhd_fehler_start() {
    if (!fehler_laeuft) { fehler_fertig = false; fehler_angefordert = true; }
}

int mhd_fehler_zustand() { return fehler_laeuft || fehler_angefordert ? 1 : fehler_fertig ? 2 : 0; }
int mhd_fehler_fortschritt() { return fehler_pos; }
const MhdFehlerSg *mhd_fehler_ergebnis() { return fehler_fertig ? fehler_erg : nullptr; }

#endif  // QUELLE_MHD

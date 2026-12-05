#include "net/web.h"

#include <Arduino.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <dirent.h>
#include <sys/stat.h>

#include "config.h"
#include "logging/sd_log.h"
#include "sensors/sensors.h"
#include "settings.h"
#include "vehicle_data.h"
#include "warn.h"

#if WIFI_ENABLED

namespace {

WebServer server(80);

const char *NAMES[] = {"Drehzahl",  "Tempo",    "Wassertemperatur", "Öltemperatur", "Gaspedal", "Moment", "Batterie",
                       "Quer CAN",  "Längs CAN", "Gang",      "Luftdruck",  "Öldruck",    "Diff-Öl",  "Diff-Druck",
                       "Getriebeöl", "Quer IMU", "Längs IMU", "GPS",        "Satelliten", "Pedal roh"};
const char *UNITS[] = {"1/min", "km/h", "°C",  "°C", "%",   "Nm", "V",    "m/s²", "m/s²", "",
                       "hPa",   "bar",  "°C",  "bar", "°C", "m/s²", "m/s²", "km/h", "",     ""};
static_assert(sizeof(NAMES) / sizeof(NAMES[0]) == CH_COUNT, "NAMES: ein Eintrag pro Kanal");
static_assert(sizeof(UNITS) / sizeof(UNITS[0]) == CH_COUNT, "UNITS: ein Eintrag pro Kanal");
// Nachkommastellen je Kanal
const uint8_t DECIMALS[] = {0, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 1, 0, 1, 0, 2, 2, 0, 0, 0};
static_assert(sizeof(DECIMALS) == CH_COUNT, "DECIMALS: ein Eintrag pro Kanal");
// Gruppen der Werte-Seite: Hauptwerte (wie Display-Seite 1), Fahrdaten; der Rest steht unter "Weitere Werte"
const Channel GROUP_MAIN[] = {CH_OIL_TEMP, CH_OIL_PRESSURE, CH_COOLANT, CH_DIFF_TEMP, CH_DIFF_PRESSURE, CH_GEARBOX_TEMP};
const Channel GROUP_DRIVE[] = {CH_RPM, CH_SPEED, CH_GEAR, CH_PEDAL, CH_TORQUE, CH_BATTERY};

// ---------------- gemeinsames Layout ----------------
const char HEAD[] PROGMEM = R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>BMW-Display</title><style>
body{margin:0;background:#050403;color:#ff8c1a;font-family:system-ui,sans-serif}
header{padding:14px 16px;border-bottom:3px solid #ff6f00;font-weight:600;font-size:18px}
nav a{color:#a35e22;margin-right:14px;text-decoration:none;font-size:15px}nav{padding:10px 16px}
main{padding:8px 16px 32px;max-width:720px}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}
.t{background:#14100c;border-radius:10px;padding:10px 12px}.t b{display:block;font-size:28px}.t span{color:#a35e22;font-size:13px}
label{display:block;margin:12px 0 4px;color:#a35e22}input{background:#14100c;color:#ff8c1a;border:1px solid #2a2016;border-radius:8px;padding:10px;font-size:16px;width:100%;box-sizing:border-box}
button,.b{background:#14100c;color:#ff8c1a;border:2px solid #ff6f00;border-radius:10px;padding:10px 16px;font-size:16px;margin-top:16px;text-decoration:none;display:inline-block}
.t i{font-style:normal;font-weight:400;font-size:14px;color:#a35e22}.big{grid-template-columns:repeat(2,1fr)}.big .t{padding:12px 14px}.big .t b{font-size:46px;line-height:1.15}
.t.c{outline:2px solid #e2231a}.t.c b{color:#e2231a}.t.k b{color:#4fb2f0}.t.s b{color:#4a3a2a}
h2,summary{font-size:14px;font-weight:500;color:#a35e22;margin:20px 0 8px}summary{cursor:pointer}
@media(min-width:600px){.big{grid-template-columns:repeat(3,1fr)}}
.red{border-color:#e2231a;color:#e2231a}table{width:100%;border-collapse:collapse}td{padding:8px 4px;border-bottom:1px solid #2a2016}small{color:#a35e22}
</style></head><body><header>BMW CAN-Display · )HTML" VEHICLE_NAME R"HTML(</header>
<nav><a href="/">Werte</a><a href="/settings">Einstellungen</a><a href="/logs">Logs</a><a href="/update">Update</a></nav><main>)HTML";
const char FOOT[] PROGMEM = "</main></body></html>";

void send_page(const String &body) {
    String html;
    html.reserve(strlen_P(HEAD) + body.length() + 32);
    html += FPSTR(HEAD);
    html += body;
    html += FPSTR(FOOT);
    server.send(200, "text/html; charset=utf-8", html);
}

// ---------------- Seiten ----------------
void page_values() {
    // rot = Warnung, blau = Öl noch kalt, grau "--" = kein Wert (Regeln wie am Display, siehe warn.h)
    send_page(R"HTML(<h2>Hauptwerte</h2><div class="grid big" id="m"></div>
<h2>Fahrdaten</h2><div class="grid" id="f"></div>
<details><summary>Weitere Werte</summary><div class="grid" id="o"></div></details>
<p><small id="s"></small></p>
<script>
const g=i=>document.getElementById(i);
const T=c=>`<div class="t${c.v===null?' s':c.l==2?' c':c.l==1?' k':''}"><span>${c.n}</span><b>${c.v===null?'--':c.v}<i> ${c.u}</i></b></div>`;
async function u(){try{const d=await(await fetch('/api/values')).json();
const used=new Set([...d.main,...d.drive]);
g('m').innerHTML=d.main.map(i=>T(d.ch[i])).join('');
g('f').innerHTML=d.drive.map(i=>T(d.ch[i])).join('');
g('o').innerHTML=d.ch.filter((c,i)=>!used.has(i)).map(T).join('');
g('s').textContent=`CAN ${d.can} · ${d.fps} fr/s · Log: ${d.log}`;}catch(e){g('s').textContent='Keine Verbindung zum Display';}}
setInterval(u,500);u();
</script>)HTML");
}

void api_values() {
    // v = fertig formatierter Text (oder null), l = Warnstufe: 0 normal, 1 kalt, 2 Warnung
    const Settings &cfg = settings::get();
    bool run = engine_running();
    String j;
    j.reserve(1400);
    j = "{\"ch\":[";
    for (int i = 0; i < CH_COUNT; ++i) {
        ChannelValue c = vehicle::get((Channel)i);
        if (i) j += ',';
        j += "{\"n\":\"" + String(NAMES[i]) + "\",\"u\":\"" + UNITS[i] + "\",\"v\":";
        j += c.valid ? "\"" + String(c.value, (unsigned int)DECIMALS[i]) + "\"" : String("null");
        j += ",\"l\":" + String(c.valid ? (int)warn_level((Channel)i, c.value, run, cfg) : 0);
        j += '}';
    }
    j += "],\"main\":[";
    for (size_t i = 0; i < sizeof(GROUP_MAIN) / sizeof(GROUP_MAIN[0]); ++i) j += (i ? "," : "") + String((int)GROUP_MAIN[i]);
    j += "],\"drive\":[";
    for (size_t i = 0; i < sizeof(GROUP_DRIVE) / sizeof(GROUP_DRIVE[0]); ++i) j += (i ? "," : "") + String((int)GROUP_DRIVE[i]);
    vehicle::BusStats s = vehicle::getStats();
    LogStatus ls = sd_log_status();
    j += "],\"can\":\"" + String(s.state) + "\",\"fps\":" + String(s.framesPerSecond);
    j += ",\"log\":\"" + String(!ls.cardOk ? "keine SD-Karte" : ls.recording ? ls.file : "pausiert") + "\"}";
    server.send(200, "application/json", j);
}

String num_input(const char *id, const char *label, float v, int dec) {
    return String("<label>") + label + "</label><input name=\"" + id + "\" type=\"number\" step=\"any\" value=\"" +
           String(v, dec) + "\">";
}

void page_settings() {
    const Settings &s = settings::get();
    String b = "<form method=\"post\" action=\"/settings\">";
    b += num_input("wc", "Kühlmittel Warnung ab (°C)", s.warnCoolantHigh, 0);
    b += num_input("wo", "Öltemperatur Warnung ab (°C)", s.warnOilHigh, 0);
    b += num_input("wk", "Öl kalt unter (°C)", s.warnOilCold, 0);
    b += num_input("wb", "Batterie Warnung unter (V, Motor läuft)", s.warnBattLow, 1);
    b += num_input("wp", "Öldruck Warnung unter (bar, Motor läuft)", s.warnOilPressLow, 1);
    b += num_input("wd", "Differentialöl Warnung ab (°C)", s.warnDiffHigh, 0);
    b += num_input("wg", "Getriebeöl Warnung ab (°C)", s.warnGearboxHigh, 0);
    b += num_input("rs", "Schaltdrehzahl (1/min)", s.rpmShift, 0);
    b += num_input("rm", "Drehzahl-Skala bis (1/min, nach Neustart)", s.rpmMax, 0);
    b += num_input("lh", "Logging-Rate (Zeilen pro Sekunde, 1–20)", s.logHz, 0);
    b += String("<label><input type=\"checkbox\" name=\"lo\" style=\"width:auto\"") + (s.logEnabled ? " checked" : "") +
         "> Logging eingeschaltet</label>";
    b += "<button type=\"submit\">Speichern</button></form>";
    b += "<form method=\"post\" action=\"/reset\"><button class=\"red\" type=\"submit\">Auf Standardwerte zurücksetzen</button></form>";
    send_page(b);
}

void save_settings() {
    Settings s = settings::get();
    auto f = [](const char *k, float &dst) {
        if (server.hasArg(k)) dst = server.arg(k).toFloat();
    };
    f("wc", s.warnCoolantHigh);
    f("wo", s.warnOilHigh);
    f("wk", s.warnOilCold);
    f("wb", s.warnBattLow);
    f("wp", s.warnOilPressLow);
    f("wd", s.warnDiffHigh);
    f("wg", s.warnGearboxHigh);
    f("rs", s.rpmShift);
    f("rm", s.rpmMax);
    if (server.hasArg("lh")) s.logHz = (uint8_t)server.arg("lh").toInt();
    s.logEnabled = server.hasArg("lo");
    settings::save(s);
    server.sendHeader("Location", "/settings");
    server.send(303);
}

bool safe_name(const String &n) {
    return n.length() > 0 && n.length() < 32 && n.indexOf('/') < 0 && n.indexOf("..") < 0;
}

void page_logs() {
    LogStatus ls = sd_log_status();
    if (!ls.cardOk) {
        send_page("<p>Keine SD-Karte gefunden.</p>");
        return;
    }
    String b = "<p><small>Karte " + String(ls.cardMB) + " MB · aktuell: " + (ls.recording ? String(ls.file) : "pausiert") +
               "</small></p><table>";
    DIR *d = opendir(LOG_DIR);
    if (d) {
        while (dirent *e = readdir(d)) {
            String n = e->d_name;
            if (n.startsWith(".")) continue;
            struct stat stt;
            String p = String(LOG_DIR "/") + n;
            long kb = stat(p.c_str(), &stt) == 0 ? (long)(stt.st_size / 1024) : 0;
            b += "<tr><td>" + n + "<br><small>" + String(kb) + " kB</small></td><td><a class=\"b\" href=\"/dl?f=" + n +
                 "\">Laden</a></td><td><a class=\"b red\" href=\"/del?f=" + n + "\">Löschen</a></td></tr>";
        }
        closedir(d);
    }
    b += "</table><form method=\"post\" action=\"/newlog\"><button type=\"submit\">Neue Log-Datei beginnen</button></form>";
    send_page(b);
}

void download() {
    String n = server.arg("f");
    if (!safe_name(n)) return server.send(400, "text/plain", "Ungültiger Name");
    String p = String(LOG_DIR "/") + n;
    FILE *fp = fopen(p.c_str(), "r");
    if (!fp) return server.send(404, "text/plain", "Nicht gefunden");
    struct stat stt;
    stat(p.c_str(), &stt);
    server.setContentLength(stt.st_size);
    server.sendHeader("Content-Disposition", "attachment; filename=" + n);
    server.send(200, "text/csv", "");
    static char buf[2048];
    size_t r;
    while ((r = fread(buf, 1, sizeof buf, fp)) > 0) server.client().write((const uint8_t *)buf, r);
    fclose(fp);
}

void del() {
    String n = server.arg("f");
    LogStatus ls = sd_log_status();
    if (safe_name(n) && !(ls.recording && n == ls.file)) {
        String p = String(LOG_DIR "/") + n;
        remove(p.c_str());
    }
    server.sendHeader("Location", "/logs");
    server.send(303);
}

void page_update() {
    send_page(R"HTML(<p>Firmware-Datei auswählen: <small>.pio/build/e90/firmware.bin</small></p>
<form method="post" action="/update" enctype="multipart/form-data"><input type="file" name="fw" accept=".bin">
<button type="submit">Hochladen und neu starten</button></form>
<p><small>Nur im Stand. Während des Updates nicht die Zündung ausschalten.</small></p>)HTML");
}

void update_upload() {
    HTTPUpload &up = server.upload();
    if (up.status == UPLOAD_FILE_START) {
        Serial.printf("[OTA] Start: %s\n", up.filename.c_str());
        Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (up.status == UPLOAD_FILE_WRITE) {
        Update.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END) {
        Update.end(true);
        Serial.printf("[OTA] Ende: %u Bytes\n", up.totalSize);
    }
}

void update_done() {
    bool ok = !Update.hasError();
    send_page(ok ? "<p>Update erfolgreich – Neustart ...</p>" : "<p>Update fehlgeschlagen.</p>");
    if (ok) {
        delay(800);
        ESP.restart();
    }
}

void web_task(void *) {
    for (;;) {
        server.handleClient();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

}  // namespace

void web_start() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_SSID, WIFI_PASS);
#if WIFI_TX_REDUCE
    WiFi.setTxPower(WIFI_TX_POWER);  // weniger Last und Stromspitzen (config.h)
#endif
    Serial.printf("[WLAN] Hotspot \"%s\" – http://%s\n", WIFI_SSID, WiFi.softAPIP().toString().c_str());

    server.on("/", HTTP_GET, page_values);
    server.on("/api/values", HTTP_GET, api_values);
    server.on("/settings", HTTP_GET, page_settings);
    server.on("/settings", HTTP_POST, save_settings);
    server.on("/reset", HTTP_POST, [] {
        settings::reset();
        server.sendHeader("Location", "/settings");
        server.send(303);
    });
    server.on("/logs", HTTP_GET, page_logs);
    server.on("/dl", HTTP_GET, download);
    server.on("/del", HTTP_GET, del);
    server.on("/newlog", HTTP_POST, [] {
        sd_log_new_file();
        server.sendHeader("Location", "/logs");
        server.send(303);
    });
    server.on("/update", HTTP_GET, page_update);
    server.on("/update", HTTP_POST, update_done, update_upload);
    server.begin();
    xTaskCreatePinnedToCore(web_task, "web", 6144, nullptr, 1, nullptr, 0);
}

int web_clients() { return WiFi.softAPgetStationNum(); }

#else
void web_start() {}
int web_clients() { return 0; }
#endif

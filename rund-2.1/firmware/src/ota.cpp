// Update übers Handy (OTA). Ablauf:
//   3 s auf den Bildschirm drücken -> Display öffnet WLAN "F20-UPDATE" (Passwort siehe OTA_PASS)
//   -> Handy verbinden -> Browser http://192.168.4.1 -> Datei *_ota.bin wählen -> Hochladen -> Neustart.
//   Auf derselben Seite: Messdaten (Messprotokoll aus dem Flash) herunterladen oder löschen.
// Nur App-Images werden angenommen (Prüfung auf esp_app_desc am Anfang der Datei); das komplette
// Image für 0x0 (mit Bootloader) wird abgelehnt.

#include "ota.h"

#include <Arduino.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <LittleFS.h>

#include "messlog.h"

#ifndef OTA_SSID
#define OTA_SSID "F20-UPDATE"
#endif
#ifndef OTA_PASS
#define OTA_PASS "F20UPDATE"     // WPA2, mind. 8 Zeichen; nur Grossbuchstaben (Pixel-Schrift)
#endif

namespace {

WebServer *server = nullptr;
volatile bool aktiv = false, fertig = false, fehler = false;
volatile uint32_t bytes = 0, start_ms = 0;
char text[320];
char fehlertext[48] = "";

const char SEITE[] PROGMEM = R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>F20 Display Update</title>
<style>body{font-family:system-ui,sans-serif;background:#111;color:#eee;max-width:480px;margin:auto;padding:20px}
h1{color:#e07410;font-size:22px}input,button{font-size:18px;width:100%;margin:10px 0;padding:12px}
button{background:#e07410;color:#000;border:0;border-radius:8px}#p{height:14px;background:#333;border-radius:7px}
#b{height:14px;width:0;background:#e07410;border-radius:7px}</style></head><body>
<h1>F20 Display – Update</h1><p>Datei <b>…_ota.bin</b> wählen und hochladen. Danach startet das Display neu.</p>
<input type="file" id="f" accept=".bin"><button onclick="los()">Hochladen</button>
<div id="p"><div id="b"></div></div><p id="s"></p>
<h1>Messdaten</h1><p id="m">…</p><a href="/messung.csv"><button>Herunterladen (CSV)</button></a>
<button style="background:#555;color:#eee" onclick="weg()">Löschen</button>
<script>function los(){var f=document.getElementById('f').files[0];var s=document.getElementById('s');
if(!f){s.textContent='Bitte zuerst eine Datei wählen.';return}
if(f.name.indexOf('ota')<0){s.textContent='Bitte die Datei mit «ota» im Namen nehmen (nicht die für 0x0).';return}
var x=new XMLHttpRequest(),d=new FormData();d.append('firmware',f,f.name);
x.upload.onprogress=function(e){document.getElementById('b').style.width=(100*e.loaded/e.total)+'%'};
x.onload=function(){s.textContent=x.responseText};x.onerror=function(){s.textContent='Verbindung abgebrochen.'};
x.open('POST','/update');x.send(d);s.textContent='Lade hoch …'}
function info(){fetch('/messinfo').then(r=>r.text()).then(t=>document.getElementById('m').textContent=t)}
function weg(){if(!confirm('Messdaten wirklich löschen? Vorher herunterladen!'))return;
fetch('/messung/loeschen',{method:'POST'}).then(r=>r.text()).then(t=>{alert(t);info()})}info()</script></body></html>)HTML";

void beim_upload() {
    HTTPUpload &u = server->upload();
    if (u.status == UPLOAD_FILE_START) {
        fehler = false;
        fehlertext[0] = 0;
        bytes = 0;
        Serial.printf("[OTA] Start: %s\n", u.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            fehler = true;
            snprintf(fehlertext, sizeof fehlertext, "KEIN PLATZ");
        }
    } else if (u.status == UPLOAD_FILE_WRITE && !fehler) {
        if (bytes == 0) {
            // esp_app_desc_t beginnt bei Offset 32 mit dem Magic 0xABCD5432 (little endian)
            if (u.currentSize < 36 || u.buf[0] != 0xE9 || u.buf[32] != 0x32 || u.buf[33] != 0x54 ||
                u.buf[34] != 0xCD || u.buf[35] != 0xAB) {
                fehler = true;
                snprintf(fehlertext, sizeof fehlertext, "FALSCHE DATEI");
                Update.abort();
                return;
            }
        }
        if (Update.write(u.buf, u.currentSize) != u.currentSize) {
            fehler = true;
            snprintf(fehlertext, sizeof fehlertext, "SCHREIBFEHLER");
            Update.abort();
            return;
        }
        bytes += u.currentSize;
    } else if (u.status == UPLOAD_FILE_END && !fehler) {
        if (Update.end(true)) {
            fertig = true;
            Serial.printf("[OTA] fertig, %lu Bytes\n", (unsigned long)bytes);
        } else {
            fehler = true;
            snprintf(fehlertext, sizeof fehlertext, "PRÜFUNG FEHLGESCHLAGEN");
        }
    } else if (u.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
        fehler = true;
        snprintf(fehlertext, sizeof fehlertext, "ABGEBROCHEN");
    }
}

void ota_task(void *) {
    for (;;) {
        server->handleClient();
        if (fertig) {
            delay(1500);
            ESP.restart();
        }
        if (millis() - start_ms > 10UL * 60 * 1000 && bytes == 0) ESP.restart();   // 10 min nichts: zurück
        delay(2);
    }
}

}  // namespace

void ota_start() {
    if (aktiv) return;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(OTA_SSID, OTA_PASS);
    server = new WebServer(80);
    server->on("/", HTTP_GET, [] { server->send_P(200, "text/html", SEITE); });
    server->on("/update", HTTP_POST,
               [] {
                   if (fertig) server->send(200, "text/plain", "Update erfolgreich – das Display startet neu.");
                   else server->send(400, "text/plain", String("Fehler: ") + fehlertext);
               },
               beim_upload);
    server->on("/messinfo", HTTP_GET, [] {
        char t[96];
        snprintf(t, sizeof t, "Messdatei: %lu KB, frei: %lu KB%s", (unsigned long)messlog_kb(),
                 (unsigned long)messlog_frei_kb(), messlog_voll() ? " (Speicher voll)" : "");
        server->send(200, "text/plain", t);
    });
    server->on("/messung.csv", HTTP_GET, [] {
        start_ms = millis();                         // während des Downloads nicht zurückfallen
        if (!LittleFS.exists(messlog_pfad())) { server->send(404, "text/plain", "Keine Messdaten vorhanden."); return; }
        File f = LittleFS.open(messlog_pfad(), FILE_READ);
        server->sendHeader("Content-Disposition", "attachment; filename=f20_messung.csv");
        server->streamFile(f, "text/csv");
        f.close();
    });
    server->on("/messung/loeschen", HTTP_POST, [] {
        server->send(200, "text/plain", messlog_loeschen() ? "Messdaten gelöscht." : "Löschen fehlgeschlagen.");
    });
    server->begin();
    start_ms = millis();
    aktiv = true;
    xTaskCreatePinnedToCore(ota_task, "ota", 8192, nullptr, 3, nullptr, 0);
    Serial.printf("[OTA] WLAN %s, Passwort %s, http://%s\n", OTA_SSID, OTA_PASS, WiFi.softAPIP().toString().c_str());
}

bool ota_aktiv() { return aktiv; }

const char *ota_text() {
    // Zentriert für das runde Display: kurze Zeilen, Überschriften gedimmt (#RRGGBB …# = LVGL-Recolor)
    if (fertig)
        snprintf(text, sizeof text, "UPDATE ERFOLGREICH\n\n#8F4E1A NEUSTART ...#");
    else if (bytes > 0 && !fehler)
        snprintf(text, sizeof text, "#8F4E1A UPDATE LÄUFT#\n\n%lu KB\n\n#8F4E1A NICHT AUSSCHALTEN#", (unsigned long)(bytes / 1024));
    else
        snprintf(text, sizeof text,
                 "UPDATE-MODUS\n\n#8F4E1A WLAN#\n%s\n#8F4E1A PASSWORT#\n%s\n#8F4E1A BROWSER#\n192.168.4.1\n\n"
                 "#8F4E1A MESSDATEN %lu KB#%s%s%s\n#8F4E1A 3 S DRÜCKEN = ZURÜCK#",
                 OTA_SSID, OTA_PASS, (unsigned long)messlog_kb(), fehler ? "\n#E2231A " : "", fehler ? fehlertext : "",
                 fehler ? "#" : "");
    return text;
}

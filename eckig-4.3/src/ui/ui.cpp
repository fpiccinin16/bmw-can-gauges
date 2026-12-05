// Oberfläche "Variante C": Kacheln im klassischen BMW-Orange (800×480), fünf Seiten.
// Tipp auf die Kopfzeile wechselt zur nächsten Seite.

#include "config.h"

#if UI_STYLE == 0

#include "ui/ui.h"

#include <Arduino.h>
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "diag/dtc.h"
#include "sensors/sensors.h"
#include "logging/sd_log.h"
#include "net/web.h"
#include "settings.h"
#include "vehicle_data.h"
#include "warn.h"

// Eigene Schriften (Montserrat mit Umlauten und °), erzeugt mit lv_font_conv
LV_FONT_DECLARE(font_m14);
LV_FONT_DECLARE(font_m18);
LV_FONT_DECLARE(font_sb22);
LV_FONT_DECLARE(font_sb56);
LV_FONT_DECLARE(font_b96);  // nur Ziffern, N, P, R, -, Punkt

namespace {

// ---- Farben: klassische BMW-Kombi-Beleuchtung ----
const lv_color_t C_BG = lv_color_hex(0x050403);
const lv_color_t C_TILE = lv_color_hex(0x14100C);
const lv_color_t C_TRACK = lv_color_hex(0x2A2016);
const lv_color_t C_TEXT = lv_color_hex(0xFF8C1A);    // Werte
const lv_color_t C_DIM = lv_color_hex(0xA35E22);     // Titel, Einheiten
const lv_color_t C_ACCENT = lv_color_hex(0xFF6F00);  // Balken, Linie
const lv_color_t C_STALE = lv_color_hex(0x4A3A2A);   // veraltete Werte
const lv_color_t C_CRIT = lv_color_hex(0xE2231A);    // Warnung
const lv_color_t C_COLD = lv_color_hex(0x4FB2F0);    // Öl noch kalt
const lv_color_t C_OK = lv_color_hex(0x3DDC84);      // CAN verbunden

enum class Level { Stale, Normal, Cold, Crit };

struct Tile {
    lv_obj_t *box, *title, *value, *unit, *bar;
    float vmin, vmax;
};

lv_obj_t *pageMain, *pageDrive, *pageDiag, *lblStatus, *lblDiag;

// Warnbalken: liegt bei einer Warnung über der Kopfzeile – auf jeder Seite sichtbar
lv_obj_t *warnBar, *warnLbl;
struct WarnItem {
    Channel ch;
    const char *name;
    const char *fmt;
};
// Reihenfolge = Wichtigkeit (das Erste steht links)
const WarnItem WARN_ITEMS[] = {
    {CH_OIL_PRESSURE, "ÖLDRUCK", "%.1f bar"}, {CH_OIL_TEMP, "ÖL", "%.0f °C"},
    {CH_COOLANT, "WASSER", "%.0f °C"},        {CH_DIFF_TEMP, "DIFFERENTIAL", "%.0f °C"},
    {CH_GEARBOX_TEMP, "GETRIEBE", "%.0f °C"}, {CH_BATTERY, "BATTERIE", "%.1f V"},
};
const int WARN_N = sizeof(WARN_ITEMS) / sizeof(WARN_ITEMS[0]);
const uint32_t WARN_DELAY_MS = 1500;  // so lange muss ein Wert kritisch sein (kein Aufblitzen beim Motorstart)
const uint32_t WARN_HOLD_MS = 3000;   // so lange bleibt der Balken mindestens stehen
uint32_t warnSince[WARN_N] = {0};     // 0 = nicht kritisch
uint32_t warnShownUntil = 0;
lv_obj_t *canPill, *canDot, *canText;  // CAN-Statusanzeige oben rechts

// Seiten: 0 = Hauptwerte, 1 = Fahrdaten, 2 = Sensoren, 3 = Fehlerspeicher, 4 = Bus-Diagnose
const int PAGE_COUNT = 5;  // Hauptwerte, Fahrdaten, Sensoren, Fehlerspeicher, Bus-Diagnose
lv_obj_t *pages[PAGE_COUNT];
lv_obj_t *pageDots[PAGE_COUNT];
int currentPage = 0;

// Fehlerspeicher-Seite
lv_obj_t *dtcList, *dtcSummary, *dtcStatus, *dtcEmpty;
const char *dtcUiMsg = nullptr;  // Hinweis der Oberfläche (z. B. "Nur im Stand")
uint32_t dtcUiMsgUntil = 0;
int dtcShownCount = -1;
uint32_t dtcShownRead = 0xFFFFFFFF;
Tile tRpm, tSpeed, tGear, tLat, tPedal, tTorque, tBatt;
// Hauptwerte: die sechs wichtigsten Grössen gross
Tile kOil, kOilP, kCool, kDiff, kDiffP, kGbx;

// Sensoren-Seite: G-Kreis + 4 Kacheln. Die zwei rechten Kacheln zeigen GPS-Tempo und
// Satelliten, wenn ein GPS gefunden wurde – sonst Tempo (CAN) und Querbeschleunigung.
const int GC_SIZE = 384;          // Durchmesser G-Kreis in Pixel
const float GC_FULL_G = 1.2f;     // Rand des Kreises = 1,2 g
lv_obj_t *gDot, *gMaxLbl;
Tile tOilP, tGps, tLong, tSats;
int sensMode = -1;  // -1 = noch nicht gesetzt, 0 = ohne GPS, 1 = mit GPS
float gMaxLat = 0, gMaxLong = 0;
lv_obj_t *lblDiag2;

lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, lv_color_t c, const char *t) {
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_label_set_text(l, t);
    return l;
}

lv_obj_t *mk_box(lv_obj_t *p, int x, int y, int w, int h, lv_color_t bg, int radius) {
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, bg, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

Tile mk_tile(lv_obj_t *p, int x, int y, const char *title, const char *unit, float vmin, float vmax,
             const lv_font_t *vf, int w = 182, int h = 196) {
    Tile t;
    t.vmin = vmin;
    t.vmax = vmax;
    t.box = mk_box(p, x, y, w, h, C_TILE, 10);
    lv_obj_set_style_border_width(t.box, 2, 0);
    lv_obj_set_style_border_color(t.box, C_TILE, 0);

    t.title = mk_label(t.box, &font_m14, C_DIM, title);
    lv_obj_set_pos(t.title, 14, 10);
    t.value = mk_label(t.box, vf, C_TEXT, "--");
    lv_obj_align(t.value, LV_ALIGN_LEFT_MID, 12, 2);
    t.unit = mk_label(t.box, &font_m18, C_DIM, unit);

    t.bar = lv_bar_create(t.box);
    lv_obj_set_pos(t.bar, 14, h - 16);
    lv_obj_set_size(t.bar, w - 28, 5);
    lv_bar_set_range(t.bar, 0, 1000);
    lv_obj_set_style_bg_color(t.bar, C_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(t.bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(t.bar, C_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_anim_time(t.bar, 120, LV_PART_MAIN);
    return t;
}

lv_color_t level_color(Level l) {
    switch (l) {
        case Level::Stale: return C_STALE;
        case Level::Cold: return C_COLD;
        case Level::Crit: return C_CRIT;
        default: return C_TEXT;
    }
}

// Wert, Farbe, Rahmen und Balken einer Kachel setzen
void set_tile(Tile &t, const char *text, float v, Level l) {
    lv_label_set_text(t.value, text);
    lv_obj_align_to(t.unit, t.value, LV_ALIGN_OUT_RIGHT_BOTTOM, 6, -10);
    lv_color_t c = level_color(l);
    lv_obj_set_style_text_color(t.value, c, 0);
    lv_obj_set_style_border_color(t.box, l == Level::Crit ? C_CRIT : C_TILE, 0);

    float f = (v - t.vmin) / (t.vmax - t.vmin);
    if (l == Level::Stale) f = 0;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    lv_bar_set_value(t.bar, (int)(f * 1000), LV_ANIM_ON);
    lv_obj_set_style_bg_color(t.bar, l == Level::Crit ? C_CRIT : l == Level::Cold ? C_COLD : C_ACCENT,
                              LV_PART_INDICATOR);
}

// Hilfsfunktion: Kanal lesen und Text formatieren
Level fmt(ChannelValue c, char *buf, size_t n, const char *f, float scale = 1.0f) {
    if (!c.valid) {
        snprintf(buf, n, "--");
        return Level::Stale;
    }
    snprintf(buf, n, f, c.value * scale);
    return Level::Normal;
}

// Warnstufe eines gültigen Werts übernehmen (Regeln in warn.h, gleich wie auf der Web-Seite)
Level with_warn(Level l, Channel ch, float v, bool engineRunning, const Settings &cfg) {
    if (l != Level::Normal) return l;
    switch (warn_level(ch, v, engineRunning, cfg)) {
        case Warn::Crit: return Level::Crit;
        case Warn::Cold: return Level::Cold;
        default: return Level::Normal;
    }
}

void show_page(int i) {
    currentPage = i;
    for (int k = 0; k < PAGE_COUNT; ++k) {
        if (k == i) lv_obj_clear_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(pageDots[k], k == i ? C_ACCENT : C_TRACK, 0);
    }
}

void on_header_click(lv_event_t *) { show_page((currentPage + 1) % PAGE_COUNT); }

// ---- Fehlerspeicher: Bedienung ----
void ui_hint(const char *msg) {
    dtcUiMsg = msg;
    dtcUiMsgUntil = millis() + 4000;
}

lv_obj_t *mk_button(lv_obj_t *p, int x, int y, int w, int h, const char *text, lv_color_t border) {
    lv_obj_t *b = lv_btn_create(p);
    lv_obj_remove_style_all(b);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, C_TILE, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b, C_TRACK, LV_STATE_PRESSED);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_set_style_border_width(b, 2, 0);
    lv_obj_set_style_border_color(b, border, 0);
    lv_obj_t *l = mk_label(b, &font_sb22, border, text);
    lv_obj_center(l);
    return b;
}

void close_overlay(lv_event_t *e) {
    lv_obj_t *overlay = (lv_obj_t *)lv_event_get_user_data(e);
    lv_obj_del_async(overlay);
}

void confirm_clear(lv_event_t *e) {
    dtc_request_clear();
    close_overlay(e);
}

void on_read(lv_event_t *) {
    // Auch das Lesen sendet auf dem Bus (nur Variante e90_diag) -> nur im Stand
    ChannelValue spd = vehicle::get(CH_SPEED);
    if (spd.valid && fabsf(spd.value) > 1.0f) {
        ui_hint("Lesen nur im Stand möglich");
        return;
    }
    dtc_request_read();
}

void on_clear(lv_event_t *) {
    ChannelValue spd = vehicle::get(CH_SPEED);
    ChannelValue rpm = vehicle::get(CH_RPM);
    if (spd.valid && fabsf(spd.value) > 1.0f) {
        ui_hint("Löschen nur im Stand möglich");
        return;
    }
    if (rpm.valid && rpm.value > 300.0f) {
        ui_hint("Motor abstellen, Zündung an lassen");
        return;
    }
    // Bestätigungsdialog über allem
    lv_obj_t *ov = mk_box(lv_layer_top(), 0, 0, 800, 480, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(ov, LV_OPA_70, 0);
    lv_obj_add_flag(ov, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *dlg = mk_box(ov, 160, 110, 480, 260, C_TILE, 14);
    lv_obj_set_style_border_width(dlg, 2, 0);
    lv_obj_set_style_border_color(dlg, C_CRIT, 0);
    lv_obj_t *t = mk_label(dlg, &font_sb22, C_TEXT, "Fehlerspeicher löschen?");
    lv_obj_set_pos(t, 24, 22);
    lv_obj_t *m = mk_label(dlg, &font_m18, C_DIM,
                           "Zündung an, Motor aus.\nDie Ursache wird dadurch nicht behoben.");
    lv_obj_set_pos(m, 24, 66);
    lv_obj_t *no = mk_button(dlg, 24, 176, 208, 60, "Abbrechen", C_ACCENT);
    lv_obj_add_event_cb(no, close_overlay, LV_EVENT_CLICKED, ov);
    lv_obj_t *yes = mk_button(dlg, 248, 176, 208, 60, "Löschen", C_CRIT);
    lv_obj_add_event_cb(yes, confirm_clear, LV_EVENT_CLICKED, ov);
}

// Liste neu aufbauen (nur wenn sich die Daten geändert haben)
void rebuild_dtc_list() {
    lv_obj_clean(dtcList);
    int n = dtc_count();
    dtcEmpty = nullptr;
    if (n == 0) {
        dtcEmpty = mk_label(dtcList, &font_m18, C_DIM,
                            dtc_has_data() ? "Keine Fehler gespeichert" : "Noch nicht gelesen. Tippe auf \"Fehler lesen\".");
        return;
    }
    for (int i = 0; i < n; ++i) {
        const DtcEntry &e = dtc_get(i);
        lv_obj_t *row = mk_box(dtcList, 0, 0, 744, 72, C_TILE, 10);
        lv_color_t c = e.active ? C_CRIT : C_ACCENT;
        mk_box(row, 0, 0, 6, 72, c, 3);
        lv_obj_t *code = mk_label(row, &font_sb22, C_TEXT, e.code);
        lv_obj_set_pos(code, 22, 8);
        lv_obj_t *txt = mk_label(row, &font_m14, C_DIM, e.text);
        lv_obj_set_pos(txt, 22, 42);
        lv_obj_t *ecu = mk_label(row, &font_m18, C_TEXT, e.ecu);
        lv_obj_align(ecu, LV_ALIGN_TOP_RIGHT, -18, 10);
        lv_obj_t *st = mk_label(row, &font_m14, c, e.active ? "aktiv" : "gespeichert");
        lv_obj_align(st, LV_ALIGN_BOTTOM_RIGHT, -18, -10);
    }
}

lv_obj_t *mk_page(lv_obj_t *scr) {
    lv_obj_t *p = lv_obj_create(scr);
    lv_obj_remove_style_all(p);
    lv_obj_set_pos(p, 0, 56);
    lv_obj_set_size(p, 800, 424);
    lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    return p;
}

}  // namespace

LV_IMG_DECLARE(splash_logo);

void ui_create() {
    // ---- Startbild: Logo auf Weiss, danach Überblendung zur Hauptseite ----
    lv_obj_t *splash = lv_scr_act();
    lv_obj_set_style_bg_color(splash, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(splash, LV_OPA_COVER, 0);
    lv_obj_clear_flag(splash, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *logo = lv_img_create(splash);
    lv_img_set_src(logo, &splash_logo);
    lv_obj_align(logo, LV_ALIGN_CENTER, 0, -10);

    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ---- Kopfzeile (antippen = Seite wechseln) ----
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_remove_style_all(hdr);
    lv_obj_set_size(hdr, 800, 56);
    lv_obj_add_flag(hdr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(hdr, on_header_click, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *name = mk_label(hdr, &font_sb22, C_TEXT, VEHICLE_NAME);
    lv_obj_set_pos(name, 20, 12);
    mk_box(hdr, 20, 44, 120, 4, C_ACCENT, 0);
    // CAN-Status: Punkt + Text in einer "Pille" oben rechts
    canPill = mk_box(hdr, 800 - 20 - 104, 10, 104, 32, C_TILE, 16);
    lv_obj_set_style_border_width(canPill, 2, 0);
    lv_obj_set_style_border_color(canPill, C_TRACK, 0);
    canDot = mk_box(canPill, 12, 9, 14, 14, C_STALE, 7);
    canText = mk_label(canPill, &font_m18, C_DIM, "CAN");
    lv_obj_align(canText, LV_ALIGN_LEFT_MID, 34, 0);
    lblStatus = mk_label(hdr, &font_m14, C_DIM, "warte ...");
    lv_obj_align_to(lblStatus, canPill, LV_ALIGN_OUT_LEFT_MID, -12, 0);
    if (DEMO_MODE) {
        lv_obj_t *d = mk_label(hdr, &font_m14, C_CRIT, "DEMO");
        lv_obj_align_to(d, name, LV_ALIGN_OUT_RIGHT_MID, 14, 2);
    }
    // Seitenanzeige: ein Punkt pro Seite in der Mitte der Kopfzeile
    for (int k = 0; k < PAGE_COUNT; ++k) {
        pageDots[k] = mk_box(hdr, 400 - (PAGE_COUNT - 1) * 12 - 6 + k * 24, 22, 12, 12, C_TRACK, 6);
    }

    // ---- Hauptwerte: Motor oben (Öl, Öldruck, Wasser) – Antrieb unten (Differential, Getriebe) ----
    pageMain = mk_page(scr);
    kOil = mk_tile(pageMain, 20, 8, "Öltemperatur", "°C", 40, 140, &font_b96, 248, 200);
    kOilP = mk_tile(pageMain, 276, 8, "Öldruck", "bar", 0, 8, &font_b96, 248, 200);
    kCool = mk_tile(pageMain, 532, 8, "Wassertemperatur", "°C", 40, 120, &font_b96, 248, 200);
    kDiff = mk_tile(pageMain, 20, 216, "Differentialöl", "°C", 20, 140, &font_b96, 248, 200);
    kDiffP = mk_tile(pageMain, 276, 216, "Differential-Druck", "bar", 0, 5, &font_b96, 248, 200);
    kGbx = mk_tile(pageMain, 532, 216, "Getriebeöl", "°C", 20, 140, &font_b96, 248, 200);

    // ---- Fahrdaten: oben 4 Kacheln, unten Gaspedal (doppelt breit), Moment, Batterie ----
    pageDrive = mk_page(scr);
    const int x0 = 20, x1 = 212, x2 = 404, x3 = 596, y0 = 8, y1 = 214;
    tRpm = mk_tile(pageDrive, x0, y0, "Drehzahl", "", 0, settings::get().rpmMax, &font_sb56);
    tSpeed = mk_tile(pageDrive, x1, y0, "Tempo", "km/h", 0, 250, &font_sb56);
    tGear = mk_tile(pageDrive, x2, y0, "Gang", "", 0, 6, &font_b96);
    tLat = mk_tile(pageDrive, x3, y0, "Querbeschl.", "g", 0, 1.2f, &font_sb56);
    tPedal = mk_tile(pageDrive, x0, y1, "Gaspedal", "%", 0, 100, &font_b96, x1 - x0 + 182, 196);
    // Gaspedal: dicker Balken über die ganze Breite
    lv_obj_set_size(tPedal.bar, x1 - x0 + 182 - 28, 26);
    lv_obj_set_pos(tPedal.bar, 14, 196 - 40);
    lv_obj_set_style_radius(tPedal.bar, 6, LV_PART_MAIN);
    lv_obj_set_style_radius(tPedal.bar, 6, LV_PART_INDICATOR);
    lv_obj_align(tPedal.value, LV_ALIGN_LEFT_MID, 12, -14);
    tTorque = mk_tile(pageDrive, x2, y1, "Moment", "Nm", 0, 320, &font_sb56);
    tBatt = mk_tile(pageDrive, x3, y1, "Batterie", "V", 11, 15, &font_sb56);

    // ---- Sensoren-Seite: G-Kreis links, 4 Kacheln rechts ----
    lv_obj_t *pageSens = mk_page(scr);
    {
        lv_obj_t *gc = mk_box(pageSens, 20, 8, GC_SIZE, 404, C_TILE, 10);
        lv_obj_t *gt = mk_label(gc, &font_m14, C_DIM, "G-Kraft");
        lv_obj_set_pos(gt, 14, 10);
        const int cx = GC_SIZE / 2, cy = 214, rFull = 170;
        // Ringe bei 0,5 g und 1,0 g
        for (float gr : {0.5f, 1.0f}) {
            int r = (int)(rFull * gr / GC_FULL_G);
            lv_obj_t *ring = lv_obj_create(gc);
            lv_obj_remove_style_all(ring);
            lv_obj_set_size(ring, 2 * r, 2 * r);
            lv_obj_set_pos(ring, cx - r, cy - r);
            lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_border_width(ring, 2, 0);
            lv_obj_set_style_border_color(ring, C_TRACK, 0);
            lv_obj_t *rl = mk_label(gc, &font_m14, C_STALE, gr < 0.75f ? "0,5 g" : "1,0 g");
            lv_obj_set_pos(rl, cx + 4, cy - r - 18);
        }
        mk_box(gc, cx - rFull, cy, 2 * rFull, 1, C_TRACK, 0);
        mk_box(gc, cx, cy - rFull, 1, 2 * rFull, C_TRACK, 0);
        gDot = mk_box(gc, cx - 11, cy - 11, 22, 22, C_ACCENT, 11);
        gMaxLbl = mk_label(gc, &font_m14, C_DIM, "");
        lv_obj_align(gMaxLbl, LV_ALIGN_BOTTOM_LEFT, 14, -10);
    }
    tOilP = mk_tile(pageSens, 420, 8, "Öldruck", "bar", 0, 8, &font_sb56);
    tGps = mk_tile(pageSens, 612, 8, "GPS-Tempo", "km/h", 0, 250, &font_sb56);
    tLong = mk_tile(pageSens, 420, 214, "Längsbeschl.", "g", 0, 1.2f, &font_sb56);
    tSats = mk_tile(pageSens, 612, 214, "Satelliten", "", 0, 20, &font_sb56);

    // ---- Fehlerspeicher-Seite ----
    lv_obj_t *pageDtc = mk_page(scr);
    lv_obj_t *dt = mk_label(pageDtc, &font_sb22, C_TEXT, "Fehlerspeicher");
    lv_obj_set_pos(dt, 20, 4);
    dtcSummary = mk_label(pageDtc, &font_m14, C_DIM, "");
    lv_obj_align_to(dtcSummary, dt, LV_ALIGN_OUT_RIGHT_BOTTOM, 16, -3);
    dtcList = lv_obj_create(pageDtc);
    lv_obj_remove_style_all(dtcList);
    lv_obj_set_pos(dtcList, 20, 44);
    lv_obj_set_size(dtcList, 760, 284);
    lv_obj_set_flex_flow(dtcList, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(dtcList, 8, 0);
    lv_obj_set_scroll_dir(dtcList, LV_DIR_VER);
    lv_obj_t *bRead = mk_button(pageDtc, 20, 342, 240, 64, "Fehler lesen", C_ACCENT);
    lv_obj_add_event_cb(bRead, on_read, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bClear = mk_button(pageDtc, 276, 342, 240, 64, "Fehler löschen", C_CRIT);
    lv_obj_add_event_cb(bClear, on_clear, LV_EVENT_CLICKED, nullptr);
    dtcStatus = mk_label(pageDtc, &font_m14, C_DIM, "");
    lv_obj_set_width(dtcStatus, 244);
    lv_label_set_long_mode(dtcStatus, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(dtcStatus, 536, 352);

    // ---- Bus-Diagnose-Seite ----
    pageDiag = mk_page(scr);
    lv_obj_t *bt = mk_label(pageDiag, &font_sb22, C_TEXT, "Bus-Diagnose");
    lv_obj_set_pos(bt, 20, 4);
    lblDiag = mk_label(pageDiag, &font_m18, C_TEXT, "");
    lv_obj_set_pos(lblDiag, 24, 44);
    lblDiag2 = mk_label(pageDiag, &font_m14, C_TEXT, "");
    lv_obj_set_pos(lblDiag2, 470, 8);

    // ---- Warnbalken über der Kopfzeile (zuletzt angelegt = liegt zuoberst) ----
    warnBar = mk_box(scr, 0, 0, 800, 56, C_CRIT, 0);
    lv_obj_add_flag(warnBar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(warnBar, on_header_click, LV_EVENT_CLICKED, nullptr);  // Seitenwechsel bleibt möglich
    warnLbl = mk_label(warnBar, &font_sb22, lv_color_white(), "");
    lv_obj_center(warnLbl);
    lv_obj_add_flag(warnBar, LV_OBJ_FLAG_HIDDEN);

    pages[0] = pageMain;
    pages[1] = pageDrive;
    pages[2] = pageSens;
    pages[3] = pageDtc;
    pages[4] = pageDiag;
    show_page(0);

    // Startbild SPLASH_MS lang zeigen, dann in 400 ms zur Hauptseite überblenden
    lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_FADE_ON, 400, SPLASH_MS, true);
}

void ui_update() {
    char buf[48];
    const Settings &cfg = settings::get();

    // ---- Kopfzeile ----
    vehicle::BusStats s = vehicle::getStats();
    // grün = Frames kommen an, rot = keine Daten oder Busfehler, orange = Demo
    bool demo = DEMO_MODE;
    bool ok = s.busActive && strcmp(s.state, "BUS-OFF") != 0;
    lv_color_t dot = demo ? C_ACCENT : ok ? C_OK : C_CRIT;
    lv_obj_set_style_bg_color(canDot, dot, 0);
    lv_obj_set_style_border_color(canPill, demo ? C_TRACK : ok ? C_TRACK : C_CRIT, 0);
    lv_obj_set_style_text_color(canText, ok || demo ? C_TEXT : C_CRIT, 0);
    if (demo) snprintf(buf, sizeof(buf), "Demo-Daten");
    else if (ok) snprintf(buf, sizeof(buf), "%lu fr/s", (unsigned long)s.framesPerSecond);
    else if (strcmp(s.state, "RUN") == 0) snprintf(buf, sizeof(buf), "keine Daten");
    else snprintf(buf, sizeof(buf), "%s", s.state);
    lv_label_set_text(lblStatus, buf);
    lv_obj_set_style_text_color(lblStatus, ok || demo ? C_DIM : C_CRIT, 0);
    lv_obj_align_to(lblStatus, canPill, LV_ALIGN_OUT_LEFT_MID, -12, 0);

    // ---- Kacheln ----
    ChannelValue rpm = vehicle::get(CH_RPM);
    bool engineRunning = engine_running();
    Level l = with_warn(fmt(rpm, buf, sizeof buf, "%.0f"), CH_RPM, rpm.value, engineRunning, cfg);
    set_tile(tRpm, buf, rpm.value, l);

    ChannelValue spd = vehicle::get(CH_SPEED);
    set_tile(tSpeed, buf, spd.value, fmt(spd, buf, sizeof buf, "%.0f"));

    ChannelValue gear = vehicle::get(CH_GEAR);
    l = fmt(gear, buf, sizeof buf, "%.0f");
    if (l == Level::Normal && gear.value < 0.5f) snprintf(buf, sizeof buf, "N");
    set_tile(tGear, buf, gear.value, l);

    ChannelValue lat = vehicle::get(CH_LAT_ACC);
    if (!lat.valid) lat = vehicle::get(CH_IMU_LAT);  // ohne CAN-Wert: IMU verwenden
    float g = fabsf(lat.value) / 9.81f;
    l = lat.valid ? Level::Normal : Level::Stale;
    snprintf(buf, sizeof buf, lat.valid ? "%.2f" : "--", g);
    set_tile(tLat, buf, g, l);

    ChannelValue oil = vehicle::get(CH_OIL_TEMP);
    l = with_warn(fmt(oil, buf, sizeof buf, "%.0f"), CH_OIL_TEMP, oil.value, engineRunning, cfg);
    set_tile(kOil, buf, oil.value, l);

    ChannelValue cool = vehicle::get(CH_COOLANT);
    l = with_warn(fmt(cool, buf, sizeof buf, "%.0f"), CH_COOLANT, cool.value, engineRunning, cfg);
    set_tile(kCool, buf, cool.value, l);

    ChannelValue trq = vehicle::get(CH_TORQUE);
    set_tile(tTorque, buf, trq.value, fmt(trq, buf, sizeof buf, "%.0f"));

    ChannelValue bat = vehicle::get(CH_BATTERY);
    l = with_warn(fmt(bat, buf, sizeof buf, "%.1f"), CH_BATTERY, bat.value, engineRunning, cfg);
    set_tile(tBatt, buf, bat.value, l);

    // ---- Fehlerspeicher ----
    if (dtc_count() != dtcShownCount || dtc_last_read_ms() != dtcShownRead) {
        dtcShownCount = dtc_count();
        dtcShownRead = dtc_last_read_ms();
        rebuild_dtc_list();
    }
    if (dtc_has_data()) {
        int active = 0;
        for (int i = 0; i < dtc_count(); ++i) active += dtc_get(i).active ? 1 : 0;
        snprintf(buf, sizeof buf, "%d Einträge, %d aktiv", dtc_count(), active);
    } else {
        buf[0] = 0;
    }
    lv_label_set_text(dtcSummary, buf);
    bool hint = dtcUiMsg && (int32_t)(dtcUiMsgUntil - millis()) > 0;
    DtcState ds = dtc_state();
    lv_label_set_text(dtcStatus, hint ? dtcUiMsg : dtc_message());
    lv_obj_set_style_text_color(dtcStatus,
                                hint || ds == DtcState::Error || ds == DtcState::Unavailable ? C_CRIT : C_DIM, 0);

    // ---- Öldruck, Differential, Getriebe (Hauptwerte), Gaspedal (Fahrdaten) ----
    ChannelValue op = vehicle::get(CH_OIL_PRESSURE);
    l = with_warn(fmt(op, buf, sizeof buf, "%.1f"), CH_OIL_PRESSURE, op.value, engineRunning, cfg);
    set_tile(tOilP, buf, op.value, l);
    set_tile(kOilP, buf, op.value, l);

    ChannelValue dt = vehicle::get(CH_DIFF_TEMP);
    l = with_warn(fmt(dt, buf, sizeof buf, "%.0f"), CH_DIFF_TEMP, dt.value, engineRunning, cfg);
    set_tile(kDiff, buf, dt.value, l);

    ChannelValue dp = vehicle::get(CH_DIFF_PRESSURE);
    set_tile(kDiffP, buf, dp.value, fmt(dp, buf, sizeof buf, "%.1f"));

    ChannelValue gb = vehicle::get(CH_GEARBOX_TEMP);
    l = with_warn(fmt(gb, buf, sizeof buf, "%.0f"), CH_GEARBOX_TEMP, gb.value, engineRunning, cfg);
    set_tile(kGbx, buf, gb.value, l);

    ChannelValue ped = vehicle::get(CH_PEDAL);
    set_tile(tPedal, buf, ped.value, fmt(ped, buf, sizeof buf, "%.0f"));

    // ---- Warnbalken: alle kritischen Werte, egal welche Seite gerade offen ist ----
    {
        uint32_t now = millis();
        char line[120];
        int len = 0, shown = 0, more = 0;
        line[0] = 0;
        for (int i = 0; i < WARN_N; ++i) {
            ChannelValue c = vehicle::get(WARN_ITEMS[i].ch);
            bool crit = c.valid && warn_level(WARN_ITEMS[i].ch, c.value, engineRunning, cfg) == Warn::Crit;
            if (!crit) {
                warnSince[i] = 0;
                continue;
            }
            if (warnSince[i] == 0) warnSince[i] = now ? now : 1;
            if (now - warnSince[i] < WARN_DELAY_MS) continue;
            if (shown >= 2) {  // mehr als zwei passen nicht lesbar in die Zeile
                ++more;
                continue;
            }
            char val[24];
            snprintf(val, sizeof val, WARN_ITEMS[i].fmt, c.value);
            len += snprintf(line + len, sizeof(line) - len, "%s%s  %s", shown ? "     " : "", WARN_ITEMS[i].name, val);
            ++shown;
        }
        if (more) snprintf(line + len, sizeof(line) - len, "     +%d", more);
        if (shown) {
            warnShownUntil = now + WARN_HOLD_MS;
            lv_label_set_text(warnLbl, line);
            lv_obj_center(warnLbl);
            // Hintergrund pulsiert zwischen hell- und dunkelrot (2,5-mal pro Sekunde)
            lv_obj_set_style_bg_color(warnBar, (now / 400) % 2 ? C_CRIT : lv_color_hex(0x8A1410), 0);
            lv_obj_clear_flag(warnBar, LV_OBJ_FLAG_HIDDEN);
        } else if ((int32_t)(warnShownUntil - now) <= 0) {
            lv_obj_add_flag(warnBar, LV_OBJ_FLAG_HIDDEN);
        }
    }

    // ---- Sensoren ----
    if (currentPage == 2) {
        // G-Kreis: bevorzugt IMU, sonst CAN (DSC)
        ChannelValue gl = vehicle::get(CH_IMU_LAT), gg = vehicle::get(CH_IMU_LONG);
        if (!gl.valid) gl = vehicle::get(CH_LAT_ACC);
        if (!gg.valid) gg = vehicle::get(CH_LONG_ACC);
        const int cx = GC_SIZE / 2, cy = 214, rFull = 170;
        if (gl.valid && gg.valid) {
            float gx = gl.value / 9.81f, gy = gg.value / 9.81f;
            if (fabsf(gx) > gMaxLat) gMaxLat = fabsf(gx);
            if (fabsf(gy) > gMaxLong) gMaxLong = fabsf(gy);
            float px = gx / GC_FULL_G, py = gy / GC_FULL_G;
            float len = sqrtf(px * px + py * py);
            if (len > 1) { px /= len; py /= len; }
            // quer nach rechts = Punkt nach rechts, Beschleunigen = Punkt nach unten (wie Fahrgefühl)
            lv_obj_set_pos(gDot, cx + (int)(px * rFull) - 11, cy + (int)(py * rFull) - 11);
            lv_obj_set_style_bg_color(gDot, C_ACCENT, 0);
        } else {
            lv_obj_set_pos(gDot, cx - 11, cy - 11);
            lv_obj_set_style_bg_color(gDot, C_STALE, 0);
        }
        snprintf(buf, sizeof buf, "max quer %.2f g   längs %.2f g", gMaxLat, gMaxLong);
        lv_label_set_text(gMaxLbl, buf);


        SensorStatus ss = sensors_status();
        int mode = ss.gps ? 1 : 0;
        if (mode != sensMode) {  // Titel und Skalen nur beim Wechsel neu setzen
            sensMode = mode;
            lv_label_set_text(tGps.title, mode ? "GPS-Tempo" : "Tempo");
            lv_label_set_text(tSats.title, mode ? "Satelliten" : "Querbeschl.");
            tSats.vmax = mode ? 20.0f : 1.2f;
        }

        ChannelValue gs = vehicle::get(mode ? CH_GPS_SPEED : CH_SPEED);
        set_tile(tGps, buf, gs.value, fmt(gs, buf, sizeof buf, "%.0f"));

        ChannelValue lg = gg;
        l = lg.valid ? Level::Normal : Level::Stale;
        snprintf(buf, sizeof buf, lg.valid ? "%+.2f" : "--", lg.value / 9.81f);
        set_tile(tLong, buf, fabsf(lg.value) / 9.81f, l);

        if (mode) {
            ChannelValue sat = vehicle::get(CH_GPS_SATS);
            l = fmt(sat, buf, sizeof buf, "%.0f");
            if (l == Level::Normal && !ss.gpsFix) l = Level::Cold;  // blau = noch kein Fix
            set_tile(tSats, buf, sat.value, l);
            lv_label_set_text(tSats.unit, sat.valid ? (ss.gpsFix ? "Fix" : "kein Fix") : "");
        } else {
            l = gl.valid ? Level::Normal : Level::Stale;
            snprintf(buf, sizeof buf, gl.valid ? "%.2f" : "--", fabsf(gl.value) / 9.81f);
            set_tile(tSats, buf, fabsf(gl.value) / 9.81f, l);
            lv_label_set_text(tSats.unit, "g");
        }
    }

    // ---- Bus-Diagnose ----
    if (currentPage == 4) {
        static const char *names[] = {"Drehzahl",   "Tempo",       "Kühlmittel", "Öl",          "Gaspedal",
                                      "Moment",     "Batterie",    "Quer (CAN)", "Längs (CAN)", "Gang",
                                      "Luftdruck",  "Öldruck",     "Diff-Öl",    "Diff-Druck",  "Getriebeöl",
                                      "Quer (IMU)", "Längs (IMU)", "GPS-Tempo",  "Satelliten",  "Pedal roh"};
        static_assert(sizeof(names) / sizeof(names[0]) == CH_COUNT, "names: ein Eintrag pro Kanal");
        SensorStatus ss = sensors_status();
        String txt;
        txt.reserve(500);
        ChannelValue r = vehicle::get(CH_RPM), v = vehicle::get(CH_SPEED);
        if (r.valid && v.valid && v.value > 5) txt += "1/min pro km/h: " + String(r.value / v.value, 1) + "\n";
        txt += "CAN-Bus\n";
        txt += String("  Zustand: ") + s.state + "\n";
        txt += "  Frames: " + String(s.framesTotal) + "\n";
        txt += "  Rate: " + String(s.framesPerSecond) + " fr/s\n";
        txt += "  RX-Fehler: " + String(s.rxErrors) + "  verpasst: " + String(s.rxMissed) + "\n";
        txt += String("  ") + (CAN_LISTEN_ONLY ? "LISTEN-ONLY" : "NORMAL") + ", " + String(CAN_BITRATE_KBPS) + " kbit/s\n\n";
        txt += "Sensoren (I²C)\n";
        txt += String("  ADS1115: ") + (ss.ads ? "OK" : "nicht gefunden") + "\n";
        txt += String("  IMU: ") + (ss.imu ? "OK" : "nicht gefunden") + "\n";
        txt += String("  GPS: ") + (ss.gps ? (ss.gpsFix ? "OK, Fix" : "OK, kein Fix") : "nicht gefunden") + "\n";
        txt += "  I²C-Fehler: " + String(ss.i2cErrors) + "\n";
        txt += String("  Adressen: ") + ss.i2cFound + "\n\n";
        LogStatus ls = sd_log_status();
        txt += String("Logging: ") + (!ls.cardOk ? "keine SD-Karte" : ls.recording ? ls.file : "pausiert");
        if (ls.recording) txt += "  (" + String(ls.lines) + " Zeilen)";
        txt += String("\nWLAN: ") + (WIFI_ENABLED ? String(WIFI_SSID) + ", " + String(web_clients()) + " Gerät(e)" : String("aus"));
        lv_label_set_text(lblDiag, txt.c_str());

        // Nachkommastellen je Kanal (gleiche Reihenfolge wie names)
        static const uint8_t decimals[] = {0, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 1, 0, 1, 0, 2, 2, 0, 0, 0};
        static_assert(sizeof(decimals) == CH_COUNT, "decimals: ein Eintrag pro Kanal");
        String vals;
        vals.reserve(500);
        for (int i = 0; i < CH_COUNT; ++i) {
            ChannelValue c = vehicle::get((Channel)i);
            vals += String(names[i]) + ": " + (c.valid ? String(c.value, (unsigned int)decimals[i]) : String("--")) + "\n";
        }
        lv_label_set_text(lblDiag2, vals.c_str());
    }
}

#endif  // UI_STYLE == 0

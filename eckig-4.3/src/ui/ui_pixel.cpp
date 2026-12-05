// Oberfläche "Pixel" (UI_STYLE 1): die ganze Oberfläche im Stil eines orangen Punktmatrix-LCDs.
// Gleiche fünf Seiten und gleiche Bedienung wie das Kachel-Design (ui.cpp, UI_STYLE 0):
// Tipp auf die Kopfzeile = nächste Seite. Schriften: src/fonts/font_px_*.c, eigene Zeichnung,
// erzeugt mit tools/pixelfont/gen_pixelfont.py (nur Grossbuchstaben – Texte werden umgewandelt).

#include "config.h"

#if UI_STYLE == 1

#include <Arduino.h>
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "diag/dtc.h"
#include "logging/sd_log.h"
#include "net/web.h"
#include "sensors/sensors.h"
#include "settings.h"
#include "ui/ui.h"
#include "vehicle_data.h"
#include "warn.h"

LV_FONT_DECLARE(font_px_xs);  // 10 × 14 px, Listen und Hinweise
LV_FONT_DECLARE(font_px_s);   // Titel
LV_FONT_DECLARE(font_px_m);   // Einheiten, Kopfzeile, Knöpfe
LV_FONT_DECLARE(font_px_l);   // Werte

namespace {

// ---- Farben ----
const lv_color_t P_BG = lv_color_hex(0x050403);
const lv_color_t P_TEXT = lv_color_hex(0xFF8C1A);
const lv_color_t P_DIM = lv_color_hex(0xA35E22);
const lv_color_t P_HIST = lv_color_hex(0x3A1F08);      // Verlauf, dunkel damit der Wert lesbar bleibt
const lv_color_t P_HIST_NOW = lv_color_hex(0x6A3A0E);  // jüngster Balken etwas heller
const lv_color_t P_LINE = lv_color_hex(0x2A2016);
const lv_color_t P_STALE = lv_color_hex(0x4A3A2A);
const lv_color_t P_CRIT = lv_color_hex(0xE2231A);
const lv_color_t P_CRIT_DARK = lv_color_hex(0x8A1410);
const lv_color_t P_CRIT_HIST = lv_color_hex(0x4A0D0A);
const lv_color_t P_COLD = lv_color_hex(0x4FB2F0);
const lv_color_t P_OK = lv_color_hex(0x3DDC84);

// ---- Grundbausteine ----
lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h, lv_color_t bg) {
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, bg, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

// Text in Grossbuchstaben umwandeln (die Punktschrift hat nur Versalien): a–z, ä ö ü, ß -> SS
void upper(const char *in, char *out, size_t n) {
    size_t k = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && k + 3 < n; ++p) {
        if (*p >= 'a' && *p <= 'z') {
            out[k++] = *p - 32;
        } else if (*p == 0xC3 && p[1]) {
            unsigned char c = p[1];
            ++p;
            if (c == 0x9F) {  // ß
                out[k++] = 'S';
                out[k++] = 'S';
                continue;
            }
            out[k++] = 0xC3;
            out[k++] = (c == 0xA4 || c == 0xB6 || c == 0xBC) ? c - 0x20 : c;  // ä ö ü -> Ä Ö Ü
        } else {
            out[k++] = *p;
        }
    }
    out[k] = 0;
}

lv_obj_t *text(lv_obj_t *p, const lv_font_t *f, lv_color_t c, const char *t) {
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, c, 0);
    char buf[160];
    upper(t, buf, sizeof buf);
    lv_label_set_text(l, buf);
    return l;
}

void set_text(lv_obj_t *l, const char *t) {
    static char buf[1400];
    upper(t, buf, sizeof buf);
    lv_label_set_text(l, buf);
}

// Rahmen aus 2-px-Linie (für Knöpfe und Dialog)
void frame(lv_obj_t *o, lv_color_t c) {
    lv_obj_set_style_border_width(o, 2, 0);
    lv_obj_set_style_border_color(o, c, 0);
}

lv_obj_t *mk_page(lv_obj_t *scr) {
    lv_obj_t *p = box(scr, 0, 56, 800, 424, P_BG);
    lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
    return p;
}

// ---- Seiten und Kopfzeile ----
const int PAGE_COUNT = 5;  // Hauptwerte, Fahrdaten, Sensoren, Fehlerspeicher, Bus-Diagnose
lv_obj_t *pages[PAGE_COUNT];
lv_obj_t *pageDots[PAGE_COUNT];
int currentPage = 0;
lv_obj_t *canDot, *canText, *lblStatus;

void show_page(int i) {
    currentPage = i;
    for (int k = 0; k < PAGE_COUNT; ++k) {
        if (k == i) lv_obj_clear_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(pageDots[k], k == i ? P_TEXT : P_LINE, 0);
    }
}

void on_header_click(lv_event_t *) { show_page((currentPage + 1) % PAGE_COUNT); }

// ---- Wert-Kacheln mit Verlauf (Seiten 1 und 2) ----
const int TILE_W = 370, TILE_H = 128, GAP_X = 20, GAP_Y = 10, X0 = 20, Y0 = 10;
const int BAR_W = 8, BAR_GAP = 2, BAR_STEP = 4;  // Balken in 4-px-Stufen = Pixel-Look
const int N_BARS = TILE_W / (BAR_W + BAR_GAP);   // 37 Balken
const uint32_t SAMPLE_MS = 500;                  // alle 0,5 s ein Balken -> ~18 s Verlauf

struct PxTile {
    Channel ch;
    const char *fmt;
    float vmin, vmax;
    lv_obj_t *box, *value, *unit;
    lv_obj_t *bars[N_BARS];
    float hist[N_BARS];  // NAN = kein Wert
    int head;            // Index des ältesten Werts
};

struct PxDef {
    Channel ch;
    const char *title, *unit, *fmt;
    float vmin, vmax;
};

const PxDef DEFS[2][6] = {
    {{CH_OIL_TEMP, "Öltemperatur", "°C", "%.0f", 40, 140},
     {CH_OIL_PRESSURE, "Öldruck", "bar", "%.1f", 0, 8},
     {CH_COOLANT, "Wasser", "°C", "%.0f", 40, 120},
     {CH_DIFF_TEMP, "Differentialöl", "°C", "%.0f", 20, 140},
     {CH_DIFF_PRESSURE, "Diff-Druck", "bar", "%.1f", 0, 5},
     {CH_GEARBOX_TEMP, "Getriebeöl", "°C", "%.0f", 20, 140}},
    {{CH_RPM, "Drehzahl 1/min", "", "%.0f", 0, 7500},
     {CH_SPEED, "Tempo", "km/h", "%.0f", 0, 250},
     {CH_GEAR, "Gang", "", "%.0f", 0, 6},
     {CH_PEDAL, "Gaspedal", "%", "%.0f", 0, 100},
     {CH_TORQUE, "Moment", "Nm", "%.0f", 0, 320},
     {CH_BATTERY, "Batterie", "V", "%.1f", 11, 15}},
};

PxTile tiles[2][6];
uint32_t lastSample = 0;

void mk_tile(PxTile &t, const PxDef &d, lv_obj_t *page, int x, int y) {
    t.ch = d.ch;
    t.fmt = d.fmt;
    t.vmin = d.vmin;
    t.vmax = d.vmax;
    t.head = 0;
    t.box = box(page, x, y, TILE_W, TILE_H, P_BG);
    for (int i = 0; i < N_BARS; ++i) {  // Verlauf zuerst, damit Titel und Wert darüber liegen
        t.hist[i] = NAN;
        t.bars[i] = box(t.box, i * (BAR_W + BAR_GAP), TILE_H - 2, BAR_W, 0, P_HIST);
    }
    box(t.box, 0, TILE_H - 2, TILE_W, 2, P_LINE);  // Grundlinie
    lv_obj_t *title = text(t.box, &font_px_s, P_TEXT, d.title);
    lv_obj_set_pos(title, 6, 4);
    t.value = text(t.box, &font_px_l, P_TEXT, "--");
    lv_obj_set_pos(t.value, 8, 40);
    t.unit = text(t.box, &font_px_m, P_TEXT, d.unit);
}

void draw_bars(PxTile &t, Warn w) {
    const int maxH = TILE_H - 40;  // Verlauf bleibt unter dem Titel
    for (int i = 0; i < N_BARS; ++i) {
        float v = t.hist[(t.head + i) % N_BARS];  // links = alt, rechts = neu
        int h = 0;
        if (!isnan(v)) {
            float f = (v - t.vmin) / (t.vmax - t.vmin);
            f = f < 0 ? 0 : f > 1 ? 1 : f;
            h = ((int)(f * maxH) / BAR_STEP) * BAR_STEP;
            if (h == 0 && f > 0) h = BAR_STEP;
        }
        lv_obj_set_height(t.bars[i], h);
        lv_obj_set_y(t.bars[i], TILE_H - 2 - h);
        lv_color_t c = w == Warn::Crit ? P_CRIT_HIST : i == N_BARS - 1 ? P_HIST_NOW : P_HIST;
        lv_obj_set_style_bg_color(t.bars[i], c, 0);
    }
}

lv_color_t warn_color(bool valid, Warn w) {
    return !valid ? P_STALE : w == Warn::Crit ? P_CRIT : w == Warn::Cold ? P_COLD : P_TEXT;
}

// ---- Sensoren-Seite ----
const int GC_X = 20, GC_Y = 10, GC_W = 360, GC_H = 404, GC_CX = 180, GC_CY = 222, GC_R = 150;
const float GC_FULL_G = 1.2f;
lv_obj_t *gDot, *gMax;
float gMaxLat = 0, gMaxLong = 0;
struct Row {
    lv_obj_t *title, *value, *unit;
};
Row sRows[4];  // Öldruck, Tempo/GPS, Längs, Quer/Satelliten
int sensMode = -1;

Row mk_row(lv_obj_t *page, int y, const char *title, const char *unit) {
    Row r;
    r.title = text(page, &font_px_s, P_TEXT, title);
    lv_obj_set_pos(r.title, 410, y + 4);
    r.value = text(page, &font_px_l, P_TEXT, "--");
    lv_obj_set_pos(r.value, 410, y + 30);
    r.unit = text(page, &font_px_m, P_TEXT, unit);
    box(page, 400, y + 100, 380, 1, P_LINE);
    return r;
}

void set_row(Row &r, const char *val, lv_color_t c) {
    set_text(r.value, val);
    lv_obj_set_style_text_color(r.value, c, 0);
    lv_obj_set_style_text_color(r.unit, c, 0);
    lv_obj_align_to(r.unit, r.value, LV_ALIGN_OUT_RIGHT_BOTTOM, 10, -4);
}

// ---- Fehlerspeicher-Seite ----
lv_obj_t *dtcList, *dtcSummary, *dtcStatus;
const char *dtcUiMsg = nullptr;
uint32_t dtcUiMsgUntil = 0;
int dtcShownCount = -1;
uint32_t dtcShownRead = 0xFFFFFFFF;

void ui_hint(const char *msg) {
    dtcUiMsg = msg;
    dtcUiMsgUntil = millis() + 4000;
}

lv_obj_t *button(lv_obj_t *p, int x, int y, int w, int h, const char *label, lv_color_t c, const lv_font_t *f) {
    lv_obj_t *b = lv_btn_create(p);
    lv_obj_remove_style_all(b);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, P_BG, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b, P_LINE, LV_STATE_PRESSED);
    frame(b, c);
    lv_obj_t *l = text(b, f, c, label);
    lv_obj_center(l);
    return b;
}

void close_overlay(lv_event_t *e) { lv_obj_del_async((lv_obj_t *)lv_event_get_user_data(e)); }

void confirm_clear(lv_event_t *e) {
    dtc_request_clear();
    close_overlay(e);
}

bool standing() {
    ChannelValue spd = vehicle::get(CH_SPEED);
    return !(spd.valid && fabsf(spd.value) > 1.0f);
}

void on_read(lv_event_t *) {
    // Auch das Lesen sendet auf dem Bus (nur Variante e90_diag) -> nur im Stand
    if (!standing()) return ui_hint("Lesen nur im Stand möglich");
    dtc_request_read();
}

void on_clear(lv_event_t *) {
    ChannelValue rpm = vehicle::get(CH_RPM);
    if (!standing()) return ui_hint("Löschen nur im Stand möglich");
    if (rpm.valid && rpm.value > 300.0f) return ui_hint("Motor abstellen, Zündung an lassen");
    lv_obj_t *ov = box(lv_layer_top(), 0, 0, 800, 480, lv_color_black());
    lv_obj_set_style_bg_opa(ov, LV_OPA_80, 0);
    lv_obj_add_flag(ov, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *dlg = box(ov, 90, 110, 620, 260, P_BG);
    frame(dlg, P_CRIT);
    lv_obj_t *t = text(dlg, &font_px_s, P_TEXT, "Fehlerspeicher löschen?");
    lv_obj_set_pos(t, 24, 24);
    lv_obj_t *m = text(dlg, &font_px_xs, P_DIM, "Zündung an, Motor aus.\nDie Ursache wird dadurch nicht behoben.");
    lv_obj_set_style_text_line_space(m, 8, 0);
    lv_obj_set_pos(m, 24, 72);
    lv_obj_t *no = button(dlg, 24, 168, 276, 64, "Abbrechen", P_TEXT, &font_px_m);
    lv_obj_add_event_cb(no, close_overlay, LV_EVENT_CLICKED, ov);
    lv_obj_t *yes = button(dlg, 320, 168, 276, 64, "Löschen", P_CRIT, &font_px_m);
    lv_obj_add_event_cb(yes, confirm_clear, LV_EVENT_CLICKED, ov);
}

void rebuild_dtc_list() {
    lv_obj_clean(dtcList);
    int n = dtc_count();
    if (n == 0) {
        text(dtcList, &font_px_xs, P_DIM, dtc_has_data() ? "Keine Fehler gespeichert" : "Noch nicht gelesen - tippe auf \"Lesen\"");
        return;
    }
    for (int i = 0; i < n; ++i) {
        const DtcEntry &e = dtc_get(i);
        lv_color_t c = e.active ? P_CRIT : P_TEXT;
        lv_obj_t *row = box(dtcList, 0, 0, 744, 68, P_BG);
        box(row, 0, 0, 6, 68, c);
        box(row, 0, 66, 744, 2, P_LINE);
        lv_obj_t *code = text(row, &font_px_m, P_TEXT, e.code);
        lv_obj_set_pos(code, 20, 6);
        lv_obj_t *txt = text(row, &font_px_xs, P_DIM, e.text);
        lv_obj_set_pos(txt, 20, 44);
        lv_obj_t *ecu = text(row, &font_px_s, P_TEXT, e.ecu);
        lv_obj_align(ecu, LV_ALIGN_TOP_RIGHT, -12, 8);
        lv_obj_t *st = text(row, &font_px_xs, c, e.active ? "aktiv" : "gespeichert");
        lv_obj_align(st, LV_ALIGN_BOTTOM_RIGHT, -12, -8);
    }
}

// ---- Bus-Diagnose-Seite ----
lv_obj_t *lblDiag, *lblDiag2;

// ---- Warnbalken über der Kopfzeile ----
lv_obj_t *warnBar, *warnLbl;
struct WarnItem {
    Channel ch;
    const char *name;
    const char *fmt;
};
const WarnItem WARN_ITEMS[] = {
    {CH_OIL_PRESSURE, "ÖLDRUCK", "%.1f BAR"}, {CH_OIL_TEMP, "ÖL", "%.0f °C"},
    {CH_COOLANT, "WASSER", "%.0f °C"},        {CH_DIFF_TEMP, "DIFFERENTIAL", "%.0f °C"},
    {CH_GEARBOX_TEMP, "GETRIEBE", "%.0f °C"}, {CH_BATTERY, "BATTERIE", "%.1f V"},
};
const int WARN_N = sizeof(WARN_ITEMS) / sizeof(WARN_ITEMS[0]);
const uint32_t WARN_DELAY_MS = 1500;  // so lange muss ein Wert kritisch sein
const uint32_t WARN_HOLD_MS = 3000;   // so lange bleibt der Balken mindestens stehen
uint32_t warnSince[WARN_N] = {0};
uint32_t warnShownUntil = 0;

bool created = false;

}  // namespace

LV_IMG_DECLARE(splash_logo);

void ui_create() {
    // ---- Startbild wie im Kachel-Design ----
    lv_obj_t *splash = lv_scr_act();
    lv_obj_set_style_bg_color(splash, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(splash, LV_OPA_COVER, 0);
    lv_obj_clear_flag(splash, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *logo = lv_img_create(splash);
    lv_img_set_src(logo, &splash_logo);
    lv_obj_align(logo, LV_ALIGN_CENTER, 0, -10);

    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, P_BG, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ---- Kopfzeile ----
    lv_obj_t *hdr = box(scr, 0, 0, 800, 56, P_BG);
    lv_obj_add_flag(hdr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(hdr, on_header_click, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *name = text(hdr, &font_px_s, P_TEXT, VEHICLE_NAME);
    lv_obj_set_pos(name, 20, 14);
    for (int x = 20; x < 780; x += 6) box(hdr, x, 52, 4, 2, P_LINE);  // Punktlinie
    if (DEMO_MODE) {
        lv_obj_t *d = text(hdr, &font_px_xs, P_CRIT, "Demo");
        lv_obj_align_to(d, name, LV_ALIGN_OUT_RIGHT_BOTTOM, 12, 0);
    }
    for (int k = 0; k < PAGE_COUNT; ++k) pageDots[k] = box(hdr, 400 - (PAGE_COUNT - 1) * 11 - 5 + k * 22, 22, 10, 10, P_LINE);
    canText = text(hdr, &font_px_s, P_TEXT, "CAN");
    lv_obj_align(canText, LV_ALIGN_TOP_RIGHT, -20, 17);
    canDot = box(hdr, 0, 0, 12, 12, P_STALE);
    lv_obj_align_to(canDot, canText, LV_ALIGN_OUT_LEFT_MID, -10, 0);
    lblStatus = text(hdr, &font_px_xs, P_DIM, "warte");
    lv_obj_align_to(lblStatus, canDot, LV_ALIGN_OUT_LEFT_MID, -14, 0);

    // ---- Seiten 1 und 2: je 6 Werte mit Verlauf ----
    for (int p = 0; p < 2; ++p) {
        pages[p] = mk_page(scr);
        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            mk_tile(tiles[p][i], DEFS[p][i], pages[p], X0 + col * (TILE_W + GAP_X), Y0 + row * (TILE_H + GAP_Y));
        }
        box(pages[p], X0 + TILE_W + GAP_X / 2 - 1, Y0, 2, 3 * TILE_H + 2 * GAP_Y, P_LINE);
    }

    // ---- Seite 3: Sensoren – G-Kraft aus Punkten, rechts 4 Werte ----
    pages[2] = mk_page(scr);
    {
        lv_obj_t *gc = box(pages[2], GC_X, GC_Y, GC_W, GC_H, P_BG);
        lv_obj_t *t = text(gc, &font_px_s, P_TEXT, "G-Kraft");
        lv_obj_set_pos(t, 6, 4);
        for (float gr : {0.5f, 1.0f}) {  // Ringe aus einzelnen Punkten
            int r = (int)(GC_R * gr / GC_FULL_G);
            int n = (int)(2 * 3.14159f * r / 12);
            for (int i = 0; i < n; ++i) {
                float a = i * 2 * 3.14159f / n;
                box(gc, GC_CX + (int)(r * cosf(a)) - 2, GC_CY + (int)(r * sinf(a)) - 2, 4, 4, P_LINE);
            }
            lv_obj_t *rl = text(gc, &font_px_xs, P_STALE, gr < 0.75f ? "0.5G" : "1.0G");
            lv_obj_set_pos(rl, GC_CX + 6, GC_CY - r - 18);
        }
        for (int d = -GC_R; d <= GC_R; d += 12) {  // Fadenkreuz aus Punkten
            box(gc, GC_CX + d - 1, GC_CY - 1, 3, 3, P_LINE);
            box(gc, GC_CX - 1, GC_CY + d - 1, 3, 3, P_LINE);
        }
        gDot = box(gc, GC_CX - 10, GC_CY - 10, 20, 20, P_TEXT);
        gMax = text(gc, &font_px_xs, P_DIM, "");
        lv_obj_set_pos(gMax, 6, GC_H - 22);
        box(pages[2], GC_X + GC_W + 9, GC_Y, 2, GC_H, P_LINE);
    }
    sRows[0] = mk_row(pages[2], 10, "Öldruck", "bar");
    sRows[1] = mk_row(pages[2], 111, "Tempo", "km/h");
    sRows[2] = mk_row(pages[2], 212, "Längsbeschl.", "G");
    sRows[3] = mk_row(pages[2], 313, "Querbeschl.", "G");

    // ---- Seite 4: Fehlerspeicher ----
    pages[3] = mk_page(scr);
    {
        lv_obj_t *t = text(pages[3], &font_px_m, P_TEXT, "Fehlerspeicher");
        lv_obj_set_pos(t, 20, 8);
        dtcSummary = text(pages[3], &font_px_xs, P_DIM, "");
        lv_obj_align_to(dtcSummary, t, LV_ALIGN_OUT_RIGHT_BOTTOM, 16, 0);
        dtcList = lv_obj_create(pages[3]);
        lv_obj_remove_style_all(dtcList);
        lv_obj_set_pos(dtcList, 20, 50);
        lv_obj_set_size(dtcList, 760, 280);
        lv_obj_set_flex_flow(dtcList, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(dtcList, 6, 0);
        lv_obj_set_scroll_dir(dtcList, LV_DIR_VER);
        lv_obj_t *bRead = button(pages[3], 20, 342, 240, 64, "Lesen", P_TEXT, &font_px_m);
        lv_obj_add_event_cb(bRead, on_read, LV_EVENT_CLICKED, nullptr);
        lv_obj_t *bClear = button(pages[3], 276, 342, 240, 64, "Löschen", P_CRIT, &font_px_m);
        lv_obj_add_event_cb(bClear, on_clear, LV_EVENT_CLICKED, nullptr);
        dtcStatus = text(pages[3], &font_px_xs, P_DIM, "");
        lv_obj_set_width(dtcStatus, 250);
        lv_label_set_long_mode(dtcStatus, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_line_space(dtcStatus, 6, 0);
        lv_obj_set_pos(dtcStatus, 532, 350);
    }

    // ---- Seite 5: Bus-Diagnose ----
    pages[4] = mk_page(scr);
    {
        lv_obj_t *t = text(pages[4], &font_px_m, P_TEXT, "Bus-Diagnose");
        lv_obj_set_pos(t, 20, 8);
        lblDiag = text(pages[4], &font_px_xs, P_TEXT, "");
        lv_obj_set_style_text_line_space(lblDiag, 5, 0);
        lv_obj_set_pos(lblDiag, 20, 52);
        box(pages[4], 449, 10, 2, 404, P_LINE);
        lblDiag2 = text(pages[4], &font_px_xs, P_TEXT, "");
        lv_obj_set_style_text_line_space(lblDiag2, 2, 0);
        lv_obj_set_pos(lblDiag2, 470, 10);
    }

    // ---- Warnbalken (zuletzt angelegt = liegt zuoberst) ----
    warnBar = box(scr, 0, 0, 800, 56, P_CRIT);
    lv_obj_add_flag(warnBar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(warnBar, on_header_click, LV_EVENT_CLICKED, nullptr);
    warnLbl = text(warnBar, &font_px_s, lv_color_white(), "");
    lv_obj_center(warnLbl);
    lv_obj_add_flag(warnBar, LV_OBJ_FLAG_HIDDEN);

    show_page(0);
    created = true;
    lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_FADE_ON, 400, SPLASH_MS, true);
}

void ui_update() {
    if (!created) return;
    char buf[64];
    const Settings &cfg = settings::get();
    bool run = engine_running();
    uint32_t now = millis();

    // ---- Kopfzeile ----
    vehicle::BusStats s = vehicle::getStats();
    bool demo = DEMO_MODE;
    bool ok = s.busActive && strcmp(s.state, "BUS-OFF") != 0;
    lv_obj_set_style_bg_color(canDot, demo ? P_TEXT : ok ? P_OK : P_CRIT, 0);
    lv_obj_set_style_text_color(canText, ok || demo ? P_TEXT : P_CRIT, 0);
    if (demo) snprintf(buf, sizeof buf, "Demo-Daten");
    else if (ok) snprintf(buf, sizeof buf, "%lu fr/s", (unsigned long)s.framesPerSecond);
    else if (strcmp(s.state, "RUN") == 0) snprintf(buf, sizeof buf, "keine Daten");
    else snprintf(buf, sizeof buf, "%s", s.state);
    set_text(lblStatus, buf);
    lv_obj_set_style_text_color(lblStatus, ok || demo ? P_DIM : P_CRIT, 0);
    lv_obj_align_to(lblStatus, canDot, LV_ALIGN_OUT_LEFT_MID, -14, 0);

    // ---- Seiten 1 und 2: Werte, Verlauf läuft auch auf der versteckten Seite weiter ----
    bool sample = now - lastSample >= SAMPLE_MS;
    if (sample) lastSample = now;
    for (int p = 0; p < 2; ++p) {
        for (int i = 0; i < 6; ++i) {
            PxTile &t = tiles[p][i];
            ChannelValue c = vehicle::get(t.ch);
            if (sample) {
                t.hist[t.head] = c.valid ? c.value : NAN;
                t.head = (t.head + 1) % N_BARS;
            }
            if (p != currentPage) continue;
            Warn w = c.valid ? warn_level(t.ch, c.value, run, cfg) : Warn::Ok;
            if (!c.valid) snprintf(buf, sizeof buf, "--");
            else if (t.ch == CH_GEAR && c.value < 0.5f) snprintf(buf, sizeof buf, "N");
            else snprintf(buf, sizeof buf, t.fmt, c.value);
            lv_label_set_text(t.value, buf);
            lv_color_t col = warn_color(c.valid, w);
            lv_obj_set_style_text_color(t.value, col, 0);
            lv_obj_set_style_text_color(t.unit, col, 0);
            lv_obj_align_to(t.unit, t.value, LV_ALIGN_OUT_RIGHT_BOTTOM, 10, -4);
            if (sample) draw_bars(t, w);
        }
    }

    // ---- Seite 3: Sensoren ----
    if (currentPage == 2) {
        ChannelValue gl = vehicle::get(CH_IMU_LAT), gg = vehicle::get(CH_IMU_LONG);
        if (!gl.valid) gl = vehicle::get(CH_LAT_ACC);
        if (!gg.valid) gg = vehicle::get(CH_LONG_ACC);
        if (gl.valid && gg.valid) {
            float gx = gl.value / 9.81f, gy = gg.value / 9.81f;
            if (fabsf(gx) > gMaxLat) gMaxLat = fabsf(gx);
            if (fabsf(gy) > gMaxLong) gMaxLong = fabsf(gy);
            float px = gx / GC_FULL_G, py = gy / GC_FULL_G;
            float len = sqrtf(px * px + py * py);
            if (len > 1) {
                px /= len;
                py /= len;
            }
            // auf 4-px-Raster setzen, damit der Punkt wie auf einem LCD springt
            int x = ((GC_CX + (int)(px * GC_R) - 10) / 4) * 4, y = ((GC_CY + (int)(py * GC_R) - 10) / 4) * 4;
            lv_obj_set_pos(gDot, x, y);
            lv_obj_set_style_bg_color(gDot, P_TEXT, 0);
        } else {
            lv_obj_set_pos(gDot, GC_CX - 10, GC_CY - 10);
            lv_obj_set_style_bg_color(gDot, P_STALE, 0);
        }
        snprintf(buf, sizeof buf, "max quer %.2f   längs %.2f", gMaxLat, gMaxLong);
        set_text(gMax, buf);

        ChannelValue op = vehicle::get(CH_OIL_PRESSURE);
        Warn w = op.valid ? warn_level(CH_OIL_PRESSURE, op.value, run, cfg) : Warn::Ok;
        snprintf(buf, sizeof buf, op.valid ? "%.1f" : "--", op.value);
        set_row(sRows[0], buf, warn_color(op.valid, w));

        SensorStatus ss = sensors_status();
        int mode = ss.gps ? 1 : 0;
        if (mode != sensMode) {
            sensMode = mode;
            set_text(sRows[1].title, mode ? "GPS-Tempo" : "Tempo");
            set_text(sRows[3].title, mode ? "Satelliten" : "Querbeschl.");
        }
        ChannelValue gs = vehicle::get(mode ? CH_GPS_SPEED : CH_SPEED);
        snprintf(buf, sizeof buf, gs.valid ? "%.0f" : "--", gs.value);
        set_row(sRows[1], buf, warn_color(gs.valid, Warn::Ok));

        snprintf(buf, sizeof buf, gg.valid ? "%+.2f" : "--", gg.value / 9.81f);
        set_row(sRows[2], buf, warn_color(gg.valid, Warn::Ok));

        if (mode) {
            ChannelValue sat = vehicle::get(CH_GPS_SATS);
            snprintf(buf, sizeof buf, sat.valid ? "%.0f" : "--", sat.value);
            set_text(sRows[3].unit, sat.valid ? (ss.gpsFix ? "Fix" : "kein Fix") : "");
            set_row(sRows[3], buf, sat.valid && !ss.gpsFix ? P_COLD : warn_color(sat.valid, Warn::Ok));
        } else {
            snprintf(buf, sizeof buf, gl.valid ? "%.2f" : "--", fabsf(gl.value) / 9.81f);
            set_text(sRows[3].unit, "G");
            set_row(sRows[3], buf, warn_color(gl.valid, Warn::Ok));
        }
    }

    // ---- Seite 4: Fehlerspeicher ----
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
    set_text(dtcSummary, buf);
    bool hint = dtcUiMsg && (int32_t)(dtcUiMsgUntil - now) > 0;
    DtcState ds = dtc_state();
    set_text(dtcStatus, hint ? dtcUiMsg : dtc_message());
    lv_obj_set_style_text_color(dtcStatus, hint || ds == DtcState::Error || ds == DtcState::Unavailable ? P_CRIT : P_DIM, 0);

    // ---- Warnbalken ----
    {
        char line[120];
        int len = 0, shown = 0, more = 0;
        line[0] = 0;
        for (int i = 0; i < WARN_N; ++i) {
            ChannelValue c = vehicle::get(WARN_ITEMS[i].ch);
            bool crit = c.valid && warn_level(WARN_ITEMS[i].ch, c.value, run, cfg) == Warn::Crit;
            if (!crit) {
                warnSince[i] = 0;
                continue;
            }
            if (warnSince[i] == 0) warnSince[i] = now ? now : 1;
            if (now - warnSince[i] < WARN_DELAY_MS) continue;
            if (shown >= 2) {
                ++more;
                continue;
            }
            char val[24];
            snprintf(val, sizeof val, WARN_ITEMS[i].fmt, c.value);
            len += snprintf(line + len, sizeof(line) - len, "%s%s %s", shown ? "   " : "", WARN_ITEMS[i].name, val);
            ++shown;
        }
        if (more) snprintf(line + len, sizeof(line) - len, "   +%d", more);
        if (shown) {
            warnShownUntil = now + WARN_HOLD_MS;
            set_text(warnLbl, line);
            lv_obj_center(warnLbl);
            lv_obj_set_style_bg_color(warnBar, (now / 400) % 2 ? P_CRIT : P_CRIT_DARK, 0);
            lv_obj_clear_flag(warnBar, LV_OBJ_FLAG_HIDDEN);
        } else if ((int32_t)(warnShownUntil - now) <= 0) {
            lv_obj_add_flag(warnBar, LV_OBJ_FLAG_HIDDEN);
        }
    }

    // ---- Seite 5: Bus-Diagnose ----
    if (currentPage == 4) {
        static const char *names[] = {"Drehzahl",  "Tempo",     "Kühlmittel", "Öl",         "Gaspedal",
                                      "Moment",    "Batterie",  "Quer CAN",   "Längs CAN",  "Gang",
                                      "Luftdruck", "Öldruck",   "Diff-Öl",    "Diff-Druck", "Getriebeöl",
                                      "Quer IMU",  "Längs IMU", "GPS-Tempo",  "Satelliten", "Pedal roh"};
        static_assert(sizeof(names) / sizeof(names[0]) == CH_COUNT, "names: ein Eintrag pro Kanal");
        static const uint8_t decimals[] = {0, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 1, 0, 1, 0, 2, 2, 0, 0, 0};
        static_assert(sizeof(decimals) == CH_COUNT, "decimals: ein Eintrag pro Kanal");
        SensorStatus ss = sensors_status();
        LogStatus ls = sd_log_status();
        static char t1[900];
        int n = 0;
        ChannelValue r = vehicle::get(CH_RPM), v = vehicle::get(CH_SPEED);
        if (r.valid && v.valid && v.value > 5) n += snprintf(t1 + n, sizeof t1 - n, "1/min pro km/h: %.1f\n", r.value / v.value);
        n += snprintf(t1 + n, sizeof t1 - n,
                      "CAN-Bus\n  Zustand: %s\n  Frames: %lu\n  Rate: %lu fr/s\n  RX-Fehler: %lu  verpasst: %lu\n"
                      "  %s, %d kbit/s\n\nSensoren (I2C)\n  ADS1115: %s\n  IMU: %s\n  GPS: %s\n  I2C-Fehler: %lu\n  Adressen: %s\n\n",
                      s.state, (unsigned long)s.framesTotal, (unsigned long)s.framesPerSecond, (unsigned long)s.rxErrors,
                      (unsigned long)s.rxMissed, CAN_LISTEN_ONLY ? "Listen-only" : "Normal", CAN_BITRATE_KBPS,
                      ss.ads ? "OK" : "nicht gefunden", ss.imu ? "OK" : "nicht gefunden",
                      ss.gps ? (ss.gpsFix ? "OK, Fix" : "OK, kein Fix") : "nicht gefunden", (unsigned long)ss.i2cErrors, ss.i2cFound);
        n += snprintf(t1 + n, sizeof t1 - n, "Logging: %s", !ls.cardOk ? "keine SD-Karte" : ls.recording ? ls.file : "pausiert");
        if (ls.recording) n += snprintf(t1 + n, sizeof t1 - n, " (%lu Zeilen)", (unsigned long)ls.lines);
        if (WIFI_ENABLED) snprintf(t1 + n, sizeof t1 - n, "\nWLAN: %s, %d Gerät(e)", WIFI_SSID, web_clients());
        else snprintf(t1 + n, sizeof t1 - n, "\nWLAN: aus");
        set_text(lblDiag, t1);

        static char t2[900];
        n = 0;
        for (int i = 0; i < CH_COUNT; ++i) {
            ChannelValue c = vehicle::get((Channel)i);
            // Name auf 12 Zeichen auffüllen (Umlaute sind 2 Bytes, aber 1 Zeichen breit)
            int chars = 0;
            for (const char *q = names[i]; *q; ++q) chars += ((*q & 0xC0) != 0x80);
            n += snprintf(t2 + n, sizeof t2 - n, "%s%*s", names[i], 13 - chars, "");
            if (c.valid) n += snprintf(t2 + n, sizeof t2 - n, "%.*f\n", decimals[i], c.value);
            else n += snprintf(t2 + n, sizeof t2 - n, "--\n");
        }
        set_text(lblDiag2, t2);
    }
}

#endif  // UI_STYLE == 1

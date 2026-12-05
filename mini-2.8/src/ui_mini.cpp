// Pixel-GUI für das 2,8"-Display (320 × 240, quer) – gleicher Stil wie das Pixel-Design
// des grossen Displays: oranges Punktmatrix-LCD, Verlauf hinter jedem Wert.
// Drei Seiten: Hauptwerte, Fahrdaten, G-Kraft. Tipp auf den Bildschirm = nächste Seite.
// Alle Werte sind simuliert (Demo) – hier ist kein CAN-Bus angeschlossen.

#include "ui_mini.h"

#include <lvgl.h>
#include <math.h>

#include <initializer_list>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(font_px_xs);  // 10 × 14 px, Titel, Einheiten
LV_FONT_DECLARE(font_px_t);   // 12 × 14 px fett, Kopfzeile
LV_FONT_DECLARE(font_px_v);   // 29 × 34 px fett, Werte

namespace {

const lv_color_t P_BG = lv_color_hex(0x050403);
// Orange etwas dunkler als beim grossen Display (Wunsch nach Test am echten 2,8"-Panel)
const lv_color_t P_TEXT = lv_color_hex(0xE07410);
const lv_color_t P_DIM = lv_color_hex(0x8F4E1A);
const lv_color_t P_HIST = lv_color_hex(0x3A1F08);
const lv_color_t P_HIST_NOW = lv_color_hex(0x5E320C);
const lv_color_t P_LINE = lv_color_hex(0x2A2016);
const lv_color_t P_CRIT = lv_color_hex(0xE2231A);
const lv_color_t P_CRIT_DARK = lv_color_hex(0x8A1410);
const lv_color_t P_CRIT_HIST = lv_color_hex(0x4A0D0A);
const lv_color_t P_COLD = lv_color_hex(0x4FB2F0);

// ---- Demo-Werte ----
enum Ch { OIL_T, OIL_P, WATER, DIFF_T, DIFF_P, GBX_T, RPM, SPEED, GEAR, PEDAL, TORQUE, BATT, LAT_G, LONG_G };

float demo(Ch c, float t) {
    float rpm = 3100 + 1900 * sinf(t * 0.55f) + 500 * sinf(t * 1.9f);
    switch (c) {
        case OIL_T: return fminf(50 + t * 1.2f, 104 + 2 * sinf(t * 0.1f));  // wärmt auf: anfangs blau
        case OIL_P: return 1.6f + rpm / 1600.0f;
        case WATER: return 91 + 1.5f * sinf(t * 0.1f);
        case DIFF_T: return 74 + 6 * sinf(t * 0.07f);
        case DIFF_P: return 1.4f + 0.3f * sinf(t * 0.4f);
        case GBX_T: return 104 + 20 * sinf(t * 0.08f);  // überschreitet kurz 120 °C -> Warnung zeigen
        case RPM: return rpm;
        case SPEED: return 112 + 25 * sinf(t * 0.2f);
        case GEAR: return 3 + (int)(2.99f * (0.5f + 0.5f * sinf(t * 0.2f)));
        case PEDAL: return fmaxf(0, 45 + 50 * sinf(t * 0.55f));
        case TORQUE: return 180 + 110 * sinf(t * 0.55f);
        case BATT: return 14.1f + 0.15f * sinf(t * 0.3f);
        case LAT_G: return 0.7f * sinf(t * 0.4f);
        case LONG_G: return 0.4f * cosf(t * 0.6f);
    }
    return 0;
}

enum class Warn { Ok, Cold, Crit };
Warn warn(Ch c, float v) {
    switch (c) {
        case OIL_T: return v >= 130 ? Warn::Crit : v < 70 ? Warn::Cold : Warn::Ok;
        case OIL_P: return v < 1.0f ? Warn::Crit : Warn::Ok;
        case WATER: return v >= 112 ? Warn::Crit : Warn::Ok;
        case DIFF_T:
        case GBX_T: return v >= 120 ? Warn::Crit : Warn::Ok;
        case RPM: return v >= 6500 ? Warn::Crit : Warn::Ok;
        default: return Warn::Ok;
    }
}

// ---- Bausteine ----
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

lv_obj_t *text(lv_obj_t *p, const lv_font_t *f, lv_color_t c, const char *t) {
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_label_set_text(l, t);
    return l;
}

// ---- Seiten ----
const int PAGES = 3, HDR = 24;
lv_obj_t *pages[PAGES], *dots[PAGES], *warnBar, *warnLbl;
int page = 0;

void show(int i) {
    page = i;
    for (int k = 0; k < PAGES; ++k) {
        if (k == i) lv_obj_clear_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(dots[k], k == i ? P_TEXT : P_LINE, 0);
    }
}
void on_tap(lv_event_t *) { show((page + 1) % PAGES); }

// ---- Kacheln mit Verlauf: 2 Spalten × 3 Zeilen, je 154 × 70 px ----
const int TW = 154, TH = 70, NB = 15, BW = 8, BG = 2, STEP = 2;
struct Tile {
    Ch ch;
    const char *fmt;
    float vmin, vmax;
    lv_obj_t *value, *unit, *bars[NB];
    bool unitBesideValue;
    float hist[NB];
    int head;
};
struct Def {
    Ch ch;
    const char *title, *unit, *fmt;
    float vmin, vmax;
};
const Def DEFS[2][6] = {
    {{OIL_T, "ÖLTEMPERATUR", "°C", "%.0f", 40, 140},
     {OIL_P, "ÖLDRUCK", "BAR", "%.1f", 0, 8},
     {WATER, "WASSER", "°C", "%.0f", 40, 120},
     {DIFF_T, "DIFF-ÖL", "°C", "%.0f", 20, 140},
     {DIFF_P, "DIFF-DRUCK", "BAR", "%.1f", 0, 5},
     {GBX_T, "GETRIEBEÖL", "°C", "%.0f", 20, 140}},
    {{RPM, "DREHZAHL", "", "%.0f", 0, 7500},
     {SPEED, "TEMPO", "KM/H", "%.0f", 0, 250},
     {GEAR, "GANG", "", "%.0f", 0, 6},
     {PEDAL, "GASPEDAL", "%", "%.0f", 0, 100},
     {TORQUE, "MOMENT", "NM", "%.0f", 0, 320},
     {BATT, "BATTERIE", "V", "%.1f", 11, 15}},
};
Tile tiles[2][6];

void mk_tile(Tile &t, const Def &d, lv_obj_t *pg, int x, int y) {
    t.ch = d.ch;
    t.fmt = d.fmt;
    t.vmin = d.vmin;
    t.vmax = d.vmax;
    t.head = 0;
    lv_obj_t *b = box(pg, x, y, TW, TH, P_BG);
    for (int i = 0; i < NB; ++i) {
        t.hist[i] = NAN;
        t.bars[i] = box(b, 2 + i * (BW + BG), TH - 1, BW, 0, P_HIST);
    }
    box(b, 0, TH - 1, TW, 1, P_LINE);
    lv_obj_t *ti = text(b, &font_px_xs, P_TEXT, d.title);
    lv_obj_set_pos(ti, 3, 3);
    t.value = text(b, &font_px_v, P_TEXT, "--");
    lv_obj_set_pos(t.value, 3, 26);
    t.unit = text(b, &font_px_xs, P_TEXT, d.unit);
    // Einheit oben rechts, wenn sie neben den Titel passt – sonst rechts neben dem Wert
    auto chars = [](const char *s) { int n = 0; for (; *s; ++s) n += ((*s & 0xC0) != 0x80); return n; };
    t.unitBesideValue = (chars(d.title) + chars(d.unit)) * 12 + 10 > TW - 6;
    if (!t.unitBesideValue) lv_obj_align(t.unit, LV_ALIGN_TOP_RIGHT, -3, 3);
}

void draw_bars(Tile &t, Warn w) {
    const int maxH = TH - 24;
    for (int i = 0; i < NB; ++i) {
        float v = t.hist[(t.head + i) % NB];
        int h = 0;
        if (!isnan(v)) {
            float f = (v - t.vmin) / (t.vmax - t.vmin);
            f = f < 0 ? 0 : f > 1 ? 1 : f;
            h = ((int)(f * maxH) / STEP) * STEP;
        }
        lv_obj_set_height(t.bars[i], h);
        lv_obj_set_y(t.bars[i], TH - 1 - h);
        lv_obj_set_style_bg_color(t.bars[i], w == Warn::Crit ? P_CRIT_HIST : i == NB - 1 ? P_HIST_NOW : P_HIST, 0);
    }
}

lv_color_t wcol(Warn w) { return w == Warn::Crit ? P_CRIT : w == Warn::Cold ? P_COLD : P_TEXT; }

// ---- G-Kraft ----
const int GCX = 92, GCY = 112, GR = 80;
const float GFULL = 1.2f;
lv_obj_t *gDot, *gLat, *gLong, *gLongTitle;

uint32_t lastSample = 0;

}  // namespace

void ui_mini_create() {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, P_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr, on_tap, LV_EVENT_CLICKED, nullptr);

    // Kopfzeile
    lv_obj_t *name = text(scr, &font_px_t, P_TEXT, "BMW E90 330I");
    lv_obj_set_pos(name, 6, 5);
    for (int k = 0; k < PAGES; ++k) dots[k] = box(scr, 196 + k * 12, 9, 6, 6, P_LINE);
    lv_obj_t *demoLbl = text(scr, &font_px_xs, P_DIM, "DEMO");
    lv_obj_align(demoLbl, LV_ALIGN_TOP_RIGHT, -6, 5);
    for (int x = 4; x < 316; x += 4) box(scr, x, HDR - 2, 2, 1, P_LINE);

    // Seiten 1 und 2
    for (int p = 0; p < 2; ++p) {
        pages[p] = box(scr, 0, HDR, 320, 240 - HDR, P_BG);
        for (int i = 0; i < 6; ++i)
            mk_tile(tiles[p][i], DEFS[p][i], pages[p], 4 + (i % 2) * (TW + 4), 1 + (i / 2) * (TH + 2));
        box(pages[p], 4 + TW + 1, 1, 1, 3 * TH + 4, P_LINE);
    }

    // Seite 3: G-Kraft
    pages[2] = box(scr, 0, HDR, 320, 240 - HDR, P_BG);
    {
        lv_obj_t *pg = pages[2];
        for (float g : {0.5f, 1.0f}) {
            int r = (int)(GR * g / GFULL), n = (int)(2 * 3.14159f * r / 8);
            for (int i = 0; i < n; ++i) {
                float a = i * 2 * 3.14159f / n;
                box(pg, GCX + (int)(r * cosf(a)) - 1, GCY + (int)(r * sinf(a)) - 1, 2, 2, P_LINE);
            }
        }
        for (int d = -GR; d <= GR; d += 8) {
            box(pg, GCX + d, GCY, 2, 2, P_LINE);
            box(pg, GCX, GCY + d, 2, 2, P_LINE);
        }
        lv_obj_t *t = text(pg, &font_px_xs, P_TEXT, "G-KRAFT");
        lv_obj_set_pos(t, 4, 2);
        gDot = box(pg, GCX - 6, GCY - 6, 12, 12, P_TEXT);
        box(pg, 182, 4, 1, 208, P_LINE);
        lv_obj_t *l1 = text(pg, &font_px_xs, P_TEXT, "QUER G");
        lv_obj_set_pos(l1, 190, 24);
        gLat = text(pg, &font_px_v, P_TEXT, "--");
        lv_obj_set_pos(gLat, 190, 44);
        gLongTitle = text(pg, &font_px_xs, P_TEXT, "BESCHL. G");
        lv_obj_set_pos(gLongTitle, 190, 124);
        gLong = text(pg, &font_px_v, P_TEXT, "--");
        lv_obj_set_pos(gLong, 190, 144);
    }

    // Warnbalken über der Kopfzeile
    warnBar = box(scr, 0, 0, 320, HDR - 2, P_CRIT);
    warnLbl = text(warnBar, &font_px_t, lv_color_white(), "");
    lv_obj_center(warnLbl);
    lv_obj_add_flag(warnBar, LV_OBJ_FLAG_HIDDEN);

    show(0);
}

void ui_mini_update(uint32_t now) {
    float t = now / 1000.0f;
    char buf[32];
    bool sample = now - lastSample >= 500;
    if (sample) lastSample = now;

    for (int p = 0; p < 2; ++p) {
        for (int i = 0; i < 6; ++i) {
            Tile &tl = tiles[p][i];
            float v = demo(tl.ch, t);
            if (sample) {
                tl.hist[tl.head] = v;
                tl.head = (tl.head + 1) % NB;
            }
            if (p != page) continue;
            Warn w = warn(tl.ch, v);
            snprintf(buf, sizeof buf, tl.fmt, v);
            lv_label_set_text(tl.value, buf);
            lv_obj_set_style_text_color(tl.value, wcol(w), 0);
            lv_obj_set_style_text_color(tl.unit, wcol(w), 0);
            if (tl.unitBesideValue) lv_obj_align_to(tl.unit, tl.value, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, -3);
            if (sample) draw_bars(tl, w);
        }
    }

    if (page == 2) {
        float gx = demo(LAT_G, t), gy = demo(LONG_G, t);
        float px = gx / GFULL, py = gy / GFULL, len = sqrtf(px * px + py * py);
        if (len > 1) {
            px /= len;
            py /= len;
        }
        lv_obj_set_pos(gDot, ((GCX + (int)(px * GR) - 6) / 2) * 2, ((GCY + (int)(py * GR) - 6) / 2) * 2);
        snprintf(buf, sizeof buf, "%.1f", fabsf(gx));
        lv_label_set_text(gLat, buf);
        snprintf(buf, sizeof buf, "%.1f", fabsf(gy));
        lv_label_set_text(gLong, buf);
        lv_label_set_text(gLongTitle, gy < 0 ? "BREMSEN G" : "BESCHL. G");
    }

    // Warnbalken: Getriebeöl wird in der Demo regelmässig zu heiss
    float gb = demo(GBX_T, t), op = demo(OIL_P, t);
    if (warn(GBX_T, gb) == Warn::Crit || warn(OIL_P, op) == Warn::Crit) {
        if (warn(GBX_T, gb) == Warn::Crit) snprintf(buf, sizeof buf, "GETRIEBE %.0f °C", gb);
        else snprintf(buf, sizeof buf, "ÖLDRUCK %.1f BAR", op);
        lv_label_set_text(warnLbl, buf);
        lv_obj_center(warnLbl);
        lv_obj_set_style_bg_color(warnBar, (now / 400) % 2 ? P_CRIT : P_CRIT_DARK, 0);
        lv_obj_clear_flag(warnBar, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(warnBar, LV_OBJ_FLAG_HIDDEN);
    }
}

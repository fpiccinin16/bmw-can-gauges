// Runde Oberfläche (480 × 480) – Mischung aus Rundinstrument und Punktmatrix-Look.
//
//   Aussen: Bogen-Skala aus 55 quadratischen Punkten (135° … 405°, unten offen).
//           Gefüllt = aktueller Wert, rote Punkte = Warnbereich, blau = noch kalt.
//           Beim Ladedruck füllt die Skala ab 0 bar (Unterdruck nach links), dazu ein heller
//           Punkt für den Spitzenwert der letzten 10 s.
//   Mitte:  Hauptwert gross, darunter Name und Einheit.
//   Oben/unten: die beiden anderen Werte klein.
//   Seiten: eine pro Kanal (Ladedruck, Öl, Kühlmittel, Öldruck, …), jeweils mit zwei passenden
//           kleinen Werten. Nur Seiten mit bekannter Quelle werden gezeigt. Wischen/Tippen = weiter.

#include "ui_rund.h"

#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(font_r_xs);  // 14 px, Skala, Status
LV_FONT_DECLARE(font_r_s);   // 20 px fett, Namen, Einheiten
LV_FONT_DECLARE(font_r_m);   // 41 px fett, kleine Werte
LV_FONT_DECLARE(font_r_xl);  // 75 px fett, Hauptwert

namespace {

constexpr int W = 480, CX = 240, CY = 240;
constexpr int N_DOTS = 55;             // alle 5°
constexpr float A0 = 135.0f, A1 = 405.0f;
constexpr int R_RING = 208, DOT = 13;

const lv_color_t C_BG = lv_color_hex(0x000000);
const lv_color_t C_TEXT = lv_color_hex(0xE07410);   // gleiches Orange wie das 2,8"-Mini
const lv_color_t C_DIM = lv_color_hex(0x8F4E1A);
const lv_color_t C_OFF = lv_color_hex(0x2C1A08);    // Punkt aus
const lv_color_t C_OFF_RED = lv_color_hex(0x4A0F0B);
const lv_color_t C_OFF_BLUE = lv_color_hex(0x0E2238);
const lv_color_t C_CRIT = lv_color_hex(0xE2231A);
const lv_color_t C_CRIT_DARK = lv_color_hex(0x7A120E);
const lv_color_t C_COLD = lv_color_hex(0x4FB2F0);
const lv_color_t C_PEAK = lv_color_hex(0xFFD9A8);

struct KanalInfo {
    const char *name_gross;   // Mitte
    const char *name_klein;   // oben/unten
    const char *einheit;
    float min, max;           // Skala
    float null;               // ab hier füllt die Skala
    float kalt;               // darunter blau (NAN = nie)
    float warn;               // ab hier rot (NAN = nie)
    int dez_gross, dez_klein;
    bool grad;                // ° statt Einheit hinter dem kleinen Wert
};

// Skalen und Warnschwellen (Anzeige-Einstellungen, keine Signaldaten):
// Öl wie beim E90 (130 °C), Kühlmittel 115 °C (der N55 läuft mit Kennfeldthermostat im Teillastbetrieb
// bis ca. 108 °C), Ladedruck 1,5 bar (Serie N55 max. knapp 1 bar), Drehzahl ab 6500, Ansaugluft ab 60 °C,
// Aussentemperatur unter 3 °C blau (Glätte), Getriebeöl ab 120 °C rot / unter 50 °C blau. Übrige ohne Warnung.
const KanalInfo INFO[N_KANAL] = {
    {"LADEDRUCK", "LADEDRUCK", "BAR", -0.8f, 1.6f, 0.0f, NAN, 1.5f, 2, 2, false},
    {"ÖLTEMPERATUR", "ÖL", "°C", 40.0f, 150.0f, 40.0f, 70.0f, 130.0f, 0, 0, true},
    {"KÜHLMITTEL", "KÜHLMITTEL", "°C", 40.0f, 130.0f, 40.0f, 60.0f, 115.0f, 0, 0, true},
    {"ÖLDRUCK", "ÖLDRUCK", "BAR", 0.0f, 6.0f, 0.0f, NAN, NAN, 1, 1, false},
    {"ANSAUGLUFT", "ANSAUGLUFT", "°C", -20.0f, 80.0f, -20.0f, NAN, 60.0f, 0, 0, true},
    {"AUSSEN", "AUSSEN", "°C", -20.0f, 45.0f, -20.0f, 3.0f, NAN, 0, 0, true},
    {"DREHZAHL", "DREHZAHL", "U/MIN", 0.0f, 7000.0f, 0.0f, NAN, 6500.0f, 0, 0, false},
    {"GASPEDAL", "GASPEDAL", "%", 0.0f, 100.0f, 0.0f, NAN, NAN, 0, 0, false},
    {"RAILDRUCK", "RAILDRUCK", "BAR", 0.0f, 250.0f, 0.0f, NAN, NAN, 0, 0, false},
    {"AFR", "AFR", "", 9.0f, 20.0f, 9.0f, NAN, NAN, 1, 1, false},   // Lambda * 14,7
    {"BORDSPANNUNG", "SPANNUNG", "V", 10.0f, 16.0f, 10.0f, NAN, 15.5f, 1, 1, false},
    {"TEMPO", "TEMPO", "KM/H", 0.0f, 260.0f, 0.0f, NAN, NAN, 0, 0, false},
    {"GETRIEBEÖL", "GETRIEBE", "°C", 20.0f, 140.0f, 20.0f, 50.0f, 120.0f, 0, 0, true},
    {"VTG KUPPLUNG", "VTG", "%", 0.0f, 100.0f, 0.0f, NAN, NAN, 0, 0, false},
    {"GANG", "GANG", "", 0.0f, 8.0f, 0.0f, NAN, NAN, 0, 0, false},
    {"LUFTMASSE", "LUFTMASSE", "KG/H", 0.0f, 600.0f, 0.0f, NAN, NAN, 0, 0, false},
    {"DROSSELKLAPPE", "DROSSELKL.", "%", 0.0f, 100.0f, 0.0f, NAN, NAN, 0, 0, false},
};

// Seite -> {Haupt, oben, unten}. Reihenfolge = Reihenfolge beim Wischen.
const uint8_t SEITEN[][3] = {
    {K_LADE, K_OEL, K_KUEHL},          {K_OEL, K_OELDRUCK, K_KUEHL},     {K_KUEHL, K_OEL, K_AUSSEN},
    {K_OELDRUCK, K_OEL, K_DREHZ},      {K_ANSAUG, K_LUFTMASSE, K_LADE},     {K_AUSSEN, K_ANSAUG, K_BATT},
    {K_DREHZ, K_GANG, K_GASPEDAL},     {K_GASPEDAL, K_DREHZ, K_LADE},    {K_RAIL, K_LAMBDA, K_LADE},
    {K_LAMBDA, K_RAIL, K_GASPEDAL},    {K_BATT, K_AUSSEN, K_TEMPO},      {K_TEMPO, K_GANG, K_DREHZ},       {K_GETRIEBE, K_OEL, K_VTG},
    {K_VTG, K_GANG, K_GETRIEBE},       {K_GANG, K_TEMPO, K_DREHZ},       {K_LUFTMASSE, K_LADE, K_ANSAUG},
    {K_DROSSEL, K_LADE, K_DREHZ},
};
constexpr int N_SEITEN_MAX = sizeof(SEITEN) / sizeof(SEITEN[0]);
#ifndef UI_ROH_SEITE
#define UI_ROH_SEITE 0
#endif
#ifndef UI_FEHLER_SEITE
#define UI_FEHLER_SEITE 0
#endif
// Sichtbare Seiten (Index in SEITEN), dahinter optional eine Seite mit Rohwerten (zum Kalibrieren) und
// eine Fehlerspeicher-Seite (Tippen = Abfrage starten)
uint8_t sicht[N_SEITEN_MAX];
int N_SEITEN = 0, N_ALLE = 0;
constexpr int N_PUNKTE_MAX = N_SEITEN_MAX + 2;
bool ist_roh_seite(int s) { return UI_ROH_SEITE && s == N_SEITEN; }
bool ist_fehler_seite(int s) { return UI_FEHLER_SEITE && s == N_SEITEN + UI_ROH_SEITE; }

enum class Zustand { Ok, Kalt, Warn };

lv_obj_t *dots[N_DOTS];
lv_obj_t *lbl_min, *lbl_max, *lbl_status;
lv_obj_t *lbl_top_name, *lbl_top_val, *lbl_main, *lbl_main_name, *lbl_bot_val, *lbl_bot_name;
lv_obj_t *page_dots[N_PUNKTE_MAX] = {};
lv_obj_t *lbl_roh = nullptr;
lv_obj_t *lbl_fehler = nullptr;
lv_obj_t *btn_lesen = nullptr;   // Taste «LESEN» auf der Fehlerspeicher-Seite
volatile bool fehler_tippen = false;
int seite = 0;
bool angelegt = false;

float spitze = -99, spitze_zeit = 0;

lv_obj_t *label(lv_obj_t *p, const lv_font_t *f, lv_color_t c) {
    lv_obj_t *l = lv_label_create(p);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(l, 420);
    lv_label_set_text(l, "");
    return l;
}

lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h, lv_color_t c) {
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, c, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

void center_at(lv_obj_t *l, int y) { lv_obj_set_pos(l, CX - 210, y); }

Zustand zustand(int k, float v) {
    const KanalInfo &i = INFO[k];
    if (!isnan(i.warn) && v >= i.warn) return Zustand::Warn;
    if (!isnan(i.kalt) && v < i.kalt) return Zustand::Kalt;
    return Zustand::Ok;
}

int dot_index(int k, float v) {
    const KanalInfo &i = INFO[k];
    float f = (v - i.min) / (i.max - i.min);
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    return (int)lroundf(f * (N_DOTS - 1));
}

void text_wert(char *buf, size_t n, int k, float v, bool ok, bool gross) {
    if (!ok) {
        snprintf(buf, n, "--");
        return;
    }
    if (k == K_GANG) {   // R / N / Zahl
        snprintf(buf, n, "%s", v < -1.5f ? "P" : v < -0.5f ? "R" : v < 0.5f ? "N" : "");
        if (v >= 0.5f) snprintf(buf, n, "%d", (int)lroundf(v));
        return;
    }
    const KanalInfo &i = INFO[k];
    int d = gross ? i.dez_gross : i.dez_klein;
    if (!gross && i.grad)
        snprintf(buf, n, "%.*f°", d, v);
    else
        snprintf(buf, n, "%.*f", d, v);
}

void on_gesture(lv_event_t *) {
    lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_get_act());
    if (d == LV_DIR_LEFT || d == LV_DIR_TOP) ui_rund_seite(+1);
    if (d == LV_DIR_RIGHT || d == LV_DIR_BOTTOM) ui_rund_seite(-1);
}

void on_click(lv_event_t *) {
    ui_rund_seite(+1);   // Tippen blättert überall weiter; gelesen wird nur mit der Taste «LESEN»
}

uint32_t druck_start = 0;
bool druck_ausgeloest = false;
volatile bool langdruck = false;
void on_press(lv_event_t *e) {
    lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED) {
        druck_start = lv_tick_get();
        druck_ausgeloest = false;
    } else if (c == LV_EVENT_PRESSING) {
        if (!druck_ausgeloest && lv_tick_elaps(druck_start) > 3000) {
            druck_ausgeloest = true;
            langdruck = true;
        }
    }
}
const char *vollbild = nullptr;

}  // namespace

void ui_rund_create(uint32_t sichtbar) {
    N_SEITEN = 0;
    for (int i = 0; i < N_SEITEN_MAX; ++i)
        if (sichtbar & (1u << SEITEN[i][0])) sicht[N_SEITEN++] = (uint8_t)i;
    if (N_SEITEN == 0) sicht[N_SEITEN++] = 0;
    N_ALLE = N_SEITEN + UI_ROH_SEITE + UI_FEHLER_SEITE;
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(scr, on_gesture, LV_EVENT_GESTURE, nullptr);
    lv_obj_add_event_cb(scr, on_click, LV_EVENT_SHORT_CLICKED, nullptr);
    lv_obj_add_event_cb(scr, on_press, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(scr, on_press, LV_EVENT_PRESSING, nullptr);

    for (int n = 0; n < N_DOTS; ++n) {
        float a = (A0 + (A1 - A0) * n / (N_DOTS - 1)) * (float)M_PI / 180.0f;
        int x = (int)lroundf(CX + R_RING * cosf(a)) - DOT / 2;
        int y = (int)lroundf(CY + R_RING * sinf(a)) - DOT / 2;
        dots[n] = box(scr, x, y, DOT, DOT, C_OFF);
    }
    // Skalenwerte an den Enden des Bogens
    lbl_min = label(scr, &font_r_xs, C_DIM);
    lbl_max = label(scr, &font_r_xs, C_DIM);
    lv_obj_set_width(lbl_min, 90);
    lv_obj_set_width(lbl_max, 90);
    lv_obj_set_pos(lbl_min, 52, 392);
    lv_obj_set_pos(lbl_max, 338, 392);

    lbl_status = label(scr, &font_r_xs, C_DIM);
    center_at(lbl_status, 62);

    lbl_top_name = label(scr, &font_r_s, C_DIM);
    center_at(lbl_top_name, 92);
    lbl_top_val = label(scr, &font_r_m, C_TEXT);
    center_at(lbl_top_val, 118);

    lbl_main = label(scr, &font_r_xl, C_TEXT);
    center_at(lbl_main, 198);
    lbl_main_name = label(scr, &font_r_s, C_DIM);
    center_at(lbl_main_name, 288);

    lbl_bot_val = label(scr, &font_r_m, C_TEXT);
    center_at(lbl_bot_val, 330);
    lbl_bot_name = label(scr, &font_r_s, C_DIM);
    center_at(lbl_bot_name, 378);

    for (int i = 0; i < N_ALLE; ++i) page_dots[i] = box(scr, CX - (N_ALLE * 15) / 2 + i * 15 + 3, 428, 9, 9, C_OFF);   // eng, damit viele Seiten passen
    lbl_roh = label(scr, &font_r_s, C_TEXT);
    lv_label_set_recolor(lbl_roh, true);
    lv_obj_set_style_text_align(lbl_roh, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(lbl_roh, 3, 0);   // Pixel-Schrift: sonst berühren sich die Zeilen
    lv_obj_align(lbl_roh, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(lbl_roh, LV_OBJ_FLAG_HIDDEN);
    lbl_fehler = label(scr, &font_r_xs, C_TEXT);
    lv_obj_set_width(lbl_fehler, 360);
    lv_label_set_recolor(lbl_fehler, true);   // Namen gedimmt, aktive Fehler rot
    lv_obj_set_style_text_line_space(lbl_fehler, 3, 0);
    lv_obj_align(lbl_fehler, LV_ALIGN_CENTER, 0, -30);
    lv_obj_add_flag(lbl_fehler, LV_OBJ_FLAG_HIDDEN);
    // Taste unten: nur sie startet die Fehlerabfrage (Tippen daneben blättert weiter)
    btn_lesen = lv_btn_create(scr);
    lv_obj_set_size(btn_lesen, 150, 46);
    lv_obj_align(btn_lesen, LV_ALIGN_BOTTOM_MID, 0, -62);
    lv_obj_set_style_bg_color(btn_lesen, C_OFF, 0);
    lv_obj_set_style_bg_color(btn_lesen, C_TEXT, LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn_lesen, C_TEXT, 0);
    lv_obj_set_style_border_width(btn_lesen, 2, 0);
    lv_obj_set_style_radius(btn_lesen, 8, 0);
    lv_obj_set_style_shadow_width(btn_lesen, 0, 0);
    lv_obj_t *bl = lv_label_create(btn_lesen);
    lv_obj_set_style_text_font(bl, &font_r_s, 0);
    lv_obj_set_style_text_color(bl, C_TEXT, 0);
    lv_label_set_text(bl, "LESEN");
    lv_obj_center(bl);
    lv_obj_add_event_cb(btn_lesen, [](lv_event_t *) { fehler_tippen = true; }, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(btn_lesen, LV_OBJ_FLAG_HIDDEN);
    angelegt = true;
    ui_rund_seite(0);
}

int ui_rund_aktuelle_seite() { return seite; }

// Anzeige-Elemente ein-/ausblenden (Rohwert-Seite zeigt nur Text)
static void anzeige_zeigen(bool an) {
    lv_obj_t *objs[] = {lbl_min, lbl_max, lbl_top_name, lbl_top_val, lbl_main, lbl_main_name, lbl_bot_val, lbl_bot_name};
    for (lv_obj_t *o : objs) an ? lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN) : lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    for (lv_obj_t *o : dots) an ? lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN) : lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    // Textseiten: Vollbild/Rohwerte über lbl_roh, Fehlerspeicher über lbl_fehler (kleinere Schrift)
    bool fehler = !an && !vollbild && ist_fehler_seite(seite);
    if (lbl_roh) (an || fehler) ? lv_obj_add_flag(lbl_roh, LV_OBJ_FLAG_HIDDEN) : lv_obj_clear_flag(lbl_roh, LV_OBJ_FLAG_HIDDEN);
    if (lbl_fehler) fehler ? lv_obj_clear_flag(lbl_fehler, LV_OBJ_FLAG_HIDDEN) : lv_obj_add_flag(lbl_fehler, LV_OBJ_FLAG_HIDDEN);
    if (btn_lesen) fehler ? lv_obj_clear_flag(btn_lesen, LV_OBJ_FLAG_HIDDEN) : lv_obj_add_flag(btn_lesen, LV_OBJ_FLAG_HIDDEN);
}

bool ui_rund_fehler_tippen_abholen() {
    bool f = fehler_tippen;
    fehler_tippen = false;
    return f;
}

bool ui_rund_langdruck_abholen() {
    bool l = langdruck;
    langdruck = false;
    return l;
}

void ui_rund_vollbild(const char *text) {
    if (!angelegt) return;
    if (text && !vollbild) {
        vollbild = text;
        anzeige_zeigen(false);
        for (int i = 0; i < N_ALLE; ++i) lv_obj_add_flag(page_dots[i], LV_OBJ_FLAG_HIDDEN);
    }
    if (!text && vollbild) {
        for (int i = 0; i < N_ALLE; ++i) lv_obj_clear_flag(page_dots[i], LV_OBJ_FLAG_HIDDEN);
        vollbild = nullptr;
        ui_rund_seite(0);
        return;
    }
    vollbild = text;
    if (text) lv_obj_set_style_text_font(lbl_roh, &font_r_s, 0);   // Vollbild (Update): grössere Schrift
    if (text && strcmp(lv_label_get_text(lbl_roh), text) != 0) lv_label_set_text(lbl_roh, text);
}

void ui_rund_seite(int richtung) {
    if (vollbild || N_ALLE == 0) return;
    seite = (seite + richtung % N_ALLE + N_ALLE) % N_ALLE;
    if (!angelegt) return;
    for (int i = 0; i < N_ALLE; ++i) lv_obj_set_style_bg_color(page_dots[i], i == seite ? C_TEXT : C_OFF, 0);
    if (seite >= N_SEITEN) {          // Rohwert- oder Fehlerspeicher-Seite
        lv_obj_set_style_text_font(lbl_roh, &font_r_xs, 0);   // Rohwerte: kleine Schrift, zentriert (rund)
        anzeige_zeigen(false);
        return;
    }
    anzeige_zeigen(true);
    const uint8_t *s = SEITEN[sicht[seite]];
    const KanalInfo &m = INFO[s[0]];
    char buf[24];
    snprintf(buf, sizeof buf, "%.*f", m.dez_gross > 1 ? 1 : m.dez_gross, m.min);
    lv_label_set_text(lbl_min, buf);
    snprintf(buf, sizeof buf, "%.*f", m.dez_gross > 1 ? 1 : m.dez_gross, m.max);
    lv_label_set_text(lbl_max, buf);
    if (m.einheit[0]) lv_label_set_text_fmt(lbl_main_name, "%s  %s", m.name_gross, m.einheit);
    else lv_label_set_text(lbl_main_name, m.name_gross);
    lv_label_set_text(lbl_top_name, INFO[s[1]].name_klein);
    lv_label_set_text(lbl_bot_name, INFO[s[2]].name_klein);
    spitze = -99;
}

// Nur ändern, wenn sich etwas ändert: jedes Setzen löst sonst ein Neuzeichnen aus. Weniger Zeichnen =
// weniger Zugriffe aufs PSRAM = weniger Flackern, wenn gleichzeitig WLAN läuft.
static void text_neu(lv_obj_t *o, const char *t) {
    const char *alt = lv_label_get_text(o);
    if (!alt || strcmp(alt, t) != 0) lv_label_set_text(o, t);
}
static void textfarbe_neu(lv_obj_t *o, lv_color_t c) {
    if (lv_obj_get_style_text_color(o, LV_PART_MAIN).full != c.full) lv_obj_set_style_text_color(o, c, 0);
}
static void bgfarbe_neu(lv_obj_t *o, lv_color_t c) {
    if (lv_obj_get_style_bg_color(o, LV_PART_MAIN).full != c.full) lv_obj_set_style_bg_color(o, c, 0);
}

static void status_setzen(const RundWerte &w);

void ui_rund_update(const RundWerte &w, uint32_t now_ms) {
    if (!angelegt || vollbild) return;
    if (ist_fehler_seite(seite)) {
        text_neu(lbl_fehler, w.fehler ? w.fehler : "FEHLERSPEICHER\n\nTASTE LESEN DRÜCKEN");
        status_setzen(w);
        return;
    }
    if (seite >= N_SEITEN) {
        text_neu(lbl_roh, w.roh ? w.roh : "KEINE ROHWERTE");
        status_setzen(w);
        return;
    }
    const float *val = w.wert;
    const bool *ok = w.ok;
    const uint8_t *s = SEITEN[sicht[seite]];
    const int k = s[0];
    const KanalInfo &m = INFO[k];
    const bool blink = (now_ms / 400) % 2;
    char buf[24];

    // ---- Hauptwert und Bogen
    Zustand z = ok[k] ? zustand(k, val[k]) : Zustand::Ok;
    text_wert(buf, sizeof buf, k, val[k], ok[k], true);
    text_neu(lbl_main, buf);
    lv_color_t c_main = z == Zustand::Warn ? (blink ? C_CRIT : C_CRIT_DARK) : z == Zustand::Kalt ? C_COLD : C_TEXT;
    textfarbe_neu(lbl_main, ok[k] ? c_main : C_DIM);

    int i_null = dot_index(k, m.null), i_val = ok[k] ? dot_index(k, val[k]) : -1;
    int i_warn = isnan(m.warn) ? N_DOTS : dot_index(k, m.warn), i_kalt = isnan(m.kalt) ? -1 : dot_index(k, m.kalt);
    int lo = i_val < i_null ? i_val : i_null, hi = i_val < i_null ? i_null : i_val;
    // Spitzenwert (nur Ladedruck): 10 s halten
    int i_peak = -1;
    if (k == K_LADE && ok[k]) {
        float t = now_ms / 1000.0f;
        if (val[k] > spitze || t - spitze_zeit > 10.0f) {
            spitze = val[k];
            spitze_zeit = t;
        }
        if (spitze > m.null + 0.05f) i_peak = dot_index(k, spitze);
    }
    for (int n = 0; n < N_DOTS; ++n) {
        bool on = ok[k] && n >= lo && n <= hi && i_val >= 0;
        lv_color_t c;
        if (on)
            c = (z == Zustand::Warn) ? (blink ? C_CRIT : C_CRIT_DARK) : (z == Zustand::Kalt ? C_COLD : C_TEXT);
        else if (n >= i_warn)
            c = C_OFF_RED;
        else if (i_kalt >= 0 && n < i_kalt)
            c = C_OFF_BLUE;
        else
            c = C_OFF;
        if (n == i_peak && !on) c = C_PEAK;
        bgfarbe_neu(dots[n], c);
    }

    // ---- kleine Werte
    lv_obj_t *lv[2] = {lbl_top_val, lbl_bot_val};
    for (int j = 0; j < 2; ++j) {
        int kk = s[1 + j];
        text_wert(buf, sizeof buf, kk, val[kk], ok[kk], false);
        text_neu(lv[j], buf);
        Zustand zz = ok[kk] ? zustand(kk, val[kk]) : Zustand::Ok;
        lv_color_t c = !ok[kk] ? C_DIM : zz == Zustand::Warn ? (blink ? C_CRIT : C_CRIT_DARK) : zz == Zustand::Kalt ? C_COLD : C_TEXT;
        textfarbe_neu(lv[j], c);
    }

    status_setzen(w);
}

static void status_setzen(const RundWerte &w) {
    if (w.meldung) {
        text_neu(lbl_status, w.meldung);
        textfarbe_neu(lbl_status, C_CRIT);
        return;
    }
    if (w.hinweis) {
        text_neu(lbl_status, w.hinweis);
        textfarbe_neu(lbl_status, C_DIM);
        return;
    }
    switch (w.can) {
        case CanStatus::Demo:
            text_neu(lbl_status, "DEMO");
            textfarbe_neu(lbl_status, C_DIM);
            break;
        case CanStatus::Aktiv:
            text_neu(lbl_status, "");
            break;
        case CanStatus::Keine:
            text_neu(lbl_status, "KEIN CAN");
            textfarbe_neu(lbl_status, C_CRIT);
            break;
    }
}

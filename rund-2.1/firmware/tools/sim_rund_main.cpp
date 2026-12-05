#include <lvgl.h>
#include <cstdio>
#include <cmath>
#include <vector>
#include "ui_rund.h"
static std::vector<uint16_t> fb(480 * 480);
static void flush(lv_disp_drv_t* d, const lv_area_t* a, lv_color_t* c) {
  for (int y = a->y1; y <= a->y2; y++) for (int x = a->x1; x <= a->x2; x++) fb[y * 480 + x] = (c++)->full;
  lv_disp_flush_ready(d);
}
static void save(const char* name) {
  FILE* f = fopen(name, "wb"); fprintf(f, "P6\n480 480\n255\n");
  for (auto p : fb) { fputc(((p >> 11) & 31) * 255 / 31, f); fputc(((p >> 5) & 63) * 255 / 63, f); fputc((p & 31) * 255 / 31, f); }
  fclose(f);
}
static RundWerte w;
static bool ungueltig = false;
static float boost_override = NAN, oel_override = NAN, kuehl_override = NAN;
static void step(int ms) {
  for (int t = 0; t < ms; t += 20) {
    lv_tick_inc(20);
    uint32_t now = lv_tick_get();
    float s = now / 1000.0f;
    w.ladedruck = std::isnan(boost_override) ? 0.35f + 0.6f * sinf(s * 0.9f) : boost_override;
    w.oel = std::isnan(oel_override) ? 104 : oel_override;
    w.kuehl = std::isnan(kuehl_override) ? 96 : kuehl_override;
    w.ladedruck_ok = w.oel_ok = w.kuehl_ok = !ungueltig;
    if (now % 100 == 0) ui_rund_update(w, now);
    lv_timer_handler();
  }
}
static void bright() { do { step(20); } while (!((lv_tick_get() / 400) % 2) || lv_tick_get() % 100 != 0); step(20); }
int main() {
  lv_init();
  static lv_color_t buf[480 * 60];
  static lv_disp_draw_buf_t db; lv_disp_draw_buf_init(&db, buf, nullptr, 480 * 60);
  static lv_disp_drv_t dd; lv_disp_drv_init(&dd); dd.hor_res = 480; dd.ver_res = 480; dd.flush_cb = flush; dd.draw_buf = &db; lv_disp_drv_register(&dd);
  w.can = CanStatus::Demo;
  ui_rund_create();
  // Seite 1: Ladedruck, erst Spitze 0.95 erzeugen, dann 0.72 anzeigen
  boost_override = 0.95f; step(600); boost_override = 0.72f; step(600); save("r_p1.ppm");
  boost_override = -0.42f; step(400); save("r_p1_vac.ppm");
  boost_override = 0.72f;
  ui_rund_seite(+1); step(400); save("r_p2.ppm");
  ui_rund_seite(+1); step(400); save("r_p3.ppm");
  // kalt
  ui_rund_seite(+1); oel_override = 52; kuehl_override = 48; step(400);
  ui_rund_seite(+1); step(400); save("r_p2_kalt.ppm");
  // Warnung: Öl 134 °C auf Seite 1 (klein oben)
  ui_rund_seite(-1); oel_override = 134; kuehl_override = 96; step(400); bright(); save("r_warn_klein.ppm");
  ui_rund_seite(+1); step(400); bright(); save("r_warn_gross.ppm");
  // kein CAN
  w.can = CanStatus::Keine; ui_rund_seite(-1); oel_override = 104; step(200);
  ungueltig = true; step(300);
  save("r_nocan.ppm");
}

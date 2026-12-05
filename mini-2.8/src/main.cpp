// BMW Mini-Display – Pixel-GUI auf dem 2,8"-Board ES3C28P
//
// Hardware laut https://www.lcdwiki.com/2.8inch_ESP32-S3_Display :
//   LCD ILI9341V, 4-Draht-SPI: CS IO10, DC IO46, SCLK IO12, MOSI IO11, MISO IO13,
//       Reset = EN (mit dem ESP32 gemeinsam), Hintergrundlicht IO45 (high = an)
//   Touch FT6336G, I²C: SDA IO16, SCL IO15, RST IO18, INT IO17
//   Init-Sequenz des Herstellers: Inversion an (0x21), Farbreihenfolge BGR

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <lvgl.h>

#include "ui_mini.h"

// Falls Farben falsch aussehen: INVERT umschalten (negativ) bzw. RGB_ORDER (Rot/Blau vertauscht)
#define LCD_INVERT true
#define LCD_RGB_ORDER false
#define LCD_ROTATION 1  // 1 = quer, USB-Buchse rechts; 3 = quer, um 180° gedreht

class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ILI9341 panel;
    lgfx::Bus_SPI bus;
    lgfx::Light_PWM light;
    lgfx::Touch_FT5x06 touch;  // FT6336G gehört zur FT5x06-Familie

   public:
    LGFX() {
        auto b = bus.config();
        b.spi_host = SPI2_HOST;
        b.spi_mode = 0;
        b.freq_write = 40000000;
        b.freq_read = 16000000;
        b.spi_3wire = false;
        b.use_lock = true;
        b.dma_channel = SPI_DMA_CH_AUTO;
        b.pin_sclk = 12;
        b.pin_mosi = 11;
        b.pin_miso = 13;
        b.pin_dc = 46;
        bus.config(b);
        panel.setBus(&bus);

        auto p = panel.config();
        p.pin_cs = 10;
        p.pin_rst = -1;  // Reset hängt am EN-Pin
        p.pin_busy = -1;
        p.panel_width = 240;
        p.panel_height = 320;
        p.offset_rotation = 0;
        p.readable = true;
        p.invert = LCD_INVERT;
        p.rgb_order = LCD_RGB_ORDER;
        p.dlen_16bit = false;
        p.bus_shared = false;
        panel.config(p);

        auto l = light.config();
        l.pin_bl = 45;
        l.invert = false;
        l.freq = 44100;
        l.pwm_channel = 7;
        light.config(l);
        panel.setLight(&light);

        auto t = touch.config();
        t.x_min = 0;
        t.x_max = 239;
        t.y_min = 0;
        t.y_max = 319;
        t.pin_int = 17;
        t.pin_rst = 18;
        t.bus_shared = false;
        t.offset_rotation = 0;
        t.i2c_port = 0;
        t.i2c_addr = 0x38;
        t.pin_sda = 16;
        t.pin_scl = 15;
        t.freq = 400000;
        touch.config(t);
        panel.setTouch(&touch);

        setPanel(&panel);
    }
};

LGFX lcd;

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px) {
    uint32_t w = a->x2 - a->x1 + 1, h = a->y2 - a->y1 + 1;
    lcd.startWrite();
    lcd.setAddrWindow(a->x1, a->y1, w, h);
    lcd.writePixels((lgfx::rgb565_t *)&px->full, w * h);
    lcd.endWrite();
    lv_disp_flush_ready(drv);
}

static void touch_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
    uint16_t x, y;
    if (lcd.getTouch(&x, &y)) {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

void setup() {
    Serial.begin(115200);
    lcd.init();
    lcd.setRotation(LCD_ROTATION);
    lcd.setBrightness(200);
    lcd.fillScreen(TFT_BLACK);

    lv_init();
    const int W = 320, H = 240, LINES = 40;
    static lv_disp_draw_buf_t db;
    lv_color_t *b1 = (lv_color_t *)heap_caps_malloc(W * LINES * sizeof(lv_color_t), MALLOC_CAP_DMA);
    lv_color_t *b2 = (lv_color_t *)heap_caps_malloc(W * LINES * sizeof(lv_color_t), MALLOC_CAP_DMA);
    lv_disp_draw_buf_init(&db, b1, b2, W * LINES);
    static lv_disp_drv_t dd;
    lv_disp_drv_init(&dd);
    dd.hor_res = W;
    dd.ver_res = H;
    dd.flush_cb = flush_cb;
    dd.draw_buf = &db;
    lv_disp_drv_register(&dd);

    static lv_indev_drv_t id;
    lv_indev_drv_init(&id);
    id.type = LV_INDEV_TYPE_POINTER;
    id.read_cb = touch_cb;
    lv_indev_drv_register(&id);

    ui_mini_create();
    Serial.println("[MINI] Pixel-GUI gestartet (Demo-Werte)");
}

void loop() {
    static uint32_t last = millis(), lastUi = 0;
    uint32_t now = millis();
    lv_tick_inc(now - last);
    last = now;
    if (now - lastUi >= 100) {
        lastUi = now;
        ui_mini_update(now);
    }
    lv_timer_handler();
    delay(5);
}

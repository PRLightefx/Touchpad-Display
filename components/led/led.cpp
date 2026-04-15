#include "led.h"
#include "led_math.h"
#include "state.h"
#include "ws2811.h"
#include "tm1814.h"
#include "dmx.h"
#include "led_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include <string.h>

static const char *TAG = "led";

// ============================================================
// Change-detection cache
// ============================================================

static uint8_t s_last_r, s_last_g, s_last_b, s_last_w;
static int     s_last_bri, s_last_cct;
static bool    s_last_on;
static uint8_t s_last_linked;
static bool    s_force = true;

void led_force_update(void) { s_force = true; }

// ============================================================
// Init
// ============================================================

void led_init(void) {
    ESP_LOGI(TAG, "Initialising LED outputs");

    // WS2811 strip — startup flash
    ws2811_init();
    pixel_fill(ws2811_buf, LED_WS2811_COUNT, 255, 0, 0);
    ws2811_show();
    vTaskDelay(pdMS_TO_TICKS(500));
    ws2811_clear();

    // TM1814 stars — startup flash
    tm1814_init(LED_STARS_PIN, 0);
    pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, 255, 255, 255);
    tm1814_show_stars();
    vTaskDelay(pdMS_TO_TICKS(500));
    pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, 0, 0, 0);
    tm1814_show_stars();

    // TM1814 desk light — startup flash
    tm1814_init(LED_DESKLIGHT_PIN, 1);
    tm1814_show_desk(200, 0);
    vTaskDelay(pdMS_TO_TICKS(300));
    tm1814_show_desk(0, 0);

    // DMX downlight
    dmx_init();

    ESP_LOGI(TAG, "All LED outputs ready");
}

// ============================================================
// Hardware show helpers (called by effects layer too)
// ============================================================

void led_show_strip(void)  { ws2811_show(); }
void led_show_stars(void)  { tm1814_show_stars(); }
void led_show_desk(uint8_t warm, uint8_t cool) { tm1814_show_desk(warm, cool); }

// ============================================================
// Downlight CCT → RGBW  (bilinear across 4×2 measured grid)
// ============================================================

void led_compute_downlight_rgbw(uint8_t bri, uint8_t cct,
                                 uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *w) {
    float r_hi, g_hi, b_hi, w_hi;
    float r_lo, g_lo, b_lo, w_lo;

    if (cct <= DL_CCT_WHITE) {
        float t = cct / (float)DL_CCT_WHITE;
        r_hi = DL_100_WARM_R + t*(DL_100_WHITE_R - (float)DL_100_WARM_R);
        g_hi = DL_100_WARM_G + t*(DL_100_WHITE_G - (float)DL_100_WARM_G);
        b_hi = DL_100_WARM_B + t*(DL_100_WHITE_B - (float)DL_100_WARM_B);
        w_hi = DL_100_WARM_W + t*(DL_100_WHITE_W - (float)DL_100_WARM_W);
        r_lo = DL_25_WARM_R  + t*(DL_25_WHITE_R  - (float)DL_25_WARM_R);
        g_lo = DL_25_WARM_G  + t*(DL_25_WHITE_G  - (float)DL_25_WARM_G);
        b_lo = DL_25_WARM_B  + t*(DL_25_WHITE_B  - (float)DL_25_WARM_B);
        w_lo = DL_25_WARM_W  + t*(DL_25_WHITE_W  - (float)DL_25_WARM_W);
    } else if (cct <= DL_CCT_MID) {
        float t = (cct - DL_CCT_WHITE) / (float)(DL_CCT_MID - DL_CCT_WHITE);
        r_hi = DL_100_WHITE_R + t*(DL_100_MID_R - (float)DL_100_WHITE_R);
        g_hi = DL_100_WHITE_G + t*(DL_100_MID_G - (float)DL_100_WHITE_G);
        b_hi = DL_100_WHITE_B + t*(DL_100_MID_B - (float)DL_100_WHITE_B);
        w_hi = DL_100_WHITE_W + t*(DL_100_MID_W - (float)DL_100_WHITE_W);
        r_lo = DL_25_WHITE_R  + t*(DL_25_MID_R  - (float)DL_25_WHITE_R);
        g_lo = DL_25_WHITE_G  + t*(DL_25_MID_G  - (float)DL_25_WHITE_G);
        b_lo = DL_25_WHITE_B  + t*(DL_25_MID_B  - (float)DL_25_WHITE_B);
        w_lo = DL_25_WHITE_W  + t*(DL_25_MID_W  - (float)DL_25_WHITE_W);
    } else {
        float t = (cct - DL_CCT_MID) / (float)(255 - DL_CCT_MID);
        r_hi = DL_100_MID_R + t*(DL_100_COOL_R - (float)DL_100_MID_R);
        g_hi = DL_100_MID_G + t*(DL_100_COOL_G - (float)DL_100_MID_G);
        b_hi = DL_100_MID_B + t*(DL_100_COOL_B - (float)DL_100_MID_B);
        w_hi = DL_100_MID_W + t*(DL_100_COOL_W - (float)DL_100_MID_W);
        r_lo = DL_25_MID_R  + t*(DL_25_COOL_R  - (float)DL_25_MID_R);
        g_lo = DL_25_MID_G  + t*(DL_25_COOL_G  - (float)DL_25_MID_G);
        b_lo = DL_25_MID_B  + t*(DL_25_COOL_B  - (float)DL_25_MID_B);
        w_lo = DL_25_MID_W  + t*(DL_25_COOL_W  - (float)DL_25_MID_W);
    }

    float fr, fg, fb, fw;
    if (bri >= DL_LOW_BRI) {
        float u = (bri - DL_LOW_BRI) / (255.0f - DL_LOW_BRI);
        fr = r_lo + u*(r_hi - r_lo);
        fg = g_lo + u*(g_hi - g_lo);
        fb = b_lo + u*(b_hi - b_lo);
        fw = w_lo + u*(w_hi - w_lo);
    } else {
        float s = bri / (float)DL_LOW_BRI;
        fr = r_lo*s;  fg = g_lo*s;  fb = b_lo*s;  fw = w_lo*s;
    }

    *r = (uint8_t)fr;  *g = (uint8_t)fg;
    *b = (uint8_t)fb;  *w = (uint8_t)fw;
}

// ============================================================
// Color helpers
// ============================================================

void led_hsv_to_rgb(float h, float s, float v, uint8_t *r, uint8_t *g, uint8_t *b) {
    float c  = v * s;
    float hh = h * 6.0f;
    float x  = c * (1.0f - fabsf(fmodf(hh, 2.0f) - 1.0f));
    float m  = v - c;
    float r1, g1, b1;
    if      (hh < 1.0f) { r1=c; g1=x; b1=0; }
    else if (hh < 2.0f) { r1=x; g1=c; b1=0; }
    else if (hh < 3.0f) { r1=0; g1=c; b1=x; }
    else if (hh < 4.0f) { r1=0; g1=x; b1=c; }
    else if (hh < 5.0f) { r1=x; g1=0; b1=c; }
    else                { r1=c; g1=0; b1=x; }
    *r = (uint8_t)((r1+m)*255.0f);
    *g = (uint8_t)((g1+m)*255.0f);
    *b = (uint8_t)((b1+m)*255.0f);
}

void led_apply_cct(int cct_val) {
    cct_val = constrain(cct_val, 0, 255);
    uint8_t r, g, b;
    if (cct_val <= 128) {
        float t = cct_val / 128.0f;
        r = 255;
        g = (uint8_t)(133 + (255-133)*t);
        b = (uint8_t)(255*t);
    } else {
        float t = (cct_val-128) / 127.0f;
        r = (uint8_t)(255 + (203-255)*t);
        g = (uint8_t)(255 + (219-255)*t);
        b = 255;
    }
    g_led_r=r;  g_led_g=g;  g_led_b=b;  g_led_w=0;
}

void led_apply_hsv(float hue_deg, float saturation) {
    float h = hue_deg / 360.0f;
    float s = saturation;
    uint8_t r, g, b;
    led_hsv_to_rgb(h, s, 1.0f, &r, &g, &b);
    g_led_r=r;  g_led_g=g;  g_led_b=b;  g_led_w=0;
}

// ============================================================
// Effect helper — returns the effect active on target t
// ============================================================

static inline effect_id_t target_effect(int t) {
    if (t == (int)g_active_target) return g_active_effect;
    return (effect_id_t)g_target_state[t].effect;
}

// ============================================================
// Off
// ============================================================

static void push_off(void) {
    for (int t = 0; t < TARGET_COUNT; t++) {
        if (g_linked_targets & (1<<t)) g_target_state[t].on = false;
    }
    if (g_linked_targets & (1<<TARGET_DOWNLIGHT)) dmx_queue(false,0,0,0,0);
    if (g_linked_targets & (1<<TARGET_DESKLIGHT)) tm1814_show_desk(0,0);

    bool do_strip = g_linked_targets & (1<<TARGET_STRIP);
    bool do_stars = g_linked_targets & (1<<TARGET_STARS);
    if (do_strip) { pixel_fill(ws2811_buf,        LED_WS2811_COUNT,       0,0,0); ws2811_show(); }
    if (do_stars) { pixel_fill(tm1814_stars_buf,  LED_TM1814_STARS_COUNT, 0,0,0); tm1814_show_stars(); }
}

// ============================================================
// Update (solid colour path — effects bypass via show helpers)
// ============================================================

void led_update(void) {
    bool changed = s_force
        || (g_light_on  != s_last_on)
        || (g_brightness != s_last_bri)
        || (g_cct        != s_last_cct)
        || (g_linked_targets != s_last_linked)
        || (g_led_r != s_last_r) || (g_led_g != s_last_g)
        || (g_led_b != s_last_b) || (g_led_w != s_last_w);

    if (!changed) return;

    s_force       = false;
    s_last_on     = g_light_on;
    s_last_bri    = g_brightness;
    s_last_cct    = g_cct;
    s_last_linked = g_linked_targets;
    s_last_r=g_led_r; s_last_g=g_led_g; s_last_b=g_led_b; s_last_w=g_led_w;

    if (!g_light_on) { push_off(); return; }

    // Sync live globals into linked non-solid targets
    for (int t = 0; t < TARGET_COUNT; t++) {
        if (!(g_linked_targets & (1<<t))) continue;
        if (target_effect(t) == FX_SOLID)  continue;
        g_target_state[t].brightness = g_brightness;
        g_target_state[t].r = g_led_r; g_target_state[t].g = g_led_g;
        g_target_state[t].b = g_led_b; g_target_state[t].w = g_led_w;
        g_target_state[t].on  = g_light_on;
        g_target_state[t].cct = g_cct;
    }

    uint8_t sr = scale8(g_led_r, (uint8_t)g_brightness);
    uint8_t sg = scale8(g_led_g, (uint8_t)g_brightness);
    uint8_t sb = scale8(g_led_b, (uint8_t)g_brightness);

    // Strip (solid)
    if ((g_linked_targets & (1<<TARGET_STRIP)) && target_effect(TARGET_STRIP) == FX_SOLID) {
        pixel_fill(ws2811_buf, LED_WS2811_COUNT, sr, sg, sb);
        ws2811_show();
    }
    // Stars (solid)
    if ((g_linked_targets & (1<<TARGET_STARS)) && target_effect(TARGET_STARS) == FX_SOLID) {
        pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, sr, sg, sb);
        tm1814_show_stars();
    }
    // Downlight (solid)
    if ((g_linked_targets & (1<<TARGET_DOWNLIGHT)) && target_effect(TARGET_DOWNLIGHT) == FX_SOLID) {
        uint8_t cr,cg,cb,cw;
        led_compute_downlight_rgbw((uint8_t)g_brightness, (uint8_t)g_cct, &cr,&cg,&cb,&cw);
        dmx_queue(true, cr, cg, cb, cw);
    }
    // Desk light (solid)
    if ((g_linked_targets & (1<<TARGET_DESKLIGHT)) && target_effect(TARGET_DESKLIGHT) == FX_SOLID) {
        uint8_t bri = (uint8_t)g_brightness;
        uint8_t cct = (uint8_t)g_cct;
        uint8_t warm = (uint8_t)((uint16_t)(255-cct) * bri / 255);
        uint8_t cool = (uint8_t)((uint16_t)cct        * bri / 255);
        tm1814_show_desk(warm, cool);
    }
}

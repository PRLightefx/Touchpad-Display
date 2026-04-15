#include "effects.h"
#include "state.h"
#include "led.h"
#include "led_math.h"
#include "ws2811.h"
#include "tm1814.h"
#include "dmx.h"
#include "led_config.h"
#include "pixel.h"
#include <math.h>
#include <string.h>

// ============================================================
// Effect names (UI-facing)
// ============================================================

const char * const EFFECT_NAMES[FX_COUNT] = {
    "Solid", "Twinkle", "Breathe", "Fire Flicker", "Chase", "Strobe"
};

// ============================================================
// Persistent animation state (reset via effect_reset)
// ============================================================

static uint32_t fire_dmx_last   = 0;
static uint32_t fire_fl_last    = 0;
static uint8_t  fire_fl_flicker = 0;
static uint16_t chase_dmx_pos   = 0;
static uint32_t chase_dmx_last  = 0;
static uint16_t chase_fl_pos    = 0;
static uint32_t chase_fl_last   = 0;

// ============================================================
// Helpers
// ============================================================

static inline effect_id_t target_fx(int t) {
    if (t == (int)g_active_target) return g_active_effect;
    return (effect_id_t)g_target_state[t].effect;
}

// DMX/desk helpers — effects modulate brightness, CCT stays fixed.
static void dmx_send_bri(uint8_t fx_bri) {
    if (!(g_linked_targets & (1<<TARGET_DOWNLIGHT))) return;
    uint8_t total = (uint16_t)g_brightness * fx_bri / 255;
    uint8_t r,g,b,w;
    led_compute_downlight_rgbw(total, (uint8_t)g_cct, &r,&g,&b,&w);
    dmx_queue(true, r, g, b, w);
}

static void desk_send_bri(uint8_t fx_bri) {
    if (!(g_linked_targets & (1<<TARGET_DESKLIGHT))) return;
    uint8_t total = (uint16_t)g_brightness * fx_bri / 255;
    uint8_t cct   = (uint8_t)g_cct;
    uint8_t warm  = (uint8_t)((uint16_t)(255-cct) * total / 255);
    uint8_t cool  = (uint8_t)((uint16_t)cct        * total / 255);
    led_show_desk(warm, cool);
}

// ============================================================
// DMX effects
// ============================================================

static void dmx_twinkle(void) {
    uint32_t now   = led_millis();
    float speed    = 0.2f + (g_fx_speed / 255.0f) * 2.8f;
    uint8_t wave   = sin8((uint8_t)(now * speed * 0.05f));
    dmx_send_bri(80 + ((uint16_t)wave * 175) / 255);
}

static void dmx_breathe(void) {
    uint32_t now = led_millis();
    uint32_t spd = (g_fx_speed >> 3) + 10;
    uint32_t cnt = ((now * spd) & 0xFFFF);
    cnt = (cnt >> 2) + (cnt >> 4);
    unsigned var = 0;
    if (cnt < 16384) {
        if (cnt > 8192) cnt = 8192 - (cnt - 8192);
        var = (unsigned)(sin16((uint16_t)cnt) / 103);
    }
    dmx_send_bri((uint8_t)(30 + var));
}

static void dmx_fire(void) {
    uint32_t now   = led_millis();
    uint32_t cycle = 40 + (255 - g_fx_speed);
    uint32_t step  = now / cycle;
    if (step == fire_dmx_last) return;
    fire_dmx_last  = step;
    uint8_t range  = 255 / (((256 - g_fx_intensity) / 16) + 1);
    dmx_send_bri(255 - random8(range));
}

static void dmx_chase(void) {
    uint32_t now      = led_millis();
    uint32_t interval = 10 + (uint32_t)(255 - g_fx_speed);
    if (now - chase_dmx_last >= interval) {
        chase_dmx_pos = (chase_dmx_pos + 1) % LED_WS2811_COUNT;
        chase_dmx_last = now;
    }
    float phase = (float)chase_dmx_pos / (float)LED_WS2811_COUNT;
    uint8_t pulse = sin8((uint8_t)(phase * 255));
    dmx_send_bri(100 + ((uint16_t)pulse * 155) / 255);
}

static void dmx_strobe(void) {
    uint32_t now   = led_millis();
    uint32_t cycle = 20 + (uint32_t)(255 - g_fx_speed) * 8;
    uint32_t on_t  = 20 + ((cycle - 20) * g_fx_intensity / 255);
    if ((now % cycle) < on_t) dmx_send_bri(255);
    else                       dmx_queue(true, 0, 0, 0, 0);
}

static void run_dmx_fx(effect_id_t fx) {
    switch (fx) {
        case FX_TWINKLE:      dmx_twinkle(); break;
        case FX_BREATH:       dmx_breathe(); break;
        case FX_FIRE_FLICKER: dmx_fire();    break;
        case FX_CHASE:        dmx_chase();   break;
        case FX_STROBE:       dmx_strobe();  break;
        default: break;
    }
}

// ============================================================
// Desk effects
// ============================================================

static void run_desk_fx(effect_id_t fx) {
    uint32_t now = led_millis();
    switch (fx) {
        case FX_TWINKLE: {
            float speed = 0.2f + (g_fx_speed / 255.0f) * 2.8f;
            uint8_t wave = sin8((uint8_t)(now * speed * 0.05f));
            desk_send_bri(80 + ((uint16_t)wave * 175) / 255);
            break;
        }
        case FX_BREATH: {
            uint32_t spd = (g_fx_speed >> 3) + 10;
            uint32_t cnt = ((now * spd) & 0xFFFF);
            cnt = (cnt >> 2) + (cnt >> 4);
            unsigned var = 0;
            if (cnt < 16384) {
                if (cnt > 8192) cnt = 8192 - (cnt - 8192);
                var = (unsigned)(sin16((uint16_t)cnt) / 103);
            }
            desk_send_bri((uint8_t)(30 + var));
            break;
        }
        case FX_FIRE_FLICKER: {
            static uint32_t desk_fire_last = 0;
            uint32_t cycle = 40 + (255 - g_fx_speed);
            uint32_t step  = now / cycle;
            if (step == desk_fire_last) break;
            desk_fire_last = step;
            uint8_t range  = 255 / (((256 - g_fx_intensity) / 16) + 1);
            desk_send_bri(255 - random8(range));
            break;
        }
        case FX_CHASE: {
            static uint16_t desk_chase_pos  = 0;
            static uint32_t desk_chase_last = 0;
            uint32_t interval = 10 + (uint32_t)(255 - g_fx_speed);
            if (now - desk_chase_last >= interval) {
                desk_chase_pos = (desk_chase_pos + 1) % LED_WS2811_COUNT;
                desk_chase_last = now;
            }
            float phase = (float)desk_chase_pos / (float)LED_WS2811_COUNT;
            uint8_t pulse = sin8((uint8_t)(phase * 255));
            desk_send_bri(100 + ((uint16_t)pulse * 155) / 255);
            break;
        }
        case FX_STROBE: {
            uint32_t cycle = 20 + (uint32_t)(255 - g_fx_speed) * 8;
            uint32_t on_t  = 20 + ((cycle - 20) * g_fx_intensity / 255);
            if ((now % cycle) < on_t) desk_send_bri(255);
            else                       led_show_desk(0, 0);
            break;
        }
        default: break;
    }
}

// ============================================================
// Pixel effects (strip + stars share the same code path)
// ============================================================

static void px_twinkle(bool do_strip, bool do_stars) {
    uint32_t now   = led_millis();
    float    speed = 0.2f + (g_fx_speed / 255.0f) * 2.8f;
    float    t     = now * speed * 0.05f;
    uint8_t  br    = scale8(255, (uint8_t)g_brightness);
    uint8_t  base_r = scale8(g_led_r, br);
    uint8_t  base_g = scale8(g_led_g, br);
    uint8_t  base_b = scale8(g_led_b, br);

    if (do_strip) {
        for (int i = 0; i < LED_WS2811_COUNT; i++) {
            uint8_t bri = scale8(sin8((uint8_t)(t + i*37)), 200) + 55;
            ws2811_buf[i].r = scale8(base_r, bri);
            ws2811_buf[i].g = scale8(base_g, bri);
            ws2811_buf[i].b = scale8(base_b, bri);
        }
    }
    if (do_stars) {
        for (int i = 0; i < LED_TM1814_STARS_COUNT; i++) {
            uint8_t bri = scale8(sin8((uint8_t)(t + i*53)), 200) + 55;
            tm1814_stars_buf[i].r = scale8(base_r, bri);
            tm1814_stars_buf[i].g = scale8(base_g, bri);
            tm1814_stars_buf[i].b = scale8(base_b, bri);
        }
    }
}

static void px_breathe(bool do_strip, bool do_stars) {
    uint32_t now = led_millis();
    uint32_t spd = (g_fx_speed >> 3) + 10;
    uint32_t cnt = ((now * spd) & 0xFFFF);
    cnt = (cnt >> 2) + (cnt >> 4);
    unsigned var = 0;
    if (cnt < 16384) {
        if (cnt > 8192) cnt = 8192 - (cnt - 8192);
        var = (unsigned)(sin16((uint16_t)cnt) / 103);
    }
    uint8_t lum = (uint8_t)(30 + var);
    uint8_t br  = scale8(lum, (uint8_t)g_brightness);
    uint8_t r   = scale8(g_led_r, br);
    uint8_t g   = scale8(g_led_g, br);
    uint8_t b   = scale8(g_led_b, br);

    if (do_strip) pixel_fill(ws2811_buf,       LED_WS2811_COUNT,       r,g,b);
    if (do_stars) pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, r,g,b);
}

static void px_fire(bool do_strip, bool do_stars) {
    uint32_t now   = led_millis();
    uint32_t cycle = 40 + (255 - g_fx_speed);
    uint32_t step  = now / cycle;
    if (step != fire_fl_last) {
        fire_fl_last    = step;
        uint8_t range   = 255 / (((256 - g_fx_intensity) / 16) + 1);
        fire_fl_flicker = random8(range);
    }
    uint8_t bri = scale8(255 - fire_fl_flicker, (uint8_t)g_brightness);
    uint8_t r   = scale8(g_led_r, bri);
    uint8_t g   = scale8(g_led_g, bri);
    uint8_t b   = scale8(g_led_b, bri);

    if (do_strip) pixel_fill(ws2811_buf,       LED_WS2811_COUNT,       r,g,b);
    if (do_stars) pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, r,g,b);
}

static void px_chase(bool do_strip, bool do_stars) {
    uint32_t now      = led_millis();
    uint32_t interval = 10 + (uint32_t)(255 - g_fx_speed);
    if (now - chase_fl_last >= interval) {
        chase_fl_last = now;
        int max_len   = LED_WS2811_COUNT > LED_TM1814_STARS_COUNT
                      ? LED_WS2811_COUNT : LED_TM1814_STARS_COUNT;
        chase_fl_pos  = (chase_fl_pos + 1) % (uint16_t)max_len;
    }
    uint8_t br    = (uint8_t)g_brightness;
    uint8_t base_r = scale8(g_led_r, br);
    uint8_t base_g = scale8(g_led_g, br);
    uint8_t base_b = scale8(g_led_b, br);

    if (do_strip) {
        for (int i = 0; i < LED_WS2811_COUNT; i++) {
            int dist = abs((int)chase_fl_pos - i);
            if      (dist == 0) { ws2811_buf[i].r=base_r; ws2811_buf[i].g=base_g; ws2811_buf[i].b=base_b; }
            else if (dist <= 4) {
                uint8_t fade = 255 - (uint8_t)(dist*55);
                ws2811_buf[i].r=scale8(base_r,fade); ws2811_buf[i].g=scale8(base_g,fade); ws2811_buf[i].b=scale8(base_b,fade);
            } else { ws2811_buf[i]=pixel_black(); }
        }
    }
    if (do_stars) {
        int pos = (int)chase_fl_pos % LED_TM1814_STARS_COUNT;
        for (int i = 0; i < LED_TM1814_STARS_COUNT; i++) {
            int dist = abs(pos - i);
            if      (dist == 0) { tm1814_stars_buf[i].r=base_r; tm1814_stars_buf[i].g=base_g; tm1814_stars_buf[i].b=base_b; }
            else if (dist <= 4) {
                uint8_t fade = 255 - (uint8_t)(dist*55);
                tm1814_stars_buf[i].r=scale8(base_r,fade); tm1814_stars_buf[i].g=scale8(base_g,fade); tm1814_stars_buf[i].b=scale8(base_b,fade);
            } else { tm1814_stars_buf[i]=pixel_black(); }
        }
    }
}

static void px_strobe(bool do_strip, bool do_stars) {
    uint32_t now   = led_millis();
    uint32_t cycle = 20 + (uint32_t)(255 - g_fx_speed) * 8;
    uint32_t on_t  = 20 + ((cycle - 20) * g_fx_intensity / 255);
    bool     is_on = ((now % cycle) < on_t);
    uint8_t  br    = is_on ? (uint8_t)g_brightness : 0;
    uint8_t  r     = scale8(g_led_r, br);
    uint8_t  g     = scale8(g_led_g, br);
    uint8_t  b     = scale8(g_led_b, br);

    if (do_strip) pixel_fill(ws2811_buf,       LED_WS2811_COUNT,       r,g,b);
    if (do_stars) pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, r,g,b);
}

static void run_pixel_fx(effect_id_t fx, bool do_strip, bool do_stars) {
    switch (fx) {
        case FX_TWINKLE:      px_twinkle(do_strip, do_stars); break;
        case FX_BREATH:       px_breathe(do_strip, do_stars); break;
        case FX_FIRE_FLICKER: px_fire(do_strip, do_stars);    break;
        case FX_CHASE:        px_chase(do_strip, do_stars);   break;
        case FX_STROBE:       px_strobe(do_strip, do_stars);  break;
        default: break;
    }
}

// ============================================================
// Public API
// ============================================================

void effect_init(void) {
    g_active_effect = FX_SOLID;
    g_fx_speed      = 128;
    g_fx_intensity  = 128;
}

void effect_reset(void) {
    fire_dmx_last = fire_fl_last = fire_fl_flicker = 0;
    chase_dmx_pos = chase_dmx_last = 0;
    chase_fl_pos  = chase_fl_last  = 0;
}

void effect_update(void) {
    static uint32_t last_frame = 0;
    uint32_t now = led_millis();
    if (now - last_frame < 16) return;  // cap at ~60 fps
    last_frame = now;

    bool do_strip = (g_linked_targets & (1<<TARGET_STRIP))     && (target_fx(TARGET_STRIP)     != FX_SOLID);
    bool do_stars = (g_linked_targets & (1<<TARGET_STARS))     && (target_fx(TARGET_STARS)     != FX_SOLID);
    bool do_dl    = (g_linked_targets & (1<<TARGET_DOWNLIGHT)) && (target_fx(TARGET_DOWNLIGHT) != FX_SOLID);
    bool do_desk  = (g_linked_targets & (1<<TARGET_DESKLIGHT)) && (target_fx(TARGET_DESKLIGHT) != FX_SOLID);

    if (!do_strip && !do_stars && !do_dl && !do_desk) return;

    // ── Strip + Stars ────────────────────────────────────────
    if (do_strip || do_stars) {
        int ref = do_strip ? TARGET_STRIP : TARGET_STARS;
        effect_id_t fx = target_fx(ref);

        // Temporarily swap in the reference target's stored colour
        int     save_bri = g_brightness;
        uint8_t save_r=g_led_r, save_g=g_led_g, save_b=g_led_b;
        bool    save_on=g_light_on;

        if ((int)g_active_target != ref) {
            g_brightness = g_target_state[ref].brightness;
            g_led_r      = g_target_state[ref].r;
            g_led_g      = g_target_state[ref].g;
            g_led_b      = g_target_state[ref].b;
            g_light_on   = g_target_state[ref].on;
        }

        if (g_light_on) run_pixel_fx(fx, do_strip, do_stars);
        else {
            if (do_strip) pixel_fill(ws2811_buf,       LED_WS2811_COUNT,       0,0,0);
            if (do_stars) pixel_fill(tm1814_stars_buf, LED_TM1814_STARS_COUNT, 0,0,0);
        }

        if (do_strip) led_show_strip();
        if (do_stars) led_show_stars();

        g_brightness=save_bri; g_led_r=save_r; g_led_g=save_g; g_led_b=save_b; g_light_on=save_on;
    }

    // ── DMX downlight ────────────────────────────────────────
    if (do_dl) {
        int save_bri=g_brightness, save_cct=g_cct; bool save_on=g_light_on;
        if ((int)g_active_target != TARGET_DOWNLIGHT) {
            g_brightness = g_target_state[TARGET_DOWNLIGHT].brightness;
            g_cct        = g_target_state[TARGET_DOWNLIGHT].cct;
            g_light_on   = g_target_state[TARGET_DOWNLIGHT].on;
        }
        if (g_light_on) run_dmx_fx(target_fx(TARGET_DOWNLIGHT));
        g_brightness=save_bri; g_cct=save_cct; g_light_on=save_on;
    }

    // ── Desk light ───────────────────────────────────────────
    if (do_desk) {
        int save_bri=g_brightness, save_cct=g_cct; bool save_on=g_light_on;
        if ((int)g_active_target != TARGET_DESKLIGHT) {
            g_brightness = g_target_state[TARGET_DESKLIGHT].brightness;
            g_cct        = g_target_state[TARGET_DESKLIGHT].cct;
            g_light_on   = g_target_state[TARGET_DESKLIGHT].on;
        }
        if (g_light_on) run_desk_fx(target_fx(TARGET_DESKLIGHT));
        else            led_show_desk(0, 0);
        g_brightness=save_bri; g_cct=save_cct; g_light_on=save_on;
    }
}

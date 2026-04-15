#include "state.h"
#include <string.h>

// ============================================================
// Global state definitions
// ============================================================

led_target_t   g_active_target   = TARGET_STARS;
uint8_t        g_linked_targets  = (1 << TARGET_STARS);

//                                   bri  cct  hue  sat    r    g    b  w   on  fx  spd  int
target_state_t g_target_state[TARGET_COUNT] = {
    // TARGET_STARS
    { 255, 128, 0.0f, 1.0f, 255, 255, 255, 0, false, 0, 128, 128 },
    // TARGET_STRIP
    { 255, 128, 0.0f, 1.0f, 255, 255, 255, 0, false, 0, 128, 128 },
    // TARGET_DOWNLIGHT
    { 255, 128, 0.0f, 1.0f, 255, 255, 255, 0, false, 0, 128, 128 },
    // TARGET_DESKLIGHT
    { 255, 128, 0.0f, 1.0f, 255, 255, 255, 0, false, 0, 128, 128 },
};

bool    g_light_on   = false;
int     g_brightness = 255;
int     g_cct        = 128;
float   g_hue        = 0.0f;
float   g_saturation = 1.0f;
uint8_t g_led_r = 255, g_led_g = 255, g_led_b = 255, g_led_w = 0;

effect_id_t g_active_effect  = FX_SOLID;
uint8_t     g_fx_speed       = 128;
uint8_t     g_fx_intensity   = 128;

preset_t g_presets[PRESET_MAX] = {};  // all zeroed — occupied = false
int      g_preset_count = PRESET_INITIAL;
int      g_active_preset = -1;

// ============================================================
// Init
// ============================================================

void state_init(void) {
    memset(g_presets, 0, sizeof(g_presets));
    g_preset_count  = PRESET_INITIAL;
    g_active_preset = -1;
}

// ============================================================
// Save / restore working globals ↔ per-target slot
// ============================================================

void state_save_target(led_target_t t) {
    target_state_t *s = &g_target_state[t];
    s->brightness  = g_brightness;
    s->cct         = g_cct;
    s->hue         = g_hue;
    s->saturation  = g_saturation;
    s->r           = g_led_r;
    s->g           = g_led_g;
    s->b           = g_led_b;
    s->w           = g_led_w;
    s->on          = g_light_on;
    s->effect      = (uint8_t)g_active_effect;
    s->fx_speed    = g_fx_speed;
    s->fx_intensity= g_fx_intensity;
}

void state_load_target(led_target_t t) {
    const target_state_t *s = &g_target_state[t];
    g_brightness    = s->brightness;
    g_cct           = s->cct;
    g_hue           = s->hue;
    g_saturation    = s->saturation;
    g_led_r         = s->r;
    g_led_g         = s->g;
    g_led_b         = s->b;
    g_led_w         = s->w;
    g_light_on      = s->on;
    g_active_effect = (effect_id_t)s->effect;
    g_fx_speed      = s->fx_speed;
    g_fx_intensity  = s->fx_intensity;
}

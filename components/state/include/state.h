#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "led_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// LED targets
// ============================================================

typedef enum {
    TARGET_STARS     = 0,
    TARGET_STRIP     = 1,
    TARGET_DOWNLIGHT = 2,
    TARGET_DESKLIGHT = 3,
    TARGET_COUNT     = 4
} led_target_t;

// ============================================================
// Effect IDs  (kept here so state can store them without
// pulling in the full effects header)
// ============================================================

typedef enum {
    FX_SOLID       = 0,
    FX_TWINKLE     = 1,
    FX_BREATH      = 2,
    FX_FIRE_FLICKER= 3,
    FX_CHASE       = 4,
    FX_STROBE      = 5,
    FX_COUNT       = 6
} effect_id_t;

// ============================================================
// Per-target saved state
// ============================================================

typedef struct {
    int     brightness;    // 0-255
    int     cct;           // 0-255
    float   hue;           // 0.0-360.0
    float   saturation;    // 0.0-1.0
    uint8_t r, g, b, w;
    bool    on;
    uint8_t effect;        // effect_id_t stored as uint8_t
    uint8_t fx_speed;      // 0-255
    uint8_t fx_intensity;  // 0-255
} target_state_t;

// ============================================================
// Preset
// ============================================================

typedef struct {
    bool          occupied;
    target_state_t targets[TARGET_COUNT];
} preset_t;

// ============================================================
// Global state — write via the setters, read directly
// ============================================================

extern led_target_t  g_active_target;
extern uint8_t       g_linked_targets;   // bitmask, bit N = TARGET_N
extern target_state_t g_target_state[TARGET_COUNT];

extern bool     g_light_on;
extern int      g_brightness;        // 0-255
extern int      g_cct;               // 0-255
extern float    g_hue;               // 0-360
extern float    g_saturation;        // 0-1
extern uint8_t  g_led_r, g_led_g, g_led_b, g_led_w;

extern effect_id_t g_active_effect;
extern uint8_t     g_fx_speed;
extern uint8_t     g_fx_intensity;

extern preset_t g_presets[PRESET_MAX];
extern int      g_preset_count;
extern int      g_active_preset;     // -1 = none

// ============================================================
// Init & target save/restore  (data only — no LED/FX calls)
// ============================================================

void state_init(void);
void state_save_target(led_target_t t);
void state_load_target(led_target_t t);

#ifdef __cplusplus
}
#endif

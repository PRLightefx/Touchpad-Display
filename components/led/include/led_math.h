#pragma once

// ============================================================
// Math helpers — drop-in replacements for the FastLED
// functions used throughout effects.cpp.
// All functions are inline so this header is dependency-free.
// ============================================================

#include <stdint.h>
#include <math.h>
#include "esp_timer.h"
#include "esp_random.h"

// ---- Time --------------------------------------------------

static inline uint32_t led_millis(void) {
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

// ---- Scaling -----------------------------------------------

// scale8: multiply val by scale, both 0-255.  Result is 0-255.
static inline uint8_t scale8(uint8_t val, uint8_t scale) {
    return (uint8_t)(((uint16_t)val * scale) >> 8);
}

// ---- Trig lookup tables ------------------------------------

// sin8: input 0-255 mapped to 0-360°, output 0-255
static inline uint8_t sin8(uint8_t angle) {
    // Use floating sin — fast enough at 60 fps on a P4
    float rad = (float)angle * (3.14159265f * 2.0f / 256.0f);
    return (uint8_t)((sinf(rad) * 127.5f) + 127.5f);
}

// sin16: input 0-65535, output -32767 to +32767
static inline int16_t sin16(uint16_t angle) {
    float rad = (float)angle * (3.14159265f * 2.0f / 65536.0f);
    return (int16_t)(sinf(rad) * 32767.0f);
}

// ---- Random ------------------------------------------------

static inline uint8_t random8(uint8_t max) {
    if (max == 0) return 0;
    return (uint8_t)(esp_random() % max);
}

// ---- Clamping ----------------------------------------------

#ifndef constrain
#define constrain(x, lo, hi)  ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#endif

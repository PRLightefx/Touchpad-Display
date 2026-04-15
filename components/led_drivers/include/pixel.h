#pragma once

#include <stdint.h>

// ============================================================
// Simple RGB pixel — replaces FastLED CRGB throughout the
// effects and LED layers.
// ============================================================

typedef struct {
    uint8_t r, g, b;
} rgb_pixel_t;

static inline rgb_pixel_t pixel_rgb(uint8_t r, uint8_t g, uint8_t b) {
    rgb_pixel_t p = { r, g, b };
    return p;
}

static inline rgb_pixel_t pixel_black(void) { return pixel_rgb(0, 0, 0); }
static inline rgb_pixel_t pixel_white(void) { return pixel_rgb(255, 255, 255); }

// Fill an array with a solid colour
static inline void pixel_fill(rgb_pixel_t *arr, int count, uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < count; i++) {
        arr[i].r = r;
        arr[i].g = g;
        arr[i].b = b;
    }
}

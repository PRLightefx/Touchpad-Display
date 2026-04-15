#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// High-level LED control
//
// Reads from global state (state.h) and drives the three
// hardware outputs:
//   WS2811 strip  — ws2811_buf[] → ws2811_show()
//   TM1814 stars  — tm1814_stars_buf[] → tm1814_show_stars()
//   TM1814 desk   — tm1814_show_desk(warm, cool)
//   DMX downlight — dmx_queue()
// ============================================================

void led_init(void);

// Called each loop tick — pushes state to hardware if changed.
// Effects (non-solid) bypass this; the effects layer calls
// led_show_strip() / led_show_stars() / tm1814_show_desk() directly.
void led_update(void);

// Force the next led_update() to push even if nothing changed.
void led_force_update(void);

// Push pixel buffers to hardware (called by effects layer too)
void led_show_strip(void);
void led_show_stars(void);

// Desk light direct push (also called by effects)
void led_show_desk(uint8_t warm, uint8_t cool);

// Color helpers (UI → globals)
void led_apply_cct(int cct_val);
void led_apply_hsv(float hue_deg, float saturation);
void led_hsv_to_rgb(float h, float s, float v, uint8_t *r, uint8_t *g, uint8_t *b);

// Downlight CCT → RGBW bilinear conversion
void led_compute_downlight_rgbw(uint8_t bri, uint8_t cct,
                                 uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *w);

#ifdef __cplusplus
}
#endif

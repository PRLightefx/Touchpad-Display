#pragma once

#include <stdint.h>
#include "pixel.h"
#include "led_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// WS2811 strip driver — espressif/led_strip via RMT
// GPIO LED_STRIP_PIN, GRB order, LED_WS2811_COUNT pixels
// ============================================================

// Pixel buffer — effects write here, ws2811_show() pushes to hardware
extern rgb_pixel_t ws2811_buf[LED_WS2811_COUNT];

void ws2811_init(void);
void ws2811_show(void);   // push ws2811_buf → hardware
void ws2811_clear(void);  // zero buf + push

#ifdef __cplusplus
}
#endif

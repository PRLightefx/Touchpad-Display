#pragma once

#include <stdint.h>
#include "pixel.h"
#include "led_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// TM1814 native RMT driver — ESP32-P4
//
// Hardware:  GPIO → 74HC14E inverter → TM1814 DIN
// Channels:  ch=0  stars  (GPIO LED_STARS_PIN)
//            ch=1  desk   (GPIO LED_DESKLIGHT_PIN, CCT)
//
// Frame:  C1(4B) + C2(4B) + pixel data in W,R,G,B order
// Reset:  line HIGH for >200 µs
// ============================================================

// Stars pixel buffer — effects write here, tm1814_show_stars() pushes
extern rgb_pixel_t tm1814_stars_buf[LED_TM1814_STARS_COUNT];

void tm1814_init(int gpio_pin, int ch);

// Push stars buffer to ch=0
void tm1814_show_stars(void);

// Push a single warm/cool value to every pixel on ch=1 (desk light)
// warm: 0-255  →  R+G channels (2700 K emitters)
// cool: 0-255  →  W+B channels (5700 K emitters)
void tm1814_show_desk(uint8_t warm, uint8_t cool);

#ifdef __cplusplus
}
#endif

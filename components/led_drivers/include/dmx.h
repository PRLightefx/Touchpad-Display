#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// DMX512 output — PX709 constant current decoder
//
// Signal chain:
//   Tab5 UART1 (GPIO 20) → built-in SIT3088 RS-485 → PX709 → Downlight
//
// PX709 channel map (CHMode = DIM, 8-bit RGBW):
//   CH1 = White   CH2 = Blue   CH3 = Green   CH4 = Red
//
// Background task sends frames continuously at ~44 Hz.
// ============================================================

void dmx_init(void);

// Queue an RGBW update (non-blocking).
// on=false → blackout; on=true → send r,g,b,w (already scaled)
void dmx_queue(bool on, uint8_t r, uint8_t g, uint8_t b, uint8_t w);

#ifdef __cplusplus
}
#endif

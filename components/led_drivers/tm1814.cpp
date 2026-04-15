#include "tm1814.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdlib.h>

// ============================================================
// TM1814 native RMT driver for ESP32-P4
//
// 74HC14E inverter sits between GPIO and TM1814 DIN.
// RMT outputs active-HIGH; 74HC14E flips it to active-LOW.
//
// Timing @ 8 MHz RMT clock (125 ns/tick):
//   0-bit: 3t HIGH (375 ns) + 7t LOW (875 ns)   after inverter: 375ns LOW + 875ns HIGH  ✓
//   1-bit: 6t HIGH (750 ns) + 4t LOW (500 ns)   after inverter: 750ns LOW + 500ns HIGH  ✓
//   Cycle: 10t = 1250 ns = 800 kHz                                                       ✓
// ============================================================

static const char *TAG = "tm1814";

#define RMT_RES_HZ  8000000UL   // 8 MHz → 125 ns/tick

// C1: max constant current (38 mA) on all four channels
static const uint8_t kC1[4] = { 0x3F, 0x3F, 0x3F, 0x3F };
// C2: bitwise complement of C1 (chip validates this)
static const uint8_t kC2[4] = { 0xC0, 0xC0, 0xC0, 0xC0 };

static rmt_channel_handle_t s_chan[2] = { NULL, NULL };
static rmt_encoder_handle_t s_enc[2]  = { NULL, NULL };

rgb_pixel_t tm1814_stars_buf[LED_TM1814_STARS_COUNT] = {};

// Internal WRGB staging buffers
static uint8_t s_stars_wrgb[LED_TM1814_STARS_COUNT * 4];
static uint8_t s_desk_wrgb [LED_TM1814_DESK_COUNT  * 4];

// ============================================================

void tm1814_init(int gpio_pin, int ch) {
    if (ch < 0 || ch > 1) {
        ESP_LOGE(TAG, "invalid channel %d", ch);
        return;
    }

    rmt_tx_channel_config_t tx_cfg = {};
    tx_cfg.gpio_num          = (gpio_num_t)gpio_pin;
    tx_cfg.clk_src           = RMT_CLK_SRC_DEFAULT;
    tx_cfg.resolution_hz     = RMT_RES_HZ;
    tx_cfg.mem_block_symbols = 64;
    tx_cfg.trans_queue_depth = 4;
    tx_cfg.flags.invert_out  = 0;  // 74HC14E handles inversion

    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_cfg, &s_chan[ch]));

    rmt_bytes_encoder_config_t enc_cfg = {};
    enc_cfg.bit0.level0    = 1;  enc_cfg.bit0.duration0 = 3;
    enc_cfg.bit0.level1    = 0;  enc_cfg.bit0.duration1 = 7;
    enc_cfg.bit1.level0    = 1;  enc_cfg.bit1.duration0 = 6;
    enc_cfg.bit1.level1    = 0;  enc_cfg.bit1.duration1 = 4;
    enc_cfg.flags.msb_first = 1;

    ESP_ERROR_CHECK(rmt_new_bytes_encoder(&enc_cfg, &s_enc[ch]));
    ESP_ERROR_CHECK(rmt_enable(s_chan[ch]));

    ESP_LOGI(TAG, "ch%d init — GPIO %d (via 74HC14E)", ch, gpio_pin);
}

// ============================================================
// Internal transmit helper
// ============================================================

static void tm1814_transmit(const uint8_t *wrgb, int num_leds, int ch) {
    int     frame_bytes = 8 + num_leds * 4;
    uint8_t *frame = (uint8_t *)malloc(frame_bytes);
    if (!frame) { ESP_LOGE(TAG, "malloc failed"); return; }

    memcpy(frame + 0, kC1, 4);
    memcpy(frame + 4, kC2, 4);
    memcpy(frame + 8, wrgb, num_leds * 4);

    rmt_transmit_config_t tx_cfg = {};
    tx_cfg.loop_count = 0;

    esp_err_t err = rmt_transmit(s_chan[ch], s_enc[ch], frame, frame_bytes, &tx_cfg);
    free(frame);

    if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_transmit ch%d: %s", ch, esp_err_to_name(err)); return; }
    rmt_tx_wait_all_done(s_chan[ch], pdMS_TO_TICKS(50));

    // Reset pulse: line must be HIGH >200 µs before chip latches
    esp_rom_delay_us(250);
}

// ============================================================
// Public API
// ============================================================

void tm1814_show_stars(void) {
    for (int i = 0; i < LED_TM1814_STARS_COUNT; i++) {
        s_stars_wrgb[i*4+0] = 0;                     // W unused
        s_stars_wrgb[i*4+1] = tm1814_stars_buf[i].r;
        s_stars_wrgb[i*4+2] = tm1814_stars_buf[i].g;
        s_stars_wrgb[i*4+3] = tm1814_stars_buf[i].b;
    }
    tm1814_transmit(s_stars_wrgb, LED_TM1814_STARS_COUNT, 0);
}

// Desk light: R+G = warm, W+B = cool  (physically tied pairs)
// TM1814 byte order:  W, R, G, B  →  [cool, warm, warm, cool]
void tm1814_show_desk(uint8_t warm, uint8_t cool) {
    for (int i = 0; i < LED_TM1814_DESK_COUNT; i++) {
        s_desk_wrgb[i*4+0] = cool;
        s_desk_wrgb[i*4+1] = warm;
        s_desk_wrgb[i*4+2] = warm;
        s_desk_wrgb[i*4+3] = cool;
    }
    tm1814_transmit(s_desk_wrgb, LED_TM1814_DESK_COUNT, 1);
}

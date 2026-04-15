#include "ws2811.h"
#include "led_strip.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "ws2811";

static led_strip_handle_t s_strip = NULL;

rgb_pixel_t ws2811_buf[LED_WS2811_COUNT] = {};

void ws2811_init(void) {
    led_strip_config_t strip_cfg = {};
    strip_cfg.strip_gpio_num           = LED_STRIP_PIN;
    strip_cfg.max_leds                 = LED_WS2811_COUNT;
    strip_cfg.led_model                = LED_MODEL_WS2812;  // WS2811 uses same protocol
    strip_cfg.color_component_format   = LED_STRIP_COLOR_COMPONENT_FMT_GRB;
    strip_cfg.flags.invert_out         = 0;

    led_strip_rmt_config_t rmt_cfg = {};
    rmt_cfg.clk_src        = RMT_CLK_SRC_DEFAULT;
    rmt_cfg.resolution_hz  = 10 * 1000 * 1000;  // 10 MHz
    rmt_cfg.mem_block_symbols = 64;

    esp_err_t err = led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &s_strip);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "led_strip_new_rmt_device failed: %s", esp_err_to_name(err));
        return;
    }
    ESP_LOGI(TAG, "WS2811 init — GPIO %d, %d LEDs", LED_STRIP_PIN, LED_WS2811_COUNT);
    ws2811_clear();
}

void ws2811_show(void) {
    if (!s_strip) return;
    for (int i = 0; i < LED_WS2811_COUNT; i++) {
        led_strip_set_pixel(s_strip, i, ws2811_buf[i].r, ws2811_buf[i].g, ws2811_buf[i].b);
    }
    led_strip_refresh(s_strip);
}

void ws2811_clear(void) {
    memset(ws2811_buf, 0, sizeof(ws2811_buf));
    if (s_strip) led_strip_clear(s_strip);
}

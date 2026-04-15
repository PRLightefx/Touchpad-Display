#include "dmx.h"
#include "led_config.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "dmx";

// ============================================================
// DMX512 protocol timing
//
// BREAK  — baud=83333, send 0x00 → ~108 µs LOW (spec ≥88 µs) ✓
// MAB    — 2 stop bits at 83333 baud → ~24 µs HIGH  (spec ≥8 µs) ✓
// DATA   — baud=250000, start code + channels
// ============================================================

#define DMX_UART        UART_NUM_1
#define DMX_BAUD        250000
#define DMX_BREAK_BAUD  83333

#define DMX_BUF_SIZE    (1 + DMX_NUM_CHANNELS)   // start code + 4 channels

// ---- Mailbox -----------------------------------------------

typedef struct {
    volatile bool    dirty;
    volatile bool    on;
    volatile uint8_t r, g, b, w;
} dmx_mail_t;

static dmx_mail_t        s_mail  = { true, false, 0, 0, 0, 0 };
static SemaphoreHandle_t s_mutex = NULL;
static uint8_t           s_buf[DMX_BUF_SIZE];

// ---- Frame sender ------------------------------------------

static void send_frame(void) {
    // BREAK
    uart_set_baudrate(DMX_UART, DMX_BREAK_BAUD);
    const uint8_t brk = 0x00;
    uart_write_bytes(DMX_UART, (const char *)&brk, 1);
    uart_wait_tx_done(DMX_UART, pdMS_TO_TICKS(10));

    // DATA
    uart_set_baudrate(DMX_UART, DMX_BAUD);
    uart_write_bytes(DMX_UART, (const char *)s_buf, DMX_BUF_SIZE);
    uart_wait_tx_done(DMX_UART, pdMS_TO_TICKS(10));
}

// ---- Background task ---------------------------------------

static void dmx_task(void *arg) {
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(23));  // ~44 Hz

        if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            if (s_mail.dirty) {
                if (s_mail.on) {
                    s_buf[DMX_CH_WHITE] = 255;        // White fixed at full
                    s_buf[DMX_CH_BLUE]  = s_mail.b;
                    s_buf[DMX_CH_GREEN] = s_mail.g;
                    s_buf[DMX_CH_RED]   = s_mail.r;
                } else {
                    memset(s_buf + 1, 0, DMX_NUM_CHANNELS);
                }
                s_mail.dirty = false;
            }
            xSemaphoreGive(s_mutex);
        }

        send_frame();
    }
}

// ============================================================
// Public API
// ============================================================

void dmx_init(void) {
    memset(s_buf, 0, sizeof(s_buf));   // byte 0 = DMX start code 0x00

    uart_config_t cfg = {};
    cfg.baud_rate  = DMX_BAUD;
    cfg.data_bits  = UART_DATA_8_BITS;
    cfg.parity     = UART_PARITY_DISABLE;
    cfg.stop_bits  = UART_STOP_BITS_2;
    cfg.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    cfg.source_clk = UART_SCLK_DEFAULT;

    esp_err_t err = uart_driver_install(DMX_UART, 256, 256, 0, NULL, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_driver_install failed: %s — no DMX output", esp_err_to_name(err));
        return;
    }
    ESP_ERROR_CHECK(uart_param_config(DMX_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(DMX_UART, DMX_TX_PIN,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    gpio_set_direction((gpio_num_t)DMX_DE_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)DMX_DE_PIN, 1);  // DE=HIGH → transmit mode

    s_mutex = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(dmx_task, "dmx_tx", 4096, NULL, 1, NULL, 0);

    ESP_LOGI(TAG, "DMX init — TX GPIO %d, DE GPIO %d, PX709 addr %d",
             DMX_TX_PIN, DMX_DE_PIN, DMX_START_ADDR);
}

void dmx_queue(bool on, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    if (!s_mutex) return;
    if (xSemaphoreTake(s_mutex, 0) == pdTRUE) {
        s_mail.on    = on;
        s_mail.r     = r;
        s_mail.g     = g;
        s_mail.b     = b;
        s_mail.w     = w;
        s_mail.dirty = true;
        xSemaphoreGive(s_mutex);
    }
}

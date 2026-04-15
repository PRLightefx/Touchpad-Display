#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "state.h"
#include "led.h"
#include "effects.h"
#include "controller.h"
#include "ui.h"

static const char *TAG = "main";

// ============================================================
// LED task — core 0, priority 5
// Handles solid-colour updates (change detection) and effects.
// Kept separate from UI so display never blocks LED output.
// ============================================================

static void led_task(void *arg) {
    for (;;) {
        led_update();
        effect_update();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// ============================================================
// app_main — runs on core 1 (main task)
// ============================================================

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Tab5 LED controller starting");

    state_init();
    led_init();
    effect_init();
    ui_init();

    // Spawn LED task on core 0 — UI stays on core 1
    xTaskCreatePinnedToCore(
        led_task, "led",
        8192,           // stack
        NULL,
        5,              // priority
        NULL,
        0               // core 0
    );

    ESP_LOGI(TAG, "All systems ready");

    // UI loop — core 1
    for (;;) {
        ui_update();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

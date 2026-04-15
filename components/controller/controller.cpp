#include "controller.h"
#include "state.h"
#include "led.h"
#include "effects.h"
#include "led_config.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "ctrl";

// ============================================================
// Target switching
// ============================================================

void ctrl_switch_target(led_target_t target) {
    if (target == g_active_target) return;

    state_save_target(g_active_target);

    bool current_power = g_light_on;

    g_active_target = target;
    g_linked_targets = (1 << (int)target);

    state_load_target(target);

    // Preserve power state across target switches
    g_light_on = current_power;
    g_target_state[(int)target].on = current_power;

    led_force_update();
    led_update();

    ESP_LOGI(TAG, "Switched to target %d", (int)target);
}

void ctrl_toggle_link(led_target_t target) {
    g_linked_targets ^= (1 << (int)target);
    led_force_update();
}

// ============================================================
// Presets
// ============================================================

void ctrl_save_preset(int index) {
    if (index < 0 || index >= PRESET_MAX) return;

    state_save_target(g_active_target);

    preset_t *p = &g_presets[index];
    p->occupied = true;
    for (int t = 0; t < TARGET_COUNT; t++) {
        p->targets[t] = g_target_state[t];
    }
    g_active_preset = index;

    ESP_LOGI(TAG, "Saved preset %d", index);
}

void ctrl_load_preset(int index) {
    if (index < 0 || index >= PRESET_MAX) return;
    preset_t *p = &g_presets[index];
    if (!p->occupied) return;

    for (int t = 0; t < TARGET_COUNT; t++) {
        g_target_state[t] = p->targets[t];
    }
    g_active_preset = index;

    state_load_target(g_active_target);

    effect_reset();
    led_force_update();
    led_update();

    ESP_LOGI(TAG, "Loaded preset %d", index);
}

void ctrl_add_preset_slot(void) {
    if (g_preset_count < PRESET_MAX) g_preset_count++;
}

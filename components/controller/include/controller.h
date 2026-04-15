#pragma once

#include "state.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// Controller — orchestrates state + LED + effects
//
// All UI interactions that need to touch multiple subsystems
// (save target, reset effects, push LED update) go through here.
// ============================================================

// Switch the active LED target; saves current state, loads new target.
// Exclusive select (linked_targets = only this target).
void ctrl_switch_target(led_target_t target);

// Link/unlink a target from the current control group.
void ctrl_toggle_link(led_target_t target);

// Preset management
void ctrl_save_preset(int index);
void ctrl_load_preset(int index);
void ctrl_add_preset_slot(void);

#ifdef __cplusplus
}
#endif

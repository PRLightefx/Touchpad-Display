#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================
// UI layer — implemented when your UI design arrives.
//
// ui_init()   — called once in app_main after LED init
// ui_update() — called every loop tick on the main task
// ============================================================

void ui_init(void);
void ui_update(void);

#ifdef __cplusplus
}
#endif

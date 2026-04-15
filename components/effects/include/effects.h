#pragma once

#include <stdint.h>
#include "state.h"   // for effect_id_t

#ifdef __cplusplus
extern "C" {
#endif

extern const char * const EFFECT_NAMES[FX_COUNT];

void effect_init(void);
void effect_update(void);   // call each loop tick (~60 Hz)
void effect_reset(void);    // clear all animation state

#ifdef __cplusplus
}
#endif

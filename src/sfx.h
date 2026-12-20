#pragma once
#include "kart.h"

/* One producer thread. count is in signed mono samples, not bytes. */
enum { SFX_RATE=16000 };
void sfx_reset(void);
void sfx_update(const Race *r);
void sfx_render(int16_t *dst,int count);

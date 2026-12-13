#ifndef BTLFADE_H
#define BTLFADE_H

#include "Utils.h"

#define BTL_FADE_QUAD_TEST 0x31801

typedef struct KwlnTask KwlnTask;

KwlnTask* btlFadeCreateTask(s32 fadeType);
void btlFadeStart(u16 delay);
void btlFadeStartImmediate(void);
s32 btlFadeAllowsBattleTransition(void);
s32 btlFadeIsActive(void);

// The suppression hook btlEffect asks before running menu input, the unit draw callbacks and the unit HP gauges. Retail's body is a
// constant 0 (unlike btlFadeIsActive it does not look at the fade state), so nothing is ever suppressed; the u64 callback ABI is preserved.
u32 btlFadeBlocksMenuAndHpGauges(void);
#endif
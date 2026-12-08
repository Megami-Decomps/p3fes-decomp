#ifndef MAIN_SOCIAL_SFL_COUNT_H
#define MAIN_SOCIAL_SFL_COUNT_H

#include "Utils.h"
#include "Main/Battle/Panel/bp_panelWork.h"

/* Work area of the persona count panel (gSflCountWork). */
typedef struct SflCountWork
{
    u32 flags;               // 0x000
    s32 lifeFrames;          // 0x004
    s32 fadeFrames;          // 0x008
    u32 unk_00c;             // 0x00c
    BcmPanelSlot animatedSlots[3]; // 0x010: animated quad, drawn at quarter opacity
    BcmPanelSlot fixedSlots[3];    // 0x310: fixed quad beneath each animated slot
} SflCountWork;
typedef char SflCountWork_size_must_be_0x610[sizeof(SflCountWork) == 0x610 ? 1 : -1];
void sflCountStart(void);
void sflCountDraw(void);
void sflCountUpdate(void);
void sflCountFadeOut(void);
u32 sflCountIsActive(void);

/* sfl_count's work: sfl_cursor.c's init stores it, sfl_count.c's functions work on it */
extern SflCountWork* gSflCountWork;               // 007ce364

#endif
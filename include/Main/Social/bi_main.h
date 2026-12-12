#ifndef MAIN_SOCIAL_BI_MAIN_H
#define MAIN_SOCIAL_BI_MAIN_H

#include "Utils.h"
typedef struct BiSlot BiSlot;
void biMainShutdown(void);
void biMainDraw(void);
void biSlotSetFirstValue(BiSlot* slot, u32 rawValue);
void biSlotSetSecondValue(BiSlot* slot, u32 rawValue);
void biSlotSetMode(BiSlot* slot, s32 mode);
void biSlotFinishInit(BiSlot* slot);
s32 biMainHasFreeSlot(void);
s32 biMainHasSlotForUnit(u32 unitId);
void biSlotSetMultiHitTiming(BiSlot* slot, u32 leftValue, u32 rightValue);

BiSlot* biMainAllocSlot(void);

void biSlotEnableExtraGlyphQuads(BiSlot* slot);

void biSlotSetUnit(BiSlot* slot, u32 unitId);

/* Indication drawn from the battle atlas. */
typedef enum BiSlotMode
{
    BI_SLOT_BLOCK = 2,
    BI_SLOT_MISS  = 3
} BiSlotMode;

#endif
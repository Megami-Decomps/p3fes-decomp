#ifndef MAIN_SOCIAL_BI_MAIN_H
#define MAIN_SOCIAL_BI_MAIN_H

#include "Utils.h"
void biMainShutdown(void);
void biMainDraw(void);
void biSlotSetMode(void* work, s32 mode);
void func_00242540(void* work);
s32 biMainHasFreeSlot(void);
s32 biMainHasSlotForUnit(u32 unitId);
void func_00242c20(void* work, u32 leftValue, u32 rightValue);

typedef struct BiSlot BiSlot;
BiSlot* biMainAllocSlot(void);

void func_00242a30(BiSlot* slot);

void biSlotSetUnit(BiSlot* slot, u32 unitId);

#endif
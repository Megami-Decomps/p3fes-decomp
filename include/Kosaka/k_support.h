#ifndef KOSAKA_K_SUPPORT_H
#define KOSAKA_K_SUPPORT_H

#include "Utils.h"
#include "h_cursor.h"
typedef struct Model Model;
u32 func_001dde00(s32 charId);
s32 func_001ded40(s32 charId);
s32 func_001de630(s32 charId);
s32 func_001df450(s32 charId);
void K_Support_SetPeriodicDisabled(KwlnTask* task, u32 disabled);
u32 func_001dd600(void);
void func_001dd8e0(void);
void func_001dd5e0(KwlnTask* task, u32 value);
void func_001ddca0(s32 index);

void func_001dd5f0(KwlnTask* task, Model* model);
KwlnTask* K_Support_CreateFieldIconDrawTask(KwlnTask* parent, u32 kind, u32 priority);
KwlnTask* K_Support_CreateSetFreeCameraProcTask(KwlnTask* parent, void* resource);
KwlnTask* K_Support_CreateTraestProcTask(KwlnTask* parent, u32 mode);

#endif
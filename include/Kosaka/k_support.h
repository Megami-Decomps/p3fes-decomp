#ifndef KOSAKA_K_SUPPORT_H
#define KOSAKA_K_SUPPORT_H

#include "Utils.h"
#include "h_cursor.h"
struct RwCamera;
typedef struct Model Model;
u32 K_Support_GetIdleAnimId(s32 charId);
s32 K_Support_GetRunAnimId(s32 charId);
s32 K_Support_GetWalkAnimId(s32 charId);
s32 K_Support_GetFidgetAnimId(s32 charId);
void K_Support_SetPeriodicDisabled(KwlnTask* task, u32 disabled);
u32 K_Support_FieldHasPartyPanel(void);
void K_Support_RefreshPartyPanel(void);
void K_Support_SetFieldIconVisible(KwlnTask* task, u32 visible);
void K_Support_ShowAreaName(s32 areaIndex);

void K_Support_SetFieldIconModel(KwlnTask* task, Model* model);
KwlnTask* K_Support_CreateFieldIconDrawTask(KwlnTask* parent, u32 kind, u32 priority);
KwlnTask* K_Support_CreateSetFreeCameraProcTask(KwlnTask* parent, struct RwCamera* resource);
KwlnTask* K_Support_CreateTraestProcTask(KwlnTask* parent, u32 mode);

#endif
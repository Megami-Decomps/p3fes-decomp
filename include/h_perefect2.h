#ifndef H_PEREFECT2_H
#define H_PEREFECT2_H

#include "Utils.h"
#include "h_sfdply.h"
KwlnTask* h_perefect2CreatePerEfect2DrawTask(KwlnTask* parent, const u32* config);
u32 func_00119380(KwlnTask* task);
void func_001193a0(KwlnTask* task);
u32 func_001193c0(KwlnTask* task);
void* h_perefect2UpdatePerEfect2DrawTask(KwlnTask* task);
void h_perefect2DestroyPerEfect2DrawTask(KwlnTask* task);
void* h_perefect2UpdateSMark2SprDrawTask(KwlnTask* task);
KwlnTask* h_perefect2CreateSMark2SprDrawTask(KwlnTask* parent, s32 effectType, void* blob);
void* h_perefect2UpdateCampSprSetupFileTask(KwlnTask* task);
void h_perefect2DestroyCampSprSetupFileTask(KwlnTask* task);
KwlnTask* h_perefect2CreateCampSprSetupFileTask(KwlnTask* parent, u32 initializeMessages);

void func_00119a80(s32 index, void* resource);
void* func_00119a60(s32 index);

void func_00119a20(void);

#endif
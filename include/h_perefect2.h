#ifndef H_PEREFECT2_H
#define H_PEREFECT2_H

#include "Utils.h"
#include "h_sfdply.h"

struct MaestroBlobNode;

KwlnTask* h_perefect2CreatePerEfect2DrawTask(KwlnTask* parent, const u32* config);
u32 h_perefect2IsPerEfect2Ready(KwlnTask* task);
void h_perefect2StartPerEfect2(KwlnTask* task);
u32 h_perefect2GetPerEfect2WaitFrames(KwlnTask* task);
void* h_perefect2UpdatePerEfect2DrawTask(KwlnTask* task);
void h_perefect2DestroyPerEfect2DrawTask(KwlnTask* task);
void* h_perefect2UpdateSMark2SprDrawTask(KwlnTask* task);
KwlnTask* h_perefect2CreateSMark2SprDrawTask(KwlnTask* parent, s32 effectType, struct MaestroBlobNode* blob);
void* h_perefect2UpdateCampSprSetupFileTask(KwlnTask* task);
void h_perefect2DestroyCampSprSetupFileTask(KwlnTask* task);
KwlnTask* h_perefect2CreateCampSprSetupFileTask(KwlnTask* parent, u32 initializeMessages);

void h_perefect2SetCampResource(s32 resourceIndex, struct MaestroBlobNode* resource);
void* h_perefect2GetCampResource(s32 index);

void h_perefect2ClearCampResources(void);

#endif
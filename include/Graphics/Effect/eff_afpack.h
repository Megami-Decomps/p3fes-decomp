#ifndef GRAPHICS_EFFECT_EFF_AFPACK_H
#define GRAPHICS_EFFECT_EFF_AFPACK_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"

void* AfPackUpdateAfterEffectRenderTask(KwlnTask* task);
struct BtlResult;
KwlnTask* brRootCreateBattleResultTask(const struct BtlResult* params);

void func_001ef340(void* owner);

typedef struct RuntimeWork RuntimeWork;
RuntimeWork* func_001eeb90(RuntimeWork* input);

#endif
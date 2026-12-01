#ifndef GRAPHICS_EFFECT_EFF_AFPACK_H
#define GRAPHICS_EFFECT_EFF_AFPACK_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"

void* AfPackUpdateAfterEffectRenderTask(KwlnTask* task);
struct BtlResult;
KwlnTask* func_001ef500(const struct BtlResult* params);

void func_001ef340(void* owner);

#endif
#ifndef GRAPHICS_EFFECT_EFF_AFPACK_H
#define GRAPHICS_EFFECT_EFF_AFPACK_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"

void* AfPackUpdateAfterEffectRenderTask(KwlnTask* task);
void AfPackReleaseByOwner(void* owner);

typedef struct RuntimeWork RuntimeWork;
RuntimeWork* AfPackCreateInstance(RuntimeWork* input);

#endif
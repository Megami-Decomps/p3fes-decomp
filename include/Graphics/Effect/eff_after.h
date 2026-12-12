#ifndef EFF_AFTER_H
#define EFF_AFTER_H

#include "Graphics/Effect/effAfpackRenderTypes.h"

/* Trail and command operations shared by the pack loader and render loop. */
struct RpGeometry;
void effAfterQueuePush(RuntimeInterpolation* queue, const RwV3d* pointA, const RwV3d* pointB);
void effAfterRebuildTrailMesh(RuntimeInterpolation* queue, struct RpGeometry** geometry);
void effAfterGetBlendedColor(const RuntimeInterpolation* interp, s32 channel, f32 amount, RwRGBA* output);
void effAfterResetCommand(RuntimeResetEntry* work);
void effAfterRunCommands(RuntimeResetEntry* work, u32* unused);

#endif

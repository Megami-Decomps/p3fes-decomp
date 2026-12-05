#ifndef BTLTARGET_GEOMETRY_H
#define BTLTARGET_GEOMETRY_H

#include "rw/rtquat.h"

/* Canonical target-geometry interfaces, owned by src/Battle/btlTarget.c. */
void btlTargetPositionToCell(s16* outX, s16* outZ, RwV3d* position);
void btlTargetBlendVectors(RtQuat* rotation, const RwV3d* from, const RwV3d* to);
f32 btlTargetGetPointDistance(const RwV3d* from, const RwV3d* to);
/* Projects a point through the main camera's view matrix; nonzero while it lies between the near and far planes (screen gets x/y). */
u32 btlTargetFindInRange(const RwV3d* projected, RwV2d* screen);

#endif

#ifndef CAMP_DRAW_TRANSITION_H
#define CAMP_DRAW_TRANSITION_H

#include "type.h"

struct GsTransition;
extern struct GsTransition* gCampTransitions;

/* Two screen coordinates passed by value in one EE argument register. */
typedef struct CampPair
{
    f32 x;
    f32 y;
} CampPair;

typedef char CampPairSizeCheck[(sizeof(CampPair) == 8) ? 1 : -1];

void h_permixefcStartTransition(void* transition, s32 drawMode, s32 positionMode,
                   s32 alphaMode, CampPair start, CampPair end, s32 sprite,
                   s32 tile, f32 depth, s32 startFrame, s32 endFrame);

#endif

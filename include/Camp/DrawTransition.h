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

/* The three mode arguments of h_permixefcStartTransition (GsTransition::drawMode / positionMode / alphaMode): what the step function does with the record, how it moves the position and
 * how it fades. Names and evidence: the w6-eff enum proposals and their review (docs/notes/recovery-inventory-64.md); h_permixefcStepTransition / EvalTransitionPosition / EvalTransitionAlpha
 * are the readers. Of the 665 call sites nearly all use DRAW_NONE. */
typedef enum GsTransitionDrawMode
{
    GS_TRANSITION_DRAW_NONE = 0,  /* h_permixefcStepTransition calls h_permixefcUpdateTransition (position and fade only): the caller draws its own sprites at the record's position */
    GS_TRANSITION_DRAW_SPRITE = 1 /* h_permixefcUpdateTransitionAndDraw also draws the record's own sprite tile with the Maestro sprite draw (needs sprite / tile) */
} GsTransitionDrawMode;

typedef enum GsTransitionPositionMode
{
    GS_TRANSITION_POS_HOLD = 0,        /* the position is the end point for the whole window */
    GS_TRANSITION_POS_LINEAR = 1,      /* start + (end - start) * elapsed / total */
    GS_TRANSITION_POS_EASE_OUT = 2,    /* start + (end - start) * sin(90 degrees * elapsed / total): fast at first, settling at the end (the camp menus' slide-in) */
    GS_TRANSITION_POS_EASE_COSINE = 3  /* Provisional name: cosine curve on the reflected start (starts at 2 * end - start), used by no traced route: "ease" is a guess. end - (start - end) * cos(90 degrees * elapsed / total), the start point when elapsed == total: odd retail math (it starts at 2 * end - start), used by no traced route */
} GsTransitionPositionMode;

/* The fade amount is 0 fully visible .. 0xff invisible: IN counts it down, OUT up. */
typedef enum GsTransitionFadeMode
{
    GS_TRANSITION_FADE_NONE = 0, /* fade amount 0 (fully visible) */
    GS_TRANSITION_FADE_IN = 1,   /* 0xff - elapsed * 0xff / total: invisible at the beginning, visible at the end (the camp pages open with it) */
    GS_TRANSITION_FADE_OUT = 2   /* elapsed * 0xff / total: visible at the beginning, invisible at the end (the pages close with it) */
} GsTransitionFadeMode;

void h_permixefcStartTransition(struct GsTransition* work, s32 drawMode, s32 positionMode,
                   s32 alphaMode, CampPair startPos, CampPair endPos, s32 sprite,
                   s32 tile, f32 depth, s32 startFrame, s32 endFrame);

#endif

#include "h_pad.h"
#include "Kernel/Kwln/kwln.h"
#include "nmMesWindowRecord.h"
/* W390 TU convergence: the 28 functions below moved here from y_runtime.c,
 * which is now deleted -- upstream splat.yaml places 0x0045A430..0x0045E7B0 in
 * Yajima/y_timeLimit and the rest of y_runtime in Yajima/y_misc.
 *
 * Measured trade, recorded so it is not mistaken for a regression to chase:
 * every function is byte-identical in SOURCE to its y_runtime original (verified
 * by diffing each block), and 265 of 378 Yajima markers still MATCH with none
 * lost and nothing over window.  Three functions moved on normalized_diff --
 * yTimeNameDrawKeyboard 2022->2071, yTimeNameDrawReveal 900->947, Y_TimeLimit_UpdateMNameKeyProcTask 392->516 -- purely
 * because a smaller translation unit assigns $gp/small-data slots differently.
 * Adding y_timeLimit.h to the old y_runtime.c does NOT reproduce it, so it is the
 * TU boundary itself, not an include or a lost pragma.  These numbers should
 * settle once the remaining translation units converge on retail as well. */
#include "Yajima/y_timeLimit.h"
#include "include_asm.h"
#include "Yajima/y_misc_internal.h"
#include "h_maestro.h"
#include "h_snd.h"
#include "Yajima/y_misc_callees.h"
#include "Yajima/y_nameEntry.h"
#include "libm.h"
#include "uttmx.h"
#include "g_flags.h"
#include "Main/Battle/Data/datPersona.h"
#include "h_cutin.h"
#include "fr_font_internal.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Event/Fcl/fclRound2Ids.h"

/* Work of the name-entry launcher task (0x14 bytes). */
typedef struct YNameEntryLauncher {
    s32 phase;                  /* 0x00 */
    u32 pad_0004;                 /* 0x04 */
    MaestroBlobNode* maestro;   /* 0x08 loaded maestro resource */
    s32 unused000c;                       /* 0x000c. unused: written 0 by Y_TimeLimit_UpdateMNameEntryTask phase 3, never read */
    KwlnTask *screen;           /* 0x10 name-entry screen task */
} YNameEntryLauncher;



#include "temporary.h"
#include "itfMesRecords.h"
#include "Yajima/y_timeLimitTwinTypes.h"



typedef u8 bool;

#ifndef SQRT
#define SQRT(x) sqrtf(x)
#endif
extern f32 sqrtf(f32 value);
extern s16 gNameEntryGrid[6][20];
/* Name entry screen state (file-local in the original: one reader unit). The cursor runs over 16 glyph slots: slots 0..7 are
 * sNameEntryRow0, 8..15 sNameEntryRow1 (two bytes per glyph, NUL after the eighth); the page selects the kana table. */
static u32 sMesAnimCache;
static s32 sRowIndex;
static s32 sNameEntryCursor;
static s32 sNameEntryPage;
static MaestroBlobNode* sTimeLimitMaestro;
static KwlnTask* sTimeLimitTask;
static char sNameEntryRow0[18];
static char sNameEntryRow1[18];
// Provisional name: the original purpose (a removed selection / row flag) is unknown; `Unused` is exact for the retail code
extern u32 sNameEntryUnused;
// Provisional name: the three words could be one u32[3] or a char[12] buffer cleared word-wise; the tree declares three one-element arrays
extern u32 sNameEntryUnused2A[];
// Provisional name: the three words could be one u32[3] or a char[12] buffer cleared word-wise; the tree declares three one-element arrays
extern u32 sNameEntryUnused2B[];
// Provisional name: the three words could be one u32[3] or a char[12] buffer cleared word-wise; the tree declares three one-element arrays
extern u32 sNameEntryUnused2C[];
typedef struct YPositionWork {
  u8 pad_000[4];
  u32 resource;
  u8 pad_008[0xe6];
  s16 counter0;
  u8 pad_0f0[4];
  s16 counter1;
} YPositionWork;
extern YTimerPulseCell gYTimerPulseCells[9]; // 006b4b80
/* One two-byte glyph of a typed name and its terminator: the text yTimeNameDrawKeyboard hands to the font (0x007ce6fc). */
extern char gNameEntryGlyphText[4];
extern u8* gNameEntryRowText[6];







































void yTimeLimitDrawButton(KwlnTask *task, s32 index);
void Y_TimeLimit_DestroyMNameEntryTask(KwlnTask *task);



















/* W212: first divergence is offset 216 after an exact prefix; the residual begins with
 * retail retaining the divided float in $f2 while this build puts it in $f0.  The
 * yTimeLimitDrawScaledSprite template shares calls but not this straight-line float lifetime shape. */




















typedef struct {
  s16 x;
  s16 y;
  s16 previousX;
  s16 previousY;
} YRuntimePathNode;

typedef struct {
  u8 state;
  u8 pad_001[0xf7];
  u8 x;
  u8 y;
  u8 pad_0fa[9];
  u8 targetX;
  u8 targetY;
  u8 pad_105[0x107];
  s32 openCount;
  YRuntimePathNode nodes[256];
  u32 openNodes[256];
} YRuntimePathWork;





#pragma opt_common_subs reset







#pragma opt_loop_invariants reset







#undef fStack_220
#undef fStack_210
#undef fStack_200
#undef fStack_1f0
#undef fStack_1e0
#undef fStack_1d0
#undef fStack_1c0
#undef fStack_1b0
#undef fStack_1a0
#undef fStack_190
#undef fStack_180
#undef fStack_170
#undef fStack_160
#undef fStack_150
#undef fStack_140
#undef fStack_130
#undef fStack_120
#undef fStack_110
#undef fStack_100
#undef fStack_f0
#undef fStack_e0
#undef fStack_d0
#undef fStack_c0
#undef fStack_b0
#undef fStack_a0
#undef fStack_90
#undef fStack_80
#undef uStack_70
#undef uStack_60
#undef fStack_50
#undef fStack_40
#undef auStack_30
#undef auStack_20
#undef afStack_10






#pragma opt_dead_assignments reset






#pragma opt_loop_invariants reset


// The duration values selected by cases 0xc0 through 0xc5 are one contiguous
// six-element vector: the later selector indexes every case, including c4/c5.
// Keeping the last two values as separate scalar locals changes the generated
// stack layout and can eliminate their writes under MWCC alias analysis.
// The signed result from datGetPcSkillCost also preserves the retail sign path.





#pragma opt_propagation reset
#pragma opt_dead_assignments reset










#pragma opt_propagation reset

#pragma opt_common_subs reset



#pragma opt_propagation reset



#pragma opt_dead_assignments reset

















#pragma opt_lifetimes reset
#pragma opt_propagation reset












#pragma opt_common_subs reset




#pragma opt_propagation reset
#pragma opt_dead_assignments reset

#pragma opt_propagation reset
#pragma opt_dead_assignments reset


/* measured opt_loop_invariants on: 880/864 nd650; off: 864/864 nd109; + opt_lifetimes on: 864/864 nd77; retained */

#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset






/* W212: first divergence is offset 40 (global-base setup and saved work pointer);
 * the 260-byte object deficit confirms a full four-direction path reconstruction,
 * not the matched Y_Misc_PickFollowerDirectionLeftHand dispatch idiom. */









#pragma opt_propagation reset
#undef fStack_20
#undef fStack_1c
#undef fStack_18
#undef fStack_10
#undef fStack_c
#undef fStack_8
#undef fStack_90
#undef fStack_8c
#undef fStack_88


#pragma opt_common_subs reset
#pragma opt_propagation reset

#pragma opt_dead_assignments reset

/* W212: hoisting the first-loop invariants and preserving its distinct one/five
 * values improved nd287 -> nd283 (340 -> 332 bytes).  The remaining offset-0
 * divergence is the combined retail preheader; no window growth was introduced. */
#pragma opt_propagation reset


#pragma opt_lifetimes reset
#pragma opt_propagation reset


// MWCC b210 floor: the mixed-ABI prologue preserves $f14 before $a1/$a2; retail preserves
// $a1, then $a2, then $f14. The remaining body is instruction-identical after relocations.






















// W295: retail reloads row+0x54/row+0x168 for the K_FldFrame_CtlSetPosition call (no CSE from the
// previous call) - three volatile-ordered loads reproduce it; not a scheduling floor.

#pragma opt_dead_assignments reset














#pragma opt_dead_assignments reset



#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset
























// FUN_0045a400
void Y_TimeLimit_Stop(void)
{
    YTimerWork* timeLimit;

    if (gYTimerTask != NULL)
    {
        timeLimit = gYTimerTask->workData;
        timeLimit->transitionFrame = 0;
        timeLimit->state = Y_TIME_LIMIT_STATE_FINISHED;
    }
}


// FUN_0045A430
void Y_TimeLimit_SetFrozen(char frozen)
{
    YTimerWork *work;

    if (gYTimerTask != NULL) {
        work = gYTimerTask->workData;
        work->frozen = frozen;
        if (frozen == '\0') {
            work->lastTickFrame = gFrameCount - work->frozenElapsedFrames;
        } else {
            work->frozenElapsedFrames = gFrameCount - work->lastTickFrame;
        }
    }
}

#pragma push
#pragma opt_propagation off
/* Retail emits six records (base, 0x14, and offsets 0x54 through 0x57);
 * each record reloads rate for its x/y positions and both 4096.0f conversions.
 * The final 0x57 record now uses those independent reads: object 1784/2128
 * (83.8%); the retail-only tail still begins at byte offset 0x6e4. */
#pragma opt_pulloutconstants off
/* Draw the countdown clock (frame, colon and the four digits). Draws the clock face from the sprite set: sprite 0
 * (frame) at (16, 140) scaled by YTimerWork.scale, sprite 0x14 (colon) and the four digit sprites digit[0..3] + 10
 * at fixed offsets. */
// FUN_0045A490
void Y_TimeLimit_DrawClock(void)
{
  YTimerWork* timeLimit;
  MaestroRenderNode* sprite;
  float size;
  float half;
  float baseX;
  float baseY;

  timeLimit = gYTimerTask->workData;
  if (gYTimerTask != NULL) {
    sprite = campD8MakeSprite(NULL, timeLimit->handle, 0);
    sprite->alphaCutoff = (char)timeLimit->spriteVariant;
    size = campD8GetSpriteWidth(sprite);
    half = size / 2.0f;
    baseX = 16.0f - timeLimit->scale * half;
    baseX += campD8GetSpriteWidth(sprite) / 2.0f;
    size = campD8GetSpriteHeight(sprite);
    half = size / 2.0f;
    baseY = 140.0f - timeLimit->scale * half;
    baseY += campD8GetSpriteHeight(sprite) / 2.0f;
    sprite->x = baseX;
    sprite->y = baseY;
    size = 4096.0f * timeLimit->scale;
    sprite->xScale = (u8)size;
    size = 4096.0f * timeLimit->scale;
    sprite->yScale = (u8)size;
    sprite->depth = 5.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sprite = campD8MakeSprite(NULL, timeLimit->handle, 0x14);
    sprite->alphaCutoff = (char)timeLimit->spriteVariant;
    sprite->x = timeLimit->scale * 67.0f + baseX + 0.0f;
    sprite->y = timeLimit->scale * 20.0f + baseY + 0.0f;
    size = 4096.0f * timeLimit->scale;
    sprite->xScale = (u8)size;
    size = 4096.0f * timeLimit->scale;
    sprite->yScale = (u8)size;
    sprite->depth = 4.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sprite = campD8MakeSprite(NULL, timeLimit->handle, timeLimit->digit[0] + 10);
    sprite->alphaCutoff = (char)timeLimit->spriteVariant;
    sprite->x = timeLimit->scale * 8.0f + baseX + 0.0f;
    sprite->y = timeLimit->scale * 20.0f + baseY + 0.0f;
    size = 4096.0f * timeLimit->scale;
    sprite->xScale = (u8)size;
    size = 4096.0f * timeLimit->scale;
    sprite->yScale = (u8)size;
    sprite->depth = 4.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sprite = campD8MakeSprite(NULL, timeLimit->handle, timeLimit->digit[1] + 10);
    sprite->alphaCutoff = (char)timeLimit->spriteVariant;
    sprite->x = timeLimit->scale * 38.0f + baseX + 0.0f;
    sprite->y = timeLimit->scale * 20.0f + baseY + 0.0f;
    size = 4096.0f * timeLimit->scale;
    sprite->xScale = (u8)size;
    size = 4096.0f * timeLimit->scale;
    sprite->yScale = (u8)size;
    sprite->depth = 4.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sprite = campD8MakeSprite(NULL, timeLimit->handle, timeLimit->digit[2] + 10);
    sprite->alphaCutoff = (char)timeLimit->spriteVariant;
    sprite->x = timeLimit->scale * 76.0f + baseX + 0.0f;
    sprite->y = timeLimit->scale * 20.0f + baseY + 0.0f;
    size = 4096.0f * timeLimit->scale;
    sprite->xScale = (u8)size;
    size = 4096.0f * timeLimit->scale;
    sprite->yScale = (u8)size;
    sprite->depth = 4.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sprite = campD8MakeSprite(NULL, timeLimit->handle, timeLimit->digit[3] + 10);
    sprite->alphaCutoff = (char)timeLimit->spriteVariant;
    sprite->x = timeLimit->scale * 106.0f + baseX + 0.0f;
    sprite->y = timeLimit->scale * 20.0f + baseY + 0.0f;
    size = 4096.0f * timeLimit->scale;
    sprite->xScale = (u8)size;
    size = 4096.0f * timeLimit->scale;
    sprite->yScale = (u8)size;
    sprite->depth = 4.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
  }
}

#pragma opt_pulloutconstants reset
#pragma pop
#pragma opt_propagation reset
/* Count the clock down (one second per 30 frames), rebuild its digits and draw the pulsing second marker. While
 * frozen == 0 and seconds != 0: pulsePhase = frames since stopTime; draws the pulsing marker of the current of the
 * nine gYTimerPulseCells (alpha 255 - 255 sin(pi/30 * phase)). */
// FUN_0045ACE0
void Y_TimeLimit_UpdateCountdown(void)
{
    YTimerWork* work;
    YTimerPulseCell* cell;
    MaestroRenderNode* sprite;
    s32 i;
    u32 seconds;
    s8 minutes;
    s8 remainder;

    if (gYTimerTask != NULL) {
        work = gYTimerTask->workData;
        if (gYTimerTask != NULL) {
            if (work->frozen == 0 && work->seconds != 0) {
                work->pulsePhase = gFrameCount - work->lastTickFrame;
            }
            for (i = 0; i < 9; i++) {
                if (work->pulseIndex == i) {
                    cell = &gYTimerPulseCells[i];
                    sprite = campD8MakeSprite(NULL, work->handle, cell->frame);
                    sprite->alphaCutoff = (u8)(255.0f + -255.0f * sinf(0.10471976f * (f32)work->pulsePhase));
                    sprite->x = (f32)cell->x;
                    sprite->y = (f32)cell->y;
                    sprite->depth = 3.0f;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                }
            }
            if (work->frozen == 0 && work->seconds != 0 && work->pulsePhase >= 30) {
                work->lastTickFrame = gFrameCount;
                work->pulseIndex++;
                if (work->pulseIndex >= 9) {
                    work->pulseIndex = 0;
                }
                work->seconds--;
                seconds = work->seconds;
                minutes = seconds / 60;
                remainder = seconds % 60;
                work->digit[0] = minutes / 10;
                work->digit[1] = minutes % 10;
                work->digit[2] = remainder / 10;
                work->digit[3] = remainder % 10;
            }
        }
    }
}

#pragma opt_loop_invariants reset

// FUN_0045AF40
u32 Y_TimeLimit_GetSeconds(void)
{
    if (gYTimerTask == NULL) {
        return 0xffffffff;
    }
    return ((YTimerWork *)gYTimerTask->workData)->seconds;
}

// FUN_0045AF70
void Y_TimeLimit_SetPaused(u8 value)
{
    if (gYTimerTask != NULL) {
        ((YTimerWork *)gYTimerTask->workData)->paused = value;
    }
}

// FUN_0045AF90
u8 yTimeTrackClear(NameTweenState* track)

{
  if (track == NULL) {
    return 1;
  }
  track->current = 0;
  track->count = 0;
  track->frame = 0;
  track->flags = 0;
  track->timer = 0;
  track->total = 0;
  return 0;
}

/* Append a two-dimensional key, clamping duration to one frame and queueing linear (zero rate),
 * decaying (positive rate) or sine (negative rate) motion. */
// FUN_0045AFD0
u32 yTimeTrackAppendKey(NameTweenState* track, s32 startX, s32 startY, s32 endX, s32 endY, f32 rate,
                        u8 delay, u8 hold, s16 durationFrames)
{
    NameTweenState *state;
    NameTweenEntry *entry;
    f32 duration;

    if (track == NULL) {
        return 1;
    }
    state = track;
    if (state->count >= 4) {
        return 2;
    }
    entry = &state->entries[state->count];
    entry->duration = durationFrames;
    if (entry->duration < 1) {
        entry->duration = 1;
    }
    duration = (f32)entry->duration;
    entry->startX = (f32)startX;
    entry->startY = (f32)startY;
    entry->endX = (f32)endX;
    entry->endY = (f32)endY;
    entry->rate = rate;
    if (rate > 0.0f) {
        entry->stepX = rate * (entry->endX - entry->startX);
        entry->stepY = entry->rate * (entry->endY - entry->startY);
    } else if (rate < 0.0f) {
        entry->stepX = entry->startX;
        entry->stepY = entry->startY;
    } else {
        entry->stepX = (entry->endX - entry->startX) / duration;
        entry->stepY = (entry->endY - entry->startY) / duration;
    }
    entry->delay = delay;
    entry->hold = hold;
    if (entry->delay < 0) {
        entry->delay = 0;
    }
    if (entry->hold < 0) {
        entry->hold = 0;
    }
    state->current = 0;
    state->count = state->count + 1;
    state->frame = 0;
    state->timer = 0;
    state->total += entry->duration + entry->delay + entry->hold;
    state->flags |= Y_NAME_TWEEN_ACTIVE;
    state->flags &= ~Y_NAME_TWEEN_FINISHED;
    return 0;
}

/* Advance one frame through delay, interpolation and hold: 2 when finished, 1 while advancing,
 * 0 when inactive, -1 for a null track. */
// FUN_0045B190
u32 yTimeTrackAdvance(NameTweenState* track)
{
    s8 delay;
    s32 endFrame;
    s32 frame;
    NameTweenEntry *entry;
    NameTweenState *state;
    f32 angle;
    f32 start;

    if (track == NULL) {
        return 0xffffffff;
    }
    state = track;
    if ((state->flags & Y_NAME_TWEEN_FINISHED) != 0) {
        return 2;
    }
    if ((state->flags & Y_NAME_TWEEN_ACTIVE) == 0) {
        return 0;
    }
    if ((state->current == 0) && (state->frame == 0)) {
        state->timer = 0;
    }
    entry = &state->entries[state->current];
    delay = entry->delay;
    frame = state->frame;
    if (!(frame < delay)) {
        endFrame = (s32)delay + (s32)entry->duration;
        if (frame < endFrame) {
            if (frame == endFrame + -1) {
                entry->startX = entry->endX;
                entry->startY = entry->endY;
            } else if (entry->rate < 0.0f) {
                angle = (gHalfPi * (f32)(state->frame - (s32)delay)) / (f32)(s32)entry->duration;
                /* Retail adds the 0.0f endpoint first (adda.s 0.0, start) before the madd. */
                start = entry->stepX;
                entry->startX = start + (entry->endX - start) * sinf(angle) + 0.0f;
                start = entry->stepY;
                entry->startY = start + (entry->endY - start) * sinf(angle) + 0.0f;
            } else {
                entry->startX = entry->startX + entry->stepX;
                entry->startY = entry->startY + entry->stepY;
                if (entry->rate > 0.0f) {
                    entry->stepX = entry->rate * (entry->endX - entry->startX);
                    entry->stepY = entry->rate * (entry->endY - entry->startY);
                }
            }
        } else if (!(frame < (entry->hold + endFrame + -1))) {
            endFrame = state->current + 1;
            state->current = endFrame;
            if (!(endFrame < state->count)) {
                state->frame = 0;
                state->timer = 0;
                state->current = state->current + -1;
                state->flags = state->flags | Y_NAME_TWEEN_FINISHED;
                return 2;
            }
            state->frame = 0;
            return 1;
        }
    }
    state->frame = state->frame + 1;
    state->timer = state->timer + 1;
    return 1;
}

// FUN_0045B420
u32 yTimeTrackCurrentKey(NameTweenState* track,f32 *output)
{
  struct Pair2 { f32 x; f32 y; };
  struct Pair2 *key;
  struct Pair2 *pair;

  if ((track == NULL) || (output == (f32 *)0)) {
    return 1;
  }
  if (track->count < 1) {
    return 2;
  }
  key = (struct Pair2 *)&track->entries[track->current];
  pair = (struct Pair2 *)output;
  *pair = *key;
  return 0;
}

// FUN_0045B480
s32 yTimeTrackIsNotDone(NameTweenState* track)

{
  s32 notDone;

  if (track == NULL) {
    notDone = 0;
  }
  else {
    notDone = !((track->flags & Y_NAME_TWEEN_FINISHED) > 0);
  }
  return notDone;
}

// FUN_0045B4B0
s32 yTimeTrackIsIdle(NameTweenState* track)

{
  s32 idle;

  if (track == NULL) {
    idle = 1;
  }
  else {
    idle = !((track->flags & Y_NAME_TWEEN_ACTIVE) > 0);
  }
  return idle;
}

/* Progress 0..1 of a name entry tween track: 1 when finished, 0 when idle, otherwise the position of the track's
 * timer between its first delay and its last hold. */
// FUN_0045B4E0
f32 yTimeTrackProgress(NameTweenState* track)
{
  s32 flags;
  s32 total;
  s32 start;
  s32 endOffset;
  s32 current;
  s32 numerator;
  s32 denominator;
  f32 progress;

  if (track == NULL) {
    return 0.0f;
  }
  flags = track->flags;
  if ((flags & 2) != 0) {
    return 1.0f;
  }
  if ((flags & 1) == 0) {
    return 0.0f;
  }
  total = track->total;
  if (total < 1) {
    return 0.0f;
  }
  start = track->entries[0].delay;
  endOffset = track->entries[track->count - 1].hold;
  current = track->timer;
  if (current < start) {
    return 0.0f;
  }
  if (current >= total - endOffset) {
    return 1.0f;
  }
  numerator = current - start;
  denominator = total - start - endOffset;
  if ((numerator < 1) || (denominator < 1)) {
    return 0.0f;
  }
  progress = (f32)numerator / (f32)denominator;
  if (progress < 0.0f) {
    progress = 0.0f;
  }
  else if (progress > 1.0f) {
    progress = 1.0f;
  }
  return progress;
}

/* Draw one sprite of the name entry sprite set with a scale and alpha (optionally centred). */
// FUN_0045B620
void yTimeLimitDrawScaledSprite(u32 frame, f32 x, f32 y, f32 scaleX, f32 scaleY, u8 alpha, s32 centered)
{
    MaestroRenderNode *sprite;
    f32 width;
    f32 height;
    f32 newWidth;
    f32 newHeight;

    sprite = campD8MakeSprite(NULL, sTimeLimitMaestro, frame);
    sprite->depth = 0.0f;
    sprite->x = x;
    sprite->y = y;
    width = campD8GetSpriteWidth(sprite);
    height = campD8GetSpriteHeight(sprite);
    sprite->alphaCutoff = 0xff - alpha;
    sprite->xScale = (u16)(4096.0f * scaleX);
    sprite->yScale = (u16)(4096.0f * scaleY);
    if (centered == 1) {
        newWidth = campD8GetSpriteWidth(sprite);
        newHeight = campD8GetSpriteHeight(sprite);
        sprite->x = x - ((newWidth - width) + 0.5f) / 2.0f;
        sprite->y = y - ((newHeight - height) + 0.5f) / 2.0f;
    }
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

/* Queue the mode transition key of the name-entry grid: mode 0 holds still, 1 and 2 move the
 * column between the two row positions. */
#pragma push
#pragma opt_propagation off
// FUN_0045B830
void yTimeLimitStartRowTransition(KwlnTask* task, s32 mode)
{
    YNameEntryWork *work;
    s32 x;
    s32 startY;
    s32 endY;

    work = task->workData;
    if (mode == 0) {
        x = 0xed;
        endY = 0x31;
        startY = endY;
    } else if (mode == 1) {
        x = 0xed;
        startY = 0x31;
        endY = 0x1d;
    } else {
        x = 0xed;
        endY = 0x31;
        startY = 0x1d;
    }
    yTimeTrackClear(&work->modeTransition);
    yTimeTrackAppendKey(&work->modeTransition, x, startY, x, endY, -0.4f, 0, 0, 10);
}
#pragma pop

/* Held-direction test of the name grid: the repeat events of the raw and virtual pad, as a 0/1 value. */
static inline s32 nameEntryRepeat(u16 buttons)
{
    s32 pressed = (gPads[HPAD_PORT_1].btn.justPressedRepeat & buttons) != 0;
    if (pressed == 0) {
        pressed = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & buttons) != 0;
    }
    return pressed;
}

/* First-press test: the just-pressed edge of the raw pad or the released edge of the virtual pad. */
static inline s32 nameEntryFirstPress(u16 buttons)
{
    s32 pressed = (gPads[HPAD_PORT_1].btn.justPressed & buttons) != 0;
    if (pressed == 0) {
        pressed = (gPads[HPAD_PORT_1].virtualBtn.justPressed & buttons) != 0;
    }
    return pressed;
}

/* measured: yTimeLimitMoveGridCursor nd 394 -> 0 with opt_loop_invariants (retail hoists the pad and grid bases out of the four scan loops) */
#pragma push
#pragma opt_loop_invariants on
/* Move the name entry grid cursor with the D-pad over the glyph grid (skipping empty cells). Remembers the
 * previous column / row / cell, then for each of the four D-pad directions (repeat events of the raw and virtual
 * pad) steps cursorRow (6 rows) / cursorColumn (20 columns) in gNameEntryGrid skipping cells < 0. */
// FUN_0045B8F0
void yTimeLimitMoveGridCursor(KwlnTask *task)
{
    YNameEntryWork *work;

    work = task->workData;
    work->previousColumn = work->cursorColumn;
    work->previousRow = work->cursorRow;
    work->previousCellIndex = work->cellIndex;
    if (nameEntryRepeat(HPAD_BTN_DOWN)) {
        do {
            work->cursorRow++;
            if (work->cursorRow >= 6) {
                if (nameEntryFirstPress(HPAD_BTN_DOWN)) {
                    work->cursorRow = 0;
                } else {
                    work->cursorRow = work->previousRow;
                }
            }
        } while (gNameEntryGrid[work->cursorRow][work->cursorColumn] < 0);
    }
    if (nameEntryRepeat(HPAD_BTN_UP)) {
        do {
            work->cursorRow--;
            if (work->cursorRow < 0) {
                if (nameEntryFirstPress(HPAD_BTN_UP)) {
                    work->cursorRow = 5;
                } else {
                    work->cursorRow = work->previousRow;
                }
            }
        } while (gNameEntryGrid[work->cursorRow][work->cursorColumn] < 0);
    }
    if (nameEntryRepeat(HPAD_BTN_RIGHT)) {
        do {
            work->cursorColumn++;
            if (work->cursorColumn >= 20) {
                if (nameEntryFirstPress(HPAD_BTN_RIGHT)) {
                    work->cursorColumn = 0;
                } else {
                    work->cursorColumn = work->previousColumn;
                }
            }
        } while (gNameEntryGrid[work->cursorRow][work->cursorColumn] < 0);
    }
    if (nameEntryRepeat(HPAD_BTN_LEFT)) {
        do {
            work->cursorColumn--;
            if (work->cursorColumn < 0) {
                if (nameEntryFirstPress(HPAD_BTN_LEFT)) {
                    work->cursorColumn = 19;
                } else {
                    work->cursorColumn = work->previousColumn;
                }
            }
        } while (gNameEntryGrid[work->cursorRow][work->cursorColumn] < 0);
    }
    work->cellIndex = work->cursorColumn % 5 + work->cursorRow * 5;
    work->cellIndex = work->cellIndex + work->cursorColumn / 5 * 0x1e;
    if (work->cellIndex != work->previousCellIndex) {
        work->changedColumn = work->previousColumn;
        work->changedRow = work->previousRow;
        work->changedCellIndex = work->previousCellIndex;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
}
#pragma pop

// FUN_0045BCB0
void yTimeLimitInsertGlyph(KwlnTask *task, u16 *glyph)
{
    YNameEntryWork *work;

    work = task->workData;
    if (sNameEntryCursor < 0x10) {
        if (sNameEntryCursor < 8) {
            FUN_00524828(&sNameEntryRow0[sNameEntryCursor * 2], glyph, 2);
        } else {
            FUN_00524828(&sNameEntryRow1[(sNameEntryCursor - 8) * 2], glyph, 2);
        }
        sNameEntryCursor++;
        if (sNameEntryCursor >= 0x10) {
            sNameEntryCursor = 0xf;
        } else if (sNameEntryCursor == 8) {
            work->rowTransitionMode = 1;
            yTimeLimitStartRowTransition(task, 1);
        }
    }
}

/* Edit two rows of eight two-byte cells. Circle clears a cell or, on page 0, closes a gap. Cross writes a glyph on
 * pages below 6; L1/R1 move the caret. Start requests confirmation (state 3) only on page 0 with both rows
 * nonblank. */
// FUN_0045BD90
void yTimeLimitUpdateInput(KwlnTask* task)
{
    u16 character[2];
    s32 secondPosition;
    s32 firstPosition;
    s32 position;
    s32 previousPosition;
    s32 nextPosition;
    YNameEntrySlot* slot;
    s32 canInsert;
    s32 canMoveBack;
    s32 canMoveForward;
    s32 operation;
    s32 firstIndex;
    s32 secondIndex;
    s32 hasFirstSuffix;
    s32 secondSuffixIndex;
    s32 firstBlanks;
    s32 secondBlanks;
    s32 firstSuffixIndex;
    s32 hasSecondSuffix;
    s32 buttonIndex;
    s32 firstShiftIndex;
    s32 secondShiftIndex;
    YNameEntryWork* work;
    char* text;
    s32* flash;

    work = task->workData;
    buttonIndex = 0;
    while (buttonIndex < 6) {
        flash = &work->selectionFlash[buttonIndex];
        *flash = 0;
        buttonIndex += 1;
    }
    slot = &work->slot[5];
    slot->status = 0;
    operation = 0;
    if (sNameEntryPage == 0) {
        firstBlanks = 0;
        firstIndex = 0;
        while (firstIndex < 8) {
            if (strncmp("\200\200", sNameEntryRow0 + firstIndex * 2, 2) == 0) {
                firstBlanks += 1;
            }
            firstIndex += 1;
        }
        if (firstBlanks < 8) {
            secondBlanks = 0;
            secondIndex = 0;
            while (secondIndex < 8) {
                if (strncmp("\200\200", sNameEntryRow1 + secondIndex * 2, 2) == 0) {
                    secondBlanks += 1;
                }
                secondIndex += 1;
            }
            if (secondBlanks < 8) {
                operation = 1;
                slot->status = 1;
            }
        }
    }
    if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_START) || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_START)) &&
        operation > 0) {
        work->state = 3;
        work->selectionFlash[5] = 1;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
        return;
    }
    work->slot[3].status = 0;
    slot = &work->slot[0];
    slot->status = 0;
    operation = 0;
    if (sNameEntryPage > 0) {
        operation = 0xa;
    } else if (sNameEntryCursor < 8) {
        if ((strlen(sNameEntryRow0) >> 1) != 0) {
            firstPosition = sNameEntryCursor;
            if (strncmp("\200\200", sNameEntryRow0 + firstPosition * 2, 2) == 0) {
                hasFirstSuffix = 0;
                firstSuffixIndex = firstPosition + 1;
                while (firstSuffixIndex < 8) {
                    if (strncmp("\200\200", sNameEntryRow0 + firstSuffixIndex * 2, 2) != 0) {
                        hasFirstSuffix = 1;
                        break;
                    }
                    firstSuffixIndex += 1;
                }
                if (hasFirstSuffix != 0) {
                    operation = 0x14;
                }
            } else {
                operation = 0x15;
            }
        }
    } else if ((strlen(sNameEntryRow1) >> 1) != 0) {
        secondPosition = sNameEntryCursor - 8;
        if (strncmp("\200\200", sNameEntryRow1 + secondPosition * 2, 2) == 0) {
            hasSecondSuffix = 0;
            secondSuffixIndex = secondPosition + 1;
            while (secondSuffixIndex < 8) {
                if (strncmp("\200\200", sNameEntryRow1 + secondSuffixIndex * 2, 2) != 0) {
                    hasSecondSuffix = 1;
                    break;
                }
                secondSuffixIndex += 1;
            }
            if (hasSecondSuffix != 0) {
                operation = 0x1e;
            }
        } else {
            operation = 0x1f;
        }
    }
    if (operation > 0) {
        slot->status = 1;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE)) {
        switch (operation) {
        case Y_NAME_ERASE_PAGE_CELL:
            position = sNameEntryCursor;
            if (position < 8) {
                FUN_00524828(sNameEntryRow0 + position * 2, "\200\200", 2);
            } else {
                FUN_00524828(sNameEntryRow1 + (position - 8) * 2, "\200\200", 2);
            }
            break;
        case Y_NAME_ERASE_ROW0_SHIFT_LEFT:
            firstShiftIndex = sNameEntryCursor;
            firstShiftIndex += 1;
            text = sNameEntryRow0;
            while (firstShiftIndex < 8) {
                text[firstShiftIndex * 2 - 2] = text[firstShiftIndex * 2];
                text[firstShiftIndex * 2 - 1] = text[firstShiftIndex * 2 + 1];
                firstShiftIndex += 1;
            }
            FUN_00524828(&sNameEntryRow0[14], "\200\200", 2);
            break;
        case Y_NAME_ERASE_ROW0_BLANK_CELL:
            FUN_00524828(sNameEntryRow0 + sNameEntryCursor * 2, "\200\200", 2);
            break;
        case Y_NAME_ERASE_ROW1_SHIFT_LEFT:
            secondShiftIndex = sNameEntryCursor - 8;
            secondShiftIndex += 1;
            text = sNameEntryRow1;
            while (secondShiftIndex < 8) {
                text[secondShiftIndex * 2 - 2] = text[secondShiftIndex * 2];
                text[secondShiftIndex * 2 - 1] = text[secondShiftIndex * 2 + 1];
                secondShiftIndex += 1;
            }
            FUN_00524828(&sNameEntryRow1[14], "\200\200", 2);
            break;
        case Y_NAME_ERASE_ROW1_BLANK_CELL:
            FUN_00524828(sNameEntryRow1 + (sNameEntryCursor - 8) * 2, "\200\200", 2);
            break;
        default:
            operation = 0;
            break;
        }
        if (operation > 0) {
            work->selectionFlash[0] = 1;
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            return;
        }
    }
    slot = &work->slot[1];
    slot->status = 0;
    canInsert = 0;
    if (sNameEntryPage < 6) {
        canInsert = 1;
        slot->status = 1;
    }
    if (nameEntryFirstPress(HPAD_BTN_CROSS) && canInsert > 0) {
        memcpy(character, gNameEntryRowText[work->cursorRow] + work->cursorColumn * 2, 2);
        yTimeLimitInsertGlyph(task, character);
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
        return;
    }
    slot = &work->slot[2];
    slot->status = 0;
    canMoveBack = 0;
    if (sNameEntryCursor > 0) {
        canMoveBack = 1;
        slot->status = 1;
    }
    if (nameEntryFirstPress(HPAD_BTN_L1) && canMoveBack > 0) {
        previousPosition = sNameEntryCursor - 1;
        sNameEntryCursor = previousPosition;
        if (previousPosition == 7) {
            work->rowTransitionMode = 2;
            yTimeLimitStartRowTransition(task, 2);
        }
        work->selectionFlash[2] = 1;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    slot = &work->slot[4];
    slot->status = 0;
    canMoveForward = 0;
    if (sNameEntryCursor < 0xf) {
        canMoveForward = 1;
        slot->status = 1;
    }
    if (nameEntryFirstPress(HPAD_BTN_R1) && canMoveForward > 0) {
        nextPosition = sNameEntryCursor + 1;
        sNameEntryCursor = nextPosition;
        if (nextPosition == 8) {
            work->rowTransitionMode = 1;
            yTimeLimitStartRowTransition(task, 1);
        }
        work->selectionFlash[4] = 1;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    yTimeLimitMoveGridCursor(task);
}
/* Screen position of a name grid column / row: five columns per block, the block origins are 0x1e, 0xb2, 0x146 and 0x1da. */
static inline s32 nameEntryCellX(s32 column)
{
    s32 x;

    x = column % 5 * 27;
    switch (column / 5) {
    case 0:
        x += 0x1e;
        break;
    case 1:
        x += 0xb2;
        break;
    case 2:
        x += 0x146;
        break;
    case 3:
        x += 0x1da;
        break;
    }
    return x;
}

static inline s32 nameEntryCellY(s32 row)
{
    return row * 25 + 0xe5;
}

/* yTimeLimitDrawIdlePulse: the pulse of the name grid cursor (a 60-frame tween started after 90 idle frames on one cell).  No
   pragma: with the track passed as a pointer b210 re-forms `&work->cursorPulse` at each call as retail does; the earlier
   body cast the address to an int, which is kept in a saved register, and compensated with opt_common_subs off. */
// FUN_0045C530
void yTimeLimitDrawIdlePulse(KwlnTask *task)
{
    YNameEntryWork *work;
    s32 row;
    s32 column;
    s32 x;
    s32 y;
    f32 progress;
    f32 scale;
    u8 alpha;

    work = task->workData;
    if (work->state != 1) {
        if (yTimeTrackIsIdle(&work->cursorPulse) == 0) {
            yTimeTrackClear(&work->cursorPulse);
        }
        return;
    }
    if (work->cellIndex == work->previousCellIndex) {
        work->idleFrames++;
        if (work->idleFrames >= 0x5a) {
            work->idleFrames = 0;
            row = work->cursorRow;
            column = work->cursorColumn;
            x = nameEntryCellX(column);
            y = nameEntryCellY(row);
            yTimeTrackClear(&work->cursorPulse);
            yTimeTrackAppendKey(&work->cursorPulse, x, y, x, y, -0.4f, 0, 0, 0x3c);
        }
    } else {
        work->idleFrames = 0;
    }
    if (yTimeTrackIsIdle(&work->cursorPulse) == 0 && yTimeTrackIsNotDone(&work->cursorPulse) != 0) {
        yTimeTrackAdvance(&work->cursorPulse);
        row = work->cursorRow;
        column = work->cursorColumn;
        x = nameEntryCellX(column);
        y = nameEntryCellY(row);
        progress = yTimeTrackProgress(&work->cursorPulse);
        if (progress < 0.5f) {
            alpha = (u8)(255.0f * progress);
            scale = 1.0f + progress;
        } else {
            alpha = (u8)(255.0f * (1.0f - progress));
            scale = 1.0f + (1.0f - progress);
        }
        yTimeLimitDrawScaledSprite(0xf, (f32)(x - 12), (f32)(y - 12), scale, scale, alpha, 1);
    }
}

/* Sprite draws of the name-entry screen: a frame of the screen's sprite sheet at (x, y) with the given opacity.
   Retail passes a never-set register or stack word as the first argument of campD8DrawSprite / campD8DrawSpriteTinted, and a
   different one from call site to call site: $s6 and $s7 in yTimeLimitDrawButton (0x0045ca7c, 0x0045cd40); the incoming $a0,
   $s7 and the words at 0xB4, 0xB0, 0xAC, 0xA8, 0xA4 and 0xA0($sp) in yTimeNameDrawKeyboard (0x0045cedc, 0x0045d010, 0x0045d3a0,
   0x0045d478, 0x0045d548, 0x0045d644, 0x0045d78c, 0x0045d7e8); $s3 and 0xA4($sp) in yTimeNameDrawReveal (0x0045da5c,
   0x0045de8c).  Each draw therefore has its own uninitialised local, which is what an inline wrapper with a local of
   its own expands to; one function-scope local passed by every call is a single saved register (measured on
   yTimeNameDrawReveal: 53 edit instructions that way, 0 with the wrapper).  The callees ignore the argument and allocate the
   node themselves. */
static inline void nameEntryDrawSprite(s32 frame, f32 x, f32 y, u8 alpha)
{
    MaestroRenderNode *sprite;

    campD8DrawSprite(sprite, sTimeLimitMaestro, frame, x, y, 0xff - alpha, 0.0f);
}

static inline void nameEntryDrawSpriteColor(s32 frame, f32 x, f32 y, u8 alpha, u8 red, u8 green, u8 blue)
{
    MaestroRenderNode *sprite;

    campD8DrawSpriteTinted(sprite, sTimeLimitMaestro, frame, x, y, 0xff - alpha, red, green, blue, 0.0f);
}

/* One selection button of the name-entry screen (retail initialiser at 0x006b4e00). */
typedef struct NameEntryButton {
    s32 litFrame;               /* 0x00 sprite of the lit button, also the frame of its press flash */
    s32 frame;                  /* 0x04 sprite of the plain button */
    s32 x;                      /* 0x08 */
    s32 y;                      /* 0x0c */
} NameEntryButton;

/* yTimeLimitDrawButton draws one selection button: sliding in while its status is 3, otherwise the plain button with the lit
   one over it (half strength while the button is unavailable) and the flash of a press. */
#pragma push
/* measured: yTimeLimitDrawButton 35 edit instructions -> 0 with opt_lifetimes (x and y are $s2/$s5 around the slide tween and
   $s5/$s6 around the flash tween: one pair of locals whose live ranges are coloured separately). */
#pragma opt_lifetimes on
// FUN_0045C8C0
void yTimeLimitDrawButton(KwlnTask *task, s32 index)
{
    YNameEntryWork *work = task->workData;
    NameEntryButton buttons[6] = {
        { 2, 8, 0x1b, 0x18c },
        { 3, 9, 0x65, 0x18c },
        { 5, 0xb, 0xd7, 0x18c },
        { 4, 0xa, 0xff, 0x18c },
        { 6, 0xc, 0x165, 0x18c },
        { 7, 0xd, 0x221, 0x18c },
    };
    f32 position[2];
    NameTweenState *slide;
    NameTweenState *flash;
    s16 *status;
    s16 *shown;
    s32 *pressed;
    s32 x;
    s32 y;
    f32 progress;
    f32 scale;
    u8 alpha;

    slide = &work->selection[index].slide;
    flash = &work->selection[index].pulse;
    status = &work->slot[index].status;
    shown = &work->slot[index].shown;
    if (*status == 3) {
        if (*status != *shown) {
            x = buttons[index].x;
            y = buttons[index].y;
            yTimeTrackClear(slide);
            yTimeTrackAppendKey(slide, x, y + 0x1e, x, y, -0.4f, 0, 0, 10);
            *shown = *status;
        }
        yTimeTrackAdvance(slide);
        alpha = (u8)(255.0f * yTimeTrackProgress(slide));
        yTimeTrackCurrentKey(slide, position);
        x = (s32)position[0];
        y = (s32)position[1];
        nameEntryDrawSprite(buttons[index].frame, (f32)x, (f32)y, alpha);
        return;
    }
    pressed = &work->selectionFlash[index];
    if (*pressed != 0) {
        *pressed = 0;
        x = buttons[index].x;
        y = buttons[index].y;
        yTimeTrackClear(flash);
        yTimeTrackAppendKey(flash, x, y, x, y, -0.4f, 0, 0, 10);
    }
    if (yTimeTrackIsIdle(flash) == 0 && yTimeTrackIsNotDone(flash) != 0) {
        yTimeTrackAdvance(flash);
        progress = yTimeTrackProgress(flash);
        alpha = (u8)(128.0f * (1.0f - progress));
        yTimeTrackCurrentKey(flash, position);
        x = (s32)position[0];
        y = (s32)position[1];
        scale = 1.0f + progress / 3.0f;
        yTimeLimitDrawScaledSprite(buttons[index].litFrame, (f32)x, (f32)y, scale, scale, alpha, 1);
    }
    if (*status != *shown) {
        if (*status == 0) {
            x = buttons[index].x;
            y = buttons[index].y;
            yTimeTrackClear(slide);
            yTimeTrackAppendKey(slide, x, y, x, y, -0.4f, 0, 0, 10);
        }
        *shown = *status;
    }
    yTimeTrackAdvance(slide);
    progress = yTimeTrackProgress(slide);
    /* Retail halves the 32-bit conversion and narrows it inside the arm (srl; andi at 0x0045ccec), then narrows the
       joined value again for `alpha` (0x0045cd00). */
    alpha = *shown == 0 ? (u8)((u32)(255.0f * (1.0f - progress)) / 2) : 0xff;
    yTimeTrackCurrentKey(slide, position);
    x = (s32)position[0];
    y = (s32)position[1];
    nameEntryDrawSprite(buttons[index].frame, (f32)x, (f32)y, 0xff);
    nameEntryDrawSprite(buttons[index].litFrame, (f32)x, (f32)y, alpha);
}
#pragma opt_lifetimes reset
#pragma pop

// FUN_0045CDD0
void yTimeNameDrawSelections(KwlnTask *task, s32 mode)
{
    YNameEntryWork *work;
    YNameEntrySlot *slot;
    s32 i;

    work = task->workData;
    if (mode == 0 && work->state != 1) {
        for (i = 0; i < 6; i++) {
            slot = &work->slot[i];
            slot->status = 0;
        }
    }
    yTimeLimitDrawButton(task, 0);
    yTimeLimitDrawButton(task, 1);
    yTimeLimitDrawButton(task, 2);
    yTimeLimitDrawButton(task, 4);
    yTimeLimitDrawButton(task, 5);
}

/* yTimeNameDrawKeyboard draws the name-entry screen while it is in use: the backdrop, the two mode labels, the selection
   buttons, the name fields with their cursor, the 24 cell plates with the highlight of the cursor's block, the cursor,
   the glyph rows and the two names typed so far (Persona 4's yTimeNameDrawKeyboard).  `x` is in turn the screen x of
   the name cursor, of a plate and of the grid cursor, and the grid column in the glyph loop. */
#pragma push
/* measured: yTimeNameDrawKeyboard 40 edit instructions without opt_loop_invariants (the glyph row and its y are formed in the
   column loop's preheader, 0x0045d66c), 36 without opt_lifetimes (the grid column, a later live range of `x`, takes
   $s3 ahead of the row counter), 63 with neither, 0 with both. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0045CE90
void yTimeNameDrawKeyboard(KwlnTask *task)
{
    YNameEntryWork *work;
    YNameEntryWork *fieldWork;
    f32 position[2];
    NameTweenState *cell;
    s32 originX;
    s32 originY;
    s32 selectedBlock;
    s32 previousBlock;
    s32 changedBlock;
    s32 cellIndex;
    s32 rowIndex;
    s32 x;
    s32 glyphX;
    s32 y;
    s32 row;
    s32 column;
    s32 frame;
    u32 firstIndex;
    s32 firstX;
    u32 lastIndex;
    s32 lastX;
    s32 total;
    u32 length;
    s16 character;
    f32 progress;
    u8 alpha;
    u8 inactiveAlpha;
    u8 activeAlpha;
    u8 red;
    u8 green;
    u8 blue;

    work = task->workData;
    nameEntryDrawSprite(0xa4, 0.0f, 0.0f, 0xff);
    yTimeTrackAdvance(&work->modeTransition);
    alpha = (u8)(255.0f * yTimeTrackProgress(&work->modeTransition));
    yTimeTrackCurrentKey(&work->modeTransition, position);
    originX = (s32)position[0];
    originY = (s32)position[1];
    /* No arm for any other value: retail's last test (bne at 0x0045cfc8) goes on to the draws with $s3/$s2 as they
       were on entry. */
    if (work->rowTransitionMode == 0) {
        inactiveAlpha = alpha;
        activeAlpha = 0;
    } else if (work->rowTransitionMode == 1) {
        inactiveAlpha = (0xff - alpha) >> 2;
        activeAlpha = alpha;
    } else if (work->rowTransitionMode == 2) {
        inactiveAlpha = alpha;
        activeAlpha = (0xff - alpha) >> 2;
    }
    nameEntryDrawSprite(0x13, (f32)originX, (f32)originY, inactiveAlpha);
    nameEntryDrawSprite(0x11, (f32)(originX + 0x69), (f32)originY, inactiveAlpha);
    nameEntryDrawSprite(0x13, (f32)originX, (f32)(originY + 0x14), activeAlpha);
    nameEntryDrawSprite(0x12, (f32)(originX + 0x69), (f32)(originY + 0x14), activeAlpha);
    yTimeNameDrawSelections(task, 0);
    if (work->rowTransitionMode != 0) {
        alpha = 0xff;
    }
    /* Retail loads the task's work again for the name fields (0x0045d0fc, tested at 0x0045d19c) and keeps both. */
    fieldWork = task->workData;
    nameEntryDrawSprite(0x17, 229.0f, 150.0f, alpha);
    nameEntryDrawSprite(0x17, 229.0f, 182.0f, alpha);
    nameEntryDrawSpriteColor(0x1d, 412.0f, 179.0f, alpha, 0x33, 0x3a, 0x4a);
    if (fieldWork->state != Y_NAME_ENTRY_CONFIRM_AND_EXIT) {
        if (sNameEntryCursor < 8) {
            x = sNameEntryCursor * 0x1c + 0xe3;
            y = 0x97;
        } else {
            x = (sNameEntryCursor - 8) * 0x1c + 0xe3;
            y = 0xb7;
        }
        nameEntryDrawSprite(0x18, (f32)x, (f32)y, alpha);
    }
    alpha = (u8)(255.0f * yTimeTrackProgress(&work->rowOrigin));
    yTimeTrackCurrentKey(&work->rowOrigin, position);
    nameEntryDrawSprite(0, 4.0f, (f32)(s32)position[1], alpha);
    nameEntryDrawSprite(1, (f32)0x141, (f32)(s32)position[1], alpha);
    selectedBlock = work->cellIndex / 5;
    previousBlock = work->previousCellIndex / 5;
    changedBlock = work->changedCellIndex / 5;
    for (cellIndex = 0; cellIndex < 0x18; cellIndex++) {
        x = cellIndex / 6 * 0x94 + 0x1b;
        y = cellIndex % 6 * 25 + 0xe5;
        nameEntryDrawSprite(0x1b, (f32)x, (f32)y, 0xff);
        if (work->state != Y_NAME_ENTRY_CONFIRM_AND_EXIT) {
            if (selectedBlock != previousBlock && cellIndex == changedBlock) {
                cell = &work->cells[cellIndex];
                yTimeTrackClear(cell);
                yTimeTrackAppendKey(cell, 0, 0, 0, 0, -0.4f, 0, 0, 0x14);
            }
            cell = &work->cells[cellIndex];
            yTimeTrackAdvance(cell);
            if (cellIndex == selectedBlock) {
                nameEntryDrawSprite(0x1c, (f32)x, (f32)y, 0xff);
            } else if (yTimeTrackIsNotDone(cell) != 0) {
                progress = yTimeTrackProgress(cell);
                alpha = (u8)(255.0f * (1.0f - progress));
                nameEntryDrawSprite(0x1c, (f32)x, (f32)y, alpha);
            }
        }
    }
    yTimeLimitDrawIdlePulse(task);
    if (work->state != Y_NAME_ENTRY_CONFIRM_AND_EXIT) {
        row = work->cursorRow;
        column = work->cursorColumn;
        x = nameEntryCellX(column);
        y = nameEntryCellY(row);
        nameEntryDrawSprite(0xf, (f32)(x - 12), (f32)(y - 12), 0xff);
    }
    for (rowIndex = 0; rowIndex < 6; rowIndex++) {
        for (x = 0; x < 0x14; x++) {
            character = gNameEntryGrid[rowIndex][x];
            if (character >= 0) {
                frame = character + 0x20;
                glyphX = nameEntryCellX(x);
                red = 0x2e;
                green = 0x3c;
                blue = 0x44;
                if (work->state != Y_NAME_ENTRY_CONFIRM_AND_EXIT && x == work->cursorColumn && rowIndex == work->cursorRow) {
                    red = 0xe0;
                    green = 0xe0;
                    blue = 0xe0;
                }
                nameEntryDrawSpriteColor(frame, (f32)glyphX, (f32)nameEntryCellY(rowIndex), 0xe6, red, green, blue);
            }
        }
    }
    if (work->state == Y_NAME_ENTRY_CONFIRM_AND_EXIT && work->transitionStarted == 0) {
        nameEntryDrawSprite(0xac, 0.0f, 102.0f, 0xff);
    }
    /* The widths the font returns are summed and the sum is never read (addu $s1,$s1,$v0 at 0x0045d894 and
       0x0045d93c). */
    if ((strlen(sNameEntryRow0) >> 1) != 0) {
        length = strlen(sNameEntryRow0) >> 1;
        total = 0;
        firstX = 0xe6;
        for (firstIndex = 0; firstIndex < length; firstIndex++) {
            FUN_00524828(gNameEntryGlyphText, sNameEntryRow0 + firstIndex * 2, 2);
            total += frFontDrawText(firstX, 0x79, 0.0f, 0xffffffff, 5, 0, gNameEntryGlyphText, 0, 0);
            firstX += 0x1c;
        }
    }
    if ((strlen(sNameEntryRow1) >> 1) != 0) {
        length = strlen(sNameEntryRow1) >> 1;
        total = 0;
        lastX = 0xe6;
        for (lastIndex = 0; lastIndex < length; lastIndex++) {
            FUN_00524828(gNameEntryGlyphText, sNameEntryRow1 + lastIndex * 2, 2);
            total += frFontDrawText(lastX, 0x99, 0.0f, 0xffffffff, 5, 0, gNameEntryGlyphText, 0, 0);
            lastX += 0x1c;
        }
    }
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop

/* yTimeNameDrawReveal draws the staged reveal of the name-entry screen: the backdrop, the two frame halves, the 24 cell
   plates and then the glyph rows (Persona 4's yTimeNameDrawReveal).  `x` is the plate's screen x in the plate loop and
   the grid column in the glyph loop; `y` is the screen y in both. */
#pragma push
/* measured: yTimeNameDrawReveal 68 edit instructions without opt_loop_invariants (the glyph row base and the row's y are
   formed in the column loop's preheader, 0x0045dd10), 16 without opt_lifetimes (the column counter, a second live range
   of `x`, is coloured ahead of the row's track address: $s1/$s2/$s3), 0 with both. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Draw the staged reveal of the name entry screen. Draws the name entry screen's intro by stage (0 backdrop tween,
 * 1 the row origin sprites, 2+ the cell plates and glyphs) from the reveal tweens yTimeNameRevealBackground /
 * Origin / Rows. */
// FUN_0045D990
void yTimeNameDrawReveal(KwlnTask *task, s32 stage)
{
    YNameEntryWork *work;
    f32 position[2];
    NameTweenState *cell;
    s32 cellIndex;
    s32 rowIndex;
    s32 x;
    s32 glyphX;
    s32 y;
    s32 frame;
    s16 character;
    f32 progress;
    u8 alpha;

    work = task->workData;
    if (stage >= 0 && yTimeTrackIsIdle(&work->background) == 0) {
        alpha = (u8)(255.0f * yTimeTrackProgress(&work->background));
        nameEntryDrawSprite(0xa4, 0.0f, 0.0f, alpha);
    }
    if (stage > 0) {
        yTimeNameDrawSelections(task, 1);
        if (yTimeTrackIsIdle(&work->rowOrigin) == 0) {
            yTimeTrackCurrentKey(&work->rowOrigin, position);
            alpha = (u8)(255.0f * yTimeTrackProgress(&work->rowOrigin));
            nameEntryDrawSprite(0, 4.0f, (f32)(s32)position[1], alpha);
            nameEntryDrawSprite(1, (f32)0x141, (f32)(s32)position[1], alpha);
        }
    }
    if (stage >= 2) {
        for (cellIndex = 0; cellIndex < 0x18; cellIndex++) {
            cell = &work->cells[cellIndex];
            if (yTimeTrackIsIdle(cell) == 0) {
                progress = yTimeTrackProgress(cell);
                x = cellIndex / 6 * 0x94 + 0x1b;
                y = cellIndex % 6 * 25 + 0xe5;
                alpha = (u8)(255.0f * progress);
                nameEntryDrawSprite(0x1b, (f32)x, (f32)y, alpha);
            }
        }
    }
    if (stage >= 2) {
        for (rowIndex = 0; rowIndex < 6; rowIndex++) {
            if (yTimeTrackIsIdle(&work->rows[rowIndex]) == 0) {
                for (x = 0; x < 0x14; x++) {
                    character = gNameEntryGrid[rowIndex][x];
                    if (character >= 0) {
                        frame = character + 0x20;
                        glyphX = nameEntryCellX(x);
                        y = nameEntryCellY(rowIndex);
                        alpha = (u8)(230.0f * yTimeTrackProgress(&work->rows[rowIndex]));
                        yTimeTrackCurrentKey(&work->rows[rowIndex], position);
                        y += (s32)position[1];
                        nameEntryDrawSpriteColor(frame, (f32)glyphX, (f32)y, alpha, 0x2e, 0x3c, 0x44);
                    }
                }
            }
        }
    }
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop

extern BmdHeader sNameEntryMessageBmd;

/* Open the name confirmation message window (sNameEntryMessageBmd), run it until it closes and return the answer
 * index of the choice (0 = Yes, 1 = No); -1 while it is open. */
// FUN_0045DF00
u32 yTimeNameConfirm(KwlnTask *task)
{
    YNameEntryWork *work;

    work = task->workData;
    switch (work->mode) {
    case 0:
        sMesAnimCache = 0;
        fclDestroyMessage();
        nmMesWindowOpenCurrent(&sNameEntryMessageBmd);
        nmMesWindowRequestCurrentMessage(1);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        work->mode = 1;
        break;
    case 1:
        if (nmMesWindowCurrentOpenState()) {
            nmMesWindowUpdateCurrentAndRelease();
            if (nmMesWindowLatchChoice() == 0) {
                sMesAnimCache = nmMesWindowGetCurrentCursor();
            }
        } else {
            work->mode = 2;
        }
        break;
    case 2:
        fclDestroyMessage();
        work->mode = 0;
        return sMesAnimCache;
    default:
        break;
    }
    return 0xffffffff;
}
/* measured: with common-subexpression elimination on, the track address work + 0x178 is held
 * in a saved register; retail forms it again at every call. */
#pragma push
#pragma opt_common_subs off
/* Start and advance the background fade-in tween; 1 once it has finished. */
// FUN_0045E010
s32 yTimeNameRevealBackground(KwlnTask *task)
{
    YNameEntryWork *work;

    work = task->workData;
    if (work->transitionStarted == 0) {
        yTimeTrackClear(&work->background);
        yTimeTrackAppendKey(&work->background, 0, 0, 0, 0, -0.4f, 0, 10, 20);
        work->transitionStarted = 1;
    }
    yTimeTrackAdvance(&work->background);
    if (yTimeTrackIsNotDone(&work->background) == 0) {
        work->transitionStarted = 0;
        return 1;
    }
    return 0;
}

#pragma opt_propagation off
/* Start and advance the tween that slides the row origin into place; 1 once it has finished. */
// FUN_0045E0C0
s32 yTimeNameRevealOrigin(KwlnTask *task)
{
    YNameEntryWork *work;
    NameTweenState* track;
    s32 x;

    work = task->workData;
    if (work->transitionStarted == 0) {
        yTimeTrackClear(&work->rowOrigin);
        track = &work->rowOrigin;
        x = 4;
        yTimeTrackAppendKey(track, x, 227, x, 197, -0.4f, 0, 0, 10);
        work->transitionStarted = 1;
    }
    yTimeTrackAdvance(&work->rowOrigin);
    if (yTimeTrackIsNotDone(&work->rowOrigin) == 0) {
        work->transitionStarted = 0;
        return 1;
    }
    return 0;
}
#pragma opt_propagation reset
#pragma pop

#pragma push
/* Removing this loses FUN_0045E170 (MATCH nd0 -> MISMATCH nd117) - measured. */
#pragma opt_common_subs off
#pragma opt_propagation off
/* Stagger the reveal of the name grid: every six frames start one row and its four column cells,
 * advance every active cell and row tween, and finish once all six rows have settled. */
// FUN_0045E170
s32 yTimeNameRevealRows(KwlnTask *task)
{
    YNameEntryWork *work;
    s32 columnIndex;
    s32 cellIndex;
    s32 finishedRows;
    s32 rowIndex;
    NameTweenState *newCell;
    NameTweenState *cell;
    NameTweenState *row;

    work = task->workData;
    if (work->transitionStarted == 0) {
        sRowIndex = 0;
        work->transitionStarted = 1;
    }
    if ((sRowIndex < 6) && (work->timer % 6 == 0)) {
        for (columnIndex = 0; columnIndex < 4; columnIndex++) {
            newCell = &work->cells[sRowIndex + columnIndex * 6];
            yTimeTrackClear(newCell);
            yTimeTrackAppendKey(newCell, 0, 0, 0, 0, -0.4f, 0, 0, 6);
        }
        yTimeTrackAppendKey(&work->rows[sRowIndex], 0, -2, 0, 0, -0.4f, 0, 0, 12);
        sRowIndex++;
    }
    for (cellIndex = 0; cellIndex < 24; cellIndex++) {
        cell = &work->cells[cellIndex];
        if (yTimeTrackIsIdle(cell) == 0) {
            yTimeTrackAdvance(cell);
        }
    }
    finishedRows = 0;
    for (rowIndex = 0; rowIndex < 6; rowIndex++) {
        if (yTimeTrackIsIdle(&work->rows[rowIndex]) == 0) {
            row = &work->rows[rowIndex];
            yTimeTrackAdvance(row);
            if (yTimeTrackIsNotDone(row) == 0) {
                finishedRows++;
            }
        }
    }
    if (finishedRows == 6) {
        work->transitionStarted = 0;
        work->timer = 0;
        return 1;
    }
    work->timer = work->timer + 1;
    return 0;
}

#pragma pop
#pragma opt_common_subs reset
typedef s32 (*YNameEntryRevealFunc)(KwlnTask* task);
/* Retail callback table at 0x006b4e60, in reveal order. */
static YNameEntryRevealFunc gNameEntryReveal[3] = {
    yTimeNameRevealBackground, yTimeNameRevealOrigin, yTimeNameRevealRows
};

#pragma push
/* measured: Y_TimeLimit_UpdateMNameKeyProcTask nd 593 -> 0; reuse the phase constant when initializing the six slots. */
#pragma opt_loop_invariants on
/* Update callback of the 'M_Name_KeyProc' task (the hero name entry screen): 0 sets up the six button statuses, 1
 * plays the three reveal tweens, 2 runs input and drawing; on START it asks for confirmation (yTimeNameConfirm),
 * stores the name with datSetHeroNameParts, fades out the BGM and the screen, 3 ends. */
// FUN_0045E3E0
void* Y_TimeLimit_UpdateMNameKeyProcTask(KwlnTask* task)
{
    YNameEntryWork* work;
    s32 slot;
    s32 firstOffset;
    s32 lastOffset;
    s32 nextState;
    u32 answer;
    u8 alpha;

    work = task->workData;
    if (sTimeLimitMaestro == NULL) {
        return KWLNTASK_CONTINUE;
    }

    switch (work->phase) {
    case 0:
        for (slot = 0; slot < 6; slot++) {
            YNameEntrySlot* selection = &work->slot[slot];
            selection->status = 3;
            selection->shown = 0;
        }
        work->unused0000 = 0;
        work->state = 0;
        work->phase = 1;
        break;
    case 1:
        if (work->transitionStep < 3 && gNameEntryReveal[work->transitionStep](task) == 1) {
            work->transitionStep++;
        }
        yTimeNameDrawReveal(task, work->transitionStep);
        if (work->transitionStep >= 3) {
            work->transitionStep = 0;
            work->transitionStarted = 0;
            work->timer = 0;
            work->state = 1;
            work->phase = 2;
            work->rowTransitionMode = 0;
            yTimeLimitStartRowTransition(task, 0);
        }
        break;
    case 2:
        if (work->state == 1) {
            yTimeLimitUpdateInput(task);
            nextState = work->state;
            if (nextState != 2 && nextState == 3) {
                work->transitionStarted = 0;
                work->mode = 0;
            }
        } else if (work->state == Y_NAME_ENTRY_CONFIRM_AND_EXIT) {
            if (work->transitionStarted == 0) {
                answer = yTimeNameConfirm(task);
                if (answer == 0) {
                    firstOffset = 14;
                    while (strncmp("\200\200", sNameEntryRow0 + firstOffset, 2) == 0) {
                        char* glyph = sNameEntryRow0 + firstOffset;
                        glyph[0] = '\0';
                        glyph[1] = '\0';
                        firstOffset -= 2;
                        if (firstOffset < 0) {
                            break;
                        }
                    }
                    lastOffset = 14;
                    while (strncmp("\200\200", sNameEntryRow1 + lastOffset, 2) == 0) {
                        char* glyph = sNameEntryRow1 + lastOffset;
                        glyph[0] = '\0';
                        glyph[1] = '\0';
                        lastOffset -= 2;
                        if (lastOffset < 0) {
                            break;
                        }
                    }
                    datSetHeroNameParts(sNameEntryRow0, sNameEntryRow1);
                    work->timer = 0;
                    work->transitionStarted = 1;
                } else if (answer == 1) {
                    work->state = 1;
                }
            } else {
                if (work->timer == 0) {
                    H_Snd_StopBgmFade(30);
                }
                if (work->timer >= 30) {
                    work->timer = 0;
                    work->phase = 3;
                    break;
                }
                work->timer++;
            }
        }
        yTimeNameDrawKeyboard(task);
        if (work->state == Y_NAME_ENTRY_CONFIRM_AND_EXIT && work->transitionStarted == 1) {
            alpha = (u8)((255.0f * (f32)work->timer) / 30.0f);
            H_Maestro_DrawFilledRect(0.0f, alpha, 0.0f, 0.0f, 640, 480);
        }
        break;
    case 3:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

#pragma opt_lifetimes reset
// FUN_0045E7B0
void Y_TimeLimit_DestroyMNameKeyProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}













// FUN_0045E7E0
void yTimeLimitReset(void)
{
    s32 i;

    sNameEntryUnused2A[0] = 0;
    sNameEntryUnused2B[0] = 0;
    sNameEntryUnused2C[0] = 0;
    sTimeLimitMaestro = NULL;
    memset(sNameEntryRow0, 0, 0x12);
    memset(sNameEntryRow1, 0, 0x12);
    for (i = 0; i < 8; i = i + 1) {
        strcat(sNameEntryRow0, "\200\200");
    }
    for (i = 0; i < 8; i = i + 1) {
        strcat(sNameEntryRow1, "\200\200");
    }
    sNameEntryPage = 0;
    sNameEntryCursor = 0;
    sNameEntryUnused = 0;
}


/* Update callback of the 'M_NameEntry' launcher task: resets the name entry state and starts the BGM, loads
 * camp/i_nameent01.spr, creates the 'M_Name_KeyProc' screen task and waits until it has ended. */
// FUN_0045E8C0
void *Y_TimeLimit_UpdateMNameEntryTask(KwlnTask *task)
{
    YNameEntryLauncher *work;
    YNameEntryWork *screen;
    KwlnTask *screenTask;

    work = task->workData;
    switch (work->phase) {
    case 0:
        yTimeLimitReset();
        work->phase = 1;
        hsndQueueSound(HSND_BGM_MISTIC, 0x1e);
        break;
    case 1:
        work->maestro = campD8LoadSpritePack("camp/i_nameent01.spr");
        work->phase = 2;
        break;
    case Y_NAME_LAUNCH_WAIT_PACK_AND_CREATE_SCREEN:
        if (campD8IsSpritePackLoaded(&work->maestro->state) == 1) {
            sTimeLimitMaestro = work->maestro;
            screen = RwCalloc(1, sizeof(YNameEntryWork), rwMEMHINTDUR_GLOBAL);
            if (screen == NULL) {
                screenTask = NULL;
            } else {
                memset(screen, 0, sizeof(YNameEntryWork));
                screenTask = kwlnTaskCreateWithAutoPriority(task, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "M_Name_KeyProc",
                                                            Y_TimeLimit_UpdateMNameKeyProcTask,
                                                            Y_TimeLimit_DestroyMNameKeyProcTask, screen);
            }
            work->screen = screenTask;
            work->phase = 3;
        }
        break;
    case Y_NAME_LAUNCH_CLEAR_UNUSED:
        work->unused000c = 0;
        work->phase = 5;
        break;
    case Y_NAME_LAUNCH_WAIT_SCREEN_END:
        if (kwlnTaskGetState(work->screen) == KWLNTASK_STATE_DESTROY || kwlnTaskGetState(work->screen) == 0) {
            work->screen = NULL;
            work->phase = 6;
        }
        break;
    case Y_NAME_LAUNCH_STOP:
        sTimeLimitMaestro = NULL;
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0045EA80
void Y_TimeLimit_DestroyMNameEntryTask(KwlnTask *task)
{
    YNameEntryLauncher *work;

    work = task->workData;
    if (work->maestro != NULL) {
        campD8FreeSpritePack(work->maestro);
        work->maestro = NULL;
    }
    RwFree(work);
    H_Snd_StopBgm();
    datSetFlag(FLG_HIDE_DATE_HUD, 0);
}

// FUN_0045EAF0
u32 Y_TimeLimit_CreateMNameEntryTask(void)
{
    YNameEntryLauncher *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YNameEntryLauncher), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        memset(work, 0, sizeof(YNameEntryLauncher));
        task = kwlnTaskCreate(NULL, "M_NameEntry", KWLN_PRIO_2D_DRAW_PRE_END_PLUS_25, Y_TimeLimit_UpdateMNameEntryTask, Y_TimeLimit_DestroyMNameEntryTask, work);
        datSetFlag(FLG_HIDE_DATE_HUD, 1);
    }
    sTimeLimitTask = task;
    return 1;
}

// FUN_0045EBA0
u32 Y_TimeLimit_IsMNameEntryDone(void)
{
    if (sTimeLimitTask == NULL) {
        return 1;
    }
    if (kwlnTaskGetState(sTimeLimitTask) == KWLNTASK_STATE_DESTROY) {
        sTimeLimitTask = NULL;
        return 1;
    }
    return 0;
}

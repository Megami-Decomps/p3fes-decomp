#ifndef MDL_CUE_TYPES_H
#define MDL_CUE_TYPES_H

#include "type.h"

/* Voice cue allocated (0x20 bytes, zeroed) by mdlCueOwnerRequestFile; `channel` holds the cache slot picked by
 * mdlFileSelectCacheSlot or the stream handle. */
typedef struct MdlCue {
    s32 channel; /* mode 1: copy of the loaded file; mode 2: the cache slot, whose low half is the sound slot */
    s32 references; /* +0x04 */
    u16 type; /* +0x08 */
    u16 id; /* +0x0A */
    u16 mode; /* +0x0C */
    u16 flags; /* +0x0E: 1 = playing, 2 = requested, 4 = ramping */
    struct HCdvd *request; /* +0x10 */
    u8 pad14[0xC];
} MdlCue;

/* Cue owner embedded in the model (Model.runtimeData); the two delay counters schedule the cue's
 * start and its ramp. */
typedef struct MdlCueOwner {
    MdlCue *cue; /* +0x00 */
    s16 slot; /* +0x04. Slot of the last cue request */
    u16 flags; /* +0x06 */
    s16 startType; /* +0x08 */
    s16 startId; /* +0x0A */
    s16 startDelay; /* +0x0C, -1 = idle */
    u8 pad0e[2];
    void *startData; /* +0x10 */
    s16 rampFrom; /* +0x14 */
    s16 rampTo; /* +0x16 */
    s16 rampTime; /* +0x18 */
    s16 rampFlags; /* +0x1A */
    s16 rampDelay; /* +0x1C, -1 = idle, -2 = cancel */
    s16 rampActive; /* +0x1E */
} MdlCueOwner;

/* One cue row of the animation sound tables: up to three candidate sound ids (-1 = unused) chosen at random, a start delay, and the ramp
 * the cue plays with (flags -1 = none: bits 16..27 are the ramp time, 0x20000000/0x40000000/0x2000 pick where it ramps from). */
typedef struct MdlCueRow
{
    s8 ids[3];     // 0x00
    s8 delay;      // 0x03
    s32 flags;     // 0x04
    s8 rampDelay;  // 0x08
    u8 pad09[3];
} MdlCueRow;
extern MdlCueRow gMdlWeaponCueRows[][26]; /* per held weapon type */
extern MdlCueRow gMdlVoiceCueRows[][23];  /* per battle voice character; the second set is used once its flag is unlocked */
extern MdlCueRow gMdlEnemyCueRows[][19];  /* per enemy */
extern s32 gMdlVoiceUnlockFlags[];        /* unlock flag of each battle voice character */

#endif

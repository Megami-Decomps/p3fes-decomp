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
    u16 flags; /* +0x0E: MDL_CUE_* readiness and bank flags */
    struct HCdvd *request; /* +0x10 */
    u8 pad14[0xC];
} MdlCue;

/* Independent delays for memory stream and SPU requests. The ramp fields supply sdkSndStartStream(bank, cue
 * slot, set, sequence); rampActive records the bank to stop. */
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

/* Animation stream IDs and delayed SPU requests are independent. Flags -1 schedule cancellation. Otherwise
 * bits 16..27 give the set and the signed low half gives the sequence, including 0x2000. Bank: 0x20000000
 * selects 0; otherwise mode 1 uses 1. Mode 2 next tests 0x40000000 for 1 then 0x2000 for the cached channel,
 * otherwise retaining the bank. */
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

/* Mode 2 cue channels select bank cache entries. Mode 1 stores a file pointer. */
typedef enum MdlCueBank
{
    MDL_CUE_BANK_CACHE_0 = 3,
    MDL_CUE_BANK_CACHE_1 = 4,
    MDL_CUE_BANK_CACHE_2 = 5
} MdlCueBank;

/* MdlCue.flags track readiness and loading, not playback or owner state. */
#define MDL_CUE_READY             0x1
#define MDL_CUE_REQUESTED         0x2
#define MDL_CUE_BANK_READY        0x4
#define MDL_CUE_BANK_LOAD_STARTED 0x8

/* MdlCueOwner.flags, not the cue load state in MdlCue.flags. */
typedef enum MdlCueOwnerFlag
{
    MDL_CUE_OWNER_ENABLE_ANIM_CUES = 0x10,
    MDL_CUE_OWNER_ENABLE_START_IDS = 0x20
} MdlCueOwnerFlag;

#define MDL_CUE_ROW_USE_CACHED_BANK 0x2000
#define MDL_CUE_ROW_USE_BATTLE_BANK 0x40000000 // Provisional name: Battle is inferred from bank 1; no enemy override row was seen.
#define MDL_CUE_ROW_USE_COMMON_BANK 0x20000000 // Provisional name: Common is inferred from bank 0; no enemy override row was seen.

#endif

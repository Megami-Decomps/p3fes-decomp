#ifndef MDL_CUE_TYPES_H
#define MDL_CUE_TYPES_H

#include "type.h"

/* Voice cue allocated (0x20 bytes, zeroed) by mdlCueOwnerRequestFile; fileDataOrBankSlot is the discriminated
 * result of the request: a pointer to the copied file data (mode 1) or the bank cache slot picked by
 * mdlCueSelectBankSlot (mode 2). */
typedef struct MdlCue {
    s32 fileDataOrBankSlot; /* mode 1: copy of the loaded file; mode 2: the cache slot, whose low half is the sound slot */
    s32 references; /* +0x04 */
    u16 type; /* +0x08 */
    u16 id; /* +0x0A */
    u16 mode; /* +0x0C */
    u16 flags; /* +0x0E: MDL_CUE_* readiness and bank flags */
    struct HCdvd *request; /* +0x10 */
    u8 pad14[0xC];
} MdlCue;

/* Independent delays for memory stream and SPU requests. The se* fields supply H_Snd_PlaySeCue(bank, cue
 * slot, set, sequence); lastSeBankSlot records the bank of the last request that was fired (the cue to stop). */
typedef struct MdlCueOwner {
    MdlCue *cue; /* +0x00 */
    s16 lastCueAnimId; /* +0x04. Animation id of the last cue request queued (not proof that audio played) */
    u16 flags; /* +0x06 */
    s16 streamChannel; /* +0x08 */
    s16 startId; /* +0x0A */
    s16 startDelay; /* +0x0C, -1 = idle */
    u8 pad0e[2];
    void *startData; /* +0x10 */
    s16 seBankSlot; /* +0x14 */
    s16 seCueSlot; /* +0x16 */
    s16 seSetNumber; /* +0x18 */
    s16 seSequenceNumber; /* +0x1A */
    s16 seCueDelay; /* +0x1C, -1 = idle, -2 = cancel */
    s16 lastSeBankSlot; /* +0x1E */
} MdlCueOwner;

/* Animation stream IDs and delayed SPU requests are independent. Flags -1 schedule cancellation. Otherwise
 * bits 16..27 give the set and the signed low half gives the sequence, including 0x2000. Bank: 0x20000000
 * selects 0; otherwise mode 1 uses 1. Mode 2 next tests 0x40000000 for 1 then 0x2000 for the cached channel,
 * otherwise retaining the bank. */
typedef struct MdlCueRow
{
    s8 ids[3];     // 0x00
    s8 delay;      // 0x03
    s32 packedSeCue;     // 0x04
    s8 seCueDelay;  // 0x08
    u8 pad09[3];
} MdlCueRow;
extern MdlCueRow gMdlWeaponCueRows[][26]; /* per held weapon type */
extern MdlCueRow gMdlVoiceCueRows[][23];  /* per battle voice character; the second set (rows + 7) is used once its unlock flag is set, and for eligible non-hero voices also in scenario mode without reading that flag (a flag of -1 does not unlock it) */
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
#define MDL_CUE_ROW_USE_SPU_BSE_BANK 0x40000000
#define MDL_CUE_ROW_USE_COMMON_BANK 0x20000000

#endif

#ifndef MAIN_BATTLE_CMD_BP_LIST_H
#define MAIN_BATTLE_CMD_BP_LIST_H

#include "type.h"
#include "Main/Battle/Cmd/bas_main.h"

/* Indices in the list sound table, not sound IDs. */
typedef enum BpListSoundSlot
{
    BPLIST_SOUND_PAGE_DOWN = 3,
    BPLIST_SOUND_WRAP_TO_FIRST = 4,
    BPLIST_SOUND_WRAP_TO_LAST = 5,
    BPLIST_SOUND_PAGE_UP = 7
} BpListSoundSlot;

/* One navigation sound, passed to H_Snd_PlaySeCue: bank, cue slot (index into the sound cue table), set number and sequence number (the cursor and page cues use sequence 0 or 5). */
typedef struct BpListSound
{
    u8 bank;
    u8 cueSlot;
    u8 setNumber;
    u8 sequenceNumber;
} BpListSound;

/* Cursor state and the sound requests for its eight navigation operations. */
typedef struct BpListWork
{
    u32 flags;           // 0x00
    s32 scroll;          // 0x04
    s32 shown;           // 0x08
    s32 selected;        // 0x0c
    s32 total;           // 0x10
    BpListSound sounds[8]; // 0x14
} BpListWork;

/* BpListWork.flags */
#define BPLIST_FLAG_SELECTION_CHANGED 0x1
#define BPLIST_FLAG_WAIT_DIRECTION_RELEASE 0x2
#define BPLIST_FLAG_SOUND 4 /* bpListPlaySound plays sounds[mode] only while it is set */

typedef char BpListWorkSizeCheck[(sizeof(BpListWork) == 0x34) ? 1 : -1];

void bpListUpdate(BpListWork* state);

/* bas_main.c's work: basInit stores it in gBasMainWork, basShutdown clears it. */
void basInit(BasWork* work);
void basShutdown(void);

#endif

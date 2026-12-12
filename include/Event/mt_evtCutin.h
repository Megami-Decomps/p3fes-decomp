#ifndef MT_EVTCUTIN_H
#define MT_EVTCUTIN_H

#include "Utils.h"

// 12 bytes (0x0c)
typedef struct EvtCutinSlot
{
    s32 state;    // 0x00
    u32 active;   // 0x04
    s32 resource; // 0x08
} EvtCutinSlot;

typedef char EvtCutinSlot_size_must_be_0x0c[sizeof(EvtCutinSlot) == 0x0c ? 1 : -1];

// 8 bytes
typedef struct EvtCutinQuad
{
    u16 a; // 0x00
    u16 b; // 0x02
    u16 c; // 0x04
    u16 d; // 0x06
} EvtCutinQuad;

// 2 bytes
typedef struct EvtCutinPair
{
    u8 animSlot;    // 0x00
    u8 animationId; // 0x01
} EvtCutinPair;

// 0x8c bytes (140 bytes)
typedef struct EvtCutinSequenceEntry
{
    u16 messageOffset[5];            // 0x00 // Provisional name: the retail string labels the table 'gaibu Ref Table' (external reference), so the offsets may serve more than message records
    u16 npcModelIdA;                    // 0x0a // Provisional name: the row renames idA only (idB / idC stay as they are); 'npcModelId' is the reading of the streamed model type, not a name seen in the code
    u16 pad_000c;                 // 0x0c
    u16 idB;                    // 0x0e
    u16 pad_0010;                 // 0x10
    u16 idC;                    // 0x12
    u16 pad_0014;                 // 0x14
    u8 iconId[10];           // 0x16 // Provisional name: the only reader passes the byte to a scene icon setter whose other callers pass 0, 1, 2, 0x11: the byte may be an icon / emote kind rather than an icon id
    EvtCutinPair pairs20[10];   // 0x20
    EvtCutinQuad komaPacks[10];   // 0x34 // Provisional name: the four halfwords are the file name selectors of one pack, so komaPacks is the role (one pack per entry), not the pack data
    u8 pad_0084[8];               // 0x84
} EvtCutinSequenceEntry;

typedef char EvtCutinSequenceEntry_size_must_be_0x8c[sizeof(EvtCutinSequenceEntry) == 0x8c ? 1 : -1];

// The cut-in sequences of a scene package (section 27 of the movie file): a header word, the entries pointer the binder fixes up
// to point at the first entry 0x10 bytes in, and the entries.
typedef struct EvtCutinSequenceTable
{
    union /* packed: lw .word at 0x394640 (evtSceneSourceBind prints it); lhu .count at 0x397564 (evtCutinGetSequenceCount) */
    {
        u32 word;                    // 0x00
        struct
        {
            u16 raw_0000;              // 0x00
            u16 count;               // 0x02
        };
    };
    EvtCutinSequenceEntry* entries;  // 0x04
    u8 pad_0008[8];                    // 0x08
    EvtCutinSequenceEntry body[1];   // 0x10
} EvtCutinSequenceTable;

typedef struct EvtEventWork EvtEventWork;

// The cut-in sequence count of the scene package, and the four values of the current sequence (both return 1 when the package has one).
u32 evtCutinGetSequenceCount(EvtEventWork* work, s32* outCount);
u32 evtCutinGetSequenceQuad(EvtEventWork* work, s32 subIndex, s32* outA, s32* outB, s32* outC, s32* outD);
u32 evtCutinGetSequenceValue(EvtEventWork* work, s32 subIndex, u16* outValue);
void evtCutinDeleteHaitiNpcs(void);

void evtCutinSetSequenceIndex(EvtEventWork* work, s32 index);

s32 evtCutinGetSequenceIds(EvtEventWork* work, u32* outIdA, u32* outIdB, u32* outIdC);

#endif

#ifndef MT_EVTPMFILEREADER_H
#define MT_EVTPMFILEREADER_H

#include "Utils.h"

// 0x20 bytes (32 bytes)
typedef struct EvtPMSectionHeader
{
    u8 unk_00[0x10]; // 0x00
    s32 count;       // 0x10
    u8 unk_14[0x0c]; // 0x14
} EvtPMSectionHeader;

typedef char EvtPMSectionHeader_size_must_be_0x20[sizeof(EvtPMSectionHeader) == 0x20 ? 1 : -1];

// 0x10 bytes (16 bytes)
typedef struct EvtPMSectionEntry
{
    s32 kind;       // 0x00
    u8 unk_04[0x08];// 0x04
    s32 offset;     // 0x0c
} EvtPMSectionEntry;

typedef char EvtPMSectionEntry_size_must_be_0x10[sizeof(EvtPMSectionEntry) == 0x10 ? 1 : -1];

// First kind-0 record payload inspected by func_00398140
typedef struct EvtPMFirstRecord
{
    u8 unk_00[0x10];  // 0x00
    u32 firstValue;   // 0x10
    u32 secondValue;  // 0x14
    u8 unk_18[0x02];  // 0x18
    u8 byteValue;     // 0x1a
    u8 unk_1b;        // 0x1b
    s16 halfValue;    // 0x1c
} EvtPMFirstRecord;

// 0x130 bytes (304 bytes)
typedef struct EvtPMScanContext
{
    u8 unk_00[0x84];             // 0x00
    EvtPMSectionHeader* section; // 0x84
    EvtPMSectionEntry* entries;  // 0x88
    u8 unk_8c[0x08];             // 0x8c
    EvtPMFirstRecord* record;    // 0x94
    u8 unk_98[0x98];             // 0x98
} EvtPMScanContext;

typedef char EvtPMScanContext_size_must_be_0x130[sizeof(EvtPMScanContext) == 0x130 ? 1 : -1];

// 0x40 bytes (64 bytes)
typedef struct EvtPMReaderWork
{
    s32 state;                  // 0x00
    s32 useAllocatedTables;     // 0x04
    s32 loadDirectory;          // 0x08
    u32 eventId;                // 0x0c
    u32 variantId;              // 0x10
    u32 field14;                // 0x14
    u16 completionFlag;         // 0x18
    u8 pad_1a[2];               // 0x1a
    s32 dirA;                   // 0x1c
    s32 dirB;                   // 0x20
    s32 dirC;                   // 0x24
    s32 ownedTableA;            // 0x28
    s32 ownedTableB;            // 0x2c
    s32 ownedTableC;            // 0x30
    s32 tableA;                 // 0x34
    EvtPMSectionHeader* tableB; // 0x38
    s32 tableC;                 // 0x3c
} EvtPMReaderWork;

typedef char EvtPMReaderWork_size_must_be_0x40[sizeof(EvtPMReaderWork) == 0x40 ? 1 : -1];

// 8 bytes (0x08)
typedef struct EvtPMCounter
{
    s32 count; // 0x00
    s32 limit; // 0x04
} EvtPMCounter;

typedef char EvtPMCounter_size_must_be_0x08[sizeof(EvtPMCounter) == 0x08 ? 1 : -1];

// Frame counter helpers (mt_evtPMFileReader.c): restart with a limit; step it, returns 1 once the limit is reached.
void FUN_00398390(EvtPMCounter* counter, u32 limit);
u32 FUN_003983a0(EvtPMCounter* counter);

typedef struct KwlnTask KwlnTask;
KwlnTask* FUN_00397ec0(u32 eventId, u32 variantId, u32 field14, u32 useAllocatedTables);

u32 func_00398060(KwlnTask* task);

u32 func_00398140(KwlnTask* task, s32* outFirst, s32* outSecond, s32* outByte, s32* outHalf);

u32 func_003982d0(KwlnTask* task);

#endif

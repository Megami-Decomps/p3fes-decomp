#ifndef MT_EVTPMFILEREADER_H
#define MT_EVTPMFILEREADER_H

#include "Utils.h"

typedef struct HCdvd HCdvd;
typedef struct EvtMovieFile EvtMovieFile;
typedef struct EvtMovieSection EvtMovieSection;

// 0x40 bytes (64 bytes)
typedef struct EvtPMReaderWork
{
    s32 state;                  // 0x00
    s32 useAllocatedTables;     // 0x04: 1 = states 2 / 4 allocate default PM2 / PM3 tables (evtPMCreateDefaultPm2 / evtPMCreateDefaultPm3) instead of requesting the files
    s32 loadPak;          // 0x08: selects the PAK route (initialised to 0: do not assume the PAK route runs)
    u32 eventId;                // 0x0c
    u32 variantId;              // 0x10
    s32 subVariantId;           // 0x14. Third key of the Comu_FindEventCue lookup (ComuLookupRow.subVariant); the cutin events read it as their sequence index
    u16 activeEventFlagId;         // 0x18
    u8 pad_1a[2];               // 0x1a
    HCdvd* pm1OrPakRequest;                // 0x1c: the PM1 request, or the PAK request on the other route (not a directory); mt_evtPMFileReader.c owns the destruction
    HCdvd* pm2Request;                // 0x20: the PM2 request (not a decoded table)
    HCdvd* pm3Request;                // 0x24: the PM3 request (not a decoded table)
    EvtMovieFile* ownedTableA;  // 0x28: default table this reader allocated, 0 when the file was found
    EvtMovieFile* ownedTableB;  // 0x2c
    EvtMovieFile* ownedTableC;  // 0x30
    EvtMovieFile* tableA;       // 0x34
    EvtMovieFile* tableB;       // 0x38
    EvtMovieFile* tableC;       // 0x3c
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
void evtPMCounterStart(EvtPMCounter* counter, u32 limit);
u32 evtPMCounterStep(EvtPMCounter* counter);

typedef struct KwlnTask KwlnTask;
KwlnTask* evtPMFileReaderCreateTask(u32 eventId, u32 variantId, u32 subVariantId, u32 useAllocatedTables);

// The reader's work block, which the event task reads back once the files are in (evtPMFileReaderGetWork).
EvtPMReaderWork* evtPMFileReaderGetWork(KwlnTask* task);

u32 evtPMFileReaderIsReady(KwlnTask* task);

u32 evtPMFileReaderGetEventField(KwlnTask* task, s32* outFirst, s32* outFieldMinor, s32* outFieldArg2, s32* outHalf);

u32 evtPMFileReaderSuppressesFieldBgm(KwlnTask* task);

/* EvtPMReaderWork.state. */
enum EvtPMReaderState {
    EVT_PM_READER_REQUEST_PM2 = 2,
    EVT_PM_READER_WAIT_PM2 = 3,
    EVT_PM_READER_REQUEST_PM3 = 4,
    EVT_PM_READER_WAIT_PM3 = 5,
    EVT_PM_READER_SET_EVENT_FLAG = 6,
    EVT_PM_READER_READY = 7,
};

#endif

/* Forward declaration of the task handle this reader returns and takes, without pulling in mt_evtMenu.h (which declares the callers). */
typedef struct KwlnTask KwlnTask;

#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "g_flags.h"
#include "Event/mt_evtPMFileReader.h"
#include "temporary.h"
#include "Event/mt_evtMisc.h"
#include "Event/mt_evtMovie.h"
#include "Event/mt_evtNode.h"
#include "h_cdvd.h"
#include "dds3Process.h"
#include "Scene/mt_sceneFunc.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/mt_evtIds.h"

void evtPMCounterStart(EvtPMCounter* counter, u32 limit);
u32 evtPMCounterStep(EvtPMCounter* counter);

extern u16 Comu_FindEventFlag(u32 a, u32 variantId);
extern void evtPoolBytesAdd(u32 slot, u32 size);


/* Per-frame update of the event file reader task: loads the PM1/PM2/PM3 (polygon movie) files of one event and
 * publishes them as the reader's tables (state 7 = ready). */
// FUN_00397950
void* evtPMFileReaderUpdateTask(KwlnTask* task)
{
    u16 flag;
    EvtPMReaderWork* reader;
    s32 handle;
    s32 loaded;
    EvtMovieFile* file;
    char pathA[64];
    char pathB[64];
    char pathC[64];
    char pathDir[64];
    u32 fileSize;

    reader = dds3GetProcessWorkData(task);
    evtPMBuildFilePaths(reader->eventId, reader->variantId, pathA, pathB, pathC, pathDir);
    if (reader->loadDirectory != 0)
    {
        switch (reader->state)
        {
        case 0:
            reader->ownedTableA = NULL;
            reader->ownedTableB = NULL;
            reader->ownedTableC = NULL;
            reader->tableA = NULL;
            reader->tableB = NULL;
            reader->tableC = NULL;
            reader->dirA = H_Cdvd_Request(pathDir, 1);
            reader->state = 1;
            break;
        case 1:
            loaded = H_Cdvd_IsFileLoaded(reader->dirA);
            if (loaded == 1)
            {
                file = H_Cdvd_CacheFindFile(pathA, &fileSize);
                reader->tableA = file;
                if (file == NULL)
                {
                    reader->ownedTableA = evtPMCreateDefaultPm1(&reader->tableA);
                }
                evtPoolBytesAdd(EVT_POOL_PM1, fileSize);
                file = H_Cdvd_CacheFindFile(pathB, &fileSize);
                reader->tableB = file;
                if (file == NULL)
                {
                    reader->ownedTableB = evtPMCreateDefaultPm2(&reader->tableB);
                }
                evtPoolBytesAdd(EVT_POOL_PM2, fileSize);
                file = H_Cdvd_CacheFindFile(pathC, &fileSize);
                reader->tableC = file;
                if (file == NULL)
                {
                    reader->ownedTableC = evtPMCreateDefaultPm3(&reader->tableC);
                }
                evtPoolBytesAdd(EVT_POOL_PM3, fileSize);
                reader->state = 7;
            }
            break;
        case EVT_PM_READER_READY:
        default:
            break;
        }
    }
    else
    {
        switch (reader->state)
        {
        case 0:
            reader->dirA = H_Cdvd_Request(pathA, 0);
            reader->state = 1;
            break;
        case 1:
            loaded = H_Cdvd_IsFileLoaded(reader->dirA);
            if (loaded == 1)
            {
                reader->ownedTableA = NULL;
                reader->tableA = H_Cdvd_CacheFindFile(pathA, &fileSize);
                evtPoolBytesAdd(EVT_POOL_PM1, fileSize);
                reader->state = 2;
            }
            break;
        case EVT_PM_READER_REQUEST_PM2:
            if (reader->useAllocatedTables == 1)
            {
                reader->ownedTableB = evtPMCreateDefaultPm2(&reader->tableB);
                if (reader->tableB == NULL)
                {
                    K_Assert("mt_evtPMFileReader.c", 0x76);
                }
                reader->state = 4;
            }
            else
            {
                reader->dirB = H_Cdvd_Request(pathB, 0);
                reader->state = 3;
            }
            break;
        case EVT_PM_READER_WAIT_PM2:
            loaded = H_Cdvd_IsFileLoaded(reader->dirB);
            if (loaded == 1)
            {
                reader->state = 4;
                reader->ownedTableB = NULL;
                reader->tableB = H_Cdvd_CacheFindFile(pathB, &fileSize);
                evtPoolBytesAdd(EVT_POOL_PM2, fileSize);
            }
            break;
        case EVT_PM_READER_REQUEST_PM3:
            if (reader->useAllocatedTables == 1)
            {
                reader->ownedTableC = evtPMCreateDefaultPm3(&reader->tableC);
                if (reader->tableC == NULL)
                {
                    K_Assert("mt_evtPMFileReader.c", 0x91);
                }
                reader->state = 6;
            }
            else
            {
                reader->dirC = H_Cdvd_Request(pathC, 0);
                reader->state = 5;
            }
            break;
        case EVT_PM_READER_WAIT_PM3:
            loaded = H_Cdvd_IsFileLoaded(reader->dirC);
            if (loaded == 1)
            {
                reader->state = 6;
                reader->ownedTableC = NULL;
                reader->tableC = H_Cdvd_CacheFindFile(pathC, &fileSize);
                evtPoolBytesAdd(EVT_POOL_PM3, fileSize);
            }
            break;
        case EVT_PM_READER_SET_EVENT_FLAG:
            flag = Comu_FindEventFlag(reader->eventId, reader->variantId);
            reader->eventFlag = flag;
            if (reader->eventFlag > 0)
            {
                datSetFlagOn(reader->eventFlag);
            }
            reader->state = 7;
            printf("end PMFileReader\n");
            break;
        case EVT_PM_READER_READY:
            break;
        }
    }
    return KWLNTASK_CONTINUE;
}

/* Destroy callback of the event file reader task: releases the file requests, the default tables and the reader
 * block. */
// FUN_00397D60
void evtPMFileReaderDestroyTask(KwlnTask* task)
{
    EvtPMReaderWork* reader;

    reader = dds3GetProcessWorkData(task);
    if (reader->eventFlag > 0)
    {
        datClearFlag(reader->eventFlag);
    }
    if (reader->dirA != NULL)
    {
        H_Cdvd_Destroy(reader->dirA);
        reader->dirA = NULL;
        printf("[HCDVD file1] memory free\n");
    }
    if (reader->ownedTableA != NULL)
    {
        evtFreePooled(reader->ownedTableA, EVT_POOL_PM1, 0);
        reader->ownedTableA = NULL;
        printf("[mem handle1] file1 memory free\n");
    }
    if (reader->dirB != NULL)
    {
        H_Cdvd_Destroy(reader->dirB);
        reader->dirB = NULL;
        printf("[HCDVD file2] memory free\n");
    }
    if (reader->ownedTableB != NULL)
    {
        evtFreePooled(reader->ownedTableB, EVT_POOL_PM2, 0);
        reader->ownedTableB = NULL;
        printf("[mem handle2] file2 memory free\n");
    }
    if (reader->dirC != NULL)
    {
        H_Cdvd_Destroy(reader->dirC);
        reader->dirC = NULL;
        printf("[HCDVD file3] memory free\n");
    }
    if (reader->ownedTableC != NULL)
    {
        evtFreePooled(reader->ownedTableC, EVT_POOL_PM3, 0);
        reader->ownedTableC = NULL;
        printf("[mem handle3] file3 memory free\n");
    }
    evtFreePooled(reader, EVT_POOL_SCENE, 0x40);
}

// FUN_00397EC0
KwlnTask* evtPMFileReaderCreateTask(u32 eventId, u32 variantId, u32 subVariantId, u32 useAllocatedTables)
{
    EvtPMReaderWork* reader;

    reader = evtAllocPooled(0x40, EVT_POOL_SCENE);
    memset(reader, 0, 0x40);
    reader->eventId = eventId;
    reader->variantId = variantId;
    reader->subVariantId = subVariantId;
    reader->useAllocatedTables = useAllocatedTables;
    reader->loadDirectory = 0;
    return kwlnTaskInitEx("evtPMFileReader", KWLN_PRIO_EVENT_VIEWER, 1, 1, evtPMFileReaderUpdateTask, evtPMFileReaderDestroyTask, reader);
}

// Provisional name: the only difference from evtPMFileReaderCreateTask is a second re-zeroing of loadDirectory through the task's work data; its sole caller is the event viewer's evtEventViewerProcessSceneRead (the field root uses the other)
// FUN_00397F80
KwlnTask* evtPMFileReaderCreateTaskForViewer(u32 eventId, u32 variantId, u32 subVariantId, u32 useAllocatedTables)
{
    EvtPMReaderWork* reader;
    KwlnTask* task;

    reader = evtAllocPooled(0x40, EVT_POOL_SCENE);
    memset(reader, 0, 0x40);
    reader->eventId = eventId;
    reader->variantId = variantId;
    reader->subVariantId = subVariantId;
    reader->useAllocatedTables = useAllocatedTables;
    reader->loadDirectory = 0;
    task = kwlnTaskInitEx("evtPMFileReader", KWLN_PRIO_EVENT_VIEWER, 1, 1, evtPMFileReaderUpdateTask, evtPMFileReaderDestroyTask, reader);
    reader = dds3GetProcessWorkData(task);
    reader->loadDirectory = 0;
    return task;
}

// FUN_00398060
u32 evtPMFileReaderIsReady(KwlnTask* task)
{
    EvtPMReaderWork* reader;
    s32 exists;

    exists = kwlnTaskExists(task);
    if (exists == 0)
    {
        K_Assert("mt_evtPMFileReader.c", 0x115);
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    if (reader->state == EVT_PM_READER_READY)
    {
        return 1;
    }
    return 0;
}

// FUN_003980E0
EvtPMReaderWork* evtPMFileReaderGetWork(KwlnTask* task)
{
    s32 exists;

    exists = kwlnTaskExists(task);
    if (exists == 0)
    {
        K_Assert("mt_evtPMFileReader.c", 0x127);
    }

    /* Retail returns the task's work data: kwlnTaskGetWorkData leaves it in v0. */
    return kwlnTaskGetWorkData(task);
}

/* Reads the field (major, minor and two extra arguments) the event is staged in from the PM2 info block of the
 * reader's tables; the field root loads that field before the event starts. */
// FUN_00398140
u32 evtPMFileReaderGetEventField(KwlnTask* task, s32* outFieldMajor, s32* outFieldMinor, s32* outFieldArg2, s32* outFieldArg3)
{
    EvtPMReaderWork* reader;
    s32 exists;
    s32 i;
    s32 count;
    EvtSceneSource context;
    EvtSceneSource* ctx;
    EvtMovieSection* entry;
    EvtSceneInfo* record;

    ctx = &context;
    memset(ctx, 0, sizeof(context));

    exists = kwlnTaskExists(task);
    if (exists == 0)
    {
        K_Assert("mt_evtPMFileReader.c", 0x115);
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    if (reader->state != EVT_PM_READER_READY)
    {
        return 0;
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    ctx->header = reader->tableB;
    if (reader->tableB != NULL)
    {
        ctx->headerRecords = reader->tableB->records;
    }
    else
    {
        ctx->headerRecords = NULL;
    }

    for (i = 0, count = ctx->header->recordCount; i < count; i++)
    {
        entry = ctx->headerRecords;
        entry += i;
        switch (entry->code)
        {
        case 0: {
            record = (EvtSceneInfo*)(reader->tableB->image + entry->offset);
            ctx->times = record;
            *outFieldMajor = ctx->times->fieldMajor;
            *outFieldMinor = ctx->times->fieldMinor;
            *outFieldArg2 = ctx->times->fieldArg2;
            *outFieldArg3 = ctx->times->fieldArg3;
            return 1;
        }
        default:
            break;
        }
    }
    return 0;
}

/* Whether the event key the reader was started with (eventId, variantId, subVariantId) is known: asserts the task exists and its state is 7
 * (ready), then returns 1 unless Comu_FindEventCue reports -1. */
// Provisional name: 'KnownEventKey': Comu_FindEventCue (unnamed lookup) returning != -1 is read as 'known'; the caller K_Field_UpdateRootTask uses == 0 as unknown
// FUN_003982D0
u32 evtPMFileReaderIsKnownEventKey(KwlnTask* task)
{
    EvtPMReaderWork* reader;
    s32 exists;
    s32 found;

    exists = kwlnTaskExists(task);
    if (exists == 0)
    {
        K_Assert("mt_evtPMFileReader.c", 0x115);
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    if (reader->state != EVT_PM_READER_READY)
    {
        K_Assert("mt_evtPMFileReader.c", 0x175);
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    found = Comu_FindEventCue(reader->eventId, reader->variantId, reader->subVariantId);
    if (found != -1)
    {
        return 1;
    }
    return 0;
}

// FUN_00398390
void evtPMCounterStart(EvtPMCounter* counter, u32 limit)
{
    counter->count = 0;
    counter->limit = limit;
}

// FUN_003983A0
u32 evtPMCounterStep(EvtPMCounter* counter)
{
    s32 count;

    count = counter->count;
    if (count >= counter->limit)
    {
        return 1;
    }
    counter->count = count + 1;
    return 0;
}

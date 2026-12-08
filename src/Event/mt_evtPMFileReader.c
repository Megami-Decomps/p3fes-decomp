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

void FUN_00398390(EvtPMCounter* counter, u32 limit);
u32 FUN_003983a0(EvtPMCounter* counter);

extern u16 FUN_003bd9a0(u32 a, u32 b);
extern void FUN_00386c40(u32 slot, u32 size);


// FUN_00397950
void* FUN_00397950(KwlnTask* task)
{
    u16 flag;
    EvtPMReaderWork* reader;
    s32 handle;
    s32 loaded;
    void* file;
    char pathA[64];
    char pathB[64];
    char pathC[64];
    char pathDir[64];
    u32 fileSize;

    reader = dds3GetProcessWorkData(task);
    FUN_00395000(reader->eventId, reader->variantId, pathA, pathB, pathC, pathDir);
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
                    reader->ownedTableA = FUN_00394ce0(&reader->tableA);
                }
                FUN_00386c40(4, fileSize);
                file = H_Cdvd_CacheFindFile(pathB, &fileSize);
                reader->tableB = file;
                if (file == NULL)
                {
                    reader->ownedTableB = FUN_00394d60(&reader->tableB);
                }
                FUN_00386c40(5, fileSize);
                file = H_Cdvd_CacheFindFile(pathC, &fileSize);
                reader->tableC = file;
                if (file == NULL)
                {
                    reader->ownedTableC = FUN_00394df0(&reader->tableC);
                }
                FUN_00386c40(6, fileSize);
                reader->state = 7;
            }
            break;
        case 7:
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
                FUN_00386c40(4, fileSize);
                reader->state = 2;
            }
            break;
        case 2:
            if (reader->useAllocatedTables == 1)
            {
                reader->ownedTableB = FUN_00394d60(&reader->tableB);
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
        case 3:
            loaded = H_Cdvd_IsFileLoaded(reader->dirB);
            if (loaded == 1)
            {
                reader->state = 4;
                reader->ownedTableB = NULL;
                reader->tableB = H_Cdvd_CacheFindFile(pathB, &fileSize);
                FUN_00386c40(5, fileSize);
            }
            break;
        case 4:
            if (reader->useAllocatedTables == 1)
            {
                reader->ownedTableC = FUN_00394df0(&reader->tableC);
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
        case 5:
            loaded = H_Cdvd_IsFileLoaded(reader->dirC);
            if (loaded == 1)
            {
                reader->state = 6;
                reader->ownedTableC = NULL;
                reader->tableC = H_Cdvd_CacheFindFile(pathC, &fileSize);
                FUN_00386c40(6, fileSize);
            }
            break;
        case 6:
            flag = FUN_003bd9a0(reader->eventId, reader->variantId);
            reader->completionFlag = flag;
            if (reader->completionFlag > 0)
            {
                datSetFlagOn(reader->completionFlag);
            }
            reader->state = 7;
            printf("end PMFileReader\n");
            break;
        case 7:
            break;
        }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00397D60
void FUN_00397d60(KwlnTask* task)
{
    EvtPMReaderWork* reader;

    reader = dds3GetProcessWorkData(task);
    if (reader->completionFlag > 0)
    {
        datClearFlag(reader->completionFlag);
    }
    if (reader->dirA != NULL)
    {
        H_Cdvd_Destroy(reader->dirA);
        reader->dirA = NULL;
        printf("[HCDVD file1] memory free\n");
    }
    if (reader->ownedTableA != NULL)
    {
        FUN_00386b70(reader->ownedTableA, 4, 0);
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
        FUN_00386b70(reader->ownedTableB, 5, 0);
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
        FUN_00386b70(reader->ownedTableC, 6, 0);
        reader->ownedTableC = NULL;
        printf("[mem handle3] file3 memory free\n");
    }
    FUN_00386b70(reader, 1, 0x40);
}

// FUN_00397EC0
KwlnTask* FUN_00397ec0(u32 eventId, u32 variantId, u32 subVariantId, u32 useAllocatedTables)
{
    EvtPMReaderWork* reader;

    reader = FUN_00386ae0(0x40, 1);
    memset(reader, 0, 0x40);
    reader->eventId = eventId;
    reader->variantId = variantId;
    reader->subVariantId = subVariantId;
    reader->useAllocatedTables = useAllocatedTables;
    reader->loadDirectory = 0;
    return kwlnTaskInitEx("evtPMFileReader", 0xf, 1, 1, FUN_00397950, FUN_00397d60, reader);
}

// FUN_00397F80
KwlnTask* FUN_00397f80(u32 eventId, u32 variantId, u32 subVariantId, u32 useAllocatedTables)
{
    EvtPMReaderWork* reader;
    KwlnTask* task;

    reader = FUN_00386ae0(0x40, 1);
    memset(reader, 0, 0x40);
    reader->eventId = eventId;
    reader->variantId = variantId;
    reader->subVariantId = subVariantId;
    reader->useAllocatedTables = useAllocatedTables;
    reader->loadDirectory = 0;
    task = kwlnTaskInitEx("evtPMFileReader", 0xf, 1, 1, FUN_00397950, FUN_00397d60, reader);
    reader = dds3GetProcessWorkData(task);
    reader->loadDirectory = 0;
    return task;
}

// FUN_00398060
u32 func_00398060(KwlnTask* task)
{
    EvtPMReaderWork* reader;
    s32 exists;

    exists = kwlnTaskExists(task);
    if (exists == 0)
    {
        K_Assert("mt_evtPMFileReader.c", 0x115);
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    if (reader->state == 7)
    {
        return 1;
    }
    return 0;
}

// FUN_003980E0
EvtPMReaderWork* FUN_003980e0(KwlnTask* task)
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

// FUN_00398140
u32 func_00398140(KwlnTask* task, s32* outFirst, s32* outSecond, s32* outByte, s32* outHalf)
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
    if (reader->state != 7)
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
            *outFirst = ctx->times->fieldMajor;
            *outSecond = ctx->times->fieldMinor;
            *outByte = ctx->times->fieldArg2;
            *outHalf = ctx->times->fieldArg3;
            return 1;
        }
        default:
            break;
        }
    }
    return 0;
}

// FUN_003982D0
u32 func_003982d0(KwlnTask* task)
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
    if (reader->state != 7)
    {
        K_Assert("mt_evtPMFileReader.c", 0x175);
    }

    reader = (EvtPMReaderWork*)kwlnTaskGetWorkData(task);
    found = FUN_003bd8b0(reader->eventId, reader->variantId, reader->subVariantId);
    if (found != -1)
    {
        return 1;
    }
    return 0;
}

// FUN_00398390
void FUN_00398390(EvtPMCounter* counter, u32 limit)
{
    counter->count = 0;
    counter->limit = limit;
}

// FUN_003983A0
u32 FUN_003983a0(EvtPMCounter* counter)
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

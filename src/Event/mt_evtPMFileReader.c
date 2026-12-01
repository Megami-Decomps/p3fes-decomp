/* Forward declarations: the record type and the task handle this reader returns
 * and takes, without pulling in mt_evtMenu.h (which declares the callers). */
typedef struct EvtEntryRecord EvtEntryRecord;
typedef struct KwlnTask KwlnTask;

#include "Kosaka/k_assert.h"
#include "g_flags.h"
#include "Event/mt_evtPMFileReader.h"
#include "temporary.h"
#include "Event/mt_evtMisc.h"
#include "Kernel/Kwln/kwlnTask.h"

u32 FUN_00397950(void);
void FUN_00397d60(void);
void FUN_00398390(EvtPMCounter* counter, u32 limit);
u32 FUN_003983a0(EvtPMCounter* counter);

extern u32 FUN_00386ae0(u32 size, u32 flags);
extern void* kwlnTaskGetWorkData();
extern KwlnTask* FUN_00194e10(void* name, s32 prio, s32 a2, s32 a3, void* update, void* destroy, void* work);
extern EvtPMReaderWork* dds3GetProcessWorkData();
extern s32 FUN_003bd8b0(u32 a, u32 b, u32 c);
extern u16 FUN_003bd9a0(u32 a, u32 b);
extern void FUN_00395000(u32 eventId, u32 variantId, u8* pathA, u8* pathB, u8* pathC, u8* pathDir);
extern s32 FUN_00100d80(u8* path, u32 mode);
extern void H_Cdvd_Destroy(s32 handle);
extern s32 FUN_001016b0(s32 handle);
extern void* H_Cdvd_CacheFindFile(u8* path, u32* outSize);
extern void FUN_00386c40(u32 slot, u32 size);
extern s32 FUN_00394ce0(s32* outPtr);
extern s32 FUN_00394d60(EvtPMSectionHeader** outPtr);
extern s32 FUN_00394df0(s32* outPtr);


// FUN_00397950
u32 FUN_00397950(void)
{
    u16 flag;
    EvtPMReaderWork* reader;
    s32 handle;
    s32 loaded;
    u8 pathA[64];
    u8 pathB[64];
    u8 pathC[64];
    u8 pathDir[64];
    u32 fileSize;

    reader = dds3GetProcessWorkData();
    FUN_00395000(reader->eventId, reader->variantId, pathA, pathB, pathC, pathDir);
    if (reader->loadDirectory != 0)
    {
        switch (reader->state)
        {
        case 0:
            reader->ownedTableA = 0;
            reader->ownedTableB = 0;
            reader->ownedTableC = 0;
            reader->tableA = 0;
            reader->tableB = NULL;
            reader->tableC = 0;
            reader->dirA = FUN_00100d80(pathDir, 1);
            reader->state = 1;
            break;
        case 1:
            loaded = FUN_001016b0(reader->dirA);
            if (loaded == 1)
            {
                loaded = (s32)H_Cdvd_CacheFindFile(pathA, &fileSize);
                reader->tableA = loaded;
                if (loaded == 0)
                {
                    reader->ownedTableA = FUN_00394ce0(&reader->tableA);
                }
                FUN_00386c40(4, fileSize);
                loaded = (s32)H_Cdvd_CacheFindFile(pathB, &fileSize);
                reader->tableB = (EvtPMSectionHeader*)loaded;
                if (loaded == 0)
                {
                    reader->ownedTableB = FUN_00394d60(&reader->tableB);
                }
                FUN_00386c40(5, fileSize);
                loaded = (s32)H_Cdvd_CacheFindFile(pathC, &fileSize);
                reader->tableC = loaded;
                if (loaded == 0)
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
            reader->dirA = FUN_00100d80(pathA, 0);
            reader->state = 1;
            break;
        case 1:
            loaded = FUN_001016b0(reader->dirA);
            if (loaded == 1)
            {
                reader->ownedTableA = 0;
                reader->tableA = (s32)H_Cdvd_CacheFindFile(pathA, &fileSize);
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
                reader->dirB = FUN_00100d80(pathB, 0);
                reader->state = 3;
            }
            break;
        case 3:
            loaded = FUN_001016b0(reader->dirB);
            if (loaded == 1)
            {
                reader->state = 4;
                reader->ownedTableB = 0;
                reader->tableB = (EvtPMSectionHeader*)H_Cdvd_CacheFindFile(pathB, &fileSize);
                FUN_00386c40(5, fileSize);
            }
            break;
        case 4:
            if (reader->useAllocatedTables == 1)
            {
                reader->ownedTableC = FUN_00394df0(&reader->tableC);
                if (reader->tableC == 0)
                {
                    K_Assert("mt_evtPMFileReader.c", 0x91);
                }
                reader->state = 6;
            }
            else
            {
                reader->dirC = FUN_00100d80(pathC, 0);
                reader->state = 5;
            }
            break;
        case 5:
            loaded = FUN_001016b0(reader->dirC);
            if (loaded == 1)
            {
                reader->state = 6;
                reader->ownedTableC = 0;
                reader->tableC = (s32)H_Cdvd_CacheFindFile(pathC, &fileSize);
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
    return 0;
}

// FUN_00397D60
void FUN_00397d60(void)
{
    EvtPMReaderWork* reader;

    reader = dds3GetProcessWorkData();
    if (reader->completionFlag > 0)
    {
        datClearFlag(reader->completionFlag);
    }
    if (reader->dirA != 0)
    {
        H_Cdvd_Destroy(reader->dirA);
        reader->dirA = 0;
        printf("[HCDVD file1] memory free\n");
    }
    if (reader->ownedTableA != 0)
    {
        FUN_00386b70((void*)reader->ownedTableA, 4, 0);
        reader->ownedTableA = 0;
        printf("[mem handle1] file1 memory free\n");
    }
    if (reader->dirB != 0)
    {
        H_Cdvd_Destroy(reader->dirB);
        reader->dirB = 0;
        printf("[HCDVD file2] memory free\n");
    }
    if (reader->ownedTableB != 0)
    {
        FUN_00386b70((void*)reader->ownedTableB, 5, 0);
        reader->ownedTableB = 0;
        printf("[mem handle2] file2 memory free\n");
    }
    if (reader->dirC != 0)
    {
        H_Cdvd_Destroy(reader->dirC);
        reader->dirC = 0;
        printf("[HCDVD file3] memory free\n");
    }
    if (reader->ownedTableC != 0)
    {
        FUN_00386b70((void*)reader->ownedTableC, 6, 0);
        reader->ownedTableC = 0;
        printf("[mem handle3] file3 memory free\n");
    }
    FUN_00386b70(reader, 1, 0x40);
}

// FUN_00397EC0
KwlnTask* FUN_00397ec0(u32 eventId, u32 variantId, u32 field14, u32 useAllocatedTables)
{
    EvtPMReaderWork* reader;

    reader = (EvtPMReaderWork*)FUN_00386ae0(0x40, 1);
    memset(reader, 0, 0x40);
    reader->eventId = eventId;
    reader->variantId = variantId;
    reader->field14 = field14;
    reader->useAllocatedTables = useAllocatedTables;
    reader->loadDirectory = 0;
    return FUN_00194e10("evtPMFileReader", 0xf, 1, 1, FUN_00397950, FUN_00397d60, reader);
}

// FUN_00397F80
KwlnTask* FUN_00397f80(u32 eventId, u32 variantId, u32 field14, u32 useAllocatedTables)
{
    EvtPMReaderWork* reader;
    KwlnTask* task;

    reader = (EvtPMReaderWork*)FUN_00386ae0(0x40, 1);
    memset(reader, 0, 0x40);
    reader->eventId = eventId;
    reader->variantId = variantId;
    reader->field14 = field14;
    reader->useAllocatedTables = useAllocatedTables;
    reader->loadDirectory = 0;
    task = FUN_00194e10("evtPMFileReader", 0xf, 1, 1, FUN_00397950, FUN_00397d60, reader);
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
EvtEntryRecord* FUN_003980e0(KwlnTask* task)
{
    s32 exists;

    exists = kwlnTaskExists(task);
    if (exists == 0)
    {
        K_Assert("mt_evtPMFileReader.c", 0x127);
    }

    /* Retail returns the task's work data: kwlnTaskGetWorkData leaves it in v0. */
    return (EvtEntryRecord*)kwlnTaskGetWorkData(task);
}

// FUN_00398140
u32 func_00398140(KwlnTask* task, s32* outFirst, s32* outSecond, s32* outByte, s32* outHalf)
{
    EvtPMReaderWork* reader;
    s32 exists;
    s32 i;
    s32 count;
    EvtPMScanContext context;
    EvtPMScanContext* ctx;
    EvtPMSectionEntry* entry;
    EvtPMFirstRecord* record;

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
    ctx->section = reader->tableB;
    if (reader->tableB != NULL)
    {
        ctx->entries = (EvtPMSectionEntry*)(reader->tableB + 1);
    }
    else
    {
        ctx->entries = NULL;
    }

    for (i = 0, count = ctx->section->count; i < count; i++)
    {
        entry = ctx->entries;
        entry += i;
        switch (entry->kind)
        {
        case 0: {
            u8* sectionData = (u8 *)reader->tableB;
            record = (EvtPMFirstRecord*)(sectionData + entry->offset);
            ctx->record = record;
            *outFirst = ctx->record->firstValue;
            *outSecond = ctx->record->secondValue;
            *outByte = ctx->record->byteValue;
            *outHalf = ctx->record->halfValue;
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
    found = FUN_003bd8b0(reader->eventId, reader->variantId, reader->field14);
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

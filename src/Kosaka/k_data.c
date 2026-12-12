#include "Kosaka/k_data.h"
#include "Scene/resrcManager.h"
#include "include_asm.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_enemy.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#include "h_cdvd.h"
#include "h_snd.h"
#include "temporary.h"
#include "Kosaka/Field/k_field.h"
#include "Scene/mt_scene.h"
#include "rw/rwplcore.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Script/scr.h"



/*
 * The field data helpers below share the root-field scratch area.  The
 * retail layout keeps these values in the tail of Field; using offsets here
 * avoids inventing a second public work structure while retaining the
 * ownership and lifetime rules observed in the original code.
 */



void* gFldScrMemory; // 007ce228
s32 gFldScrSize;     // 007ce224
Model* gFldBaseMdl;  // 007ce21c
u32 gTraceCode;      // 007ce208

FldDungeonFloorData gFldDngFloorsData[500]; // 00867f60

/* These symbols are consumed by the field encounter/script modules. */
ScrHeader* gFldFukaScript;
void* sSoundStreamWork;
KwlnTask* sSoundStreamTask;

typedef char ResrcNpcTalkBSizeCheck[(sizeof(ResrcNpcTalkB) == 0x80) ? 1 : -1];

static ResrcNpcTalkB* sComuTable;
static u32 sComuTableRecords;
/* Number of record groups (the 0xffff records that end them). Read by K_FldFBN_StartNpcModels (k_fldFBN.c) too, so not a
 * static. */
u32 sComuTableEmptyRecords;
static void* sNpcComuScript;
static u32 sNpcComuScriptSize;

typedef struct FieldLoadWork
{
    u32 state;
    u32 scenarioMode;
    HCdvd* request;
    void* enemyTableRequest;
} FieldLoadWork;

// FUN_001b7b10. Read 'field.bf' and copy its content in 'gFldScrMemory' and its size in 'gFldScrSize'
void K_Data_LoadFldMainScript()
{
    char buffer[128];
    HCdvd* cdvd;
    u32 scrSize;
    void* scrMemory;


    sprintf(buffer, "field/script/field.bf");

    cdvd = H_Cdvd_Request(buffer, HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(cdvd);

    scrSize = cdvd->request.fileSize;
    scrMemory = gFldScrMemory = RwCalloc(1, scrSize, rwMEMHINTDUR_GLOBAL);
    gFldScrSize = cdvd->request.fileSize;
    scrSize = cdvd->request.fileSize;

    memcpy(scrMemory, cdvd->request.fileMemory, (s32)scrSize);

    H_Cdvd_Destroy(cdvd);
}

// FUN_001b7bb0
void K_Data_LoadFukaScript(void)
{
    HCdvd* request;
    u32 fileSize;
    void* memory;

    request = H_Cdvd_Request("field/script/fuka.bf", HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(request);
    fileSize = request->request.fileSize;
    memory = gFldFukaScript = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
    fileSize = request->request.fileSize;
    memcpy(memory, request->request.fileMemory, (s32)fileSize);
    H_Cdvd_Destroy(request);
}

/* Reads "field/table/dungeonAT.bin" (The Journey) or "dungeonFES.bin" (The Answer) synchronously and copies it (up to
 * 0x2000 bytes) into gFldDngFloorsData. */
// FUN_001b7c40. Read 'dungeonAT.bin' or 'dungeonFES.bin' and copy its content in 'gFldDngFloorsData'
void K_Data_LoadDngFloorsData(u32 scenarioMode)
{
    char buffer[128];
    HCdvd* cdvd;
    u32 fileSize;

    if (scenarioMode == SCENARIO_MODE_JOURNEY)
    {
        sprintf(buffer, "field/table/dungeonAT.bin");
    }
    else
    {
        sprintf(buffer, "field/table/dungeonFES.bin");
    }

    cdvd = H_Cdvd_Request(buffer, HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(cdvd);

    fileSize = cdvd->request.fileSize;

    K_ASSERT(fileSize < 0x2000, 170);

    fileSize = cdvd->request.fileSize;
    memcpy(gFldDngFloorsData, cdvd->request.fileMemory, fileSize);

    H_Cdvd_Destroy(cdvd);
}

// FUN_001b7d00
void K_Data_StartSoundStreamLoad(void)
{
    sSoundStreamWork = RwCalloc(1, 0x34c, rwMEMHINTDUR_GLOBAL);
    sSoundStreamTask = H_Snd_CreateStreamTask(NULL, HSND_AFS_PARTITION_FIELD_BOOT, sSoundStreamWork, 2, HSND_AFS_MAJOR_FIELD, 1);
}


// FUN_001b7d60
u32 K_Data_IsSoundStreamLoaded(void)
{
    if (sSoundStreamTask == NULL)
    {
        return true;
    }
    if (H_Snd_StreamTaskIsFinished(sSoundStreamTask) == 0)
    {
        return false;
    }
    sSoundStreamTask = NULL;
    return true;
}

// FUN_001b7dc0
void K_Data_CreateFldBaseMdl()
{
    HCdvd* cdvd;

    cdvd = H_Cdvd_Request("field/base.RMD", HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(cdvd);

    gFldBaseMdl = mdlCreateFromRmdMemory(MODEL_TYPE_FLD,
                                         2000,
                                         cdvd->request.fileMemory,
                                         cdvd->request.fileSize,
                                         MDL_READASYNC);

    // ??? never destroying the cdvd
}

// FUN_001b7e30
u32 K_Data_ChkFldBaseMdlStream(void)
{
    return mdlStreamRead(gFldBaseMdl) != false;
}

// measured: K_Data_UpdateReadStartupDataTask nd 10 -> 0 with propagation disabled.
#pragma push
#pragma opt_propagation off
// FUN_001b7e60
void* K_Data_UpdateReadStartupDataTask(KwlnTask* task)
{
    FieldLoadWork* work = task->workData;
    HCdvd* request;
    char path[128];

    switch (work->state)
    {
    case 0:
        if (work->scenarioMode == 0)
        {
            sprintf(path, "field/table/dungeonAT.bin");
        }
        else
        {
            sprintf(path, "field/table/dungeonFES.bin");
        }
        work->request = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        work->enemyTableRequest = K_FldEnemy_RequestTable();
        work->state++;
        /* fall through */
    case 1:
        request = work->request;
        if (request != NULL)
        {
            s32 complete;
            if (!H_Cdvd_IsFileLoaded(request))
            {
                complete = 0;
            }
            else
            {
                u32 size;
                if (request->request.fileSize >= 0x2000)
                {
                    K_Assert("k_data.c", 0xcd);
                }
                size = request->request.fileSize;
                memcpy(gFldDngFloorsData, request->request.fileMemory, size);
                H_Cdvd_Destroy(request);
                complete = 1;
            }
            if (complete)
            {
                work->request = NULL;
            }
        }
        if (work->enemyTableRequest != NULL && K_FldEnemy_InstallTable(work->enemyTableRequest))
        {
            work->enemyTableRequest = NULL;
        }
        if (work->request == NULL && work->enemyTableRequest == NULL)
        {
            work->state++;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_001b8000
void K_Data_DestroyReadStartupDataTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001b8030
KwlnTask* K_Data_CreateReadStartupDataTask(KwlnTask* parent)
{
    FieldLoadWork* work;
    KwlnTask* task;

    work = (FieldLoadWork*)RwCalloc(1, sizeof(FieldLoadWork),
                                    rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "read startup data",
                                          K_Data_UpdateReadStartupDataTask, K_Data_DestroyReadStartupDataTask, work);
    work->scenarioMode = 0;
    return task;
}

// FUN_001b80c0
KwlnTask* K_Data_CreateReadStartupDataAnswerTask(KwlnTask* parent)
{
    FieldLoadWork* work;
    KwlnTask* task;

    work = (FieldLoadWork*)RwCalloc(1, sizeof(FieldLoadWork),
                                    rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "read startup data",
                                          K_Data_UpdateReadStartupDataTask, K_Data_DestroyReadStartupDataTask, work);
    work->scenarioMode = 1;
    return task;
}

/* Requests "field/table/nMMM_NNN.bin" for the current field (NULL when absent, 1 when the field pack archive is
 * already loaded and the data comes from its cache). */
// FUN_001b8160
HCdvd* K_Data_RequestPackData(void)
{
    char path[128];
    void* result;

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/table/n%03d_%03d.bin", gMtScene->fldMajorId,
                gMtScene->fldMinorId);
        if (H_Cdvd_FileExists(path) == 0)
        {
            result = NULL;
        }
        else
        {
            result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        result = (void*)1;
    }
    return result;
}

/* Polls the request of K_Data_RequestPackData; once loaded copies the file into Field.packData and sets packCount,
 * packRecords and packEnd; with the field pack archive loaded it takes "field/pack/nMMM_NNN.bin" from the cache
 * instead. */
// FUN_001b81f0
u32 K_Data_InstallPackData(HCdvd* request)
{
    char path[76];
    void* source;
    FldPackHeader* data;
    u32 cachedSize;

    if (request == NULL)
    {
        return true;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            s32 fileSize = request->request.fileSize;
            K_Field_Get()->packData = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            fileSize = request->request.fileSize;
            memcpy(K_Field_Get()->packData, request->request.fileMemory, fileSize);
            data = K_Field_Get()->packData;
            K_Field_Get()->packCount = data->recordCount;
            K_Field_Get()->packRecords = (FldPackRecord*)(data + 1);
            K_Field_Get()->packEnd = K_Field_Get()->packRecords + data->recordCount;
            H_Cdvd_Destroy(request);
            return true;
        }
    }
    else
    {
        sprintf(path, "field/pack/n%03d_%03d.bin",
                gMtScene->fldMajorId, gMtScene->fldMinorId);
        source = H_Cdvd_CacheFindFile(path, &cachedSize);
        if (source != NULL)
        {
            s32 fileSize = cachedSize;
            K_Field_Get()->packData = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            fileSize = cachedSize;
            memcpy(K_Field_Get()->packData, source, fileSize);
            data = K_Field_Get()->packData;
            K_Field_Get()->packCount = data->recordCount;
            K_Field_Get()->packRecords = (FldPackRecord*)(data + 1);
            K_Field_Get()->packEnd = K_Field_Get()->packRecords + data->recordCount;
        }
        return true;
    }
    return false;
}

/* Search backwards with the initial end at 3/31, slot 8. On a boundary day skip times strictly before start
 * or after end. Both skips preserve the current end. A failed date or flag check replaces it with this
 * record. Take the first passing record, or return null. */
// FUN_001b83f0
FldPackRecord* K_Data_FindCurrentPackRecord(void)
{
    FldPackRecord* record;
    u32 lastMonth;
    u32 lastDay;
    u32 lastTime;
    u32 i;

    record = K_Field_Get()->packRecords;
    if (record == NULL)
    {
        return NULL;
    }
    record += K_Field_Get()->packCount - 1;
    lastMonth = 3;
    lastDay = 0x1f;
    lastTime = CALENDAR_TIME_DARK_HOUR;
    for (i = 0; i < K_Field_Get()->packCount; i++, record--)
    {
        if (clndIsDateInRange(record->month, record->day, lastMonth, lastDay) == 1)
        {
            if (record->month == clndGetCurrentMonth() &&
                record->day == clndGetCurrentDay() &&
                (s32)(datGetTime() & 0xff) < (s32)record->timeOfDay)
            {
                continue;
            }
            if (lastMonth == clndGetCurrentMonth() &&
                lastDay == clndGetCurrentDay() &&
                (s32)(datGetTime() & 0xff) > (s32)lastTime)
            {
                continue;
            }
            if (record->flagId == -1 ||
                datGetFlag(record->flagId) == 1)
            {
                break;
            }
        }
        lastMonth = record->month;
        lastDay = record->day;
        lastTime = record->timeOfDay;
    }
    if (i >= K_Field_Get()->packCount)
    {
        record = NULL;
    }
    return record;
}

#pragma push
/* Removing this loses K_Data_GetNpcTalkGroup (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
/* At packEnd the 0x20-byte pack rows give way to 0x20-byte talk-A rows. A first halfword of 0xffff (month in
 * the pack view) ends a group. There is no bound on index. The pack flag must be -1 or set; FbnCreateModels
 * requires the talk-A flag to be -1 or clear. */
// FUN_001b85a0
ResrcNpcTalkA* K_Data_GetNpcTalkGroup(u32 index)
{
    ResrcNpcTalkA* record;
    u32 emptyCount;

    record = (ResrcNpcTalkA*)K_Field_Get()->packEnd;
    emptyCount = 0;
    for (;;)
    {
        if (emptyCount == index)
        {
            break;
        }
        if (record->id == 0xffff)
        {
            emptyCount++;
        }
        record++;
    }
    return record;
}
#pragma pop

// FUN_001b8600
void K_Data_ReleasePackData(void)
{
    if (K_Field_Get()->packData != NULL)
    {
        RwFree(K_Field_Get()->packData);
        K_Field_Get()->packData = NULL;
        K_Field_Get()->packCount = 0;
        K_Field_Get()->packRecords = NULL;
        K_Field_Get()->packEnd = NULL;
    }
}

/* Requests the field's NPC message file "field/script/nmMMM_NNN.bmd" for the current field (NULL when absent, 1 when
 * the field pack archive supplies it). */
// FUN_001b8680
HCdvd* K_Data_RequestNmScript(void)
{
    char path[128];
    void* result;

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/script/nm%03d_%03d.bmd", gMtScene->fldMajorId,
                gMtScene->fldMinorId);
        if (H_Cdvd_FileExists(path) == 0)
        {
            result = NULL;
        }
        else
        {
            result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        result = (void*)1;
    }
    return result;
}

/* Polls the request of K_Data_RequestNmScript; once loaded copies the .bmd into Field.nmScript, or takes
 * "field/pack/nmMMM_NNN.bmd" from the cache when the field pack archive is loaded. */
// FUN_001b8710
u32 K_Data_InstallNmScript(HCdvd* request)
{
    char path[76];
    void* source;
    u32 cachedSize;

    if (request == NULL)
    {
        return true;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            s32 fileSize = request->request.fileSize;
            K_Field_Get()->nmScript = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            fileSize = request->request.fileSize;
            memcpy(K_Field_Get()->nmScript, request->request.fileMemory, fileSize);
            H_Cdvd_Destroy(request);
            return true;
        }
    }
    else
    {
        sprintf(path, "field/pack/nm%03d_%03d.bmd",
                gMtScene->fldMajorId, gMtScene->fldMinorId);
        source = H_Cdvd_CacheFindFile(path, &cachedSize);
        if (source != NULL)
        {
            s32 fileSize = cachedSize;
            K_Field_Get()->nmScript = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            fileSize = cachedSize;
            memcpy(K_Field_Get()->nmScript, source, fileSize);
        }
        return true;
    }
    return false;
}

// FUN_001b8870
void K_Data_ReleaseNmScript(void)
{
    if (K_Field_Get()->nmScript != NULL)
    {
        RwFree(K_Field_Get()->nmScript);
        K_Field_Get()->nmScript = NULL;
    }
}

/* Requests the field's NPC script "field/script/nsMMM_NNN.bf" for the current field (NULL when absent, 1 when the
 * field pack archive supplies it). */
// FUN_001b88d0
HCdvd* K_Data_RequestNsScript(void)
{
    char path[128];
    void* result;

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/script/ns%03d_%03d.bf", gMtScene->fldMajorId,
                gMtScene->fldMinorId);
        if (H_Cdvd_FileExists(path) == 0)
        {
            result = NULL;
        }
        else
        {
            result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        result = (void*)1;
    }
    return result;
}

/* Polls the request of K_Data_RequestNsScript; once loaded copies the .bf into Field.nsScript (size in nsScriptSize),
 * or takes "field/pack/nsMMM_NNN.bf" from the cache when the field pack archive is loaded. */
// FUN_001b8960
u32 K_Data_InstallNsScript(HCdvd* request)
{
    char path[76];
    void* source;
    u32 cachedSize;

    if (request == NULL)
    {
        return true;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            s32 fileSize = request->request.fileSize;
            K_Field_Get()->nsScript = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            K_Field_Get()->nsScriptSize = request->request.fileSize;
            fileSize = request->request.fileSize;
            memcpy(K_Field_Get()->nsScript, request->request.fileMemory, fileSize);
            H_Cdvd_Destroy(request);
            return true;
        }
    }
    else
    {
        sprintf(path, "field/pack/ns%03d_%03d.bf",
                gMtScene->fldMajorId, gMtScene->fldMinorId);
        source = H_Cdvd_CacheFindFile(path, &cachedSize);
        if (source != NULL)
        {
            s32 fileSize = cachedSize;
            K_Field_Get()->nsScript = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            K_Field_Get()->nsScriptSize = cachedSize;
            fileSize = cachedSize;
            memcpy(K_Field_Get()->nsScript, source, fileSize);
        }
        return true;
    }
    return false;
}
 

// FUN_001b8ae0
void K_Data_ReleaseNsScript(void)
{
    if (K_Field_Get()->nsScript != NULL)
    {
        RwFree(K_Field_Get()->nsScript);
        K_Field_Get()->nsScript = NULL;
    }
}

#pragma push
/* Removing this loses K_Data_LoadComuTable (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
/* Reads "field/table/comutbl.bin" synchronously (the social link NPC table), copies it into sComuTable and counts its
 * records and the empty ones (id 0xffff). */
// FUN_001b8b40
void K_Data_LoadComuTable(void)
{
    char path[128];
    HCdvd* request;
    ResrcNpcTalkB* record;
    s32 recordCount;
    u32 fileSize;
    const u16 emptyId = 0xffff;
    s32 i;

    sprintf(path, "field/table/comutbl.bin");
    if (H_Cdvd_FileExists(path) == 0)
    {
        return;
    }
    request = H_Cdvd_Request(path, HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(request);
    fileSize = request->request.fileSize;
    sComuTable = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
    fileSize = request->request.fileSize;
    memcpy(sComuTable, request->request.fileMemory, (s32)fileSize);
    recordCount = request->request.fileSize / sizeof(ResrcNpcTalkB);
    sComuTableRecords = recordCount;
    record = sComuTable;
    i = 0;
    while (i < recordCount)
    {
        if (record->id == emptyId)
        {
            sComuTableEmptyRecords++;
        }
        i++;
        record++;
    }
    H_Cdvd_Destroy(request);
}
#pragma pop

/* Retail publishes memory at 0x7ce23c and size at 0x7ce238. The Talk B reader calls the same words
 * gFldObjScrMemory and gFldObjScrSize; the C declarations alone do not express the alias. */
// FUN_001b8c40
void K_Data_LoadNpcComuScript(void)
{
    char path[128];
    HCdvd* request;
    u32 fileSize;
    void* memory;

    sprintf(path, "field/script/npccomu.bf");
    if (H_Cdvd_FileExists(path) == 0)
    {
        return;
    }
    request = H_Cdvd_Request(path, HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(request);
    fileSize = request->request.fileSize;
    memory = sNpcComuScript = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
    sNpcComuScriptSize = request->request.fileSize;
    fileSize = request->request.fileSize;
    memcpy(memory, request->request.fileMemory, (s32)fileSize);
    H_Cdvd_Destroy(request);
}

// FUN_001b8cf0
void K_Data_ReleaseModelDescriptor(FldModelDescriptor* descriptor)
{
    if (descriptor->unk_14 != NULL)
    {
        descriptor->unk_14 = NULL;
        RwFree(NULL);
    }
    if (descriptor->unk_1c != NULL)
    {
        RwFree(descriptor->unk_1c);
        descriptor->unk_1c = NULL;
    }
}

#pragma push
/* Removing this loses K_Data_GetEmptyComuRecord (MATCH nd0 -> MISMATCH nd20) - measured W161. */
#pragma opt_loop_invariants on
/* Return the start of zero-based talk group index, advancing past that many 0xffff separators. Index 0 starts at
 * the table base; too few separators yield the end pointer, not null. */
// FUN_001b8d60
ResrcNpcTalkB* K_Data_GetEmptyComuRecord(u32 index)
{
    ResrcNpcTalkB* record;
    u32 i;
    u32 emptyCount;
    u32 recordCount;
    u16 emptyId;

    record = sComuTable;
    emptyCount = 0;
    i = 0;
    recordCount = sComuTableRecords;
    emptyId = 0xffff;
    while (i < recordCount)
    {
        if (emptyCount == index)
        {
            break;
        }
        if (record->id == emptyId)
        {
            emptyCount++;
        }
        i++;
        record++;
    }
    return record;
}
#pragma pop

/* Measured: K_Data_FindActiveComuRecord nd 13 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001B8DB0
ResrcNpcTalkB* K_Data_FindActiveComuRecord(ResrcNpcTalkB* group)
{
    ResrcNpcTalkB* scan = group;
    u32 i;
    u32 count;
    ResrcNpcTalkB* candidate;
    u32 slot;
    u32 lastMonth;
    u32 lastDay;
    s32 lastTime;

    if (group == NULL)
        return NULL;
    count = 0;
    for (;;) {
        if (scan->id == (u16)-1)
            break;
        count++;
        scan++;
    }
    candidate = group + count;
    candidate--;
    lastMonth = CALENDAR_MONTH_MARCH;
    lastDay = 31;
    lastTime = CALENDAR_TIME_DARK_HOUR;
    // Retail decrements past the first row; the count prevents reading it.
    for (i = 0; i < count; i++, candidate--) {
        const MtScene* scene = gMtScene;
        if (scene->fldMajorId != candidate->mapGroup || scene->fldMinorId != candidate->mapNumber) {
            continue;
        }
        if (clndIsDateInRange(candidate->month, candidate->day, lastMonth, lastDay) == 1) {
            if (candidate->month == clndGetCurrentMonth() && candidate->day == clndGetCurrentDay() &&
                (s32)datGetTime() < lastTime) {
                lastMonth = candidate->month;
                lastDay = candidate->day;
                lastTime = candidate->time;
                continue;
            }
            for (slot = 0; slot < 15; slot++) {
                s32 flag = candidate->excludeFlags[slot];
                if (flag != -1 && datGetFlag(flag) == 1) {
                    break;
                }
            }
            if (slot >= 15) {
                for (slot = 0; slot < 7; slot++) {
                    s32 flag = candidate->requireAny[slot];
                    if (flag != -1 && datGetFlag(flag) == 1) {
                        break;
                    }
                }
                if (slot < 7) {
                    break;
                }
            }
        }
        lastMonth = candidate->month;
        lastDay = candidate->day;
        lastTime = candidate->time;
    }
    if (i >= count) {
        return NULL;
    }
    return candidate;
}
#pragma pop

/* Picks the NPC's talk message: scans the condition list from its last entry and returns the value of the first entry that holds (type 1 always,
 * type 2 when story flag `param` is set, type 3 when `param` equals the NPC's social link level); 0 when none holds. */
// Provisional name: 'Talk': the returned value feeds the talk window request while k_data.h names the table as a spawn condition list
// FUN_001b8fd0
u32 K_Data_SelectNpcTalkMessage(const FldNpcDef* npc, const FldNpcCondition* conditions, u32 byteSize)
{
    const FldNpcCondition* cond;
    u32 count;
    u32 i;
    u32 result;

    count = byteSize / sizeof(FldNpcCondition);
    cond = conditions + count - 1;
    result = 0;
    for (i = 0; i < count; i++)
    {
        if (cond->type == 1)
        {
            result = cond->value;
            break;
        }
        else if (cond->type == 2)
        {
            if (datGetFlag(cond->param) == 1)
            {
                result = cond->value;
                break;
            }
        }
        else if (cond->type == 3)
        {
            if ((s32)cond->param == datGetSocialLinkLevel(npc->comuId))
            {
                result = cond->value;
                break;
            }
        }
    }
    return result;
}
// W419 rejected probes (verify.py; nd/object/window and nd/object rate):
// K_Data_UpdateReadStartupDataTask removing the not-loaded request assignment: 96/408/416 (0.2353) -> 128/396/416 (0.3232).
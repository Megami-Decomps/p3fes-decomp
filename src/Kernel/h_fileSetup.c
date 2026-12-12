#include "Kernel/h_fileSetup.h"
#include "sce/libcdvd.h"
#include "mc.h"
#include "h_pad.h"
#include "Kernel/h_memcard.h"
#include "include_asm.h"
#include "Kernel/h_malloc.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/battle.h"
#include "Kosaka/k_data.h"
#include "h_cdvd.h"
#include "h_dbprt.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "Main/g_data.h"
#include "Script/scrTraceCode.h"
#include "pcId.h"
#include "Main/Battle/Data/datPersonaTypes.h"













typedef void (*HmallocReleaser)(void*);
typedef KwlnTask* (*HmallocStepCallback)();

#define HMALLOC_ENGINE_ALLOC(count, size, flags) RwCalloc((count), (size), (flags))
#define HMALLOC_ENGINE_FREE(memory) RwFree((memory))


typedef struct HmallocImportedSocialStats
{
    u8 unused0000[0x3c]; /* part of a whole-struct copy; no code reads it */
    s16 academics;
    s16 charm;
    s16 courage;
    u8 unused0042[0x0e]; /* part of a whole-struct copy; no code reads it */
} HmallocImportedSocialStats;

static HmallocImportedSocialStats* sHmallocResourceA;
static DatPersonaWork* sHmallocResourceB;
static u32* sHmallocResourceC;
static void* sHmallocResourceD;
static KwlnTask* sHmallocControllerTask;

extern s32 func_00510e30(void);
extern s32 func_00509ed0(const char* path);
extern s32 func_0050a100(s32 file, void* entry);
extern void func_00509f98(s32 file);
extern s32 strcmp(const char* path, const char* name);


















/* Steps the Journey's (Honpen) file setup: creates its three child tasks one after another (the item table read,
 * btlCreateTableReloadTask, K_Data_CreateReadStartupDataTask) and waits for each to finish (state 3) before starting
 * the next; stops when the list reaches its NULL entry. */
// FUN_001927B0
static void* hmallocUpdateHonpenFileSetupTask(KwlnTask* task)
{
    HFileSetupStepWork* work = (HFileSetupStepWork*)task->workData;
    HmallocStepCallback callbacks[4] = {hmallocCreateHonpenItemTblDataReadTask, btlCreateTableReloadTask, K_Data_CreateReadStartupDataTask, NULL};

    switch (work->state)
    {
        case 0:
            if (callbacks[work->step] == NULL)
            {
                return KWLNTASK_STOP;
            }
            work->childTask = callbacks[work->step]();
            work->state += 1;
            break;
        case 1:
            if (kwlnTaskGetState(work->childTask) == KWLNTASK_STATE_DESTROY)
            {
                work->step += 1;
                work->state = 0;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001928A0
static void hmallocDestroyHonpenFileSetupTask(KwlnTask* task)
{
    HMALLOC_ENGINE_FREE(task->workData);
}

// FUN_001928D0
KwlnTask* hmallocCreateHonpenFileSetupTask(void)
{
    void* work;
    KwlnTask* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "HonpenFileSetup", hmallocUpdateHonpenFileSetupTask, hmallocDestroyHonpenFileSetupTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    datSetScenarioMode(0);
    return task;
}

/* Steps the Answer's (Gojitudan) file setup: the same sequence as the Honpen one with the Answer's item table read
 * task, btlCreateAnswerTableReloadTask and K_Data_CreateReadStartupDataAnswerTask. */
// FUN_00192980
static void* hmallocUpdateGojitudanFileSetupTask(KwlnTask* task)
{
    HFileSetupStepWork* work = (HFileSetupStepWork*)task->workData;
    HmallocStepCallback callbacks[4] = {hmallocCreateGojitudanItemTblDataReadTask, btlCreateAnswerTableReloadTask, K_Data_CreateReadStartupDataAnswerTask, NULL};

    switch (work->state)
    {
        case 0:
            if (callbacks[work->step] == NULL)
            {
                return KWLNTASK_STOP;
            }
            work->childTask = callbacks[work->step]();
            work->state += 1;
            break;
        case 1:
            if (kwlnTaskGetState(work->childTask) == KWLNTASK_STATE_DESTROY)
            {
                work->step += 1;
                work->state = 0;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00192A70
static void hmallocDestroyGojitudanFileSetupTask(KwlnTask* task)
{
    HMALLOC_ENGINE_FREE(task->workData);
}

// FUN_00192AA0
KwlnTask* hmallocCreateGojitudanFileSetupTask(void)
{
    void* work;
    KwlnTask* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "GojitudanFileSetup", hmallocUpdateGojitudanFileSetupTask, hmallocDestroyGojitudanFileSetupTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    datSetScenarioMode(1);
    return task;
}

/* Debug scenario chooser: draws 'HONPEN' or 'GOJITUDAN' at (4, 4), toggles the choice with the repeating Up / Down of
 * pad 1 and, on Cross, creates the matching file setup task (which sets the scenario mode to 0 or 1) and waits until
 * it has finished. */
// FUN_00192B50
static void* hmallocUpdateChoiceDataFileSetupTask(KwlnTask* task)
{
    HFileSetupStepWork* work;
    u32 state;
    RwV2d position;
    void* workMemory;
    KwlnTask* created;

    work = (HFileSetupStepWork*)task->workData;
    state = work->state;
    switch (state)
    {
        case 0:
            work->state = 1;
            break;
        case 1: {
            const char* labels[2] = {"HONPEN", "GOJITUDAN"};
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0)
            {
                switch (work->step)
                {
                    case 0:
                        workMemory = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
                        if (workMemory == NULL)
                        {
                            created = NULL;
                        }
                        else
                        {
                            created = kwlnTaskCreateWithAutoPriority(
                                NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "HonpenFileSetup",
                                hmallocUpdateHonpenFileSetupTask,
                                hmallocDestroyHonpenFileSetupTask, workMemory);
                            if (created == NULL)
                            {
                                created = NULL;
                            }
                            else
                            {
                                datSetScenarioMode(0);
                            }
                        }
                        work->childTask = created;
                        break;
                    default:
                        workMemory = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
                        if (workMemory == NULL)
                        {
                            created = NULL;
                        }
                        else
                        {
                            created = kwlnTaskCreateWithAutoPriority(
                                NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "GojitudanFileSetup",
                                hmallocUpdateGojitudanFileSetupTask,
                                hmallocDestroyGojitudanFileSetupTask, workMemory);
                            if (created == NULL)
                            {
                                created = NULL;
                            }
                            else
                            {
                                datSetScenarioMode(1);
                            }
                        }
                        work->childTask = created;
                        break;
                }
                work->state = 2;
            }
            else
            {
                u32 flags = gPads[HPAD_PORT_1].btn.justPressedRepeat;
                if ((flags & 0x1000) != 0)
                {
                    work->step = work->step + 1;
                    work->step &= 1;
                }
                else if ((flags & 0x4000) != 0)
                {
                    work->step = work->step + 1;
                    work->step &= 1;
                }
            }
            position.x = 4.0f;
            position.y = 4.0f;
            H_Dbprt_FmtAt(position, "%s", labels[work->step]);
            break;
        }
        case 2:
            if (kwlnTaskGetState(work->childTask) == KWLNTASK_STATE_DESTROY)
            {
                return KWLNTASK_STOP;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00192DB0
static void hmallocDestroyChoiceDataFileSetupTask(KwlnTask* task)
{
    HMALLOC_ENGINE_FREE(task->workData);
}

// FUN_00192DE0
void* hmallocCreateChoiceDataFileSetupTask(void)
{
    void* work;
    void* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "ChoiceDataFileSetup", hmallocUpdateChoiceDataFileSetupTask, hmallocDestroyChoiceDataFileSetupTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}

/* measured: hmallocApplyCarryOverImport nd 205 -> 0 with opt_propagation off (local flag table and indexed word loads). */
#pragma push
#pragma opt_propagation off
// FUN_00192E70
static void hmallocApplyCarryOverImport(void)
{
    // The retail table terminates with zero, before the import loop reaches its cap.
    s32 flagIds[40] = {
        0x12e0, 0x204, 0x20a, 0x20b, 0x207, 0x208, 0x209, 0x20e,
        0x20d, 0x210, 0x211, 0x20c, 0x213, 0x12e1, 0x215, 0x216,
        0x217, 0x218, 0x219, 0x21a, FLG_FUSION_MESSIAH_UNLOCKED, 0x13d0, 0x13d1, 0x13d2,
        0x13d3, 0x13d4, 0x13d5, 0x13d6, 0x13d7, 0x13d8, 0x13d9, 0x13da,
        0x13db, 0x13dc, 0x13dd, 0x13de, 0x13df, 0x13e0, 0x13e1, 0x0
    };
    DatPersonaWork persona;
    const HmallocImportedSocialStats* importedSocialStats;
    const DatPersonaWork* importedPersonas;
    s32 i;
    s32 j;

    importedSocialStats = sHmallocResourceA;
    datSetAcademicPoint(PC_HERO, importedSocialStats->academics);
    datSetCharmPoint(PC_HERO, importedSocialStats->charm);
    datSetCouragePoint(PC_HERO, importedSocialStats->courage);

    for (i = 0; i < 0x100; i++) {
        const s32* entry = &flagIds[i];
        s32 flagId = *entry;
        const u32* word;
        u32 mask;

        if (flagId == 0) {
            break;
        }
        word = sHmallocResourceC + flagId / 32;
        mask = 1u << (flagId % 32);
        datSetFlag(flagId, (mask & *word) != 0);
    }

    importedPersonas = sHmallocResourceB;
    for (j = 0; j < 0x100; j++) {
        const DatPersonaWork* source = &importedPersonas[j];
        if (source->flags & PERSONA_FLAG_VALID) {
            memset(&persona, 0, sizeof(persona));
            datPersonaInit(&persona, source->id);
            persona.flags |= PERSONA_FLAG_VALID;
            datRegisterInCompendium(&persona);
        }
    }
}
#pragma pop


extern KwlnTask* mcCreateProcTask(KwlnTask* parentTask, u32 mode);

static inline void hmallocReleaseImportResources(void)
{
    if (sHmallocResourceA != NULL) {
        RwFree(sHmallocResourceA);
    }
    if (sHmallocResourceB != NULL) {
        RwFree(sHmallocResourceB);
    }
    if (sHmallocResourceC != NULL) {
        RwFree(sHmallocResourceC);
    }
    if (sHmallocResourceD != NULL) {
        RwFree(sHmallocResourceD);
    }
    sHmallocResourceA = NULL;
    sHmallocResourceB = NULL;
    sHmallocResourceC = NULL;
    sHmallocResourceD = NULL;
}

/* Carry-over import ('Hikitugi'): allocates the import buffers, opens the memory-card load window for the other
 * game's save (gMcOtherGameSaveMode = 1), and when a save was loaded applies it with hmallocApplyCarryOverImport;
 * reports success (state 1) or nothing loaded (state -1) and stops. */
// FUN_00193020
static void* hmallocUpdateHikitugiDataProcTask(KwlnTask* task)
{
    HFileSetupControllerWork* work = task->workData;

    switch (work->phase) {
    case 0:
        {
            hmallocReleaseImportResources();
            sHmallocResourceA = RwCalloc(1, sizeof(*sHmallocResourceA), 0x40000);
            sHmallocResourceB = RwCalloc(1, 0x100 * sizeof(*sHmallocResourceB), 0x40000);
            sHmallocResourceC = RwCalloc(1, 0x2c0, 0x40000);
            sHmallocResourceD = RwCalloc(1, 0x2c, 0x40000);
            gMcSaveLoaded = 0;
            gMcOtherGameSaveMode = 1;
            work->transitionTask = mcCreateProcTask(task, 0);
            work->phase = 1;
        }
        break;
    case 1:
        if (kwlnTaskGetState(work->transitionTask) == KWLNTASK_STATE_DESTROY) {
            gMcOtherGameSaveMode = 0;
            if (gMcSaveLoaded) {
                work->state = 1;
                hmallocApplyCarryOverImport();
                gMcSaveLoaded = 0;
                hmallocReleaseImportResources();
                work->phase = 3;
            } else {
                hmallocReleaseImportResources();
                work->state = -1;
                work->phase = 3;
            }
        }
        break;
    case 3:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00193320
static void hmallocDestroyHikitugiDataProcTask(KwlnTask* task)
{
    void* work;

    work = task->workData;
    if (sHmallocResourceA != NULL)
    {
        HMALLOC_ENGINE_FREE(sHmallocResourceA);
    }
    if (sHmallocResourceB != NULL)
    {
        HMALLOC_ENGINE_FREE(sHmallocResourceB);
    }
    if (sHmallocResourceC != NULL)
    {
        HMALLOC_ENGINE_FREE(sHmallocResourceC);
    }
    if (sHmallocResourceD != NULL)
    {
        HMALLOC_ENGINE_FREE(sHmallocResourceD);
    }
    HMALLOC_ENGINE_FREE(work);
}

// FUN_001933D0
static s32 hmallocCmdStartCarryOverImport(void)
{
    void* work;
    KwlnTask* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
    if (work == NULL)
    {
        task = NULL;
    }
    else
    {
        task = kwlnTaskCreateWithAutoPriority(
            NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "HikitugiDataProc",
            hmallocUpdateHikitugiDataProcTask,
            hmallocDestroyHikitugiDataProcTask, work);
        if (task == NULL)
        {
            task = NULL;
        }
    }
    sHmallocControllerTask = task;
    return 1;
}

// FUN_00193460
static s32 hmallocCmdPollCarryOverImport(void)
{
    HFileSetupControllerWork* work;
    s32 state;

    if (kwlnTaskGetState(sHmallocControllerTask) == KWLNTASK_STATE_DESTROY)
    {
        sHmallocControllerTask = NULL;
        return 1;
    }
    work = (HFileSetupControllerWork*)sHmallocControllerTask->workData;
    state = work->state;
    if (state == 1)
    {
        scrSetIntReturnVal(1);
    }
    else if (state == -1)
    {
        scrSetIntReturnVal(0);
    }
    return 0;
}

/* Disc check: shows the card-window messages 0x16 / 0x18 / 0x1a / 0x1b while it polls the drive and reads the root
 * directory 'cdrom0:\' for the boot file 'SLPM_664.45;1', then asks for the other disc and looks for 'SLPM_666.89;1';
 * closes the message and stops when the second is found. */
// FUN_001934F0
static void* hmallocUpdateTstDvdChkDrawTask(KwlnTask* task)
{
    HFileSetupSaveWork* work;
    s32 status;
    s32 file;
    s32 i;

    work = (HFileSetupSaveWork*)task->workData;
    switch (work->state)
    {
        case 0:
            work->handle = mcCreateWndProcTask(task, 1);
            work->state = 1;
            work->busy = 0;
            work->found = 0;
            break;

        case 1:
            mcShowMessage(work->handle, MC_MSG_NOTICE_22);
            work->state = 3;
            work->busy = 0;
            work->pending = 0;
            break;

        case HFILE_DISC_IDLE:
            break;

        case HFILE_DISC_CHECK_SLPM_664_45:
        {
            u8 entryB[272];
            u8 entryA[64];
            if (work->busy == 0)
            {
                status = func_00510e30();
                if (status == 0)
                {
                    work->pending = 1;
                }
                else if (work->pending != 0)
                {
                    if (status == HFILE_DISC_SCAN_ROOT)
                    {
                        work->pending = 0;
                        file = func_00509ed0("cdrom0:\\");
                        if (file >= 0)
                        {
                            work->entryCount = 0;
                            for (i = 0; i < 0x14; i++)
                            {
                                if (func_0050a100(file, entryA) > 0)
                                {
                                    work->entryCount += 1;
                                    if (strcmp("SLPM_664.45;1",
                                                      (const char*)entryB) == 0)
                                    {
                                        work->found = 1;
                                    }
                                }
                            }
                            func_00509f98(file);
                        }
                        if (work->found != 0)
                        {
                            mcShowMessage(work->handle, MC_MSG_NOTICE_24);
                            work->state = 4;
                        }
                        else
                        {
                            mcShowMessage(work->handle, MC_MSG_NOTICE_26);
                        }
                    }
                    else if (status == SCECdUNKNOWN || status == SCECdPSCD ||
                             status == SCECdPSCDDA || status == SCECdPS2CD ||
                             status == SCECdPS2CDDA || (u32)(status - 0xfd) < 3)
                    {
                        mcShowMessage(work->handle, MC_MSG_NOTICE_26);
                        work->pending = 0;
                    }
                }
            }
            break;
        }

        case HFILE_DISC_RESET_FOR_SECOND_DISC:
            work->state = 5;
            work->found = 0;
            work->busy = 0;
            break;

        case HFILE_DISC_CHECK_SLPM_666_89:
        {
            u8 entryB[272];
            u8 entryA[64];
            status = func_00510e30();
            if (status == 0)
            {
                work->pending = 1;
            }
            else if (work->pending != 0)
            {
                if (status == HFILE_DISC_SCAN_ROOT)
                {
                    work->pending = 0;
                    file = func_00509ed0("cdrom0:\\");
                    if (file >= 0)
                    {
                        work->entryCount = 0;
                        for (i = 0; i < 0x14; i++)
                        {
                            if (func_0050a100(file, entryA) > 0)
                            {
                                work->entryCount += 1;
                                if (strcmp("SLPM_666.89;1",
                                                  (const char*)entryB) == 0)
                                {
                                    work->found = 1;
                                }
                            }
                        }
                        func_00509f98(file);
                    }
                    if (work->found != 0)
                    {
                        mcCloseMessage(work->handle);
                        return KWLNTASK_STOP;
                    }
                    mcShowMessage(work->handle, MC_MSG_NOTICE_27);
                    work->pending = 0;
                }
                else if (status == SCECdUNKNOWN || status == SCECdPSCD ||
                         status == SCECdPSCDDA || status == SCECdPS2CD ||
                         status == SCECdPS2CDDA || (u32)(status - 0xfd) < 3)
                {
                    mcShowMessage(work->handle, MC_MSG_NOTICE_27);
                    work->pending = 0;
                }
            }
            break;
        }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001938B0
static void hmallocDestroyTstDvdChkDrawTask(KwlnTask* task)
{
    HMALLOC_ENGINE_FREE(task->workData);
}

// FUN_001938E0
KwlnTask* hmallocCreateTstDvdChkDrawTask(KwlnTask* parent)
{
    void* work;
    KwlnTask* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0x1420, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_TstDvdChkDraw", hmallocUpdateTstDvdChkDrawTask, hmallocDestroyTstDvdChkDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}

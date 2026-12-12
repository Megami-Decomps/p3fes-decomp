#include "Main/Game/gm_root.h"
#include "Main/datAuxData.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "Kernel/Kwln/kwln.h"
#include "g_flags.h"
#include "Main/Game/game_support.h"
#include "Main/OpEd/op_root.h"
#include "datCalendar.h"



static GmRootWork* sWork; // 007ce38c
static u32 sResult; // 007ce390


void gmRootStartOpeningTask(void);
void gmRootStartCalendarTask(void);
u32 datGetScenarioMode(void);
void datSetScenarioIndex(u32 arg);
u32 clndReturnZeroStub(void);
void clndBeforeGameOverCalendarRestartStub(void);
KwlnTask* bootupCheckMemcardCreateTask(KwlnTask* parentTask);

void* gmRootUpdateTask(KwlnTask* gmRootTask);
void gmRootDestroyTask(KwlnTask* gmRootTask);
/* Per-frame state machine of the game root: state 0 starts the opening task after the memory-card check ended; state
 * 1 creates the calendar task from the opening's result (new game, continue, or the Aiges calendar in The Answer);
 * state 2 counts aux data 0x2f (saturating) and, once the calendar task ends, restarts the calendar (flag 0x1413) or
 * the opening. */
// FUN_00266140
void gmRootUpdate()
{
    GmRootWork* work;
    s32 result;
    u32 value;
    u32 flags;

    K_ASSERT(sWork != NULL, 90);
    work = sWork;
    flags = work->flags;
    if (!(~flags & GMROOT_FLAG_ACTIVE))
    {
        if ((flags & GMROOT_FLAG_UNK2) &&
            kwlnTaskExists(work->openingTask) == 0)
        {
            work->openingResult = sResult;
            work->flags &= ~GMROOT_FLAG_UNK2;
        }
        if ((work->flags & GMROOT_FLAG_UNK4) &&
            kwlnTaskExists(work->calendarTask) == 0)
        {
            work->flags &= ~GMROOT_FLAG_UNK4;
        }

        switch (work->state)
        {
            case 0:
                if (kwlnTaskExists(work->chkMemcardTask) == 0)
                {
                    gmRootStartOpeningTask();
                    return;
                }
                break;
            case 1:
                if (!(work->flags & GMROOT_FLAG_UNK2))
                {
                    result = work->openingResult;
                    switch (result)
                    {
                        case 0:
                            if (datGetScenarioMode() != 0)
                            {
                                datSetScenarioIndex(0);
                                work->calendarTask = clndCreateAigesCalendarTask(NULL);
                            }
                            else
                            {
                                clndNewGameStartStub(0);
                                work->calendarTask = clndCreateNewGameTask();
                            }
                            break;
                        case 1:
                            if (datGetScenarioMode() != 0)
                            {
                                work->calendarTask = clndCreateAigesCalendarTask(NULL);
                            }
                            else
                            {
                                work->calendarTask = clndCreateTask();
                            }
                            break;
                        default:
                            K_ASSERT(false, 188);
                            break;
                    }
                    work->flags |= GMROOT_FLAG_UNK4;
                    work->state = 2;
                    return;
                }
                break;
            case 2:
                if (datGetFlag(FLG_INHIBIT_PLAY_TIME_INCREMENT) == 0)
                {
                    value = datGetAuxData(DATAUX_PLAY_TIME_FRAMES);
                    if (value != 0x7fffffff)
                    {
                        value++;
                    }
                    datSetAuxData(DATAUX_PLAY_TIME_FRAMES, value);
                }
                if (!(work->flags & GMROOT_FLAG_UNK4))
                {
                    if (datGetFlag(FLG_EVENT_GAMEOVER_CHOICE) != 0)
                    {
                        gmRootStartCalendarTask();
                        return;
                    }
                    gmRootStartOpeningTask();
                }
                break;
        }
    }
}

static inline KwlnTask* createTask(KwlnTask* parent)
{
    GmRootWork* work;
    KwlnTask* task;

    work = RwMalloc(sizeof(GmRootWork), rwMEMHINTDUR_GLOBAL);
    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "game root",
                                          gmRootUpdateTask,
                                          gmRootDestroyTask,
                                          work);

    work->flags = 0;
    work->task = task;

    sWork = work;

    return task;
}

// FUN_002663c0
void gmRootStartOpeningTask(void)
{
    GmRootWork* work;

    K_ASSERT(sWork != NULL, 90);
    work = sWork;
    kwlnInitGameData();
    work->openingTask = opRootCreateTask(work->task);
    work->flags |= GMROOT_FLAG_UNK2;
    work->state = 1;
}

// FUN_00266430
void gmRootStartCalendarTask(void)
{
    GmRootWork* work;

    K_ASSERT(sWork != NULL, 90);
    work = sWork;
    K_ASSERT(clndReturnZeroStub(), 0xfd);
    clndBeforeGameOverCalendarRestartStub();
    work->calendarTask = clndCreateTask();
    work->flags |= GMROOT_FLAG_UNK4;
    work->state = 2;
}

// FUN_002664c0
KwlnTask* gmRootCreateTask(KwlnTask* parent)
{
    GmRootWork* work;
    KwlnTask* task;

    task = createTask(parent);

    K_ASSERT(sWork != NULL, 90);

    work = sWork;
    work->chkMemcardTask = bootupCheckMemcardCreateTask(work->task);
    work->state = 0;
    work->flags |= GMROOT_FLAG_ACTIVE;

    return task;
}



// FUN_00266590
void* gmRootUpdateTask(KwlnTask* gmRootTask)
{
    gmRootUpdate();

    K_ASSERT(sWork != NULL, 90);

    if (sWork->flags & GMROOT_FLAG_ACTIVE)
    {
        return KWLNTASK_CONTINUE;
    }

    return KWLNTASK_STOP;
}

// FUN_00266600
void gmRootDestroyTask(KwlnTask* gmRootTask)
{
    K_ASSERT(sWork != NULL, 90);

    sWork = NULL;
    RwFree(gmRootTask->workData);
}


// FUN_00266660
void gmRootSetResult(u32 result)
{
    sResult = result;
}

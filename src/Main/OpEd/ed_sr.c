#include "rw/rwcore.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Utils.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_fade.h"
#include "g_flags.h"
#include "Main/g_data.h"
#include "Main/OpEd/ed_scroll.h"
#include "Main/OpEd/ed_res.h"
#include "Main/OpEd/ed_sr.h"

/* GP-owned work records are shared with the adjacent opening/ending TU. */

/* EdResTailWork::mode of the ending scroll tail. */
typedef enum EdSrMode
{
    EDSR_MODE_LOAD     = 0, /* waits for the archive request, H_Fade_FadeIn */
    EDSR_MODE_FADE_IN  = 1, /* fade done -> edSrStartCredits */
    EDSR_MODE_CREDITS  = 2, /* until the scroll and the movie ended, then H_Fade_FadeOut */
    EDSR_MODE_FADE_OUT = 3 /* clears the running flag when the fade ended */
} EdSrMode;

/* Work area of the ending scroll tail (gEdSrWork). */
typedef struct EdResTailWork
{
    u32 flags;            // 0x0000
    void* parent;         // 0x0004
    u8  pad_08[0x1244]; // 0x0008
    s32 mode;             // 0x124c
    KwlnTask* task;       // 0x1250
    u32 frame;         // 0x1254 // Provisional name: the counter is only set and incremented and nothing reads it so frame is the counting role and not a named use of the value
} EdResTailWork;

#include "h_cdvd.h"
#include "h_sfdply.h"





































/* State machine of the staff roll task: waits for the archive, fades in, starts the credits, waits until the
 * scroll and the movie end, fades out and stops; also runs edResUpdate and edScrollUpdate every frame. */
// FUN_0027b0b0
void edSrUpdate(void)
{
    EdResTailWork* work;
    u32 state;

    if (gEdSrWork == NULL) {
        K_Assert("ed_sr.c", 0x3d);
    }
    work = (EdResTailWork*)gEdSrWork;
    if ((~work->flags & 1) != 0) {
        return;
    }
    state = work->mode;
    switch (state) {
    case EDSR_MODE_LOAD:
        if (edResCheckRequest() == 0) {
            H_Fade_FadeIn();
            work->mode = EDSR_MODE_FADE_IN;
        }
        break;
    case EDSR_MODE_FADE_IN:
        if (H_Fade_IsFadeOutDone() != 0) {
            edSrStartCredits();
        }
        break;
    case EDSR_MODE_CREDITS:
        work->frame++;
        if (edScrollIsRunning() == 0 &&
            kwlnTaskExists(work->task) == 0) {
            H_Fade_FadeOut();
            work->mode = EDSR_MODE_FADE_OUT;
        }
        break;
    case EDSR_MODE_FADE_OUT:
        if (H_Fade_IsFadeOutDone() != 0) {
            work->flags &= ~1u;
        }
        break;
    }
    edResUpdate();
    edScrollUpdate();
}

/* Chooses the ending movie (Journey: 0x20 or 0x21 by flag 0xb8e, Answer: 0x2a), starts the scroll and the movie
 * task and enters the credits mode. */
// FUN_0027b200
void edSrStartCredits(void)
{
    EdResTailWork* work;
    u32 id;
    KwlnTask* task;

    if (gEdSrWork == NULL) {
        K_Assert("ed_sr.c", 0x3d);
    }
    work = (EdResTailWork*)gEdSrWork;
    if (datGetScenarioMode() == 0) {
        if (datGetFlag(FLG_STAFF_ROLL_A) != 0) {
            id = 0x20;
        } else {
            id = 0x21;
        }
    } else {
        id = 0x2a;
    }
    edScrollStart();
    task = H_SfdPlay_CreateTaskForStaffRoll(work->parent, id);
    work->task = task;
    work->frame = 0;
    work->mode = EDSR_MODE_CREDITS;
}

// FUN_0027b2b0
void* edSrUpdateEdsrTask(KwlnTask* task)
{
    edSrUpdate();
    if (gEdSrWork == NULL) {
        K_Assert("ed_sr.c", 0x3d);
    }
    return (gEdSrWork[0] & 1) != 0 ? KWLNTASK_CONTINUE : KWLNTASK_STOP;
}

// FUN_0027b310
void* edSrUpdateEdsrDrawTask(KwlnTask* task)
{
    void* saved;

    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != 0) {
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &saved);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
        if (gEdSrWork == NULL) {
            K_Assert("ed_sr.c", 0x3d);
        }
        if ((~gEdSrWork[0] & 1) == 0) {
            edScrollDraw();
        }
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, saved);
        RwCameraEndUpdate(kwlnGetMainCamera());
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0027b3f0
void edSrDestroyEdsrTask(KwlnTask* task)
{
    if (gEdSrWork == NULL) {
        K_Assert("ed_sr.c", 0x3d);
    }
    edScrollShutdown();
    edResShutdown();
    RwFree(task->workData);
}

/* Creates the 'edsr' staff roll task on the first call (resources, scroll, archive request) and returns 0 while it
 * runs, 1 once the task has ended. It is script command 468 (retail gScrCmdTable row {0x0027b460, 0 parameters}),
 * polled by the story-script procedures Game_Ending_StaffRoll and phase_end. */
// FUN_0027b460
u32 edSrRunCredits(void)
{
    u32* root;
    KwlnTask* task;
    void* resource;

    if (gEdSrTask == NULL) {
        root = RwMalloc(0x1258, rwMEMHINTDUR_GLOBAL);
        task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_GAME_ROOT_BASE, "edsr",
                                              edSrUpdateEdsrTask,
                                              edSrDestroyEdsrTask, root);
        resource = kwlnTaskInitEx("edsr draw", KWLN_PRIO_EDSR_DRAW, 1, 2,
                                  edSrUpdateEdsrDrawTask, NULL, NULL);
        root[2] = (u32)resource;
        kwlnTaskAddChild(task, resource);
        root[0] = 0;
        edResInit(root + 3);
        edSrInitScrollWork(root + 7);
        root[1] = (u32)task;
        gEdSrWork = root;
        if (root == NULL) {
            K_Assert("ed_sr.c", 0x3d);
        }
        root = gEdSrWork;
        edResRequest();
        root[0x493] = 0;
        root[0] |= 1;
        gEdSrTask = task;
        return 0;
    }
    if (kwlnTaskExists(gEdSrTask) == 0) {
        gEdSrTask = NULL;
        return 1;
    }
    return 0;
}









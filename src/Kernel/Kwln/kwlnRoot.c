#include "Kernel/Kwln/kwlnRoot.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "rw/rwcore.h"
#include "temporary.h"
#include "h_snd.h"
#include "h_fade.h"
#include "h_dbprt.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Main/Game/gm_root.h"
#include "h_chrdsp.h"
#include "Yajima/y_misc.h"
#include "Kosaka/k_spipe.h"
#include "rw/rprandom.h"
#include "sce/eeregs.h"
#include "uttmx.h"
#include "Scene/mt_scene.h"
#include "h_pad.h"
#include "h_cutin.h"
#include "Kernel/h_fileSetup.h"
#include "rwEngineCalls.h"


KwlnTask* kwlnRootCreate2DDrawBeginTask();
KwlnTask* kwlnRootCreate2DDrawBeginPreEndTask();
KwlnTask* kwlnRootCreate2DDrawEndTask();
KwlnTask* kwlnRootCreate3DOn2DZClearTask();
KwlnTask* kwlnRootCreate3DOn2DDrawBeginTask();
KwlnTask* kwlnRootCreate3DOn2DDrawEndTask();
KwlnTask* kwlnRootCreateEtcDrawTask();
KwlnTask* K_SPipe_Create3DDrwTask(KwlnTask* rootTask);
KwlnTask* kwlnRootCreateDrawBustupTask();
KwlnTask* kwlnRootCreateEtcDrawBeginTask();
KwlnTask* kwlnRootCreateEtcDrawEndTask();
KwlnTask* kwlnRootCreateShowRasterTask();
extern u32 gKwlnRootUnused12c; /* write-only: kwlnRootUpdateTask state 1 stores 0, nothing reads it */
extern u32 gKwlnRootUnused114; /* write-only: kwlnRootUpdateTask state 2 stores 1 before gmRootCreateTask, nothing reads it */
extern RwGlobals rwGlobals;

#define KWLN_ALLOC2(size, flags) RwMalloc((size), (flags))
#define KWLN_FREE(memory) RwFree(memory)
#define KWLN_ALLOC3(count, size, flags) RwCalloc((count), (size), (flags))
void* func_004c9ed0(RwCamera* camera, u32 dev, u32 flags);
int func_004c4d20(void);
void* func_004cdc70(void* image, RwRaster* raster);
void func_004c7cf0(s32 value);
void hsfdAsyncResumeWorker(void);
void hsfdAsyncStepQueue(void);
void func_005810f0(void);


/* Update of the 'rootProc' task: state 0 waits for sound bank slot 0 and creates the frame's draw tasks (scene draw,
 * 3D draw, 2D / 3D-on-2D / etc draw begin and end, bust-up, show raster) as children; states 1-3 clear the hold flag
 * and create the game root (gmRootCreateTask); states 5-6 run the choice-data file setup and re-initialise the game
 * data. */
// FUN_00198650
void* kwlnRootUpdateTask(KwlnTask* rootTask)
{
    KwlnRootWork* work;
    KwlnTask* task;

    work = rootTask->workData;
    switch (work->state)
    {
        case 0:
            H_Pad_Update();
            if (H_Snd_IsBankSlotReady(HSND_BANK_COMMON_SE) != 0)
            {
                K_SceneDraw_CreateTasks(rootTask);
                K_SPipe_Create3DDrwTask(rootTask);
                task = kwlnRootCreate2DDrawBeginTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreate2DDrawBeginPreEndTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreate2DDrawEndTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreate3DOn2DZClearTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreate3DOn2DDrawBeginTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreate3DOn2DDrawEndTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreateDrawBustupTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreateEtcDrawBeginTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreateEtcDrawTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreateEtcDrawEndTask();
                kwlnTaskAddChild(rootTask, task);
                task = kwlnRootCreateShowRasterTask();
                kwlnTaskAddChild(rootTask, task);
                work->state++;
            }
            break;
        case 1:
            H_Pad_Update();
            gKwlnRootUnused12c = 0;
            work->state++;
            break;
        case KWLN_ROOT_TRY_CREATE_GAME_ROOT:
            if (work->hmallocTask == NULL)
            {
                kwlnSetFlags(KWLN_FLAG_HOLD_DRAW_TASKS, 0);
                gKwlnRootUnused114 = 1;
                gmRootCreateTask(rootTask);
            }
            work->state = 3;
            break;
        case KWLN_ROOT_WATCH_HMALLOC_TASK:
            if (work->hmallocTask != NULL && kwlnTaskExists(work->hmallocTask) == 0)
            {
                work->hmallocTask = NULL;
                work->state = 2;
            }
            break;
        case KWLN_ROOT_STOP:
            return KWLNTASK_STOP;
        case KWLN_ROOT_START_CHOICE_DATA:
            kwlnSetFlags(KWLN_FLAG_HOLD_DRAW_TASKS, 0);
            work->hmallocTask = hmallocCreateChoiceDataFileSetupTask();
            work->state = 6;
            break;
        case KWLN_ROOT_WAIT_CHOICE_DATA:
            if (kwlnTaskExists(work->hmallocTask) == 0)
            {
                kwlnInitGameData();
                work->hmallocTask = NULL;
                work->state = 2;
            }
            break;
    }

    return KWLNTASK_CONTINUE;
}

void H_Snd_StopBgm();

// FUN_001988f0
void kwlnRootDestroyTask(KwlnTask* rootTask)
{
    H_Snd_StopBgm();
    MT_Scene_Destroy();

    (rwGlobals.memFuncs.RwFree)(rootTask->workData);
}

// FUN_00198940
KwlnTask* kwlnRootCreateTask()
{
    KwlnTask* rootTask;
    KwlnRootWork* work;

    work = (rwGlobals.memFuncs.RwCalloc)(1, sizeof(KwlnRootWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    rootTask = kwlnTaskInit("rootProc", 0, kwlnRootUpdateTask, kwlnRootDestroyTask, work);
    H_Snd_LoadBankFile(HSND_BANK_COMMON_SE, 1);
    H_Snd_LoadBankFile(HSND_BANK_BATTLE_SE, 2);

    return rootTask;
}

// FUN_001989e0
void* kwlnRootUpdate2DDrawBeginTask(KwlnTask* drawBegin2dTask)
{
    RwCameraClear(kwlnGetMainCamera(), kwlnGetClearColor(), rwCAMERACLEARZ);
    if (kwlnCameraBeginUpdate() != NULL)
    {
        kwlnSetFlags(KWLN_FLAG_ERR | KWLN_FLAG_3DDRAW, false);
        kwlnSetFlags(KWLN_FLAG_2DDRAW, true);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, false);
        campD8UpdateSpritePacks();
        campD8DrawLiveSprites();
    }
    else
    {
        K_Assert("kwlnRoot.c", 393);
        kwlnSetFlags(KWLN_FLAG_ERR, true);
    }

    return KWLNTASK_CONTINUE;
}

// FUN_00198b10
void* kwlnRootUpdate2DDrawPreEndTask(KwlnTask* drawBegin2dPETask)
{
    return KWLNTASK_CONTINUE;
}

// FUN_00198b20
void* kwlnRootUpdate2DDrawEndTask(KwlnTask* drawEnd2dTask)
{
    kwlnCameraEndUpdate();

    return KWLNTASK_CONTINUE;
}

// FUN_00198b50
KwlnTask* kwlnRootCreate2DDrawBeginTask()
{
    return kwlnTaskInit("2D Draw Begin", KWLN_PRIO_2D_DRAW_BEGIN, kwlnRootUpdate2DDrawBeginTask, NULL, NULL);
}

// FUN_00198b90
KwlnTask* kwlnRootCreate2DDrawBeginPreEndTask()
{
    return kwlnTaskInit("2D Draw Pre End", KWLN_PRIO_2D_DRAW_PRE_END, kwlnRootUpdate2DDrawPreEndTask, NULL, NULL);
}

// FUN_00198bd0
KwlnTask* kwlnRootCreate2DDrawEndTask()
{
    return kwlnTaskInit("2D Draw End", KWLN_PRIO_2D_DRAW_END, kwlnRootUpdate2DDrawEndTask, NULL, NULL);
}

// FUN_00198c10
void* kwlnRootUpdate3DOn2DZClearTask(KwlnTask* zclear2D3DTask)
{
    RwCameraClear(kwlnGetMainCamera(), kwlnGetClearColor(), rwCAMERACLEARZ);

    return KWLNTASK_CONTINUE;
}

// FUN_00198c60
void* kwlnRootUpdate3DOn2DDrawBeginTask()
{
    if (kwlnCameraBeginUpdate() != NULL)
    {
        kwlnSetFlags(KWLN_FLAG_ERR | KWLN_FLAG_3DDRAW, false);
        kwlnSetFlags(KWLN_FLAG_3DDRAW, true);

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    }
    else
    {
        K_Assert("kwlnRoot.c", 719);
        kwlnSetFlags(KWLN_FLAG_ERR, true);
    }

    return KWLNTASK_CONTINUE;
}

// FUN_00198d20
void* kwlnRootUpdate3DOn2DDrawEndTask(KwlnTask* drawEnd3d2dTask)
{
    if (gFogEnabled == true)
    {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
        RwRenderStateSet(rwRENDERSTATEFOGCOLOR, PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
        RwRenderStateSet(rwRENDERSTATEFOGTYPE, rwFOGTYPELINEAR);
    }

    kwlnCameraEndUpdate();

    return KWLNTASK_CONTINUE;
}

// FUN_00198dd0
KwlnTask* kwlnRootCreate3DOn2DZClearTask()
{
    return kwlnTaskInit("3D on 2D Zclear", KWLN_PRIO_3D_ON_2D_ZCLEAR, kwlnRootUpdate3DOn2DZClearTask, NULL, NULL);
}

// FUN_00198e10
KwlnTask* kwlnRootCreate3DOn2DDrawBeginTask()
{
    return kwlnTaskInit("3D on 2D Draw Begin", KWLN_PRIO_3D_ON_2D_DRAW_BEGIN, kwlnRootUpdate3DOn2DDrawBeginTask, NULL, NULL);
}

// FUN_00198e50
KwlnTask* kwlnRootCreate3DOn2DDrawEndTask()
{
    return kwlnTaskInit("3D on 2D Draw End", KWLN_PRIO_3D_ON_2D_DRAW_END, kwlnRootUpdate3DOn2DDrawEndTask, NULL, NULL);
}

// FUN_00198e90
void* kwlnRootUpdateEtcDrawBeginTask(KwlnTask* etcDrawBeginTask)
{
    RwCamera* camera;

    camera = kwlnGetMainCamera();
    RwCameraClear(camera, kwlnGetClearColor(), rwCAMERACLEARZ);

    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
    {
        kwlnSetFlags(KWLN_FLAG_ERR | KWLN_FLAG_3DDRAW, false);
        kwlnSetFlags(KWLN_FLAG_2DDRAW, true);

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, false);
    }
    else
    {
        K_Assert("kwlnRoot.c", 0x347);
        kwlnSetFlags(KWLN_FLAG_ERR, true);
    }

    return KWLNTASK_CONTINUE;
}

// FUN_00198f90
void* kwlnRootUpdateEtcDrawTask(KwlnTask* etcDrawTask)
{
    H_Fade_Main();

    H_Dbprt_Main();
    H_Dbprt_Flush();

    return KWLNTASK_CONTINUE;
}

// FUN_00198fd0
void* kwlnRootUpdateEtcDrawEndTask(KwlnTask* etcDrawEndTask)
{
    if (gFogEnabled == true)
    {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
        RwRenderStateSet(rwRENDERSTATEFOGCOLOR, PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
        RwRenderStateSet(rwRENDERSTATEFOGTYPE, rwFOGTYPELINEAR);
    }

    kwlnCameraEndUpdate();

    return KWLNTASK_CONTINUE;
}

// FUN_00199080
KwlnTask* kwlnRootCreateEtcDrawBeginTask()
{
    return kwlnTaskInit("etc Draw Begin", KWLN_PRIO_ETC_DRAW_BEGIN, kwlnRootUpdateEtcDrawBeginTask, NULL, NULL);
}

// FUN_001990c0
KwlnTask* kwlnRootCreateEtcDrawTask()
{
    return kwlnTaskInit("etc Draw", KWLN_PRIO_ETC_DRAW, kwlnRootUpdateEtcDrawTask, NULL, NULL);
}

// FUN_00199100
KwlnTask* kwlnRootCreateEtcDrawEndTask()
{
    return kwlnTaskInit("etc Draw End", KWLN_PRIO_ETC_DRAW_END, kwlnRootUpdateEtcDrawEndTask, NULL, NULL);
}

/* Update of the '<<< show raster >>>' task, the last of the frame's draw list: runs the raster-display call,
 * optionally grabs the frame buffer into the show-raster image, shows the main camera's raster, measures the T0 count
 * against the frame start (percent of 520), resets T0 and runs the async loader step and worker resume. */
// FUN_00199140
void* kwlnRootUpdateShowRasterTask(KwlnTask* showRasterTask)
{
    RwCamera* camera;
    RwRaster* raster;
    RwUInt8* oldPixels;
    RwUInt8* newPixels;
    u32 allocationSize;
    u32 currentCount;
    gShowRasterResult = (u32)func_004c4d20();

    if (gShowRasterUpdatePending == 1)
    {
        camera = kwlnGetMainCamera();
        raster = camera->frameBuffer;
        oldPixels = raster->cpPixels;
        allocationSize = raster->width * raster->height * (raster->depth >> 3);
        newPixels = (RwUInt8*)KWLN_ALLOC2(allocationSize, 0x40000);
        if (newPixels != NULL)
        {
            raster->cpPixels = newPixels;
            if (func_004ce200(raster, 0, 2) == NULL)
            {
                raster->cpPixels = oldPixels;
                KWLN_FREE(newPixels);
            }

            func_004cbf20(gShowRasterImage);
            func_004cdc70(gShowRasterImage, raster);
            func_004cde00(raster);
            raster->cpPixels = oldPixels;
            KWLN_FREE(newPixels);
        }
        gShowRasterUpdatePending = 0;
    }

    camera = kwlnGetMainCamera();
    func_004c9ed0(camera, 0, 0);

    currentCount = Y_Misc_GetT0Count();
    gShowRasterCurrentCount = currentCount;
    gShowRasterDelta = (f32)(currentCount - gT0CountVal);

    gShowRasterCurrent = (f32)currentCount;

    gShowRasterPercent = (gShowRasterDelta / 520.0f) * 100.0f;
    DPUT_T0_COUNT(0);
    gShowRasterEnabled = 1;
    func_004c7cf0(0);
    hsfdAsyncResumeWorker();
    hsfdAsyncStepQueue();
    func_005810f0();
    RpRandom();

    return KWLNTASK_CONTINUE;
}

// FUN_00199360
KwlnTask* kwlnRootCreateShowRasterTask()
{
    return kwlnTaskInit("<<< show raster >>>", KWLN_PRIO_SHOW_RASTER, kwlnRootUpdateShowRasterTask, NULL, NULL);
}

// FUN_001993a0
void* kwlnRootUpdateDrawBustupTask(KwlnTask* drawBustupTask)
{
    H_Chrdsp_Main();

    return KWLNTASK_CONTINUE;
}

// FUN_001993d0
KwlnTask* kwlnRootCreateDrawBustupTask()
{
    return kwlnTaskInit("drawBustupProc", KWLN_PRIO_DRAW_BUSTUP, kwlnRootUpdateDrawBustupTask, NULL, NULL);
}


typedef struct KwlnDraw3DWork
{
    u32 rasterA;
    u32 rasterB;
} KwlnDraw3DWork;


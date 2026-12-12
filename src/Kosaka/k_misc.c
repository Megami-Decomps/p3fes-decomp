#include "Utils.h"
#define DATCALENDAR_H
#include "Main/datCalendarWork.h"
#include "Main/g_data.h"
#undef DATCALENDAR_H
#include "libm.h"
#include "Kosaka/k_misc.h"
#include "datCalendar.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "rw/rwplcore.h"
#include "rw/rpusrdat.h"
#include "temporary.h"
#include "Kernel/Kwln/kwln.h"
#include "g_flags.h"
extern u32 clndIsDateInRange(u32 startMonth, u32 startDay, u32 endMonth, u32 endDay);
typedef struct RmdFadeWork
{
    u32 pad_0000;             // 0x00
    Model* mdl;             // 0x04
    f32 targetAlpha;        // 0x08
    f32 currentAlpha;       // 0x0c
    s32 framesRemaining;    // 0x10
} RmdFadeWork;


// FUN_001a5c50
u16 K_Misc_FindNextFreeResId(u16 resType)
{
    u32 currId;
    Resrc* res;

    currId = 0;
    res = MT_Scene_GetResListHead(resType);
    while (res != NULL)
    {
        if (RESRC_GET_ID(res->resTypeId) == currId)
        {
            currId++;
            res = MT_Scene_GetResListHead(resType);
        }
        else
        {
            res = res->next;
        }
    }

    return currId;
}
/* Morning sequence: sets the exclusive day-type flags 0xa88 / 0xa89 (0xa88 on a weekday or in three holiday date
 * ranges, 0xa89 on the other days off). */
// FUN_001A5CD0
void K_Misc_UpdateDayTypeFlags(void)
{
    s32 usePrimaryFlag;

    usePrimaryFlag = 0;
    if (clndIsHolidayOrSunday() == true)
    {
        if (clndIsDateInRange(CALENDAR_MONTH_JULY, 0x1b, CALENDAR_MONTH_AUGUST, 2) == true)
        {
            usePrimaryFlag = 1;
        }
        if (clndIsDateInRange(CALENDAR_MONTH_AUGUST, 10, CALENDAR_MONTH_AUGUST, 0xf) == true)
        {
            usePrimaryFlag = 1;
        }
        if (clndIsDateInRange(CALENDAR_MONTH_NOVEMBER, 0x11, CALENDAR_MONTH_NOVEMBER, 0x14) == true)
        {
            usePrimaryFlag = 1;
        }
    }
    else
    {
        usePrimaryFlag = 1;
    }

    if (usePrimaryFlag == true)
    {
        datSetFlag(FLG_CLND_SCHOOL_ACTIVITY_DAY, true);
        datSetFlag(FLG_CLND_DAY_OFF, false);
    }
    else
    {
        datSetFlag(FLG_CLND_SCHOOL_ACTIVITY_DAY, false);
        datSetFlag(FLG_CLND_DAY_OFF, true);
    }
}

// FUN_001a5de0
void* K_Misc_UpdateDelayMdlFreeTask(KwlnTask* delayMdlFreeTask)
{
    DelayMdlFreeWork* work;

    work = (DelayMdlFreeWork*)delayMdlFreeTask->workData;

    switch (work->state)
    {
        case DELAYMDLFREE_STATE_WAITSTREAM:
            if (mdlStreamRead(work->mdlToDestroy))
            {
                work->state++;
            }
            break;

        case DELAYMDLFREE_STATE_DESTROYING:
            mdlDestroy(work->mdlToDestroy);
            return KWLNTASK_STOP;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001a5e70
void K_Misc_DestroyDelayMdlFreeTask(KwlnTask* delayMdlFreeTask)
{
    RwFree(delayMdlFreeTask->workData);
}

// FUN_001a5ea0
KwlnTask* K_Misc_CreateDelayMdlFreeTask(Model* mdlToDestroy)
{
    DelayMdlFreeWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(DelayMdlFreeWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(NULL,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "delay model free",
                                          K_Misc_UpdateDelayMdlFreeTask,
                                          K_Misc_DestroyDelayMdlFreeTask,
                                          work);

    work->mdlToDestroy = mdlToDestroy;

    return task;
}


/* Per frame: moves the model's alpha from its current value towards the target over the remaining frames and sets the
 * model colour; stops when no frames remain. */
// FUN_001A5F30
void* K_Misc_UpdateRmdFadeTask(KwlnTask* rmdFadeTask)
{
    RmdFadeWork* work;

    work = (RmdFadeWork*)rmdFadeTask->workData;
    (void)sinf((3.1415927f * (f32)work->framesRemaining) / 30.0f);
    {
        RwRGBA color = { 255, 255, 255, 255 };
        if (work->framesRemaining < 1)
        {
            color.a = (u8)work->targetAlpha;
            mdlSetColor(work->mdl, &color);
            return KWLNTASK_STOP;
        }

        work->currentAlpha +=
            (work->targetAlpha - work->currentAlpha) / (f32)work->framesRemaining;
        color.a = (u8)work->currentAlpha;
        mdlSetColor(work->mdl, &color);
        work->framesRemaining--;

        return KWLNTASK_CONTINUE;
    }
}

// FUN_001A60A0
void K_Misc_DestroyRmdFadeTask(KwlnTask* rmdFadeTask)
{
    RwFree(rmdFadeTask->workData);
}


/* Creates the "rmd fade(kosaka)" task that fades a model's alpha to `targetAlpha` over `frames` frames (starting
 * opaque when fading out, transparent when fading in). */
// FUN_001A60D0
KwlnTask* K_Misc_CreateRmdFadeTask(KwlnTask* parentTask, Model* mdl, u32 targetAlpha, s32 frames)
{
    KwlnTask* task;
    RmdFadeWork* work;
    RwRGBA color = { 255, 255, 255, 255 };

    if (mdl == NULL)
    {
        return NULL;
    }

    work = RwCalloc(1, sizeof(RmdFadeWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parentTask,
                                          KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                          "rmd fade(kosaka)",
                                          K_Misc_UpdateRmdFadeTask,
                                          K_Misc_DestroyRmdFadeTask,
                                          work);

    work->mdl = mdl;
    work->targetAlpha = (f32)targetAlpha;
    work->framesRemaining = frames;
    if ((f32)targetAlpha == 0.0f)
    {
        work->currentAlpha = 255.0f;
        color.a = 255;
    }
    else
    {
        work->currentAlpha = 0.0f;
        color.a = 0;
    }
    mdlSetColor(mdl, &color);

    return task;
}

// FUN_001a6260
void* K_Misc_UpdateScrShutdownTask(KwlnTask* scrShutdownTask)
{
    kwlnTaskDestroyWithHierarchy(((ScrShutdownWork*)scrShutdownTask->workData)->scrTask);

    return KWLNTASK_STOP;
}

// FUN_001a6290
void K_Misc_DestroyScrShutdownTask(KwlnTask* scrShutdownTask)
{
    RwFree(scrShutdownTask->workData);
}

// FUN_001a62c0
KwlnTask* K_Misc_CreateScrShutdownTask(KwlnTask* scrTask)
{
    ScrShutdownWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(ScrShutdownWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(NULL, 
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "script shutdown(kosaka)",
                                          K_Misc_UpdateScrShutdownTask,
                                          K_Misc_DestroyScrShutdownTask,
                                          work);

    work->scrTask = scrTask;

    return task;
}

// FUN_001a6350
RpUserDataArray* K_Misc_FindMaterialUserDataByName(const RpMaterial* material, const char* name)
{
    s32 i;
    RpUserDataArray* userData;

    i = 0;
    while (i < RpMaterialGetUserDataArrayCount(material))
    {
        userData = RpMaterialGetUserDataArray(material, i);
        if (strcmp(RpUserDataArrayGetName(userData), name) == 0)
        {
            break;
        }
        i++;
    }
    return userData;
}
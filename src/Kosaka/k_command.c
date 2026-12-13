#include "Kosaka/k_command.h"
#include "Main/datAuxData.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_misc.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_encount.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_fldObject.h"
#include "Script/scrTraceCode.h"
#include "Script/scrScriptProcess.h"
#include "Script/scr.h"
#include "Graphics/Model/mdlManager.h"
#include "Scene/resrcManager.h"
#include "Scene/mt_scene.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datPersona.h"
#include "datCalendar.h"
#include "h_fade.h"
#include "h_snd.h"
#include "temporary.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Kosaka/k_battle.h"
#include "Yajima/y_misc.h"
#include "Yajima/y_timeLimit.h"
#include "Yajima/y_stparts.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/Field/k_fldCamera.h"
#include "Kosaka/k_support.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Event/Fcl/fclMisc.h"
#include "Event/mt_misc.h"
#include "h_pad.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datCalcInit.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "Kosaka/Field/k_majorIds.h"
#include "g_flags.h"
#include "Kosaka/Field/k_minorIds.h"
#include "Yajima/y_misc_internal.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "hsndIds.h"

void fclMiscCancelActiveMessage();
extern void* datHasSavedEquipment(u16 pcId, s32 slot);
extern void datClearSavedEquipmentSlot(s32 value, s32 slot);
extern DatEquipment* datGetEquipmentPtr(s16 pcId, s32 equipmentIdx);
extern u8 H_Snd_PlayFile(s16 channel, const char* name);
extern void Y_TimeLimit_Stop(void);
static u32 sCmdPartySwapState; // 007ce278
static u32 sCmdTimeLimitStage; // 007ce274
static s32 sCmdTimeLimitFrame; // 007ce270

/*
 * Retail k_command passes the resource ID untruncated and narrows the second
 * argument. The mt_scene definition uses the opposite source widths, so keep
 * this translation unit's original ABI declaration local.
 */
extern void H_Pad_StartRumblePattern(s16 duration, s16 intensity, s16 onExtraTicks, s16 offExtraTicks);
extern KwlnTask* K_FldCamera_CreateRotationToHeadingTask(KwlnTask* parentTask, s32 duration, s32 heading);
extern void fclMiscCancelActiveMessage(void);
extern u32 K_FldUnit_SetupAllEcUnits(void);
extern u32 K_FldUnit_ArePcMarkerTasksDone(void);
extern u32 K_FldUnit_AreEcMarkerTasksDone(void);
extern void func_004c43b0(void);
extern void btlRollPartyFatigue(void);
extern void K_FldShadow_SetRingRadius(KwlnTask* task, f32 value);
extern void fclMiscSetBmdSource(BmdHeader* header);
extern u32 fclMiscHasEntry(s32 slotIndex, s32 argA);
static const RwV3d sKCommandAxis = { 0.0f, 1.0f, 0.0f }; // 00683670
static const char sFldEnvSoundFiles[14][0x40] = // 0067f040
{
    "",
    "ENV_001.ADX",
    "ENV_002.ADX",
    "ENV_003.ADX",
    "ENV_004.ADX",
    "ENV_005.ADX",
    "ENV_006.ADX",
    "ENV_007.ADX",
    "ENV_008.ADX",
    "ENV_009.ADX",
    "ENV_010.ADX",
    "ENV_011.ADX",
    "ENV_050.ADX",
    "ENV_054.ADX",
};



// FUN_001c2480
u32 K_Cmd_SKIP_TO_DARK_HOUR()
{
    if (K_Field_Get()->rootTask != NULL)
    {
        datSetTimeSkipTarget(CALENDAR_TIME_DARK_HOUR);
        datSetSkipToTarget(true);
        datSetDaysSkipTarget(datGetDaysSinceApr5());

        K_Field_SetShouldShutdown(K_Field_Get()->rootTask, true);

        clndReqSkip();
    }

    return true;
}

// FUN_001C2500
u32 K_Cmd_SET_RESRC_VISIBLE()
{
    s32 resourceId;

    resourceId = scrGetIntPara(0);
    SceneDraw_SetResVisible((u16)resourceId, scrGetIntPara(1));
    return true;
}


// FUN_001c2550
u32 K_Cmd_REQ_CLND_SKIP()
{
    clndReqSkip();

    return true;
}

// FUN_001c2580
u32 K_Cmd_ADVANCE_DUNGEON_FLOOR()
{
    K_FldUnit_SuspendThinkTasks();
    K_FldDungeon_BeginNextFloor();

    return true;
}

// FUN_001c25b0
u32 K_Cmd_FADE_IN()
{
    s32 duration;

    duration = scrGetIntPara(0);

    H_Fade_FadeIn();
    if (duration != 0)
    {
        H_Fade_SetDuration(duration);
    }

    return true;
}

// FUN_001c2610
u32 K_Cmd_FADE_OUT()
{
    s32 type;
    s32 duration;

    type = scrGetIntPara(0);
    duration = scrGetIntPara(1);

    H_Fade_FadeOut();
    H_Fade_SetType(type);
    if (duration != 0)
    {
        H_Fade_SetDuration(duration);
    }

    return true;
}

// FUN_001c2690
u32 K_Cmd_FADE_OUT_SYNC()
{
    return H_Fade_IsIdleOrHolding() != false;
}

// FUN_001c26c0
u32 K_Cmd_GET_MONTH()
{
    scrSetIntReturnVal(clndGetCurrentMonth());

    return true;
}

// FUN_001c26f0
u32 K_Cmd_GET_DAY()
{
    scrSetIntReturnVal(clndGetCurrentDay());

    return true;
}

// FUN_001c2720
u32 K_Cmd_GET_DAY_OF_WEEK()
{
    scrSetIntReturnVal(clndGetCurrentWeekDay());

    return true;
}

// FUN_001c2750
u32 K_Cmd_GET_TIME()
{
    scrSetIntReturnVal(datGetTime());

    return true;
}


// FUN_001c2780
u32 K_Cmd_DATE_IN_RANGE()
{
    u32 startMonth;
    u32 startDay;
    u32 endMonth;
    u32 endDay;

    startMonth = scrGetIntPara(0);
    startDay = scrGetIntPara(1);
    endMonth = scrGetIntPara(2);
    endDay = scrGetIntPara(3);

    if (clndIsDateInRange(startMonth, startDay, endMonth, endDay) == 1)
    {
        scrSetIntReturnVal(1);
    }
    else
    {
        scrSetIntReturnVal(0);
    }

    return true;
}

// FUN_001C2830
u32 K_Cmd_START_RUMBLE()
{
    s32 duration;
    s32 intensity;
    s32 onFrames;
    s32 offFrames;

    duration = scrGetIntPara(0);
    intensity = scrGetIntPara(1);
    onFrames = scrGetIntPara(2);
    offFrames = scrGetIntPara(3);
    H_Pad_StartRumblePattern((s16)duration, (s16)intensity, (s16)onFrames, (s16)offFrames);
    return true;
}

// FUN_001c28d0
u32 K_Cmd_STOP_RUMBLE()
{
    H_Pad_StopRumble();

    return true;
}

/* Script command: starts animation `animId` (looping when the third parameter is non-zero, with the blend frame count
 * and speed given) on the model of a MODELCHAR / MODELNPC / MODELFLD scene resource; other resource types assert. */
// FUN_001c2900
u32 K_Cmd_RESRC_MDL_ANIM()
{
    s32 resTypeId;
    s32 animId;
    s32 shouldLoop;
    s32 blendFrameCount;
    f32 animSpeed;
    ResrcModelChar* character;
    ResrcModelNpc* npc;
    ResrcModelFld* fld;

    resTypeId = scrGetIntPara(0);
    animId = scrGetIntPara(1);
    shouldLoop = scrGetIntPara(2);
    blendFrameCount = scrGetFloatPara(3); // this shouldn't be scrGetFloatPara
    animSpeed = scrGetFloatPara(4);

    switch (RESRC_GET_TYPE(resTypeId))
    {
        case RESRC_TYPE_MODELCHAR:
            character = (ResrcModelChar*)MT_Scene_GetRes(resTypeId);
            if (character != NULL)
            {
                if (shouldLoop)
                {
                    mdlAnimSet(character->mdl, 0, animId, blendFrameCount, MDLANIM_FLAG_LOOP);
                }
                else
                {
                    mdlAnimSet(character->mdl, 0, animId, blendFrameCount, 0);
                }

                mdlAnimSetSpeed(character->mdl, 0, animSpeed);
            }
            break;
            
        case RESRC_TYPE_MODELNPC:
            npc = (ResrcModelNpc*)MT_Scene_GetRes(resTypeId);
            if (npc != NULL)
            {
                if (shouldLoop)
                {
                    mdlAnimSet(npc->mdl, 0, animId, blendFrameCount, MDLANIM_FLAG_LOOP);
                }
                else
                {
                    mdlAnimSet(npc->mdl, 0, animId, blendFrameCount, 0);
                }

                mdlAnimSetSpeed(npc->mdl, 0, animSpeed);
            }
            break;

        case RESRC_TYPE_MODELFLD:
            fld = (ResrcModelFld*)MT_Scene_GetRes(resTypeId);
            if (fld != NULL)
            {
                if (shouldLoop)
                {
                    mdlAnimSet(fld->mdl, 0, animId, blendFrameCount, MDLANIM_FLAG_LOOP);
                }
                else
                {
                    mdlAnimSet(fld->mdl, 0, animId, blendFrameCount, 0);
                }

                mdlAnimSetSpeed(fld->mdl, 0, animSpeed);
            }
            break;
        
        default: K_ASSERT(false, 527);
    }

    return true;
}

/* Script command (polled): returns true once the animation in slot 0 of the resource's model has ended (isAnimEnd);
 * true at once when the resource does not exist. */
// FUN_001c2b80
u32 K_Cmd_RESRC_MDL_ANIM_SYNC()
{
    s32 resTypeId;
    Resrc* res;

    resTypeId = scrGetIntPara(0);
    switch (RESRC_GET_TYPE(resTypeId))
    {
        case RESRC_TYPE_MODELCHAR:
            res = MT_Scene_GetRes(resTypeId);
            if (res != NULL)
            {
                return ((ResrcModelChar*)res)->mdl->animSlots[0].anim.isAnimEnd == true;
            }
            break;
            
        case RESRC_TYPE_MODELNPC:
            res = MT_Scene_GetRes(resTypeId);
            if (res != NULL)
            {
                return ((ResrcModelNpc*)res)->mdl->animSlots[0].anim.isAnimEnd == true;
            }
            break;

        case RESRC_TYPE_MODELFLD:
            res = MT_Scene_GetRes(resTypeId);
            if (res != NULL)
            {
                return ((ResrcModelFld*)res)->mdl->animSlots[0].anim.isAnimEnd == true;
            }
            break;
        
        default: K_ASSERT(false, 577);
    }

    return true;
}

/* Script command: scales the model of a MODELCHAR / MODELNPC / MODELFLD resource uniformly by the float parameter 1;
 * other types assert. */
// FUN_001c2c80
u32 K_Cmd_RESRC_MODEL_SCALE()
{
    s32 resTypeId;
    RwV3d scale;
    Resrc* res;

    resTypeId = scrGetIntPara(0);
    scale.x = scrGetFloatPara(1);
    scale.y = scrGetFloatPara(1);
    scale.z = scrGetFloatPara(1);

    switch (RESRC_GET_TYPE(resTypeId))
    {
        case RESRC_TYPE_MODELCHAR:
            res = MT_Scene_GetRes(resTypeId);
            if (res != NULL)
            {
                mdlScale(((ResrcModelChar*)res)->mdl, &scale, rwCOMBINEPOSTCONCAT);
            }
            break;
        
        case RESRC_TYPE_MODELNPC:
            res = MT_Scene_GetRes(resTypeId);
            if (res != NULL)
            {
                mdlScale(((ResrcModelNpc*)res)->mdl, &scale, rwCOMBINEPOSTCONCAT);
            }
            break;
        
        case RESRC_TYPE_MODELFLD:
            res = MT_Scene_GetRes(resTypeId);
            if (res != NULL)
            {
                mdlScale(((ResrcModelFld*)res)->mdl, &scale, rwCOMBINEPOSTCONCAT);
            }
            break;

        default: K_ASSERT(false, 623);
    }

    return true;
}

/* Script command: for an NPC resource that has a render-texture shadow task passes the float parameter 1 to it
 * (K_FldShadow_SetRingRadius); a MODELCHAR or MODELFLD resource is ignored and other types assert. */
// FUN_001C2DD0
u32 K_Cmd_SET_NPC_SHADOW()
{
    s32 resTypeId;
    ResrcModelNpc* npc;

    resTypeId = scrGetIntPara(0);
    switch (RESRC_GET_TYPE(resTypeId))
    {
    case RESRC_TYPE_MODELCHAR:
        break;
    case RESRC_TYPE_MODELNPC:
        npc = (ResrcModelNpc*)MT_Scene_GetRes((u16)resTypeId);
        if (npc != NULL && npc->renderTexShadowTask != NULL)
        {
            K_FldShadow_SetRingRadius(npc->renderTexShadowTask,
                          scrGetFloatPara(1));
        }
        break;
    case RESRC_TYPE_MODELFLD:
        break;
    default:
        K_ASSERT(false, 655);
        break;
    }

    return true;
}

// FUN_001c2ea0
u32 K_Cmd_GET_DUNGEON_FLOOR()
{
    scrSetIntReturnVal(K_FldDungeon_GetCurrentFloor());

    return true;
}

// FUN_001c2ed0
u32 K_Cmd_GET_LEVEL()
{
    scrSetIntReturnVal(datGetLevel(scrGetIntPara(0)));

    return true;
}

// FUN_001C2F20
u32 K_Cmd_REVIVE_DEAD_PC()
{
    s32 pcId;

    pcId = scrGetIntPara(0);
    if ((datGetBadStatusNoDown((s16)pcId) & UNIT_BADSTATUS_DEAD) != 0)
    {
        datSetHp((s16)pcId, 1);
        datClearBadStatus((s16)pcId, UNIT_BADSTATUS_DEAD);
    }

    return true;
}

// FUN_001c2fa0
u32 K_Cmd_GET_HP()
{
    scrSetIntReturnVal(datGetHp(scrGetIntPara(0)));

    return true;
}

// FUN_001C2FF0
u32 K_Cmd_SET_HP()
{
    s32 pcId;
    s32 hp;

    pcId = scrGetIntPara(0);
    hp = scrGetIntPara(1);
    datSetHp((s16)pcId, (s16)hp);
    return true;
}

// FUN_001C3050
u32 K_Cmd_GET_MAX_HP()
{
    scrSetIntReturnVal(datGetMaxHp((s16)scrGetIntPara(0)));
    return true;
}


// FUN_001c30a0
u32 K_Cmd_GET_SP()
{
    scrSetIntReturnVal(datGetSp(scrGetIntPara(0)));

    return true;
}


// FUN_001C30F0
u32 K_Cmd_SET_SP()
{
    s32 pcId;
    s32 sp;

    pcId = scrGetIntPara(0);
    sp = scrGetIntPara(1);
    datSetSp((s16)pcId, (s16)sp);
    return true;
}


// FUN_001C3150
u32 K_Cmd_GET_MAX_SP()
{
    s16 pcId;

    pcId = (s16)scrGetIntPara(0);
    scrSetIntReturnVal(datGetMaxSp(pcId));
    return true;
}

/* Script command: returns the Academics (stat 0), Charm (1) or Courage (2) point total of the pc id in parameter 0
 * (the stat number is parameter 1), 0 for any other stat. */
// FUN_001C31A0
u32 K_Cmd_GET_SOCIAL_STAT()
{
    s32 pcId;
    s32 stat;
    s32 result;

    pcId = scrGetIntPara(0);
    stat = scrGetIntPara(1);
    result = 0;
    switch (stat)
    {
    case 0:
        result = datGetAcademicPoint((s16)pcId);
        break;
    case 1:
        result = datGetCharmPoint((s16)pcId);
        break;
    case 2:
        result = datGetCouragePoint((s16)pcId);
        break;
    default:
        break;
    }
    scrSetIntReturnVal(result);

    return true;
}


/* Script command: returns the level of the Academics (stat 0), Charm (1) or Courage (2) stat of the pc id in
 * parameter 0, computed from its point total with datGetAcademicLevel / CharmLevel / CourageLevel. */
// FUN_001C3270
u32 K_Cmd_GET_SOCIAL_LEVEL()
{
    s32 pcId;
    s32 stat;
    s32 result;
    s16 point;

    pcId = scrGetIntPara(0);
    stat = scrGetIntPara(1);
    result = 0;
    switch (stat)
    {
    case 0:
        point = datGetAcademicPoint((s16)pcId);
        result = datGetAcademicLevel(point);
        break;
    case 1:
        point = datGetCharmPoint((s16)pcId);
        result = datGetCharmLevel(point);
        break;
    case 2:
        point = datGetCouragePoint((s16)pcId);
        result = datGetCourageLevel(point);
        break;
    default:
        break;
    }
    scrSetIntReturnVal(result);
    return true;
}

// FUN_001c3370
u32 K_Cmd_GET_FATIGUE_COUNTER()
{
    scrSetIntReturnVal(datGetFatigueCounter(scrGetIntPara(0)));

    return true;
}

// FUN_001c33c0
u32 K_Cmd_GET_OLD_FATIGUE_COUNTER()
{
    scrSetIntReturnVal(datGetOldFatigueCounter(scrGetIntPara(0)));

    return true;
}

// FUN_001c3410
u32 K_Cmd_GET_EXP()
{
    scrSetIntReturnVal(datGetExp(scrGetIntPara(0)));

    return true;
}

// FUN_001c3460
u32 K_Cmd_GET_PHYSICAL_CONDITION()
{
    scrSetIntReturnVal(datGetPhysicalCondition(scrGetIntPara(0)));

    return true;
}

// FUN_001C34B0
u32 K_Cmd_SET_PHYSICAL_CONDITION()
{
    s32 pcId;
    s32 condition;

    pcId = scrGetIntPara(0);
    condition = scrGetIntPara(1);
    scrSetIntReturnVal(datGetPhysicalCondition((s16)pcId));
    datSetPhysicalCondition((s16)pcId, (s16)condition);
    return true;
}

// FUN_001c3540
u32 K_Cmd_GET_BAD_STATUS_NO_DOWN()
{
    scrSetIntReturnVal(datGetBadStatusNoDown(scrGetIntPara(0)));

    return true;
}

// FUN_001C3590
u32 K_Cmd_GET_ITEM_COUNT()
{
    s32 pcId;
    s32 index;
    u16 value;

    pcId = scrGetIntPara(0);
    index = scrGetIntPara(1);
    value = datGetItemCount((s16)pcId, (s16)index);
    scrSetIntReturnVal(value);
    return true;
}

// FUN_001C3600
u32 K_Cmd_SET_ITEM_COUNT()
{
    s32 pcId;
    s32 index;
    s32 value;
    s16 callPcId;
    s16 callIndex;

    pcId = scrGetIntPara(0);
    index = scrGetIntPara(1);
    value = scrGetIntPara(2);
    callPcId = (s16)pcId;
    callIndex = (s16)index;
    if (value > 99)
    {
        value = 99;
    }
    datSetItemCount(callPcId, callIndex, (u16)value);
    return true;
}


// FUN_001C3690
u32 K_Cmd_GET_EQUIPPED_ID()
{
    s32 pcId;
    s32 equipmentType;
    s32 equipmentIndex;
    u16 value;

    pcId = scrGetIntPara(0);
    equipmentType = scrGetIntPara(1);
    equipmentIndex = datGetEquipmentIdx((s16)pcId, (s16)equipmentType);
    value = datGetEquipmentId((s16)pcId, (s16)equipmentIndex);
    scrSetIntReturnVal(value);
    return true;
}

// FUN_001C3710
u32 K_Cmd_SET_EQUIPMENT_INDEX()
{
    s32 pcId;
    s32 equipmentType;
    s32 equipmentIndex;

    pcId = scrGetIntPara(0);
    equipmentType = scrGetIntPara(1);
    equipmentIndex = scrGetIntPara(2);
    datSetEquipmentIdx((s16)pcId, (s16)equipmentType, (s16)equipmentIndex);
    return true;
}


/* Script command: returns the load phase the field init script is being run for (0 after the script is installed, 3
 * scene loaded, 1 party ready, 2 after the fade-in); the init procedure branches on it. */
// FUN_001c3790
u32 K_Cmd_GET_FIELD_SCRIPT_PHASE()
{
    scrSetIntReturnVal(K_Field_GetScriptPhase());

    return true;
}

// FUN_001C37C0
u32 K_Cmd_ROTATE_CAMERA_RELATIVE_TO_PLAYER()
{
    s32 value;

    value = scrGetIntPara(0);
    K_FldCamera_CreateRotationToPlayerHeadingTask(NULL, scrGetIntPara(1), value);
    return true;
}
// FUN_001C3820
u32 K_Cmd_SET_CAMERA_HEADING()
{
    s32 value;

    value = scrGetIntPara(0);
    K_FldCamera_CreateRotationToHeadingTask(NULL, scrGetIntPara(1), value);
    return true;
}
// FUN_001C3880
u32 K_Cmd_GET_FIELD_OBJECT_ID()
{
    scrSetIntReturnVal(gFldScriptObject->resTypeId);
    return true;
}

// FUN_001C38B0
u32 K_Cmd_GET_FIELD_OBJECT_KIND()
{
    FldObject* object;

    object = gFldScriptObject;
    if (object->work->type == 0xfb5)
    {
        scrSetIntReturnVal(3);
    }
    if (object->work->type >= KEYITEM_FIRST)
    {
        scrSetIntReturnVal(0);
    }
    else if (object->work->type >= ITEM_FIRST)
    {
        scrSetIntReturnVal(1);
    }
    else
    {
        scrSetIntReturnVal(2);
    }
    return true;
}

// FUN_001C3950
u32 K_Cmd_GET_FIELD_OBJECT_MODEL_INDEX()
{
    FldObject* object;

    object = gFldScriptObject;
    scrSetIntReturnVal((object->work->flags & 1) != 0);
    return true;
}

// FUN_001C3990
u32 K_Cmd_GET_FIELD_OBJECT_PARAM()
{
    FldObject* object = gFldScriptObject;
    u32 value = 0;

    if (object->work->type == 0xfb5)
    {
        value = object->work->param;
    }
    scrSetIntReturnVal(value);
    return true;
}

// FUN_001C39E0
u32 K_Cmd_GET_FIELD_OBJECT_TYPE()
{
    FldObject* object;

    object = gFldScriptObject;
    scrSetIntReturnVal(object->work->type);
    return true;
}

// FUN_001C3A10
u32 K_Cmd_GET_FIELD_OBJECT_EQUIPMENT_RANK()
{
    FldObject* object;
    FldObjectWork* work;
    u16 type;

    object = gFldScriptObject;
    work = object->work;
    type = work->type;
    if (type < 4000)
    {
        scrSetIntReturnVal(object->equipment.rank);
    }
    else
    {
        scrSetIntReturnVal(0);
    }
    return true;
}

// FUN_001C3A70
u32 K_Cmd_GET_FIELD_OBJECT_TYPE_COPY()
{
    FldObject* object;

    object = gFldScriptObject;
    scrSetIntReturnVal(object->work->type);
    return true;
}

// FUN_001C3AA0
u32 K_Cmd_GET_FIELD_OBJECT_COUNT()
{
    FldObject* object;

    object = gFldScriptObject;
    scrSetIntReturnVal(object->work->count);
    return true;
}

// FUN_001C3AD0
u32 K_Cmd_DESTROY_FIELD_OBJECT()
{
    K_FldObject_Destroy(gFldScriptObject);
    return true;
}

/* measured: K_Cmd_COLLECT_FIELD_OBJECT is nd 8 without opt_propagation off. */
#pragma push
#pragma opt_propagation off
/* Script command: gives the player the pickup object the script is handling: equipment goes into the first free slot
 * of the shared stock (K_ASSERT when its 20 slots are full), an item adds its count to the stock (at most 99), and
 * the cash object (type 4021) only returns 1. */
// FUN_001C3B00
u32 K_Cmd_COLLECT_FIELD_OBJECT()
{
    FldObject* object;
    FldObjectWork* work;
    u16 type;

    object = gFldScriptObject;
    work = object->work;
    type = work->type;
    if (type == 0xfb5)
    {
        scrSetIntReturnVal(1);
    }
    else if (type < 4000)
    {
        s32 slot;

        slot = 0;
        while (slot < 20)
        {
            if (datGetEquipmentId(-1, slot) == 0)
            {
                break;
            }
            slot++;
        }
        if (slot >= 20)
        {
            K_ASSERT(false, 1061);
        }
        datSetEquipmentRecord(-1, (s16)slot, &object->equipment);
        scrSetIntReturnVal(1);
    }
    else
    {
        s32 value;
        s16 fieldType;
        s16 pcId;
        u16 callValue;

        value = datGetItemCount(-1, (s16)type);
        work = object->work;
        value = (u16)(value + work->count);
        if (value > 99)
        {
            value = 99;
        }
        callValue = (u16)value;
        fieldType = work->type;
        pcId = -1;
        datSetItemCount(pcId, fieldType, callValue);
        scrSetIntReturnVal(1);
    }
    return true;
}
#pragma pop

// FUN_001c3c40
u32 K_Cmd_GET_AUX_DATA()
{
    scrSetIntReturnVal(datGetAuxData(scrGetIntPara(0)));

    return true;
}

// FUN_001c3c80
u32 K_Cmd_SET_AUX_DATA()
{
    datSetAuxData(scrGetIntPara(0), scrGetIntPara(1));

    return true;
}

/* COMM 284: queue (para0 slot, para1 message index) from this script's BMD and keep slot 0 from being
 * released when a request ends. Always completes; no script result. support_dead pushes message then slot
 * inside its loop and waits on the last pair outside it. */
// FUN_001C3CD0
u32 K_Cmd_QUEUE_REPORT_MESSAGE()
{
    s32 slotIndex;
    s32 messageIndex;
    ScrData* script;

    slotIndex = scrGetIntPara(0);
    messageIndex = scrGetIntPara(1);
    fclMiscOrStateFlags(1);
    script = scrGetCurrent();
    fclMiscSetBmdSource(script->msgContentHeader);
    fclMiscQueueRequest(slotIndex, messageIndex, 0, 0);

    return true;
}

/* COMM 315: same parameter order as 284, no script result. Yield while fclMiscHasEntry finds the pair in
 * any queued request, regardless of owner. A missing pair may mean completion or cancellation, not
 * necessarily display. */
// FUN_001C3D60
u32 K_Cmd_REPORT_MESSAGE_DONE()
{
    s32 slotIndex;
    s32 messageIndex;

    slotIndex = scrGetIntPara(0);
    messageIndex = scrGetIntPara(1);

    return fclMiscHasEntry(slotIndex, messageIndex) == 0;
}

// FUN_001c3dc0
u32 K_Cmd_CLOSE_REPORT_MESSAGE()
{
    fclMiscCancelActiveMessage();
    fclMiscSetDoneFlag();

    return true;
}

// FUN_001C3DF0
u32 K_Cmd_SET_MINIMAP_VISIBLE()
{
    if (scrGetIntPara(0) == 0)
    {
        if (K_Field_Get()->mapTask != NULL)
        {
            Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
        }
        K_Field_Get()->mapObjectsEnabled = 1;
    }
    else
    {
        if (K_Field_Get()->mapTask != NULL)
        {
            Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
        }
        K_Field_Get()->mapObjectsEnabled = 0;
    }
    return true;
}

// FUN_001C3EB0
u32 K_Cmd_SET_PARTY_SPREAD_OUT()
{
    s32 value;

    value = scrGetIntPara(0);
    if (value == FLD_PARTY_GATHER)
    {
        Y_Misc_GatherFollowers();
    }
    else
    {
        Y_Misc_DisperseFollowers();
    }
    scrSetIntReturnVal(value);

    return true;
}

// FUN_001C3F10
u32 K_Cmd_SET_PARTY_AVOID_COMBAT()
{
    s32 value;

    value = scrGetIntPara(0);
    Y_Misc_SetFollowersCombatOrder((s8)value);
    scrSetIntReturnVal(value);

    return true;
}


/* COMM 304 (no parameters) and 305 (para0 = index) return the count and an ID respectively. Both need the
 * supporter task's list as script user data; only FUKA.BF uses them among the checked field scripts. */
/* The three COMM readers expect EncounterRecord user data. Member ID lookup directly indexes ids[3] without a
 * range check. */
// FUN_001c3f60
u32 K_Cmd_GET_SUPPORT_MEMBER_COUNT()
{
    EncounterRecord* list;

    list = scrGetUserData();
    scrSetIntReturnVal(list->count);

    return true;
}

// FUN_001c3f90
u32 K_Cmd_GET_SUPPORT_MEMBER_ID()
{
    s32 index;
    EncounterRecord* list;

    index = scrGetIntPara(0);
    list = scrGetUserData();
    scrSetIntReturnVal(list->ids[index]);

    return true;
}

/* Script command: returns 1 when pc id `para0` is in the supporter task's member list. */
// FUN_001C3FE0
u32 K_Cmd_HAS_SUPPORT_MEMBER()
{
    s32 pcId;
    s32 count;
    s32 i;
    u32 hit;
    EncounterRecord* list;
    u32* entry;

    pcId = scrGetIntPara(0);
    hit = 0;
    list = scrGetUserData();
    i = 0;
    count = list->count;
    for (; i < count; i++)
    {
        entry = &list->ids[i];
        if (*entry == pcId)
        {
            hit = 1;
            break;
        }
    }
    scrSetIntReturnVal((s32)hit);
    return true;
}

// FUN_001C4080
u32 K_Cmd_GET_PC_RESRC_ID()
{
    s32 index;
    u16 result;
    u32 valid;
    u32 predicate;

    index = scrGetIntPara(0);
    result = 0;
    valid = 0;
    if (gFldUnitsPc[index].genusBase != 0 &&
        gFldUnitsPc[index].resrc != 0)
    {
        valid = 1;
    }
    predicate = valid > 0;
    if (predicate == 1)
    {
        result = gFldUnitsPc[index].resrc->base.resTypeId;
    }
    scrSetIntReturnVal((s32)result);
    return true;
}

/* Script command: puts the model of resource `para0` at the position and heading of the marker resource `para1` (door
 * arrival points). */
// FUN_001C4120
u32 K_Cmd_PLACE_RESRC_AT_MARKER()
{
    s32 markerId;
    s32 resTypeId;
    Resrc* marker;
    ResrcVecParam* markerParam;
    RwV3d oldPosition;
    RwV3d inversePosition;
    RwV3d axis;

    resTypeId = scrGetIntPara(0);
    markerId = scrGetIntPara(1);
    marker = MT_Scene_GetResListHead(RESRC_TYPE_14);
    axis = sKCommandAxis;
    K_ASSERT(marker != NULL, 1292);
    while (marker != NULL)
    {
        if (RESRC_GET_ID(marker->resTypeId) == markerId)
        {
            break;
        }
        marker = marker->next;
    }
    markerParam = (ResrcVecParam*)marker;

    switch (RESRC_GET_TYPE(resTypeId))
    {
    case RESRC_TYPE_MODELCHAR:
    {
        ResrcModelChar* resource = (ResrcModelChar*)MT_Scene_GetRes(resTypeId);
        RwMatrixTolerance tolerance;

        if (resource != NULL)
        {
            oldPosition = mdlGetMatrix(resource->mdl)->pos;
            RwV3dScale(&inversePosition, &oldPosition, -1.0f);
            mdlTranslate(resource->mdl, &inversePosition, rwCOMBINEPOSTCONCAT);
            mdlRotate(resource->mdl, &axis, markerParam->value10c, rwCOMBINEREPLACE);
            mdlTranslate(resource->mdl, &oldPosition, rwCOMBINEPOSTCONCAT);
            mdlGetMatrix(resource->mdl)->pos = markerParam->vec100;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(mdlGetMatrix(resource->mdl), &tolerance);
            RwMatrixUpdate(mdlGetMatrix(resource->mdl));
        }
        break;
    }
    case RESRC_TYPE_MODELNPC:
    {
        ResrcModelNpc* resource = (ResrcModelNpc*)MT_Scene_GetRes(resTypeId);
        RwMatrixTolerance tolerance;

        if (resource != NULL)
        {
            oldPosition = mdlGetMatrix(resource->mdl)->pos;
            RwV3dScale(&inversePosition, &oldPosition, -1.0f);
            mdlTranslate(resource->mdl, &inversePosition, rwCOMBINEPOSTCONCAT);
            mdlRotate(resource->mdl, &axis, markerParam->value10c, rwCOMBINEPOSTCONCAT);
            mdlTranslate(resource->mdl, &oldPosition, rwCOMBINEPOSTCONCAT);
            mdlGetMatrix(resource->mdl)->pos = markerParam->vec100;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(mdlGetMatrix(resource->mdl), &tolerance);
            RwMatrixUpdate(mdlGetMatrix(resource->mdl));
            if (resource->baseMdl != NULL)
            {
                RwV3d scale;

                scale.x = scale.y = scale.z = K_FldFrame_CtlGetSphereCollisRadius(resource->collisCtlTask);
                mdlRotate(resource->baseMdl, &axis, markerParam->value10c, rwCOMBINEPOSTCONCAT);
                mdlScale(resource->baseMdl, &scale, rwCOMBINEPOSTCONCAT);
                mdlTranslate(resource->baseMdl, &markerParam->vec100, rwCOMBINEPOSTCONCAT);
                mdlUpdate(resource->baseMdl);
            }
        }
        break;
    }
    case RESRC_TYPE_MODELFLD:
    {
        ResrcModelFld* resource = (ResrcModelFld*)MT_Scene_GetRes(resTypeId);
        RwMatrixTolerance tolerance;

        if (resource != NULL)
        {
            oldPosition = mdlGetMatrix(resource->mdl)->pos;
            RwV3dScale(&inversePosition, &oldPosition, -1.0f);
            mdlTranslate(resource->mdl, &inversePosition, rwCOMBINEPOSTCONCAT);
            mdlRotate(resource->mdl, &axis, markerParam->value10c, rwCOMBINEREPLACE);
            mdlTranslate(resource->mdl, &oldPosition, rwCOMBINEPOSTCONCAT);
            mdlGetMatrix(resource->mdl)->pos = markerParam->vec100;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(mdlGetMatrix(resource->mdl), &tolerance);
            RwMatrixUpdate(mdlGetMatrix(resource->mdl));
        }
        break;
    }
    default:
        K_ASSERT(false, 1389);
        break;
    }
    return true;
}

/* Script command: starts loading the field model "field/rmd/mMMM_NNN.RMD" (major id >= 0 in parameter 0) or
 * "field/grmd/fobjNNN.RMD" (major id -1) asynchronously and returns the Model pointer. */
// FUN_001c45e0
u32 K_Cmd_CREATE_FLD_MDL()
{
    char path[64];
    char buff[64];
    s32 majorId;
    u32 minorId;
    Model* mdl;

    majorId = scrGetIntPara(0);
    minorId = scrGetIntPara(1);

    if (majorId > -1)
    {
        strcpy(path, "field/rmd/m");

        sprintf(buff, "%03d_", majorId);
        strcat(path, buff);

        sprintf(buff, "%03d.RMD", minorId);
        strcat(path, buff);
    }
    else
    {
        strcpy(path, "field/grmd/fobj");
        sprintf(buff, "%03d.RMD", minorId);
        strcat(path, buff);
    }

    mdl = mdlCreateFromPath(MODEL_TYPE_FLD,
                            minorId,
                            path,
                            MDL_READASYNC);
    scrSetIntReturnVal((s32)mdl);

    return true;
}

// FUN_001C4700
u32 K_Cmd_CREATE_FLD_MDL_SYNC()
{
    u32 hasOverlay;
    RwV3d angles;
    Model* fldModel;
    s32 resId;
    s32 resTypeId;
    s32 returnValue;
    void* frame;
    RwMatrix* matrix;

    fldModel = (Model*)scrGetIntPara(0);
    resId = scrGetIntPara(1);
    resTypeId = 0;
    returnValue = 0;
    frame = NULL;

    if (mdlStreamRead(fldModel) == true)
    {
        if (MT_Scene_GetRes(RESRC_MAKE_TYPEID(resId, RESRC_TYPE_MODELFLD)) != NULL)
        {
            mdlDestroy(fldModel);
            scrSetIntReturnVal(0);
            return true;
        }

        resTypeId = MT_Scene_CreateResModelFld(resId, fldModel);
        /* The loop-shaped block is retail's own layout (jump to the count test, one pass, leave); Persona 4's twin
         * (00177B30) is written the same way. hasOverlay is never initialised: FldRc_FindObjectFrame writes it, and
         * retail compares it against 1 unconditionally after the block. */
        while (K_Field_Get()->rcResCount > 0)
        {
            frame = FldRc_FindObjectFrame(K_Field_Get()->rcRes[0], resId, &hasOverlay);
            break;
        }
        if (frame != NULL)
        {
            matrix = RwFrameGetLTM(frame);
            angles.x = KDraw_MatrixPitchDeg(matrix);
            angles.y = KDraw_MatrixYawDeg(matrix);
            angles.z = KDraw_MatrixRollDeg(matrix);
            MT_Scene_SetResPlacement((u16)resTypeId, &matrix->pos, &angles);
            mdlTransform(fldModel, matrix, 0);
            mdlSetEffectLayer(fldModel, MDL_EFFECT_LAYER_FRONT);
            mdlAnimSet(fldModel, 0, 0, 8, MDLANIM_FLAG_LOOP);
        }
        if (hasOverlay == 1)
        {
            ResrcModelFld* res = (ResrcModelFld*)MT_Scene_GetRes((u16)resTypeId);
            res->overlay = 1;
        }
        returnValue = 1;
    }
    scrSetIntReturnVal(resTypeId);
    return returnValue;
}

// FUN_001C48F0
u32 Cmd_CreateModelResource()
{
    Model* model;
    u32 resourceId;
    u32 created;

    model = (Model*)scrGetIntPara(0);
    resourceId = 0;
    created = 0;
    if (mdlStreamRead(model) == true)
    {
        resourceId = (u16)MT_Scene_CreateResModelFld(
            K_Misc_FindNextFreeResId(RESRC_TYPE_MODELFLD), model);
        created = 1;
    }
    scrSetIntReturnVal(resourceId);

    return created;
}

// FUN_001c4990
u32 K_Cmd_SET_FLD_MDL_OVERLAY()
{
    s32 resTypeId;
    s32 overlay;
    ResrcModelFld* resource;

    resTypeId = scrGetIntPara(0);
    overlay = scrGetIntPara(1);
    resource = (ResrcModelFld*)MT_Scene_GetRes((u16)resTypeId);
    if (resource != NULL)
    {
        resource->overlay = (u32)overlay;
    }

    return true;
}

/* COMM 313(type, id): start an async model load and return the Model pointer as the script result word.
 * Parameter 0 is the last argument pushed. */
// FUN_001c4a00
u32 K_Cmd_CREATE_MDL()
{
    s32 type;
    s32 id;
    Model* mdl;

    type = scrGetIntPara(0);
    id = scrGetIntPara(1);

    mdl = mdlCreateAndResolvePath(type, id, MDL_READASYNC);

    scrSetIntReturnVal((s32)mdl);

    return true;
}

/* COMM 314(model, shadow): return 0 and yield while mdlStreamRead is pending. Once ready, create the MODELNPC
 * resource at the next free ID, clone gFldBaseMdl into it and return the resource ID without checking it for
 * zero. COMM 501 (K_Cmd_SET_NPC_SHADOW) can then set the ring radius if the NPC has a shadow task. */
// FUN_001c4a60
u32 K_Cmd_CREATE_NPC_SYNC()
{
    Model* mdl;
    s32 resTypeId;
    u32 isNpcCreated;
    s32 shadowParam;
    ResrcModelNpc* npc;

    mdl = (Model*)scrGetIntPara(0);
    shadowParam = scrGetIntPara(1);

    resTypeId = 0;
    isNpcCreated = false;

    if (mdlStreamRead(mdl) == true)
    {
        resTypeId = MT_Scene_CreateResModelNpc(
            K_Misc_FindNextFreeResId(RESRC_TYPE_MODELNPC), shadowParam, mdl);

        npc = (ResrcModelNpc*)MT_Scene_GetRes(resTypeId);
        npc->baseMdl = mdlClone(gFldBaseMdl);

        isNpcCreated = true;
    }

    scrSetIntReturnVal(resTypeId);

    return isNpcCreated;
}

/* Script command: sets the sphere collision radius (float parameter 1) of a MODELCHAR / MODELNPC resource's collision
 * controller; an NPC's base model is rescaled to match. */
// FUN_001c4b30
u32 K_Cmd_RESRC_MDL_SET_COLLIS_RADIUS()
{
    s32 resTypeId;
    f32 sphereCollisRadius;
    ResrcModelChar* character;
    ResrcModelNpc* npc;
    RwV3d baseMdlScale;

    resTypeId = scrGetIntPara(0);
    sphereCollisRadius = scrGetFloatPara(1);

    switch (RESRC_GET_TYPE(resTypeId))
    {
        case RESRC_TYPE_MODELCHAR:
            character = (ResrcModelChar*)MT_Scene_GetRes(resTypeId);
            if (character != NULL)
            {
                K_FldFrame_CtlSetSphereCollisRadius(character->collisCtlTask, sphereCollisRadius);
            }
            break;

        case RESRC_TYPE_MODELNPC:
            npc = (ResrcModelNpc*)MT_Scene_GetRes(resTypeId);
            if (npc != NULL)
            {
                K_FldFrame_CtlSetSphereCollisRadius(npc->collisCtlTask, sphereCollisRadius);

                if (npc->baseMdl != NULL)
                {
                    baseMdlScale.z = sphereCollisRadius;
                    baseMdlScale.y = sphereCollisRadius;
                    baseMdlScale.x = sphereCollisRadius;

                    mdlScale(npc->baseMdl, &baseMdlScale, rwCOMBINEPOSTCONCAT);
                    mdlUpdate(npc->baseMdl);
                }
            }
            break;

        default: K_ASSERT(false, 1598);
    }

    return true;
}

/* Script command (blocking): creates the "traest proc" effect task (TRAEST.EPL; parameter 0 = its mode, 0 or 1) and
 * waits until the task has ended. */
// FUN_001c4c50
u32 K_Cmd_PLAY_TRAEST_EFFECT_AND_WAIT()
{
    ScrData* scr;
    KwlnTask* task;
    s32 mode;

    scr = scrGetCurrent();
    task = scrGetUserData();
    mode = scrGetIntPara(0);

    if (task == NULL)
    {
        scrSetUserData(scr->task, K_Support_CreateTraestProcTask(0, mode));
        return false;
    }

    if (kwlnTaskExists(task) == true)
    {
        return false;
    }

    scrSetUserData(scr->task, 0);
    return true;
}

/* Script command: true when party member `para0` (pc id) carries a collected equipment record in slot `para1` (script
 * call order is (slot, pc id)). */
// FUN_001c4d10
u32 K_Cmd_HAS_SAVED_EQUIPMENT()
{
    u32 result;
    u16 pcId;
    s32 slot;

    result = false;
    pcId = (u16)scrGetIntPara(0);
    slot = scrGetIntPara(1);
    if (datHasSavedEquipment(pcId, slot) != NULL)
    {
        result = true;
    }
    scrSetIntReturnVal((s32)result);
    return true;
}

// FUN_001c4d90
u32 K_Cmd_GET_SAVED_EQUIPMENT_RANK()
{
    DatEquipment* savedEquipment;

    savedEquipment = datGetSavedEquipmentPtr((u16)scrGetIntPara(0), scrGetIntPara(1));
    scrSetIntReturnVal(savedEquipment->rank);
    return true;
}

// FUN_001c4df0
u32 K_Cmd_GET_SAVED_EQUIPMENT_ID()
{
    void* savedEquipment;

    savedEquipment = datGetSavedEquipmentPtr((u16)scrGetIntPara(0), scrGetIntPara(1));
    scrSetIntReturnVal(*(u16*)savedEquipment);
    return true;
}

/* Script command: hands every collected equipment record of the party member `para0` over to the shared stock. */
// FUN_001c4e50
u32 K_Cmd_MOVE_SAVED_EQUIPMENT_TO_STOCK()
{
    s32 itemIndex;
    s32 stockSlot;
    void* savedEquipment;
    s32 value;

    for (itemIndex = 0; itemIndex < 4; itemIndex++)
    {
        if (datHasSavedEquipment((u16)scrGetIntPara(0), itemIndex) == NULL)
        {
            continue;
        }

        savedEquipment = datGetSavedEquipmentPtr((u16)scrGetIntPara(0), itemIndex);
        stockSlot = 0;
        while (stockSlot < 20)
        {
            if (datGetEquipmentId(-1, stockSlot) == 0)
            {
                break;
            }
            stockSlot++;
        }
        if (stockSlot >= 20)
        {
            K_ASSERT(false, 1682);
        }
        datSetEquipmentRecord(-1, (s16)stockSlot, savedEquipment);
        value = scrGetIntPara(0);
        datClearSavedEquipmentSlot(value, itemIndex);
    }

    return true;
}

/* Script command: counts Aragaki's equipment (character PC_SHINJIRO_OR_METIS): the non-empty collected-equipment slots (up to 4) plus the
 * equipped items whose record is found (up to 4 slots). */
// FUN_001c4f70
u32 K_Cmd_COUNT_ARAGAKI_EQUIPMENT()
{
    s32 count;
    s32 slot;
    s32 equipmentIndex;

    count = 0;
    for (slot = 0; slot < 4; slot++)
    {
        if (datHasSavedEquipment(PC_SHINJIRO_OR_METIS, slot) != NULL)
        {
            count++;
        }
    }
    for (slot = 0; slot < 4; slot++)
    {
        equipmentIndex = datGetEquipmentIdx(PC_SHINJIRO_OR_METIS, (s16)slot);
        if (datIsPartyEquipmentPlayerSupplied(PC_SHINJIRO_OR_METIS, equipmentIndex) != 0)
        {
            count++;
        }
    }
    scrSetIntReturnVal(count);
    return true;
}
/* Late field-command helpers use the same typed script/resource APIs as the command table. */

/* These are the retail GP-backed command state words.  They are shared with the
 * field script task; preserve their GP relocation form. */


/* Script command: returns the equipment id of memento piece number `para0`. */
// FUN_001c5040
u32 K_Cmd_GET_ARAGAKI_EQUIPMENT_ID()
{
    s32 index;
    s32 result;
    s32 count;

    result = 0;
    index = scrGetIntPara(0);
    {
        s32 slot;
        u16* savedItem;

        savedItem = NULL;
        count = 0;
        slot = 0;
        while (slot < 4)
        {
            if (datHasSavedEquipment(PC_SHINJIRO_OR_METIS, slot) != NULL)
            {
                if (count == index)
                {
                    savedItem = (u16*)datGetSavedEquipmentPtr(PC_SHINJIRO_OR_METIS, slot);
                }
                count++;
            }
            slot++;
        }
        if (savedItem != NULL)
        {
            result = *savedItem;
        }
    }
    {
        s32 equipmentIndex;
        s32 slot;

        slot = 0;
        while (slot < 4)
        {
            equipmentIndex = datGetEquipmentIdx(PC_SHINJIRO_OR_METIS, (s16)slot);
            if (datIsPartyEquipmentPlayerSupplied(PC_SHINJIRO_OR_METIS, equipmentIndex) != 0)
            {
                if (count == index)
                {
                    result = (u16)datGetEquipmentId(PC_SHINJIRO_OR_METIS, equipmentIndex);
                }
                count++;
            }
            slot++;
        }
    }

    scrSetIntReturnVal((s32)result);
    return true;
}

/* Script command: copies the saved and worn equipment of Aragaki (PC_SHINJIRO_OR_METIS) into the shared stock;
 * nothing is removed from him. */
// FUN_001c5180
u32 K_Cmd_COPY_ARAGAKI_EQUIPMENT_TO_STOCK()
{
    {
        s32 slot;
        s32 freeSlot;
        void* item;

        for (slot = 0; slot < 4; slot++)
        {
            if (datHasSavedEquipment(PC_SHINJIRO_OR_METIS, slot) == NULL)
            {
                continue;
            }
            item = datGetSavedEquipmentPtr(PC_SHINJIRO_OR_METIS, slot);
            freeSlot = 0;
            while (freeSlot < 20)
            {
                if (datGetEquipmentId(-1, freeSlot) == 0)
                {
                    break;
                }
                freeSlot++;
            }
            if (freeSlot >= 20)
            {
                K_ASSERT(false, 1779);
            }
            datSetEquipmentRecord(-1, (s16)freeSlot, item);
        }
    }
    {
        s32 slot;
        s32 equipmentIndex;
        void* item;

        for (slot = 0; slot < 4; slot++)
        {
            equipmentIndex = datGetEquipmentIdx(PC_SHINJIRO_OR_METIS, (s16)slot);
            if (datIsPartyEquipmentPlayerSupplied(PC_SHINJIRO_OR_METIS, equipmentIndex) == 0)
            {
                continue;
            }
            item = datGetEquipmentPtr(PC_SHINJIRO_OR_METIS, equipmentIndex);
            {
                s32 freeSlot;

                freeSlot = 0;
                while (freeSlot < 20)
                {
                    if (datGetEquipmentId(-1, freeSlot) == 0)
                    {
                        break;
                    }
                    freeSlot++;
                }
                if (freeSlot >= 20)
                {
                    K_ASSERT(false, 1799);
                }
                datSetEquipmentRecord(-1, (s16)freeSlot, item);
            }
        }
    }
    return true;
}

/* Script command: plays a system sound effect (sound bank 0). */
// FUN_001c5340
u32 K_Cmd_PLAY_COMMON_SE()
{
    s32 command;
    s32 pan;
    s32 mappedMode;

    pan = scrGetIntPara(1);
    command = scrGetIntPara(0);
    mappedMode = 0;
    switch (command)
    {
    case 0:
        mappedMode = 0;
        break;
    case 1:
        mappedMode = 1;
        break;
    case 2:
        mappedMode = 6;
        break;
    case 3:
        mappedMode = 7;
        break;
    default:
        break;
    }
    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, (s16)mappedMode, (s16)command, (s16)pan);
    return true;
}

// FUN_001c5400
u32 K_Cmd_PLAY_SPU_BSE_CUE_SLOT_8()
{
    s32 variant;
    s32 pan;

    pan = scrGetIntPara(1);
    variant = scrGetIntPara(0);
    H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 8, (s16)variant, (s16)pan);
    return true;
}

// FUN_001c5460
u32 K_Cmd_GET_BGM()
{
    scrSetIntReturnVal(H_Snd_GetCurrentBgm());

    return true;
}

// FUN_001c54a0
u32 K_Cmd_PLAY_BGM()
{
    s16 currBgm;
    s32 reqBgm;

    currBgm = H_Snd_GetCurrentBgm();

    if (currBgm != scrGetIntPara(0))
    {
        H_Snd_PlayBgm(scrGetIntPara(0), 1);
    }

    return true;
}

// FUN_001c5510
u32 K_Cmd_STOP_BGM_FADE()
{
    H_Snd_StopBgmFade(scrGetIntPara(0));

    return true;
}

// FUN_001c5550
u32 K_Cmd_REQUEST_BGM()
{
    s16 id;
    s16 unused;

    id = (s16)scrGetIntPara(0);
    unused = (s16)scrGetIntPara(1);
    H_Snd_RequestBgm(id, unused);
    return true;
}

// FUN_001c55b0
u32 K_Cmd_PLAY_ENV_SOUND()
{
    s32 index;
    const char* name;

    index = scrGetIntPara(0);
    /* COMM 388 takes an unchecked index (0 empty, 1..11 ENV_001..011, 12/13 ENV_050/054). Channel 4 PlayFile
     * takes a basename, not the field BGM path. True signals command completion. */
    name = sFldEnvSoundFiles[index];
    H_Snd_PlayFile(HSND_CHANNEL_AMBIENCE, name);
    return true;
}

// FUN_001c5600
u32 K_Cmd_IS_FOLLOWER_IN_BATTLE()
{
    s8 followerIndex;

    followerIndex = (s8)(scrGetIntPara(0) + 1);
    if (Y_Misc_IsFollowerInSoloBattle(followerIndex) == false)
    {
        scrSetIntReturnVal(false);
    }
    else
    {
        scrSetIntReturnVal(true);
    }
    return true;
}

// FUN_001c5670
u32 K_Cmd_GET_DUNGEON_FLOOR_EFFECT()
{
    scrSetIntReturnVal(K_FldDungeon_GetFloorEffect());

    return true;
}

// FUN_001c56a0
u32 K_Cmd_GET_NPC_COUNT()
{
    ResrcModelNpc* npc;
    s32 count;

    npc = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    count = 0;
    while (npc != NULL)
    {
        count++;
        npc = (ResrcModelNpc*)npc->base.next;
    }

    scrSetIntReturnVal(count);

    return true;
}

/* Script command: returns the party member id (2..10) that the NPC model number `para0` of the scene represents. */
// FUN_001c5700
u32 K_Cmd_GET_NPC_PC_ID()
{
    s32 index;
    s32 i;
    ResrcModelNpc* npc;
    Model* model;
    s32 pcId;

    index = scrGetIntPara(0);
    npc = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    pcId = 0;
    i = 0;
    while (npc != NULL)
    {
        if (index == i)
        {
            break;
        }
        i++;
        npc = (ResrcModelNpc*)npc->base.next;
    }

    if (npc != NULL)
    {
        model = npc->mdl;
        pcId = model->id / 50 + 1;
        if (model->id > MDL_NPC_PC_ID_SCRIPT_CUTOFF)
        {
            pcId = 0;
        }
    }
    scrSetIntReturnVal(pcId);
    return true;
}

// FUN_001c57b0
u32 K_Cmd_PC_HAS_SKILL()
{
    u16* skills;
    s32 slot;
    u32 found;
    u16 skillId;

    found = false;
    skills = datPersonaGetSkillsByPcId((u16)scrGetIntPara(0));
    for (slot = 0; slot < 8; slot++)
    {
        skillId = skills[slot];
        if (skillId != 0 && skillId == scrGetIntPara(1))
        {
            found = true;
            break;
        }
    }
    scrSetIntReturnVal(found);
    return true;
}

// FUN_001c5870
u32 K_Cmd_SET_MODELCHAR_ICON()
{
    s32 rawResourceId;
    u16 resourceId;
    s32 value;

    rawResourceId = scrGetIntPara(0);
    value = scrGetIntPara(1);
    resourceId = (u16)(rawResourceId & 0x3FF) | 0x400;
    MT_Scene_SetModelIconById(resourceId, (u8)value);
    return true;
}

// FUN_001c58d0
u32 K_Cmd_GET_MOON_PHASE()
{
    scrSetIntReturnVal(clndGetCurrentMoonPhase());

    return true;
}

// FUN_001c5900
u32 K_Cmd_BEGIN_STATUS_CHECK()
{
    (void)scrGetIntPara(0);
    K_FldUnit_SetPcShadowsPaused(1);
    K_FldUnit_HidePcModels();
    K_FldUnit_HideEcModels();
    K_FldUnit_DestroyPcBadstatTasks();

    if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI] != NULL)
    {
        K_FldFrame_StopAllEplSlots(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI]);
    }
    sCmdPartySwapState = 0;
    return true;
}

/* measured: K_Cmd_END_STATUS_CHECK edits 66 -> 0 with opt_lifetimes on (27 without: the two scans' `slot` is $s1 then $a1) and
 * opt_loop_invariants on (65 without: the constant 1 of the inlined K_FldUnit_IsPcActive, the table base and the
 * element address of the weapon loop are hoisted). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Poll sCmdPartySwapState using argument 0 as a PC ID. After marker and enemy setup checks, reload the matching
 * follower if present, wait for its model and attachments, then restore both sides. Return false while pending.
 * State 2 waits for markers, pauses encounters and returns true without resetting the state. */
// FUN_001c5980
u32 K_Cmd_END_STATUS_CHECK()
{
    s32 slot;
    s32 pcId;
    u32 swapState;
    s32 weapon;
    u32 valid;

    pcId = scrGetIntPara(0);
    swapState = sCmdPartySwapState;

    switch (swapState)
    {
    case 0:
    {
        if (K_FldUnit_ArePcMarkerTasksDone() == false)
        {
            return false;
        }
        if (K_FldUnit_AreEcMarkerTasksDone() == false)
        {
            return false;
        }
        if (K_FldUnit_SetupAllEcUnits() == false)
        {
            return false;
        }

        Y_StParts_SaveThinkStates();
        for (slot = 1; slot < 4; slot++)
        {
            if (K_FldUnit_IsPcActive(slot) && gFldUnitsPc[slot].charId == pcId)
            {
                break;
            }
        }

        K_FldUnit_ReleasePcSceneRes(0);
        K_FldUnit_ReleaseEcSceneRes(0);
        if (slot < 4)
        {
            K_FldUnit_DestroyPcMdl(slot);
            func_004c43b0();
            gFldUnitsPc[slot].mdl = K_FldUnit_LoadPcModel(pcId);
        }
        sCmdPartySwapState++;
        return false;
    }

    case 1:
    {
        for (slot = 1; slot < 4; slot++)
        {
            if (gFldUnitsPc[slot].genusBase != NULL && gFldUnitsPc[slot].charId == pcId)
            {
                break;
            }
        }

        if (slot < 4)
        {
            valid = true;
            if (mdlStreamRead(gFldUnitsPc[slot].mdl) == false)
            {
                return false;
            }
            for (weapon = 0; weapon < 5; weapon++)
            {
                if (mdlPollAttachedWpnReady(gFldUnitsPc[slot].mdl, weapon) == false)
                {
                    valid = false;
                    break;
                }
            }
            if (!valid)
            {
                return false;
            }
        }

        gFldUnitsPc[0].badstatTask = K_FldUnit_CreateBadstatCtlTask(NULL, &gFldUnitsPc[0]);
        K_FldUnit_RestorePcUnits(0);
        K_FldUnit_ShowPcModels();
        K_FldUnit_RestoreEcUnits();
        K_FldUnit_ShowEcModels();
        K_FldUnit_SetPcShadowsPaused(0);
        sCmdPartySwapState++;
        return false;
    }

    case 2:
    {
        if (K_FldUnit_ArePcMarkerTasksDone() == false)
        {
            return false;
        }
        if (K_FldUnit_AreEcMarkerTasksDone() == false)
        {
            return false;
        }
        K_Encount_SetPaused(1);
        break;
    }
    }

    if ((gMtScene->fldMajorId == FLD_MAJOR_DUNGEON && gMtScene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
    {
        datCalcRestoreAllPcVitals();
    }
    return true;
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop

// FUN_001c5d30
u32 K_Cmd_START_TIME_LIMIT_CHECK()
{
    sCmdTimeLimitStage = 0;
    sCmdTimeLimitFrame = 0;
    if (Y_TimeLimit_GetSeconds() == false)
    {
        mtMiscPlayOrStopEventAdx(0, 0x87, HSND_CHANNEL_EVENT_ADX);
        sCmdTimeLimitStage = 1;
    }
    return true;
}

/* Script command (blocking): when K_Cmd_START_TIME_LIMIT_CHECK found the clock at zero (stage 1), retries for 90 frames, each frame
 * stopping the clock and setting FLG_SUPPRESS_DATE_HUD (it only slides the date HUD off screen; it does not flag the hero dead), then
 * waits for the fade, starts the shared death script (FLDSCR_DIED_IN_TARTAROS) and sets VM result 2; with the limit not reached it sets
 * result 1 at once. Changing the HUD flag does not change the response: a different timeout response must redirect the script before this launch. */
// FUN_001c5d80
u32 K_Cmd_WAIT_TIME_LIMIT_GAME_OVER()
{
    if (sCmdTimeLimitStage == 1)
    {
        if (sCmdTimeLimitFrame < 0x5A)
        {
            Y_TimeLimit_Stop();
            datSetFlag(FLG_SUPPRESS_DATE_HUD, true);
            sCmdTimeLimitFrame++;
            scrSetIntReturnVal(0);
            return false;
        }

        if (H_Fade_IsIdleOrHolding() == false)
        {
            scrSetIntReturnVal(0);
            return false;
        }

        scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, gFldScrSize, FLDSCR_DIED_IN_TARTAROS);
        scrSetIntReturnVal(2);
        return true;
    }

    scrSetIntReturnVal(1);
    return true;
}

// FUN_001c5e60
u32 K_Cmd_CHK_SCENARIO_ANSWER()
{
    s32 isAnswer;

    isAnswer = false;
    if (datGetScenarioMode() == SCENARIO_MODE_ANSWER)
    {
        isAnswer = true;
    }

    scrSetIntReturnVal(isAnswer);

    return true;
}

// FUN_001c5eb0
u32 K_Cmd_ROLL_PARTY_FATIGUE()
{
    btlRollPartyFatigue();
    return true;
}
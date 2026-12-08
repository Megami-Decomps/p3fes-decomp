#include "Kosaka/k_command.h"
#include "Main/datAuxData.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_misc.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_dungeon.h"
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
#include "Event/mt_misc.h"
#include "h_pad.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "Kosaka/Field/k_majorIds.h"
#include "g_flags.h"
#include "Kosaka/Field/k_minorIds.h"

void FUN_003c8f70();
void fclMiscSetDoneFlag();
extern void* func_00177a40(u16 type, s32 slot);
extern void func_00177b50(s32 value, s32 slot);
extern DatEquipment* func_0016fdb0(s16 pcId, s32 equipmentIdx);
extern u8 func_0010a370(s16 channelIndex, const char* name);
extern void Y_TimeLimit_Stop(void);
static u32 sCmdPartySwapState; // 007ce278
static u32 sCmdTimeLimitStage; // 007ce274
static s32 sCmdTimeLimitFrame; // 007ce270

/*
 * Retail k_command passes the resource ID untruncated and narrows the second
 * argument. The mt_scene definition uses the opposite source widths, so keep
 * this translation unit's original ABI declaration local.
 */
extern void H_Pad_StartRumblePattern(s16 arg0, s16 arg1, s16 arg2, s16 arg3);
extern KwlnTask* func_001d6630(KwlnTask* parentTask, s32 duration, s32 heading);
extern void FUN_003c8f70(void);
extern void fclMiscSetDoneFlag(void);
extern u32 K_FldUnit_SetupAllEcUnits(void);
extern u32 func_001d1a90(void);
extern u32 func_001d1ce0(void);
extern void func_004c43b0(void);
extern void func_0030c440(void);
extern void btlRollPartyFatigue(void);
extern void func_003b78b0(u16 resourceId, void* data, void* values);
extern void func_0019c320(KwlnTask* task, f32 value);
extern void fclMiscSetBmdSource(BmdHeader* header);
extern u32 fclMiscHasEntry(s32 arg0, s32 arg1);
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
u32 K_Cmd_SET_CALENDAR_SEQUENCE()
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
u32 K_Cmd_001c2580()
{
    func_001d0270();
    func_001bfcc0();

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
    return H_Fade_IsFadeOutDone() != false;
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
u32 K_Cmd_SET_EVENT_CAMERA()
{
    s32 arg0;
    s32 arg1;
    s32 arg2;
    s32 arg3;

    arg0 = scrGetIntPara(0);
    arg1 = scrGetIntPara(1);
    arg2 = scrGetIntPara(2);
    arg3 = scrGetIntPara(3);
    H_Pad_StartRumblePattern((s16)arg0, (s16)arg1, (s16)arg2, (s16)arg3);
    return true;
}

// FUN_001c28d0
u32 K_Cmd_001c28d0()
{
    H_Pad_StopRumble();

    return true;
}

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
            func_0019c320(npc->renderTexShadowTask,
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
u32 K_Cmd_001c2ed0()
{
    scrSetIntReturnVal(datGetLevel(scrGetIntPara(0)));

    return true;
}

// FUN_001C2F20
u32 K_Cmd_REVIVE_FROM_DOWN()
{
    s32 pcId;

    pcId = scrGetIntPara(0);
    if ((datGetBadStatusNoDown((s16)pcId) & UNIT_BADSTATUS_DEAD) != 0)
    {
        datSetHp((s16)pcId, 1);
        datClearBadStatus((s16)pcId, 0x80000);
    }

    return true;
}

// FUN_001c2fa0
u32 K_Cmd_001c2fa0()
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
u32 K_Cmd_001c30a0()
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
u32 K_Cmd_001c3370()
{
    scrSetIntReturnVal(datGetFatigueCounter(scrGetIntPara(0)));

    return true;
}

// FUN_001c33c0
u32 K_Cmd_001c33c0()
{
    scrSetIntReturnVal(datGetOldFatigueCounter(scrGetIntPara(0)));

    return true;
}

// FUN_001c3410
u32 K_Cmd_001c3410()
{
    scrSetIntReturnVal(datGetExp(scrGetIntPara(0)));

    return true;
}

// FUN_001c3460
u32 K_Cmd_001c3460()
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
u32 K_Cmd_001c3540()
{
    scrSetIntReturnVal(datGetBadStatusNoDown(scrGetIntPara(0)));

    return true;
}

// FUN_001C3590
u32 K_Cmd_GET_FIELD_VALUE()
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
u32 K_Cmd_SET_FIELD_VALUE()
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
u32 K_Cmd_GET_EQUIPMENT_VALUE()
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


// FUN_001c3790
u32 K_Cmd_001c3790()
{
    scrSetIntReturnVal(func_001b9130());

    return true;
}

// FUN_001C37C0
u32 K_Cmd_SET_CAMERA_FOCUS()
{
    s32 value;

    value = scrGetIntPara(0);
    func_001d6270(NULL, scrGetIntPara(1), value);
    return true;
}
// FUN_001C3820
u32 K_Cmd_SET_CAMERA_HEADING()
{
    s32 value;

    value = scrGetIntPara(0);
    func_001d6630(NULL, scrGetIntPara(1), value);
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
u32 K_Cmd_GET_FIELD_OBJECT_ACTIVE()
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
u32 K_Cmd_GET_FIELD_OBJECT_VARIANT()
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
u32 K_Cmd_GET_FIELD_OBJECT_FLAG()
{
    FldObject* object;

    object = gFldScriptObject;
    scrSetIntReturnVal(object->work->count);
    return true;
}

// FUN_001C3AD0
u32 K_Cmd_RESET_FIELD_OBJECT()
{
    func_001d22a0(gFldScriptObject);
    return true;
}

/* measured: FUN_001C3B00 is nd 8 without opt_propagation off. */
#pragma push
#pragma opt_propagation off
// FUN_001C3B00
u32 K_Cmd_ADD_FIELD_OBJECT()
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
u32 K_Cmd_001c3c40()
{
    scrSetIntReturnVal(datGetAuxData(scrGetIntPara(0)));

    return true;
}

// FUN_001c3c80
u32 K_Cmd_001c3c80()
{
    datSetAuxData(scrGetIntPara(0), scrGetIntPara(1));

    return true;
}

// FUN_001C3CD0
u32 FUN_001C3CD0()
{
    s32 resourceId;
    s32 value;
    ScrData* script;

    resourceId = scrGetIntPara(0);
    value = scrGetIntPara(1);
    fclMiscOrStateFlags(1);
    script = scrGetCurrent();
    fclMiscSetBmdSource(script->msgContentHeader);
    fclMiscQueueRequest(resourceId, value, 0, 0);

    return true;
}

// FUN_001C3D60
u32 Cmd_TestResourceValue()
{
    s32 resourceId;
    s32 value;

    resourceId = scrGetIntPara(0);
    value = scrGetIntPara(1);

    return fclMiscHasEntry(resourceId, value) == 0;
}

// FUN_001c3dc0
u32 K_Cmd_001c3dc0()
{
    FUN_003c8f70();
    fclMiscSetDoneFlag();

    return true;
}

// FUN_001C3DF0
u32 FUN_001C3DF0()
{
    if (scrGetIntPara(0) == 0)
    {
        if (K_Field_Get()->mapTask != NULL)
        {
            FUN_00429e80(K_Field_Get()->mapTask, 0);
        }
        K_Field_Get()->mapObjectsEnabled = 1;
    }
    else
    {
        if (K_Field_Get()->mapTask != NULL)
        {
            FUN_00429e80(K_Field_Get()->mapTask, 1);
        }
        K_Field_Get()->mapObjectsEnabled = 0;
    }
    return true;
}

// FUN_001C3EB0
u32 FUN_001C3EB0()
{
    s32 value;

    value = scrGetIntPara(0);
    if (value == 0)
    {
        FUN_00434e60();
    }
    else
    {
        FUN_00434d30();
    }
    scrSetIntReturnVal(value);

    return true;
}

// FUN_001C3F10
u32 FUN_001C3F10()
{
    s32 value;

    value = scrGetIntPara(0);
    FUN_00435370((s8)value);
    scrSetIntReturnVal(value);

    return true;
}

/* Owner object of the value-list script commands: a count followed by the entries. */
typedef struct KCmdValueList
{
    u32 count;    // 0x00
    u32 items[1]; // 0x04
} KCmdValueList;

// FUN_001c3f60
u32 K_Cmd_001c3f60()
{
    KCmdValueList* list;

    list = scrGetUnkF0();
    scrSetIntReturnVal(list->count);

    return true;
}

// FUN_001c3f90
u32 K_Cmd_001c3f90()
{
    s32 idx;
    KCmdValueList* list;

    idx = scrGetIntPara(0);
    list = scrGetUnkF0();
    scrSetIntReturnVal(list->items[idx]);

    return true;
}

// FUN_001C3FE0
u32 FUN_001C3FE0()
{
    s32 value;
    s32 count;
    s32 i;
    u32 found;
    KCmdValueList* list;
    u32* entry;

    value = scrGetIntPara(0);
    found = 0;
    list = scrGetUnkF0();
    i = 0;
    count = list->count;
    for (; i < count; i++)
    {
        entry = &list->items[i];
        if (*entry == value)
        {
            found = 1;
            break;
        }
    }
    scrSetIntReturnVal((s32)found);
    return true;
}

// FUN_001C4080
u32 FUN_001C4080()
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

// FUN_001C4120
u32 FUN_001C4120()
{
    s32 mode;
    s32 resourceTypeId;
    Resrc* hit;
    ResrcVecParam* marker;
    RwV3d oldPosition;
    RwV3d inversePosition;
    RwV3d axis;

    resourceTypeId = scrGetIntPara(0);
    mode = scrGetIntPara(1);
    hit = MT_Scene_GetResListHead(RESRC_TYPE_14);
    axis = sKCommandAxis;
    K_ASSERT(hit != NULL, 1292);
    while (hit != NULL)
    {
        if (RESRC_GET_ID(hit->resTypeId) == mode)
        {
            break;
        }
        hit = hit->next;
    }
    marker = (ResrcVecParam*)hit;

    switch (RESRC_GET_TYPE(resourceTypeId))
    {
    case RESRC_TYPE_MODELCHAR:
    {
        ResrcModelChar* resource = (ResrcModelChar*)MT_Scene_GetRes(resourceTypeId);
        RwMatrixTolerance tolerance;

        if (resource != NULL)
        {
            oldPosition = mdlGetMatrix(resource->mdl)->pos;
            RwV3dScale(&inversePosition, &oldPosition, -1.0f);
            mdlTranslate(resource->mdl, &inversePosition, rwCOMBINEPOSTCONCAT);
            mdlRotate(resource->mdl, &axis, marker->value10c, rwCOMBINEREPLACE);
            mdlTranslate(resource->mdl, &oldPosition, rwCOMBINEPOSTCONCAT);
            mdlGetMatrix(resource->mdl)->pos = marker->vec100;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(mdlGetMatrix(resource->mdl), &tolerance);
            RwMatrixUpdate(mdlGetMatrix(resource->mdl));
        }
        break;
    }
    case RESRC_TYPE_MODELNPC:
    {
        ResrcModelNpc* resource = (ResrcModelNpc*)MT_Scene_GetRes(resourceTypeId);
        RwMatrixTolerance tolerance;

        if (resource != NULL)
        {
            oldPosition = mdlGetMatrix(resource->mdl)->pos;
            RwV3dScale(&inversePosition, &oldPosition, -1.0f);
            mdlTranslate(resource->mdl, &inversePosition, rwCOMBINEPOSTCONCAT);
            mdlRotate(resource->mdl, &axis, marker->value10c, rwCOMBINEPOSTCONCAT);
            mdlTranslate(resource->mdl, &oldPosition, rwCOMBINEPOSTCONCAT);
            mdlGetMatrix(resource->mdl)->pos = marker->vec100;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(mdlGetMatrix(resource->mdl), &tolerance);
            RwMatrixUpdate(mdlGetMatrix(resource->mdl));
            if (resource->baseMdl != NULL)
            {
                RwV3d scale;

                scale.x = scale.y = scale.z = K_FldFrame_CtlGetSphereCollisRadius(resource->collisCtlTask);
                mdlRotate(resource->baseMdl, &axis, marker->value10c, rwCOMBINEPOSTCONCAT);
                mdlScale(resource->baseMdl, &scale, rwCOMBINEPOSTCONCAT);
                mdlTranslate(resource->baseMdl, &marker->vec100, rwCOMBINEPOSTCONCAT);
                mdl00317730(resource->baseMdl);
            }
        }
        break;
    }
    case RESRC_TYPE_MODELFLD:
    {
        ResrcModelFld* resource = (ResrcModelFld*)MT_Scene_GetRes(resourceTypeId);
        RwMatrixTolerance tolerance;

        if (resource != NULL)
        {
            oldPosition = mdlGetMatrix(resource->mdl)->pos;
            RwV3dScale(&inversePosition, &oldPosition, -1.0f);
            mdlTranslate(resource->mdl, &inversePosition, rwCOMBINEPOSTCONCAT);
            mdlRotate(resource->mdl, &axis, marker->value10c, rwCOMBINEREPLACE);
            mdlTranslate(resource->mdl, &oldPosition, rwCOMBINEPOSTCONCAT);
            mdlGetMatrix(resource->mdl)->pos = marker->vec100;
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
u32 FUN_001C4700()
{
    u32 hasOverlay;
    RwV3d angles;
    Model* model;
    s32 resourceId;
    s32 createdId;
    s32 returnValue;
    void* frame;
    RwMatrix* matrix;

    model = (Model*)scrGetIntPara(0);
    resourceId = scrGetIntPara(1);
    createdId = 0;
    returnValue = 0;
    frame = NULL;

    if (mdlStreamRead(model) == true)
    {
        if (MT_Scene_GetRes(RESRC_MAKE_TYPEID(resourceId, RESRC_TYPE_MODELFLD)) != NULL)
        {
            mdlDestroy(model);
            scrSetIntReturnVal(0);
            return true;
        }

        createdId = MT_Scene_CreateResModelFld(resourceId, model);
        /* The loop-shaped block is retail's own layout (jump to the count test, one pass, leave); Persona 4's twin
         * (00177B30) is written the same way. hasOverlay is never initialised: FUN_001b32f0 writes it, and
         * retail compares it against 1 unconditionally after the block. */
        while (K_Field_Get()->rcResCount > 0)
        {
            frame = FUN_001b32f0(K_Field_Get()->rcRes[0], resourceId, &hasOverlay);
            break;
        }
        if (frame != NULL)
        {
            matrix = RwFrameGetLTM(frame);
            angles.x = KDraw_MatrixPitchDeg(matrix);
            angles.y = KDraw_MatrixYawDeg(matrix);
            angles.z = KDraw_MatrixRollDeg(matrix);
            func_003b78b0((u16)createdId, &matrix->pos, &angles);
            mdl00318a70(model, matrix, 0);
            func_00319230(model, 3);
            mdlAnimSet(model, 0, 0, 8, MDLANIM_FLAG_LOOP);
        }
        if (hasOverlay == 1)
        {
            ResrcModelFld* res = (ResrcModelFld*)MT_Scene_GetRes((u16)createdId);
            res->overlay = 1;
        }
        returnValue = 1;
    }
    scrSetIntReturnVal(createdId);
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
u32 func_001c4990()
{
    s32 resourceId;
    s32 value;
    ResrcModelFld* resource;

    resourceId = scrGetIntPara(0);
    value = scrGetIntPara(1);
    resource = (ResrcModelFld*)MT_Scene_GetRes((u16)resourceId);
    if (resource != NULL)
    {
        resource->overlay = (u32)value;
    }

    return true;
}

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

// FUN_001c4a60
u32 K_Cmd_CREATE_NPC_SYNC()
{
    Model* mdl;
    s32 resTypeId;
    u32 isNpcCreated;
    s32 param2;
    ResrcModelNpc* npc;

    mdl = (Model*)scrGetIntPara(0);
    param2 = scrGetIntPara(1);

    resTypeId = 0;
    isNpcCreated = false;

    if (mdlStreamRead(mdl) == true)
    {
        resTypeId = MT_Scene_CreateResModelNpc(
            K_Misc_FindNextFreeResId(RESRC_TYPE_MODELNPC), param2, mdl);

        npc = (ResrcModelNpc*)MT_Scene_GetRes(resTypeId);
        npc->baseMdl = mdlClone(gFldBaseMdl);

        isNpcCreated = true;
    }

    scrSetIntReturnVal(resTypeId);

    return isNpcCreated;
}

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
                    mdl00317730(npc->baseMdl);
                }
            }
            break;

        default: K_ASSERT(false, 1598);
    }

    return true;
}

// FUN_001c4c50
u32 func_001c4c50()
{
    ScrData* current;
    KwlnTask* task;
    s32 value;

    current = scrGetCurrent();
    task = scrGetUnkF0();
    value = scrGetIntPara(0);

    if (task == NULL)
    {
        func_0035c1a0(current->task, K_Support_CreateTraestProcTask(0, value));
        return false;
    }

    if (kwlnTaskExists(task) == true)
    {
        return false;
    }

    func_0035c1a0(current->task, 0);
    return true;
}

// FUN_001c4d10
u32 func_001c4d10()
{
    u32 result;
    u16 id;
    s32 index;

    result = false;
    id = (u16)scrGetIntPara(0);
    index = scrGetIntPara(1);
    if (func_00177a40(id, index) != NULL)
    {
        result = true;
    }
    scrSetIntReturnVal((s32)result);
    return true;
}

// FUN_001c4d90
u32 func_001c4d90()
{
    DatEquipment* item;

    item = func_00177a90((u16)scrGetIntPara(0), scrGetIntPara(1));
    scrSetIntReturnVal(item->rank);
    return true;
}

// FUN_001c4df0
u32 func_001c4df0()
{
    void* item;

    item = func_00177a90((u16)scrGetIntPara(0), scrGetIntPara(1));
    scrSetIntReturnVal(*(u16*)item);
    return true;
}

// FUN_001c4e50
u32 func_001c4e50()
{
    s32 itemIndex;
    s32 freeSlot;
    void* item;
    s32 value;

    for (itemIndex = 0; itemIndex < 4; itemIndex++)
    {
        if (func_00177a40((u16)scrGetIntPara(0), itemIndex) == NULL)
        {
            continue;
        }

        item = func_00177a90((u16)scrGetIntPara(0), itemIndex);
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
            K_ASSERT(false, 1682);
        }
        datSetEquipmentRecord(-1, (s16)freeSlot, item);
        value = scrGetIntPara(0);
        func_00177b50(value, itemIndex);
    }

    return true;
}

// FUN_001c4f70
u32 func_001c4f70()
{
    s32 count;
    s32 slot;
    s32 equipmentIndex;

    count = 0;
    for (slot = 0; slot < 4; slot++)
    {
        if (func_00177a40(PC_SHINJIRO_OR_METIS, slot) != NULL)
        {
            count++;
        }
    }
    for (slot = 0; slot < 4; slot++)
    {
        equipmentIndex = datGetEquipmentIdx(PC_SHINJIRO_OR_METIS, (s16)slot);
        if (func_00177ca0(PC_SHINJIRO_OR_METIS, equipmentIndex) != 0)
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


// FUN_001c5040
u32 func_001c5040()
{
    s32 requested;
    s32 result;
    s32 count;

    result = 0;
    requested = scrGetIntPara(0);
    {
        s32 slot;
        u16* foundItem;

        foundItem = NULL;
        count = 0;
        slot = 0;
        while (slot < 4)
        {
            if (func_00177a40(PC_SHINJIRO_OR_METIS, slot) != NULL)
            {
                if (count == requested)
                {
                    foundItem = (u16*)func_00177a90(PC_SHINJIRO_OR_METIS, slot);
                }
                count++;
            }
            slot++;
        }
        if (foundItem != NULL)
        {
            result = *foundItem;
        }
    }
    {
        s32 equipmentIndex;
        s32 slot;

        slot = 0;
        while (slot < 4)
        {
            equipmentIndex = datGetEquipmentIdx(PC_SHINJIRO_OR_METIS, (s16)slot);
            if (func_00177ca0(PC_SHINJIRO_OR_METIS, equipmentIndex) != 0)
            {
                if (count == requested)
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

// FUN_001c5180
u32 func_001c5180()
{
    {
        s32 slot;
        s32 freeSlot;
        void* item;

        for (slot = 0; slot < 4; slot++)
        {
            if (func_00177a40(PC_SHINJIRO_OR_METIS, slot) == NULL)
            {
                continue;
            }
            item = func_00177a90(PC_SHINJIRO_OR_METIS, slot);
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
            if (func_00177ca0(PC_SHINJIRO_OR_METIS, equipmentIndex) == 0)
            {
                continue;
            }
            item = func_0016fdb0(PC_SHINJIRO_OR_METIS, equipmentIndex);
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

// FUN_001c5340
u32 func_001c5340()
{
    s32 command;
    s32 mode;
    s32 mappedMode;

    mode = scrGetIntPara(1);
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
    sdkSndStartStream(0, (s16)mappedMode, (s16)command, (s16)mode);
    return true;
}

// FUN_001c5400
u32 func_001c5400()
{
    s32 command;
    s32 mode;

    mode = scrGetIntPara(1);
    command = scrGetIntPara(0);
    sdkSndStartStream(1, 8, (s16)command, (s16)mode);
    return true;
}

// FUN_001c5460
u32 K_Cmd_GET_BGM()
{
    scrSetIntReturnVal(func_001099a0());

    return true;
}

// FUN_001c54a0
u32 K_Cmd_PLAY_BGM()
{
    s16 currBgm;
    s32 reqBgm;

    currBgm = func_001099a0();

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
u32 func_001c5550()
{
    s16 id;
    s16 unused;

    id = (s16)scrGetIntPara(0);
    unused = (s16)scrGetIntPara(1);
    hsndQueueSound(id, unused);
    return true;
}

// FUN_001c55b0
u32 func_001c55b0()
{
    s32 index;
    const char* name;

    index = scrGetIntPara(0);
    name = sFldEnvSoundFiles[index];
    func_0010a370(4, name);
    return true;
}

// FUN_001c5600
u32 func_001c5600()
{
    s8 index;

    index = (s8)(scrGetIntPara(0) + 1);
    if (FUN_0043a230(index) == false)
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
u32 K_Cmd_001c5670()
{
    scrSetIntReturnVal(K_FldDungeon_GetEncounterResult());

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

// FUN_001c5700
u32 func_001c5700()
{
    s32 index;
    s32 i;
    ResrcModelNpc* resource;
    Model* model;
    s32 floor;

    index = scrGetIntPara(0);
    resource = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    floor = 0;
    i = 0;
    while (resource != NULL)
    {
        if (index == i)
        {
            break;
        }
        i++;
        resource = (ResrcModelNpc*)resource->base.next;
    }

    if (resource != NULL)
    {
        model = resource->mdl;
        floor = model->id / 50 + 1;
        if (model->id > 500)
        {
            floor = 0;
        }
    }
    scrSetIntReturnVal(floor);
    return true;
}

// FUN_001c57b0
u32 func_001c57b0()
{
    u16* skills;
    s32 skillIndex;
    u32 found;
    u16 skillId;

    found = false;
    skills = datPersonaGetSkillsByPcId((u16)scrGetIntPara(0));
    for (skillIndex = 0; skillIndex < 8; skillIndex++)
    {
        skillId = skills[skillIndex];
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
u32 Cmd_SetResourceValueByte()
{
    s32 rawResourceId;
    u16 resourceId;
    s32 value;

    rawResourceId = scrGetIntPara(0);
    value = scrGetIntPara(1);
    resourceId = (u16)(rawResourceId & 0x3FF) | 0x400;
    func_003bb010(resourceId, (u8)value);
    return true;
}

// FUN_001c58d0
u32 K_Cmd_001c58d0()
{
    scrSetIntReturnVal(clndGetCurrentMoonPhase());

    return true;
}

// FUN_001c5900
u32 func_001c5900()
{
    (void)scrGetIntPara(0);
    func_001d1860(1);
    func_001d1910();
    func_001d1b60();
    K_FldUnit_DestroyPcBadstatTasks();

    if (K_Field_Get()->battleEffectTasks[3] != NULL)
    {
        K_FldFrame_StopAllEplSlots(K_Field_Get()->battleEffectTasks[3]);
    }
    sCmdPartySwapState = 0;
    return true;
}

/* Script command: swaps the field model of the party member `requestedId` (state 0 destroys the old model and starts
 * the new one, state 1 waits for it and its weapons, state 2 waits for the party to settle).
 * measured: func_001c5980 edits 66 -> 0 with opt_lifetimes on (27 without: the two scans' `slot` is $s1 then $a1) and
 * opt_loop_invariants on (65 without: the constant 1 of the inlined K_FldUnit_IsPcActive, the table base and the
 * element address of the weapon loop are hoisted). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_001c5980
u32 func_001c5980()
{
    s32 slot;
    s32 requestedId;
    u32 state;
    s32 weapon;
    u32 valid;

    requestedId = scrGetIntPara(0);
    state = sCmdPartySwapState;

    switch (state)
    {
    case 0:
    {
        if (func_001d1a90() == false)
        {
            return false;
        }
        if (func_001d1ce0() == false)
        {
            return false;
        }
        if (K_FldUnit_SetupAllEcUnits() == false)
        {
            return false;
        }

        FUN_00455b50();
        for (slot = 1; slot < 4; slot++)
        {
            if (K_FldUnit_IsPcActive(slot) && gFldUnitsPc[slot].charId == requestedId)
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
            gFldUnitsPc[slot].mdl = (Model*)K_FldUnit_LoadPcModel(requestedId);
        }
        sCmdPartySwapState++;
        return false;
    }

    case 1:
    {
        for (slot = 1; slot < 4; slot++)
        {
            if (gFldUnitsPc[slot].genusBase != NULL && gFldUnitsPc[slot].charId == requestedId)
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
                if (mdl00319770(gFldUnitsPc[slot].mdl, weapon) == false)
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
        func_001d19d0();
        K_FldUnit_RestoreEcUnits();
        func_001d1c20();
        func_001d1860(0);
        sCmdPartySwapState++;
        return false;
    }

    case 2:
    {
        if (func_001d1a90() == false)
        {
            return false;
        }
        if (func_001d1ce0() == false)
        {
            return false;
        }
        K_Encount_SetPaused(1);
        break;
    }
    }

    if ((gMtScene->fldMajorId == FLD_MAJOR_DUNGEON && gMtScene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == 1) ||
        (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == 3))
    {
        func_0030c440();
    }
    return true;
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop

// FUN_001c5d30
u32 func_001c5d30()
{
    sCmdTimeLimitStage = 0;
    sCmdTimeLimitFrame = 0;
    if (FUN_0045af40() == false)
    {
        mtMiscPlayEventAdx(0, 0x87, 3);
        sCmdTimeLimitStage = 1;
    }
    return true;
}

// FUN_001c5d80
u32 func_001c5d80()
{
    if (sCmdTimeLimitStage == 1)
    {
        if (sCmdTimeLimitFrame < 0x5A)
        {
            Y_TimeLimit_Stop();
            datSetFlag(FLG_HERO_DIED, true);
            sCmdTimeLimitFrame++;
            scrSetIntReturnVal(0);
            return false;
        }

        if (H_Fade_IsFadeOutDone() == false)
        {
            scrSetIntReturnVal(0);
            return false;
        }

        scrCreateTaskFromScriptMemory(10, gFldScrMemory, gFldScrSize, 1);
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
u32 func_001c5eb0()
{
    btlRollPartyFatigue();
    return true;
}
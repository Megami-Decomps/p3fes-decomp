#include "Scene/resrcManager.h"
#include "include_asm.h"
#include "h_cdvd.h"
#include "Main/g_data.h"
#include "Graphics/Model/mdlManager.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "Kosaka/k_assert.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */



// FUN_003b4fc0
ResrcManager* resrcMngCreate()
{
    ResrcManager* resMgr;

    resMgr = RwMalloc(sizeof(ResrcManager), rwMEMHINTDUR_GLOBAL);
    memset(resMgr, 0, sizeof(ResrcManager));
    
    return resMgr;
}

// FUN_003b5020
void resrcMngDestroy(ResrcManager* resManager)
{
    s32 i;
    Resrc* currList;

    if (resManager != NULL)
    {
        for (i = 0; i < RESRC_TYPE_MAX; i++)
        {
            currList = resrcMngGetListHead(resManager, i);

            while (currList != NULL)
            {
                resrcMngDestroyRes(resManager, currList);

                currList = resrcMngGetListHead(resManager, i);
            }
        }

        RwFree(resManager);
    }
}

/* Allocates and zeroes a resource of the size of its type, sets its type id and unit scale, rejects a duplicate id
 * ("warning!! duplicate resID!! not regist!") and appends it to the tail of the manager's list for that type; NULL
 * for an unknown type. */
// FUN_003b50d0
Resrc* resrcMngCreateRes(ResrcManager* resManager, u16 resTypeId)
{
    Resrc* res;
    Resrc* currRes;
    Resrc* listHead;
    u32 resSize;
    u16 resId;
    s32 resType;

    resId = resTypeId & 0xffff;
    resType = RESRC_GET_TYPE(resId);
    resSize = 0;
    if (resType >= RESRC_TYPE_MAX)
    {
        printf("warning!! not known resrc!! %s\n", __FILE__);
        return NULL;
    }

    switch (resType)
    {
    case RESRC_TYPE_MODELCHAR:
        resSize = sizeof(ResrcModelChar);
        break;
    case RESRC_TYPE_MODELUNK:
        resSize = 0x1d0;
        break;
    case RESRC_TYPE_MODELNPC:
        resSize = sizeof(ResrcModelNpc);
        break;
    case RESRC_TYPE_LIGHTCHAR:
        resSize = sizeof(ResrcLightChar);
        break;
    case RESRC_TYPE_LIGHTNPC:
        resSize = sizeof(ResrcLightNpc);
        break;
    case RESRC_TYPE_06:
        resSize = 0x108;
        break;
    case RESRC_TYPE_07:
        resSize = 0x110;
        break;
    case RESRC_TYPE_08:
        resSize = sizeof(Resrc);
        break;
    case RESRC_TYPE_MODELFLD:
        resSize = sizeof(ResrcModelFld);
        break;
    case RESRC_TYPE_11:
        resSize = 0x108;
        break;
    case RESRC_TYPE_FLD:
        resSize = sizeof(ResrcFld);
        break;
    case RESRC_TYPE_FLDHIT:
    case RESRC_TYPE_21:
        resSize = 0x150;
        break;
    case RESRC_TYPE_14:
    case RESRC_TYPE_15:
    case RESRC_TYPE_16:
    case RESRC_TYPE_17:
    case RESRC_TYPE_18:
    case RESRC_TYPE_19:
        resSize = 0x110;
        break;
    case RESRC_TYPE_20:
        resSize = 0x120;
        break;
    }

    if (resSize == 0)
    {
        return NULL;
    }

    res = RwMalloc(resSize, rwMEMHINTDUR_GLOBAL);
    memset(res, 0, resSize);
    res->resTypeId = resTypeId;
    res->scale.z = 1.0f;
    res->scale.y = 1.0f;
    res->scale.x = 1.0f;

    currRes = resManager->resLists[resType];
    for (listHead = currRes; listHead != NULL; listHead = listHead->next)
    {
        if (listHead->resTypeId == resId)
        {
            RwFree(res);
            printf("warning!! duplicate resID!! not regist!%s\n", __FILE__);
            K_ASSERT(false, 0xa8);
            return NULL;
        }
    }

    if (currRes != NULL)
    {
        while (currRes->next != NULL)
        {
            currRes = currRes->next;
        }

        currRes->next = res;
        res->prev = currRes;
        res->next = NULL;
    }
    else
    {
        resManager->resLists[resType] = res;
        res->next = NULL;
        res->prev = NULL;
    }

    return res;
}

/* Unlinks a resource from its type's list, frees its owned data (ownedData) and the resource itself. */
// FUN_003b5360
void resrcMngDestroyRes(ResrcManager* resManager, Resrc* res)
{
    Resrc* currRes;
    Resrc* prevRes;
    Resrc* nextRes;

    currRes = resManager->resLists[RESRC_GET_TYPE(res->resTypeId)];
    while (currRes != NULL)
    {
        if (res == currRes)
        {
            prevRes = currRes->prev;
            nextRes = currRes->next;
            if (prevRes == NULL)
            {
                resManager->resLists[RESRC_GET_TYPE(res->resTypeId)] = res->next;
            }
            if (nextRes != NULL)
            {
                nextRes->prev = prevRes;
            }
            if (prevRes != NULL)
            {
                prevRes->next = nextRes;
            }
            if (res->ownedData != NULL)
            {
                RwFree(res->ownedData);
                res->ownedData = NULL;
            }
            RwFree(res);
            return;
        }
        else
        {
            currRes = currRes->next;
        }
    }
}

// FUN_003b5430. Return the head of a list of a resource type
Resrc* resrcMngGetListHead(ResrcManager* resManager, u8 resType)
{
    if (resType >= RESRC_TYPE_MAX)
    {
        return NULL;
    }

    return resManager->resLists[resType];
}

// FUN_003b5460. Return the tail of a list of a resource type
Resrc* resrcMngGetListTail(ResrcManager* resManager, u8 resType)
{
    Resrc* currRes;
    
    if (resType >= RESRC_TYPE_MAX)
    {
        return NULL;
    }

    currRes = resManager->resLists[resType];
    if (currRes == NULL)
    {
        return currRes;
    }

    while (currRes->next != NULL)
    {
        currRes = currRes->next;
    }

    return currRes;
}

/* Returns the resource with the given type id from the manager's list of its type (NULL for type 0, an unknown type
 * or no match). */
// FUN_003b54c0. Return a resource by a resTypeId
Resrc* resrcMngGetRes(ResrcManager* resManager, u16 resTypeId)
{
    u8 type;
    Resrc* currRes;

    type = RESRC_GET_TYPE(resTypeId);
    if (type == 0)
    {
        return NULL;
    }

    if (type >= RESRC_TYPE_MAX)
    {
        return NULL;
    }

    for (currRes = resManager->resLists[type]; currRes != NULL; currRes = currRes->next)
    {
        if (currRes->resTypeId == resTypeId)
        {
            return currRes;
        }
    }

    return NULL;
}

// FUN_003b5550. Return the total number of resource in a list by a resType
u32 resrcMngGetTotalResInList(ResrcManager* resManager, u8 resType)
{
    u32 total;
    Resrc* currRes;

    total = 0;
    if (resType >= RESRC_TYPE_MAX)
    {
        return total;
    }

    for (currRes = resManager->resLists[resType]; currRes != NULL; currRes = currRes->next)
    {
        total++;
    }

    return total;
}


#include "Scene/mt_scene.h"
#include "Scene/mt_sceneFunc.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_shadow.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_field.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Yajima/y_misc_callees.h"
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern RwV4d gMtSceneEaseCurves[6];





/* Region 0x390000-0x3CFFFF recovered prototypes */
void MT_Scene_Load(s32 fldMajorId, s32 fldMinorId);
MtScene* MT_Scene_GetScene(void);
u16 MT_Scene_CreateResLightChar(u16 resId);
u16 MT_Scene_CreateResLightNpc(u16 resId);
u16 MT_Scene_CreateResModelFld(u16 resId, Model* mdl);
void FUN_003b55d0(u32 index,RwV4d *color);
u32 FUN_003b5620(int param_1,int param_2);
void MT_Scene_SetResScale(u64 param_1,RwV3d *param_2);
u32 MT_Scene_SetResPaused(Resrc* param_1,int param_2);
u32 MT_Scene_GetSegmentHeading(float *param_1,float *param_2,float *param_3,float *param_4);
u32 MT_Scene_GetSegmentHeadingAngle(float *param_1,float *param_2,float *param_3);

/* Region call-cast macros */













#undef FUN_003b55b0
// FUN_003B55B0
const RwV4d *FUN_003b55b0(s32 index) {
    return &gMtSceneEaseCurves[index];
}
#undef FUN_003b55d0
// FUN_003B55D0


void FUN_003b55d0(u32 index, RwV4d *color)
{
    if (index < 6)
    {
        gMtSceneEaseCurves[index] = *color;
    }
}
#undef FUN_003b5620
/* The retail small-data strings occupy eight bytes each at 007cd548..007cd55f. */
static char sFieldModelMajorFormat[8] = "%03d";
static char sFieldModelMinorFormat[8] = "_%03d";
static char sFieldModelSuffix[8] = ".rws";
// FUN_003B5620
u32 FUN_003b5620(s32 majorId, s32 minorId)
{
    char path[128];
    char idText[128];
    u32 result;

    strcpy(path, "field/model/f");
    sprintf(idText, sFieldModelMajorFormat, majorId);
    strcat(path, idText);
    sprintf(idText, sFieldModelMinorFormat, minorId);
    strcat(path, idText);
    strcat(path, sFieldModelSuffix);
    if (H_Cdvd_FileExists(path) == 0) {
        return 0;
    }
    /* Retail seeds success at 003b56c4, then gives the recognized ranges
     * the same success result at 003b5738. */
    result = 1;
    if ((majorId >= 20 && majorId < 29 && minorId == 0) ||
        (majorId >= 51 && majorId <= 58) ||
        (majorId >= 40 && majorId < 49 && minorId == 0) ||
        (majorId >= 71 && majorId < 79)) {
        result = 1;
    }
    return result;
}
#undef MT_Scene_SetFieldVariant
#undef MT_Scene_SetAltMinorId
#undef MT_Scene_GetResManager
#undef FUN_003b5da0
#undef MT_Scene_CreateResType08
#undef MT_Scene_CreateResType07
#undef MT_Scene_CreateResType06
#undef MT_Scene_CreateResType11
#undef MT_Scene_CreateResFld
#undef MT_Scene_CreateResFldHit
#undef MT_Scene_CreateResType21
#undef MT_Scene_CreateResType14
#undef MT_Scene_CreateResType15
 
 
 
#undef MT_Scene_CreateResType16
#undef MT_Scene_CreateResType17
#undef MT_Scene_CreateResType18
#undef MT_Scene_CreateResType19
#undef MT_Scene_CreateResType20
#undef MT_Scene_DestroyRes
/* Measured W389: opt_loop_invariants on, with/without nd 100/98, object 972/972 (window 976). */
#undef MT_Scene_ApplyResTransform
/* Measured W389: opt_lifetimes on, with/without nd 648/642, object 1104/1104 (window 1104). */
#undef MT_Scene_ApplyResTransform
#undef MT_Scene_SetResPlacement
#undef MT_Scene_SetResScale
#undef MT_Scene_BuildResMatrix
/* Measured W389: opt_dead_assignments off, with/without nd 942/940, object 1868/1868 (window 1872). */
#undef MT_Scene_SetResPaused
#undef MT_Scene_SetResPausedById
#undef MT_Scene_SkipAllResFrames
#undef MT_Scene_ApplyResTransform
#undef MT_Scene_CopyResPosition
#undef MT_Scene_GetSegmentHeading
/* Measured W389: opt_common_subs off + opt_lifetimes on, with/without nd 197/190, object 312/308 (window 336). */
#undef MT_Scene_GetSegmentHeading
#undef MT_Scene_GetSegmentHeadingAngle
#undef MT_Scene_BeginResMove
#undef MT_Scene_BeginResMoveById
#undef MT_Scene_BeginResTimedMoveById

#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "include_asm.h"
#include "Scene/mt_scene.h"
#include "Scene/mt_sceneFunc.h"
#include "Scene/resrcManager.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_shadow.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffect.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_field.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/mt_sceneTwinTypes.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_data.h"
#include "libm.h"
#include "Main/admini.h"
typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
#define CONCAT44_F32(hi,lo) ((((u64)(*(u32 *)&(hi))) << 32) | *(u32 *)&(lo))
extern RwV3d DAT_006a2dc8;

extern void func_001b3c90(void* param_1);
extern void func_001c80c0(void);
extern void FUN_003b7090(u16 resTypeId);
extern void func_004c43b0(void);

extern void func_004cb590(RwFrame* frame);

MtScene gMtSceneData;          // 0095afc0
MtScene* gMtScene = &gMtSceneData; // 007cd540
extern Resrc* resrcMngCreateRes(ResrcManager* resManager, u16 resTypeId);
extern u32 FUN_003b50d0(u32 resManager, u16 resTypeId);
extern u32 FUN_00530da0(f32 value);
extern f32 FUN_005318a0(u32 value);



/* Region 0x390000-0x3CFFFF recovered prototypes */
extern f32 gMtSceneRadToDeg;
extern f32 gFldShadowFarScale;
void MT_Scene_Load(s32 fldMajorId, s32 fldMinorId);
MtScene* MT_Scene_GetScene(void);
u16 MT_Scene_CreateResLightChar(u16 resId);
u16 MT_Scene_CreateResLightNpc(u16 resId);
u16 MT_Scene_CreateResModelFld(u16 resId, Model* mdl);
void FUN_003b7090(u16 resTypeId);
u32 MT_Scene_SetResEnabled(Resrc* param_1,int param_2);
u32 MT_Scene_GetSegmentHeading(float *param_1,float *param_2,float *param_3,float *param_4);

/* Region call-cast macros */

// FUN_003b5760
void MT_Scene_Load(s32 fldMajorId, s32 fldMinorId)
{
    gMtScene->flags = 0;

    if (gMtScene->fldMajorId == fldMajorId && 
        gMtScene->fldMinorId == fldMinorId &&
       (fldMajorId < 20 || fldMajorId > 28))
    {
        printf("Scene data cashe hit!! major=%d minor=%d\n", fldMajorId, fldMinorId);
        gMtScene->flags |= MTSCENE_FLAG_CACHE;

        return;
    }

    MT_Scene_Destroy();

    K_Fldrc_RequestFldPac(fldMajorId, fldMinorId);
    K_Fldrc_001b0a20(fldMajorId, fldMinorId);

    gMtScene->fldFilterTask = K_Fldrc_CreateFilterTask(NULL);
    gMtScene->fldMajorId = fldMajorId;
    gMtScene->fldMinorId = fldMinorId;
    gMtScene->unk_14 = 0;
    gMtScene->unk_16 = gMtScene->fldMinorId;
    gMtScene->resManager = resrcMngCreate();

    MT_Scene_CreateResLightChar(0);
    K_Scene_InitCharLight();

    MT_Scene_CreateResLightNpc(0);
    K_Scene_InitNpcLight();

    printf("Scene data load...\n");
}
/* W389 floor: baseline nd15 obj308/320; s0/s1 parameter colouring inversion (retail s0=a0,s1=a1; ours reversed) propagates into branches. First-use probes `first=(u32)manager` and `second=resTypeId` hoisted/reused both measured nd15 obj308/320; reverted. */
// FUN_003B58C0
void FUN_003b58c0(s16 value)
{
    Resrc* res;
    s32 wait;

    if ((gMtScene->flags & 1) != 0) {
        if (gMtScene->unk_14 != value) {
            gMtScene->flags |= 2;
            gMtScene->unk_14 = value;
            wait = 0x1e;
            K_Field_Get()->rcLoadState = wait;
            return;
        }
        for (res = MT_Scene_GetResListHead(3); res != NULL; res = res->next) {
            res->flags |= 2;
        }
        return;
    }
    gMtScene->unk_14 = value;
}
// FUN_003B5980

void FUN_003b5980(short minorId)
{
    int timer;

    if ((gMtScene->flags & 1) != 0) {
        if (gMtScene->unk_16 == minorId) {
            return;
        }
        gMtScene->flags |= 4;
        gMtScene->unk_16 = minorId;
        if ((gMtScene->flags & 2) != 0) {
            return;
        }
        timer = 0x28;
        K_Field_Get()->rcLoadState = timer;
        return;
    }
    gMtScene->unk_16 = minorId;
}

// FUN_003b5a10
u32 MT_Scene_TryLoadFinish()
{
    if (gMtScene->resManager == NULL)
    {
        return true;
    }

    if (gMtScene->flags & MTSCENE_FLAG_CACHE && 
        !(gMtScene->flags & (MTSCENE_FLAG_UNK02 | MTSCENE_FLAG_UNK04)))
    {
        return true;
    }

    if (!K_Fldrc_Init())
    {
        return false;
    }
        
    if (gMtScene->sceneMngTask == NULL)
    {
        gMtScene->sceneMngTask = MT_SceneFunc_CreateTasks();
    }

    return true;
}

// FUN_003b5ab0
void MT_Scene_Destroy(void)
{
    s32 resType;
    Resrc* res;
    Resrc* nextRes;
    s32 i;
    ResrcManager* resManager;

    resManager = gMtScene->resManager;
    if (gMtScene->sceneMngTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(gMtScene->sceneMngTask);
        gMtScene->sceneMngTask = NULL;
    }

    if (gMtScene->fldFilterTask != NULL)
    {
        kwlnTaskPrintTrees();
        kwlnTaskDestroyWithHierarchy(gMtScene->fldFilterTask);
        gMtScene->fldFilterTask = NULL;
    }

    if (resManager != NULL)
    {
        for (resType = 0; resType < RESRC_TYPE_MAX; resType++)
        {
            for (res = resrcMngGetListHead(resManager, resType); res != NULL; res = nextRes)
            {
                nextRes = res->next;
                FUN_003b7090(res->resTypeId);
            }
        }

        resrcMngDestroy(resManager);
        gMtScene->resManager = NULL;
    }

    if (adminiGetNowSeqId() != 5)
    {
        if (gDungeonTpMdl != NULL && K_FldDungeon_GetCurrentFloor() == 0)
        {
            mdlDestroy(gDungeonTpMdl);
            gDungeonTpMdl = NULL;
        }

        for (i = 0; i < 9; i++)
        {
            if (gFldDungeonRcRes[i] != NULL)
            {
                func_001b3c90(gFldDungeonRcRes[i]);
                gFldDungeonRcRes[i] = NULL;
            }
        }
    }

    if (K_Field_Get()->dungeonModels[0] != NULL)
    {
        mdlDestroy(K_Field_Get()->dungeonModels[0]);
        K_Field_Get()->dungeonModels[0] = NULL;
    }

    if (K_Field_Get()->dungeonModels[1] != NULL)
    {
        mdlDestroy(K_Field_Get()->dungeonModels[1]);
        K_Field_Get()->dungeonModels[1] = NULL;
    }

    func_001b8600();
    func_001b8870();
    func_001b8ae0();
    func_001c80c0();
    gMtScene->fldMajorId = -1;
    gMtScene->fldMinorId = -1;
    gMtScene->unk_14 = 0;
    gMtScene->unk_16 = 0;
    gMtScene->shouldSortChars = false;

    func_004c43b0();
}
// FUN_003b5cf0
MtScene* MT_Scene_GetScene(void)
{
    return gMtScene;
}
// FUN_003B5D00
ResrcManager* MT_Scene_GetResManager(void)
{
    return gMtScene->resManager;
}

// FUN_003b5d10
Resrc* MT_Scene_GetRes(u16 resTypeId)
{
    if (gMtScene->resManager == NULL)
    {
        return NULL;
    }

    return resrcMngGetRes(gMtScene->resManager, resTypeId);
}

// FUN_003b5d50
Resrc* MT_Scene_GetResListHead(u32 resType)
{
    if (gMtScene->resManager == NULL)
    {
        return NULL;
    }

    return resrcMngGetListHead(gMtScene->resManager, resType);
}
// FUN_003B5DA0
Resrc* MT_Scene_GetResTail(u32 resType)
{
    ResrcManager* resManager = gMtScene->resManager;

    if (resManager == NULL)
    {
        return NULL;
    }
    return resrcMngGetListTail(resManager, resType);
}
// FUN_003b5df0
u32 MT_Scene_GetTotalResInList(u32 resType)
{
    s32 i;
    s32 total;
    ResrcManager* resManager;
    u32 type;
    type = resType;
    total = 0;
    resManager = gMtScene->resManager;
    if (resManager == NULL)
    {
        return 0;
    }
    // ??? wtf is the point of this loop
    for (i = 0; i < RESRC_TYPE_MAX; i++)
    {
        if (i == type)
        {
            total += resrcMngGetTotalResInList(resManager, i);
        }
    }
    return total;
}
// FUN_003B5E90
u16 FUN_003b5e90(u16 resId)
{
    u16 resTypeId;
    Resrc* res;
    u32 typeId;
    resTypeId = ((resId & 0xffff) & 0x3ff) | 0x2000;
    if (gMtScene->resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }
    typeId = resTypeId & 0xffff;
    if (((s32)(typeId & RESRC_TYPE_MASK) >> 10) != 8)
    {
        printf("this resId not postion\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == 0)
    {
        return 0;
    }
    else if (res == 0)
    {
        K_Assert("mt_scene.c", 0x1d7);
    }
    return resTypeId;
}
// FUN_003B5F70
u16 FUN_003b5f70(u16 resId)
{
    u16 resTypeId;
    ResrcManager* resManager;
    Resrc* res;

    resTypeId = RESRC_MAKE_TYPEID(resId, 7);
    resManager = gMtScene->resManager;
    if (resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcType07*)res)->value100 = 35.0f;
    return resTypeId;
}
// FUN_003b6000
u16 MT_Scene_003b6000(u16 resId, Model* mdl)
{
    return MT_Scene_CreateResModelChar(resId, 0, mdl);
}
// FUN_003b6030
u16 MT_Scene_CreateResModelChar(u16 resId, u8 shadowParam, Model* mdl)
{
    ResrcManager* resManager;
    u16 resTypeId;
    ResrcModelChar* res;
    RwV3d translation = {0};
    resTypeId = RESRC_MAKE_TYPEID(resId, RESRC_TYPE_MODELCHAR);
    
    resManager = gMtScene->resManager;
    if (resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }

    if (mdl == NULL)
    {
        return 0;
    }

    res = (ResrcModelChar*)resrcMngCreateRes(resManager, resTypeId);
    if (res == NULL)
    {
        return 0;
    }

    res->mdl = mdl;
    mdlTranslate(res->mdl, &translation, rwCOMBINEREPLACE);
    RwMatrixUpdate(mdlGetMatrix(res->mdl));

    res->collisCtlTask = K_FldFrame_CreateCtlTask(NULL, resTypeId, 0, 60.0f);
    res->renderTexShadowTask = K_FldShadow_CreateRenderTexTask(res->collisCtlTask, resTypeId, shadowParam);

    return resTypeId;
}
// FUN_003B6180
u16 FUN_003b6180(u16 resId, Model* mdl)
{
    u16 resTypeId;
    Resrc* res;
    RwV3d origin = {0};

    resTypeId = (resId & RESRC_ID_MASK) | 0x800;
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    } else if (mdl == NULL) {
        return 0;
    } else {
        res = (Resrc*)FUN_003b50d0((u32)gMtScene->resManager, resTypeId);
        if (res == NULL) {
            return 0;
        } else {
            ((ResrcModelUnk*)res)->mdl = mdl;
            mdlTranslate(mdl, &origin, 0);
        }
    }
    return resTypeId;
}
// FUN_003b6270
u16 MT_Scene_CreateResModelNpc(u16 resId, u8 shadowParam, Model* mdl)
{
    ResrcManager* resManager;
    u16 resTypeId;
    ResrcModelNpc* res;
    RwV3d translation = {0};

    resTypeId = RESRC_MAKE_TYPEID(resId, RESRC_TYPE_MODELNPC);
    
    resManager = gMtScene->resManager;
    if (resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }

    if (mdl == NULL)
    {
        return 0;
    }

    res = (ResrcModelNpc*)resrcMngCreateRes(resManager, resTypeId);
    if (res == NULL)
    {
        return 0;
    }

    res->mdl = mdl;
    mdlTranslate(res->mdl, &translation, rwCOMBINEREPLACE);
    RwMatrixUpdate(mdlGetMatrix(res->mdl));

    res->collisCtlTask = K_FldFrame_CreateCtlTask(NULL, resTypeId, 0, 60.0f);
    res->renderTexShadowTask = K_FldShadow_CreateRenderTexTask(res->collisCtlTask, resTypeId, shadowParam);

    return resTypeId;
}
// FUN_003b63c0
u16 MT_Scene_CreateResLightChar(u16 resId)
{
    ResrcManager* resManager;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID(resId, RESRC_TYPE_LIGHTCHAR);

    resManager = gMtScene->resManager;
    if (resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }

    if (resrcMngCreateRes(resManager, resTypeId) == NULL)
    {
        return 0;
    }

    return resTypeId;
}

// FUN_003b6440
u16 MT_Scene_CreateResLightNpc(u16 resId)
{
    ResrcManager* resManager;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID(resId, RESRC_TYPE_LIGHTNPC);

    resManager = gMtScene->resManager;
    if (resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }

    if (resrcMngCreateRes(resManager, resTypeId) == NULL)
    {
        return 0;
    }

    return resTypeId;
}
extern const char D_006A2C00_abs[];

// FUN_003B64C0
u16 FUN_003b64c0(u32 resId, u32 effectSrc, u8 mode)
{
    u16 resTypeId;
    ResrcEffect* res;
    RwV3d offset;

    resTypeId = RESRC_MAKE_TYPEID((u16)resId, 6);
    if (gMtScene->resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }
    else if (effectSrc == 0)
    {
        printf(D_006A2C00_abs);
        return 0;
    }
    else
    {
        res = (ResrcEffect*)resrcMngCreateRes(gMtScene->resManager, resTypeId);
        if (res == NULL)
        {
            return 0;
        }
        else
        {
            res->handle = FUN_0034fcd0((const void *)effectSrc);
            res->mode = mode;
            offset.x = 100.0f;
            offset.y = 0.0f;
            offset.z = 0.0f;
            mdlEffectSetChildPositionVec(res->handle, &offset.x);
            FUN_0034ff70(res->handle, 1.5f);
        }
    }

    return resTypeId;
}
// FUN_003b65d0
u16 MT_Scene_CreateResModelFld(u16 resId, Model* mdl)
{
    ResrcManager* resManager;
    u16 resTypeId;
    ResrcModelFld* res;
    RwV3d unused = {0};

    resTypeId = RESRC_MAKE_TYPEID(resId, RESRC_TYPE_MODELFLD);

    resManager = gMtScene->resManager;
    if (resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }

    if (mdl == NULL)
    {
        return 0;
    }

    res = (ResrcModelFld*)resrcMngCreateRes(resManager, resTypeId);
    if (res == NULL)
    {
        return 0;
    }

    res->mdl = mdl;
    res->base.flags |= (1 << 3); // 0x08

    return resTypeId;
}
// FUN_003B66B0
u16 FUN_003b66b0(u16 resId, void* handle)
{
    u16 resTypeId;
    ResrcEffect* res;
    RwV3d unused = {0.0f, 0.0f, 0.0f}; // retail clears this 12-byte local (byte loop, frame 0x40)

    resTypeId = RESRC_MAKE_TYPEID(resId, 11);
    if (gMtScene->resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }
    else if (handle == 0)
    {
        return 0;
    }
    else
    {
        res = (ResrcEffect*)resrcMngCreateRes(gMtScene->resManager, resTypeId);
        if (res == NULL)
        {
            return 0;
        }
        else
        {
            res->handle = handle;
            res->base.flags |= 8;
        }
    }

    return resTypeId;
}
// FUN_003B6790
u16 FUN_003b6790(u16 resId, void* data)
{
    u16 resTypeId;
    ResrcFld* res;
    RwV3d unused = {0.0f, 0.0f, 0.0f}; // retail clears this 12-byte local (byte loop, frame 0x40)

    resTypeId = RESRC_MAKE_TYPEID(resId, 12);
    if (gMtScene->resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }
    else if (data == NULL)
    {
        return 0;
    }
    else
    {
        res = (ResrcFld*)resrcMngCreateRes(gMtScene->resManager, resTypeId);
        if (res == NULL)
        {
            return 0;
        }
        else
        {
            res->unk_160 = data;
            res->base.flags |= 8;
        }
    }

    return resTypeId;
}
// FUN_003B6870
u16 FUN_003b6870(u16 resId, RwV3d* center, f32 extentX, f32 extentY, f32 extentZ, RwRGBA color)
{
    u16 resTypeId;
    ResrcFldHit* res;

    resTypeId = RESRC_MAKE_TYPEID(resId, 13);
    if (gMtScene->resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }
    else
    {
        res = (ResrcFldHit*)resrcMngCreateRes(gMtScene->resManager, resTypeId);
        if (res == NULL)
        {
            return 0;
        }
        else
        {
            res->center = *center;
            res->extent[0] = extentX;
            res->extent[1] = extentY;
            res->extent[2] = extentZ;
            res->color = color;
            Vpad_BuildRotatedQuad(res->vertices, center, extentX, extentY, extentZ);
            res->base.flags |= 8;
        }
    }
    return resTypeId;
}
// FUN_003B69A0
u16 FUN_003b69a0(u16 resId, RwV3d* center, f32 extentX, f32 extentY, f32 extentZ, RwRGBA color)
{
    u16 resTypeId;
    ResrcFldHit* res;

    resTypeId = RESRC_MAKE_TYPEID(resId, 21);
    if (gMtScene->resManager == NULL)
    {
        printf("not found active resmanager\n");
        return 0;
    }
    else
    {
        res = (ResrcFldHit*)resrcMngCreateRes(gMtScene->resManager, resTypeId);
        if (res == NULL)
        {
            return 0;
        }
        else
        {
            res->center = *center;
            res->extent[0] = extentX;
            res->extent[1] = extentY;
            res->extent[2] = extentZ;
            res->color = color;
            Vpad_BuildRotatedQuad(res->vertices, center, extentX, extentY, extentZ);
            res->base.flags |= 8;
        }
    }
    return resTypeId;
}
// FUN_003B6AD0
u16 FUN_003b6ad0(u32 resId, RwV3d* vec, f32 value)
{
    Resrc* res;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID((u16)resId, 14);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcVecParam*)res)->vec100 = *vec;
    ((ResrcVecParam*)res)->value10c = value;
    res->flags |= 8;
    return resTypeId;
}
// FUN_003B6B90
u16 FUN_003b6b90(u16 resId, RwV3d* vec, f32 value)
{
    Resrc* res;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID(resId, 15);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcVecParam*)res)->vec100 = *vec;
    ((ResrcVecParam*)res)->value10c = value;
    res->flags |= 8;
    return resTypeId;
}
 
 
 
// FUN_003B6C50
u16 FUN_003b6c50(u16 resId, RwV3d* vec, f32 value)
{
    Resrc* res;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID(resId, 16);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcVecParam*)res)->vec100 = *vec;
    ((ResrcVecParam*)res)->value10c = value;
    res->flags |= 8;
    return resTypeId;
}
// FUN_003B6D10
u16 FUN_003b6d10(u16 resId, RwV3d* vec, f32 value)
{
    Resrc* res;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID(resId, 17);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcVecParam*)res)->vec100 = *vec;
    ((ResrcVecParam*)res)->value10c = value;
    res->flags |= 8;
    return resTypeId;
}
// FUN_003B6DD0
u16 FUN_003b6dd0(u32 resId, RwV3d* vec, f32 value)
{
    Resrc* res;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID((u16)resId, 18);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcVecParam*)res)->vec100 = *vec;
    ((ResrcVecParam*)res)->value10c = value;
    res->flags |= 8;
    return resTypeId;
}
// FUN_003B6E90
u16 FUN_003b6e90(u32 resId, RwV3d* vec, f32 value)
{
    Resrc* res;
    u16 resTypeId;

    resTypeId = RESRC_MAKE_TYPEID((u16)resId, 19);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    ((ResrcVecParam*)res)->vec100 = *vec;
    ((ResrcVecParam*)res)->value10c = value;
    res->flags |= 8;
    return resTypeId;
}
// FUN_003B6F50
u16 FUN_003b6f50(u32 resId, u32 state, f32 value, RwMatrix* matrix, RwV3d* vec, f32 value118, f32 value11c)
{
    u16 resTypeId;
    ResrcType20* res;
    RwMatrix* copy;

    resTypeId = RESRC_MAKE_TYPEID((u16)resId, 20);
    if (gMtScene->resManager == NULL) {
        printf("not found active resmanager\n");
        return 0;
    }
    res = (ResrcType20*)resrcMngCreateRes(gMtScene->resManager, resTypeId);
    if (res == NULL) {
        return 0;
    }
    res->state = state;
    res->value104 = value;
    copy = RwMatrixCreate();
    res->fieldMatrix = copy;
    *copy = *matrix;
    res->vec10c = *vec;
    res->value118 = value118;
    res->value11c = value11c;
    res->base.flags |= 8;
    return resTypeId;
}
/* Measured W389: opt_loop_invariants on, with/without nd 100/98, object 972/972 (window 976). */
#pragma push
#pragma opt_loop_invariants on
/* W420 negative: swapping the two loop-local declarations left nd 98, object 972/976 (window 976), rate 0.100823 unchanged. */
// FUN_003B7090
void FUN_003b7090(u16 resTypeId)
{
    s32 i;
    Model* npcMdl;
    void** effect;
    s32 j;
    ResrcManager* manager;
    Model* mdl;
    Resrc* res;

    manager = gMtScene->resManager;
    if (manager == NULL) {
        printf("not found active resmanager\n");
    }
    else {
        // Retail re-tests the manager: MT_Scene_GetRes is expanded in place here.
        if (manager == NULL) {
            res = NULL;
        }
        else {
            res = resrcMngGetRes(manager, resTypeId);
        }
        if (res != NULL) {
            switch (RESRC_GET_TYPE(res->resTypeId)) {
            case 0:
                break;
            case RESRC_TYPE_MODELCHAR: {
                ResrcModelChar* chr = (ResrcModelChar*)res;

                mdl = chr->mdl;
                kwlnTaskDestroyWithHierarchy(chr->collisCtlTask);
                chr->collisCtlTask = NULL;
                chr->renderTexShadowTask = NULL;
                chr->mdl = NULL;
                for (i = 0; i < 3; i++) {
                    effect = &chr->effects[i];
                    if (*effect != NULL) {
                        FUN_0034fcf0(*effect);
                        *effect = NULL;
                    }
                }
                if (chr->baseMdl != NULL) {
                    func_004cb590(mdlGetClumpFrame(chr->baseMdl));
                    mdlDestroy(chr->baseMdl);
                    chr->baseMdl = NULL;
                }
                printf("delete model data =0x%x\n", mdl);
                break;
            }
            case RESRC_TYPE_MODELUNK: {
                ResrcModelUnk* unk = (ResrcModelUnk*)res;

                mdl = unk->mdl;
                mdlDestroy(mdl);
                unk->mdl = NULL;
                printf("delete model data =0x%x\n", mdl);
                break;
            }
            case RESRC_TYPE_MODELNPC: {
                ResrcModelNpc* npc = (ResrcModelNpc*)res;

                npcMdl = npc->mdl;
                kwlnTaskDestroyWithHierarchy(npc->collisCtlTask);
                npc->collisCtlTask = NULL;
                npc->renderTexShadowTask = NULL;
                mdlDestroy(npcMdl);
                npc->mdl = NULL;
                for (j = 0; j < 3; j++) {
                    effect = &npc->effects[j];
                    if (*effect != NULL) {
                        FUN_0034fcf0(*effect);
                        *effect = NULL;
                    }
                }
                if (npc->heap200 != NULL) {
                    RwFree(npc->heap200);
                }
                if (npc->heap208 != NULL) {
                    RwFree(npc->heap208);
                }
                if (npc->baseMdl != NULL) {
                    mdlDestroy(npc->baseMdl);
                    npc->baseMdl = NULL;
                }
                printf("delete model data =0x%x\n", npcMdl);
                break;
            }
            case RESRC_TYPE_LIGHTCHAR:
            case RESRC_TYPE_LIGHTNPC:
                break;
            case RESRC_TYPE_06: {
                ResrcEffect* effect = (ResrcEffect*)res;

                if (effect->handle != 0) {
                    FUN_0034fcf0(effect->handle);
                    effect->handle = 0;
                    printf("delete eff res =0x%x\n", res);
                }
                break;
            }
            case RESRC_TYPE_07:
            case RESRC_TYPE_08:
            case RESRC_TYPE_09:
                break;
            case RESRC_TYPE_MODELFLD: {
                ResrcModelFld* fld = (ResrcModelFld*)res;

                mdl = fld->mdl;
                mdlDestroy(mdl);
                fld->mdl = NULL;
                if (fld->shadowMdl != NULL) {
                    mdlDestroy(fld->shadowMdl);
                    fld->shadowMdl = NULL;
                }
                printf("delete field model data =0x%x\n", mdl);
                break;
            }
            case RESRC_TYPE_11: {
                ResrcEffect* effect = (ResrcEffect*)res;

                if (effect->handle != 0) {
                    FUN_0034fcf0(effect->handle);
                    effect->handle = 0;
                    printf("delete field eff res =0x%x\n", res);
                }
                break;
            }
            case RESRC_TYPE_FLD: {
                ResrcFld* fld = (ResrcFld*)res;

                if (fld->unk_160 != NULL) {
                    func_001b3c90(fld->unk_160);
                    fld->unk_160 = NULL;
                    printf("delete field res =0x%x\n", res);
                }
                break;
            }
            case RESRC_TYPE_FLDHIT:
            case RESRC_TYPE_21:
                printf("delete field hit res =0x%x\n", res);
                break;
            case RESRC_TYPE_14:
            case RESRC_TYPE_15:
            case RESRC_TYPE_16:
                printf("delete field pos res =0x%x\n", res);
                break;
            case RESRC_TYPE_17:
            case RESRC_TYPE_18:
            case RESRC_TYPE_19:
                break;
            case RESRC_TYPE_20:
                RwMatrixDestroy(((ResrcType20*)res)->fieldMatrix);
                printf("delete field camera res =0x%x\n", res);
            }
            resrcMngDestroyRes(manager, res);
        }
    }
}
#pragma pop
#pragma opt_loop_invariants reset
extern const char DAT_006a2d60_str[];
extern const char DAT_006a2d80_str[];
typedef struct ResMatrixWords {
    u32 words[16];
} ResMatrixWords;
// FUN_003B7460
void FUN_003b7460(Resrc *res, RwV3d *position, RwV3d *rotation, RwV3d *scaleInput)
{
    RwV3d axisY = {0.0f, 1.0f, 0.0f};
    RwV3d axisX = {1.0f, 0.0f, 0.0f};
    RwV3d axisZ = {0.0f, 0.0f, 1.0f};
    RwV3d scale = {2.0f, 2.0f, 2.0f};
    u32 effectMatrix[16];
    u32 transformMatrix[16];
    u32 *sourceWords;
    u32 *outputWords;
    s32 remainingPairs;
    u32 first;
    u32 second;
    Model *model;
    ResrcEffect *effect;
    s32 resourceType;

    if (res != 0) {
        if (position != 0) {
            res->position = *position;
        }
        if (rotation != 0) {
            res->rotation = *rotation;
        }
        if (scaleInput != 0) {
            res->scale = *scaleInput;
        }
        scale = res->scale;
        resourceType = RESRC_GET_TYPE(res->resTypeId);
        switch (resourceType) {
        case 1:
            model = ((ResrcModelChar *)res)->mdl;
            if (model == NULL) {
                printf(DAT_006a2d60_str);
                return;
            }
            mdlRotate(model, &axisY, res->rotation.y, rwCOMBINEREPLACE);
            mdlRotate(model, &axisX, res->rotation.x, rwCOMBINEPRECONCAT);
            mdlRotate(model, &axisZ, res->rotation.z, rwCOMBINEPRECONCAT);
            mdlScale(model, &scale, rwCOMBINEPOSTCONCAT);
            mdlTranslate(model, &res->position, rwCOMBINEPOSTCONCAT);
            return;
        case 2:
            model = ((ResrcModelUnk *)res)->mdl;
            if (model == NULL) {
                printf(DAT_006a2d60_str);
                return;
            }
            mdlRotate(model, &axisY, res->rotation.y, rwCOMBINEREPLACE);
            mdlRotate(model, &axisX, res->rotation.x, rwCOMBINEPRECONCAT);
            mdlRotate(model, &axisZ, res->rotation.z, rwCOMBINEPRECONCAT);
            mdlScale(model, &scale, rwCOMBINEPOSTCONCAT);
            mdlTranslate(model, &res->position, rwCOMBINEPOSTCONCAT);
            return;
        case 3:
            model = ((ResrcModelNpc *)res)->mdl;
            if (model == NULL) {
                printf(DAT_006a2d60_str);
                return;
            }
            mdlRotate(model, &axisY, res->rotation.y, rwCOMBINEREPLACE);
            mdlRotate(model, &axisX, res->rotation.x, rwCOMBINEPRECONCAT);
            mdlRotate(model, &axisZ, res->rotation.z, rwCOMBINEPRECONCAT);
            mdlScale(model, &scale, rwCOMBINEPOSTCONCAT);
            mdlTranslate(model, &res->position, rwCOMBINEPOSTCONCAT);
            return;
        case 6:
            effect = (ResrcEffect *)res;
            if (effect->handle == 0) {
                printf(DAT_006a2d80_str);
                return;
            }
            MT_Scene_BuildResMatrix(transformMatrix, &res->position, &res->rotation);
            sourceWords = transformMatrix;
            outputWords = effectMatrix;
            remainingPairs = 8;
            do {
                first = sourceWords[0];
                second = sourceWords[1];
                sourceWords = sourceWords + 2;
                remainingPairs = remainingPairs - 1;
                outputWords[0] = first;
                outputWords[1] = second;
                outputWords = outputWords + 2;
            } while (remainingPairs > 0);
            mdlEffectSetMatrixPose(effect->handle, (const RwMatrix*)effectMatrix);
            return;
        case 10:
            model = ((ResrcModelFld *)res)->mdl;
            if (model == NULL) {
                printf(DAT_006a2d60_str);
                return;
            }
            mdlRotate(model, &axisY, res->rotation.y, rwCOMBINEREPLACE);
            mdlRotate(model, &axisX, res->rotation.x, rwCOMBINEPRECONCAT);
            mdlRotate(model, &axisZ, res->rotation.z, rwCOMBINEPRECONCAT);
            mdlScale(model, &scale, rwCOMBINEPOSTCONCAT);
            mdlTranslate(model, &res->position, rwCOMBINEPOSTCONCAT);
            return;
        }
    }
}
// FUN_003B78B0


void MT_Scene_SetResPlacement(u16 resId, RwV3d* position, RwV3d* rotation)
{
    Resrc* res;

    if (gMtScene->resManager == NULL)
    {
        res = NULL;
    }
    else
    {
        res = resrcMngGetRes(gMtScene->resManager, resId);
    }
    if (res != NULL)
    {
        FUN_003b7460(res, position, rotation, NULL);
    }
}

// FUN_003B7930


void MT_Scene_SetResAngles(u16 resId, RwV3d* scale)
{
    Resrc* res;

    if (gMtScene->resManager == NULL)
    {
        res = NULL;
    }
    else
    {
        res = resrcMngGetRes(gMtScene->resManager, resId);
    }
    if (res != NULL)
    {
        FUN_003b7460(res, NULL, NULL, scale);
    }
}

// FUN_003B79A0


void MT_Scene_BuildResMatrix(u32 *matrixOut, RwV3d *position, RwV3d *rotation)
{
    u32 lo;
    u32 hi;
    u32 *source;
    int pairs;
    u32 matrix[16];

    matrix[10] = 0x3f800000;
    matrix[5] = 0x3f800000;
    matrix[0] = 0x3f800000;
    matrix[4] = 0;
    matrix[2] = 0;
    matrix[1] = 0;
    matrix[9] = 0;
    matrix[8] = 0;
    matrix[6] = 0;
    matrix[14] = 0;
    matrix[13] = 0;
    matrix[12] = 0;
    matrix[3] = matrix[3] | 0x20003;

    RwMatrixRotate((RwMatrix*)matrix, &gMtSceneYAxis, rotation->y, rwCOMBINEPRECONCAT);
    RwMatrixRotate((RwMatrix*)matrix, &gMtSceneXAxis, rotation->x, rwCOMBINEPRECONCAT);
    RwMatrixRotate((RwMatrix*)matrix, &gMtSceneZAxis, rotation->z, rwCOMBINEPRECONCAT);
    RwMatrixTranslate((RwMatrix*)matrix, position, rwCOMBINEPOSTCONCAT);

    source = matrix;
    pairs = 8;
    do
    {
        lo = *source;
        hi = source[1];
        source = source + 2;
        pairs = pairs + -1;
        *matrixOut = lo;
        matrixOut[1] = hi;
        matrixOut = matrixOut + 2;
    } while (0 < pairs);

    return;
}
/* Measured W389: opt_dead_assignments off, with/without nd 942/940, object 1868/1868 (window 1872). W420 integer-first FUN_004c31b0 arguments plus angle declaration order angle2, angle1, angle3: nd 940/object 1868/1872 (rate 0.503212) -> nd 913/object 1868/1872 (rate 0.488758; retained). */
/* Euler angles (pitch, yaw, roll in degrees) and translation of a placement matrix. Each angle is found by building the
 * rotation that undoes the previous ones and measuring the angle between a unit vector and its reference axis (acosf, sign
 * from a component); the roll first, then the pitch, then the yaw. RwV3dNormalize is called on a copy of the vector it
 * writes (retail copies it into one shared temporary before every call). The 0.001f epsilon is gFldShadowFarScale's value.
 * measured: func_003b7ac0 fnalign edit instructions 154 -> 54 with the vector locals in reverse stack order (the first declared
 * sits highest), 54 -> 27 with the pos pointer and the pointer/float declaration order, 27 -> 0 with the dot products written
 * x, y, z. The locals' declaration order fixes the stack layout and the float registers. */
// FUN_003B7AC0
void func_003b7ac0(const RwMatrix* matrix, RwV3d* rotation, RwV3d* position)
{
    RwV3d axis;
    RwV3d heading;
    RwV3d cross;
    RwV3d normalized;
    RwV3d unitUp;
    RwV3d crossNormalized;
    RwV3d diffRoll;
    RwV3d diffPitch;
    RwV3d diffYaw;
    RwMatrix local;
    RwMatrix rotationRoll;
    RwMatrix inverse;
    RwMatrix rolled;
    RwMatrix rotationPitch;
    RwMatrix inversePitch;
    RwMatrix rolled2;
    RwMatrix final;
    f32 pitch;
    RwV3d* pos;
    f32 yaw;
    RwV3d* at;
    f32 roll;
    RwV3d* right;
    RwV3d* up;

    local = *matrix;
    pos = &local.pos;
    *position = *pos;
    pos->x = 0.0f;
    pos->y = 0.0f;
    pos->z = 0.0f;
    right = &local.right;
    up = &local.up;
    at = &local.at;

    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    normalized = axis;
    K_ASSERT(RwV3dNormalize(&axis, &normalized) != 0.0f, 0x5f5);
    cross.x = at->y * axis.z - at->z * axis.y;
    cross.y = at->z * axis.x - at->x * axis.z;
    cross.z = at->x * axis.y - at->y * axis.x;
    normalized = cross;
    K_ASSERT(RwV3dNormalize(&cross, &normalized) != 0.0f, 0x5f9);
    crossNormalized.x = cross.y * at->z - cross.z * at->y;
    crossNormalized.y = cross.z * at->x - cross.x * at->z;
    crossNormalized.z = cross.x * at->y - cross.y * at->x;
    normalized = crossNormalized;
    K_ASSERT(RwV3dNormalize(&crossNormalized, &normalized) != 0.0f, 0x5fd);
    unitUp = crossNormalized;
    diffRoll.x = up->x - unitUp.x;
    diffRoll.y = up->y - unitUp.y;
    diffRoll.z = up->z - unitUp.z;
    if (RwV3dLength(&diffRoll) <= gFldShadowFarScale) {
        roll = 0.0f;
    } else {
        roll = gMtSceneRadToDeg * acosf(up->x * unitUp.x + up->y * unitUp.y + up->z * unitUp.z);
    }
    if (right->y < 0.0f) {
        roll *= -1.0f;
    }
    RwMatrixSetIdentity(&rotationRoll);
    RwMatrixRotate(&rotationRoll, &gMtSceneZAxis, roll, rwCOMBINEPRECONCAT);
    RwMatrixInvert(&inverse, &rotationRoll);
    RwMatrixMultiply(&rolled, &inverse, &local);

    at = &rolled.at;
    axis.x = at->x;
    axis.y = 0.0f;
    axis.z = at->z;
    normalized = axis;
    K_ASSERT(RwV3dNormalize(&axis, &normalized) != 0.0f, 0x633);
    heading = *at;
    normalized = heading;
    K_ASSERT(RwV3dNormalize(&heading, &normalized) != 0.0f, 0x637);
    diffPitch.x = heading.x - axis.x;
    diffPitch.y = heading.y - axis.y;
    diffPitch.z = heading.z - axis.z;
    if (RwV3dLength(&diffPitch) <= gFldShadowFarScale) {
        pitch = 0.0f;
    } else {
        pitch = gMtSceneRadToDeg * acosf(heading.x * axis.x + heading.y * axis.y + heading.z * axis.z);
    }
    if (!(at->y <= 0.0f)) {
        pitch *= -1.0f;
    }
    RwMatrixSetIdentity(&rotationPitch);
    RwMatrixRotate(&rotationPitch, &gMtSceneZAxis, roll, rwCOMBINEPRECONCAT);
    RwMatrixInvert(&inversePitch, &rotationPitch);
    RwMatrixMultiply(&rolled2, &inversePitch, &local);
    RwMatrixSetIdentity(&rotationPitch);
    RwMatrixRotate(&rotationPitch, &gMtSceneXAxis, pitch, rwCOMBINEPRECONCAT);
    RwMatrixInvert(&inversePitch, &rotationPitch);
    RwMatrixMultiply(&final, &inversePitch, &rolled2);

    at = &final.at;
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    normalized = axis;
    K_ASSERT(RwV3dNormalize(&axis, &normalized) != 0.0f, 0x669);
    heading = *at;
    normalized = heading;
    K_ASSERT(RwV3dNormalize(&heading, &normalized) != 0.0f, 0x66d);
    diffYaw.x = heading.x - axis.x;
    diffYaw.y = heading.y - axis.y;
    diffYaw.z = heading.z - axis.z;
    if (RwV3dLength(&diffYaw) <= gFldShadowFarScale) {
        yaw = 0.0f;
    } else {
        yaw = gMtSceneRadToDeg * acosf(heading.x * axis.x + heading.y * axis.y + heading.z * axis.z);
    }
    if (heading.x < 0.0f) {
        yaw = 360.0f - yaw;
    }
    rotation->x = pitch;
    rotation->y = yaw;
    rotation->z = roll;
}
// FUN_003B8210
void* FUN_003b8210(KwlnTask* task)
{
    MtSceneEffectTimer* timer;

    timer = task->workData;
    if (--timer->framesLeft < 0) {
        FUN_0034fcf0(timer->effect);
        timer->effect = NULL;
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003B8270
void FUN_003b8270(KwlnTask* task)
{
    MtSceneEffectTimer* timer;

    timer = task->workData;
    if (timer->effect != NULL) {
        FUN_0034fcf0(timer->effect);
        timer->effect = NULL;
    }
    RwFree(timer);
}
// FUN_003B82C0
u32 MT_Scene_SetResEnabled(Resrc* res, int enabled)
{
    if (res == NULL)
    {
        return 0;
    }

    if (enabled == 1)
    {
        res->flags |= 8;
    }
    else
    {
        res->flags &= ~8;
    }

    return 1;
}
// FUN_003B8310
u32 MT_Scene_SetResEnabledById(u16 resTypeId, int enabled)
{
    Resrc* res;

    res = MT_Scene_GetRes(resTypeId);
    if (res == NULL)
    {
        return 0;
    }
    else if (res == NULL)
    {
        return 0;
    }
    else
    {
        if (enabled == 1)
        {
            res->flags |= 8;
        }
        else
        {
            res->flags &= ~8;
        }

        return 1;
    }
}
// FUN_003B83A0
s32 MT_Scene_IsResEnabled(Resrc* res)
{
    if (res == NULL)
    {
        return 0;
    }

    return (res->flags & 8) != 0;
}
// FUN_003B83D0
void FUN_003b83d0(u32 value)
{
    s32 i;
    Resrc* currRes;
    Resrc* res;

    for (i = 1; i < RESRC_TYPE_MAX; i++) {
        for (currRes = MT_Scene_GetResListHead(i); currRes != NULL; currRes = currRes->next) {
            res = MT_Scene_GetRes(currRes->resTypeId);
            if ((res != NULL) && (res != NULL)) {
                res->flags |= 0x20;
                res->skipFrames = value;
            }
        }
    }
}
// FUN_003B8470
u32 FUN_003b8470(u16 dstResId,u16 srcResId)
{
    Resrc* res1;
    Resrc* res2;
    RwV3d* dst;
    RwV3d* src;
    u32 result;

    res1 = MT_Scene_GetRes(dstResId);
    if (res1 == NULL)
    {
        result = 0;
    }
    else
    {
        res2 = MT_Scene_GetRes(srcResId);
        if (res2 == NULL)
        {
            result = 0;
        }
        else if (res1 == NULL)
        {
            result = 0;
        }
        else if (res2 == NULL)
        {
            result = 0;
        }
        else
        {
            dst = &res1->position;
            src = &res2->position;
            *dst = *src;
            FUN_003b7460(res1, dst, NULL, NULL);
            result = 1;
        }
    }

    return result;
}
/* measured: propagation off batches the global vector loads before their stores, as in retail. */
#pragma push
#pragma opt_propagation off
// FUN_003B8540
u32 MT_Scene_GetSegmentHeading(float *start, float *end, float *directionOut, float *headingOut)
{
    u32 angleBits;
    float length;
    RwV3d delta;
    RwV3d direction;
    RwV3d axis;

    axis = DAT_006a2dc8;
    delta.x = end[0] - start[0];
    delta.y = end[1] - start[1];
    delta.z = end[2] - start[2];
    length = RwV3dNormalize((RwV3d*)&direction, (const RwV3d*)&delta);
    if (length == 0.0f) {
        return 0;
    }
    direction.y = 0.0f;
    angleBits = FUN_00530da0(direction.x * axis.x +
                             direction.y * axis.y +
                             direction.z * axis.z);
    angleBits = FUN_0052e9a0(angleBits);
    length = 57.29579f * FUN_005318a0(angleBits);
    if (direction.x < 0.0f) {
        length = length * -1.0f;
    }
    *headingOut = length;
    *(RwV3d *)directionOut = delta;
    return 1;
}
#pragma pop
// FUN_003B8690
u32 MT_Scene_GetSegmentHeadingAngle(f32* start, f32* end, f32* headingOutput)
{
    f32 direction[4];

    return MT_Scene_GetSegmentHeading(start, end, direction, headingOutput);
}
// FUN_003B86C0
// Retail's caller materializes a0/a1 before f12, so the source parameter order is resource, target, speed.
u8 FUN_003b86c0(Resrc* res, RwV3d* target, f32 speed)
{
    if (res == NULL) {
        return 0;
    }
    res->flags |= 1;
    res->flags &= ~0x40;
    res->moveFrom = res->position;
    res->moveTo = *target;
    res->moveSpeed = speed;
    res->moveMode = 0;
    return 1;
}
// FUN_003B8730
u32 FUN_003b8730(u16 resId, RwV3d* target, f32 speed)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res == NULL)
    {
        result = 0;
    }
    else if (res == NULL) // retail tests res twice (inlined guard)
    {
        result = 0;
    }
    else
    {
        res->flags |= 1;
        res->flags &= ~0x40;
        res->moveFrom = res->position;
        res->moveTo = *target;
        res->moveSpeed = speed;
        res->moveMode = 0;
        result = 1;
    }

    return result;
}
// FUN_003B87F0
u32 FUN_003b87f0(u16 resId, RwV3d* target, u32 duration, s8 flag)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res == NULL)
    {
        return 0;
    }
    if (res == NULL) // retail tests res twice (inlined guard)
    {
        result = 0;
    }
    else
    {
        res->flags |= 1;
        res->flags &= ~0x40;
        res->moveFrom = res->position;
        res->moveTo = *target;
        res->moveParam.duration = duration;
        res->moveMode = 1;
        res->moveFlag = flag;
        res->moveElapsed.frames = 0;
        result = 1;
    }

    return result;
}

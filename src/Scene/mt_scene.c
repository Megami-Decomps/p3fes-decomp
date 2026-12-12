#include "Kosaka/k_assert.h"
#include "h_cdvd.h"
#include "libc.h"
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
#include "rw/std/math.h"
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
#define CONCAT44_F32(hi,lo) ((((u64)(*(u32 *)&(hi))) << 32) | *(u32 *)&(lo))
extern RwV3d sSegmentHeadingReference;

extern void K_FldEvent_ReleaseTableData(void);
extern void MT_Scene_DestroyRes(u16 resTypeId);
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
void MT_Scene_DestroyRes(u16 resTypeId);
u32 MT_Scene_SetResPaused(Resrc* res,int enabled);
u32 MT_Scene_GetSegmentHeading(float *start,float *end,float *directionOut,float *headingOut);

/* Region call-cast macros */

extern RwV4d gMtSceneEaseCurves[6];
// FUN_003B55B0
const RwV4d *MT_Scene_GetEaseCurve(s32 index) {
    return &gMtSceneEaseCurves[index];
}
// FUN_003B55D0


void MT_Scene_SetEaseCurve(u32 index, RwV4d *color)
{
    if (index < 6)
    {
        gMtSceneEaseCurves[index] = *color;
    }
}
/* The retail small-data strings occupy eight bytes each at 007cd548..007cd55f. */
static char sFieldModelMajorFormat[8] = "%03d";
static char sFieldModelMinorFormat[8] = "_%03d";
static char sFieldModelSuffix[8] = ".rws";
// FUN_003B5620
u32 MT_Scene_HasFieldModelFile(s32 majorId, s32 minorId)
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

/* Starts loading the scene of a field: clears the scene flags and, when the same field (not a Journey block, majors 20 to 28) is already loaded,
 * only sets MTSCENE_FLAG_CACHE ("Scene data cashe hit"); otherwise destroys the old scene, requests the field pack and its resources, creates the
 * filter task and a new resource manager with the character and NPC light resources. */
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
    K_Fldrc_QueueFieldResources(fldMajorId, fldMinorId);

    gMtScene->fldFilterTask = K_Fldrc_CreateFilterTask(NULL);
    gMtScene->fldMajorId = fldMajorId;
    gMtScene->fldMinorId = fldMinorId;
    gMtScene->fieldVariant = 0;
    gMtScene->altMinorId = gMtScene->fldMinorId;
    gMtScene->resManager = resrcMngCreate();

    MT_Scene_CreateResLightChar(0);
    K_Scene_InitCharLight();

    MT_Scene_CreateResLightNpc(0);
    K_Scene_InitNpcLight();

    printf("Scene data load...\n");
}
/* W389 floor: baseline nd15 obj308/320; s0/s1 parameter colouring inversion (retail s0=a0,s1=a1; ours reversed) propagates into branches. First-use probes `first=(u32)manager` and `second=resTypeId` hoisted/reused both measured nd15 obj308/320; reverted. */
// FUN_003B58C0
void MT_Scene_SetFieldVariant(s16 variant)
{
    Resrc* res;
    s32 wait;

    if ((gMtScene->flags & MTSCENE_FLAG_CACHE) != 0) {
        if (gMtScene->fieldVariant != variant) {
            gMtScene->flags |= MTSCENE_FLAG_FIELD_VARIANT_CHANGED;
            gMtScene->fieldVariant = variant;
            wait = 0x1e;
            K_Field_Get()->rcLoadState = wait;
            return;
        }
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); res != NULL; res = res->next) {
            res->flags |= RESRC_FLAG_VISIBLE;
        }
        return;
    }
    gMtScene->fieldVariant = variant;
}
// FUN_003B5980

void MT_Scene_SetAltMinorId(short altMinorId)
{
    int timer;

    if ((gMtScene->flags & MTSCENE_FLAG_CACHE) != 0) {
        if (gMtScene->altMinorId == altMinorId) {
            return;
        }
        gMtScene->flags |= MTSCENE_FLAG_ALT_MINOR_CHANGED;
        gMtScene->altMinorId = altMinorId;
        if ((gMtScene->flags & MTSCENE_FLAG_FIELD_VARIANT_CHANGED) != 0) {
            return;
        }
        timer = 0x28;
        K_Field_Get()->rcLoadState = timer;
        return;
    }
    gMtScene->altMinorId = altMinorId;
}

/* Returns true once the scene's resources are ready: runs K_Fldrc_Init (the field resource load) and creates the
 * scene manager tasks the first time. */
// FUN_003b5a10
u32 MT_Scene_TryLoadFinish()
{
    if (gMtScene->resManager == NULL)
    {
        return true;
    }

    if (gMtScene->flags & MTSCENE_FLAG_CACHE && 
        !(gMtScene->flags & (MTSCENE_FLAG_FIELD_VARIANT_CHANGED | MTSCENE_FLAG_ALT_MINOR_CHANGED)))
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

/* Destroys the scene manager and filter tasks and every resource (MT_Scene_DestroyRes), frees the dungeon's resource
 * sets and models, releases the pack / nm / ns data and the event table, and resets the scene's ids to -1. */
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
                MT_Scene_DestroyRes(res->resTypeId);
            }
        }

        resrcMngDestroy(resManager);
        gMtScene->resManager = NULL;
    }

    if (adminiGetNowSeqId() != ADMINI_SEQ_DUNGEON)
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
                FldRc_Destroy(gFldDungeonRcRes[i]);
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

    K_Data_ReleasePackData();
    K_Data_ReleaseNmScript();
    K_Data_ReleaseNsScript();
    K_FldEvent_ReleaseTableData();
    gMtScene->fldMajorId = -1;
    gMtScene->fldMinorId = -1;
    gMtScene->fieldVariant = 0;
    gMtScene->altMinorId = 0;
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
/* Creates a type-8 (position) scene resource. */
// FUN_003B5E90
u16 MT_Scene_CreateResType08(u16 resId)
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
u16 MT_Scene_CreateResType07(u16 resId)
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
    ((ResrcType07*)res)->fov = 35.0f;
    return resTypeId;
}
// Provisional name: 'Default': shadowParam 0 is one of the values callers pass (adult / 1 / 0 in k_unit.c); the wrapper is what the battle uses
// FUN_003b6000
u16 MT_Scene_CreateResModelCharDefault(u16 resId, Model* mdl)
{
    return MT_Scene_CreateResModelChar(resId, 0, mdl);
}
/* Creates a MODELCHAR resource for a model: places it at the origin, gives it a collision controller (radius 60) and
 * a render-texture shadow task; returns the type id (0 without a manager or model). */
// FUN_003b6030
u16 MT_Scene_CreateResModelChar(u16 resId, u16 shadowParam, Model* mdl)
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
u16 MT_Scene_CreateResModelUnk(u16 resId, Model* mdl)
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
/* Creates a MODELNPC resource for a model with its collision controller and shadow task; returns the type id. */
// FUN_003b6270
u16 MT_Scene_CreateResModelNpc(u16 resId, u16 shadowParam, Model* mdl)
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
extern const char sInvalidEffectDataMessage[];

/* Creates an effect (type 6) resource from an effect source: instantiates it (mdlEffectCreateFromResource), sets its mode, a child
 * position of (100, 0, 0) and a 1.5 factor (mdlEffectSetUniformScale); logs and returns 0 without a source. */
// FUN_003B64C0
u16 MT_Scene_CreateResType06(u32 resId, const void* effectSrc, u8 mode)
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
    else if (effectSrc == NULL)
    {
        printf(sInvalidEffectDataMessage);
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
            res->handle = mdlEffectCreateFromResource(effectSrc);
            res->mode = mode;
            offset.x = 100.0f;
            offset.y = 0.0f;
            offset.z = 0.0f;
            mdlEffectSetChildPositionVec(res->handle, &offset.x);
            mdlEffectSetUniformScale(res->handle, 1.5f);
        }
    }

    return resTypeId;
}
/* Creates a MODELFLD resource for a field model (flag 8 set, no collision or shadow task) and returns its type id; 0
 * without a manager or model. */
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
/* Creates a field effect (type 11) resource that wraps an existing effect handle; returns 0 without a handle or
 * manager. */
// FUN_003B66B0
u16 MT_Scene_CreateResType11(u16 resId, void* handle)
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
            res->base.flags |= RESRC_FLAG_DIRTY;
        }
    }

    return resTypeId;
}
/* Creates the FLD resource that owns the field's resource data (type 12); returns the type id. */
// FUN_003B6790
u16 MT_Scene_CreateResFld(u16 resId, FldrcRes* data)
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
            res->fieldData = data;
            res->base.flags |= RESRC_FLAG_DIRTY;
        }
    }

    return resTypeId;
}
/* Creates a field hit (type 13) resource: centre, three extents and colour, with its quad built by
 * K_BuildRotatedXzQuad. */
// FUN_003B6870
u16 MT_Scene_CreateResFldHit(u16 resId, RwV3d* center, f32 extentX, f32 extentY, f32 extentZ, RwRGBA color)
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
            K_BuildRotatedXzQuad(res->vertices, center, extentX, extentY, extentZ);
            res->base.flags |= RESRC_FLAG_DIRTY;
        }
    }
    return resTypeId;
}
/* Creates a type-21 hit resource (centre, extents, colour) like MT_Scene_CreateResFldHit; used for the extended light
 * records of HBN files. */
// FUN_003B69A0
u16 MT_Scene_CreateResType21(u16 resId, RwV3d* center, f32 extentX, f32 extentY, f32 extentZ, RwRGBA color)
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
            K_BuildRotatedXzQuad(res->vertices, center, extentX, extentY, extentZ);
            res->base.flags |= RESRC_FLAG_DIRTY;
        }
    }
    return resTypeId;
}
// FUN_003B6AD0
u16 MT_Scene_CreateResType14(u32 resId, RwV3d* vec, f32 value)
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
    res->flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
// FUN_003B6B90
u16 MT_Scene_CreateResType15(u16 resId, RwV3d* vec, f32 value)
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
    res->flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
 
 
 
// FUN_003B6C50
u16 MT_Scene_CreateResType16(u16 resId, RwV3d* vec, f32 value)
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
    res->flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
// FUN_003B6D10
u16 MT_Scene_CreateResType17(u16 resId, RwV3d* vec, f32 value)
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
    res->flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
// FUN_003B6DD0
u16 MT_Scene_CreateResType18(u32 resId, RwV3d* vec, f32 value)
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
    res->flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
// FUN_003B6E90
u16 MT_Scene_CreateResType19(u32 resId, RwV3d* vec, f32 value)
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
    res->flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
/* Creates a type-20 resource with the given id: stores the state, a scalar, a copy of the field matrix, a vector and two further values, and sets
 * flag 8; returns the resource's type id, or 0 without a resource manager. */
// FUN_003B6F50
u16 MT_Scene_CreateResType20(u32 resId, u32 state, f32 value, RwMatrix* matrix, RwV3d* vec, f32 value118, f32 value11c)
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
    res->base.flags |= RESRC_FLAG_DIRTY;
    return resTypeId;
}
/* Measured W389: opt_loop_invariants on, with/without nd 100/98, object 972/972 (window 976). */
#pragma push
#pragma opt_loop_invariants on
/* W420 negative: swapping the two loop-local declarations left nd 98, object 972/976 (window 976), rate 0.100823 unchanged. */
// FUN_003B7090
void MT_Scene_DestroyRes(u16 resTypeId)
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
                        mdlEffectDestroy(*effect);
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
                        mdlEffectDestroy(*effect);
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
                    mdlEffectDestroy(effect->handle);
                    effect->handle = 0;
                    printf("delete eff res =0x%x\n", res);
                }
                break;
            }
            case RESRC_TYPE_CAMERA:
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
                    mdlEffectDestroy(effect->handle);
                    effect->handle = 0;
                    printf("delete field eff res =0x%x\n", res);
                }
                break;
            }
            case RESRC_TYPE_FLD: {
                ResrcFld* fld = (ResrcFld*)res;

                if (fld->fieldData != NULL) {
                    FldRc_Destroy(fld->fieldData);
                    fld->fieldData = NULL;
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
extern const char sMdlHandleNotFoundMessage[];
extern const char sEffectHandleNotFoundMessage[];
/* Stores and applies a resource's position, rotation and scale to its model. */
// FUN_003B7460
void MT_Scene_ApplyResTransform(Resrc *res, RwV3d *position, RwV3d *rotation, RwV3d *scaleIn)
{
    RwV3d axisY = {0.0f, 1.0f, 0.0f};
    RwV3d axisX = {1.0f, 0.0f, 0.0f};
    RwV3d axisZ = {0.0f, 0.0f, 1.0f};
    RwV3d scale = {2.0f, 2.0f, 2.0f};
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
        if (scaleIn != 0) {
            res->scale = *scaleIn;
        }
        scale = res->scale;
        resourceType = RESRC_GET_TYPE(res->resTypeId);
        switch (resourceType) {
        case RESRC_TYPE_MODELCHAR:
            model = ((ResrcModelChar *)res)->mdl;
            if (model == NULL) {
                printf(sMdlHandleNotFoundMessage);
                return;
            }
            mdlRotate(model, &axisY, res->rotation.y, rwCOMBINEREPLACE);
            mdlRotate(model, &axisX, res->rotation.x, rwCOMBINEPRECONCAT);
            mdlRotate(model, &axisZ, res->rotation.z, rwCOMBINEPRECONCAT);
            mdlScale(model, &scale, rwCOMBINEPOSTCONCAT);
            mdlTranslate(model, &res->position, rwCOMBINEPOSTCONCAT);
            return;
        case RESRC_TYPE_MODELUNK:
            model = ((ResrcModelUnk *)res)->mdl;
            if (model == NULL) {
                printf(sMdlHandleNotFoundMessage);
                return;
            }
            mdlRotate(model, &axisY, res->rotation.y, rwCOMBINEREPLACE);
            mdlRotate(model, &axisX, res->rotation.x, rwCOMBINEPRECONCAT);
            mdlRotate(model, &axisZ, res->rotation.z, rwCOMBINEPRECONCAT);
            mdlScale(model, &scale, rwCOMBINEPOSTCONCAT);
            mdlTranslate(model, &res->position, rwCOMBINEPOSTCONCAT);
            return;
        case RESRC_TYPE_MODELNPC:
            model = ((ResrcModelNpc *)res)->mdl;
            if (model == NULL) {
                printf(sMdlHandleNotFoundMessage);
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
                printf(sEffectHandleNotFoundMessage);
                return;
            }
            {
                RwMatrix matrix = MT_Scene_BuildResMatrix(&res->position, &res->rotation);
                mdlEffectSetMatrixPose(effect->handle, &matrix);
            }
            return;
        case RESRC_TYPE_MODELFLD:
            model = ((ResrcModelFld *)res)->mdl;
            if (model == NULL) {
                printf(sMdlHandleNotFoundMessage);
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
/* Store non-null position and rotation vectors (Euler angles in degrees), keeping the previous scale. Reapply the
 * pose to supported model and effect handles. A missing manager or resource is a no-op. */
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
        MT_Scene_ApplyResTransform(res, position, rotation, NULL);
    }
}

/* Store a non-null scale on the resource without changing its position or rotation. Supported models reapply the
 * transform even for a null scale; the effect pose ignores scale. A missing manager or resource is a no-op. */
// FUN_003B7930
void MT_Scene_SetResScale(u16 resId, RwV3d* scale)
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
        MT_Scene_ApplyResTransform(res, NULL, NULL, scale);
    }
}

// FUN_003B79A0
RwMatrix MT_Scene_BuildResMatrix(RwV3d *position, RwV3d *rotation)
{
    RwMatrix matrix;

    RwMatrixSetIdentity(&matrix);
    RwMatrixRotate(&matrix, &gMtSceneYAxis, rotation->y, rwCOMBINEPRECONCAT);
    RwMatrixRotate(&matrix, &gMtSceneXAxis, rotation->x, rwCOMBINEPRECONCAT);
    RwMatrixRotate(&matrix, &gMtSceneZAxis, rotation->z, rwCOMBINEPRECONCAT);
    RwMatrixTranslate(&matrix, position, rwCOMBINEPOSTCONCAT);

    return matrix;
}
/* Measured W389: opt_dead_assignments off, with/without nd 942/940, object 1868/1868 (window 1872). W420 integer-first FUN_004c31b0 arguments plus angle declaration order angle2, angle1, angle3: nd 940/object 1868/1872 (rate 0.503212) -> nd 913/object 1868/1872 (rate 0.488758; retained). */
/* Euler angles (pitch, yaw, roll in degrees) and translation of a placement matrix. Each angle is found by building the
 * rotation that undoes the previous ones and measuring the angle between a unit vector and its reference axis (acosf, sign
 * from a component); the roll first, then the pitch, then the yaw. RwV3dNormalize is called on a copy of the vector it
 * writes (retail copies it into one shared temporary before every call). The 0.001f epsilon is gFldShadowFarScale's value.
 * measured: MT_Scene_MatrixToPlacement fnalign edit instructions 154 -> 54 with the vector locals in reverse stack order (the first declared
 * sits highest), 54 -> 27 with the pos pointer and the pointer/float declaration order, 27 -> 0 with the dot products written
 * x, y, z. The locals' declaration order fixes the stack layout and the float registers. */
// FUN_003B7AC0
void MT_Scene_MatrixToPlacement(const RwMatrix* matrix, RwV3d* rotation, RwV3d* position)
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
void* MT_Scene_UpdateIconEplDestroyDellTask(KwlnTask* task)
{
    MtSceneEffectTimer* timer;

    timer = task->workData;
    if (--timer->framesLeft < 0) {
        mdlEffectDestroy(timer->effect);
        timer->effect = NULL;
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003B8270
void MT_Scene_DestroyIconEplDestroyDellTask(KwlnTask* task)
{
    MtSceneEffectTimer* timer;

    timer = task->workData;
    if (timer->effect != NULL) {
        mdlEffectDestroy(timer->effect);
        timer->effect = NULL;
    }
    RwFree(timer);
}
// FUN_003B82C0
u32 MT_Scene_SetResPaused(Resrc* res, int enabled)
{
    if (res == NULL)
    {
        return 0;
    }

    if (enabled == 1)
    {
        res->flags |= RESRC_FLAG_DIRTY;
    }
    else
    {
        res->flags &= ~RESRC_FLAG_DIRTY;
    }

    return 1;
}
/* Sets (1) or clears flag 8 of the resource with the given type id; returns 0 when it does not exist. */
// FUN_003B8310
u32 MT_Scene_SetResPausedById(u16 resTypeId, int enabled)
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
            res->flags |= RESRC_FLAG_DIRTY;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_DIRTY;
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

    return (res->flags & RESRC_FLAG_DIRTY) != 0;
}
// FUN_003B83D0
void MT_Scene_SkipAllResFrames(u32 frames)
{
    s32 i;
    Resrc* currRes;
    Resrc* res;

    for (i = 1; i < RESRC_TYPE_MAX; i++) {
        for (currRes = MT_Scene_GetResListHead(i); currRes != NULL; currRes = currRes->next) {
            res = MT_Scene_GetRes(currRes->resTypeId);
            if ((res != NULL) && (res != NULL)) {
                res->flags |= RESRC_FLAG_SKIP;
                res->skipFrames = frames;
            }
        }
    }
}
/* Copies the position of resource `srcResId` to resource `dstResId` and applies the transform to the destination; returns 1, or 0 when either
 * resource does not exist. */
// FUN_003B8470
u32 MT_Scene_CopyResPosition(u16 dstResId,u16 srcResId)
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
            MT_Scene_ApplyResTransform(res1, dst, NULL, NULL);
            result = 1;
        }
    }

    return result;
}
/* measured: propagation off batches the global vector loads before their stores, as in retail. */
#pragma push
#pragma opt_propagation off
/* Computes the direction (end - start) and its heading angle in degrees about Y (from the X / Z components); returns
 * 0 for a zero-length segment. */
// FUN_003B8540
u32 MT_Scene_GetSegmentHeading(float *start, float *end, float *directionOut, float *headingOut)
{
    u32 angleBits;
    float length;
    RwV3d delta;
    RwV3d direction;
    RwV3d axis;

    axis = sSegmentHeadingReference;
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
u8 MT_Scene_BeginResMove(Resrc* res, RwV3d* target, f32 speed)
{
    if (res == NULL) {
        return 0;
    }
    res->flags |= RESRC_FLAG_MOVING;
    res->flags &= ~RESRC_FLAG_PATH_LOOP;
    res->moveFrom = res->position;
    res->moveTo = *target;
    res->moveSpeed = speed;
    res->moveMode = 0;
    return 1;
}
/* Starts a constant-speed move of the resource with id `resId` to a target. */
// FUN_003B8730
u32 MT_Scene_BeginResMoveById(u16 resId, RwV3d* target, f32 speed)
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
        res->flags |= RESRC_FLAG_MOVING;
        res->flags &= ~RESRC_FLAG_PATH_LOOP;
        res->moveFrom = res->position;
        res->moveTo = *target;
        res->moveSpeed = speed;
        res->moveMode = 0;
        result = 1;
    }

    return result;
}
/* Starts a timed move (with an easing mode) of a resource to a target. */
// FUN_003B87F0
u32 MT_Scene_BeginResTimedMoveById(u16 resId, RwV3d* target, u32 frames, s8 easeMode)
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
        res->flags |= RESRC_FLAG_MOVING;
        res->flags &= ~RESRC_FLAG_PATH_LOOP;
        res->moveFrom = res->position;
        res->moveTo = *target;
        res->moveParam.duration = frames;
        res->moveMode = 1;
        res->moveFlag = easeMode;
        res->moveElapsed.frames = 0;
        result = 1;
    }

    return result;
}

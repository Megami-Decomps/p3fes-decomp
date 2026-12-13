#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_data.h"
#include "rw/rwResourceStream.h"
#include "h_sfd_async.h"
#include "include_asm.h"
#include "Kosaka/Field/k_fldFilter.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_fldCamera.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffect.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#include "h_cdvd.h"
#include "rw/std/stdlib.h"
#include "temporary.h"
#include "h_pad.h"
#include "Kosaka/Field/k_fldrcTwinTypes.h"
#include "Kosaka/k_clump.h"
#include "rw/rpusrdat.h"
#include "rw/rwcore.h"
#include "rw/rpworld.h"
#include "Kernel/Kwln/kwln.h"
#include "Script/scrScriptProcess.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/Field/k_minorIds.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "g_flags.h"

typedef struct HSfdAsyncEntry HSfdAsyncEntry;

/* Retail field-resource callbacks use fixed-width aliases in the original EE build. */
typedef u8 undefined1;
typedef u16 undefined2;
typedef u64 undefined8;
// Material parameter block: the three surface-property floats at 0x0c (ambient, specular, diffuse as in RwSurfaceProperties, rpworldTypes.h), not an RGBA colour
typedef struct FldrcLightParam
{
    u8 pad_0000[0x0c];
    RwV3d surfaceProps; // 0x0c
} FldrcLightParam;
// 12 bytes. Task data of the field script loader task
typedef struct FldrcScriptLoadWork
{
    s32 state;        // 0x00
    HCdvd* request;   // 0x04
    KwlnTask* scrTask; // 0x08
} FldrcScriptLoadWork;

/* Unrecovered engine entry points are kept typed at the ABI boundary. */
typedef u32 (*KFldTaskUpdateFunc)(u32 task);
typedef void (*KFldTaskDestroyFunc)(u32 task);
extern u32 K_Misc_FindMaterialUserDataByName();
extern u32 FUN_001a64f0();
extern void K_FldFilter_SetAlpha(u32 alpha);
extern u32 FUN_0048da30();
extern u32 FUN_0048ee70();
extern u32 FUN_0048eed0();
extern f32 FUN_0048ef60();
extern void FUN_0048efa0(int userData, int index, u32 value);
extern void FUN_0048efc0(int userData, int index, f32 value);
extern u32 RpClumpForAllAtomics();
extern void FUN_004932c0();
extern u32 FUN_0049a290();
extern u32 FUN_0049a7c0();
static const RwV3d sFldrcUpAxis = { 0.0f, 1.0f, 0.0f }; // 00678f68

static HCdvd* sFldFpcCdvd; // 007ce160. "field/pack/f%03d_%03d.fpc"
static HCdvd* sFldPacCdvd; // 007ce15c. "field/pack/f%03d_%03d.pac"

extern char sFieldEnvFEnvPathFmt[];
extern char sEverydayScriptTaskName[];
extern char sFieldScriptEverydayBfPath[];
extern u32 K_FldCamera_ReadCmr(HCdvd* request, RwMatrix* matrix, f32* fov,
                         u32* type, RwV3d* posOffset, f32* xzDeadZone,
                         f32* yDeadZone);
u32 K_Fldrc_IsFpcLoaded(void);
FldrcRes* FldRc_CreateResourceFromPath(const char* path);
void* FldRc_CreateResource(s16 majorId, s16 minorId);
void FldRc_ScaleClumpMaterialColors(RpClump* clump, const void* scale);
void FldRc_ScaleWorldMaterialColors(u32 color, const void* scale);
void FldRc_ScaleClumpSurfaceProps(RpClump* clump, const void* scale);
void FldRc_ScaleWorldSurfaceProps(u32 value, const void* scale);



void FldRc_ScaleSurfaceProps(FldrcRes* resource, const f32* color);
void *FldRc_ScaleAtomicSurfaceProps(void *object, void *data);
/* Applies a field's .ENV record (FILE is its loaded bytes): the light parameters, the fog and clear colours, the camera planes, the field and model light
 * colours and matrices of the resource lists, according to the record version. */
static inline void fldrc_apply_field_config(FldrcFieldConfig* file)
{
    const FldrcFieldConfig* config;
    RwRGBAReal* colorDst;
    RwMatrix* matrixDst;
    ResrcLightNpc* listB;
    ResrcLightChar* listA;
    ResrcModelChar* modelList;
    ResrcModelNpc* npcList;
    FldrcRes* node;
    s32 i;
    s32 j;
    f32 f;

    config = file;
    listA = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    listB = (ResrcLightNpc*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTNPC);
    K_Scene_SetFilterIndex(config->field08[0]);
    K_Scene_SetFilterType(config->field08[1]);
    K_Scene_SetFilterDuration(config->field08[2]);
    K_Scene_SetFilterAlpha(config->field08[3]);
    if (config->field08[7] == 1)
    {
        gFogEnabled = 1;
    }
    else
    {
        gFogEnabled = 0;
    }
    gFogRed = config->field08[4];
    gFogGreen = config->field08[5];
    gFogBlue = config->field08[6];
    gFogAlpha = 0;
    gFldFogBaseRed = config->field08[4];
    gFldFogBaseGreen = config->field08[5];
    gFldFogBaseBlue = config->field08[6];
    gFldFogBaseAlpha = 0;
    kwlnSetClearColor(config->field08[4], config->field08[5], config->field08[6], 0);
    kwlnSetFieldBaseClearColor(config->field08[4], config->field08[5], config->field08[6], 0);
    RwCameraSetFarClipPlane(kwlnGetMainCamera(), config->nearPlane);
    f = config->fogPlane;
    ((RwCamera*)kwlnGetMainCamera())->fogPlane = f;
    kwlnGetMainCamera();

    if (config->version > 0x10003)
    {
        f = config->farPlane;
        if (!(f <= 1.0f))
        {
            RwCameraSetNearClipPlane(kwlnGetMainCamera(), f);
        }
        if (config->farPlane == 50.0f)
        {
            RwCameraSetNearClipPlane(kwlnGetMainCamera(), 100.0f);
        }
        if (config->tintFlag == 0xFF)
        {
            kwlnSetClearColor(config->tint[0], config->tint[1], config->tint[2], 0);
            kwlnSetFieldBaseClearColor(config->tint[0], config->tint[1], config->tint[2], 0);
        }
    }

    colorDst = (RwRGBAReal*)K_Scene_GetFldAmbLightColor();
    *colorDst = config->color1c;
    colorDst = K_Scene_GetFldDirLightColor();
    *colorDst = config->color2c;
    matrixDst = K_Scene_GetFldDirLightMat();
    *matrixDst = config->matrix40;

    if (listB != NULL)
    {
        listB->ambColor = config->ambient80;
        listB->dirColor = config->directional90;
        listB->dirMat = config->lightMatrixA0;
        listB->secondDirColor = config->secondDirColor;
        listB->secondDirMat = config->lightMatrix2F0;
    }

    if (config->version > 0x10000)
    {
        for (i = 0; i < K_Field_Get()->rcResCount; i++)
        {
            node = K_Field_Get()->rcRes[i];
            node->resourceSurfaceScale = config->resourceSurfaceScale;
            FldRc_ScaleSurfaceProps(K_Field_Get()->rcRes[i], &K_Field_Get()->rcRes[i]->resourceSurfaceScale.x);
        }
    }

    if (config->version > 0x10001 && listA != NULL)
    {
        listA->ambientColor = config->modelAmbient;
        listA->directionalColor = config->modelDirectional;
        listA->directionalMat = config->modelMatrix;
        listA->secondDirColor = config->modelSecondDirColor;
        listA->secondDirMat = config->modelMatrix2;
    }

    if (config->version > 0x10002)
    {
        modelList = (ResrcModelChar*)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
        npcList = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
        for (j = 0; j < K_Field_Get()->rcResCount; j++)
        {
            node = K_Field_Get()->rcRes[j];
            node->modelSurfaceScale = config->modelSurfaceScale;
        }
        while (modelList != NULL)
        {
            RpClump* clump = mdlGetClump(modelList->mdl);
            RpClumpForAllAtomics(clump, FldRc_ScaleAtomicSurfaceProps, &file->modelSurfaceScale);
            modelList = (ResrcModelChar*)modelList->base.next;
        }
        while (npcList != NULL)
        {
            RpClump* clump = mdlGetClump(npcList->mdl);
            RpClumpForAllAtomics(clump, FldRc_ScaleAtomicSurfaceProps, &file->modelSurfaceScale);
            npcList = (ResrcModelNpc*)npcList->base.next;
        }
    }
    if (config->version < 0x10004)
    {
        K_SceneDraw_DebugTextReturnNull(0, 0, 0x178, "CAUTION!! READ OLD VER ENV DATA");
    }
}
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void *FldRc_ScaleAtomicMaterialColors(void *object, void *data);
struct RpGeometry;
struct RpMaterial;


// FUN_001b0710
void K_Fldrc_RequestArchives()
{
    s16 major;
    s16 minor;

    if (K_Field_Get()->rootTask != NULL)
    {
        major = K_Field_GetMajorId(K_Field_Get()->rootTask);
        minor = K_Field_GetMinorId(K_Field_Get()->rootTask);
        K_Fldrc_RequestFldPac(major, minor);

        major = K_Field_GetMajorId(K_Field_Get()->rootTask);
        minor = K_Field_GetMinorId(K_Field_Get()->rootTask);
        K_Fldrc_RequestFldFpc(major, minor);
    }
}

// FUN_001b07d0
u32 K_Fldrc_ArePacksLoaded(void)
{
    u32 loaded;

    loaded = true;
    if (K_Field_Get()->rootTask != NULL)
    {
        if (!K_Fldrc_IsFldPacLoaded())
        {
            loaded = false;
        }
        if (!K_Fldrc_IsFpcLoaded())
        {
            loaded = false;
        }
    }
    return loaded;
}

// FUN_001b0840
void K_Fldrc_DestroyArchives(void)
{
    K_Fldrc_DestroyFldPac();
    K_Fldrc_DestroyFldFpc();
}

// FUN_001b0870
void K_Fldrc_RequestFldPac(s16 majorId, s16 minorId)
{
    char buffer[64];

    if (sFldPacCdvd == NULL)
    {
        sprintf(buffer, "field/pack/f%03d_%03d.pac", majorId, minorId);
        sFldPacCdvd = H_Cdvd_Request(buffer, HCDVD_FILEARCHIVE);
    }
}

// FUN_001b08d0
u32 K_Fldrc_IsFldPacLoaded(void)
{
    if (sFldPacCdvd == NULL)
    {
        return true;
    }

    return H_Cdvd_IsFileLoaded(sFldPacCdvd) != false;
}

// FUN_001b0910
HCdvd* K_Fldrc_GetFldPacCdvd(void)
{
    return sFldPacCdvd;
}

// FUN_001b0920
void K_Fldrc_DestroyFldPac(void)

{
    if (sFldPacCdvd != NULL)
    {
        H_Cdvd_Destroy(sFldPacCdvd);
        sFldPacCdvd = NULL;
    }
}

// FUN_001b0950
void K_Fldrc_RequestFldFpc(s16 majorId, s16 minorId)
{
    char buffer[64];

    if (sFldFpcCdvd == NULL)
    {
        sprintf(buffer, "field/pack/f%03d_%03d.fpc", majorId, minorId);
        sFldFpcCdvd = H_Cdvd_Request(buffer, HCDVD_FILEARCHIVE);
    }
}

// FUN_001b09b0
u32 K_Fldrc_IsFpcLoaded(void)
{
    if (sFldFpcCdvd == NULL)
    {
        return true;
    }
    return H_Cdvd_IsFileLoaded(sFldFpcCdvd) != false;
}

// FUN_001b09f0
void K_Fldrc_DestroyFldFpc()
{
    if (sFldFpcCdvd != NULL)
    {
        H_Cdvd_Destroy(sFldFpcCdvd);
        sFldFpcCdvd = NULL;
    }
}

static u32 sFldrcLoadedBytes; // 007ce164

/* Chooses what the field needs loaded for the pair (MAJORID, MINORID): an ordinary field requests its FPC and queues itself, the dungeon floors
 * (0x33-0x3A and 0x47-0x4E, which queue the map ids 0x1E lower, then the ten extra resources 0x12 and 8 down to 1) also request their map, and the
 * rest use the nine default resources. The ranges 0x15-0x1C, 0x29-0x30, 0x33-0x3A and 0x47-0x4E also load the two dungeon models. Every access
 * reads the field through a fresh K_Field_Get(), as retail does. */
// FUN_001b0a20
void K_Fldrc_QueueFieldResources(s16 majorId, s16 minorId)
{
    char buffer[64];
    char altBuffer[64];
    s16 base;
    u16 queueId;
    u32 i;

    K_Field_Get()->rcResCount = 0;
    K_Field_Get()->rcLoadState = 0;
    if ((majorId >= FLD_MAJOR_JOURNEY_BLOCK_FIRST && majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST && minorId == 0) ||
        (majorId >= FLD_MAJOR_ANSWER_BLOCK_FIRST && majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST && minorId == 0) ||
        (majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) ||
        (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST))
    {
        if ((majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) || (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST))
        {
            base = majorId - 0x1E;
            K_Field_Get()->flags38 |= FIELD_FLAG_QUEUE_FPC;
            K_Field_Get()->dungeonDataRequest = K_VPad_RequestMap(majorId, minorId);
            if (gDungeonTpMdl == NULL)
            {
                gDungeonTpMdl = mdlCreateFromPath(MODEL_TYPE_FLD, 0xFFFF, "field/grmd/fobj000.RMD", 0);
            }
        }
        else
        {
            base = majorId;
        }
        if (K_Field_Get()->flags38 & FIELD_FLAG_QUEUE_FPC)
        {
            if (sFldFpcCdvd == NULL)
            {
                sprintf(buffer, "field/pack/f%03d_%03d.fpc", majorId, minorId);
                sFldFpcCdvd = H_Cdvd_Request(buffer, HCDVD_FILEARCHIVE);
            }
            queueId = base;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 0x12;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 8;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 7;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 6;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 5;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 4;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 3;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 2;
            K_Field_Get()->rcQueueCount++;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = queueId;
            K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = 1;
            K_Field_Get()->rcQueueCount++;
        }
        else
        {
            for (i = 0; i < FIELD_RC_RES_MAX; i++)
            {
                K_Field_Get()->rcRes[i] = gFldDungeonRcRes[i];
            }
            K_Field_Get()->rcResCount = 9;
            K_Field_Get()->rcLoadState = 4;
        }
    }
    else
    {
        if (sFldFpcCdvd == NULL)
        {
            sprintf(altBuffer, "field/pack/f%03d_%03d.fpc", majorId, minorId);
            sFldFpcCdvd = H_Cdvd_Request(altBuffer, HCDVD_FILEARCHIVE);
        }
        K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId = majorId;
        K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId = minorId;
        K_Field_Get()->rcQueueCount++;
    }
    if ((majorId >= FLD_MAJOR_JOURNEY_BLOCK_FIRST && majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST) || (majorId >= FLD_MAJOR_ANSWER_BLOCK_FIRST && majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST) ||
        (majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) || (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST))
    {
        K_Field_Get()->dungeonModels[0] = mdlCreateFromPath(MODEL_TYPE_FLD, 0xFFFE, "field/grmd/fobj001.RMD", 0);
        K_Field_Get()->dungeonModels[1] = mdlCreateFromPath(MODEL_TYPE_FLD, 0xFFFD, "field/grmd/fobj002.RMD", 0);
    }
    sFldrcLoadedBytes = gRwAllocatedBytes;
}
/* Three consecutive requests, started together (state 4) and waited for in order (state 5). */
static HCdvd* sFldrcLoadRequests[3]; // 00867ef8
extern u32 K_Scene_IsBossFloor(void);
extern void MT_Scene_DestroyRes(u16 resTypeId);

/* The .MAP starts with a word before the cell grid read by the dungeon loader. */
typedef struct FldrcDungeonMap
{
    u32 header;
    FieldDungeonCell cells[16][16];
} FldrcDungeonMap;

/* The model records of the primary field resource are reached through a fresh K_Field_Get() at every use. */
static inline FldrcModelRec* fldrc_primary_model(u32 index)
{
    return &K_Field_Get()->rcRes[0]->models[index];
}

/* A field archive request counts as ready when none was made or its file is loaded. */
static inline u32 fldrc_archive_ready(HCdvd* request)
{
    if (request == NULL) {
        return true;
    }
    if (H_Cdvd_IsFileLoaded(request) != 0) {
        return true;
    }
    return false;
}

// FUN_001b10f0
#pragma push
/* measured: K_Fldrc_Init nd 60 -> 0 with both knobs; without opt_lifetimes nd 56, without opt_loop_invariants nd 8 (the model loops' element address). */
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
u32 K_Fldrc_Init(void)
{
    RwMatrix cameraMatrix;
    RwV3d angles;
    RwV3d cameraOffset;
    HbnHeader* dungeonHbn;
    f32 cameraFov;
    u32 cameraType;
    f32 xzDeadZone;
    f32 yDeadZone;

    switch (K_Field_Get()->rcLoadState)
    {
    case 0:
        if (!fldrc_archive_ready(sFldPacCdvd)) {
            return false;
        }
        if (!fldrc_archive_ready(sFldFpcCdvd)) {
            return false;
        }
        K_Field_Get()->rcQueueCount--;
        {
            s16 majorId = K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].majorId;
            s16 minorId = K_Field_Get()->rcQueue[K_Field_Get()->rcQueueCount].minorId;
            FldrcRes* resource = FldRc_CreateResource(majorId, minorId);
            K_Field_Get()->rcRes[K_Field_Get()->rcResCount] = resource;
        }
        K_Field_Get()->rcLoadState = 1;
        /* fall through */
    case 1:
        if (!FldRc_IsPayloadLoaded(K_Field_Get()->rcRes[K_Field_Get()->rcResCount])) {
            return false;
        }
        FldRc_QueuePackChunks(K_Field_Get()->rcRes[K_Field_Get()->rcResCount]);
        K_Field_Get()->rcLoadState = 2;
        /* fall through */
    case FLDRC_LOAD_POLL_PAYLOADS: {
        s32 i;
        if (!FldRc_PollPayloadReaders(K_Field_Get()->rcRes[K_Field_Get()->rcResCount])) {
            return false;
        }
        K_Field_Get()->rcResCount++;
        if (K_Field_Get()->rcQueueCount > 0) {
            K_Field_Get()->rcLoadState = 0;
            return false;
        }
        if (gMtScene->flags & MTSCENE_FLAG_USE_FIRST_RC_IDS) {
            gMtScene->fldMajorId = K_Field_Get()->rcRes[0]->majorId;
            gMtScene->fldMinorId = K_Field_Get()->rcRes[0]->minorId;
        }
        for (i = 0; i < K_Field_Get()->rcResCount; i++) {
            FldRc_CreateObjectModels(K_Field_Get()->rcRes[i]);
        }
        K_Field_Get()->rcLoadState = 3;
    }
        /* fall through */
    case FLDRC_LOAD_FINISH_MODELS: {
        s32 errors = 0;
        s32 i;
        for (i = 0; i < K_Field_Get()->rcResCount; i++) {
            if (!FldRc_FinishModelLoad(K_Field_Get()->rcRes[i])) {
                errors++;
            }
        }
        if (errors != 0) {
            return false;
        }
        if (sFldFpcCdvd != NULL) {
            H_Cdvd_Destroy(sFldFpcCdvd);
            sFldFpcCdvd = NULL;
        }
        K_Field_Get()->rcLoadState = 4;
    }
        /* fall through */
    case FLDRC_LOAD_REQUEST_PACK_AND_SCRIPTS:
        if (K_Field_Get()->dungeonModels[0] != NULL && !mdlStreamRead(K_Field_Get()->dungeonModels[0])) {
            return false;
        }
        if (K_Field_Get()->dungeonModels[1] != NULL && !mdlStreamRead(K_Field_Get()->dungeonModels[1])) {
            return false;
        }
        sFldrcLoadedBytes = gRwAllocatedBytes - sFldrcLoadedBytes;
        if (gMtScene->fldMajorId < FLD_MAJOR_BATTLE_FIELD_BASE) {
            sFldrcLoadedBytes += 0x32000;
        }
        sFldrcLoadRequests[0] = K_Data_RequestPackData();
        sFldrcLoadRequests[1] = K_Data_RequestNmScript();
        sFldrcLoadRequests[2] = K_Data_RequestNsScript();
        K_Field_Get()->rcLoadState = 5;
        /* fall through */
    case FLDRC_LOAD_INSTALL_SCRIPTS_REQUEST_FBN:
        if (!K_Data_InstallPackData(sFldrcLoadRequests[0])) {
            return false;
        }
        sFldrcLoadRequests[0] = NULL;
        if (!K_Data_InstallNmScript(sFldrcLoadRequests[1])) {
            return false;
        }
        sFldrcLoadRequests[1] = NULL;
        if (!K_Data_InstallNsScript(sFldrcLoadRequests[2])) {
            return false;
        }
        sFldrcLoadRequests[2] = NULL;
        if (K_Scene_IsBossFloor() == 1) {
            K_Field_Get()->rcRes[0]->fbnRequest =
                K_FldFBN_RequestFbn(gMtScene->fldMajorId, gMtScene->fldMinorId, gMtScene->fieldVariant);
        } else {
            s32 i;
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                K_Field_Get()->rcRes[i]->fbnRequest = K_FldFBN_RequestFbn(
                    K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId, gMtScene->fieldVariant);
            }
        }
        K_Field_Get()->rcLoadState = 6;
        /* fall through */
    case FLDRC_LOAD_START_NPC_MODELS: {
        s32 i;
        s32 errors = 0;
        if (K_Scene_IsBossFloor() == 1) {
            MtScene* scene = gMtScene;
            if (!K_FldFBN_StartNpcModels(K_Field_Get()->rcRes[0]->fbnRequest, &K_Field_Get()->rcRes[0]->fbnBuffer,
                              scene->fldMajorId, scene->fldMinorId, scene->fieldVariant)) {
                errors++;
            }
        } else {
            /* Each request and FBN buffer belongs to a resource, but starts which populate modelCount, models
             * and modelMeta replace the shared Field set. Placement uses that metadata against its own file.
             * Its cleanup path frees the two arrays and clears models and count. */
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                if (!K_FldFBN_StartNpcModels(K_Field_Get()->rcRes[i]->fbnRequest, &K_Field_Get()->rcRes[i]->fbnBuffer,
                                  K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId,
                                  gMtScene->fieldVariant)) {
                    errors++;
                }
            }
        }
        if (errors != 0) {
            return false;
        }
        K_Field_Get()->rcLoadState = 7;
    }
        /* fall through */
    case FLDRC_LOAD_PLACE_NPCS_REQUEST_HBN: {
        s32 i;
        s32 errors = 0;
        s32 majorId = gMtScene->fldMajorId;
        if (((majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) || (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST)) &&
            !mdlStreamRead(gDungeonTpMdl)) {
            errors++;
        }
        if (!K_VPad_IsRequestLoaded(K_Field_Get()->dungeonDataRequest)) {
            errors++;
        }
        for (i = 0; i < K_Field_Get()->rcResCount; i++) {
            if (!K_FldFBN_PlaceNpcModels(K_Field_Get()->rcRes[i]->fbnRequest, K_Field_Get()->rcRes[i]->fbnBuffer)) {
                errors++;
            } else {
                K_Field_Get()->rcRes[i]->fbnRequest = NULL;
            }
        }
        if (errors != 0) {
            return false;
        }
        for (i = 0; i < K_Field_Get()->rcResCount; i++) {
            if (K_Field_Get()->rcRes[i]->hbnBuffer == NULL) {
                K_Field_Get()->rcRes[i]->hbnRequest =
                    K_VPad_RequestHbn(K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId);
            }
        }
        majorId = gMtScene->fldMajorId;
        if ((majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) || (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST)) {
            FldrcDungeonMap* map = K_Field_Get()->dungeonDataRequest->request.fileMemory;
            memcpy(K_Field_Get()->dungeonCells, map->cells, sizeof(map->cells));
            K_VPad_DestroyRequest(K_Field_Get()->dungeonDataRequest);
            K_Field_Get()->dungeonDataRequest = K_VPad_RequestHbn(gMtScene->fldMajorId, gMtScene->fldMinorId);
        }
        K_Field_Get()->rcLoadState = 8;
    }
        /* fall through */
    case FLDRC_LOAD_READ_HBN: {
        s32 majorId = gMtScene->fldMajorId;
        if ((majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) || (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST)) {
            s32 i;
            MtScene* scene;
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                if (!K_VPad_ReadHbn(K_Field_Get()->rcRes[i]->hbnRequest, &K_Field_Get()->rcRes[i]->hbnBuffer,
                                   K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId)) {
                    return false;
                }
                K_Field_Get()->rcRes[i]->hbnRequest = NULL;
            }
            scene = gMtScene;
            if (!K_VPad_ReadHbn(K_Field_Get()->dungeonDataRequest, &dungeonHbn, scene->fldMajorId, scene->fldMinorId)) {
                return false;
            }
            if (dungeonHbn != NULL) {
                K_VPad_CreateHbnResources(dungeonHbn);
                RwFree(dungeonHbn);
                K_Field_Get()->dungeonDataRequest = NULL;
            }
        } else {
            s32 i;
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                if (!K_VPad_ReadHbn(K_Field_Get()->rcRes[i]->hbnRequest, &K_Field_Get()->rcRes[i]->hbnBuffer,
                                   K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId)) {
                    return false;
                }
                K_Field_Get()->rcRes[i]->hbnRequest = NULL;
            }
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                K_VPad_CreateHbnResources(K_Field_Get()->rcRes[i]->hbnBuffer);
                K_Field_Get()->rcRes[i]->hbnRequest = NULL;
            }
        }
        if (K_Scene_IsRandomDungeonFloor() == 1) {
            s32 i;
            for (i = 0; i < FIELD_RC_RES_MAX; i++) {
                gFldDungeonRcRes[i] = K_Field_Get()->rcRes[i];
            }
            if (datGetScenarioMode() == 0) {
                K_FldDungeon_GenerateLayout(gMtScene->fldMajorId - 0x14, 1);
            } else {
                K_FldDungeon_GenerateLayout(gMtScene->fldMajorId - 0x28, 1);
            }
            K_FldDungeon_InitCells();
        } else {
            s32 majorId = gMtScene->fldMajorId;
            if ((majorId >= FLD_MAJOR_BOSS_FIRST && majorId <= FLD_MAJOR_BOSS_LAST) || (majorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && majorId <= FLD_MAJOR_ANSWER_BOSS_LAST)) {
                s32 i;
                for (i = 0; i < FIELD_RC_RES_MAX; i++) {
                    gFldDungeonRcRes[i] = K_Field_Get()->rcRes[i];
                }
                K_FldDungeon_InitCells();
            } else {
                u16 handle;
                RwMatrix* matrix;
                s32 i;
                MT_Scene_CreateResFld(0, K_Field_Get()->rcRes[0]);
                for (i = 0; i < K_Field_Get()->rcRes[0]->modelCount; i++) {
                    matrix = RwFrameGetLTM(fldrc_primary_model(i)->frame);
                    if (fldrc_primary_model(i)->type == 0 || fldrc_primary_model(i)->type == FLDRC_MODEL_TYPE_GLOBAL_MODEL) {
                        handle = MT_Scene_CreateResModelFld(K_Field_Get()->rcRes[0]->models[i].resourceId,
                                                                K_Field_Get()->rcRes[0]->models[i].mdl);
                        if (handle == 0) {
                            K_Assert("k_fldrc.c", 0x2e4);
                        }
                        angles.x = KDraw_MatrixPitchDeg(matrix);
                        angles.y = KDraw_MatrixYawDeg(matrix);
                        angles.z = KDraw_MatrixRollDeg(matrix);
                        MT_Scene_SetResPlacement(handle, &matrix->pos, &angles);
                        if (fldrc_primary_model(i)->flags & 2) {
                            ResrcModelFld* res = (ResrcModelFld*)MT_Scene_GetRes(handle);
                            res->overlay = 1;
                        }
                        fldrc_primary_model(i)->mdl = NULL;
                    }
                }
                for (i = 0; i < K_Field_Get()->rcRes[0]->modelCount; i++) {
                    RwFrameGetLTM(fldrc_primary_model(i)->frame);
                    if (fldrc_primary_model(i)->type == FLDRC_MODEL_TYPE_EFFECT) {
                        handle = MT_Scene_CreateResType11(K_Field_Get()->rcRes[0]->models[i].resourceId,
                                               K_Field_Get()->rcRes[0]->models[i].effect);
                        if (handle == 0) {
                            K_Assert("k_fldrc.c", 0x305);
                        }
                        fldrc_primary_model(i)->effect = NULL;
                        MT_Scene_GetRes(handle)->flags |= RESRC_FLAG_VISIBLE;
                    }
                }
                K_Field_Get()->rcRes[0]->modelCount = 0;
                K_Scene_SetDefaultFieldLight();
                K_Scene_SetFieldResVisible(1, 1);
            }
        }
        gMtScene->envCmrRequest = K_Fldrc_RequestEnv(gMtScene->altMinorId);
        if (gMtScene->fldMajorId >= FLD_MAJOR_BATTLE_FIELD_BASE) {
            RwCameraSetNearClipPlane(kwlnGetMainCamera(), 35.0f);
        }
        if (gMtScene->fldMajorId < FLD_MAJOR_BATTLE_FIELD_BASE) {
            RwCameraSetNearClipPlane(kwlnGetMainCamera(), 100.0f);
        }
        if (gMtScene->envCmrRequest == NULL) {
            gMtScene->envCmrRequest = K_FldCamera_RequestCmr();
            if (gMtScene->envCmrRequest != NULL) {
                K_Field_Get()->rcLoadState = 10;
            } else {
                K_Field_Get()->rcLoadState = 999;
            }
            break;
        }
        K_Field_Get()->rcLoadState = 9;
    }
        /* fall through */
    case FLDRC_LOAD_APPLY_ENV_REQUEST_CAMERA:
        if (K_Fldrc_ApplyEnv(gMtScene->envCmrRequest, gMtScene->altMinorId)) {
            gMtScene->envCmrRequest = K_FldCamera_RequestCmr();
            if (gMtScene->envCmrRequest != NULL) {
                K_Field_Get()->rcLoadState = 10;
            } else {
                K_Field_Get()->rcLoadState = 999;
                break;
            }
        } else {
            return false;
        }
        /* fall through */
    case FLDRC_LOAD_READ_CAMERA:
        if (K_FldCamera_ReadCmr(gMtScene->envCmrRequest, &cameraMatrix, &cameraFov, &cameraType,
                          &cameraOffset, &xzDeadZone, &yDeadZone)) {
            MT_Scene_CreateResType20(0, cameraType, cameraFov, &cameraMatrix, &cameraOffset, xzDeadZone, yDeadZone);
            K_Field_Get()->rcLoadState = 999;
            break;
        }
        return false;
    case FLDRC_LOAD_RELOAD_REQUEST_FBN: {
        Resrc* npc = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
        Resrc* character = MT_Scene_GetResListHead(RESRC_TYPE_08);
        while (npc != NULL) {
            Resrc* next = npc->next;
            MT_Scene_DestroyRes(npc->resTypeId);
            npc = next;
        }
        while (character != NULL) {
            Resrc* next = character->next;
            MT_Scene_DestroyRes(character->resTypeId);
            character = next;
        }
        if (K_Scene_IsBossFloor() == 1) {
            K_Field_Get()->rcRes[0]->fbnRequest =
                K_FldFBN_RequestFbn(gMtScene->fldMajorId, gMtScene->fldMinorId, gMtScene->fieldVariant);
        } else {
            s32 i;
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                K_Field_Get()->rcRes[i]->fbnRequest = K_FldFBN_RequestFbn(
                    K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId, gMtScene->fieldVariant);
            }
        }
        K_Field_Get()->rcLoadState = 31;
    }
        /* fall through */
    case FLDRC_LOAD_RELOAD_START_NPCS: {
        s32 i;
        s32 errors = 0;
        if (K_Scene_IsBossFloor() == 1) {
            MtScene* scene = gMtScene;
            if (!K_FldFBN_StartNpcModels(K_Field_Get()->rcRes[0]->fbnRequest, &K_Field_Get()->rcRes[0]->fbnBuffer,
                              scene->fldMajorId, scene->fldMinorId, scene->fieldVariant)) {
                errors++;
            }
        } else {
            /* Each request and FBN buffer belongs to a resource, but starts which populate modelCount, models
             * and modelMeta replace the shared Field set. Placement uses that metadata against its own file.
             * Its cleanup path frees the two arrays and clears models and count. */
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                if (!K_FldFBN_StartNpcModels(K_Field_Get()->rcRes[i]->fbnRequest, &K_Field_Get()->rcRes[i]->fbnBuffer,
                                  K_Field_Get()->rcRes[i]->majorId, K_Field_Get()->rcRes[i]->minorId,
                                  gMtScene->fieldVariant)) {
                    errors++;
                }
            }
        }
        if (errors != 0) {
            return false;
        }
        K_Field_Get()->rcLoadState = 32;
    }
        /* fall through */
    case FLDRC_LOAD_RELOAD_PLACE_NPCS: {
        s32 i;
        s32 errors = 0;
        if (K_Scene_IsBossFloor() == 1) {
            if (!K_FldFBN_PlaceNpcModels(K_Field_Get()->rcRes[0]->fbnRequest, K_Field_Get()->rcRes[0]->fbnBuffer)) {
                errors++;
            } else {
                K_Field_Get()->rcRes[0]->fbnRequest = NULL;
            }
        } else {
            for (i = 0; i < K_Field_Get()->rcResCount; i++) {
                if (!K_FldFBN_PlaceNpcModels(K_Field_Get()->rcRes[i]->fbnRequest, K_Field_Get()->rcRes[i]->fbnBuffer)) {
                    errors++;
                } else {
                    K_Field_Get()->rcRes[i]->fbnRequest = NULL;
                }
            }
        }
        if (errors != 0) {
            return false;
        }
        if (gMtScene->flags & MTSCENE_FLAG_ALT_MINOR_CHANGED) {
            K_Field_Get()->rcLoadState = 40;
        } else {
            K_Field_Get()->rcLoadState = 999;
            break;
        }
    }
        /* fall through */
    case FLDRC_LOAD_RELOAD_REQUEST_ENV:
        gMtScene->envCmrRequest = K_Fldrc_RequestEnv(gMtScene->altMinorId);
        K_Field_Get()->rcLoadState = 41;
        /* fall through */
    case FLDRC_LOAD_RELOAD_APPLY_ENV:
        if (K_Fldrc_ApplyEnv(gMtScene->envCmrRequest, gMtScene->altMinorId)) {
            K_Field_Get()->rcLoadState = 999;
            break;
        }
        return false;
    case FLDRC_LOAD_FINISH:
        if (sFldPacCdvd != NULL) {
            H_Cdvd_Destroy(sFldPacCdvd);
            sFldPacCdvd = NULL;
        }
        return true;
    }
    return false;
}
#pragma pop

// FUN_001b2780
void* FldRc_CreateResource(s16 majorId, s16 minorId)
{
    char path[40];
    char token[8];

    if (sFldFpcCdvd == NULL)
    {
        strcpy(path, "field/model/f");
    }
    else
    {
        strcpy(path, "field/pack/f");
    }
    sprintf(token, "%03d", majorId);
    strcat(path, token);
    sprintf(token, "_%03d", minorId);
    strcat(path, token);
    strcat(path, ".rws");
    return FldRc_CreateResourceFromPath(path);
}

extern const signed char gCtypeClassTable[];
#define CTYPE_DIGIT 4
/* measured: FldRc_CreateResourceFromPath nd 365 -> 0 (hoist the path separator in the backward scan). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001b2860
FldrcRes* FldRc_CreateResourceFromPath(const char* path)
{
    FldrcRes* resource;
    const char* cursor;
    char digits[4] __attribute__((aligned(8))); // Retail buffer starts at sp + 0x58.
    u32 valid;

    valid = 1;
    resource = RwCalloc(1, sizeof(*resource), rwMEMHINTDUR_GLOBAL);
    if (resource == NULL)
    {
        return resource;
    }

    resource->payload = RwCalloc(1, sizeof(*resource->payload), rwMEMHINTDUR_GLOBAL);
    if (resource->payload == NULL)
    {
        RwFree(resource);
        return NULL;
    }
    strcpy(resource->payload->path, path);
    cursor = path;
    while (*cursor != '\0')
    {
        cursor++;
    }
    // This internal caller supplies a directory-qualified field resource path.
    while (*cursor != '/')
    {
        cursor--;
    }
    if (cursor[1] == 'f')
    {
        if ((gCtypeClassTable[cursor[2]] & CTYPE_DIGIT) == 0)
        {
            valid = 0;
        }
        if ((gCtypeClassTable[cursor[3]] & CTYPE_DIGIT) == 0)
        {
            valid = 0;
        }
        if ((gCtypeClassTable[cursor[4]] & CTYPE_DIGIT) == 0)
        {
            valid = 0;
        }
        if (cursor[5] != '_')
        {
            valid = 0;
        }
        if ((gCtypeClassTable[cursor[6]] & CTYPE_DIGIT) == 0)
        {
            valid = 0;
        }
        if ((gCtypeClassTable[cursor[7]] & CTYPE_DIGIT) == 0)
        {
            valid = 0;
        }
        if ((gCtypeClassTable[cursor[8]] & CTYPE_DIGIT) == 0)
        {
            valid = 0;
        }
    }
    else
    {
        valid = 0;
    }
    if (valid != 0)
    {
        digits[0] = cursor[2];
        digits[1] = cursor[3];
        digits[2] = cursor[4];
        digits[3] = 0;
        resource->majorId = (s16)atoi(digits);
        digits[0] = cursor[6];
        digits[1] = cursor[7];
        digits[2] = cursor[8];
        digits[3] = 0;
        resource->minorId = (s16)atoi(digits);
    }
    else
    {
        resource->majorId = -1;
        resource->minorId = -1;
    }
    if (sFldFpcCdvd == NULL)
    {
        resource->payload->request = H_Cdvd_Request(resource->payload->path, 0);
    }
    else
    {
        resource->payload->request = HCDVD_REQUEST_ARCHIVE;
    }
    return resource;
}

#pragma pop

// FUN_001b2b30
u32 FldRc_IsPayloadLoaded(FldrcRes* resource)
{
    FldrcPayload* payload;

    payload = resource->payload;
    if (payload->request == NULL)
    {
        return true;
    }
    if (sFldFpcCdvd == NULL)
    {
        return H_Cdvd_IsFileLoaded(payload->request) != 0;
    }
    return true;
}
/* Loop-invariant hoisting preserves base-first indexing in the chunk loop (nd 5 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001b2b90
void FldRc_QueuePackChunks(FldrcRes* resource)
{
    u32 size;
    RwMemory memory;
    RwUInt8* start;
    RwMemory section;
    RwChunkHeaderInfo chunk;
    RwStream* stream;
    RwStream* sectionStream;
    RwTexDictionary* dictionary;
    FldrcPayload* payload;

    start = H_Cdvd_CacheFindFile(resource->payload->path, &size);
    memory.start = start;
    memory.length = size;
    if (start != NULL) {
        stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
        if (stream != NULL) {
            while (RwStreamReadChunkHeaderInfo(stream, &chunk) != NULL) {
                switch (chunk.type) {
                case MDL_RMD_CHUNK_WORLD:
                    payload = resource->payload;
                    /* Each queued world uses a fresh slot; retail sets the section
                     * address only when that slot has no outstanding reader. */
                    if (payload->worldReaders[payload->worldCount] == NULL) {
                        section.start = memory.start + stream->source.memory.position;
                    }
                    section.length = memory.length;
                    sectionStream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &section);
                    payload = resource->payload;
                    payload->worldReaders[payload->worldCount] = hsfdAsyncRequest(HSFD_ASYNC_WORLD, NULL, NULL, 0,
                        sectionStream, NULL, 0, NULL, NULL, NULL, "k_fldrc.c", 0x4c8);
                    RwStreamSkip(stream, chunk.length);
                    resource->payload->worldCount++;
                    break;
                case MDL_RMD_CHUNK_CLUMP:
                    section.start = memory.start + stream->source.memory.position;
                    section.length = memory.length;
                    sectionStream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &section);
                    payload = resource->payload;
                    payload->clumpReaders[payload->clumpCount] = hsfdAsyncRequest(HSFD_ASYNC_CLUMP, NULL, NULL, 0,
                        sectionStream, NULL, 0, NULL, NULL, NULL, "k_fldrc.c", 0x4d6);
                    RwStreamSkip(stream, chunk.length);
                    resource->payload->clumpCount++;
                    break;
                case MDL_RMD_CHUNK_PI_TEXTURE_DICTIONARY:
                    dictionary = RtPITexDictionaryStreamRead(stream);
                    RwTexDictionaryForAllTextures(dictionary, K_Scene_AppendTextureToList, &resource->payload->sceneList);
                    RwTexDictionaryDestroy(dictionary);
                    break;
                case MDL_RMD_CHUNK_TEXTURE_DICTIONARY:
                    dictionary = RwTexDictionaryStreamRead(stream);
                    RwTexDictionaryForAllTextures(dictionary, K_Scene_AppendTextureToList, &resource->payload->sceneList);
                    RwTexDictionaryDestroy(dictionary);
                    break;
                case MDL_RMD_CHUNK_SPLINE:
                    resource->curve = RpSplineStreamRead(stream);
                    break;
                default:
                    RwStreamSkip(stream, chunk.length);
                    break;
                }
            }
            if (stream != NULL) {
                RwStreamClose(stream, NULL);
            }
        } else {
            FldrcPayload* pending = resource->payload;
            if (pending != NULL) {
                H_Cdvd_Destroy(pending->request);
                RwFree(resource->payload);
            }
            if (resource != NULL) {
                RwFree(resource);
            }
        }
    }
}
#pragma pop

extern u32 K_Clump_ClumpHasMatUsrData(RpClump* clump, const char* name);
extern void func_004bcbf0(RpWorld* world, RwCamera* camera);
static const char sFldShadowCollisionKey[] = "per3ShadowCollis";

/* Loop-invariant hoisting preserves indexed request and model accesses (nd 12 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001b2f00
u32 FldRc_PollPayloadReaders(FldrcRes* res)
{
    u32 pending = 0;
    FldrcPayload* payload = res->payload;
    RwStream* sourceStream;
    u32 ready;
    RwTexDictionary* dictionary;
    RpClump* clump;
    u32 worldIndex;
    u32 clumpIndex;

    if (payload == NULL) {
        return 1;
    }
    if (payload->textureReader != NULL) {
        if (payload->sceneList != NULL) {
            K_Assert("k_fldrc.c", 0x534);
        }
        dictionary = hsfdAsyncTakeResult((HSfdAsyncEntry*)res->payload, &ready, &sourceStream); /* retail bug: passes the payload itself, not payload->textureReader (+0x84), at 001B2F68; P4 passes the reader; no P3 chunk ever enqueues a texture reader */
        if (ready == 1) {
            RwTexDictionaryForAllTextures(dictionary, K_Scene_AppendTextureToList, &res->payload->sceneList);
            RwTexDictionaryDestroy(dictionary);
            res->payload->textureReader = NULL;
            if (sourceStream != NULL) {
                RwStreamClose(sourceStream, NULL);
            }
        } else {
            pending++;
        }
    }
    for (worldIndex = 0; worldIndex < (payload = res->payload)->worldCount; worldIndex++) {
        HSfdAsyncEntry* entry = payload->worldReaders[worldIndex];
        if (entry != NULL) {
            RpWorld* world = hsfdAsyncTakeResult(entry, &ready, &sourceStream);
            if (ready == 1) {
                if (world == NULL) {
                    K_Assert("k_fldrc.c", 0x550);
                }
                if (K_Clump_GeometryHasMatUsrData(world, sFldShadowCollisionKey)) {
                    res->shadowWorldOrClump = world;
                } else if (res->staticWorldOrBuckets == NULL) {
                    res->staticWorldOrBuckets = world;
                    func_004bcbf0(world, kwlnGetMainCamera());
                } else {
                    res->primaryWorldOrClump = world;
                }
                res->payload->worldReaders[worldIndex] = NULL;
                res->flags |= FLDFRAME_COLLIS_FLAG_STATICWORLD;
                if (sourceStream != NULL) {
                    RwStreamClose(sourceStream, NULL);
                }
            } else {
                pending++;
            }
        }
    }
    for (clumpIndex = 0; clumpIndex < (payload = res->payload)->clumpCount; clumpIndex++) {
        HSfdAsyncEntry* entry = payload->clumpReaders[clumpIndex];
        if (entry != NULL) {
            clump = hsfdAsyncTakeResult(entry, &ready, &sourceStream);
            if (ready == 1) {
                if (clump == NULL) {
                    K_Assert("k_fldrc.c", 0x571);
                }
                if (K_Clump_ClumpHasMatUsrData(clump, sFldShadowCollisionKey)) {
                    res->shadowWorldOrClump = clump;
                } else if (!(res->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) && res->primaryWorldOrClump == NULL) {
                    res->primaryWorldOrClump = clump;
                    res->staticWorldOrBuckets = K_Clump_CreateBuckets(clump);
                } else {
                    res->entries[res->entryCount] = clump;
                    res->entryRender[res->entryCount] = K_Clump_CreateBuckets(clump);
                    res->entryCount++;
                }
                res->payload->clumpReaders[clumpIndex] = NULL;
                if (sourceStream != NULL) {
                    RwStreamClose(sourceStream, NULL);
                }
            } else {
                pending++;
            }
        }
    }
    payload->animationReader = NULL;
    if (pending == 0) {
        if (res->primaryWorldOrClump == NULL) {
            res->flags |= FLDRC_FLAG_COLLISION_FALLBACK;
            res->primaryWorldOrClump = res->staticWorldOrBuckets;
        }
        if ((res->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) == 0 && res->entryCount == 0) {
            res->flags |= FLDRC_FLAG_COLLISION_FALLBACK;
        }
        if (sFldFpcCdvd == NULL) {
            H_Cdvd_Destroy(res->payload->request);
        }
        res->resourceSurfaceScale.x = 1.0f;
        res->resourceSurfaceScale.y = 1.0f;
        res->resourceSurfaceScale.z = 1.0f;
        return 1;
    }
    return 0;
}
#pragma pop

// Loop-invariant hoisting preserves the common clump entry address (nd 268 -> 0).
#pragma push
#pragma opt_loop_invariants on
// FUN_001b32f0
void* FldRc_FindObjectFrame(FldrcRes* res, u32 wanted, u32* hasOverlay)
{
    u32 outer;
    s32 inner;
    s32 count;
    void* result;
    KClumpIntPropertyResult type;
    KClumpIntPropertyResult match;
    KClumpIntPropertyResult overlay;

    result = NULL;
    for (outer = 0; outer < res->entryCount; outer++) {
        count = K_Clump_CountIntUsrData(res->entries[outer], "per3FieldObjectType");
        for (inner = 0; inner < count; inner++) {
            K_Clump_GetIntUsrDataAt(&match, res->entries[outer], "per3FieldObjectResid", inner);
            if (match.value == 0) {
                K_Assert("k_fldrc.c", 0x5d2);
            }
            K_Clump_GetIntUsrDataAt(&type, res->entries[outer], "per3FieldObjectType", inner);
            K_Clump_GetIntUsrDataAt(&overlay, res->entries[outer], "per3FieldObjectCollis", inner);
            if (overlay.value != 0) {
                *hasOverlay = 1;
            } else {
                *hasOverlay = 0;
            }
            if (type.value != 1 && wanted == match.value) {
                result = type.frame;
                goto done; /* shared exit: early return nd 2, double break nd 81, flags nd 283 */
            }
        }
    }
done:
    return result;
}
#pragma pop


static const char sFldObjectIdKey[] = "per3FieldObjectId";
static const char sFldObjectAnimKey[] = "per3FieldObjectAnim";
static const char sFldModelDirectory[] = "field/rmd/m";
static const char sFldPackedModelDirectory[] = "field/pack/m";
static const char sFldEffectDirectory[] = "field/effect/";
static const char sFldPackedEffectDirectory[] = "field/pack/";
static const char sFldGlobalObjectDirectory[] = "field/grmd/fobj";
static const char sFldModelSuffix[] = "%03d.RMD";
static const char sFldEffectSuffix[] = "%03d.EPL";
/* The EE places this mutable format array in small data. */
static char sFldMajorPrefix[] = "%03d_";

/* Cache the clump entry address across property lookups (nd 935 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* For each entry clump reads the per3FieldObject* user data and fills the resource's model records: type 0 loads
 * 'field/rmd/mNNN_FFF.RMD' (or the pack cache), type 1 requests the effect 'field/effect/NNN_FFF.EPL', type 2 loads
 * the global object 'field/grmd/foFFF.RMD'. */
// FUN_001b3480
void FldRc_CreateObjectModels(FldrcRes* resource)
{
    char modelPath[64];
    char modelPart[64];
    char effectPath[64];
    char effectPart[64];
    char globalPath[64];
    char globalPart[64];
    KClumpIntPropertyResult kind;
    KClumpIntPropertyResult fileId;
    KClumpIntPropertyResult animation;
    KClumpIntPropertyResult resourceId;
    KClumpIntPropertyResult collision;
    u32 modelSize;
    u32 effectSize;
    u32 entryIndex;
    s32 objectIndex;
    s32 count;

    for (entryIndex = 0; entryIndex < resource->entryCount; entryIndex++) {
        count = K_Clump_CountIntUsrData(resource->entries[entryIndex], "per3FieldObjectType");
        for (objectIndex = 0; objectIndex < count; objectIndex++) {
            K_Clump_GetIntUsrDataAt(&fileId, resource->entries[entryIndex], sFldObjectIdKey, objectIndex);
            if (fileId.value != 0) {
                FldrcModelRec* record;
                K_Clump_GetIntUsrDataAt(&resourceId, resource->entries[entryIndex], "per3FieldObjectResid", objectIndex);
                if (resourceId.value == 0) {
                    K_Assert("k_fldrc.c", 0x60a);
                }
                resource->models[resource->modelCount].resourceId = resourceId.value;
                K_Clump_GetIntUsrDataAt(&collision, resource->entries[entryIndex], "per3FieldObjectCollis", objectIndex);
                if (collision.value != 0) {
                    resource->models[resource->modelCount].flags = 2;
                }
                K_Clump_GetIntUsrDataAt(&kind, resource->entries[entryIndex], "per3FieldObjectType", objectIndex);
                resource->models[resource->modelCount].type = kind.value;
                if (kind.value == 0) {
                    if (sFldFpcCdvd == NULL) {
                        strcpy(modelPath, sFldModelDirectory);
                        sprintf(modelPart, sFldMajorPrefix, resource->majorId);
                        strcat(modelPath, modelPart);
                        sprintf(modelPart, sFldModelSuffix, fileId.value);
                        strcat(modelPath, modelPart);
                        resource->models[resource->modelCount].mdl = mdlCreateFromPath(MODEL_TYPE_FLD, fileId.value, modelPath, 0);
                    } else {
                        void* data;
                        strcpy(modelPath, sFldPackedModelDirectory);
                        sprintf(modelPart, sFldMajorPrefix, resource->majorId);
                        strcat(modelPath, modelPart);
                        sprintf(modelPart, sFldModelSuffix, fileId.value);
                        strcat(modelPath, modelPart);
                        data = H_Cdvd_CacheFindFile(modelPath, &modelSize);
                        resource->models[resource->modelCount].mdl = mdlCreateFromRmdMemory(MODEL_TYPE_FLD, fileId.value, data, modelSize, 0);
                    }
                } else if (kind.value == 1) {
                    if (sFldFpcCdvd == NULL) {
                        strcpy(effectPath, sFldEffectDirectory);
                        sprintf(effectPart, sFldMajorPrefix, resource->majorId);
                        strcat(effectPath, effectPart);
                        sprintf(effectPart, sFldEffectSuffix, fileId.value);
                        strcat(effectPath, effectPart);
                        resource->models[resource->modelCount].effectSource = H_Cdvd_Request(effectPath, 0);
                        if (resource->models[resource->modelCount].effectSource == NULL) {
                            K_Assert("k_fldrc.c", 0x650);
                        }
                    } else {
                        strcpy(effectPath, sFldPackedEffectDirectory);
                        sprintf(effectPart, sFldMajorPrefix, resource->majorId);
                        strcat(effectPath, effectPart);
                        sprintf(effectPart, sFldEffectSuffix, fileId.value);
                        strcat(effectPath, effectPart);
                        resource->models[resource->modelCount].effectSource = H_Cdvd_CacheFindFile(effectPath, &effectSize);
                    }
                } else if (kind.value == 2) {
                    strcpy(globalPath, sFldGlobalObjectDirectory);
                    sprintf(globalPart, sFldModelSuffix, fileId.value);
                    strcat(globalPath, globalPart);
                    resource->models[resource->modelCount].mdl = mdlCreateFromPath(MODEL_TYPE_FLD, fileId.value + 1000, globalPath, 0);
                }
                K_Clump_GetIntUsrDataAt(&animation, resource->entries[entryIndex], sFldObjectAnimKey, objectIndex);
                if (kind.value == 0) {
                    record = &resource->models[resource->modelCount];
                    record->flags |= animation.value;
                }
                resource->models[resource->modelCount].frame = kind.frame;
                resource->modelCount++;
            }
        }
    }
}
#pragma pop

/* measured: FldRc_FinishModelLoad nd 444 -> 0 (retain each model index across calls). */
#pragma push
#pragma opt_loop_invariants on
/* Waits until every model of the resource has streamed in (and effect files loaded), then places each model at its
 * frame's matrix with its animation, creates the effects at their positions and frees the payload's texture list;
 * returns 1 when done. */
// FUN_001b39e0
u32 FldRc_FinishModelLoad(FldrcRes* resource)
{
    u32 i;
    u32 j;

    for (i = 0; i < resource->modelCount; i++) {
        u16 type = resource->models[i].type;
        if (type == 0 || type == 2) {
            if (mdlStreamRead(resource->models[i].mdl) == 0) {
                return 0;
            }
        } else if (type == 1 && sFldFpcCdvd == NULL && resource->models[i].effectSource != NULL) {
            if (H_Cdvd_IsFileLoaded(resource->models[i].effectSource) == 0) {
                return 0;
            }
        }
    }

    for (j = 0; j < resource->modelCount; j++) {
        u16 type = resource->models[j].type;
        if (type == 0 || type == 2) {
            Model** object = &resource->models[j].mdl;
            RwMatrix* matrix = RwFrameGetLTM(resource->models[j].frame);
            mdlTransform(*object, matrix, 0);
            mdlSetEffectLayer(*object, MDL_EFFECT_LAYER_FRONT);
            if (resource->models[j].flags & 1) {
                mdlAnimSetSpeed(*object, 0, 0.0f);
            } else {
                mdlAnimSet(*object, 0, 0, 8, MDLANIM_FLAG_LOOP);
            }
        } else if (type == 1) {
            if (sFldFpcCdvd == NULL) {
                void** source = &resource->models[j].effectSource;
                HCdvd* cdvd = *source;
                if (cdvd != NULL) {
                    void** effect = &resource->models[j].effect;
                    RwMatrix* matrix;
                    *effect = mdlEffectCreateFromResource(cdvd->request.fileMemory);
                    matrix = RwFrameGetLTM(resource->models[j].frame);
                    mdlEffectSetChildPositionVec(*effect, &matrix->pos.x);
                    H_Cdvd_Destroy(*source);
                    *source = NULL;
                }
            } else {
                void** source = &resource->models[j].effectSource;
                if (*source != NULL) {
                    void** effect = &resource->models[j].effect;
                    RwMatrix* matrix;
                    *effect = mdlEffectCreateFromResource(*source);
                    matrix = RwFrameGetLTM(resource->models[j].frame);
                    mdlEffectSetChildPositionVec(*effect, &matrix->pos.x);
                    *source = NULL;
                }
            }
        }
    }
    if (resource->payload != NULL) {
        K_Scene_DestroyTextureList(resource->payload->sceneList);
        RwFree(resource->payload);
        resource->payload = NULL;
    }
    return 1;
}
#pragma pop

/* Measured: hoist each resource index across the cleanup calls (nd 197 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Releases a field resource set: collision worlds and entry clumps with their render data, models and effects, the
 * camera curve, the HBN buffer and the resource. */
// FUN_001b3c90
void FldRc_Destroy(FldrcRes* resource)
{
    u32 firstIndex;
    u32 secondIndex;

    if ((resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) != 0)
    {
        if (resource->primaryWorldOrClump != 0 &&
            resource->primaryWorldOrClump != resource->staticWorldOrBuckets)
        {
            FUN_0049a290(resource->primaryWorldOrClump);
        }
        if (resource->staticWorldOrBuckets != 0)
        {
            FUN_0049a290(resource->staticWorldOrBuckets);
        }
        if (resource->shadowWorldOrClump != 0)
        {
            FUN_0049a290(resource->shadowWorldOrClump);
        }
    }
    else
    {
        K_Clump_FreeState(resource->staticWorldOrBuckets);
        if (resource->primaryWorldOrClump != 0)
        {
            RpClumpDestroy(resource->primaryWorldOrClump);
        }
        if (resource->shadowWorldOrClump != 0)
        {
            RpClumpDestroy(resource->shadowWorldOrClump);
        }
    }
    for (firstIndex = 0; firstIndex < resource->entryCount; firstIndex++)
    {
        K_Clump_FreeState(resource->entryRender[firstIndex]);
        RpClumpDestroy(resource->entries[firstIndex]);
    }
    for (secondIndex = 0; secondIndex < resource->modelCount; secondIndex++)
    {
        if ((resource->models[secondIndex].type == 0) || (resource->models[secondIndex].type == FLDRC_MODEL_TYPE_GLOBAL_MODEL))
        {
            mdlDestroy(resource->models[secondIndex].mdl);
        }
        else if (resource->models[secondIndex].type == FLDRC_MODEL_TYPE_EFFECT)
        {
            mdlEffectDestroy(resource->models[secondIndex].effect);
        }
    }
    if (resource->curve != 0)
    {
        FUN_0048da30(resource->curve);
    }
    if (resource->hbnBuffer != NULL)
    {
        RwFree(resource->hbnBuffer);
    }
    RwFree(resource);
}
#pragma pop
#pragma opt_loop_invariants reset

/* Draws the opaque part of the field into CAMERA: the scene lights are swapped for the field's (ambient and directional colours, the directional
 * frame, and the secondary light taken out of the world), the camera is moved into the field's own world (the static collision world,
 * the shadow collision one or the dynamic one, by the FLDRC_FLAG_RENDER_STATIC / FLDRC_FLAG_RENDER_SHADOW bits of RESOURCE->flags), the world and then every
 * entry is rendered, and everything is put back. */
// FUN_001b3e50
void K_Fldrc_DrawOpaque(RwCamera* camera, FldrcRes* resource)
{
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    u32 i;

    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), K_Scene_GetFldDirLightColor());
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent, K_Scene_GetFldDirLightMat(), rwCOMBINEREPLACE);
    RpLightSetFlags(kwlnGetDirectionalLight(), 3);
    if (resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD)
    {
        RpWorldRemoveCamera(kwlnGetWorld(gCurrWorldIdx), camera);
        if (resource->flags & FLDRC_FLAG_RENDER_STATIC)
        {
            RpWorldAddCamera(resource->staticWorldOrBuckets, camera);
        }
        else if (resource->flags & FLDRC_FLAG_RENDER_SHADOW)
        {
            if (resource->shadowWorldOrClump != NULL)
            {
                RpWorldAddCamera(resource->shadowWorldOrClump, camera);
            }
        }
        else
        {
            RpWorldAddCamera(resource->primaryWorldOrClump, camera);
        }
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetAmbientLight());
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetDirectionalLight());
        if (resource->flags & FLDRC_FLAG_RENDER_STATIC)
        {
            RpWorldAddLight(resource->staticWorldOrBuckets, kwlnGetAmbientLight());
            RpWorldAddLight(resource->staticWorldOrBuckets, kwlnGetDirectionalLight());
        }
        else if (resource->flags & FLDRC_FLAG_RENDER_SHADOW)
        {
            RpWorldAddLight(resource->shadowWorldOrClump, kwlnGetAmbientLight());
            RpWorldAddLight(resource->shadowWorldOrClump, kwlnGetDirectionalLight());
        }
        else
        {
            RpWorldAddLight(resource->primaryWorldOrClump, kwlnGetAmbientLight());
            RpWorldAddLight(resource->primaryWorldOrClump, kwlnGetDirectionalLight());
        }
    }
    else
    {
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    }
    if (resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD)
    {
        if (resource->primaryWorldOrClump != NULL)
        {
            if (RwCameraBeginUpdate(camera) != NULL)
            {
                kwlnSetFlags(KWLN_FLAG_3DDRAW | KWLN_FLAG_ERR, 0);
                kwlnSetFlags(KWLN_FLAG_3DDRAW, 1);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
                if (gFogEnabled == 1)
                {
                    RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
                    RwRenderStateSet(rwRENDERSTATEFOGCOLOR, PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
                    RwRenderStateSet(rwRENDERSTATEFOGTYPE, true);
                }
                if (resource->flags & FLDRC_FLAG_RENDER_STATIC)
                {
                    func_0049a250(resource->staticWorldOrBuckets);
                }
                else if (resource->flags & FLDRC_FLAG_RENDER_SHADOW)
                {
                    func_0049a250(resource->shadowWorldOrClump);
                }
                else
                {
                    func_0049a250(resource->primaryWorldOrClump);
                }
            }
            else
            {
                K_Assert("k_fldrc.c", 0x783);
            }
        }
    }
    else if (RwCameraBeginUpdate(camera) != NULL)
    {
        kwlnSetFlags(KWLN_FLAG_3DDRAW | KWLN_FLAG_ERR, 0);
        kwlnSetFlags(KWLN_FLAG_3DDRAW, 1);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
        if (gFogEnabled == 1)
        {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
            RwRenderStateSet(rwRENDERSTATEFOGCOLOR, PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
            RwRenderStateSet(rwRENDERSTATEFOGTYPE, true);
        }
        if (resource->flags & FLDRC_FLAG_RENDER_STATIC)
        {
            if (resource->staticWorldOrBuckets != NULL)
            {
                K_Clump_DrawPrimaryPass(resource->staticWorldOrBuckets, 1);
            }
            else
            {
                K_Clump_RenderVisibleAtomics(resource->primaryWorldOrClump);
            }
        }
        else if (resource->flags & FLDRC_FLAG_RENDER_SHADOW)
        {
            K_Clump_RenderVisibleAtomics(resource->shadowWorldOrClump);
        }
    }
    else
    {
        K_Assert("k_fldrc.c", 0x7a4);
    }
    if (!(resource->flags & (FLDRC_FLAG_RENDER_STATIC | FLDRC_FLAG_RENDER_SHADOW)))
    {
        for (i = 0; i < resource->entryCount; i++)
        {
            void** render = &resource->entryRender[i];

            if (*render != NULL)
            {
                K_Clump_DrawPrimaryPass(*render, 1);
            }
            else
            {
                K_Clump_RenderVisibleAtomics(resource->entries[i]);
            }
        }
    }
    RwCameraEndUpdate(camera);
    if (resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD)
    {
        if (resource->flags & FLDRC_FLAG_RENDER_STATIC)
        {
            RpWorldRemoveLight(resource->staticWorldOrBuckets, kwlnGetAmbientLight());
            RpWorldRemoveLight(resource->staticWorldOrBuckets, kwlnGetDirectionalLight());
        }
        else if (resource->flags & FLDRC_FLAG_RENDER_SHADOW)
        {
            RpWorldRemoveLight(resource->shadowWorldOrClump, kwlnGetAmbientLight());
            RpWorldRemoveLight(resource->shadowWorldOrClump, kwlnGetDirectionalLight());
        }
        else
        {
            RpWorldRemoveLight(resource->primaryWorldOrClump, kwlnGetAmbientLight());
            RpWorldRemoveLight(resource->primaryWorldOrClump, kwlnGetDirectionalLight());
        }
        RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetAmbientLight());
        RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetDirectionalLight());
        if (resource->flags & FLDRC_FLAG_RENDER_STATIC)
        {
            RpWorldRemoveCamera(resource->staticWorldOrBuckets, camera);
        }
        else if (resource->flags & FLDRC_FLAG_RENDER_SHADOW)
        {
            RpWorldRemoveCamera(resource->shadowWorldOrClump, camera);
        }
        else
        {
            RpWorldRemoveCamera(resource->primaryWorldOrClump, camera);
        }
        RpWorldAddCamera(kwlnGetWorld(gCurrWorldIdx), camera);
    }
    else
    {
        RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    }
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent, &directionalMatrix, rwCOMBINEREPLACE);
    RpLightSetFlags(kwlnGetDirectionalLight(), 3);
    kwlnSetFlags(KWLN_FLAG_2DDRAW | KWLN_FLAG_3DDRAW, 0);
}

#pragma push
/* W389: baseline obj 1568/1760, nd 912; opt_lifetimes on -> obj 1560/1760, nd 854. */
#pragma opt_lifetimes on
#pragma push
#pragma opt_loop_invariants on
/* With the field's lights swapped in and the camera moved into the field world, draws the resource's entries (and the
 * static or shadow collision world selected by the FLDRC_FLAG_RENDER_STATIC / FLDRC_FLAG_RENDER_SHADOW flag bits) and puts everything back; the sibling of K_Fldrc_DrawOpaque for
 * the 'draw trans field' task. */
// FUN_001b4720
void K_Fldrc_DrawTransparent(RwCamera* camera, FldrcRes* field)
{
    struct {
        RwMatrix orientation;
        RwRGBAReal directional;
        RwRGBAReal ambient;
    } backup;
    RpLight* light;
    RpWorld* world;
    RwFrame* directionalFrame;

    backup.ambient = kwlnGetAmbientLight()->color;
    backup.directional = kwlnGetDirectionalLight()->color;
    directionalFrame = kwlnGetDirectionalLight()->object.object.parent;
    backup.orientation = directionalFrame->modelling;
    light = kwlnGetAmbientLight();
    RpLightSetColor(light, K_Scene_GetFldAmbLightColor());
    light = kwlnGetDirectionalLight();
    RpLightSetColor(light, K_Scene_GetFldDirLightColor());
    light = kwlnGetDirectionalLight();
    RwFrameTransform(light->object.object.parent, K_Scene_GetFldDirLightMat(), rwCOMBINEREPLACE);
    kwlnGetDirectionalLight()->object.object.flags = 3;
    kwlnGetDirectionalLight();

    if (field->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) {
        RpWorldRemoveCamera(kwlnGetWorld(gCurrWorldIdx), camera);
        if (field->flags & FLDRC_FLAG_RENDER_STATIC) {
            RpWorldAddCamera(field->staticWorldOrBuckets, camera);
        } else if (field->flags & FLDRC_FLAG_RENDER_SHADOW) {
            RpWorldAddCamera(field->shadowWorldOrClump, camera);
        } else {
            RpWorldAddCamera(field->primaryWorldOrClump, camera);
        }
        world = kwlnGetWorld(gCurrWorldIdx);
        RpWorldRemoveLight(world, kwlnGetAmbientLight());
        world = kwlnGetWorld(gCurrWorldIdx);
        RpWorldRemoveLight(world, kwlnGetDirectionalLight());
        if (field->flags & FLDRC_FLAG_RENDER_STATIC) {
            RpWorldAddLight(field->staticWorldOrBuckets, kwlnGetAmbientLight());
            RpWorldAddLight(field->staticWorldOrBuckets, kwlnGetDirectionalLight());
        } else if (field->flags & FLDRC_FLAG_RENDER_SHADOW) {
            RpWorldAddLight(field->shadowWorldOrClump, kwlnGetAmbientLight());
            RpWorldAddLight(field->shadowWorldOrClump, kwlnGetDirectionalLight());
        } else {
            RpWorldAddLight(field->primaryWorldOrClump, kwlnGetAmbientLight());
            RpWorldAddLight(field->primaryWorldOrClump, kwlnGetDirectionalLight());
        }
    } else {
        world = kwlnGetWorld(gCurrWorldIdx);
        RpWorldRemoveLight(world, kwlnGetSecondaryLight());
    }
    if (field->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) {
        if (RwCameraBeginUpdate(camera) == NULL) {
            K_Assert("k_fldrc.c", 0x82d);
        }
    } else if (RwCameraBeginUpdate(camera) != NULL) {
        kwlnSetFlags(KWLN_FLAG_3DDRAW | KWLN_FLAG_ERR, 0);
        kwlnSetFlags(KWLN_FLAG_3DDRAW, 1);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
        if (field->flags & FLDRC_FLAG_RENDER_STATIC) {
            void* fieldRender = field->staticWorldOrBuckets;
            if (fieldRender != NULL) {
                K_Clump_DrawBlendPass(fieldRender, 1);
            }
        } else if (field->flags & FLDRC_FLAG_RENDER_SHADOW) {
            void* fieldRender = field->shadowWorldOrClump;
            if (fieldRender != NULL) {
                K_Clump_RenderVisibleAtomics(fieldRender);
            }
        }
    } else {
        K_Assert("k_fldrc.c", 0x846);
    }
    if (!(field->flags & (FLDRC_FLAG_RENDER_STATIC | FLDRC_FLAG_RENDER_SHADOW))) {
        u32 index;
        for (index = 0; index < field->entryCount; index++) {
            void* entryRender = field->entryRender[index];
            if (entryRender != NULL) {
                K_Clump_DrawBlendPass(entryRender, 1);
            }
        }
    }
    RwCameraEndUpdate(camera);
    if (field->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) {
        if (field->flags & FLDRC_FLAG_RENDER_STATIC) {
            RpWorldRemoveLight(field->staticWorldOrBuckets, kwlnGetAmbientLight());
            RpWorldRemoveLight(field->staticWorldOrBuckets, kwlnGetDirectionalLight());
        } else if (field->flags & FLDRC_FLAG_RENDER_SHADOW) {
            RpWorldRemoveLight(field->shadowWorldOrClump, kwlnGetAmbientLight());
            RpWorldRemoveLight(field->shadowWorldOrClump, kwlnGetDirectionalLight());
        } else {
            RpWorldRemoveLight(field->primaryWorldOrClump, kwlnGetAmbientLight());
            RpWorldRemoveLight(field->primaryWorldOrClump, kwlnGetDirectionalLight());
        }
        world = kwlnGetWorld(gCurrWorldIdx);
        RpWorldAddLight(world, kwlnGetAmbientLight());
        world = kwlnGetWorld(gCurrWorldIdx);
        RpWorldAddLight(world, kwlnGetDirectionalLight());
        if (field->flags & FLDRC_FLAG_RENDER_STATIC) {
            RpWorldRemoveCamera(field->staticWorldOrBuckets, camera);
        } else if (field->flags & FLDRC_FLAG_RENDER_SHADOW) {
            RpWorldRemoveCamera(field->shadowWorldOrClump, camera);
        } else {
            RpWorldRemoveCamera(field->primaryWorldOrClump, camera);
        }
        RpWorldAddCamera(kwlnGetWorld(gCurrWorldIdx), camera);
    } else {
        world = kwlnGetWorld(gCurrWorldIdx);
        RpWorldAddLight(world, kwlnGetSecondaryLight());
    }
    RpLightSetColor(kwlnGetAmbientLight(), &backup.ambient);
    RpLightSetColor(kwlnGetDirectionalLight(), &backup.directional);
    RwFrameTransform(kwlnGetDirectionalLight()->object.object.parent, &backup.orientation, rwCOMBINEREPLACE);
    kwlnGetDirectionalLight()->object.object.flags = 3;
    kwlnGetDirectionalLight();
    kwlnSetFlags(KWLN_FLAG_2DDRAW | KWLN_FLAG_3DDRAW, 0);
}
#pragma pop
#pragma opt_lifetimes reset
#pragma pop

/* Keep the frame and indexed model lifetimes used by retail (nd 22 and 274 without the scoped settings). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Moves a resource set by an offset: the collision world / shadow collision / entry frames, every model, and every
 * effect child position (rotated by `angle` first). */
// FUN_001b4e00
void FldRc_Translate(FldrcRes* resource, const RwV3d* offset, f32 angle)
{
    u32 i;

    if ((resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) == 0) {
        RwObject* object = resource->primaryWorldOrClump;
        if (object != NULL) {
            RwFrame* frame;
            RwV3d position;
            RwMatrixTolerance tolerance;

            frame = object->parent;
            position = RwFrameGetLTM(frame)->pos;
            position.x += offset->x;
            position.y += offset->y;
            position.z += offset->z;
            frame->modelling.pos = position;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(&frame->modelling, &tolerance);
            RwFrameUpdateObjects(frame);
        }
        object = resource->shadowWorldOrClump;
        if (object != NULL) {
            RwFrame* frame;
            RwV3d position;
            RwMatrixTolerance tolerance;

            frame = object->parent;
            position = RwFrameGetLTM(frame)->pos;
            position.x += offset->x;
            position.y += offset->y;
            position.z += offset->z;
            frame->modelling.pos = position;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(&frame->modelling, &tolerance);
            RwFrameUpdateObjects(frame);
        }
    }
    for (i = 0; i < resource->entryCount; i++) {
        RpClump* entry = resource->entries[i];
        if (entry != NULL) {
            RwFrame* frame;
            RwV3d position;
            RwMatrixTolerance tolerance;

            frame = entry->object.parent;
            position = RwFrameGetLTM(frame)->pos;
            position.x += offset->x;
            position.y += offset->y;
            position.z += offset->z;
            frame->modelling.pos = position;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(&frame->modelling, &tolerance);
            RwFrameUpdateObjects(frame);
        }
    }
    for (i = 0; i < resource->modelCount; i++) {
        u16 type = resource->models[i].type;
        if (type == 0 || type == 2) {
            mdlTranslate(resource->models[i].mdl, offset, rwCOMBINEPOSTCONCAT);
        } else if (type == 1) {
            RwV3d axis = {0.0f, 1.0f, 0.0f};
            RwMatrix* rotation;
            RwV3d position;

            rotation = RwMatrixCreate();
            RwMatrixSetIdentity(rotation);
            RwMatrixRotate(rotation, &axis, angle, rwCOMBINEPOSTCONCAT);
            position = RwFrameGetLTM(resource->models[i].frame)->pos;
            RwV3dTransformPoint(&position, &position, rotation);
            position.x += offset->x;
            position.y += offset->y;
            position.z += offset->z;
            mdlEffectSetChildPositionVec(resource->models[i].effect, &position.x);
            RwMatrixDestroy(rotation);
        }
    }
}
#pragma pop

/* Measured: keep the model address across the test (nd 108 -> 8),
 * and retain the staged Euler components in argument order (nd 8 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
/* Rotates a resource set about the Y axis by `angle`: the world / entry frames, every model, and the Euler y of every
 * effect. */
// FUN_001b5200
void FldRc_RotateY(FldrcRes* resource, f32 angle)
{
    u32 i;
    RwV3d axis;
    axis = sFldrcUpAxis;

    if ((resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) == 0)
    {
        if (resource->primaryWorldOrClump != NULL)
        {
            RwFrameRotate(((RwObject*)resource->primaryWorldOrClump)->parent, &axis, angle, rwCOMBINEPOSTCONCAT);
        }
        if (resource->shadowWorldOrClump != NULL)
        {
            RwFrameRotate(((RwObject*)resource->shadowWorldOrClump)->parent, &axis, angle, rwCOMBINEPOSTCONCAT);
        }
    }
    for (i = 0; i < resource->entryCount; i++)
    {
        if (resource->entries[i] != NULL)
        {
            RwFrameRotate(resource->entries[i]->object.parent, &axis, angle, rwCOMBINEPOSTCONCAT);
        }
    }
    for (i = 0; i < resource->modelCount; i++)
    {
        if ((resource->models[i].type == 0) || (resource->models[i].type == FLDRC_MODEL_TYPE_GLOBAL_MODEL))
        {
            mdlRotate(resource->models[i].mdl, &axis, angle, rwCOMBINEPOSTCONCAT);
        }
        else if (resource->models[i].type == FLDRC_MODEL_TYPE_EFFECT)
        {
            RwV3d rotation;
            rotation.x = 0.0f;
            rotation.y = angle;
            rotation.z = 0.0f;
            mdlEffectSetEulerRotation(resource->models[i].effect, rotation.x, rotation.y, rotation.z);
        }
    }
}
#pragma pop
#pragma opt_dead_assignments reset
#pragma opt_loop_invariants reset

/* measured: FldRc_CloneRoom nd 319 -> 0; retain each indexed record base across clone calls. */
#pragma push
#pragma opt_loop_invariants on
/* Clones a field resource (clumps cloned, models cloned, effects copied), then rotates it by 90 x direction and
 * places it at `position`; NULL for a resource that is already a clone (flag 1). */
// FUN_001b5380
FldrcRes* FldRc_CloneRoom(FldrcRes* resource, const RwV3d* position, u16 direction)
{
    FldrcRes* copy;
    u32 i;
    u32 j;
    f32 angle;

    angle = 90.0f * (f32)direction;
    if (resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) {
        return NULL;
    }
    copy = RwCalloc(1, sizeof(*copy), rwMEMHINTDUR_GLOBAL);
    copy->flags = resource->flags | FLDRC_FLAG_ROOM_COPY;
    copy->majorId = resource->majorId;
    copy->minorId = resource->minorId;
    if (resource->primaryWorldOrClump != NULL) {
        copy->primaryWorldOrClump = RpClumpClone(resource->primaryWorldOrClump);
        copy->staticWorldOrBuckets = K_Clump_CreateBuckets(copy->primaryWorldOrClump);
    }
    if (resource->shadowWorldOrClump != NULL) {
        copy->shadowWorldOrClump = RpClumpClone(resource->shadowWorldOrClump);
    }
    copy->entryCount = resource->entryCount;
    for (i = 0; i < resource->entryCount; i++) {
        RpClump* entry = resource->entries[i];
        if (entry != NULL) {
            RpClump** dst = &copy->entries[i];
            *dst = RpClumpClone(entry);
            copy->entryRender[i] = K_Clump_CreateBuckets(*dst);
        }
    }
    copy->modelCount = resource->modelCount;
    for (j = 0; j < resource->modelCount; j++) {
        copy->models[j] = resource->models[j];
        if (resource->models[j].type == 0 || resource->models[j].type == FLDRC_MODEL_TYPE_GLOBAL_MODEL) {
            copy->models[j].mdl = mdlClone(resource->models[j].mdl);
        } else if (resource->models[j].type == FLDRC_MODEL_TYPE_EFFECT) {
            copy->models[j].effect = mdlEffectClone(resource->models[j].effect);
        }
    }
    copy->resourceSurfaceScale = resource->resourceSurfaceScale;
    FldRc_RotateY(copy, angle);
    FldRc_Translate(copy, position, angle);
    return copy;
}
#pragma pop

// FUN_001b5610
void FldRc_ScaleSurfaceProps(FldrcRes* resource, const f32* color)
{
    u32 i;
    ResrcModelFld* node;
    RpClump** entry;
    RpClump* model;

    node = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    if ((resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) != 0)
    {
        FldRc_ScaleWorldSurfaceProps((u32)resource->primaryWorldOrClump, color);
    }
    for (i = 0; i < resource->entryCount; i++)
    {
        entry = &resource->entries[i];
        FldRc_ScaleClumpSurfaceProps(*entry, color);
    }
    while (node != NULL)
    {
        model = mdlGetClump(node->mdl);
        FldRc_ScaleClumpSurfaceProps(model, color);
        node = (ResrcModelFld*)node->base.next;
    }
}

/* Scales the 'per3modelMatColor' material colours of the collision world and the entries by the RGBA colour and sets
 * every FLD model's colour to the colour x 255 (+ 0.5). */
// FUN_001b56f0
void FldRc_ScaleMaterialColors(FldrcRes* resource, const f32* color)
{
    u32 i;
    ResrcModelFld* node;
    RpClump** entry;
    RwRGBA rgba;
    Model* model;

    node = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    if ((resource->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD) != 0)
    {
        FldRc_ScaleWorldMaterialColors((u32)resource->primaryWorldOrClump, color);
    }
    for (i = 0; i < resource->entryCount; i++)
    {
        entry = &resource->entries[i];
        FldRc_ScaleClumpMaterialColors(*entry, color);
    }
    while (node != NULL)
    {
        rgba.r = (s32)(color[0] * 255.0f + 0.5f);
        rgba.g = (s32)(color[1] * 255.0f + 0.5f);
        rgba.b = (s32)(color[2] * 255.0f + 0.5f);
        rgba.a = (s32)(color[3] * 255.0f + 0.5f);
        model = node->mdl;
        mdlSetColor(model, &rgba);
        node = (ResrcModelFld*)node->base.next;
    }
}

// FUN_001b5850
void* K_Fldrc_UpdateFilterTask(KwlnTask* fldFilterTask)
{
    K_FldFilter_Main();

    return KWLNTASK_CONTINUE;
}

// FUN_001b5880
void K_Fldrc_DestroyFilterTask(KwlnTask* fldFilterTask)
{
    RwFree(fldFilterTask->workData);
}

// FUN_001b58b0
KwlnTask* K_Fldrc_CreateFilterTask(KwlnTask* parent)
{
    FldFilterWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(FldFilterWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent,
                          "field filter",
                          KWLN_PRIO_2D_DRAW_BEGIN_PLUS_1,
                          K_Fldrc_UpdateFilterTask,
                          K_Fldrc_DestroyFilterTask,
                          work);

    work->filterType = 1;
    work->alpha = 200;

    return task;
}

// FUN_001b5950
void K_Fldrc_SetFilterIndex(KwlnTask* task, s32 value)
{
    FldFilterWork* work;

    work = (FldFilterWork*)task->workData;
    work->filterIndex = value;
    fldFilterBeginTransition(value, work->filterType, work->duration);
}

// FUN_001b5990
void K_Fldrc_SetFilterType(KwlnTask* task, u32 value)
{
    FldFilterWork* work;

    work = (FldFilterWork*)task->workData;
    work->filterType = value;
    fldFilterBeginTransition(work->filterIndex, value, work->duration);
}

// FUN_001b59c0
void K_Fldrc_SetFilterDuration(KwlnTask* task, s32 value)
{
    FldFilterWork* work;

    work = (FldFilterWork*)task->workData;
    work->duration = value;
    fldFilterBeginTransition(work->filterIndex, work->filterType, value);
}

// FUN_001b5a00
void K_Fldrc_SetFilterAlpha(KwlnTask* task, u32 value)
{
    FldFilterWork* work;

    work = (FldFilterWork*)task->workData;
    work->alpha = value;
    K_FldFilter_SetAlpha(value);
}
// FUN_001b5a30
void K_Fldrc_EnsureMaterialColorBackup(RpMaterial* material)
{
    u32 value;
    u32 packed;

    if (FUN_001a64f0(material, "per3modelMatColor") == 0)
    {
        packed = (u32)material->color.a << 24 |
                 (u32)material->color.r << 16 |
                 (u32)material->color.g << 8 |
                 (u32)material->color.b;
        value = FUN_0048ee70(material, "per3modelMatColor", 1, 1);
        value = FUN_0048eed0(material, value);
        FUN_0048efa0(value, 0, packed);
    }
}



// FUN_001b5ae0
void K_Fldrc_SetMaterialColorUserData(u32 value, const u8* rgba)
{
    u32 target;
    u32 color;
    u32 packed;

    target = K_Misc_FindMaterialUserDataByName(value, "per3modelMatColor");
    color = (u32)rgba[3] << 24;
    color |= (u32)rgba[0] << 16;
    packed = ((u32)rgba[1] << 8) | color;
    FUN_0048efa0(target, 0, (u32)rgba[2] | packed);
}

/* Material callback; on first use stores the material's colour packed in a 'per3modelMatColor' int user-data array,
 * then sets the colour to that base times the RGBA scale (clamped to 255). */
// FUN_001b5b50
RpMaterial* FldRc_ScaleMaterialColor(RpMaterial* material, const f32* scale)
{
    u32 mode;
    u32 value;
    RwInt32 dataIndex;
    RpUserDataArray* userData;
    u32 packed;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    RwRGBA rgba;

    if (K_Clump_MatUsrDataHasData(material, "per3modelMatColor") == 0)
    {
        packed = (u32)material->color.a << 24 |
                 (u32)material->color.r << 16 |
                 (u32)material->color.g << 8 |
                 (u32)material->color.b;
        dataIndex = RpMaterialAddUserDataArray(material, "per3modelMatColor", rpINTUSERDATA, 1);
        userData = RpMaterialGetUserDataArray(material, dataIndex);
        RpUserDataArraySetInt(userData, 0, packed);
    }
    mode = K_Clump_MatUsrDataHasData(material, "per3modelMatColor");
    if (mode == 1)
    {
        value = K_Clump_MatUsrDataGetInt(material, "per3modelMatColor");
        r = (s32)((f32)((value >> 16) & 0xff) * scale[0]);
        g = (s32)((f32)((value >> 8) & 0xff) * scale[1]);
        b = (s32)((f32)(value & 0xff) * scale[2]);
        a = (s32)((f32)((value >> 24) & 0xff) * scale[3]);
        if (r > 0xff) r = 0xff;
        rgba.r = (u8)r;
        if (g > 0xff) g = 0xff;
        rgba.g = (u8)g;
        if (b > 0xff) b = 0xff;
        rgba.b = (u8)b;
        if (a > 0xff) a = 0xff;
        rgba.a = (u8)a;
        material->color = rgba;
    }
    return material;
}

// FUN_001B5DF0
void *FldRc_ScaleAtomicMaterialColors(void *object, void *data)
{
    u8 *atomic = object;
    FUN_004932c0(((FldRcAtomic *)atomic)->geometry, FldRc_ScaleMaterialColor, data);
    return object;
}

// FUN_001b5e30
void FldRc_ScaleClumpMaterialColors(RpClump* clump, const void* scale)
{
    RpClumpForAllAtomics(clump, (void (*)())FldRc_ScaleAtomicMaterialColors, scale);
}

// FUN_001b5e60
void FldRc_ScaleWorldMaterialColors(u32 color, const void* scale)
{
    FUN_0049a7c0(color, (void (*)())FldRc_ScaleMaterialColor, scale);
}

/* Material callback; on first use stores the three floats at +0x0c in a 'per3modelMatProp' user-data array, then sets
 * them to base x the surface-scale triple (clamped to 1.0). */
// FUN_001b5e90
void* FldRc_ScaleMaterialSurfaceProps(FldrcLightParam* value, const f32* scale)
{
    u32 created;
    u32 target;
    RwV3d* base;
    RwV3d out;

    if (FUN_001a64f0(value, "per3modelMatProp") == 0)
    {
        base = &value->surfaceProps;
        created = FUN_0048eed0(
            value,
            FUN_0048ee70(value, "per3modelMatProp", 2, 3));
        FUN_0048efc0(created, 0, base->x);
        FUN_0048efc0(created, 1, base->y);
        FUN_0048efc0(created, 2, base->z);
    }
    target = K_Misc_FindMaterialUserDataByName(value, "per3modelMatProp");
    if (target != 0)
    {
        out.x = FUN_0048ef60(target, 0);
        out.y = FUN_0048ef60(target, 1);
        out.z = FUN_0048ef60(target, 2);
        out.x = out.x * scale[0];
        out.y = out.y * scale[1];
        out.z = out.z * scale[2];
        if (out.x > 1.0f) out.x = 1.0f;
        if (out.y > 1.0f) out.y = 1.0f;
        if (out.z > 1.0f) out.z = 1.0f;
        value->surfaceProps = out;
    }
    return value;
}

// FUN_001B6060
void *FldRc_ScaleAtomicSurfaceProps(void *object, void *data)
{
    u8 *atomic = object;
    FUN_004932c0(((FldRcAtomic *)atomic)->geometry, FldRc_ScaleMaterialSurfaceProps, data);
    return object;
}

// FUN_001b60a0
void FldRc_ScaleClumpSurfaceProps(RpClump* clump, const void* scale)
{
    RpClumpForAllAtomics(clump, (void (*)())FldRc_ScaleAtomicSurfaceProps, scale);
}

// FUN_001b60d0
void FldRc_ScaleWorldSurfaceProps(u32 value, const void* scale)
{
    FUN_0049a7c0(value, (void (*)())FldRc_ScaleMaterialSurfaceProps, scale);
}
// FUN_001b6100
HCdvd* K_Fldrc_RequestEnv(s32 altMinorId)
{
    char path[128];
    HCdvd* request;
    s32 current;

    if (gMtScene->fldMajorId == FLD_MAJOR_NONE)
    {
        return NULL;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, sFieldEnvFEnvPathFmt, gMtScene->fldMajorId, altMinorId);
        current = (s32)gMtScene->fldMajorId;
        if (current >= 0x33 && current < 0x3b)
        {
            sprintf(path, sFieldEnvFEnvPathFmt, current - 0x1e, 0);
        }
        if (H_Cdvd_FileExists(path) == 0)
        {
            request = NULL;
        }
        else
        {
            request = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        request = (HCdvd*)1; /* Read the cached file instead of a disc request. */
    }
    return request;
}

/* Applies the .ENV record of the field being loaded: from the finished request when the field pack was read from the disc, otherwise from the cached file
 * of the current field (the dungeon floors 0x33-0x3A use the record of the floor 0x1E lower). Returns 0 while the request is still loading. */
// FUN_001b61f0
u32 K_Fldrc_ApplyEnv(HCdvd* request, s32 archiveEntry)
{
    u32 fileSize;
    char path[76];
    void* file;
    s32 current;

    if (request == NULL)
    {
        return 1;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            fldrc_apply_field_config(request->request.fileMemory);
            H_Cdvd_Destroy(request);
            return 1;
        }
    }
    else
    {
        sprintf(path, "field/pack/f%03d_%03d.ENV", gMtScene->fldMajorId, archiveEntry);
        current = gMtScene->fldMajorId;
        if (current >= 0x33 && current <= 0x3A)
        {
            sprintf(path, "field/pack/f%03d_%03d.ENV", current - 0x1E, 0);
        }
        file = H_Cdvd_CacheFindFile(path, &fileSize);
        if (file != NULL)
        {
            fldrc_apply_field_config(file);
        }
        return 1;
    }
    return 0;
}
/* The alternate minor id of a field: MINORID itself, or MINORID plus 100 to 700 for the time of day (0 to 8) and, in the daytime, the date (spring, summer,
 * autumn and winter ranges), unless the field has no variant for it (the listed major/minor pairs keep MINORID, some fields return fixed ids). The two
 * calendar calls at the top are kept; their results are not used. */
// FUN_001b6eb0
s32 K_Fldrc_GetAltMinorId(u16 majorId, u16 minorId)
{
    u8 time;
    s32 result;

    result = minorId;
    clndGetCurrentMonth();
    clndGetCurrentDay();
    time = datGetTime();
    if (majorId == FLD_MAJOR_HOSPITAL && minorId == 6)
    {
        return minorId;
    }
    if (majorId == FLD_MAJOR_CITY && time == CALENDAR_TIME_EVENING)
    {
        return 0xC9;
    }
    if (majorId == FLD_MAJOR_CITY)
    {
        return 1;
    }
    if (((majorId >= 0x14 && majorId <= 0x1C) || (majorId >= 0x28 && majorId <= 0x30)) && minorId >= 0x32)
    {
        return minorId;
    }
    if (majorId == FLD_MAJOR_FOREST && minorId == 1 && time == CALENDAR_TIME_EVENING)
    {
        return 0xC9;
    }
    if (K_Scene_IsDarkHourField() == 1)
    {
        return minorId;
    }
    if (majorId >= 0xC8)
    {
        return minorId;
    }
    switch (time)
    {
    case CALENDAR_TIME_EARLY_MORNING:
    case CALENDAR_TIME_MORNING:
    case CALENDAR_TIME_LUNCH:
    case CALENDAR_TIME_AFTERNOON:
        if (clndIsDateInRange(CALENDAR_MONTH_MARCH, 1, CALENDAR_MONTH_MARCH, 5) != 1 && clndIsDateInRange(CALENDAR_MONTH_APRIL, 5, CALENDAR_MONTH_APRIL, 0x1A) != 1)
        {
            if (clndIsDateInRange(CALENDAR_MONTH_APRIL, 0x1B, CALENDAR_MONTH_SEPTEMBER, 0x16) == 1)
            {
                result += 500;
                if (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_PHOTOGRAPHY_CLUB)
                {
                    result = minorId + 100;
                }
            }
            else if (clndIsDateInRange(CALENDAR_MONTH_SEPTEMBER, 0x17, CALENDAR_MONTH_DECEMBER, 3) == 1)
            {
                result += 600;
            }
            else if (clndIsDateInRange(CALENDAR_MONTH_DECEMBER, 4, CALENDAR_MONTH_DECEMBER, 0x1F) == 1 || clndIsDateInRange(CALENDAR_MONTH_JANUARY, 1, CALENDAR_MONTH_FEBRUARY, 0x1C) == 1)
            {
                result += 700;
            }
        }
        if (((majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_HALLWAY_2F) || (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_ROOFTOP) || (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_HALLWAY_1F) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_FACULTY_OFFICE) || (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_SPEECH_ROOM) || (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_CLASSROOM_UNUSED) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_YOUR_ROOM) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_2F) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_3F) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_4F) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_MEETING_ROOM) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_5F) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_VACANT_ROOM_14) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_VACANT_ROOM_15) || majorId == FLD_MAJOR_PAULOWNIA_MALL ||
             (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_FAST_FOOD) || (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_MALL_04) || (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_RAMEN) ||
             (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_MALL_06) || (majorId == FLD_MAJOR_STATION && minorId == FLD_MINOR_STATION_OUTSKIRTS_02) || (majorId == FLD_MAJOR_GODAIGO && minorId == FLD_MINOR_GODAIGO_FLOOR_1) ||
             (majorId == FLD_MAJOR_HOSPITAL && minorId == 1) || (majorId == 0x10 && minorId == 4) || (majorId == 0x10 && minorId == 5)) &&
            (clndIsDateInRange(CALENDAR_MONTH_APRIL, 0x1B, CALENDAR_MONTH_DECEMBER, 0x1F) == 1 || clndIsDateInRange(CALENDAR_MONTH_JANUARY, 1, CALENDAR_MONTH_FEBRUARY, 0x1C) == 1))
        {
            result = minorId;
        }
        break;
    case CALENDAR_TIME_AFTER_SCHOOL:
        result += 100;
        if ((majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_VACANT_ROOM_14) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_VACANT_ROOM_15) || majorId == FLD_MAJOR_PAULOWNIA_MALL ||
            (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_FAST_FOOD) || (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_MALL_04) || (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_RAMEN) ||
            (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_MALL_06))
        {
            result = minorId;
        }
        break;
    case CALENDAR_TIME_EVENING:
    case CALENDAR_TIME_LATE_NIGHT:
        result += 200;
        if (majorId == FLD_MAJOR_PAULOWNIA_MALL)
        {
            result = minorId;
        }
        break;
    case CALENDAR_TIME_SOUCHOU:
        result += 400;
        break;
    case CALENDAR_TIME_DARK_HOUR:
        result += 300;
        break;
    }
    if ((majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_CLASSROOM_UNUSED) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_AEGIS_ROOM) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_MITSURU_ROOM) ||
        (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_YUKARI_ROOM) || (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_FUUKA_ROOM) || (majorId == FLD_MAJOR_PAULOWNIA_MALL && minorId == FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM) ||
        (majorId == FLD_MAJOR_STRIP_MALL && minorId == FLD_MINOR_STRIP_MALL_RAMEN) || (majorId == 0x10 && minorId == 4) || (majorId == 0x10 && minorId == 5))
    {
        result = minorId;
    }
    if (majorId == FLD_MAJOR_ANSWER_DORM)
    {
        result = minorId + 200;
        if (datGetFlag(FLG_ANSWER_DNG07_DORM_VARIANT) != 0)
        {
            result = minorId + 300;
        }
    }
    if (majorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL)
    {
        result = minorId;
    }
    if (majorId == FLD_MAJOR_ABYSS_OF_TIME)
    {
        result = minorId;
    }
    return result;
}
/* Update of the everyday script task: state 0 waits for the script file ('field/script/everyday.bf') to load and
 * starts it (scrCreateTaskFromHeader, procedure 0), state 1 waits for that script task to end, state 2 stops. */
// FUN_001b75e0
void* K_Fldrc_UpdateEverydayScriptTask(KwlnTask* task)
{
    FldrcScriptLoadWork* work;

    work = (FldrcScriptLoadWork*)task->workData;
    switch (work->state)
    {
    case 0:
        if (H_Cdvd_IsFileLoaded(work->request) != 0)
        {
            work->scrTask = (KwlnTask*)scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, work->request->request.fileMemory, 0);
            work->state++;
        }
        break;
    case 1:
        if (kwlnTaskExists(work->scrTask) != 1)
        {
            work->state++;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001b76b0
void K_Fldrc_DestroyEverydayScriptTask(KwlnTask* task)
{
    H_Cdvd_Destroy(((FldrcScriptLoadWork*)task->workData)->request);
    RwFree(task->workData);
}

// FUN_001b7700
KwlnTask* K_Fldrc_CreateEverydayScriptTask(KwlnTask* parent)
{
    KwlnTask* task;
    FldrcScriptLoadWork* work;

    work = (FldrcScriptLoadWork*)RwCalloc(1, sizeof(FldrcScriptLoadWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, sEverydayScriptTaskName,
                                          K_Fldrc_UpdateEverydayScriptTask, K_Fldrc_DestroyEverydayScriptTask, work);
    work->request = (HCdvd*)H_Cdvd_Request(sFieldScriptEverydayBfPath, 0);
    return task;
}
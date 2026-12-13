#ifndef K_FLDRC_H
#define K_FLDRC_H

#include "Utils.h"

#include "rw/rwcore.h"

struct HSfdAsyncEntry;
typedef struct HCdvd HCdvd;
typedef struct KwlnTask KwlnTask;

// 24 bytes. Model or effect owned by a field resource set
typedef struct FldrcModelRec
{
    u16 type;     // 0x00. 0 and 2: model, 1: effect
    u16 flags;       // 0x02. Bit 0 pauses the default animation
    u16 resourceId;      // 0x04. per3FieldObjectResid
    u16 pad_0006;
    struct RwFrame* frame; // 0x08
    struct Model* mdl;    // 0x0c. Model (types 0 and 2)
    void* effect;         // 0x10. Effect object (type 1)
    void* effectSource;   // 0x14. HCdvd request or effect bytes from the archive
} FldrcModelRec;
typedef char FldrcModelRecSizeCheck[(sizeof(FldrcModelRec) == 0x18) ? 1 : -1];

// Archive payload of a field resource set (partial)
typedef struct FldrcPayload
{
    char path[0x80];
    HCdvd* request; // 0x80. Pending read, NULL when none
    struct HSfdAsyncEntry* textureReader;    // 0x84
    u32 pad_0088;                          // 0x88
    u32 worldCount;                           // 0x8c
    struct HSfdAsyncEntry* worldReaders[2];   // 0x90
    u32 clumpCount;                           // 0x98
    struct HSfdAsyncEntry* clumpReaders[32];  // 0x9c
    struct HSfdAsyncEntry* animationReader;  // 0x11c
    struct KSceneListNode* sceneList; // 0x120
} FldrcPayload;
typedef char FldrcPayloadSizeCheck[(sizeof(FldrcPayload) == 0x124) ? 1 : -1];

// 512 bytes. Field lighting/configuration record stored in a field pack.
typedef struct FldrcFieldConfig
{
    u32 magic;
    u32 version;                // 0x04
    u8 field08[8];              // 0x08
    f32 fogPlane;               // 0x10
    f32 nearPlane;              // 0x14
    f32 farPlane;               // 0x18
    RwRGBAReal color1c;         // 0x1c
    RwRGBAReal color2c;         // 0x2c
    u8 pad_003c[4];
    RwMatrix matrix40;          // 0x40
    RwRGBAReal ambient80;       // 0x80
    RwRGBAReal directional90;   // 0x90
    RwMatrix lightMatrixA0;     // 0xa0
    RwRGBAReal secondDirColor; // 0xe0
    RwMatrix lightMatrix2F0;    // 0xf0
    RwV3d resourceSurfaceScale;        // 0x130. Scale of the resource's material surface properties (floats, not a colour)
    RwRGBAReal modelAmbient;    // 0x13c
    RwRGBAReal modelDirectional; // 0x14c
    u8 pad_015c[4];
    RwMatrix modelMatrix;       // 0x160
    RwRGBAReal modelSecondDirColor; // 0x1a0
    RwMatrix modelMatrix2;      // 0x1b0
    RwV3d modelSurfaceScale;           // 0x1f0. Scale of the model atomics' material surface properties (floats, not a colour)
    u8 tint[3];                 // 0x1fc
    u8 tintFlag;                // 0x1ff. 0xff: use the tint as the clear color
} FldrcFieldConfig;
typedef char FldrcFieldConfigSizeCheck[(sizeof(FldrcFieldConfig) == 0x200) ? 1 : -1];

// Field resource set loaded from a field pack.
typedef struct FldrcRes
{
    u32 flags;            // 0x00. See FLDFRAME_COLLIS_FLAG_*
    s16 majorId;          // 0x04
    s16 minorId;          // 0x06
    void* primaryWorldOrClump; // 0x08. Dynamic field collision world, or the clump of the clump path (destroyed by representation); falls back to staticWorldOrBuckets (FLDRC_FLAG_COLLISION_FALLBACK)
    void* staticWorldOrBuckets;// 0x0c. Static collision tree: a world, or the buckets created for the cloned clumps. Keep the void* ABI
    void* shadowWorldOrClump;// 0x10. Collision world or clump whose materials carry the 'per3ShadowCollis' user data (FldRc_PollPayloadReaders routes it here instead of staticWorldOrBuckets / primaryWorldOrClump); the shadow pipe reads it through both representations
    u32 entryCount;       // 0x14
    struct RpClump* entries[32]; // 0x18. Loaded or cloned clumps
    void* entryRender[32]; // 0x98. Render data of each entry
    u32 modelCount;       // 0x118
    FldrcModelRec models[96]; // 0x11c
    void* curve;          // 0xa1c
    RwV3d resourceSurfaceScale;         // 0xa20. Copy of FldrcFieldConfig::resourceSurfaceScale (the scale FldRc_ScaleSurfaceProps applies to the resource's surface properties)
    RwV3d modelSurfaceScale;         // 0xa2c. Copy of FldrcFieldConfig::modelSurfaceScale, the value FldRc_ScaleAtomicSurfaceProps uses directly: a copy, not a second application
    HCdvd* hbnRequest;    // 0xa38. Field hit/light archive request
    struct HbnHeader* hbnBuffer;      // 0xa3c. Loaded .HBN payload
    FldrcPayload* payload; // 0xa40
    HCdvd* fbnRequest;    // 0xa44. Field data archive request
    void* fbnBuffer;      // 0xa48. Cached .FBN payload
} FldrcRes;
typedef char FldrcResSizeCheck[(sizeof(FldrcRes) == 0xa4c) ? 1 : -1];

/* The field resource set kept across dungeon floors: k_fldrc saves rcRes[0..8] here while a dungeon field loads and restores it on
 * reload; the dungeon exit and the scene teardown destroy every non-null slot. k_event clears all 16 slots (0x40 bytes) per map. */
extern FldrcRes* gFldDungeonRcRes[16];      // 0086bdc0

void K_Fldrc_RequestArchives();
void K_Fldrc_DestroyArchives(void);
void K_Fldrc_RequestFldPac(s16 majorId, s16 minorId);
u32 K_Fldrc_IsFldPacLoaded(void);
HCdvd* K_Fldrc_GetFldPacCdvd(void);
void K_Fldrc_DestroyFldPac(void);
void K_Fldrc_RequestFldFpc(s16 majorId, s16 minorId);
void K_Fldrc_DestroyFldFpc();
void K_Fldrc_QueueFieldResources(s16 majorId, s16 minorId);
/* The alternate minor id of a field (MINORID plus a time of day / season offset); the scene loader takes it as the scene's minor id. */
s32 K_Fldrc_GetAltMinorId(u16 majorId, u16 minorId);

u32 K_Fldrc_Init(void);
void K_Fldrc_DrawOpaque(RwCamera* camera, FldrcRes* resource);
/* For an already cached .ENV, the request is the sentinel (HCdvd*)1. */
HCdvd* K_Fldrc_RequestEnv(s32 altMinorId);
/* Applies the .ENV record of the field being loaded; 0 while the request is still loading. */
u32 K_Fldrc_ApplyEnv(HCdvd* request, s32 archiveEntry);

struct RwCamera;
void K_Fldrc_DrawTransparent(struct RwCamera* camera, FldrcRes* field);

u32 FldRc_IsPayloadLoaded(FldrcRes* resource);
void FldRc_QueuePackChunks(FldrcRes* resource);
u32 FldRc_PollPayloadReaders(FldrcRes* resource);
void FldRc_CreateObjectModels(FldrcRes* resource);
u32 FldRc_FinishModelLoad(FldrcRes* resource);
void* FldRc_FindObjectFrame(FldrcRes* res, u32 wanted, u32* hasOverlay);
FldrcRes* FldRc_CloneRoom(FldrcRes* resource, const RwV3d* position, u16 direction);

KwlnTask* K_Fldrc_CreateFilterTask(KwlnTask* parent);
struct RpMaterial;
void K_Fldrc_EnsureMaterialColorBackup(struct RpMaterial* material);
KwlnTask* K_Fldrc_CreateEverydayScriptTask(KwlnTask* parent);
u32 K_Fldrc_ArePacksLoaded(void);


/* Warning thresholds only; older layouts are still read. */
#define HBN_HIT_OLD_VERSION_CUTOFF 0x10003
#define FLDRC_ENV_OLD_VERSION_CUTOFF 0x10004

/* The field's HBN effect table: a version word, then a count per record kind (the records follow in this order). */
/* The record-size words exist only from the version that adds the count: pointExtendedRecordSize needs version >= 0x10001,
 * lightExtendedRecordSize >= 0x10002, pointLateRecordSize / pointFinalRecordSize >= 0x10003 (older headers are shorter). */
typedef struct HbnHeader
{
    u32 magic;        // 0x00. 0x45678901
    u32 version;            // 0x04. 0x10000..0x10003
    u32 lightCount;         // 0x08
    u32 lightRecordSize;  // 0x0c. Size of one record
    u32 pointCount;         // 0x10
    u32 pointRecordSize;  // 0x14. Size of one record
    u32 pointAltCount;      // 0x18
    u32 pointAltRecordSize;  // 0x1c. Size of one record
    u32 pointExtraCount;    // 0x20
    u32 pointExtraRecordSize;  // 0x24. Size of one record
    u32 pointExtendedCount; // 0x28. Version >= 0x10001
    u32 pointExtendedRecordSize;  // 0x2c. Size of one record
    u32 lightExtendedCount; // 0x30. Version >= 0x10002
    u32 lightExtendedRecordSize;  // 0x34. Size of one record
    u32 pointLateCount;     // 0x38. Version >= 0x10003
    u32 pointLateRecordSize;  // 0x3c. Size of one record
    u32 pointFinalCount;    // 0x40. Version >= 0x10003
    u32 pointFinalRecordSize;  // 0x44. Size of one record
} HbnHeader;
// 0x20 bytes
typedef struct HbnLight
{
    u16 id;          // 0x00. Low 10 bits: resource slot
    u16 parameter;   // 0x02
    RwRGBA color;    // 0x04
    RwV3d position;  // 0x08
    f32 first;       // 0x14
    f32 second;      // 0x18
    f32 third;       // 0x1c
} HbnLight;
// 0x14 bytes
typedef struct HbnPoint
{
    u16 id;          // 0x00. Low 10 bits: resource slot
    u16 pad_0002;  // 0x02
    RwV3d position;  // 0x04
    f32 radius;      // 0x10
} HbnPoint;

void FldRc_Destroy(FldrcRes* resource);
void FldRc_ScaleMaterialColors(FldrcRes* resource, const f32* color);
void K_Fldrc_SetMaterialColorUserData(u32 value, const u8* rgba);

void K_Fldrc_SetFilterIndex(KwlnTask* task, s32 value);
void K_Fldrc_SetFilterType(KwlnTask* task, u32 value);
void K_Fldrc_SetFilterDuration(KwlnTask* task, s32 value);
void K_Fldrc_SetFilterAlpha(KwlnTask* task, u32 value);

/* The global fobj path, as opposed to a model under the current field major. */
enum FldrcModelType {
    FLDRC_MODEL_TYPE_EFFECT = 1,
    FLDRC_MODEL_TYPE_GLOBAL_MODEL = 2,
};

/* FldrcRes.flags: select the world (static 0x80000000, shadow collision 0x40000000) for camera and light attachment during opaque and transparent drawing.
 * They are FldrcRes bits: the CollisCtl flags COLLISCTL_FLAG_DEBUGDRAW / GROUNDSNAP only share their values. */
#define FLDRC_FLAG_RENDER_SHADOW 0x40000000
#define FLDRC_FLAG_RENDER_STATIC 0x80000000u
#define FLDRC_FLAG_COLLISION_FALLBACK 0x20000000
#define FLDRC_FLAG_ROOM_COPY 0x2

#endif
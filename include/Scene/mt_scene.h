#ifndef MT_SCENE_H
#define MT_SCENE_H

#include "Utils.h"
#include "rw/rwplcore.h"

#define MTSCENE_FLAG_CACHE (1 << 0) // 0x01
#define MTSCENE_FLAG_FIELD_VARIANT_CHANGED (1 << 1) // 0x02
#define MTSCENE_FLAG_ALT_MINOR_CHANGED (1 << 2) // 0x04
#define MTSCENE_FLAG_USE_FIRST_RC_IDS 0x80000000u // Provisional name: Only the scene ID copy reads this bit; its writer is unknown.

/* The ease mode of a timed resource move / rotate (Resrc::moveFlag and rotMode, the last argument of MT_Scene_BeginResTimedMoveById / BeginResRotate /
 * BeginResRotateById): 0 interpolates linearly, 1..5 go through MT_Scene_EvalEasing, i.e. row `mode` of the retail easing table 0x006a2af0
 * (four floats per row, read as the two inner control points of a cubic Bezier: MT_Scene_SampleCurve takes the Y of the points (0, 0), (x, z), (y, w), (1, 1),
 * so only the (z, w) pair of a row matters). w4-kos, reviewed: LINEAR is high; the curve rows stay numbered because their shapes are only partly
 * established: row 1 and row 2 both have Y controls (0, 1) (the same ease-in-out), row 3 (0.14, 0.75) is a milder S, rows 4 and 5 are zero in the
 * file (the editor rewrites them at run time, MT_Scene_SetEaseCurve). The proposal called row 2 linear: it is not. */
typedef enum MtSceneEaseMode {
    MT_SCENE_EASE_LINEAR = 0,
    MT_SCENE_EASE_CURVE_1 = 1,  /* medium: an ease-in-out (slow start, slow end) */
    MT_SCENE_EASE_CURVE_2 = 2,
    MT_SCENE_EASE_CURVE_3 = 3,
    MT_SCENE_EASE_CURVE_4 = 4,
    MT_SCENE_EASE_CURVE_5 = 5,
    MT_SCENE_EASE_COUNT = 6     /* MT_Scene_EvalEasing asserts easeMode < 6 */
} MtSceneEaseMode;

typedef struct ResrcManager ResrcManager;
typedef struct Resrc Resrc;
typedef struct HCdvd HCdvd;
typedef struct KwlnTask KwlnTask;
typedef struct Model Model;

/* Scene transform builders shared by the scene, event and resource units. */
/* $a0 is the hidden result pointer: 003b7a78 copies the local matrix into it.
 * The block initializers at 003b7460 and 003bb620 then copy that result (003bb6c8). */
RwMatrix MT_Scene_BuildResMatrix(RwV3d *position, RwV3d *rotation);
void MT_Scene_ApplyResTransform(Resrc *res, RwV3d *position, RwV3d *rotation, RwV3d *scaleIn);
void MT_Scene_WrapAngles(float *angles);
void MT_Scene_MatrixToPlacement(const RwMatrix* matrix, RwV3d* rotation, RwV3d* position);

// 40 bytes
typedef struct
{
    s32 fldMajorId;           // 0x00
    s32 fldMinorId;           // 0x04
    ResrcManager* resManager; // 0x08
    u32 flags;                // 0x0c
    HCdvd* envCmrRequest;           // 0x10. The field's pending environment request (K_Fldrc_RequestEnv, applied by K_Fldrc_ApplyEnv), then reused for its .CMR camera file request (K_FldCamera_RequestCmr, read by K_FldCamera_ReadCmr)
    s16 fieldVariant;               // 0x14. Set by MT_Scene_SetFieldVariant (a change while loaded sets flags bit 1 and rcLoadState 30, i.e. a reload); runtime: selects the field pack variant (retail: 0 after a load from the title)
    s16 altMinorId;           // 0x16. Alternate minor id: starts as fldMinorId in MT_Scene_Load, MT_Scene_SetAltMinorId overwrites it with FldRootWork.altMinorId; the key K_Fldrc_Init gives K_Fldrc_RequestEnv for the environment file
    u32 shouldSortChars;      // 0x18
    u32 shouldSortNpcs;       // 0x1c
    KwlnTask* sceneMngTask;   // 0x20
    KwlnTask* fldFilterTask;  // 0x24
    u8 pad_0028[8];             // 0x28
    f32 shakeOffset[2];       // 0x30. Current screen-shake offset
    u32 shakeReserved38;     // Reset with the offset
    u32 shakeReserved3c;     // Reset with the offset
    u8 unk_40[0x70];          // 0x40
} MtScene;
typedef char MtScene_sizeof[(sizeof(MtScene) == 0xb0) ? 1 : -1];

extern MtScene gMtSceneData;
extern MtScene* gMtScene;

void MT_Scene_Load(s32 fldMajorId, s32 fldMinorId);
u32 MT_Scene_TryLoadFinish(void);
void MT_Scene_Destroy(void);
MtScene* MT_Scene_GetScene(void);

Resrc* MT_Scene_GetRes(u16 resTypeId);
Resrc* MT_Scene_GetResListHead(u32 resType);
Resrc* MT_Scene_GetResTail(u32 resType);
u32 MT_Scene_GetTotalResInList(u32 resType);
u16 MT_Scene_CreateResModelChar(u16 resId, u16 shadowParam, Model* mdl);
u16 MT_Scene_CreateResLightChar(u16 resId);
u16 MT_Scene_CreateResLightNpc(u16 resId);
u16 MT_Scene_CreateResModelFld(u16 resId, Model* mdl);
typedef struct FldrcRes FldrcRes;
u16 MT_Scene_CreateResFld(u16 resId, FldrcRes* data);
u32 MT_Scene_SetResPaused(Resrc* res, int enabled);
u32 MT_Scene_SetResPausedById(u16 resTypeId, int enabled);
s32 MT_Scene_IsResEnabled(Resrc* res);
ResrcManager* MT_Scene_GetResManager(void);
u16 MT_Scene_CreateResType07(u16 resId);
void MT_Scene_SetResPlacement(u16 resId, RwV3d* position, RwV3d* rotation);
void MT_Scene_OffsetPointByRotation(f32* input, f32 scale, f32 angleX, f32 angleY,
                                    f32 angleZ, f32* output);
u16 MT_Scene_CreateResModelCharDefault(u16 resId, Model* mdl);
u16 MT_Scene_CreateResModelUnk(u16 resId, Model* mdl);
u32 MT_Scene_BeginResTimedMoveById(u16 resId, RwV3d* target, u32 frames, s8 easeMode);
u16 MT_Scene_CreateResType08(u16 resId);
void* comuTimerStepRunPendingEventThenField2(KwlnTask* task);
void* comuTimerStepRunSecondEvent(KwlnTask* task);
void* comuTimerStepLateNightEnterYourRoom(KwlnTask* task);
u16 MT_Scene_CreateResFldHit(u16 resId, RwV3d* center, f32 extentX, f32 extentY, f32 extentZ, RwRGBA color);
u16 MT_Scene_CreateResType15(u16 resId, RwV3d* vec, f32 value);
u16 MT_Scene_CreateResType16(u16 resId, RwV3d* vec, f32 value);
u16 MT_Scene_CreateResType17(u16 resId, RwV3d* vec, f32 value);
u16 MT_Scene_CreateResType18(u32 resId, RwV3d* vec, f32 value);
u16 MT_Scene_CreateResType11(u16 resId, void* handle);
void MT_Scene_SetFieldVariant(s16 value);
void MT_Scene_SetAltMinorId(short altMinorId);
u16 MT_Scene_CreateResType21(u16 resId, RwV3d* center, f32 extentX, f32 extentY, f32 extentZ, RwRGBA color);
u16 MT_Scene_CreateResType14(u32 resId, RwV3d* vec, f32 value);
u16 MT_Scene_CreateResType19(u32 resId, RwV3d* vec, f32 value);
u16 MT_Scene_CreateResType20(u32 resId, u32 state, f32 value, RwMatrix* matrix, RwV3d* vec, f32 value118, f32 value11c);
u32 MT_Scene_BeginResMoveById(u16 resId, RwV3d* target, f32 speed);
u32 MT_Scene_CopyResPosition(u16 dstResId, u16 srcResId);
void MT_Scene_SkipAllResFrames(u32 value);
extern const RwV3d gMtSceneXAxis; // 006a2a60
extern const RwV3d gMtSceneYAxis; // 006a2a70
extern const RwV3d gMtSceneZAxis; // 006a2a80
extern const u8* const sFieldFloorMaterialByArea[]; // 0067ef00

u16 MT_Scene_CreateResModelNpc(u16 resId, u16 shadowParam, Model* mdl);

#endif
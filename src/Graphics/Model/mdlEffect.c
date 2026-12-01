#include "h_pad.h"
#include "Scene/mt_scene.h"
#include "PackedRgba.h"
#include "h_dbprt.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "rw/rwResourceStream.h"
#include "rw/rtquat.h"
#include "Graphics/Model/mdlFile.h"
#include "include_asm.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlFldCharIds.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datUnit.h"
#include "Battle/btlVoice.h"
#include "Battle/btlCamera.h"
#include "Battle/btlMain.h"
#include "Battle/battle.h"
#include "Battle/btlUnit.h"
#include "temporary.h"
#include "Graphics/primitive.h"
#include "libm.h"
#include "Graphics/Effect/effMisc.h"
#include "member_access.h"
#include "Graphics/Model/mdlEffect.h"
#include "Graphics/Model/mdlEffectTypes.h"
#include "Graphics/Model/mdlEffectCallees.h"
#include "rw/std/math.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "particle_spawn_internal.h"
#include "mdl_effect_emitter_internal.h"
#include "polygon_thunder_internal.h"
#include "polygon_track_internal.h"
#include "polygon_flash_internal.h"
#include "Script/scrTraceCode.h"
#include "rw/rpworld.h"
#include "rw/rpptank.h"
#include "rw/rwplugin.h"

extern f32 sqrtf(f32 value);
extern f32 fabsf(f32 value);
#pragma intrinsic fabsf
#define MODEL_PATH "model/"


/* ---- Recovered range 0x31D600-0x357DC0 (Ghidra reference) ---- */
typedef int (*code)(...);
/* One row of a 24-byte per-kind table (ring, line nova; row 0 of each table is empty): the kind's reset hook, the child
 * constructor, the child release, the per-frame advance, the update that only runs once the instance is active, and the
 * byte size of the parameter block the instance copies. */
typedef struct MdlTypeDispatch {
    code setup;
    code create;
    code release;
    code advance;
    code update;
    s32 allocationSize;
} MdlTypeDispatch;
/* One row of a 28-byte per-kind table (flash quad, wind, kind block; row 0 of each is empty): the same columns as MdlTypeDispatch,
 * with the clone-from-record constructor (NULL: build the child again from the parameters) before the advance. */
typedef struct MdlExtendedDispatch {
    code setup;
    code create;
    code release;
    code cloneFromRecord;
    code advance;
    code update;
    u32 allocationSize;
} MdlExtendedDispatch;
typedef void (*MdlScalarScaleCallback)(u32 object, f32 scale);
typedef struct MdlDispatch13 {
    code callbacks[10];
    MdlScalarScaleCallback setScalarScale;
    code setVectorScale;
    code setColor;
} MdlDispatch13;
typedef struct MdlAnimationCursor {
    u32 frame;
    int animation[1];
} MdlAnimationCursor;
typedef struct MdlFileResource {
    u8 unk_00[4];
    int child;
    u8 unk_08[0x58];
    u32 unk_60;
    u32 unk_64;
} MdlFileResource;
typedef struct MdlEffectMultipartBlock MdlEffectMultipartBlock;
typedef struct MdlRuntimeState {
    u8 unk_00[0x38];
    s32 allocationCount;
    u8 unk_3c[0x3C];
    f32 fadeIn;
    f32 fadeOut;
    u8 unk_80[0x0C];
    u32 duration;
    f32 width;
} MdlRuntimeState;

#include "rw/rpgeometry.h"
#include "Graphics/Model/mdlEffectEffTypes.h"
#include "Graphics/Model/mdlEffectInstanceTypes.h"
#include "Battle/btlUnitColorVu.h"
extern void GeometryBlockDestroy();
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void mdlEffectApplyShakeEnvelope(const MdlEffectShakeRecord *record, s32 elapsed);
static inline u8 *mdlEffectCameraMatrix(u8 *base)
{
    return base + 0x20;
}
extern f32 gEffectShakeAmplitudeV;
extern f32 gEffectShakeAmplitudeH;
extern f32 gEffectShakeFade;
extern u8 gEffectShakePending;
extern s32 gEffectShakeSequenceRunning;
extern s32 gEffectShakeSequenceFrame;
extern MdlEffectShakeRecord gEffectShakeSequence;


typedef u32 (*MdlCreate3FloatFn)(float, float, float);
typedef u32 (*MdlCreate2FloatFn)(float, int, float);
/* Ghidra stack/global temporaries that are referenced before a matching local declaration. */
static u8 *puGpffffbd04;
extern u16 sGpffffb880;
/* Retail's VU0 colour-modulate kernel (COP2 macro mode + MMI pack).
   Unpacks two packed RGBA u32s to floats, scales each by gColorByteScale
   (1/255), multiplies, rescales by 255.0f, converts back and packs.
   VU macro-mode and MMI parallel ops cannot be expressed in C. */

/* The animation kernels spill both packed colours before entering the VU
   sequence.  Keep the loads inside the asm so those addressable spills are
   preserved instead of being folded back into integer registers. */



#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
#ifndef CONCAT11
#define CONCAT11(hi, lo) ((u16)((((u16)(u8)(hi)) << 8) | (u8)(lo)))
#endif
void FUN_00321140(void *block,u32 slot);
void FUN_00321180(int param_1,u32 param_2);
void FUN_003211d0(int param_1,u32 param_2);
void FUN_00321220(int param_1,u32 param_2);
void FUN_00321260(EffParticleInstance *instance, u32 slot);
void FUN_003212a0(int param_1,u32 param_2);
void FUN_003212e0(int param_1,u32 param_2);
void FUN_00321360(u32 param_1);
void *TnTaskUpdate(KwlnTask *task);
void *mdlEffectUpdateBackTask(KwlnTask *task);
void *mdlEffectUpdateAttachTask(KwlnTask *task);
void *mdlEffectUpdate3dTask(KwlnTask *task);
void *mdlEffectUpdateFrontTask(KwlnTask *task);
void *mdlEffectUpdateCustomTask(KwlnTask *task);
void *mdlEffectUpdate2dTask(KwlnTask *task);
void *mdlEffectUpdateBustupTask(KwlnTask *task);
void *mdlEffectUpdateFadeTask(KwlnTask *task);
void FUN_00321f10(u32 param_1);
u32 FUN_00322530(int param_1);
u32 FUN_003225d0(int *param_1);
void FUN_00322660(int param_1);
struct MdlEffectTrackInstance;
void FUN_003226b0(struct MdlEffectTrackInstance* instance, s32 entryIndex);
struct MdlEffectTrackResource;
struct MdlEffectTrackResource* FUN_00322880(const u8* source);
void FUN_00322a20(int param_1);
void mdlEffectAdvanceTrackQuad(MdlEffectTrackInstance *player, MdlEffectTrack *track, MdlEffectTrackOutput *output);
void mdlEffectEvalSubPose(int instance, MdlEffectTrackOutput *output);
void mdlEffectWrapTrackFrames(int param_1,u32 param_2);
RwTexture *FUN_00322da0(int *param_1,int param_2);
u32 FUN_00322dc0(u32 *param_1);
void FUN_00322f20(int param_1);
u32 FUN_00322fb0(u32 param_1);
void FUN_00322fd0(int param_1,u32 param_2,struct MdlEffectFrameResult *param_3);
typedef struct MdlEffectSingleClone {
    u16 id; /* +0x00 */
    u8 pad02[2];
    s32 flags; /* +0x04 */
    u16 vertexCount; /* +0x08 */
    u16 triangleCount; /* +0x0A */
    u32 frame; /* +0x0C */
    u32 atomic; /* +0x10 */
    u32 material; /* +0x14 */
    u32 unk18; /* +0x18 */
} MdlEffectSingleClone;

typedef struct EffTextureInfo {
    u32 width; /* +0x00 */
    u32 height; /* +0x04 */
    RwTexture *texture; /* +0x08 */
} EffTextureInfo;
void *FUN_003230f0(s32 vertexCount,s32 triangleCount,s32 flags);
EffGeometryBlock *mdlEffectCreateStripGeometry(u16 segmentCount, const u16 *indices, u16 rowWidth, s32 flags);
EffGeometryBlock* FUN_003233a0(u32 partCount, u32 triangleCount, u16 rowWidth, const u16* indices, s32 flags);
EffGeometryBlock *FUN_003234f0(u16 capacity, s32 flags);
EffGeometryBlock *GeometryCloneBlock(EffGeometryBlock *source);
void GeometryBlockDestroy(EffGeometryBlock *block);
void FldBootChain_Start();
void GeometryBlockSetFrameMatrix(EffGeometryBlock *block, RwV3d *translation, void *basis, f32 scale);
void FUN_003238d0(EffGeometryBlock *block, RwV3d *translation, void *basis, RwV3d *scale);
void GeometryMatrixBuild(RwMatrix *matrix, void *translation, const f32 *basis, f32 scale);
void GeometryMatrixBuildCombined(RwMatrix *param_1,void *param_2,s32 param_3,void *param_4);
void GeometryBlockSetTextureFromHandle(EffGeometryBlock *block, int handle);
void GeometryBlockGetTextureInfo(EffGeometryBlock *block, EffTextureInfo *info);
typedef struct EffMultipartBlock EffMultipartBlock;
EffMultipartBlock *FUN_00323c20(s32 partCount,s32 verticesPerPart,s32 trianglesPerPart,s32 flags);
EffMultipartBlock* FUN_00323e10(u32 partCount, u32 rowCount, u32 trianglesPerRow, u16 rowWidth,
                                      const u16* indices, s32 flags);
EffMultipartBlock *mdlEffectCreateMultipartStripGeometry(u32 partCount, u32 segmentCount, const u16 *indices, u16 rowWidth, s32 flags);
EffMultipartBlock *mdlEffectCloneMultipartGeometry(EffMultipartBlock *source);
void mdlEffectDestroyMultipartGeometry(EffMultipartBlock *block);
void FUN_003243d0();
void mdlEffectSetGeometryTexture(EffMultipartBlock *block, RwTexture *texture);
void FUN_00324470(float scale,EffMultipartBlock *block,u32 *translation,const f32 *basis);
void FUN_003244c0(EffMultipartBlock *block, RwV3d *translation, void *basis, RwV3d *scale);
void mdlEffectUploadGeometryTexture(EffMultipartBlock *block, int source);
int mdlEffectResolveRelPtrA(int param_1);
int mdlEffectResolveRelPtrB(int param_1);
u32 FUN_00324680(u32 param_1);
void FUN_00324740(void *param_1);
void mdlEffectReleasePrimarySource(void *instance);
void mdlEffectReleaseSecondarySource(void *instance);
u32 FUN_00324870(void *param_1);
void FUN_00324930(u8 *record);
void FUN_00324990(u8 *record);
void FUN_003249e0(int param_1);
void FUN_00324a30(u8 *record, void *data);
void FUN_00324a90(u8 *record, f32 scale);
void FUN_00324af0(int param_1, u32 param_2);
u_long128 mdlEffectInitParticleState(MdlEffectState *state);
typedef struct MdlEffectRoot MdlEffectRoot;
MdlEffectRoot *FUN_00324bd0(void *data);
void FUN_00325500(MdlEffectRoot *root);
void FUN_003257a0(u8 *effect);
MdlEffectRoot *FUN_00325920(const MdlEffectRoot *source);
void FUN_00325b80(u8 *effect);
/* mdlEffectUpdateScreenSprite is also called with its first argument passed through. */
u_long128 mdlEffectResolveChildOffset(MdlEffectState *state, const EffectVuVector *target, EffectVuVector *output);
void FUN_00325d60(MdlEffectNode* effect, const EffectVuVector* rotation);
void func_00325e40(void *object, f32 value);
void FUN_00326030(MdlEffectRoot *root, u32 color);
u_long128 mdlEffectGetPositionVec(void* object, u32 *output);
u_long128 mdlEffectGetOrientationVec(void* object, u32 *output);
u32 mdlEffectGetPackedColorWord(void* object);
void mdlEffectCopyRecord(u8 *destination, u8 *source);
MdlEffectNode *mdlEffectFindNodeById(const MdlEffectRoot *root, const u8 *primitive);
MdlEffectNode *FUN_00326200(const MdlEffectRoot *root, s32 index);
s32 FUN_00326240(const MdlEffectRoot *root, const MdlEffectNode *target);
u_long128 mdlEffectResolveChildOrientation(u8 *effect,u8 *target,u_long128 *output);
u32 FUN_00326490(u32 param_1);
void FUN_00326740(int param_1);
void FUN_003269e0(EffParticleInstance* destination, const EffParticleInstance* source);
void ParticleAllocRecords(EffParticleInstance* particle, u32 sourceId, u32 options);
static inline u16 mdlEffectLoadType(u16 value)
{
  return value;
}
void ParticleSetMaterialSlot(int particle, u32 source, u32 options);
void ParticleSetTextureById(u8 *particle, s32 source);
void ParticleSetTextureFromHandle(u8 *particle, s32 source);
void ParticleSetLinkedGroup(int particle, u32 source);
void FUN_00326f60(u32 *param_1,int param_2);
void FUN_00327090(u32 *param_1,int param_2);
void ParticleSetAuxResource(u8 *particle, s32 *source);
void ParticleUpdateScaled(u8 *particle,f32 scale);
void FUN_003275d0(int particle, float scale);
/* Writes the object word at offset four. */ void mdlSetObjectHeaderValue(void* object, u32 value);
void FUN_003295c0(u64 param_1);
void FUN_00329630(void);
void mdlEffectBuildBasisRows(RwMatrix* matrix, const f32 orientation[4]);
void mdlEffectCopyCameraOrigin(EffectVuVector *output);
void mdlEffectCopyCameraAim(EffectVuVector *output);
void mdlEffectAimDirection(u8 *position, u8 *output);
f32 mdlEffectProjectAnchorDepth(void);
s32 mdlEffectAnchorOnScreen(void);
float mdlEffectAnchorScreenScale(float param_1);
void mdlEffectCatmullRomVU(const EffectVuVector *points, float t);
/* Operand order of the product fixes the MWCC madd.s/mul.s operand order
 * (measured: FUN_00349260 plain `*` swaps were normalised away). */
static inline f32 mdlMulFirst(f32 left, f32 right)
{
  return left * right;
}
void effMiscMatrixToQuatVU(const EffectVuVector rows[4]);
s32 mdlEffectSamplePackedColor(u8 *colorData,u8 *opacityData,s32 frame,s32 duration);
f32 mdlEffectSampleScalarKeys(u8 *keys, s32 frame, s32 duration);
void mdlEffectSampleKeyState(u8 *particle,u8 *parameters,s32 frame,u_long128 *previousPosition);
void mdlEffectUpdateParticleTrail(void *emitter, SpawnParticle *particle);
EffTrackPath *FUN_00332070(u16 kind, s32 count, const void *source);
void mdlEffectFreeEmitterAllocation(int instance);
void FUN_00332200(int instance);
void mdlEffectAdvanceEmitter(void *object);
u_long128 mdlEffectLoadQuadA(int instance, u32 *quadData);
u_long128 mdlEffectStoreQuadA(int instance, u32 *quadData);
u_long128 mdlEffectLoadQuadB(int instance, u32 *quadData);
u_long128 mdlEffectStoreQuadB(int instance, u32 *quadData);
void EffEmitterApplyScale(u16 *emitter, f32 scale);
void FUN_00332470(u8 *instance,u16 mode,s32 *resource);
void FUN_00332990(u32 *param_1,int param_2);
void TrackLoadRecord(u8 *instance, u16 kind, u8 *record);
void FUN_00332ac0(u8 *instance,int kind,u8 *parameters);
void TrackUpdateSlots(u8 *instance);
EffTrackRibbons *FUN_003330e0(u32 count,u32 texture);
void mdlEffectSetRibbonMaterialColor(EffTrackRibbons *ribbons,u16 materialIndex,RwRGBA *color);
void FUN_00333970(EffTrackRibbons *ribbons, u16 index, const RwV3d *point, f32 width);
void mdlEffectInterpolateRibbonColors(EffTrackRibbons *ribbons,int *colors);
void mdlEffectDestroyGeometryPair(EffTrackRibbons *ribbons);
void mdlEffectSlotSetZero(EffTrackRibbons *ribbons,u16 slotIndex);
void mdlEffectSlotRelease(EffTrackRibbons *ribbons,u16 slotIndex);
s32 mdlEffectSlotIsFree(EffTrackRibbons *ribbons,u16 slotIndex);
void mdlEffectCopyOriginAndLockGeometry(EffTrackRibbons *ribbons);
void mdlEffectUnlockGeometryPair(EffTrackRibbons *ribbons);
void mdlEffectSetGeometryPairResource(EffTrackRibbons *ribbons, int value);
EffThunderInstance *FUN_00337a60(u32 kind, EffThunderParameters *source);
MdlEffectVectorInstance *FUN_003393d0(u32 kind, const void* parameters);
void RingInstanceDestroy(MdlEffectVectorInstance *instance);
void RingInstanceStop(MdlEffectVectorInstance *instance);
void RingInstanceAdvance(MdlEffectVectorInstance *instance);
void RingInstanceUpdateIfActive(MdlEffectVectorInstance *instance);
void FUN_0033be90(int param_1,int param_2);
void FUN_0033cc10(int param_1,int param_2);
void FUN_0033d980(int param_1,int param_2);
void FUN_0033f590(int param_1,int param_2);
void FUN_003403b0(int param_1,int param_2);
MdlEffectVectorInstance *FUN_00341f10(u32 kind, const void *parameters);
void FUN_00342550(MdlEffectMultipartBlock *instance, const MdlRuntimeState *parameters);
void FallingFunnelWindInitEntries(MdlEffectMultipartBlock *instance, const MdlRuntimeState *parameters);
void FUN_00344b70(MdlEffectMultipartBlock *instance, const MdlRuntimeState *parameters);
MdlEffectVectorInstance *FUN_00345cf0(u32 kind, const void *parameters);
u32 FUN_003461a0(u32 param_1);
void mdlEffectCopyReferences(int param_1,int param_2);
void EffSpriteUpdate(u8 *instance);
u32 FUN_00347170(u32 param_1);
void mdlEffectRenderFlares(MdlEffectFlareInstance *instance);
void FUN_00347d00(void);
void mdlEffectUpdateShakeFrame(void);
void FUN_00347f80(void);
u32 mdlEffectProjectBillboardQuad(u8 *param_1,u8 *param_2);
void mdlEffectBuildRectQuad(u8 *param_1,float *param_2);
void mdlEffectBuildOffsetQuad(MdlEffectBillboardParameters *param_1,MdlEffectScreenVertex *param_2);
void mdlEffectBuildDirectRectQuad(u8 *param_1,float *param_2);
void mdlEffectDrawProjectedBillboard(struct MdlEffectChainBody *param_1,u32 *param_2);
void mdlEffectInitRandomQuad(int param_1,float *param_2);
void effBlurFilterSpawnSlot(int param_1,float *param_2);
void effBlurFilterAdvanceSlots(BlurFilterParameters *parameters, BlurFilterSlot *slot);
void effBlurFilterCopiedDispatch(void *object);
void FUN_0034ba90(void *object);
u32 FUN_0034bbc0(int param_1,u16 param_2);
void FUN_0034bc80(u32 param_1);
u32 FUN_0034bcf0(u32 param_1);
void mdlEffectCacheDisplayRaster(void);
void FUN_0034bd60(u32 param_1);
u32 FUN_0034bdf0(u32 param_1,u32 param_2);
void FUN_0034bef0();
u32 FUN_0034bf10(int param_1);
void FUN_0034c250(int param_1,int param_2);
EffHlpWork *EffHelperCreate(const MdlEffectSource *source);
void FUN_0034c9b0(int param_1,int param_2);
void mdlEffectInitDirectionEntry(u32 param_1,f32 *param_2);
void FUN_0034d3a0(MdlEffectPaletteParameters *palette, MdlEffectDirectionEntry *entry, s32 elapsed);
void FUN_0034d810(int param_1,int param_2);
void FUN_0034d8a0(u8 *particle,int sourceId,u8 *sourceData);
void FUN_0034d990(u8 *particle,u32 resourceId,int resourceInput);
void FUN_0034db30(int param_1);
void DistortParticleUploadTexture(u8 *particle, s32 handle);
void FUN_0034e800(int param_1,int param_2);
void FUN_0034e820(u8 *particle,int sourceId,u8 *sourceData);
void DistortParticleSeedRecord(int particle, float *record);
void DistortParticleDrawSky(DistortParticleInstance *instance, DistortParticleRecord *entry, SpawnParticle *source,
                  const EffectVuVector *position, const EffectVuVector *colorScale, const f32 *textureSize, u32 drawMode);
void DistortParticleUpdateRecords(int particle);
void frFontDrawListDefault(DistortParticleInstance *particle);
void btlCameraResetToDefault(DistortParticleInstance *particle);

void mdlEffectSeqStart(s32 duration, s16 sequenceId);
void FUN_003500e0(void);
void mdlEffectSeqStep(void);
u32 FUN_00350230(u32 param_1);
void mdlEffectScreenSpriteCopyResource(int destination, int source);
void mdlEffectUpdateScreenSprite(u8 *instance);
s32 FUN_00351290(MdlEffectCameraTexture *texture);
void FUN_00351510(MdlEffectCameraTexture *overlay);
void mdlEffectReleaseCameraTexture(MdlEffectCameraTexture *texture);
void* mdlEffectUpdateCrossfadeTask(KwlnTask *task);
void mdlEffectCreateCrossfadeTask(void);
struct FlashRandomStateBlock;
struct MdlEffectGradientParams;
void mdlSetFileStatePair(BtlUnit *first, BtlUnit *second);
void mdlSetFileStateTriple(BtlUnit *first, BtlUnit *second, BtlUnit *third);
/* The five battle-effect reference units: two anchors, then the three selectable slots. */
extern BtlUnit * gEffectSelectedUnits[5];
struct BtlEplSelect;
u32 FUN_00357770(u32 param_1,u32 param_2);
typedef struct MdlEffectKindBlock40 MdlEffectKindBlock40;
extern u32 FUN_00195340();
extern s32 FUN_00198590(void);
extern void func_0019f8f0(void *value);
extern u32 FUN_0029a1d0(u32 value);
extern u64 FUN_002a38f0();

extern u64 FUN_003174e0();
extern u64 FUN_00317730();
extern u64 FUN_003182d0();
extern u64 FUN_003185b0();
extern u64 FUN_00318b10();
extern u32 FUN_00318fc0(u32 param_1);
extern u32 func_00318fc0(Model *mdl);
extern u64 FUN_00357e30();
extern void FUN_00357ea0(float angleX,float angleY,float angleZ);
extern f32 FUN_00358030();
// Typed aliases preserve the floating-point ABI used by the particle update routine.
extern u64 FUN_00358460();
extern void FUN_00358a30(float param_1,void *param_2,void *param_3,int param_4);
extern void FUN_00359380(float param_1,void *param_2,int param_3);
extern u64 func_004919b0();
extern u64 func_00491a80();
extern u64 RpAtomicSetFrame();
typedef struct RpGeometry RpGeometry;
typedef struct RpMaterial RpMaterial;
typedef struct RpTriangle RpTriangle;
extern RpGeometry *func_00493210(RpGeometry *geometry, RpTriangle *triangle, u16 first, u16 second, u16 third);
extern RpGeometry *func_00493230(RpGeometry *geometry, RpTriangle *triangle, RpMaterial *material);
extern u64 func_00493b60();
extern u64 func_00494cc0();
extern u64 func_004ca030();
extern RwCamera* func_004ca090(void);
extern u64 FUN_004caf80();
extern u64 func_004cb420();
extern RwBool func_004cde90(RwRaster *raster);
extern void func_004d1840(void *object, RwFrame *frame);
extern u64 FUN_004d59d0(u32 param_1,int param_2);
extern u32 FUN_004d81b0(int param_1,u32 *param_2);
extern u8 *FUN_004e3630(void);
extern u32 FUN_004f1780(int *param_1,long param_2);
extern u64 FUN_00521408();
extern f32 FUN_0052e9e8(f32 value);
extern float FUN_0052ea18(float param_1,float param_2);
extern const u16 kEffectTriIndices5[];
extern const u16 kEffectGridIndices3x2[];
extern const u16 kEffectFanIndices6[];
extern const u16 kEffectFanIndices12[];
extern const u16 kEffectRibbonIndices8[];
/* Vertex-format descriptor for the effect quad models (0x4c bytes), preceded by the 5-entry template table. */
extern const u16 kEffectQuadIndicesZOrder[];
/* VU0 constant quads (one table of 16-byte vectors at 0x0069c4a0..0x0069c510): ones, the two cross-product axes (w = 1), the quadword every
 * sqc2 result is read back from (the only one the code writes), xyz ones (w = 0) and two (0, 1, 0, 0) up directions. */
extern EffectVuVector gEffectVuOnes;
extern EffectVuVector gEffectVuAxisZ;
extern EffectVuVector gEffectVuAxisY;
extern EffectVuVector gEffectVuResult;
extern EffectVuVector gEffectVuOnesXyz;
extern EffectVuVector gEffectVuUpA;
extern EffectVuVector gEffectVuUpB;
extern MdlTypeDispatch gEffRingKinds[4];
extern u32 gEffectCircleCosBits[];
extern u32 gEffectCircleSinBits[];
extern MdlExtendedDispatch gEffFlashQuadKinds[10];
extern MdlExtendedDispatch gEffWindKinds[4];
/* Index list of a two-triangle quad. */
extern u16 gEffectQuadIndices[6];
extern MdlTypeDispatch gEffLineNovaKinds[2];
extern MdlExtendedDispatch gEffKindBlockKinds[13];
extern f32 gEffectCircleRadians;
extern u32 DAT_007caf08;
extern u32 DAT_007cad94;
extern u16 DAT_007ce550;
extern RwFrame *gEffectShakeFrame;
extern f32 gEffectShakeDisplacement[2];
/* Constant vector pair at 0x00957a80 / 0x00957a90. */
extern RwV3d gEffectZeroPosition;
extern f32 DAT_00957b44[]; /* saved texture coordinate bound of the strip editor (copy of FlashStripParameters.flash.unkA4) */
extern f32 DAT_00957b48[]; /* saved second texture coordinate bound (FlashStripParameters.unkA8) */
extern s8 DAT_00957b64[]; /* saved texture flip flag (FlashStripParameters.flip) */
extern void FUN_004c6be0(float *out,float *in,int matrix);
extern void FUN_004c2f30(void *out,void *left,void *right);
extern f32 gEffectCapBlendWide;
extern f32 gEffectJitterAngle;
extern MdlEffectFlareEntry gEffectFlareEntries[][13];
extern void func_00491630(RpClump *clump);
extern EffectVuVector D_00957a80;
extern float FUN_0052ea00(float value);
extern f32 gEffectDegToRad;
extern u8* iGpffffb850;
/* Per-type callback table of the record blocks (13 callbacks per type). */
extern MdlDispatch13 gEffectRecordCallbacks[];
extern double uGpffff8010;
extern double uGpffff8018;
extern double uGpffff8020;
extern u16 gEffectDrawLayer;
extern u32 uGpffffb850;
extern u64 uGpffffbd48;
extern u64 uGpffffbd68;


/* Removing this worsens FUN_00320810 (nd8 -> nd19) - measured W161. */




/* ---- plausible declarations ---- */
typedef struct MdlEffectDevice {
    u8 pad00[4];
    u32 frame; /* +0x04 */
} MdlEffectDevice;
typedef struct MdlEffectCopyBlock {
    u32 unk0; /* +0x00 */
    u8 data[0x10]; /* +0x04 */
} MdlEffectCopyBlock;
typedef struct MdlEffectParticleInstance {
    u32 id; /* +0x00 */
    u8 pad04[0x28];
    int entry; /* +0x2C */
    u32 resource; /* +0x30 */
} MdlEffectParticleInstance;
typedef struct MdlEffectEntryRef {
    u8 pad00[0xC];
    u16 mode; /* +0x0C */
    u8 pad0E[0x3E];
    u32 unk4C; /* +0x4C */
    EffGeometryBlock *geometry; /* +0x50 */
    u8 pad54[0xC];
} MdlEffectEntryRef;
typedef struct MdlEffectRecord {
    u8 pad00[4];
    u16 type; /* +0x04 */
    u8 pad06[2];
    u32 payload; /* +0x08 */
} MdlEffectRecord;
/* Per-kind effect pools (kind k at 0x957320 + 0x100 * k): list heads indexed [row][column], where the
 * row is the current draw row (gEffectDrawLayer) and the column the draw slot. */
typedef struct MdlEffectPool {
    void *heads[9][7];
    u8 pad00FC[4];
} MdlEffectPool;
extern MdlEffectPool gEffectPoolModels;
extern MdlEffectPool gEffectPoolFonts;
extern MdlEffectPool gEffectPoolParticles;
extern MdlEffectPool gEffectPoolObjects;
extern MdlEffectPool gEffectPoolSecondaryFilters;
extern MdlEffectPool gEffectPoolFilters;
extern MdlEffectPool gEffectPoolCallbacks;
/* Link-field views of the pooled effect kinds (only the fields the pool helpers touch). */
typedef struct MdlEffectSlotSource {
    u8 pad00[0x28];
    u16 column; /* +0x28 */
} MdlEffectSlotSource;
typedef struct MdlEffectRenderCallback {
    u8 pad00[0x48];
    void (*render)(struct MdlEffectRenderCallback *self); /* +0x48 */
} MdlEffectRenderCallback;
typedef struct MdlPoolKind6 {
    u16 flags; /* +0x00: bit 0 enables the depth test, bit 1 applies the layer's sky states */
    u8 pad02[0xE];
    MdlEffectRenderCallback *callback; /* +0x10 */
    u8 pad14[4];
    void *next; /* +0x18 */
} MdlPoolKind6;
typedef struct MdlPoolSprite {
    u8 pad00[0x18];
    s32 kind; /* +0x18 */
    s32 count; /* +0x1C */
    u8 pad20[4];
    MdlEffectSlotSource *source; /* +0x24 */
    u8 pad28[4];
    void *next; /* +0x2C */
} MdlPoolSprite;
typedef struct MdlEffectOwnerRef {
    u8 pad00[0x20];
    MdlEffectInstance *instance; /* +0x20 */
} MdlEffectOwnerRef;
typedef struct MdlPoolKind3 {
    u8 pad00[0x32];
    u8 drawFlags; /* +0x32: bit 0 enables the depth test */
    u8 pad33[0x25];
    MdlEffectOwnerRef *owner; /* +0x58 */
    u8 pad5C[8];
    void *next; /* +0x64 */
} MdlPoolKind3;
typedef struct MdlPoolKind1 {
    u8 pad00[0x30];
    u8 drawFlags; /* +0x30: bit 0 enables the depth test */
    u8 pad31[0x2B];
    MdlEffectOwnerRef *owner; /* +0x5C */
    u8 pad60[0xC];
    void *next; /* +0x6C */
} MdlPoolKind1;
/* Reference-counted views used by the effect handle helpers. */
typedef struct MdlEffectHandle {
    u32 unk0;
    s32 references; /* +0x04 */
} MdlEffectHandle;
typedef struct MdlEffectResource {
    u8 pad00[0x1C];
    s32 references; /* +0x1C */
} MdlEffectResource;
typedef struct MdlEffectTable {
    u8 pad00[0x14];
    RwTexture **entries; /* +0x14: the resource's stream textures */
} MdlEffectTable;
typedef struct MdlEffectTextureRef {
    s32 kind; /* +0x00 */
    s32 references; /* +0x04 */
    RwTexture *texture; /* +0x08 */
} MdlEffectTextureRef;
typedef struct MdlEffectSharedRef {
    u8 pad00[0x54];
    s32 references; /* +0x54 */
} MdlEffectSharedRef;
typedef struct MdlEffectSharedOwner {
    u8 pad00[0x60];
    MdlEffectSharedRef *shared; /* +0x60 */
} MdlEffectSharedOwner;
/* Multipart geometry block built by FUN_00323C20 (0x2C bytes followed by one RpMaterial * per part).
 * Its first 0x1C bytes share the layout of EffGeometryBlock; the single-part block owns its material at
 * +0x14 and an owner pointer at +0x28 where this one has the per-part material array. */
struct EffMultipartBlock {
    u16 kind; /* +0x00: 5 */
    u8 pad02[2];
    s32 flags; /* +0x04 */
    u16 vertexCount; /* +0x08: vertices per part */
    u16 trianglesPerPart; /* +0x0A */
    u32 frame; /* +0x0C */
    RpAtomic *atomic; /* +0x10 */
    u32 unk14; /* +0x14: unused, cleared at creation */
    u32 unk18; /* +0x18: unused, cleared at creation */
    s16 partCount; /* +0x1C */
    s16 indexCount; /* +0x1E */
    s16 triangleCount; /* +0x20 */
    u8 tint[4]; /* +0x22 */
    u8 pad26[2];
    RpMaterial **materials; /* +0x28 */
};
typedef struct MdlEffectKindObject {
    u8 pad00[0x28];
    s32 state; /* +0x28 */
    s32 kind; /* +0x2C */
    u32 payload; /* +0x30 */
} MdlEffectKindObject;
typedef struct MdlEffectEntryHeader {
    u32 owner; /* +0x00 */
    s32 slot; /* +0x04 */
    f32 scale; /* +0x08 */
    u8 pad0C[0x54];
} MdlEffectEntryHeader;
typedef struct MdlEffectManager {
    u8 pad00[0xD8];
    f32 timeScale; /* +0xD8 */
} MdlEffectManager;
typedef struct MdlEffectScript {
    u8 pad00[0xC];
    u16 id; /* +0x0C */
} MdlEffectScript;
typedef struct MdlEffectKind18 {
    u8 pad00[0x18];
    s32 kind; /* +0x18 */
    u32 payload; /* +0x1C */
} MdlEffectKind18;
typedef struct MdlEffectRasterSet {
    u8 pad00[4];
    u32 count; /* +0x04 */
    u8 pad08[0xC];
    RwTexture **textures; /* +0x14 */
    u8 pad18[4];
    s32 references; /* +0x1C */
    u8 pad20[4];
    u32 buffer; /* +0x24 */
} MdlEffectRasterSet;
typedef struct MdlEffectCloneSource {
    u8 pad00[0x30];
    u32 *params; /* +0x30 */
} MdlEffectCloneSource;
typedef struct MdlEffectCloneBlock {
    u32 handle; /* +0x00 */
    u8 pad04[0x20];
} MdlEffectCloneBlock;
typedef struct MdlEffectChainParams {
    u8 pad00[0xC0];
    s32 count; /* +0xC0 */
    u8 padC4[4];
    f32 spacing; /* +0xC8 */
    u32 colorWord; /* +0xCC */
    u32 value; /* +0xD0 */
    f32 scale; /* +0xD4 */
} MdlEffectChainParams;
typedef struct MdlEffectChainLink {
    f32 offset; /* +0x00 */
    f32 y; /* +0x04 */
    u8 pad08[8];
    u32 value; /* +0x10 */
    f32 scale; /* +0x14 */
    u8 pad18[0x1C];
} MdlEffectChainLink;
typedef struct MdlEffectRecordTemplate {
    u8 pad00[4];
    u16 type; /* +0x04 */
    u8 pad06[2];
    u32 payload; /* +0x08 */
    u16 field0C; /* +0x0C */
    u8 pad0E[0xE];
    u16 field1C; /* +0x1C */
} MdlEffectRecordTemplate;
typedef struct MdlEffectRecordBlock {
    u32 id; /* +0x00 */
    u16 type; /* +0x04 */
    u8 pad06[2];
    u32 payload; /* +0x08 */
    u16 field0C; /* +0x0C */
    u8 pad0E[0xE];
    u16 field1C; /* +0x1C */
    u8 pad1E[0xE];
} MdlEffectRecordBlock;
typedef struct MdlEffectFrameDuration {
    s32 duration; /* +0x00 */
    s32 size; /* +0x04, byte size of the frame image in the source blob */
    u8 pad08[8];
} MdlEffectFrameDuration;
typedef struct MdlEffectFrameAnim {
    u8 pad00[4];
    u32 count; /* +0x04 */
    u32 flags; /* +0x08 */
    u8 pad0C[4];
    MdlEffectFrameDuration *durations; /* +0x10 */
    RwTexture **frames; /* +0x14 */
    u32 total; /* +0x18 */
    s32 references; /* +0x1C */
    s32 mark; /* +0x20 */
    struct MdlEffectFrameAnim *self; /* +0x24 */
} MdlEffectFrameAnim;
typedef struct MdlEffectFrameResult {
    f32 alpha; /* +0x00 */
    f32 scale; /* +0x04 */
    f32 width; /* +0x08 */
    f32 height; /* +0x0C */
    RwTexture *frame; /* +0x10 */
} MdlEffectFrameResult;
typedef struct MdlEffectUvQuad {
    f32 u0, v0, u1, v1, u2, v2, u3, v3;
} MdlEffectUvQuad;
typedef struct MdlEffectQuadOwner {
    u8 pad00[4];
    EffGeometryBlock *model; /* +0x04 */
} MdlEffectQuadOwner;
typedef struct MdlEffectQuadCount {
    u8 pad00[0x38];
    u32 count; /* +0x38 */
} MdlEffectQuadCount;
/* One 24-byte row of the blur filter per-kind tables (row 0 of each is empty): the constructor that turns the copied parameter
 * block into the kind's handle, the destructor of that handle, the per-frame advance, the update, a flag byte (nonzero: the
 * kind also builds a shared handle) and the byte size of the parameter block. */
typedef struct MdlKindDispatch {
    code create;
    code destroy;
    code advance;
    code update;
    s8 sharesHandle; /* +0x10 */
    u8 pad11[3];
    s32 allocationSize;
} MdlKindDispatch;
extern MdlKindDispatch gEffBlurFilterKindsA[8];
extern MdlKindDispatch gEffBlurFilterKindsB[3];
typedef struct MdlEffectKindSource {
    u8 pad00[0x18];
    u16 kind; /* +0x18 */
    u8 pad1A[0xA];
    u32 payload; /* +0x24 */
    u32 shared; /* +0x28 */
} MdlEffectKindSource;
typedef struct MdlEffectKindBlock {
    u8 header[0x10]; /* cleared with sqc2 $vf0 */
    s32 mark; /* +0x10 */
    f32 scale; /* +0x14 */
    s32 kind; /* +0x18 */
    u8 pad1C[4];
    u32 handle; /* +0x20 */
    u8 *payload; /* +0x24 */
    u32 shared; /* +0x28 */
    u32 unk2C;
} MdlEffectKindBlock;
typedef struct MdlEffectKindSource20 {
    u8 pad00[0x18];
    u16 kind; /* +0x18 */
    u8 pad1A[6];
    u32 payload; /* +0x20 */
} MdlEffectKindSource20;
typedef struct MdlEffectKindBlock20 {
    u8 header[0x10]; /* cleared with sqc2 $vf0 */
    s32 mark; /* +0x10 */
    u32 unk14; /* +0x14 */
    s32 kind; /* +0x18 */
    u32 created; /* +0x1C */
    u8 *payload; /* +0x20 */
    u8 pad24[0xC];
} MdlEffectKindBlock20;
typedef struct MdlEffectDrawDesc {
    u8 pad00[0xC0];
    RwRGBA color; /* +0xC0 */
} MdlEffectDrawDesc;
typedef struct MdlEffectDrawOwner {
    u8 pad00[0x24];
    MdlEffectDrawDesc *desc; /* +0x24 */
} MdlEffectDrawOwner;
typedef struct MdlEffectSpawnSource {
    u8 pad00[0xC];
    u16 kind; /* +0x0C */
    u8 pad0E[0xE];
    u16 argument; /* +0x1C */
    u8 pad1E[6];
    u32 extra; /* +0x24 */
} MdlEffectSpawnSource;
typedef struct MdlEffectRasterList {
    u8 pad00[0xC];
    s32 count; /* +0x0C */
    u32 references; /* +0x10 */
    RwTexture **textures; /* +0x14 */
    u32 buffer; /* +0x18 */
} MdlEffectRasterList;
typedef struct MdlEffectEmitterShared {
    u8 pad00[8];
    u32 count; /* +0x08 */
} MdlEffectEmitterShared;
typedef struct MdlEffectEmitterObject {
    u32 count; /* +0x00 */
    u8 pad04[0xA];
    u8 flags; /* +0x0E */
    u8 pad0F[0x25];
    u32 *spriteHandles; /* +0x34 */
    u32 spriteBuffer; /* +0x38 */
    u32 *quadHandles; /* +0x3C */
    u32 quadBuffer; /* +0x40 */
    u32 textureSet; /* +0x44 */
    u32 rasterSet; /* +0x48 */
    MdlEffectEmitterShared *shared; /* +0x4C */
    EffGeometryBlock *geometryBlock; /* +0x50 */
} MdlEffectEmitterObject;
typedef struct MdlEffectRecordBuffers {
    u8 pad00[4];
    u16 type; /* +0x04 */
    u8 pad06[2];
    u32 payload; /* +0x08 */
    u8 pad0C[4];
    u32 unk10; /* +0x10 */
    u32 unk14; /* +0x14 */
    u32 bufferA; /* +0x18 */
    u32 unk1C; /* +0x1C */
    u32 unk20; /* +0x20 */
    u32 unk24; /* +0x24 */
    u32 bufferB; /* +0x28 */
} MdlEffectRecordBuffers;
typedef struct MdlEffectParticleInfo {
    u8 pad00[0x20];
    s32 rate; /* +0x20 */
    s32 life; /* +0x24 */
    u8 pad28[0x90];
    s32 fallbackRate; /* +0xB8 */
} MdlEffectParticleInfo;
typedef struct MdlEffectParticleResource {
    u16 type; /* +0x00 */
    u8 pad02[0x22];
    MdlEffectParticleInfo *info; /* +0x24 */
} MdlEffectParticleResource;
typedef struct MdlEffectParticleEmitter {
    u8 pad00[0x4C];
    MdlEffectParticleResource *resource; /* +0x4C */
    EffGeometryBlock *geometry; /* +0x50 */
} MdlEffectParticleEmitter;
typedef struct MdlEffectParticleBlock {
    u32 capacity; /* +0x00 */
    s32 mark; /* +0x04 */
    f32 scale; /* +0x08 */
    u8 pad0C[0x44];
    EffGeometryBlock *geometry; /* +0x50 */
    u8 pad54[0xC];
} MdlEffectParticleBlock;
typedef struct MdlEffectParticleEmitter30 {
    u8 pad00[0xC];
    u8 params[0x24]; /* +0x0C */
    MdlEffectParticleResource *resource; /* +0x30 */
} MdlEffectParticleEmitter30;
typedef struct MdlEffectParticleBlock38 {
    u32 capacity; /* +0x00 */
    s32 mark; /* +0x04 */
    f32 scale; /* +0x08 */
    u8 pad0C[0x28];
    u16 ready; /* +0x34 */
    u8 pad36[2];
} MdlEffectParticleBlock38;
typedef struct MdlEffectSpriteSlot {
    u8 pad00[0x10];
    s32 busy; /* +0x10 */
    u8 pad14[0xC];
} MdlEffectSpriteSlot;
typedef struct MdlEffectSpriteParams {
    f32 values[6];
} MdlEffectSpriteParams;
typedef struct MdlEffectSpriteEmitter {
    u8 pad00[8];
    s32 count; /* +0x08 */
    u8 pad0C[4];
    s32 active; /* +0x10 */
    u8 pad14[4];
    MdlEffectSpriteSlot *slots; /* +0x18 */
} MdlEffectSpriteEmitter;
typedef struct MdlEffectSpriteObject {
    u8 pad00[0xC];
    u16 mode; /* +0x0C */
    u8 pad0E[0x4A];
    MdlEffectSpriteEmitter *emitter; /* +0x58 */
    MdlEffectSpriteParams *params; /* +0x5C */
} MdlEffectSpriteObject;
typedef struct MdlEffectChainBody {
    u8 pad00[4];
    MdlEffectBillboardParameters params; /* +0x04. color[3] is the alpha */
} MdlEffectChainBody;
typedef struct MdlEffectChainEntry {
    s32 skip; /* +0x00 */
    u8 pad04[4];
    MdlEffectChainBody body; /* +0x08 */
} MdlEffectChainEntry;
typedef struct MdlEffectDrawSource {
    u8 pad00[8];
    u32 handle; /* +0x08 */
} MdlEffectDrawSource;
typedef struct MdlEffectChainOwner {
    u8 pad00[0x20];
    MdlEffectChainEntry *entries; /* +0x20 */
    MdlEffectChainParams *params; /* +0x24 */
    MdlEffectDrawSource *source; /* +0x28 */
} MdlEffectChainOwner;
typedef struct MdlEffectGeomBlock {
    void *entries; /* +0x00 */
    int geometry; /* +0x04 */
    void *self; /* +0x08 */
    u8 pad0C[4];
} MdlEffectGeomBlock;
typedef struct MdlEffectSpawned {
    u8 pad00[0x3C];
    u32 handle; /* +0x3C */
} MdlEffectSpawned;
typedef struct MdlEffectDrawStateA {
    u32 unk00; /* +0x00 */
    RwRGBA color; /* +0x04 */
} MdlEffectDrawStateA;
typedef struct MdlEffectDrawStateB {
    u8 pad00[0xC];
    RwRGBA color; /* +0x0C */
} MdlEffectDrawStateB;
typedef struct MdlEffectDrawDescC4 {
    u8 pad00[0xC0];
    MdlEffectDrawStateA state; /* +0xC0 */
} MdlEffectDrawDescC4;
typedef struct MdlEffectDrawDescCC {
    u8 pad00[0xC0];
    MdlEffectDrawStateB state; /* +0xC0 */
} MdlEffectDrawDescCC;
typedef struct MdlEffectDrawSourceRef {
    u8 pad00[8];
    u32 *handle; /* +0x08 */
} MdlEffectDrawSourceRef;
typedef struct MdlEffectDrawOwnerC4 {
    u8 pad00[0x24];
    MdlEffectDrawDescC4 *desc; /* +0x24 */
    MdlEffectDrawSourceRef *source; /* +0x28 */
} MdlEffectDrawOwnerC4;
typedef struct MdlEffectDrawOwnerCC {
    u8 pad00[0x24];
    MdlEffectDrawDescCC *desc; /* +0x24 */
    MdlEffectDrawSourceRef *source; /* +0x28 */
} MdlEffectDrawOwnerCC;
typedef struct MdlEffectSpriteSizeKeys {
    u8 mode;
    u8 pad1[3];
    f32 start, end;
    u8 padC[4];
    u8 repeat; /* +0x10: the sprite restarts instead of ending */
    u8 pad11[3];
    f32 firstMiddle, firstFraction, secondMiddle, secondFraction;
    u8 pad24[8];
} MdlEffectSpriteSizeKeys;
typedef struct MdlEffectSpriteParameters {
    EffectTintKeys tint; /* +0x00 */
    MdlEffectSpriteSizeKeys size; /* +0x34 */
    EffectScalarTrack rotation; /* +0x60 */
    s32 duration; /* +0x8C */
    f32 sizeScale; /* +0x90 */
    u8 geometryFlag; /* +0x94 */
    u8 pad95[3];
} MdlEffectSpriteParameters;
typedef struct MdlEffectSpriteQuad {
    f32 left, top, right, bottom;
    u32 width, height;
    u16 uv[8];
} MdlEffectSpriteQuad;
typedef struct MdlEffectSpriteWork {
    f32 position[4]; /* +0x00 */
    f32 rotation[4]; /* +0x10 */
    f32 scale; /* +0x20 */
    u32 packedColor; /* +0x24 */
    u32 kind; /* +0x28 */
    s32 age; /* +0x2C */
    MdlEffectSpriteParameters params; /* +0x30 */
    EffGeometryBlock *geometry; /* +0xC8 */
    u32 tlp; /* +0xCC: frame animation */
    u32 tracks; /* +0xD0: track player */
} MdlEffectSpriteWork;
typedef struct MdlEffectGlowParameters {
    EffectTintKeys tint; /* +0x00 */
    EffectScalarTrack size; /* +0x34 */
    EffectScalarTrack rotation; /* +0x60 */
    s32 duration; /* +0x8C */
    s32 offsetX; /* +0x90 */
    s32 offsetY; /* +0x94 */
} MdlEffectGlowParameters;
typedef struct MdlEffectGlowWork {
    u32 packedColor; /* +0x00 */
    u32 kind; /* +0x04 */
    s32 age; /* +0x08 */
    MdlEffectGlowParameters params; /* +0x0C */
    EffGeometryBlock *geometry; /* +0xA4 */
    u32 tlp; /* +0xA8: frame animation */
    u32 tracks; /* +0xAC: track player */
} MdlEffectGlowWork;
struct MdlEffectMultipartBlock {
    void *entries; /* +0x00 */
    EffMultipartBlock *geometry; /* +0x04 */
    void *self; /* +0x08: the allocation, freed by the destroy callback */
};

typedef struct WindTexCoord {
    f32 u;
    f32 v;
} WindTexCoord;
typedef struct MdlEffectMultipartOwner {
    u8 pad00[0x3C];
    MdlEffectMultipartBlock *source; /* +0x3C */
    MdlRuntimeState *state; /* +0x40 */
} MdlEffectMultipartOwner;
extern const u16 kEffectGridIndices4x2[];
typedef struct MdlEffectParticleSource {
    u8 pad00[0xC];
    u16 mode; /* +0x0C */
    u8 pad0E[0x42];
    EffGeometryBlock *geometry; /* +0x50 */
} MdlEffectParticleSource;
typedef struct MdlEffectParticleSourceRef {
    u8 pad00[0x2C];
    MdlEffectParticleSource *desc; /* +0x2C */
} MdlEffectParticleSourceRef;
typedef struct MdlEffectBillboardParams {
    u8 pad00[0x38];
    u32 count; /* +0x38 */
    u8 pad3C[0x34];
    u32 minimum; /* +0x70, raised to 1 when zero */
} MdlEffectBillboardParams;
typedef struct MdlEffectBillboardOwner {
    u8 pad00[0x3C];
    FlashBlock *source; /* +0x3C */
    MdlEffectBillboardParams *params; /* +0x40 */
} MdlEffectBillboardOwner;
typedef struct MdlEffectFlashOwner {
    u8 pad00[0x3C];
    FlashBlock *source; /* +0x3C */
    FlashParameters *params; /* +0x40 */
} MdlEffectFlashOwner;
typedef struct MdlEffectClumpOwner {
    u8 pad00[0xC];
    u16 mode; /* +0x0C */
    u8 pad0E[0x46];
    u32 clump; /* +0x54 */
} MdlEffectClumpOwner;
typedef struct MdlEffectFrame {
    u8 pad00[0x10];
    RwMatrix matrix; /* +0x10 */
} MdlEffectFrame;
typedef struct MdlEffectFlareParams {
    u8 pad00[0x38];
    u32 count; /* +0x38 */
    u8 pad3C[8];
    u32 colorA; /* +0x44 */
    u32 colorB; /* +0x48 */
    u32 colorC; /* +0x4C */
} MdlEffectFlareParams;
typedef struct MdlEffectBeamWork {
    u8 header[0x18]; /* cleared with sqc2 $vf0 */
    f32 matrix[4][4]; /* +0x18: unaligned 0x40-byte payload (RwMatrix is 16-byte aligned) */
    EffMultipartBlock *model; /* +0x58 */
} MdlEffectBeamWork;
typedef struct MdlEffectDistortOwner {
    u32 id; /* +0x00 */
    u8 pad04[0x58];
    u32 resource; /* +0x5C */
    u8 pad60[4];
    DistortParticleRecord *records; /* +0x64 */
    u32 buffer; /* +0x68 */
} MdlEffectDistortOwner;
typedef struct MdlEffectChainRecord {
    f32 values[6];
} MdlEffectChainRecord;
typedef struct MdlEffectChainBuilder {
    u32 id; /* +0x00 */
    u8 pad04[0x54];
    u32 resource; /* +0x58 */
    MdlEffectChainRecord *records; /* +0x5C */
    u32 buffer; /* +0x60 */
} MdlEffectChainBuilder;
typedef struct MdlEffectWaveParams {
    s32 count; /* +0x00 */
    u8 pad04[4];
    f32 phaseStep; /* +0x08 */
    u32 packedColor; /* +0x0C */
    u8 pad10[8];
    f32 amplitude; /* +0x18 */
} MdlEffectWaveParams;
typedef struct MdlEffectWaveEntry {
    s32 delay; /* +0x00 */
    f32 phase; /* +0x04 */
    u8 pad08[7];
    u8 alpha; /* +0x0F */
    u8 pad10[8];
    f32 scale; /* +0x18 */
    u8 pad1C[0x18];
} MdlEffectWaveEntry;
void FUN_00349090(BlurFilterParameters *params, BlurFilterSlot *slot);
void FUN_00349450(BlurFilterParameters *params, BlurFilterSlot *slot);
typedef struct MdlEffectRandomBlock {
    u32 model; /* +0x00 */
    u16 frame; /* +0x04 */
    u8 pad06[2];
} MdlEffectRandomBlock;
typedef struct MdlEffectKindBlock40 {
    u8 header[0x20]; /* cleared with sqc2 $vf0 */
    f32 scale; /* +0x20 */
    u32 color; /* +0x24 */
    s32 state; /* +0x28 */
    s32 kind; /* +0x2C */
    u32 userData; /* +0x30. Value returned by the kind-specific setup callback. */
    u8 pad34[4];
    u8 *payload; /* +0x38 */
    u8 pad3C[4];
} MdlEffectKindBlock40;
typedef struct MdlEffectGradientParams {
    u8 pad00[0x38];
    u32 count; /* +0x38 */
    u8 pad3C[0x18];
    u32 colorA; /* +0x54 */
    u32 colorB; /* +0x58 */
} MdlEffectGradientParams;
typedef struct MdlEffectModelInstance {
    u8 pad00[0x28];
    u32 frameCount; /* +0x28 */
    u8 pad2C[0x64];
    int drawMode; /* +0x90 */
    u8 pad94[4];
    u32 *entries; /* +0x98 */
    u32 entryBuffer; /* +0x9C */
    Model *model; /* +0xA0 */
} MdlEffectModelInstance;
typedef struct MdlEffectTimeline {
    u32 duration; /* +0x00 */
    f32 start; /* +0x04 */
    f32 end; /* +0x08 */
} MdlEffectTimeline;
typedef struct MdlEffectTimelineOwner {
    u8 pad00[0x28];
    u32 elapsed; /* +0x28 */
    u8 pad2C[0xC];
    MdlEffectTimeline *timeline; /* +0x38 */
} MdlEffectTimelineOwner;
typedef struct MdlEffectChainSource {
    u8 pad00[0x10];
    u8 params[0x44]; /* +0x10 */
    u8 pad54[4];
    MdlEffectParticleResource *resource; /* +0x58 */
} MdlEffectChainSource;
typedef struct MdlEffectChainBlock {
    u32 capacity; /* +0x00 */
    s32 mark; /* +0x04 */
    f32 scale; /* +0x08 */
    u8 pad0C[4];
    u8 params[0x44]; /* +0x10 */
    u8 pad54[4];
    MdlEffectEmitterShared *resource; /* +0x58 */
    u8 pad5C[0xC];
} MdlEffectChainBlock;
typedef struct MdlEffectDistortCopySource {
    u8 pad00[0xC];
    u8 params[0x48]; /* +0x0C */
    u8 pad54[8];
    MdlEffectParticleResource *resource; /* +0x5C */
} MdlEffectDistortCopySource;
typedef struct MdlEffectDistortCopyBlock {
    u32 capacity; /* +0x00 */
    s32 mark; /* +0x04 */
    f32 scale; /* +0x08 */
    u8 params[0x48]; /* +0x0C */
    u32 unk54; /* +0x54 */
    u32 unk58; /* +0x58 */
    MdlEffectEmitterShared *resource; /* +0x5C */
    u8 pad60[0x10];
} MdlEffectDistortCopyBlock;
extern RwRGBA gEffectTint; /* gp-0x47ac, the default packed material colour (bytes gEffectTint..DAT_007ce547) */
typedef struct MdlEffectEntry30 {
    u32 mark; /* +0x00 */
    u8 pad04[0x2C];
} MdlEffectEntry30;
typedef struct MdlEffectEntry2C {
    u32 mark; /* +0x00 */
    u8 pad04[0x28];
} MdlEffectEntry2C;
typedef struct MdlEffectTintRecord {
    u8 pad00[0x14];
    RpMaterial *entry; /* +0x14 */
} MdlEffectTintRecord;
typedef struct MdlEffectTintOwner {
    u8 pad00[4];
    MdlEffectTintRecord *record; /* +0x04 */
} MdlEffectTintOwner;
typedef struct MdlEffectTintHolder {
    u8 pad00[0x1C];
    MdlEffectTintOwner *owner; /* +0x1C */
} MdlEffectTintHolder;
typedef struct MdlEffectUvPair {
    MdlEffectUvQuad quad[2];
} MdlEffectUvPair;
typedef struct MdlEffectUvParams {
    u8 pad00[0x38];
    u32 count; /* +0x38 */
    u8 pad3C[0x68];
    f32 vBottom; /* +0xA4 */
    f32 vTop; /* +0xA8 */
    u8 padAC[0x18];
    s8 flip; /* +0xC4 */
} MdlEffectUvParams;
typedef struct MdlEffectGeometryLight {
    u8 pad00[4];
    RwRGBAReal ambient; /* +0x04 */
} MdlEffectGeometryLight;
typedef struct MdlEffectGeometryHead {
    u8 pad00[0x5C];
    MdlEffectGeometryLight *light; /* +0x5C */
} MdlEffectGeometryHead;
typedef struct MdlEffectSpriteStreamVertex {
    u8 position[16]; /* +0x00 */
    s32 flags; /* +0x10. Negative marks an unused vertex */
    u8 pad14[12];
} MdlEffectSpriteStreamVertex;
typedef struct MdlEffectSpriteStreamHeader {
    u8 pad00[8];
    s32 count; /* +0x08 */
    u32 flags; /* +0x0C. Bit 0: vertices are transformed by the stream matrix */
    s32 colors; /* +0x10 */
    u8 pad14[4];
    MdlEffectSpriteStreamVertex *vertices; /* +0x18 */
} MdlEffectSpriteStreamHeader;
typedef struct MdlEffectSpriteStreamRecord {
    f32 values[7];
} MdlEffectSpriteStreamRecord;
typedef struct MdlEffectSpriteStreamOwner {
    u8 pad00[4];
    s32 packedColor; /* +0x04 */
    u8 pad08[0x54];
    MdlEffectSpriteStreamHeader *stream; /* +0x5C */
    u8 pad60[4];
    MdlEffectSpriteStreamRecord *records; /* +0x64 */
} MdlEffectSpriteStreamOwner;
typedef struct MdlEffectScreenSize {
    u8 pad00[0xC];
    s32 width; /* +0x0C */
    s32 height; /* +0x10 */
} MdlEffectScreenSize;
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */


// FUN_00321120
void kwlnSetDrawLayer(u16 layer)
{
    gEffectDrawLayer = layer;
}


// FUN_00321130


u16 kwlnGetDrawLayer(void)


{

  return gEffectDrawLayer;

}


// FUN_00321140
void FUN_00321140(void *block, u32 slot)
{
    MdlPoolKind6 *node;
    u32 column;

    node = block;
    column = slot & 0xffff;
    node->next = gEffectPoolCallbacks.heads[gEffectDrawLayer][column];
    gEffectPoolCallbacks.heads[gEffectDrawLayer][column] = node;
}


// FUN_00321180
void FUN_00321180(int instance, u32 slot)
{
    MdlPoolSprite *node;
    s32 row;
    u16 rowIndex;
    u32 column;

    node = (MdlPoolSprite *)instance;
    row = gEffectDrawLayer;
    if (row < 5) {
        row = 5;
    }
    rowIndex = row;
    column = slot & 0xffff;
    node->next = gEffectPoolFilters.heads[rowIndex][column];
    gEffectPoolFilters.heads[rowIndex][column] = node;
}

// FUN_003211D0
void FUN_003211d0(int instance, u32 slot)
{
    MdlPoolSprite *node;
    s32 row;
    u16 rowIndex;
    u32 column;

    node = (MdlPoolSprite *)instance;
    row = gEffectDrawLayer;
    if (row < 5) {
        row = 5;
    }
    rowIndex = row;
    column = slot & 0xffff;
    node->next = gEffectPoolSecondaryFilters.heads[rowIndex][column];
    gEffectPoolSecondaryFilters.heads[rowIndex][column] = node;
}

// FUN_00321220
void FUN_00321220(int instance, u32 slot)
{
    MdlPoolKind3 *node;
    u32 column;

    node = (MdlPoolKind3 *)instance;
    column = slot & 0xffff;
    node->next = gEffectPoolObjects.heads[gEffectDrawLayer][column];
    gEffectPoolObjects.heads[gEffectDrawLayer][column] = node;
}


// FUN_00321260
void FUN_00321260(EffParticleInstance *instance, u32 slot)
{
    EffParticleInstance *node;
    u32 column;

    node = instance;
    column = slot & 0xffff;
    node->next = gEffectPoolParticles.heads[gEffectDrawLayer][column];
    gEffectPoolParticles.heads[gEffectDrawLayer][column] = node;
}

// FUN_003212A0
void FUN_003212a0(int instance, u32 slot)
{
    MdlPoolKind1 *node;
    u32 column;

    node = (MdlPoolKind1 *)instance;
    column = slot & 0xffff;
    node->next = gEffectPoolFonts.heads[gEffectDrawLayer][column];
    gEffectPoolFonts.heads[gEffectDrawLayer][column] = node;
}

// FUN_003212E0
void FUN_003212e0(int instance, u32 slot)
{
    MdlEffectInstance *node;
    u32 column;

    node = (MdlEffectInstance *)instance;
    column = slot & 0xffff;
    node->next = gEffectPoolModels.heads[gEffectDrawLayer][column];
    gEffectPoolModels.heads[gEffectDrawLayer][column] = node;
}

// FUN_00321320
void FUN_00321320(RwMatrix *matrix)
{
    gEffectLightState.frameMatrix = *matrix;
    uGpffffb850 = 1;
}


typedef struct MdlEffectRenderSetting {
    RwRenderState state;
    u32 value;
} MdlEffectRenderSetting;

typedef struct MdlEffectSkySetting {
    u32 alpha;
    u32 test;
} MdlEffectSkySetting;

void FUN_003282e0(EffParticleInstance *instance);
void FUN_0034c390(MdlEffectInstance *effect);
void ObjectParticleDraw(u8 *particle);
extern MdlEffectRenderSetting gEffectRenderSettings[9];
extern MdlEffectSkySetting gEffectSkySettings[7];
extern u8 cGpffff9d40[7];
extern void FUN_00474820(MdlEffectRenderCallback *callback, u32 which, u32 state);

// FUN_00321360
void FUN_00321360(u32 layer)
{
    void *savedStates[9];
    void **modelRow;
    void **callbackRow;
    void **objectRow;
    void **particleRow;
    void **fontRow;
    void **filterRow;
    void **secondaryFilterRow;
    u32 i;
    u32 restore;
    s32 row;
    u32 index;
    u32 bucket;
    void **modelHead;
    MdlEffectInstance *model;
    MdlPoolKind6 *callbackItem;
    MdlPoolKind3 *objectItem;
    EffParticleInstance *particleItem;
    MdlPoolKind1 *fontItem;
    MdlPoolSprite *filterItem;
    MdlPoolSprite *secondaryItem;
    u32 settingIndex;
    const MdlEffectSkySetting *sky;
    u32 alpha;
    u32 test;

    for (i = 0; i < 9; i++) {
        const MdlEffectRenderSetting *setting = &gEffectRenderSettings[i];
        RwRenderStateGet(setting->state, &savedStates[i]);
        RwRenderStateSet(setting->state, (void *)setting->value);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    index = 0;
    row = (u16)layer;
    modelRow = gEffectPoolModels.heads[row];
    callbackRow = gEffectPoolCallbacks.heads[row];
    objectRow = gEffectPoolObjects.heads[row];
    particleRow = gEffectPoolParticles.heads[row];
    fontRow = gEffectPoolFonts.heads[row];
    filterRow = gEffectPoolFilters.heads[row];
    secondaryFilterRow = gEffectPoolSecondaryFilters.heads[row];
    for (; index < 7; index++) {
        bucket = cGpffff9d40[index];
        sky = &gEffectSkySettings[bucket];
        alpha = sky->alpha;
        test = sky->test;
        modelHead = &modelRow[bucket];
        model = *modelHead;
        if (model != NULL) {
            RpSkyRenderStateSet(2, (void *)test);
            RpSkyRenderStateSet(3, (void *)alpha);
            do {
                FUN_0034c390(model);
                model = model->next;
            } while (model != NULL);
            *modelHead = NULL;
            for (settingIndex = 0; settingIndex < 9; settingIndex++) {
                const MdlEffectRenderSetting *setting = &gEffectRenderSettings[settingIndex];
                RwRenderStateSet(setting->state, setting->value);
            }
        }
        {
            void **head = &callbackRow[bucket];
            callbackItem = *head;
            if (callbackItem != NULL) {
                RpSkyRenderStateSet(2, (void *)test);
                RpSkyRenderStateSet(3, (void *)alpha);
                do {
                    if (callbackItem->flags & 2) {
                        FUN_00474820(callbackItem->callback, 1, test);
                        FUN_00474820(callbackItem->callback, 2, alpha);
                    }
                    if (callbackItem->flags & 1) {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                    } else {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                    }
                    callbackItem->callback->render(callbackItem->callback);
                    callbackItem = callbackItem->next;
                } while (callbackItem != NULL);
                *head = NULL;
            }
        }
        {
            void **head = &objectRow[bucket];
            objectItem = *head;
            if (objectItem != NULL) {
                if (bucket == 0) {
                    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
                    RpSkyRenderStateSet(3, (void *)0x70003);
                } else {
                    RpSkyRenderStateSet(3, (void *)alpha);
                }
                RpSkyRenderStateSet(2, (void *)test);
                RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
                do {
                    if (objectItem->drawFlags & 1) {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                    } else {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                    }
                    ObjectParticleDraw((u8 *)objectItem);
                    objectItem = objectItem->next;
                } while (objectItem != NULL);
                *head = NULL;
                RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
                if (bucket == 0) {
                    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
                }
            }
        }
        {
            void **head = &particleRow[bucket];
            particleItem = *head;
            if (particleItem != NULL) {
                RpSkyRenderStateSet(2, (void *)test);
                RpSkyRenderStateSet(3, (void *)alpha);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                do {
                    FUN_003282e0(particleItem);
                    particleItem = particleItem->next;
                } while (particleItem != NULL);
                *head = NULL;
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            }
        }
        {
            void **head = &fontRow[bucket];
            fontItem = *head;
            if (fontItem != NULL) {
                RpSkyRenderStateSet(2, (void *)test);
                RpSkyRenderStateSet(3, (void *)alpha);
                do {
                    if (fontItem->drawFlags & 1) {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                    } else {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                    }
                    frFontDrawListDefault((DistortParticleInstance *)fontItem);
                    fontItem = fontItem->next;
                } while (fontItem != NULL);
                fontItem = *head;
                do {
                    if (fontItem->drawFlags & 1) {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                    } else {
                        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                    }
                    btlCameraResetToDefault((DistortParticleInstance *)fontItem);
                    fontItem = fontItem->next;
                } while (fontItem != NULL);
                *head = NULL;
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            }
        }
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        if (row >= 5) {
            void **head = &filterRow[bucket];
            filterItem = *head;
            if (filterItem != NULL) {
                RpSkyRenderStateSet(2, (void *)test);
                RpSkyRenderStateSet(3, (void *)alpha);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                do {
                    effBlurFilterCopiedDispatch(filterItem);
                    filterItem = filterItem->next;
                } while (filterItem != NULL);
                *head = NULL;
            }
            head = &secondaryFilterRow[bucket];
            secondaryItem = *head;
            if (secondaryItem != NULL) {
                RpSkyRenderStateSet(2, (void *)test);
                RpSkyRenderStateSet(3, (void *)alpha);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
                do {
                    FUN_0034ba90(secondaryItem);
                    secondaryItem = secondaryItem->next;
                } while (secondaryItem != NULL);
                *head = NULL;
            }
        }
    }
    for (restore = 0; restore < 9; restore++) {
        const MdlEffectRenderSetting *setting = &gEffectRenderSettings[restore];
        RwRenderStateSet(setting->state, savedStates[restore]);
    }
    RpSkyRenderStateSet(2, (void *)0x44);
    RpSkyRenderStateSet(3, (void *)0x717FB);
}


// FUN_00321A60
void *TnTaskUpdate(KwlnTask *task) {
    mdlEffectSeqStep();
    mdlEffectUpdateShakeFrame();
    if (gEffectLightState.updated != 0) {
        RpLightSetColor(kwlnGetAmbientLight(), &gEffectLightState.colors[0]);
        RpLightSetColor(func_00198580(), &gEffectLightState.colors[1]);
        RwFrameTransform(func_00198580()->object.object.parent, &gEffectLightState.matrix, rwCOMBINEREPLACE);
        gEffectLightState.updated = 0;
    }
    return NULL;
}


// FUN_00321B00
void *mdlEffectUpdateBackTask(KwlnTask *task)
{
  RwCamera *camera;
  u8 color[4];

  camera = (RwCamera *)FUN_00198590();
  if (RwCameraBeginUpdate(camera) != 0) {
    FUN_00321360(0);
    if (gMtScene->fldMajorId >= 0xc8) {
      RpSkyRenderStateSet(2, (void*)0x44);
      RpSkyRenderStateSet(3, (void*)0x717fb);
      RwRenderStateSet(rwRENDERSTATEFOGENABLE, (0));
      RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (0));
      RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (0));
      RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (2));
      RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (1));
      RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (0));
      mdlFileEmitMaskedFrame1Packet();
      color[0] = 0;
      color[1] = 0;
      color[2] = 0;
      color[3] = 0xff;
      FUN_00358460(color,0);
      mdlFileRestoreFrame1Packet();
    }
    camera = (RwCamera *)FUN_00198590();
    RwCameraEndUpdate(camera);
  }
  return NULL;
}


// FUN_00321C50
void *mdlEffectUpdateAttachTask(KwlnTask *task)
{
  RwCamera *camera;

  camera = (RwCamera *)FUN_00198590();
  if (RwCameraBeginUpdate(camera) != 0) {
    FUN_00321360(1);
    camera = (RwCamera *)FUN_00198590();
    RwCameraEndUpdate(camera);
  }

  return NULL;

}


// FUN_00321CB0
void *mdlEffectUpdate3dTask(KwlnTask *task)


{

  FUN_00321360(2);

  return NULL;

}


// FUN_00321CE0
void *mdlEffectUpdateFrontTask(KwlnTask *task)
{
  RwCamera *camera;

  camera = (RwCamera *)FUN_00198590();
  if (RwCameraBeginUpdate(camera) != 0) {
    FUN_00321360(3);
    camera = (RwCamera *)FUN_00198590();
    RwCameraEndUpdate(camera);
  }

  return NULL;

}


// FUN_00321D40
void *mdlEffectUpdateCustomTask(KwlnTask *task)
{
    RwMatrix savedMatrix;
    MdlEffectDevice *device;
    RwCamera *camera;

    if (iGpffffb850 != 0) {
        device = (MdlEffectDevice *)FUN_00198590();
        savedMatrix = ((MdlEffectFrame *)device->frame)->matrix;
        device = (MdlEffectDevice *)FUN_00198590();
        FUN_004cb7f0(device->frame, &gEffectLightState.frameMatrix, 0);
        camera = (RwCamera *)FUN_00198590();
        if (RwCameraBeginUpdate(camera) != 0) {
            FUN_00321360(4);
            camera = (RwCamera *)FUN_00198590();
            RwCameraEndUpdate(camera);
        }
        device = (MdlEffectDevice *)FUN_00198590();
        FUN_004cb7f0(device->frame, &savedMatrix, 0);
        iGpffffb850 = 0;
    }
    return NULL;
}


// FUN_00321E20
void *mdlEffectUpdate2dTask(KwlnTask *task)


{

  FUN_00321360(5);

  return NULL;

}


// FUN_00321E50
void *mdlEffectUpdateBustupTask(KwlnTask *task)
{
  RwCamera *camera;

  camera = (RwCamera *)FUN_00198590();
  if (RwCameraBeginUpdate(camera) != 0) {
    FUN_00321360(6);
    camera = (RwCamera *)FUN_00198590();
    RwCameraEndUpdate(camera);
  }

  return NULL;

}


// FUN_00321EB0
void *mdlEffectUpdateFadeTask(KwlnTask *task)
{
  RwCamera *camera;

  camera = (RwCamera *)FUN_00198590();
  if (RwCameraBeginUpdate(camera) != 0) {
    FUN_00321360(7);
    camera = (RwCamera *)FUN_00198590();
    RwCameraEndUpdate(camera);
  }

  return NULL;

}


// FUN_00321F10
void FUN_00321f10(u32 row)
{
    u16 index;
    void **row6;
    void **row0;
    void **row3;
    void **row2;
    void **row1;
    void **row5;
    void **row4;

    index = 0;
    row6 = gEffectPoolCallbacks.heads[row & 0xffff];
    row0 = gEffectPoolModels.heads[row & 0xffff];
    row3 = gEffectPoolObjects.heads[row & 0xffff];
    row2 = gEffectPoolParticles.heads[row & 0xffff];
    row1 = gEffectPoolFonts.heads[row & 0xffff];
    row5 = gEffectPoolFilters.heads[row & 0xffff];
    row4 = gEffectPoolSecondaryFilters.heads[row & 0xffff];
    while (index < 7) {
        row6[index] = 0;
        row0[index] = 0;
        row3[index] = 0;
        row2[index] = 0;
        row1[index] = 0;
        row5[index] = 0;
        row4[index] = 0;
        index++;
    }
}


// FUN_00321FE0


void func_00321fe0(void)


{

  FUN_00321360(8);

  return;

}


/* Publish a shared tint for both effect lights. */
static inline void mdlEffectSetLightTint(MdlEffectLightState *light, const RwRGBAReal *color)
{
    f32 r, g, b, a;
    light->updated = 1;
    r = color->r;
    g = color->g;
    b = color->b;
    a = color->a;
    light->colors[0].r = r;
    light->colors[0].g = g;
    light->colors[0].b = b;
    light->colors[0].a = a;
    light->colors[1].r = r;
    light->colors[1].g = g;
    light->colors[1].b = b;
    light->colors[1].a = a;
}

// FUN_00322010
void func_00322010(void)
{
    RwMatrix basis;
    RwRGBAReal color __attribute__((aligned(16))) = {0.6f, 0.6f, 0.6f, 1.0f};
    RtQuat rotation __attribute__((aligned(16))) = {{0.112f, 0.823f, -0.195f}, 0.517f};
    char path[256];
    HCdvd *archive;
    u32 index;
    KwlnTask *parent;

    memset(gEffectPoolCallbacks.heads, 0, sizeof(gEffectPoolCallbacks.heads));
    memset(gEffectPoolFilters.heads, 0, sizeof(gEffectPoolFilters.heads));
    memset(gEffectPoolSecondaryFilters.heads, 0, sizeof(gEffectPoolSecondaryFilters.heads));
    memset(gEffectPoolModels.heads, 0, sizeof(gEffectPoolModels.heads));
    memset(gEffectPoolObjects.heads, 0, sizeof(gEffectPoolObjects.heads));
    memset(gEffectPoolParticles.heads, 0, sizeof(gEffectPoolParticles.heads));
    memset(gEffectPoolFonts.heads, 0, sizeof(gEffectPoolFonts.heads));
    archive = H_Cdvd_Request("effect/effpack.bin", 1);
    H_Cdvd_ReadSync(archive);
    for (index = 0; index < 22; index++) {
        RwTexture **texture;
        RwTexture *loaded;

        sprintf(path, "effect/be_%04d.tmx", index + 1);
        texture = &gEffectTextures[index];
        loaded = RwTextureRead(path, NULL);
        *texture = loaded;
        loaded->filterAddressing = (loaded->filterAddressing & ~0xFF) | rwFILTERLINEAR;
        (*texture)->filterAddressing = ((*texture)->filterAddressing & ~0xFF00) | 0x1100; /* wrap in U and V */
    }
    H_Cdvd_Destroy(archive);
    effMiscRandInit(NULL, 0x12345678U);
    mdlEffectSetLightTint(&gEffectLightState, &color);

    RtQuatConvertToMatrix(&rotation, &basis);
    gEffectLightState.matrix = basis;
    uGpffffb850 = 0;
    RwMatrixSetIdentity(&gEffectLightState.frameMatrix);
    mdlEffectCacheDisplayRaster();
    FUN_00347d00();
    mdlEffectCreateCrossfadeTask();
    parent = kwlnTaskCreate(NULL, "effect_program", 0x40A, TnTaskUpdate, NULL, NULL);
    kwlnTaskCreate(parent, "effect_back", 0x823, mdlEffectUpdateBackTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_attach", 0x82F, mdlEffectUpdateAttachTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_3d", 0xC3D, mdlEffectUpdate3dTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_front", 0x1056, mdlEffectUpdateFrontTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_custom", 0x105A, mdlEffectUpdateCustomTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_2d", 0x1492, mdlEffectUpdate2dTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_bustup", 0x18B1, mdlEffectUpdateBustupTask, NULL, NULL);
    kwlnTaskCreate(parent, "effect_fade", 0x1CD4, mdlEffectUpdateFadeTask, NULL, NULL);
}


// FUN_00322530
u32 FUN_00322530(int source)
{
    MdlEffectTrackResource *resource;
    MdlEffectTrackInstance *instance;
    u32 block;

    resource = 0;
    if (source != 0) {
        resource = FUN_00322880((const u8*)source);
    }
    block = (u32)RwMalloc(resource->trackCount * sizeof(MdlEffectTrack) + sizeof(MdlEffectTrackInstance), 0x40000);
    instance = (MdlEffectTrackInstance *)block;
    instance->resource = resource;
    instance->tracks = (MdlEffectTrack *)(instance + 1);
    FUN_003226b0(instance, 0);
    instance->active = 1;
    return block;
}


// FUN_003225D0
u32 FUN_003225d0(int *handle)
{
    MdlEffectTrackResource *resource;
    MdlEffectTrackInstance *instance;
    u32 block;

    resource = *(MdlEffectTrackResource **)handle;
    resource->references = resource->references + 1;
    block = (u32)RwMalloc(resource->trackCount * sizeof(MdlEffectTrack) + sizeof(MdlEffectTrackInstance), 0x40000);
    instance = (MdlEffectTrackInstance *)block;
    instance->resource = resource;
    instance->tracks = (MdlEffectTrack *)(instance + 1);
    FUN_003226b0(instance, 0);
    instance->active = 1;
    return block;
}


// FUN_00322660
void FUN_00322660(int instance)
{
    FUN_00322a20(*(u32 *)instance);
    RwFree((void *)instance);
}


typedef struct MdlEffectTrackGroupEntry {
    s16 entryIndex;
    s16 startDelay;
    u8 otherData[20];
} MdlEffectTrackGroupEntry;

/* The grouped, paired and single-entry setup all initialize the same four fields. */
static inline void mdlEffectInitTrack(MdlEffectTrack* track, const MdlEffectResourceEntry* resource,
                                      const MdlEffectTrackFrame* frames)
{
    track->frame = 0;
    track->active = frames->delay;
    track->resource = resource;
    track->frames = frames;
}

/* Measured: FUN_003226b0 nd 2 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003226B0
void FUN_003226b0(MdlEffectTrackInstance* instance, s32 entryIndex)
{
    MdlEffectTrackResource* resource = instance->resource;
    const MdlEffectResourceEntry* entry = &((const MdlEffectResourceEntry*)resource->entries)[entryIndex];
    if (entry->count != 0) {
        if (entry->kind & 0x10000000) {
            const MdlEffectTrackGroupEntry* group;
            u32 i;
            instance->flags = 0x10000000;
            instance->entryIndex = entryIndex;
            instance->trackCount = entry->count;
            group = (const MdlEffectTrackGroupEntry*)(resource->image + entry->payloadOffset);
            for (i = 0; i < entry->count; i++) {
                MdlEffectTrack* track = &instance->tracks[i];
                const MdlEffectTrackGroupEntry* groupEntry = &group[i];
                const MdlEffectResourceEntry* trackEntry = &((const MdlEffectResourceEntry*)resource->entries)[groupEntry->entryIndex];
                const MdlEffectTrackFrame* frames = (const MdlEffectTrackFrame*)(resource->image + trackEntry->payloadOffset);
                mdlEffectInitTrack(track, trackEntry, frames);
                instance->tracks[i].frame = -groupEntry->startDelay;
            }
        } else if (entry->flags & 0xc0) {
            MdlEffectTrack* tracks;
            const MdlEffectResourceEntry* trackEntry;
            const MdlEffectTrackFrame* frames;
            instance->flags = entry->flags;
            instance->entryIndex = entryIndex;
            instance->trackCount = 2;
            tracks = instance->tracks;
            trackEntry = &((const MdlEffectResourceEntry*)resource->entries)[entryIndex];
            frames = (const MdlEffectTrackFrame*)(resource->image + trackEntry->payloadOffset);
            mdlEffectInitTrack(&tracks[0], trackEntry, frames);
            tracks = instance->tracks;
            trackEntry = &((const MdlEffectResourceEntry*)resource->entries)[entryIndex + 1];
            frames = (const MdlEffectTrackFrame*)(resource->image + trackEntry->payloadOffset);
            mdlEffectInitTrack(&tracks[1], trackEntry, frames);
        } else {
            MdlEffectTrack* tracks;
            const MdlEffectResourceEntry* trackEntry;
            const MdlEffectTrackFrame* frames;
            instance->flags = 0;
            instance->entryIndex = entryIndex;
            instance->trackCount = 1;
            tracks = instance->tracks;
            trackEntry = &((const MdlEffectResourceEntry*)resource->entries)[entryIndex];
            frames = (const MdlEffectTrackFrame*)(resource->image + trackEntry->payloadOffset);
            mdlEffectInitTrack(&tracks[0], trackEntry, frames);
        }
        instance->active = 1;
    }
}
#pragma pop


typedef struct MdlEffectResourceImageHeader {
    s32 streamTableOffset;
    s32 entryCount;
} MdlEffectResourceImageHeader;

typedef struct MdlEffectStreamTableHeader {
    s32 streamCount;
} MdlEffectStreamTableHeader;

/* Measured: FUN_00322880 nd 118 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00322880
MdlEffectTrackResource* FUN_00322880(const u8* source)
{
    const MdlEffectResourceImageHeader* sourceHeader = (const MdlEffectResourceImageHeader*)source;
    const MdlEffectStreamTableHeader* streamHeader;
    MdlEffectTrackResource* resource;
    const s32* streamOffset;
    u8* image;
    s32 streamCount;
    s32 entryCount;
    s32 entryIndex;
    s32 i;

    streamHeader = (const MdlEffectStreamTableHeader*)(source + sourceHeader->streamTableOffset);
    streamCount = streamHeader->streamCount;
    streamOffset = (const s32*)(streamHeader + 1);
    resource = RwMalloc(sourceHeader->streamTableOffset + sizeof(*resource) + streamCount * sizeof(u32), 0x40000);
    resource->allocation = (u8*)resource;
    image = (u8*)(resource + 1);
    memcpy(image, source, sourceHeader->streamTableOffset);
    resource->image = image;
    resource->entries = image + sizeof(*sourceHeader);
    resource->streamCount = streamCount;
    {
        const MdlEffectResourceImageHeader* copiedHeader = (const MdlEffectResourceImageHeader*)resource->image;
        u8* table = (u8*)(copiedHeader + 1);
        table += copiedHeader->streamTableOffset;
        resource->streams = (RwTexture **)table;
    }
    for (i = 0; i < streamCount; i++) {
        const u8* packedStream = source + *streamOffset;
        RwTexture *texture = FUN_003210c0((const TmxHeader *)packedStream);
        resource->streams[i] = texture;
        streamOffset++;
    }
    resource->references = 1;
    resource->trackCount = 1;
    entryCount = ((const MdlEffectResourceImageHeader*)resource->image)->entryCount;
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        const MdlEffectResourceEntry* entry = &((const MdlEffectResourceEntry*)resource->entries)[entryIndex];
        if (entry->kind & 0x10000000) {
            resource->trackCount = entry->count;
        } else if (entry->flags & 0x40) {
            resource->trackCount = 2;
        } else if (entry->flags & 0x80) {
            resource->trackCount = 2;
        }
    }
    return resource;
}
#pragma pop


// FUN_00322A20
void FUN_00322a20(int object)
{
    MdlEffectRasterList *list;
    u32 references;
    int index;

    list = (MdlEffectRasterList *)object;
    references = list->references - 1;
    list->references = references;
    if (references == 0) {
        for (index = 0; index < list->count; index = index + 1) {
            RwTextureDestroy(list->textures[index]);
        }
        RwFree((void *)(list->buffer));
    }
}


// FUN_00322AB0
void mdlEffectAdvanceTrackQuad(MdlEffectTrackInstance *player, MdlEffectTrack *track, MdlEffectTrackOutput *output)
{
    f32 height;
    f32 width;
    f32 originY;
    f32 originX;
    f32 textureWidth;
    f32 textureHeight;
    s32 flags;
    s32 delay;
    s32 frameValue;
    u32 nextFrame;
    u32 frameIndex;
    RwTexture *texture;
    MdlEffectTrackResource *resource;
    const MdlEffectTrackFrame *frame;
    RwRaster *raster;
    const MdlEffectResourceEntry *entry;

    resource = player->resource;
    entry = track->resource;
    if ((entry->kind & 0x10000000) == 0) {
        delay = track->active;
        if (delay <= 0) {
            nextFrame = track->frame + 1;
            track->frame = nextFrame;
            if (nextFrame >= entry->count) {
                if ((entry->kind & 0x10) != 0) {
                    player->active = 0;
                    track->frame = entry->count - 1;
                } else {
                    track->frame = 0;
                }
            }
            {
                const MdlEffectTrackFrame* frames = track->frames;
                track->active = frames[track->frame].delay;
            }
        } else {
            track->active = delay - 1;
        }
        frameIndex = track->frame;
        frame = &(track->frames)[frameIndex];
        flags = entry->kind;
        if ((flags & 1) != 0) {
            frameValue = ((s32 *)(resource->image + entry->frameValuesOffset))[frameIndex];
        } else {
            frameValue = -1;
        }
        output->frameValue = frameValue;
        texture = resource->streams[frame->textureIndex];
        raster = texture->raster;
        textureWidth = (f32)raster->width;
        textureHeight = (f32)raster->height;
        flags = entry->kind;
        if ((flags & 2) != 0) {
            output->mode = 2;
        } else if ((flags & 4) != 0) {
            output->mode = 3;
        } else {
            output->mode = 1;
        }
        output->value = frame->value;
        originX = (f32)frame->originX;
        originY = (f32)frame->originY;
        width = (f32)frame->width;
        height = (f32)frame->height;
        output->u0 =
            (f32)((s32)frame->left >> 4) / textureWidth;
        output->v0 =
            (f32)((s32)frame->top >> 4) / textureHeight;
        output->u1 =
            (f32)((s32)frame->right >> 4) / textureWidth;
        output->v1 =
            (f32)((s32)frame->bottom >> 4) / textureHeight;
        width = width / 2.0f;
        height = height / 2.0f;
        output->left = width - originX;
        output->top = height - originY;
        output->right = width;
        output->bottom = height;
        output->textureWidth = textureWidth;
        output->textureHeight = textureHeight;
        output->texture = texture;
    }
}


// FUN_00322D10
void mdlEffectEvalSubPose(int instance, MdlEffectTrackOutput *output)
{
  mdlEffectAdvanceTrackQuad((MdlEffectTrackInstance *)instance, ((MdlEffectTrackInstance *)instance)->tracks, output);
}


/* Removing this loses FUN_00322d40 (MATCH nd0 -> MISMATCH nd45) - measured W161. */
// FUN_00322D40
#pragma opt_loop_invariants on
void mdlEffectWrapTrackFrames(int instance, u32 frame)
{
    int trackCount;
    MdlEffectTrack *track;
    int trackIndex;

    trackCount = ((MdlEffectTrackInstance *)instance)->trackCount;
    for (trackIndex = 0; trackIndex < trackCount; trackIndex = trackIndex + 1) {
        track = ((MdlEffectTrackInstance *)instance)->tracks + trackIndex;
        track->frame = frame % track->resource->count;
        track->active = 1;
    }
}
#pragma opt_loop_invariants off


// FUN_00322DA0
RwTexture *FUN_00322da0(int *handle, int index)
{
    return ((MdlEffectTable *)*handle)->entries[index];
}


// FUN_00322DC0
u32 FUN_00322dc0(u32 *source)
{
    RwTexture *texture;
    u32 raw;
    u32 count;
    MdlEffectFrameDuration *entry;
    const u8 *data;
    u32 index;
    MdlEffectFrameAnim *anim;
    int total;
    u32 elementCount;
    u32 frameIndex;

    count = ((MdlEffectFrameAnim *)source)->count;
    raw = (u32)RwMalloc(count * sizeof(MdlEffectFrameDuration) + sizeof(MdlEffectFrameAnim) + count * 4, 0x40000);
    anim = (MdlEffectFrameAnim *)raw;
    anim->durations = (MdlEffectFrameDuration *)(anim + 1);
    anim->frames = (RwTexture **)(anim->durations + count);
    anim->references = 0;
    anim->mark = 0xffffffff;
    anim->self = anim;
    memcpy((void *)raw, source, 0x10);
    entry = (MdlEffectFrameDuration *)(source + 4);
    data = (const u8 *)(entry + count);
    for (index = 0; index < count; index = index + 1) {
        memcpy(&anim->durations[index], entry, sizeof(MdlEffectFrameDuration));
        texture = FUN_003210c0((const TmxHeader *)data);
        anim->frames[index] = texture;
        data = data + entry->size;
        entry = entry + 1;
    }
    total = 0;
    frameIndex = 0;
    elementCount = anim->count;
    for (; frameIndex < elementCount; frameIndex = frameIndex + 1) {
        total = total + 1;
        total = total + anim->durations[frameIndex].duration;
    }
    anim->total = total;
    anim->references = anim->references + 1;
    return raw;
}


// FUN_00322F20
void FUN_00322f20(int object)
{
    MdlEffectRasterSet *set;
    u32 index;

    set = (MdlEffectRasterSet *)object;
    set->references = set->references - 1;
    if (set->references == 0) {
        for (index = 0; index < set->count; index = index + 1) {
            RwTextureDestroy(set->textures[index]);
        }
        RwFree((void *)(set->buffer));
    }
}


// FUN_00322FB0
u32 FUN_00322fb0(u32 resource)
{
    ((MdlEffectResource *)resource)->references = ((MdlEffectResource *)resource)->references + 1;
    return resource;
}


// FUN_00322FD0
void FUN_00322fd0(int resource, u32 frame, MdlEffectFrameResult *out)
{
    MdlEffectFrameAnim *anim;
    MdlEffectFrameResult *result;
    MdlEffectFrameDuration *durations;
    RwTexture *entry;
    RwRaster *raster;
    u32 i;
    u32 count;
    u32 time;
    int index;
    u32 elapsed;

    anim = (MdlEffectFrameAnim *)resource;
    result = out;
    time = 0;
    index = -1;
    count = anim->count;
    if (count == 1) {
        index = 0;
    } else {
        if ((anim->flags & 1) != 0) {
            time = frame % anim->total;
        } else if (frame >= anim->total) {
            index = count - 1;
        } else {
            time = frame;
        }
        if (index == -1) {
            durations = anim->durations;
            elapsed = 0;
            for (i = 0; i < count; i++, durations++) {
                if (time <= elapsed + durations->duration) {
                    index = i;
                    break;
                } else {
                    elapsed = elapsed + durations->duration + 1;
                }
            }
        }
    }
    result->alpha = 1.0f;
    result->scale = ((anim->flags & 4) != 0) ? 2.0f : 1.0f;
    entry = anim->frames[index];
    result->frame = entry;
    raster = entry->raster;
    result->width = (float)raster->width;
    result->height = (float)raster->height;
}


// FUN_003230F0
void *FUN_003230f0(s32 vertexCount, s32 triangleCount, s32 flags)
{
    struct {
        RwRGBAReal color;
    } lighting;
    MdlEffectGeometryLight *light;
    u32 material;
    MdlEffectSingleClone *clone;
    u32 frame;
    u32 geometry;
    u32 atomic;

    clone = (MdlEffectSingleClone *)RwMalloc(sizeof(MdlEffectSingleClone), 0x40000);
    frame = (u32)func_004caf10();
    atomic = func_00491880();
    material = func_00494be0();
    geometry = func_00493710(vertexCount, triangleCount, flags);
    RpAtomicSetFrame(atomic, frame);
    lighting.color.r = 0.0f;
    lighting.color.g = 0.0f;
    lighting.color.b = 0.0f;
    lighting.color.a = 1e+10f;
    light = ((MdlEffectGeometryHead *)geometry)->light;
    light->ambient = lighting.color;
    func_004919b0(atomic, geometry, 0);
    func_00493b60(geometry);
    clone->id = 5;
    clone->flags = flags;
    clone->vertexCount = (short)vertexCount;
    clone->triangleCount = (short)triangleCount;
    clone->frame = frame;
    clone->atomic = atomic;
    clone->material = material;
    clone->unk18 = 0;
    return clone;
}


/* measured: mdlEffectCreateStripGeometry nd 41 -> 0; keep the indices per row outside the inner loop. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00323240
EffGeometryBlock *mdlEffectCreateStripGeometry(u16 segmentCount, const u16 *indices, u16 rowWidth, s32 flags)
{
    EffGeometryBlock *block;
    RpGeometry *geometry;
    RpMaterial *material;
    RpTriangle *triangle;
    s32 segment;
    s32 index;
    u16 base;
    s32 rowTriangles = (rowWidth - 1) * 2;
    s32 rowIndices = rowTriangles * 3;

    block = FUN_003230f0((segmentCount + 1) * rowWidth, segmentCount * rowTriangles, flags);
    geometry = ((RpAtomic*)block->atomic)->geometry;
    material = (RpMaterial*)block->material;
    triangle = geometry->triangles;
    base = 0;
    for (segment = 0; segment < segmentCount; segment++) {
        for (index = 0; index < rowIndices; index += 3) {
            const u16 *vertex = &indices[index];
            func_00493210(geometry, triangle, base + vertex[0], base + vertex[1], base + vertex[2]);
            func_00493230(geometry, triangle, material);
            triangle++;
        }
        base += rowWidth;
    }
    return block;
}
#pragma pop


/* measured: FUN_003233a0 nd 41 -> 0 by hoisting the row index count. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003233A0
EffGeometryBlock* FUN_003233a0(u32 partCount, u32 triangleCount, u16 rowWidth, const u16* indices, s32 flags)
{
    EffGeometryBlock* block;
    RpGeometry* geometry;
    RpMaterial* material;
    RpTriangle* triangle;
    s32 parts;
    s32 part;
    s32 index;
    s32 rowIndices;
    u16 base;

    rowIndices = (u16)triangleCount * 3;
    parts = (u16)partCount;
    block = FUN_003230f0(parts * rowWidth, parts * (u16)triangleCount, flags);
    geometry = ((RpAtomic*)block->atomic)->geometry;
    material = (RpMaterial*)block->material;
    triangle = geometry->triangles;
    base = 0;
    for (part = 0; part < parts; part++) {
        for (index = 0; index < rowIndices; index += 3) {
            const u16* vertex = &indices[index];
            func_00493210(geometry, triangle, base + vertex[0], base + vertex[1], base + vertex[2]);
            func_00493230(geometry, triangle, material);
            triangle++;
        }
        base += rowWidth;
    }
    return block;
}
#pragma pop


/* PTank's private extension pointer is registered at a runtime offset in RpAtomic. */
typedef struct EffectPTankUV {
    f32 u, v;
} EffectPTankUV;

typedef struct EffectPTankPrivate {
    u32 maxCount;
    s32 activeCount;
    u8 pad08[0x38];
    u32 instanceFlags;
    u8 pad44[0x70];
    RwBool vertexAlphaBlend;
    u8 padB8[0x28];
    EffectPTankUV constantUV[2];
} EffectPTankPrivate;


#define EFF_PTANK_BLOCK_SIZE 0x1C /* the first 0x1C bytes of the EffGeometryBlock layout */
extern s32 DAT_007ce770;
extern const EffectPTankUV gEffectPTankConstantUV[2];
#define EFFECT_PTANK(atomic) (*RWPLUGINOFFSET(EffectPTankPrivate *, (atomic), DAT_007ce770))

// FUN_003234F0
EffGeometryBlock *FUN_003234f0(u16 capacity, s32 flags)
{
    EffGeometryBlock *block;
    RwFrame *frame;

    block = RwMalloc(EFF_PTANK_BLOCK_SIZE, 0x40000);
    block->kind = 3;
    block->flags = flags;
    block->source.unk08 = 0;
    block->source.sourceId = capacity;
    block->material = NULL;
    block->previous = 0;
    block->atomic = RpPTankAtomicCreate(capacity, flags, 2);
    frame = func_004caf10();
    block->frame = frame;
    RpAtomicSetFrame(block->atomic, frame);
    EFFECT_PTANK(block->atomic)->vertexAlphaBlend = TRUE;
    if ((flags & 0x80000) != 0) {
        memcpy(EFFECT_PTANK(block->atomic)->constantUV, gEffectPTankConstantUV, sizeof(gEffectPTankConstantUV));
        EFFECT_PTANK(block->atomic)->instanceFlags |= 0x80000;
    }
    EFFECT_PTANK(block->atomic)->instanceFlags |= 0x800000;
    EFFECT_PTANK(block->atomic)->activeCount = 0;
    return block;
}


// FUN_00323640
EffGeometryBlock *GeometryCloneBlock(EffGeometryBlock *source)
{
    EffGeometryBlock *self;
    EffGeometryBlock *copy;
    RpMaterial *material;
    RpMaterial *copiedMaterial;
    RwTexture *sourceTexture;
    RwTexture *materialTexture;
    s32 triangleIndex;
    RpGeometry *sourceGeometry;
    RpGeometry *copyGeometry;
    RpTriangle *sourceTriangle;
    RpTriangle *copyTriangle;
    self = source;

    if (self->kind & 2) {
        copy = FUN_003234f0(self->source.sourceId, self->flags);
        sourceTexture = self->atomic->geometry->matList.materials[0]->texture;
        if (sourceTexture != 0) {
            copiedMaterial = copy->atomic->geometry->matList.materials[0];
            RpMaterialSetTexture(copiedMaterial, sourceTexture);
        }
    } else {
        copy = FUN_003230f0(self->vertexCount, self->triangleCount, self->flags);
        material = copy->material;
        sourceGeometry = self->atomic->geometry;
        copyGeometry = copy->atomic->geometry;
        materialTexture = ((RpMaterial *)self->material)->texture;
        if (materialTexture != 0) {
            RpMaterialSetTexture(material, materialTexture);
        }
        RpGeometryLock(sourceGeometry, 1);
        sourceTriangle = sourceGeometry->triangles;
        copyTriangle = copyGeometry->triangles;
        triangleIndex = 0;
        while (triangleIndex < self->triangleCount) {
            copyTriangle->vertIndex[0] = sourceTriangle->vertIndex[0];
            copyTriangle->vertIndex[1] = sourceTriangle->vertIndex[1];
            copyTriangle->vertIndex[2] = sourceTriangle->vertIndex[2];
            func_00493230(copyGeometry, copyTriangle, material);
            sourceTriangle += 1;
            copyTriangle += 1;
            triangleIndex += 1;
        }
        RpGeometryUnlock(sourceGeometry);
    }
    return copy;
}


// FUN_003237C0
void GeometryBlockDestroy(EffGeometryBlock *block)
{
    s32 resource = (s32)block->atomic;
    if (resource != 0) {
        if (block->kind & 2) {
            thunk_FUN_00491a80(resource);
        } else {
            func_00491a80(resource);
        }
    }
    resource = (s32)block->frame;
    if (resource != 0) {
        FUN_004caf80(resource);
    }
    resource = (s32)block->material;
    if (resource != 0) {
        func_00494cc0(resource);
    }
    RwFree(block);
}


// FUN_00323880
void GeometryBlockSetFrameMatrix(EffGeometryBlock *block, RwV3d *translation, void *basis, f32 scale)
{
    RwMatrix matrix;

    GeometryMatrixBuild(&matrix, (void *)translation, basis, scale);
    RwFrameTransform((RwFrame*)(block->frame), (const RwMatrix*)(&matrix), 0);
}


// FUN_003238D0
void FUN_003238d0(EffGeometryBlock *block, RwV3d *translation, void *basis, RwV3d *scale)
{
    RwMatrix matrix;

    GeometryMatrixBuildCombined(&matrix, (void *)translation, (s32)basis, (void *)scale);
    RwFrameTransform((RwFrame*)(block->frame), (const RwMatrix*)(&matrix), 0);
}


// FUN_00323920
void GeometryMatrixBuild(RwMatrix *matrix, void *translation, const f32 *basis, f32 scale)
{
    RwV3d vector;

    if (basis != 0) {
        mdlEffectBuildBasisRows(matrix, basis);
    } else {
        matrix->at.z = 1.0f;
        matrix->up.y = 1.0f;
        matrix->right.x = 1.0f;
        matrix->up.x = 0.0f;
        matrix->right.z = 0.0f;
        matrix->right.y = 0.0f;
        matrix->at.y = 0.0f;
        matrix->at.x = 0.0f;
        matrix->up.z = 0.0f;
        matrix->pos.z = 0.0f;
        matrix->pos.y = 0.0f;
        matrix->pos.x = 0.0f;
        matrix->flags |= 0x20003;
    }
    if (scale != 1.0f) {
        vector.z = scale;
        vector.y = scale;
        vector.x = scale;
        RwMatrixScale(matrix, &vector, 2);
    }
    if (translation != 0) {
        vector.x = ((RwV3d *)translation)->x;
        vector.y = ((RwV3d *)translation)->y;
        vector.z = ((RwV3d *)translation)->z;
        RwMatrixTranslate(matrix, &vector, 2);
    }
}


// FUN_00323A30
void GeometryMatrixBuildCombined(RwMatrix *matrix, void *translation, s32 basis, void *scale)
{
    RwV3d vector;
    RwMatrix other;
    RwMatrix local;

    if (scale != 0) {
        vector.x = ((RwV3d *)scale)->x;
        vector.y = ((RwV3d *)scale)->y;
        vector.z = ((RwV3d *)scale)->z;
        RwMatrixScale(&local, &vector, 0);
    } else {
        local.at.z = 1.0f;
        local.up.y = 1.0f;
        local.right.x = 1.0f;
        local.up.x = 0.0f;
        local.right.z = 0.0f;
        local.right.y = 0.0f;
        local.at.y = 0.0f;
        local.at.x = 0.0f;
        local.up.z = 0.0f;
        local.pos.z = 0.0f;
        local.pos.y = 0.0f;
        local.pos.x = 0.0f;
        local.flags |= 0x20003;
    }
    if (basis != 0) {
        mdlEffectBuildBasisRows(&other, (const f32*)basis);
        FUN_004c2f30(matrix, &local, &other);
    } else {
        *matrix = local;
    }
    if (translation != 0) {
        vector.x = ((RwV3d *)translation)->x;
        vector.y = ((RwV3d *)translation)->y;
        vector.z = ((RwV3d *)translation)->z;
        RwMatrixTranslate(matrix, &vector, 2);
    }
}


// FUN_00323B90
void GeometryBlockSetTextureFromHandle(EffGeometryBlock *block, int handle)
{
    RwTexture *texture = FUN_003210c0((const TmxHeader *)handle);

    RpMaterialSetTexture(block->material, texture);
    RwTextureDestroy(texture);
}

// FUN_00323BF0
void GeometryBlockGetTextureInfo(EffGeometryBlock *block, EffTextureInfo *info)
{
  RwTexture *texture;
  RwRaster *raster;

  texture = block->material->texture;
  info->texture = texture;

  if (texture != NULL) {
    raster = texture->raster;
    info->width = raster->width;
    info->height = raster->height;
  }

  return;
}


// FUN_00323C20
EffMultipartBlock *FUN_00323c20(s32 partCount, s32 verticesPerPart, s32 trianglesPerPart, s32 flags)
{
    EffMultipartBlock *clone;
    u32 frame __attribute__((aligned(16)));
    struct {
        RwRGBAReal color;
    } lighting;
    MdlEffectGeometryLight *light;
    u32 entryValue;
    u32 geometry;
    u32 atomic;
    u32 parts;
    u16 index;
    u32 vertexCount;
    u32 indexCount;
    u32 *entryData;

    parts = (u16)partCount;
    clone = RwMalloc(parts * 4 + sizeof(EffMultipartBlock), 0x40000);
    frame = (u32)func_004caf10();
    atomic = func_00491880();
    vertexCount = (u16)trianglesPerPart * parts;
    indexCount = (u16)verticesPerPart * parts;
    geometry = func_00493710(indexCount, vertexCount, flags);
    entryData = (u32 *)(clone + 1);
    for (index = 0; (int)index < (int)parts; index++) {
        entryValue = func_00494be0();
        entryData[index] = entryValue;
    }
    RpAtomicSetFrame(atomic, frame);
    light = ((MdlEffectGeometryHead *)geometry)->light;
    lighting.color.r = 0.0f;
    lighting.color.g = 0.0f;
    lighting.color.b = 0.0f;
    lighting.color.a = 1e+10f;
    light->ambient = lighting.color;
    func_004919b0(atomic, geometry, 0);
    func_00493b60(geometry);
    clone->kind = 5;
    clone->flags = flags;
    clone->vertexCount = verticesPerPart;
    clone->trianglesPerPart = trianglesPerPart;
    clone->frame = frame;
    clone->atomic = (RpAtomic *)atomic;
    clone->unk14 = 0;
    clone->unk18 = 0;
    clone->partCount = partCount;
    clone->indexCount = (short)indexCount;
    clone->triangleCount = (short)vertexCount;
    clone->materials = (RpMaterial **)entryData;
    clone->tint[0] = 0xff;
    clone->tint[1] = 0xff;
    clone->tint[2] = 0xff;
    clone->tint[3] = 0xff;
    return clone;
}


/* measured: multipart indexed assembly nd 120 -> 9 by hoisting the row index count;
 * -> 0 with both inner loop counters declared at function scope. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00323E10
EffMultipartBlock* FUN_00323e10(u32 partCount, u32 rowCount, u32 trianglesPerRow, u16 rowWidth,
                                      const u16* indices, s32 flags)
{
    EffMultipartBlock *block;
    RpGeometry *geometry;
    RpMaterial **materials;
    RpTriangle *triangle;
    s32 rows;
    s32 row;
    s32 index;
    s32 part;
    s32 rowIndices;
    u16 base;

    rowIndices = (u16)trianglesPerRow * 3;
    rows = (u16)rowCount;
    block = FUN_00323c20(partCount, (u16)(rows * rowWidth),
                                                  (u16)(rows * (u16)trianglesPerRow), flags);
    geometry = block->atomic->geometry;
    materials = block->materials;
    triangle = geometry->triangles;
    base = 0;
    for (part = 0; part < (u16)partCount; part++) {
        RpMaterial** material;
        row = 0;
        material = &materials[part];
        while (row < rows) {
            for (index = 0; index < rowIndices; index += 3) {
                const u16* vertex = &indices[index];
                func_00493210(geometry, triangle, base + vertex[0], base + vertex[1], base + vertex[2]);
                func_00493230(geometry, triangle, *material);
                triangle++;
            }
            base += rowWidth;
            row++;
        }
    }
    return block;
}
#pragma pop


/* measured: mdlEffectCreateMultipartStripGeometry nd 227 -> 0; hoist the shared row index count. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00323FB0
EffMultipartBlock *mdlEffectCreateMultipartStripGeometry(u32 partCount, u32 segmentCount, const u16 *indices, u16 rowWidth, s32 flags)
{
    EffMultipartBlock *block;
    RpGeometry *geometry;
    RpMaterial **materials;
    RpTriangle *triangle;
    s32 index;
    s32 part;
    u16 base;
    s32 rowTriangles = (rowWidth - 1) * 2;
    s32 rowIndices = rowTriangles * 3;

    s32 segments = (u16)segmentCount;

    block = FUN_00323c20(partCount, (u16)((segments + 1) * rowWidth), (u16)(segments * rowTriangles), flags);
    geometry = block->atomic->geometry;
    materials = block->materials;
    triangle = geometry->triangles;
    base = 0;
    for (part = 0; part < (u16)partCount; part++) {
        s32 segment = 0;
        RpMaterial **material = &materials[part];
        for (; segment < segments; segment++) {
            for (index = 0; index < rowIndices; index += 3) {
                const u16 *vertex = &indices[index];
                func_00493210(geometry, triangle, base + vertex[0], base + vertex[1], base + vertex[2]);
                func_00493230(geometry, triangle, *material);
                triangle++;
            }
            base += rowWidth;
        }
        base += rowWidth;
    }
    return block;
}
#pragma pop


// FUN_00324160
EffMultipartBlock *mdlEffectCloneMultipartGeometry(EffMultipartBlock *source)
{
  EffMultipartBlock *clone;
  RpMaterial **materials;
  s32 partIndex;
  RpGeometry *sourceGeometry;
  RpGeometry *cloneGeometry;
  RpTriangle *triangle;
  RpMaterial **materialSlot;
  s32 index;
  EffMultipartBlock *geometry;

  clone = FUN_00323c20((u16)source->partCount,
                       source->vertexCount,
                       source->trianglesPerPart,
                       source->flags);
  materials = clone->materials;
  sourceGeometry = source->atomic->geometry;
  cloneGeometry = clone->atomic->geometry;
  geometry = source;

  index = 0;
  while (index < geometry->partCount) {
    RpMaterial *material;

    material = source->materials[index];
    if (material->texture != NULL) {
      RpMaterialSetTexture(materials[index], material->texture);
    }
    index += 1;
  }

  RpGeometryLock(sourceGeometry, 1);

  {
    RpTriangle *src;
    RpTriangle *dst;
    s32 triangleIndex;

    src = sourceGeometry->triangles;
    dst = cloneGeometry->triangles;
    triangle = dst;
    for (triangleIndex = 0; triangleIndex < source->triangleCount; triangleIndex++) {
      dst->vertIndex[0] = src->vertIndex[0];
      dst->vertIndex[1] = src->vertIndex[1];
      dst->vertIndex[2] = src->vertIndex[2];
      src += 1;
      dst += 1;
    }
  }

  partIndex = 0;
  while (partIndex < geometry->partCount) {
    index = 0;
    materialSlot = materials + partIndex;
    while (index < (s16)geometry->trianglesPerPart) {
      func_00493230(cloneGeometry, triangle, *materialSlot);
      triangle += 1;
      index += 1;
    }
    partIndex += 1;
  }

  RpGeometryUnlock(sourceGeometry);
  return clone;
}


// FUN_00324310
void mdlEffectDestroyMultipartGeometry(EffMultipartBlock *block)
{
    u16 index;

    if (block->atomic != 0) {
        func_00491a80(block->atomic);
    }
    if (block->frame != 0) {
        FUN_004caf80(block->frame);
    }
    if (block->materials != NULL) {
        for (index = 0; index < block->partCount; index++) {
            func_00494cc0(block->materials[index]);
        }
    }
    RwFree(block);
}


// FUN_003243F0
void mdlEffectSetGeometryTexture(EffMultipartBlock *block, RwTexture *texture)
{
    u16 index;

    for (index = 0; index < block->partCount; index++) {
        RpMaterialSetTexture(block->materials[index], texture);
    }
}


// FUN_00324470
void FUN_00324470(float scale, EffMultipartBlock *block, u32 *translation, const f32 *basis)
{
    RwMatrix matrix;

    GeometryMatrixBuild(&matrix, (void *)translation, basis, scale);
    RwFrameTransform((RwFrame*)block->frame, (const RwMatrix*)(&matrix), 0);
}


// FUN_003244C0
void FUN_003244c0(EffMultipartBlock *block, RwV3d *translation, void *basis, RwV3d *scale)
{
    RwMatrix matrix;

    GeometryMatrixBuildCombined(&matrix, (void *)translation, (s32)basis, (void *)scale);
    RwFrameTransform((RwFrame*)block->frame, (const RwMatrix*)(&matrix), 0);
}


// FUN_00324510
void mdlEffectUploadGeometryTexture(EffMultipartBlock *block, int source)
{
    u16 index;
    RwTexture *texture;

    texture = FUN_003210c0((const TmxHeader *)source);
    for (index = 0; index < block->partCount; index++) {
        RpMaterialSetTexture(block->materials[index], texture);
    }
    RwTextureDestroy(texture);
}


// FUN_003245B0
int mdlEffectResolveRelPtrA(int source)
{
    u8 *instance = (u8 *)source;
    u8 *value;

    if (((MdlEffectSource *)instance)->allocation != 0) {
        value = ((MdlEffectSource *)instance)->parameters;
    } else {
        value = ((MdlEffectSource *)instance)->parameters;
        if (value != 0) {
            value = instance + (u32)value;
        } else {
            value = 0;
        }
    }
    return (int)value;
}

// FUN_003245F0
int mdlEffectResolveRelPtrB(int source)
{
    u8 *instance = (u8 *)source;
    u8 *value;

    if (((MdlEffectSource *)instance)->secondaryAllocation != 0) {
        value = ((MdlEffectSource *)instance)->secondaryParameters;
    } else {
        value = ((MdlEffectSource *)instance)->secondaryParameters;
        if (value != 0) {
            value = instance + (u32)value;
        } else {
            value = 0;
        }
    }
    return (int)value;
}

// FUN_00324630
void FUN_00324630(void)
{
}

// FUN_00324640
void FUN_00324640(void)
{
}

// FUN_00324650
int FUN_00324650(void)
{
  return 0;
}

// FUN_00324660
void FUN_00324660(void)
{
}


// FUN_00324670
void FUN_00324670(void)
{
}


// FUN_00324680
u32 FUN_00324680(u32 record)
{
    MdlEffectRecordTemplate *source;
    MdlEffectRecordBlock *entry;
    u16 type;
    u32 block;
    u32 payload;

    source = (MdlEffectRecordTemplate *)record;
    type = source->type;
    block = (u32)RwMalloc(sizeof(MdlEffectRecordBlock), 0x40000);
    memset((void *)block, 0, sizeof(MdlEffectRecordBlock));
    entry = (MdlEffectRecordBlock *)block;
    entry->id = 0xd2;
    entry->type = type;
    entry->field0C = source->field0C;
    entry->field1C = source->field1C;
    payload = gEffectRecordCallbacks[entry->type].callbacks[0](record);
    entry->payload = payload;
    return block;
}


// FUN_00324740
void FUN_00324740(void *record)
{
    MdlEffectRecord *entry;

    entry = (MdlEffectRecord *)record;
    if (entry->payload != 0) {
        gEffectRecordCallbacks[entry->type].callbacks[4](entry->payload);
    }
    mdlEffectReleasePrimarySource(record);
    mdlEffectReleaseSecondarySource(record);
    RwFree(record);
}


// FUN_003247D0
void mdlEffectReleasePrimarySource(void *instance)
{
    u8 *node;

    node = ((u8 **)instance)[6];
    if (node != NULL) {
        RwFree(node);
        ((MdlEffectSource *)instance)->parameters = 0;
        ((MdlEffectSource *)instance)->count = 0;
        ((MdlEffectSource *)instance)->allocation = NULL;
    }
}


// FUN_00324820
void mdlEffectReleaseSecondarySource(void *instance)
{
    u8 *node;

    node = ((u8 **)instance)[10];
    if (node != NULL) {
        RwFree(node);
        ((MdlEffectSource *)instance)->secondaryParameters = 0;
        ((MdlEffectSource *)instance)->secondaryCount = 0;
        ((MdlEffectSource *)instance)->secondaryAllocation = NULL;
    }
}


// FUN_00324870
u32 FUN_00324870(void *record)
{
    MdlEffectRecordTemplate *source;
    MdlEffectRecordBlock *entry;
    u16 type;
    u32 block;
    u32 payload;

    source = (MdlEffectRecordTemplate *)record;
    type = source->type;
    block = (u32)RwMalloc(sizeof(MdlEffectRecordBlock), 0x40000);
    memset((void *)block, 0, sizeof(MdlEffectRecordBlock));
    entry = (MdlEffectRecordBlock *)block;
    entry->id = 0xd2;
    entry->type = type;
    entry->field0C = source->field0C;
    entry->field1C = source->field1C;
    payload = gEffectRecordCallbacks[entry->type].callbacks[5](source->payload);
    entry->payload = payload;
    return block;
}


// FUN_00324930
void FUN_00324930(u8 *record)
{
    MdlEffectRecord *entry;
    code callback;

    entry = (MdlEffectRecord *)record;
    callback = gEffectRecordCallbacks[entry->type].callbacks[7];
    if (callback != NULL) {
        callback(entry->payload);
    }
}


// FUN_00324990
void FUN_00324990(u8 *record)
{
    MdlEffectRecord *entry;

    entry = (MdlEffectRecord *)record;
    gEffectRecordCallbacks[entry->type].callbacks[2](entry->payload);
}


// FUN_003249E0
void FUN_003249e0(int record)
{
    MdlEffectRecord *entry;

    entry = (MdlEffectRecord *)record;
    gEffectRecordCallbacks[entry->type].callbacks[3](entry->payload);
}


// FUN_00324A30
void FUN_00324a30(u8 *record, void *data)
{
    MdlEffectRecord *entry;
    code callback;

    entry = (MdlEffectRecord *)record;
    callback = gEffectRecordCallbacks[entry->type].callbacks[8];
    if (callback != NULL) {
        callback(entry->payload, data);
    }
}


// FUN_00324A90
void FUN_00324a90(u8 *record, f32 scale)
{
    MdlEffectRecord *entry;
    MdlScalarScaleCallback callback;

    entry = (MdlEffectRecord *)record;
    callback = gEffectRecordCallbacks[entry->type].setScalarScale;
    if (callback != NULL) {
        callback(entry->payload, scale);
    }
}


// FUN_00324AF0
void FUN_00324af0(int record, u32 argument)
{
    MdlEffectRecord *entry;
    code callback;

    entry = (MdlEffectRecord *)record;
    callback = gEffectRecordCallbacks[entry->type].setColor;
    if (callback != NULL) {
        callback(entry->payload, argument);
    }
}


// W414 failed address-width probes: u8*/Qword128* aliases stayed nd2; direct-global addressing regressed to nd36.
// W421 row classification: nd2, object 120/128 (rate 0.015625); first
/* measured: typed locals fold the global address into the lq; retail forms it first (nd 13 with propagation on). */
#pragma push
#pragma opt_propagation off
// FUN_00324B50
u_long128 mdlEffectInitParticleState(MdlEffectState *state)
{
    const u_long128 *quadSource;
    u_long128 quad;

    memset(state, 0, sizeof(*state));
    __asm__ volatile("sqc2 vf0, 0(%0)" : : "r"(state) : "memory");
    __asm__ volatile("sqc2 vf0, 16(%0)" : : "r"(state) : "memory");
    __asm__ volatile("sqc2 vf0, 64(%0)" : : "r"(state) : "memory");
    state->offset.lane[1] = 5.0f;
    __asm__ volatile("sqc2 vf0, 80(%0)" : : "r"(state) : "memory");
    quadSource = (const u_long128 *)&gEffectVuOnes;
    quad = *quadSource;
    state->scaleVector = quad;
    state->scale = 1.0f;
    state->multiplier = 1.0f;
    state->packedColor = 0xFFFFFFFF;
    state->flags = 0x80;
    return quad;
}
#pragma pop


/* A live root ends at its list links; linked child nodes carry the primitive. */
typedef struct MdlEffectRoot {
    MdlEffectState state;
    u32 childCount;
    u32 flags;
    MdlEffectNode *tail;
    MdlEffectNode *head;
} MdlEffectRoot;

typedef char MdlEffectRootSize[(sizeof(MdlEffectRoot) == 0x90) ? 1 : -1];

/* The binary root stores a record count and a relative child-table offset
 * in place of the live root's list state. A non-NULL head selects live nodes. */
typedef struct MdlEffectBinaryRoot {
    MdlEffectState state;
    s32 nodeCount; /* 0x80 */
    u8 reserved84[4];
    s32 nodeOffset; /* 0x88 */
    u32 runtimeHead; /* 0x8C, zero in the file */
} MdlEffectBinaryRoot;

typedef struct MdlEffectBinaryNode {
    u8 state[0x90];
    s32 primitiveOffset; /* 0x90: an index when sourceFlags & 1 */
    s32 sourceIndex; /* 0x94 */
    u32 sourceFlags; /* 0x98 */
    char name[0x10];
    u8 reservedAC[0x14];
} MdlEffectBinaryNode;

typedef char MdlEffectBinaryNodeSize[(sizeof(MdlEffectBinaryNode) == 0xC0) ? 1 : -1];

typedef struct MdlEffectBinaryPrimitive {
    MdlEffectRecordTemplate record;
    u32 secondaryReference; /* +0x20, an offset when secondaryAllocation is NULL */
    s32 secondaryCount;     /* +0x24 */
    void *secondaryAllocation;
} MdlEffectBinaryPrimitive;

/* Propagation off preserves the staged descriptor loads (nd 524 without it).
 * Lifetime optimization gives both typed source iterators the same saved
 * register (nd 150 without it). */
#pragma push
#pragma opt_propagation off
#pragma opt_lifetimes on
// FUN_00324BD0
MdlEffectRoot *FUN_00324bd0(void *data)
{
    const MdlEffectNode *child;
    MdlEffectNode *node;
    MdlEffectBinaryNode *packed;
    MdlEffectRecordBlock *record;
    const MdlEffectRoot *source = data;
    MdlEffectRoot *root;
    EffectVuVector identity;

    root = RwMalloc(sizeof(*root), 0x40000);
    memset(root, 0, sizeof(*root));
    root->childCount = 0;
    root->flags = 0;
    mdlEffectInitParticleState(&root->state);
    root->state.position = source->state.position;
    /* The loader initializes both transform quads from the first source quad. */
    root->state.rotation = source->state.position;
    root->state.multiplier = source->state.multiplier;
    root->state.flags = source->state.flags;
    child = source->head;
    if (child != NULL) {
        while (child != NULL) {
            const MdlEffectRecordTemplate *oldRecord;
            u16 type;
            u32 payload;

            node = RwMalloc(sizeof(*node), 0x40000);
            memset(node, 0, sizeof(*node));
            memset(node, 0, sizeof(*root)); /* retail 00324C9C/00324CB0 and 00324EF0/00324F04: 0xC0 then 0x90 */
            node->flags = 1;
            node->attributes[0] = 8;
            node->attributes[1] = 0;
            node->attributes[2] = 0;
            mdlEffectInitParticleState(&node->state);
            if (!(child->sourceFlags & 1)) {
                oldRecord = (const MdlEffectRecordTemplate *)child->primitive;
                type = oldRecord->type;
                record = RwMalloc(sizeof(*record), 0x40000);
                memset(record, 0, sizeof(*record));
                record->id = 0xD2;
                record->type = type;
                record->field0C = oldRecord->field0C;
                record->field1C = oldRecord->field1C;
                record->payload = gEffectRecordCallbacks[record->type].callbacks[0](oldRecord);
                node->primitive = (u8 *)record;
            } else {
                const MdlEffectNode *target;
                s32 index;

                target = mdlEffectFindNodeById(source, child->primitive);
                index = FUN_00326240(source, target);
                target = FUN_00326200(root, index);
                oldRecord = (const MdlEffectRecordTemplate *)target->primitive;
                type = oldRecord->type;
                record = RwMalloc(sizeof(*record), 0x40000);
                memset(record, 0, sizeof(*record));
                record->id = 0xD2;
                record->type = type;
                record->field0C = oldRecord->field0C;
                record->field1C = oldRecord->field1C;
                payload = oldRecord->payload;
                {
                    MdlDispatch13 *cloner = &gEffectRecordCallbacks[record->type];
                    record->payload = cloner->callbacks[5](payload);
                }
                node->primitive = (u8 *)record;
            }
            mdlEffectCopyRecord((u8 *)node, (u8 *)child);
            strcpy(node->name, child->name);
            node->next = NULL;
            if (root->tail != NULL) {
                root->tail->next = (u8 *)node;
                node->previous = (u8 *)root->tail;
            } else {
                root->head = node;
                node->previous = NULL;
            }
            root->tail = node;
            root->childCount++;
            child = (const MdlEffectNode *)child->next;
        }
    } else {
        /* The serialized file is a byte blob; its header gives the child table's file-relative offset. */
        const u8 *blob = (const u8 *)source;
        MdlEffectBinaryRoot *file = (MdlEffectBinaryRoot *)source;
        s32 nodeCount = file->nodeCount;
        MdlEffectBinaryNode *table = (MdlEffectBinaryNode *)(blob + file->nodeOffset); /* runtime offset: file-relative, read from the root's nodeOffset */
        s32 index;

        packed = table;
        for (index = 0; index < nodeCount; index++) {
            MdlEffectBinaryPrimitive *primitive;
            const MdlEffectRecordTemplate *oldRecord;
            u16 type;
            u32 payload;

            node = RwMalloc(sizeof(*node), 0x40000);
            memset(node, 0, sizeof(*node));
            memset(node, 0, sizeof(*root)); /* retail 00324C9C/00324CB0 and 00324EF0/00324F04: 0xC0 then 0x90 */
            node->flags = 1;
            node->attributes[0] = 8;
            node->attributes[1] = 0;
            node->attributes[2] = 0;
            mdlEffectInitParticleState(&node->state);
            if (!(packed->sourceFlags & 1)) {
                primitive = (MdlEffectBinaryPrimitive *)(blob + packed->primitiveOffset); /* runtime offset: file-relative, read from the node's primitiveOffset */
                if (packed->sourceFlags & 2) {
                    const MdlEffectBinaryPrimitive *provider;
                    const u8 *providerBytes;
                    const u8 *secondary;
                    s32 *secondaryCount;
                    u32 *secondaryReference;

                    {
                        const MdlEffectBinaryNode *sourceNode = &table[packed->sourceIndex];
                        providerBytes = blob + sourceNode->primitiveOffset; /* runtime offset: file-relative, read from the source node's primitiveOffset */
                        provider = (const MdlEffectBinaryPrimitive *)providerBytes;
                    }
                    secondaryCount = &primitive->secondaryCount;
                    primitive->secondaryCount = provider->secondaryCount;
                    if (provider->secondaryAllocation != NULL) {
                        secondary = (const u8 *)provider->secondaryReference;
                    } else if (provider->secondaryReference != 0) {
                        secondary = providerBytes + provider->secondaryReference; /* runtime offset: relative to the provider primitive, read from its secondaryReference */
                    } else {
                        secondary = NULL;
                    }
                    /* Borrow the provider data only while creating this primitive. */
                    secondaryReference = &primitive->secondaryReference;
                    primitive->secondaryReference = (u32)(secondary - (const u8 *)primitive);
                    oldRecord = &primitive->record;
                    type = oldRecord->type;
                    record = RwMalloc(sizeof(*record), 0x40000);
                    memset(record, 0, sizeof(*record));
                    record->id = 0xD2;
                    record->type = type;
                    record->field0C = oldRecord->field0C;
                    record->field1C = oldRecord->field1C;
                    record->payload = gEffectRecordCallbacks[record->type].callbacks[0](primitive);
                    node->primitive = (u8 *)record;
                    *secondaryCount = 0;
                    *secondaryReference = 0;
                } else {
                    oldRecord = &primitive->record;
                    type = oldRecord->type;
                    record = RwMalloc(sizeof(*record), 0x40000);
                    memset(record, 0, sizeof(*record));
                    record->id = 0xD2;
                    record->type = type;
                    record->field0C = oldRecord->field0C;
                    record->field1C = oldRecord->field1C;
                    record->payload = gEffectRecordCallbacks[record->type].callbacks[0](primitive);
                    node->primitive = (u8 *)record;
                }
            } else {
                const MdlEffectNode *target;

                target = FUN_00326200(root, packed->primitiveOffset);
                oldRecord = (const MdlEffectRecordTemplate *)target->primitive;
                type = oldRecord->type;
                record = RwMalloc(sizeof(*record), 0x40000);
                memset(record, 0, sizeof(*record));
                record->id = 0xD2;
                record->type = type;
                record->field0C = oldRecord->field0C;
                record->field1C = oldRecord->field1C;
                payload = oldRecord->payload;
                {
                    MdlDispatch13 *cloner = &gEffectRecordCallbacks[record->type];
                    record->payload = cloner->callbacks[5](payload);
                }
                node->primitive = (u8 *)record;
            }
            mdlEffectCopyRecord((u8 *)node, (u8 *)packed);
            strcpy(node->name, packed->name);
            node->next = NULL;
            if (root->tail != NULL) {
                root->tail->next = (u8 *)node;
                node->previous = (u8 *)root->tail;
            } else {
                root->head = node;
                node->previous = NULL;
            }
            root->tail = node;
            root->childCount++;
            packed++;
        }
    }
    effectVuStore0(&identity);
    FUN_00325c10((u8 *)root, identity.lane);
    FUN_00325d60((MdlEffectNode *)root, &identity);
    func_00325e40(root, 1.0f);
    FUN_00326030(root, 0xFFFFFFFFU);
    return root;
}
#pragma pop


/* measured: FUN_003252A0 nd 391 -> 0 with propagation off (the root and flag loads stay where retail loads them). */
#pragma push
#pragma opt_propagation off
// FUN_003252A0
void FUN_003252a0(u8 *effect)
{
    MdlEffectRoot *root = (MdlEffectRoot *)effect;
    struct {
        EffectVuVector savedFacing;
        EffectVuVector facing;
        EffectVuVector childOffset;
        EffectVuVector origin;
    } work;
    s32 frame;
    MdlEffectNode *child;
    f32 scale; /* never assigned: retail 003252A0 saves $f21 and reads it at 003253A8 without defining it */
    f32 height;

    __asm__ volatile(
        "lqc2 $vf10, 0x40(%0)\n"
        "lqc2 $vf11, 0(%0)\n"
        "vadd.xyzw $vf10, $vf10, $vf11"
        : : "r"(root) : "$vf10", "$vf11");
    effectVuStore10(&work.origin);
    if (root->state.flags & 0x60) {
        EffectVuVector *snapshot = &work.savedFacing;
        *snapshot = root->state.orientation;
        mdlEffectResolveChildOrientation((u8 *)root, (u8 *)&work.origin, (u_long128 *)&work.facing);
        FUN_00325d60((MdlEffectNode *)root, &work.facing);
        EFFECT_VU_COPY_QUAD_V0(root->state.orientation, work.savedFacing);
    }
    frame = (s32)root->flags;
    child = root->head;
    height = 5.0f;
    for (; child != NULL; child = (MdlEffectNode *)child->next) {
        if (frame >= child->startFrame && !(child->flags & 2)) {
            const MdlEffectRecord *record;
            const MdlDispatch13 *dispatch;
            code function;
            u32 payload;

            if (child->state.flags & 0x18) {
                u32 flags;
                mdlEffectResolveChildOffset(&child->state, &work.origin, &work.childOffset);
                effectVuLoadAddress10(&work.origin);
                flags = child->state.flags;
                if (flags & 4) {
                    EFFECT_VU_SET_Y10_V0(height);
                }
                __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&work.childOffset), "m"(work.childOffset) : "$vf11");
                if (flags & 0x80) {
                    effectVuScaleFloat11(scale);
                }
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
                effectVuStore10(&work.childOffset);
                record = (const MdlEffectRecord *)child->primitive;
                dispatch = &gEffectRecordCallbacks[record->type];
                function = dispatch->callbacks[8];
                if (function != NULL) {
                    function(record->payload, &work.childOffset);
                }
            }
            if (child->state.flags & 0x60) {
                mdlEffectResolveChildOrientation((u8 *)child, (u8 *)&work.origin, (u_long128 *)&work.facing);
                record = (const MdlEffectRecord *)child->primitive;
                dispatch = &gEffectRecordCallbacks[record->type];
                function = dispatch->callbacks[9];
                if (function != NULL) {
                    function(record->payload, &work.facing);
                }
            }
            record = (const MdlEffectRecord *)child->primitive;
            payload = record->payload;
            dispatch = &gEffectRecordCallbacks[record->type];
            dispatch->callbacks[2](payload);
        }
    }
    root->state.flags |= 0x80000000U;
    root->flags = root->flags + 1;
}
#pragma pop


/* measured: FUN_00325500 nd 418 -> 0 with propagation off (the root and flag loads stay where retail loads them). */
#pragma push
#pragma opt_propagation off
// FUN_00325500
void FUN_00325500(MdlEffectRoot *root)
{
    struct {
        EffectVuVector savedFacing;
        EffectVuVector facing;
        EffectVuVector childOffset;
        EffectVuVector origin;
    } work;
    u32 transformed;
    u32 rootFlags;
    s32 frame;
    MdlEffectNode *child;
    f32 scale;
    f32 height;

    if ((s32)root->flags <= 0) {
        return;
    }
    rootFlags = root->state.flags;
    __asm__ volatile(
        "lqc2 $vf10, 0x40(%0)\n"
        "lqc2 $vf11, 0(%0)\n"
        "vadd.xyzw $vf10, $vf10, $vf11"
        : : "r"(root) : "$vf10", "$vf11");
    effectVuStore10(&work.origin);
    if ((rootFlags & 0x60) && !(rootFlags & 0x80000000U)) {
        EffectVuVector *snapshot = &work.savedFacing;
        *snapshot = root->state.orientation;
        mdlEffectResolveChildOrientation((u8 *)root, (u8 *)&work.origin, (u_long128 *)&work.facing);
        FUN_00325d60((MdlEffectNode *)root, &work.facing);
        EFFECT_VU_COPY_QUAD_V0(root->state.orientation, work.savedFacing);
    }
    frame = (s32)root->flags - 1;
    scale = root->state.scale * root->state.multiplier;
    child = root->head;
    transformed = 0x80000000U;
    height = 5.0f;
    for (; child != NULL; child = (MdlEffectNode *)child->next) {
        if (frame >= child->startFrame && !(child->flags & 2)) {
            const MdlEffectRecord *record;
            const MdlDispatch13 *dispatch;
            code function;
            u32 payload;

            if (!(rootFlags & transformed)) {
                u32 flags;
                if (child->state.flags & 0x18) {
                    mdlEffectResolveChildOffset(&child->state, &work.origin, &work.childOffset);
                    effectVuLoadAddress10(&work.origin);
                    flags = child->state.flags;
                    if (flags & 4) {
                        EFFECT_VU_SET_Y10_V0(height);
                    }
                    __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&work.childOffset), "m"(work.childOffset) : "$vf11");
                    if (flags & 0x80) {
                        effectVuScaleFloat11(scale);
                    }
                    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
                    effectVuStore10(&work.childOffset);
                    record = (const MdlEffectRecord *)child->primitive;
                    dispatch = &gEffectRecordCallbacks[record->type];
                    function = dispatch->callbacks[8];
                    if (function != NULL) {
                        function(record->payload, &work.childOffset);
                    }
                }
                if (child->state.flags & 0x60) {
                    mdlEffectResolveChildOrientation((u8 *)child, (u8 *)&work.origin, (u_long128 *)&work.facing);
                    record = (const MdlEffectRecord *)child->primitive;
                    dispatch = &gEffectRecordCallbacks[record->type];
                    function = dispatch->callbacks[9];
                    if (function != NULL) {
                        function(record->payload, &work.facing);
                    }
                }
            }
            record = (const MdlEffectRecord *)child->primitive;
            payload = record->payload;
            dispatch = &gEffectRecordCallbacks[record->type];
            dispatch->callbacks[3](payload);
        }
    }
    root->state.flags &= 0x7FFFFFFFU;
}
#pragma pop


// FUN_003257a0
void FUN_003257a0(u8 *effect)


{

  FUN_003252a0(effect);

  FUN_00325500((MdlEffectRoot *)effect);

  return;

}


#pragma push
/* measured: opt_loop_invariants on takes FUN_003257e0 from nd 1 to 0 (probe_subs); the default folds
 * the callbacks[4] displacement into the table address. */
#pragma opt_loop_invariants on
// FUN_003257E0
void FUN_003257e0(void *effect)
{
    MdlEffectNode *node;
    MdlEffectNode *next;
    MdlEffectRecordBuffers *record;

    node = (MdlEffectNode *)((MdlEffectNode *)effect)->children;
    while (node != 0) {
        next = (MdlEffectNode *)node->next;
        if ((node->sourceFlags & 1) == 0) {
            record = (MdlEffectRecordBuffers *)node->primitive;
            if (record->payload != 0) {
                gEffectRecordCallbacks[record->type].callbacks[4](record->payload);
            }
            if (record->bufferA != 0) {
                RwFree((void *)(record->bufferA));
                record->unk10 = 0;
                record->unk14 = 0;
                record->bufferA = 0;
            }
            if (record->bufferB != 0) {
                RwFree((void *)(record->bufferB));
                record->unk20 = 0;
                record->unk24 = 0;
                record->bufferB = 0;
            }
            RwFree(record);
        }
        RwFree(node);
        node = next;
    }
    RwFree((void *)(effect));
}
#pragma pop


/* measured: propagation off preserves both allocator slot addresses and the
 * staged record dispatch and list link loads (nd 385 -> 0). */
#pragma push
#pragma opt_propagation off
// FUN_00325920
MdlEffectRoot *FUN_00325920(const MdlEffectRoot *source)
{
    MdlEffectRoot *root;
    const MdlEffectNode *child;
    EffectVuVector identity;

    root = RwMalloc(sizeof(*root), 0x40000);
    memset(root, 0, sizeof(*root));
    root->childCount = 0;
    root->flags = 0;
    mdlEffectInitParticleState(&root->state);
    root->state.position = source->state.position;
    root->state.rotation = source->state.rotation;
    root->state.multiplier = source->state.multiplier;
    root->state.flags = source->state.flags;
    for (child = source->head; child != NULL; child = (const MdlEffectNode *)child->next) {
        MdlEffectNode *node;
        const MdlEffectRecordTemplate *oldRecord;
        MdlEffectRecordBlock *record;
        u16 type;
        MdlDispatch13 *dispatch;
        u32 payload;

        node = RwMalloc(sizeof(*node), 0x40000);
        memset(node, 0, sizeof(*node));
        memset(node, 0, sizeof(*root));
        node->flags = 1;
        node->attributes[0] = 8;
        node->attributes[1] = 0;
        node->attributes[2] = 0;
        mdlEffectInitParticleState(&node->state);
        oldRecord = (const MdlEffectRecordTemplate *)child->primitive;
        type = oldRecord->type;
        record = RwMalloc(sizeof(*record), 0x40000);
        memset(record, 0, sizeof(*record));
        record->id = 0xD2;
        record->type = type;
        record->field0C = oldRecord->field0C;
        record->field1C = oldRecord->field1C;
        payload = oldRecord->payload;
        dispatch = &gEffectRecordCallbacks[record->type];
        record->payload = dispatch->callbacks[5](payload);
        node->primitive = (u8 *)record;
        mdlEffectCopyRecord((u8 *)node, (u8 *)child);
        node->next = NULL;
        if (root->tail != NULL) {
            root->tail->next = (u8 *)node;
            node->previous = (u8 *)root->tail;
        } else {
            root->head = node;
            node->previous = NULL;
        }
        root->tail = node;
        root->childCount++;
    }
    effectVuStore0(&identity);
    FUN_00325c10((u8 *)root, identity.lane);
    FUN_00325d60((MdlEffectNode *)root, &identity);
    func_00325e40(root, 1.0f);
    FUN_00326030(root, 0xFFFFFFFFU);
    return root;
}
#pragma pop


// FUN_00325B80
void FUN_00325b80(u8 *effect)
{
    MdlEffectNode *node;
    MdlEffectRecord *record;
    MdlDispatch13 *dispatch;

    for (node = (MdlEffectNode *)((MdlEffectNode *)effect)->children; node != 0; node = (MdlEffectNode *)node->next) {
        record = (MdlEffectRecord *)node->primitive;
        dispatch = &gEffectRecordCallbacks[record->type];
        if (dispatch->callbacks[7] != NULL) {
            dispatch->callbacks[7](record->payload);
        }
    }
    ((MdlEffectNode *)effect)->flags = 0;
}


// FUN_00325C10
void FUN_00325c10(u8 *effect, f32 *position)
{
    MdlEffectNode *root = (MdlEffectNode *)effect;
    MdlEffectNode *node;
    EffectVuVector matrix[4];
    EffectVuVector origin;
    EffectVuVector placement;
    f32 parentScale;
    f32 height;

    effectVuLoad10((const EffectVuVector *)position);
    __asm__ volatile("sqc2 $vf10, %0" : "=m"(root->state.offset));
    effectVuLoad11(&root->state.position);
    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
    effectVuStore10(&origin);
    __asm__ volatile("lqc2 $vf10, 0x50(%0)" : : "r"(root), "m"(root->state.orientation) : "$vf10");
    FUN_00357e30();
    __asm__ volatile(
        "sqc2 $vf28, 0(%1)\n"
        "sqc2 $vf29, 16(%1)\n"
        "sqc2 $vf30, 32(%1)\n"
        "sqc2 $vf31, 48(%1)\n"
        : "=m"(matrix) : "r"(matrix));
    parentScale = root->state.scale * root->state.multiplier;
    node = (MdlEffectNode *)root->children;
    height = 5.0f;
    while (node != NULL) {
        u32 flags;
        const MdlEffectRecord *record;
        const MdlDispatch13 *dispatch;
        code callback;

        effectVuLoadAddress10(&origin);
        flags = node->state.flags;
        if ((flags & 4) != 0) {
            EFFECT_VU_SET_Y10_V0(height);
        }
        __asm__ volatile("lqc2 $vf11, 0x40(%0)" : : "r"(node), "m"(node->state.offset) : "$vf11");
        if ((flags & 0x80) != 0) {
            effectVuScaleFloat11(parentScale);
        }
        __asm__ volatile(
            "lqc2 $vf28, 0(%0)\n"
            "lqc2 $vf29, 16(%0)\n"
            "lqc2 $vf30, 32(%0)\n"
            "lqc2 $vf31, 48(%0)\n"
            "vmulax.xyzw $ACC, $vf28, $vf11x\n"
            "vmadday.xyzw $ACC, $vf29, $vf11y\n"
            "vmaddz.xyzw $vf11, $vf30, $vf11z\n"
            "vadd.xyzw $vf10, $vf10, $vf11\n"
            : : "r"(matrix), "m"(matrix) : "$vf10", "$vf11", "$vf28", "$vf29", "$vf30", "$vf31", "$ACC");
        effectVuStore10(&placement);
        record = (const MdlEffectRecord *)node->primitive;
        dispatch = &gEffectRecordCallbacks[record->type];
        callback = dispatch->callbacks[8];
        if (callback != NULL) {
            callback(record->payload, &placement, record);
        }
        node = (MdlEffectNode *)node->next;
    }
}


// FUN_00325D60
void FUN_00325d60(MdlEffectNode* effect, const EffectVuVector* rotation)
{
    MdlEffectNode* node;
    EffectVuVector saved;
    EffectVuVector transformed;

    __asm__ volatile(
        "lqc2 $vf10, 0(%0)\n"
        "sqc2 $vf10, 0x50(%1)\n"
        : : "r"(rotation), "r"(effect) : "$vf10", "memory");
    effectVuStore10(&saved);
    FUN_00357e30();
    __asm__ volatile(
        "lqc2 $vf10, 0x10(%0)\n"
        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
        "vmaddz.xyzw $vf10, $vf30, $vf10z\n"
        "sqc2 $vf10, 0(%0)\n"
        : : "r"(effect) : "$vf10", "$ACC", "memory");
    for (node = (MdlEffectNode*)effect->children; node != NULL; node = (MdlEffectNode*)node->next) {
        MdlEffectRecord* record;
        MdlDispatch13* dispatch;

        __asm__ volatile("lqc2 $vf10, 0x50(%0)" : : "r"(node) : "$vf10", "memory");
        effectVuLoad11(&saved);
        effMiscQuatMultiplyVU();
        effectVuStore10(&transformed);
        record = (MdlEffectRecord*)node->primitive;
        dispatch = &gEffectRecordCallbacks[record->type];
        if (dispatch->callbacks[9] != NULL) {
            dispatch->callbacks[9](record->payload, &transformed);
        }
    }
    FUN_00325c10((u8*)effect, effect->state.offset.lane);
}


/* measured: opt_lifetimes on separates scalar and vector scale FPRs (FUN_00325E40 nd 5 -> 0 with the fixed-register height transfer). */
#pragma push
#pragma opt_lifetimes on
// FUN_00325E40
void func_00325e40(void *object, f32 value)
{
    MdlEffectNode *root = object;
    MdlEffectNode *node;
    EffectVuVector transform;
    EffectVuVector scaled;
    f32 parentScale;
    f32 height;

    root->state.scale = value;
    parentScale = value * root->state.multiplier;
    node = (MdlEffectNode *)root->children;
    height = 5.0f;
    while (node != NULL) {
        u32 flags = node->state.flags;
        const MdlEffectRecord *record;
        MdlDispatch13 *dispatch;
        code callback;
        MdlScalarScaleCallback scalarScale;
        f32 childScale;

        if ((flags & 0x100) == 0) {
            childScale = node->state.scale;
            if ((node->flags & 1) != 0) {
                childScale *= parentScale;
            }
            record = (const MdlEffectRecord *)node->primitive;
            dispatch = &gEffectRecordCallbacks[record->type];
            scalarScale = dispatch->setScalarScale;
            if (scalarScale != NULL) {
                scalarScale(record->payload, childScale);
            }
        } else {
            __asm__ volatile("lqc2 $vf10, 0x20(%0)" : : "r"(node), "m"(node->state.scaleVector) : "$vf10");
            childScale = node->state.scale;
            if ((node->flags & 1) != 0) {
                childScale *= parentScale;
            }
            effectVuScaleFloat10(childScale);
            effectVuStore10(&scaled);
            record = (const MdlEffectRecord *)node->primitive;
            dispatch = &gEffectRecordCallbacks[record->type];
            callback = dispatch->setVectorScale;
            if (callback != NULL) {
                callback(record->payload, &scaled, record);
            }
        }
        flags = node->state.flags;
        if ((flags & 0x80) != 0) {
            __asm__ volatile(
                "lqc2 $vf10, 0x40(%0)\n"
                "lqc2 $vf11, 0(%0)\n"
                "vadd.xyzw $vf10, $vf10, $vf11\n"
                : : "r"(root), "m"(root->state.offset), "m"(root->state.position) : "$vf10", "$vf11");
            if ((flags & 4) != 0) {
                EFFECT_VU_SET_Y10_V0(height);
            }
            __asm__ volatile("lqc2 $vf11, 0x40(%0)" : : "r"(node), "m"(node->state.offset) : "$vf11");
            effectVuScaleFloat11(parentScale);
            __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
            effectVuStore10(&transform);
            record = (const MdlEffectRecord *)node->primitive;
            dispatch = &gEffectRecordCallbacks[record->type];
            callback = dispatch->callbacks[8];
            if (callback != NULL) {
                callback(record->payload, &transform, record);
            }
        }
        node = (MdlEffectNode *)node->next;
    }
}
#pragma pop


/* measured: FUN_00326030 nd 42 -> 0 with propagation off (the table offset stays a separate load and the packed word is read where retail reads it). */
#pragma push
#pragma opt_propagation off
// FUN_00326030
void FUN_00326030(MdlEffectRoot *root, u32 color)
{
    EffectVuVector colorFactors;
    u32 rootColor;
    u32 nodeColor;
    u32 packed;
    f32 normalization;
    MdlEffectNode *node;

    root->state.packedColor = color;
    rootColor = color;
    EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1_LOADING(rootColor, normalization, 0.003921569f);
    effectVuStore10(&colorFactors);
    node = root->head;
    if (node != NULL) {
        while (node != NULL) {
            const MdlEffectRecord *record;
            const MdlDispatch13 *dispatch;
            code setColor;

            nodeColor = node->state.packedColor;
            EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(nodeColor, normalization);
            effectVuLoad11(&colorFactors);
            effectVuMultiply10By11();
            packed = effectVuPackColorViaSlotV1();
            record = (const MdlEffectRecord *)node->primitive;
            dispatch = &gEffectRecordCallbacks[record->type];
            setColor = dispatch->setColor;
            if (setColor != NULL) {
                setColor(record->payload, packed, record);
            }
            node = (MdlEffectNode *)node->next;
        }
    }
}
#pragma pop


// FUN_00326160
u_long128 mdlEffectGetPositionVec(void* object, u32 *output)
{
    u_long128 value = ((MdlEffectObject*)object)->position;
    *(u_long128 *)output = value;
    return value;
}


// FUN_00326170
u_long128 mdlEffectGetOrientationVec(void* object, u32 *output)
{
    u_long128 value = ((MdlEffectObject*)object)->orientation;
    *(u_long128 *)output = value;
    return value;
}


// FUN_00326180
u32 mdlEffectGetPackedColorWord(void* object)
{
    return ((MdlEffectObject*)object)->packedColor;
}


// FUN_00326190
void mdlEffectCopyRecord(u8 *destination, u8 *source)
{
  memcpy(destination, source, 0x90);
}


/* Live references are keyed by primitive address rather than a file index. */
// FUN_003261C0
MdlEffectNode *mdlEffectFindNodeById(const MdlEffectRoot *root, const u8 *primitive)
{
  MdlEffectNode *node;

  node = root->head;
  while (node != NULL) {
    if (node->primitive == primitive) {
      return node;
    }
    node = (MdlEffectNode *)node->next;
  }

  return NULL;
}


// FUN_00326200
MdlEffectNode *FUN_00326200(const MdlEffectRoot *root, s32 index)
{
    MdlEffectNode *node;

    node = root->head;
    while (node != NULL) {
        if (index-- == 0) {
            return node;
        }
        node = (MdlEffectNode *)node->next;
    }
    return NULL;
}

// FUN_00326240
s32 FUN_00326240(const MdlEffectRoot *root, const MdlEffectNode *target)
{
    s32 index;
    MdlEffectNode *node;

    index = 0;
    node = root->head;
    while (node != NULL) {
        if (node == target) {
            return index;
        }
        index = index + 1;
        node = (MdlEffectNode *)node->next;
    }
    return 0;
}


// FUN_00326280
u_long128 mdlEffectResolveChildOffset(MdlEffectState *state, const EffectVuVector *target, EffectVuVector *output)
{
    u32 values[4]; /* the fourth word is never written: retail multiplies the w lane by whatever is there */
    EffectVuVector aim;
    u32 lengthBits;
    s32 flags;
    s32 mask;
    u_long128 value;

    flags = state->flags;
    mask = flags & 0x18;
    if (mask == 0) {
        value = *(const u_long128 *)&state->offset;
        *(u_long128 *)output = value;
        return value;
    }
    __asm__ volatile("lqc2 $vf10, %0" : : "m"(state->offset) : "$vf10");
    mask = flags & 0x10;
    if (mask != 0) {
        EFFECT_VU_SET_Y10_V0(0.0f);
    }
    EFFECT_VU_LENGTH3_BITS_V0(lengthBits);
    values[0] = lengthBits;
    values[1] = lengthBits;
    values[2] = lengthBits;
    mdlEffectAimDirection((u8 *)target, (u8 *)&aim);
    effectVuLoadAddress10(&aim);
    __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10");
    {
    u32 secondMask;
    flags = state->flags;
    secondMask = flags & 0x10;
    if (secondMask != 0) {
        EFFECT_VU_SET_Y10_V0(0.0f);
    }
    __asm__ volatile(
        "vmul.xyz $vf2, $vf10, $vf10\n"
        "vmulax.w $ACC, $vf0, $vf2x\n"
        "vmadday.w $ACC, $vf0, $vf2y\n"
        "vmaddz.w $vf2, $vf0, $vf2z\n"
        "vrsqrt $Q, $vf0w, $vf2w\n"
        "vwaitq\n"
        "vmulq.xyz $vf10, $vf10, $Q\n"
        : : : "$vf2", "$vf10", "$ACC", "Q");
    __asm__ volatile(
        "lqc2 $vf11, 0(%0)\n"
        "vmul.xyzw $vf10, $vf10, $vf11\n"
        : : "r"(values), "m"(values) : "$vf10", "$vf11");
    if (secondMask != 0) {
        EFFECT_VU_SET_Y10_WORD_V0(state->offset.lane[1]);
    }
    }
    effectVuStore10(output);
}


// FUN_003263B0
u_long128 mdlEffectResolveChildOrientation(u8 *effect, u8 *target, u_long128 *output)
{
    MdlEffectState *state;
    u32 flags;
    u_long128 direction;
    u_long128 value;
    f32 pitch;

    state = (MdlEffectState *)effect;
    flags = state->flags;
    if ((flags & 0x60) == 0) {
        value = *(u_long128 *)&state->orientation;
        *output = value;
        return value;
    }
    mdlEffectAimDirection(target, (u8 *)&direction);
    if (state->flags & 0x40) {
        pitch = 0.0f;
    } else {
        pitch = -FUN_0052e9e8(-((EffectVuVector *)&direction)->lane[1]);
    }
    FUN_00357ea0(pitch,
                  FUN_0052ea18(((EffectVuVector *)&direction)->lane[0],
                                ((EffectVuVector *)&direction)->lane[2]),
                  0.0f);
    if (state->flags & 0x40) {
        __asm__ volatile(
            ".set noreorder\n"
            "vmove.xyzw $vf11, $vf10\n"
            "lqc2 $vf10, 0x50(%0)\n"
            ".set reorder\n"
            :
            : "r"(effect)
            : "$vf10", "$vf11", "memory");
        effMiscQuatMultiplyVU();
    }
    __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(output) : "$vf10", "memory");
}


// FUN_00326490
u32 FUN_00326490(u32 owner)
{
    u32 block;
    MdlEffectEntryHeader *entry;

    block = (u32)RwMalloc(sizeof(MdlEffectEntryHeader), 0x40000);
    memset((void *)block, 0, sizeof(MdlEffectEntryHeader));
    entry = (MdlEffectEntryHeader *)block;
    entry->owner = owner;
    entry->slot = -1;
    entry->scale = 1.0f;
    return block;
}


// FUN_00326510
EffParticleInstance* FUN_00326510(const EffSourceDescriptor* descriptor)
{
    const MdlEffectEmitterParameters* parameters;
    s32* extra;
    u32 count;
    EffParticleInstance* particle;

    parameters = (const MdlEffectEmitterParameters*)mdlEffectResolveRelPtrA((int)descriptor);
    if (parameters->emissionDuration == 0) {
        count = parameters->lifetime * parameters->emissionRate;
    } else {
        count = parameters->emissionDuration * parameters->emissionRate;
    }
    if (count > 300) {
        count = 300;
    }
    particle = RwMalloc(sizeof(*particle), 0x40000);
    memset(particle, 0, sizeof(*particle));
    particle->recordCount = count;
    particle->packedColor = 0xffffffff;
    particle->scale = 1.0f;
    ParticleAllocRecords(particle, descriptor->id, (u32)parameters);
    if (particle->recordCount == 0) {
        return particle;
    }
    extra = (s32*)mdlEffectResolveRelPtrB((int)descriptor);
    if (extra != NULL) {
        switch (descriptor->kind) {
        case 1:
            ParticleSetMaterialSlot((int)particle, ((const MdlEffectEmitter*)particle->emitter)->totalCount, 1);
            ParticleSetTextureFromHandle((u8*)particle, (s32)extra);
            break;
        case 2:
            ParticleSetMaterialSlot((int)particle, ((const MdlEffectEmitter*)particle->emitter)->totalCount, 2);
            ParticleSetLinkedGroup((int)particle, (u32)extra);
            break;
        case 4:
            ParticleSetMaterialSlot((int)particle, ((const MdlEffectEmitter*)particle->emitter)->totalCount, 4);
            ParticleSetTextureById((u8*)particle, *extra);
            break;
        case 5:
            FUN_00326f60((u32*)particle, (s32)extra);
            break;
        case 6:
            FUN_00327090((u32*)particle, (s32)extra);
            break;
        case 7:
            ParticleSetMaterialSlot((int)particle, ((const MdlEffectEmitter*)particle->emitter)->totalCount, 7);
            ParticleSetAuxResource((u8*)particle, extra);
            break;
        }
        particle->kind = descriptor->kind;
    }
    return particle;
}


// FUN_00326740
void FUN_00326740(int object)
{
    MdlEffectEmitterObject *emitter;
    u32 count;
    u32 index;

    emitter = (MdlEffectEmitterObject *)object;
    if (emitter->spriteBuffer != 0) {
        if (emitter->shared != 0) {
            count = emitter->shared->count;
        } else {
            count = emitter->count;
        }
        for (index = 0; index < count; index = index + 1) {
            FUN_00324740((void *)emitter->spriteHandles[index]);
        }
        RwFree((void *)(emitter->spriteBuffer));
    }
    if (emitter->quadBuffer != 0) {
        if (emitter->shared != 0) {
            count = emitter->shared->count;
        } else {
            count = emitter->count;
        }
        for (index = 0; index < count; index = index + 1) {
            FUN_003257e0((void *)emitter->quadHandles[index]);
        }
        RwFree((void *)(emitter->quadBuffer));
    }
    if (emitter->textureSet != 0) {
        FUN_00322660(emitter->textureSet);
    }
    if (emitter->rasterSet != 0) {
        FUN_00322f20(emitter->rasterSet);
    }
    if ((emitter->flags & 1) != 0) {
        mdlEffectFreeEmitterAllocation((int)(emitter->shared));
    }
    if (emitter->geometryBlock != 0) {
        GeometryBlockDestroy(emitter->geometryBlock);
    }
    RwFree((void *)(object));
}


// FUN_003268C0
u32 FUN_003268c0(u32 object)
{
    MdlEffectParticleEmitter *emitter;
    MdlEffectParticleInfo *info;
    u32 value;
    u32 raw;
    MdlEffectParticleBlock *block;
    EffGeometryBlock *geometry;

    emitter = (MdlEffectParticleEmitter *)object;
    info = emitter->resource->info;
    if (info->rate == 0) {
        value = info->fallbackRate * info->life;
    } else {
        value = info->rate * info->life;
    }
    if (300 < value) {
        value = 300;
    }
    raw = (u32)RwMalloc(sizeof(MdlEffectParticleBlock), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectParticleBlock));
    block = (MdlEffectParticleBlock *)raw;
    block->capacity = value;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    ParticleAllocRecords((EffParticleInstance *)block, mdlEffectLoadType(emitter->resource->type), (u32)(info));
    if (block->capacity == 0) {
        return raw;
    }
    geometry = emitter->geometry;
    if (geometry != NULL) {
        block->geometry = GeometryCloneBlock(geometry);
    }
    FUN_003269e0((EffParticleInstance*)block, (const EffParticleInstance*)emitter);
    return raw;
}


/* measured: FUN_003269e0 nd 56 -> 0 with local lifetimes enabled. */
#pragma push
#pragma opt_lifetimes on
// FUN_003269E0
void FUN_003269e0(EffParticleInstance* destination, const EffParticleInstance* source)
{
    u32 count;
    u32 bytes;
    u32 index;
    u8** copies;

    switch (source->kind) {
    case 1:
    case 4:
        destination->texScaleX = source->texScaleX;
        destination->texScaleY = source->texScaleY;
        break;
    case 2:
        if ((s32)destination->animation != 0)
            FUN_00322660((s32)destination->animation);
        destination->animation = (u8 *)FUN_003225d0((int*)source->animation);
        break;
    case 5:
        /* Replacing an existing mode uses the same emitter count for both arrays. */
        count = ((const MdlEffectEmitter*)source->emitter)->totalCount;
        if (count == 0)
            return;
        if (destination->childAllocation != NULL) {
            for (index = 0; index < count; index++)
                FUN_00324740(destination->children[index]);
            RwFree(destination->childAllocation);
            destination->children = NULL;
            destination->childAllocation = NULL;
        }
        bytes = count * sizeof(*copies);
        if (bytes == 0)
            return;
        copies = RwMalloc(bytes, 0x40000);
        destination->childAllocation = copies;
        destination->children = copies;
        for (index = 0; index < count; index++) {
            u32 copy = FUN_00324870(source->children[0]);
            destination->children[index] = (u8*)copy;
        }
        break;
    case 6:
        count = ((const MdlEffectEmitter*)source->emitter)->totalCount;
        if (count == 0)
            return;
        if (destination->modelAllocation != NULL) {
            for (index = 0; index < count; index++)
                FUN_003257e0(destination->models[index]);
            RwFree(destination->modelAllocation);
            destination->models = NULL;
            destination->modelAllocation = NULL;
        }
        bytes = count * sizeof(*copies);
        if (bytes == 0)
            return;
        copies = RwMalloc(bytes, 0x40000);
        destination->modelAllocation = copies;
        destination->models = copies;
        for (index = 0; index < count; index++) {
            u32 copy = (u32)FUN_00325920((const MdlEffectRoot *)source->models[0]);
            destination->models[index] = (u8*)copy;
        }
        break;
    case 7:
        if (destination->tlpRef != 0)
            FUN_00322f20(destination->tlpRef);
        destination->tlpRef = FUN_00322fb0(source->tlpRef);
        break;
    }
    destination->kind = source->kind;
}
#pragma pop


// FUN_00326C70
void ParticleAllocRecords(EffParticleInstance* particle, u32 sourceId, u32 options)
{
    if (particle->emitter != NULL) {
        mdlEffectFreeEmitterAllocation((int)particle->emitter);
    }
    particle->emitter = (u8 *)FUN_00332070((u16)sourceId, particle->recordCount, (const void *)options);
    particle->flags |= 1;
}


// FUN_00326CF0
void ParticleSetMaterialSlot(int particle, u32 source, u32 options)
{
    EffParticleInstance *instance = (EffParticleInstance *)particle;
    EffGeometryBlock *previousHandle = instance->geometry;

    if (previousHandle != NULL) {
        GeometryBlockDestroy(previousHandle);
    }
    switch (options) {
    case 1:
    case 4:
        instance->geometry = FUN_003234f0((u16)(source & 0xFFFF), 0x20080027);
        return;
    case 2:
        instance->geometry = FUN_003234f0((u16)(source & 0xFFFF), 0x200000A7);
        /* fallthrough */
    case 7:
        return;
    }
}


// FUN_00326DB0
void ParticleSetTextureById(u8 *particle, s32 source)
{
    RwTexture *texture = FUN_003210a0((u16)source);
    RwRaster *raster = texture->raster;
    f32 rasterHeight = (f32)raster->height;
    f32 rasterWidth = (f32)raster->width;

    ((EffParticleInstance *)particle)->texScaleX = rasterWidth / 2.0f / 16.0f;
    ((EffParticleInstance *)particle)->texScaleY = rasterHeight / 2.0f / 16.0f;
    RpMaterialSetTexture((RpMaterial *)((EffParticleInstance *)particle)->geometry->atomic->geometry->matList.materials[0], texture);
}


// FUN_00326E50
void ParticleSetTextureFromHandle(u8 *particle, s32 source)
{
    RwTexture *texture = FUN_003210c0((const TmxHeader *)source);
    RwRaster *raster = texture->raster;
    f32 rasterHeight = (f32)raster->height;
    f32 rasterWidth = (f32)raster->width;

    ((EffParticleInstance *)particle)->texScaleX = rasterWidth / 2.0f / 16.0f;
    ((EffParticleInstance *)particle)->texScaleY = rasterHeight / 2.0f / 16.0f;
    RpMaterialSetTexture((RpMaterial *)((EffParticleInstance *)particle)->geometry->atomic->geometry->matList.materials[0], texture);
    RwTextureDestroy(texture);
}


// FUN_00326F00
void ParticleSetLinkedGroup(int particle, u32 source)
{
    EffParticleInstance *instance = (EffParticleInstance *)particle;
    s32 previousHandle = (s32)instance->animation;

    if (previousHandle != 0) {
        FUN_00322660((int)previousHandle);
    }
    instance->animation = (u8 *)FUN_00322530((int)source);
}


// FUN_00326F60
void FUN_00326f60(u32 *object, int source)
{
    MdlEffectEmitterObject *emitter;
    u32 index;
    u32 value;
    u32 count;

    emitter = (MdlEffectEmitterObject *)object;
    if (emitter->shared != 0) {
        count = emitter->shared->count;
    } else {
        count = emitter->count;
    }
    if (emitter->spriteBuffer != 0) {
        for (index = 0; index < count; index = index + 1) {
            FUN_00324740((void *)emitter->spriteHandles[index]);
        }
        RwFree((void *)(emitter->spriteBuffer));
        emitter->spriteHandles = 0;
        emitter->spriteBuffer = 0;
    }
    if (count << 2 != 0) {
        index = (u32)RwMalloc(count << 2, 0x40000);
        emitter->spriteBuffer = index;
        emitter->spriteHandles = (u32 *)index;
        value = FUN_00324680(source);
        *emitter->spriteHandles = value;
        for (index = 1; index < count; index = index + 1) {
            value = FUN_00324870((void *)*emitter->spriteHandles);
            emitter->spriteHandles[index] = value;
        }
    }
}


// FUN_00327090
void FUN_00327090(u32 *object, int source)
{
    MdlEffectEmitterObject *emitter;
    u32 index;
    u32 value;
    u32 count;

    emitter = (MdlEffectEmitterObject *)object;
    if (emitter->shared != 0) {
        count = emitter->shared->count;
    } else {
        count = emitter->count;
    }
    if (emitter->quadBuffer != 0) {
        for (index = 0; index < count; index = index + 1) {
            FUN_003257e0((void *)emitter->quadHandles[index]);
        }
        RwFree((void *)(emitter->quadBuffer));
        emitter->quadHandles = 0;
        emitter->quadBuffer = 0;
    }
    if (count << 2 != 0) {
        index = (u32)RwMalloc(count << 2, 0x40000);
        emitter->quadBuffer = index;
        emitter->quadHandles = (u32 *)index;
        value = (u32)FUN_00324bd0((void *)source);
        *emitter->quadHandles = value;
        for (index = 1; index < count; index = index + 1) {
            value = (u32)FUN_00325920((const MdlEffectRoot *)(*emitter->quadHandles));
            emitter->quadHandles[index] = value;
        }
    }
}


// FUN_003271C0
void ParticleSetAuxResource(u8 *particle, s32 *source)
{
    EffParticleInstance *instance = (EffParticleInstance *)particle;
    s32 previousHandle = instance->tlpRef;

    if (previousHandle != 0) {
        FUN_00322f20((int)previousHandle);
    }
    instance->tlpRef = (s32)FUN_00322dc0((u32 *)source);
}


// FUN_00327220
void ParticleReleaseRecords(int particleAddress)
{
  if ((s32)((EffParticleInstance *)particleAddress)->emitter != 0) {
    FUN_00332200((s32)((EffParticleInstance *)particleAddress)->emitter);
  }
  return;
}


typedef struct ParticleUpdateRecord
{
    f32 position[4];
    s32 age;
    u32 color;
    f32 scale;
    f32 angle;
} ParticleUpdateRecord __attribute__((aligned(16)));

/* Per-frame update: scales each live particle record through the VU0 transform and writes its colour and angle. */
// FUN_00327250
void ParticleUpdateScaled(u8* particle, f32 scale)
{
    f32 transformedPosition[4] __attribute__((aligned(16)));
    u32 translationSnapshot[4] __attribute__((aligned(16)));
    u32 rotationSnapshot[4] __attribute__((aligned(16)));
    f32 transform[4][4] __attribute__((aligned(16)));
    s32 particleCount;
    u16 subtype;
    s32 emitterAddress;
    ParticleUpdateRecord* record;

    emitterAddress = (s32)((EffParticleInstance *)particle)->emitter;
    subtype = ((EffParticleInstance *)particle)->kind;
    switch (subtype)
    {
    case 5:
        record = (ParticleUpdateRecord *)((WaveSpawnEmitter *)emitterAddress)->particles;
        /* The object-array traversal starts after the record-base lookup. */
        {
            u8** objects = ((EffParticleInstance *)particle)->children;
            particleCount = (s32)((WaveSpawnEmitter *)emitterAddress)->totalCount;
            if ((((WaveSpawnEmitter *)emitterAddress)->flags & 1) == 0)
            {
                {
                    /* This traversal starts only after its emitter/setup phase. */
                    s32 index = 0;
                    while (index < particleCount)
                    {
                        if (record->age == 0)
                        {
                            FUN_00324930(*objects);
                        }
                        if (record->age >= 0)
                        {
                            FUN_00324a90(*objects, record->scale * scale);
                            FUN_00324a30(*objects, record);
                            FUN_00324990(*objects);
                        }
                        index++;
                        record++;
                        objects++;
                    }
                }
                return;
            }
            mdlEffectLoadQuadB(emitterAddress, (u32*)rotationSnapshot);
            mdlEffectLoadQuadA(emitterAddress, (u32*)translationSnapshot);
            __asm__ volatile(".set noreorder       \n"
                             "lqc2 $vf10, 0(%0)    \n"
                             ".set reorder         \n"
                             :
                             : "r"(rotationSnapshot)
                             : "$vf10", "memory");
            /* VU0 quaternion input is VF10; the helper produces VF28..VF31. */
            FUN_00357e30();
            __asm__ volatile(".set noreorder       \n"
                             "lqc2 $vf31, 0(%0)    \n"
                             ".set reorder         \n"
                             :
                             : "r"(translationSnapshot)
                             : "$vf31", "memory");
            __asm__ volatile(".set noreorder       \n"
                             "sqc2 $vf28, 0(%0)    \n"
                             "sqc2 $vf29, 16(%0)   \n"
                             "sqc2 $vf30, 32(%0)   \n"
                             "sqc2 $vf31, 48(%0)   \n"
                             ".set reorder         \n"
                             :
                             : "r"(transform)
                             : "$vf28", "$vf29", "$vf30", "$vf31", "memory");
            {
                /* This traversal starts only after its emitter/setup phase. */
                s32 index = 0;
                while (index < particleCount)
                {
                    if (record->age >= 0)
                    {
                        __asm__ volatile(".set noreorder                  \n"
                                         "lqc2 $vf28, 0(%0)                \n"
                                         "lqc2 $vf29, 16(%0)               \n"
                                         "lqc2 $vf30, 32(%0)               \n"
                                         "lqc2 $vf31, 48(%0)               \n"
                                         "lqc2 $vf10, 0(%1)                \n"
                                         "vmulax.xyzw $ACC, $vf28, $vf10x \n"
                                         "vmadday.xyzw $ACC, $vf29, $vf10y \n"
                                         "vmaddaz.xyzw $ACC, $vf30, $vf10z \n"
                                         "vmaddw.xyzw $vf10, $vf31, $vf0w \n"
                                         ".set reorder                    \n"
                                         :
                                         : "r"(transform), "r"(record)
                                         : "$vf28", "$vf29", "$vf30", "$vf31", "$vf10", "ACC", "memory");
                        __asm__ volatile(".set noreorder       \n"
                                         "sqc2 $vf10, 0(%0)    \n"
                                         ".set reorder         \n"
                                         :
                                         : "r"(transformedPosition)
                                         : "$vf10", "memory");
                        FUN_00324a90(*objects, record->scale * scale);
                        FUN_00324a30(*objects, transformedPosition);
                        FUN_00324990(*objects);
                    }
                    index++;
                    record++;
                    objects++;
                }
            }
            return;
        }
    case 6:
        record = (ParticleUpdateRecord *)((WaveSpawnEmitter *)emitterAddress)->particles;
        /* The object-array traversal starts after the record-base lookup. */
        {
            u8** objects = ((EffParticleInstance *)particle)->models;
            particleCount = (s32)((WaveSpawnEmitter *)emitterAddress)->totalCount;
            if ((((WaveSpawnEmitter *)emitterAddress)->flags & 1) == 0)
            {
                {
                    /* This traversal starts only after its emitter/setup phase. */
                    s32 index = 0;
                    while (index < particleCount)
                    {
                        if (record->age == 0)
                        {
                            FUN_00325b80(*objects);
                        }
                        if (record->age >= 0)
                        {
                            func_00325e40(*objects, record->scale * scale);
                            FUN_00325c10(*objects, (f32*)record);
                            FUN_003252a0(*objects);
                        }
                        index++;
                        record++;
                        objects++;
                    }
                }
                return;
            }
            mdlEffectLoadQuadB(emitterAddress, (u32*)rotationSnapshot);
            mdlEffectLoadQuadA(emitterAddress, (u32*)translationSnapshot);
            __asm__ volatile(".set noreorder       \n"
                             "lqc2 $vf10, 0(%0)    \n"
                             ".set reorder         \n"
                             :
                             : "r"(rotationSnapshot)
                             : "$vf10", "memory");
            /* VU0 quaternion input is VF10; the helper produces VF28..VF31. */
            FUN_00357e30();
            __asm__ volatile(".set noreorder       \n"
                             "lqc2 $vf31, 0(%0)    \n"
                             ".set reorder         \n"
                             :
                             : "r"(translationSnapshot)
                             : "$vf31", "memory");
            __asm__ volatile(".set noreorder       \n"
                             "sqc2 $vf28, 0(%0)    \n"
                             "sqc2 $vf29, 16(%0)   \n"
                             "sqc2 $vf30, 32(%0)   \n"
                             "sqc2 $vf31, 48(%0)   \n"
                             ".set reorder         \n"
                             :
                             : "r"(transform)
                             : "$vf28", "$vf29", "$vf30", "$vf31", "memory");
            {
                /* This traversal starts only after its emitter/setup phase. */
                s32 index = 0;
                while (index < particleCount)
                {
                    if (record->age == 0)
                    {
                        FUN_00325b80(*objects);
                    }
                    if (record->age >= 0)
                    {
                        __asm__ volatile(".set noreorder                  \n"
                                         "lqc2 $vf28, 0(%0)                \n"
                                         "lqc2 $vf29, 16(%0)               \n"
                                         "lqc2 $vf30, 32(%0)               \n"
                                         "lqc2 $vf31, 48(%0)               \n"
                                         "lqc2 $vf10, 0(%1)                \n"
                                         "vmulax.xyzw $ACC, $vf28, $vf10x \n"
                                         "vmadday.xyzw $ACC, $vf29, $vf10y \n"
                                         "vmaddaz.xyzw $ACC, $vf30, $vf10z \n"
                                         "vmaddw.xyzw $vf10, $vf31, $vf0w \n"
                                         ".set reorder                    \n"
                                         :
                                         : "r"(transform), "r"(record)
                                         : "$vf28", "$vf29", "$vf30", "$vf31", "$vf10", "ACC", "memory");
                        __asm__ volatile(".set noreorder       \n"
                                         "sqc2 $vf10, 0(%0)    \n"
                                         ".set reorder         \n"
                                         :
                                         : "r"(transformedPosition)
                                         : "$vf10", "memory");
                        func_00325e40(*objects, record->scale * scale);
                        FUN_00325c10(*objects, (f32*)transformedPosition);
                        FUN_003252a0(*objects);
                    }
                    index++;
                    record++;
                    objects++;
                }
            }
            return;
        }
    }
}


typedef struct EffPTankLock {
    u8 *data;
    s32 stride;
} EffPTankLock;

s32 FUN_00477050(RpAtomic *atomic);
s32 func_00474640(RpAtomic *atomic, EffPTankLock *lock, u32 dataFlags, u32 access);
RpAtomic *func_004747f0(RpAtomic *atomic);
extern f32 gEffectArcLowerA;
extern f32 gEffectArcStepB;
extern f32 gEffectArcLowerB;
extern f32 gEffectArcStepC;
extern f32 gEffectArcLowerC;
extern f32 gEffectArcStepD;

/* Project the particle's live records into its geometry or child objects (the P4 twin ParticleProjectVertices): kinds 1 and 4 write position, colour, size and
 * rotation streams of a PTank atomic, kind 2 the animated variant with a UV stream, kinds 5 and 6 recolour the child objects and kind 7 queues the particle
 * on the draw layer. The two colour loops hand the packed word to the call through EFFECT_VU_PACK_COLOR_RELOAD_V0: the word is stored in the loop's own
 * stack local and read back by the asm itself, which is what makes retail load the argument before the object pointer (read back from C the object is
 * loaded first: nd 16). Parameter order (particle, scale): the prologue copies them in that order, so the callers pass the particle first. */
// FUN_003275D0
void FUN_003275d0(int particle, float scale)
{
    EffParticleInstance *instance = (EffParticleInstance *)particle;
    RpMaterial *material;
    RwRGBA materialColor;
    EffectVuVector transformedPoint;
    EffectVuVector translationSnapshot;
    EffectVuVector rotationSnapshot;
    EffectVuVector transformStorage[4];
    EffectVuVector parentColor;
    MdlEffectTrackOutput animation;
    EffPTankLock rotationLock;
    EffPTankLock positionLock;
    EffPTankLock sizeLock;
    EffPTankLock colorLock;
    EffPTankLock uvLock;
    WaveSpawnEmitter *emitter;
    WaveSpawnParameters *parameters;
    SpawnParticle *record;
    u8 **objects;
    RpAtomic *atomic;
    s32 particleCount;
    s32 activeCount;
    f32 colorScale;
    f32 scaleX;
    f32 scaleY;
    s32 plainIndex;
    s32 transformedIndex;
    s32 animatedIndex;
    s32 animatedTransformedIndex;
    s32 effectIndex;
    s32 modelIndex;
    s32 inputColor;
    EffectVuVector *transformMatrix;
    EffectVuVector *transformedPosition;

    emitter = (WaveSpawnEmitter *)instance->emitter;
    inputColor = instance->packedColor;
    EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1_LOADING(inputColor, colorScale, 0.003921569f);
    effectVuStore10(&parentColor);
    particleCount = (s32)emitter->totalCount;
    if (particleCount == 0) {
        return;
    }
    if (emitter->ticks == 0) {
        return;
    }
    record = emitter->particles;
    switch (instance->kind) {
    case 1:
    case 4: {
        f32 upperAngle;
        f32 angleStep;
        f32 lowerAngle;
        activeCount = 0;
        scaleX = instance->texScaleX * scale;
        scaleY = instance->texScaleY * scale;
        atomic = instance->geometry->atomic;
        parameters = emitter->parameters;
        FUN_00477050(atomic);
        func_00474640(atomic, &positionLock, 1, 0x40000000);
        func_00474640(atomic, &colorLock, 2, 0x40000000);
        func_00474640(atomic, &sizeLock, 4, 0x40000000);
        func_00474640(atomic, &rotationLock, 0x20, 0x40000000);
        if ((emitter->flags & 1) == 0) {
            plainIndex = 0;
            angleStep = gFullTurnRadians;
            upperAngle = gPI;
            lowerAngle = gEffectArcLowerA;
            while (plainIndex < particleCount) {
                if (record->age >= 0) {
                    ((RwV3d *)positionLock.data)->x = record->position.lane[0];
                    ((RwV3d *)positionLock.data)->y = record->position.lane[1];
                    ((RwV3d *)positionLock.data)->z = record->position.lane[2];
                    positionLock.data += positionLock.stride;
                    *(u32 *)colorLock.data = record->color;
                    colorLock.data += colorLock.stride;
                    {
                        f32 f = record->angle;
                        if (!(f <= upperAngle)) {
                            while (!(f <= upperAngle)) {
                                f -= angleStep;
                            }
                        } else if (f < lowerAngle) {
                            while (f < lowerAngle) {
                                f += angleStep;
                            }
                        }
                        record->angle = f;
                        *(f32 *)rotationLock.data = f;
                        rotationLock.data += rotationLock.stride;
                    }
                    {
                        f32 s = record->size;
                        ((f32 *)sizeLock.data)[0] = scaleX * s;
                        ((f32 *)sizeLock.data)[1] = scaleY * s;
                        sizeLock.data += sizeLock.stride;
                    }
                    activeCount++;
                }
                plainIndex++;
                record++;
            }
        } else {
            mdlEffectLoadQuadB((s32)emitter, (u32 *)&rotationSnapshot);
            mdlEffectLoadQuadA((s32)emitter, (u32 *)&translationSnapshot);
            effectVuLoad10(&rotationSnapshot);
            FUN_00357e30();
            effectVuLoad31(&translationSnapshot);
            transformMatrix = transformStorage;
            effectVuStoreBasis(transformMatrix);
            transformedIndex = 0;
            upperAngle = gPI;
            angleStep = gEffectArcStepB;
            lowerAngle = gEffectArcLowerB;
            transformedPosition = &transformedPoint;
            while (transformedIndex < particleCount) {
                if (record->age >= 0) {
                    effectVuLoadBasis(transformMatrix);
                    effectVuLoad10(&record->position);
                    spawnVuTransformW10();
                    effectVuStore10(transformedPosition);
                    ((RwV3d *)positionLock.data)->x = transformedPoint.lane[0];
                    ((RwV3d *)positionLock.data)->y = transformedPoint.lane[1];
                    ((RwV3d *)positionLock.data)->z = transformedPoint.lane[2];
                    positionLock.data += positionLock.stride;
                    *(u32 *)colorLock.data = record->color;
                    colorLock.data += colorLock.stride;
                    {
                        f32 f = record->angle;
                        if (!(f <= upperAngle)) {
                            while (!(f <= upperAngle)) {
                                f -= angleStep;
                            }
                        } else if (f < lowerAngle) {
                            while (f < lowerAngle) {
                                f += angleStep;
                            }
                        }
                        record->angle = f;
                        *(f32 *)rotationLock.data = f;
                        rotationLock.data += rotationLock.stride;
                    }
                    {
                        f32 s = record->size;
                        ((f32 *)sizeLock.data)[0] = scaleX * s;
                        ((f32 *)sizeLock.data)[1] = scaleY * s;
                        sizeLock.data += sizeLock.stride;
                    }
                    activeCount++;
                }
                transformedIndex++;
                record++;
            }
        }
        func_004747f0(atomic);
        if (activeCount != 0) {
            *(u32 *)&materialColor = instance->packedColor;
            material = (RpMaterial *)atomic->geometry->matList.materials[0];
            material->color = materialColor;
            EFFECT_PTANK(atomic)->instanceFlags |= 0x800000;
            EFFECT_PTANK(atomic)->activeCount = activeCount;
            FldBootChain_Start(instance->geometry, parameters->resourceId);
        }
        break;
    }
    case 2: {
        s32 handle = (s32)instance->animation;
        s32 animatedActiveCount = 0;
        atomic = instance->geometry->atomic;
        parameters = emitter->parameters;
        FUN_00477050(atomic);
        func_00474640(atomic, &positionLock, 1, 0x40000000);
        func_00474640(atomic, &colorLock, 2, 0x40000000);
        func_00474640(atomic, &sizeLock, 4, 0x40000000);
        func_00474640(atomic, &rotationLock, 0x20, 0x40000000);
        func_00474640(atomic, &uvLock, 0x80, 0x40000000);
        RpMaterialSetTexture((RpMaterial *)atomic->geometry->matList.materials[0], FUN_00322da0((int *)handle, 0));
        if ((emitter->flags & 1) == 0) {
            animatedIndex = 0;
            while (animatedIndex < particleCount) {
                if (record->age >= 0) {
                    mdlEffectWrapTrackFrames(handle, (u32)record->age);
                    mdlEffectEvalSubPose(handle, &animation);
                    ((f32 *)uvLock.data)[0] = animation.u0;
                    ((f32 *)uvLock.data)[1] = animation.v0;
                    ((f32 *)uvLock.data)[2] = animation.u1;
                    ((f32 *)uvLock.data)[3] = animation.v1;
                    uvLock.data += uvLock.stride;
                    ((RwV3d *)positionLock.data)->x = record->position.lane[0];
                    ((RwV3d *)positionLock.data)->y = record->position.lane[1];
                    ((RwV3d *)positionLock.data)->z = record->position.lane[2];
                    positionLock.data += positionLock.stride;
                    {
                        u32 particleColor = record->color;
                        u32 animationColor;
                        f32 colorScale = 0.003921569f;
                        EFFECT_VU_UNPACK_SCALED_V0_TO11(particleColor, colorScale);
                        animationColor = animation.frameValue;
                        EFFECT_VU_UNPACK_SCALED_V0(animationColor, colorScale);
                        effectVuMultiply10By11();
                        *(u32 *)colorLock.data = effectVuPackColorViaSlotV0();
                        colorLock.data += colorLock.stride;
                    }
                    {
                        f32 f = record->angle + animation.value;
                        f32 upperAngle = gPI;
                        if (!(f <= upperAngle)) {
                            f32 angleStep = gEffectArcStepC;
                            while (!(f <= upperAngle)) {
                                f -= angleStep;
                            }
                        } else {
                            f32 lowerAngle = gEffectArcLowerC;
                            if (f < lowerAngle) {
                                f32 angleStep = gEffectArcStepD;
                                while (f < lowerAngle) {
                                    f += angleStep;
                                }
                            }
                        }
                        *(f32 *)rotationLock.data = f;
                        rotationLock.data += rotationLock.stride;
                    }
                    {
                        f32 s = record->size * scale;
                        ((f32 *)sizeLock.data)[0] = animation.right * s;
                        ((f32 *)sizeLock.data)[1] = animation.bottom * s;
                        sizeLock.data += sizeLock.stride;
                    }
                    animatedActiveCount++;
                }
                animatedIndex++;
                record++;
            }
        } else {
            f32 colorByteScale;
            f32 upperAngle;
            f32 angleStep;
            f32 lowerAngle;
            mdlEffectLoadQuadB((s32)emitter, (u32 *)&rotationSnapshot);
            mdlEffectLoadQuadA((s32)emitter, (u32 *)&translationSnapshot);
            effectVuLoad10(&rotationSnapshot);
            FUN_00357e30();
            effectVuLoad31(&translationSnapshot);
            effectVuStoreBasis(transformStorage);
            animatedTransformedIndex = 0;
            colorByteScale = 255.0f;
            upperAngle = gPI;
            angleStep = gEffectArcStepD;
            lowerAngle = (-3.1415927f);
            while (animatedTransformedIndex < particleCount) {
                if (record->age >= 0) {
                    mdlEffectWrapTrackFrames(handle, (u32)record->age);
                    mdlEffectEvalSubPose(handle, &animation);
                    effectVuLoadBasis(transformStorage);
                    effectVuLoad10(&record->position);
                    spawnVuTransformW10();
                    effectVuStore10(&transformedPoint);
                    ((f32 *)uvLock.data)[0] = animation.u0;
                    ((f32 *)uvLock.data)[1] = animation.v0;
                    ((f32 *)uvLock.data)[2] = animation.u1;
                    ((f32 *)uvLock.data)[3] = animation.v1;
                    uvLock.data += uvLock.stride;
                    ((RwV3d *)positionLock.data)->x = transformedPoint.lane[0];
                    ((RwV3d *)positionLock.data)->y = transformedPoint.lane[1];
                    ((RwV3d *)positionLock.data)->z = transformedPoint.lane[2];
                    positionLock.data += positionLock.stride;
                    {
                        u32 particleColor = record->color;
                        u32 animationColor;
                        EFFECT_VU_UNPACK_SCALED_V0_TO11(particleColor, colorScale);
                        animationColor = animation.frameValue;
                        EFFECT_VU_UNPACK_SCALED_V0(animationColor, colorScale);
                        effectVuMultiply10By11();
                        effectVuScaleFloat10(colorByteScale);
                        *(u32 *)colorLock.data = effectVuPackColorAfterScale();
                        colorLock.data += colorLock.stride;
                    }
                    {
                        f32 f = record->angle + animation.value;
                        if (!(f <= upperAngle)) {
                            while (!(f <= upperAngle)) {
                                f -= angleStep;
                            }
                        } else if (f < lowerAngle) {
                            while (f < lowerAngle) {
                                f += angleStep;
                            }
                        }
                        *(f32 *)rotationLock.data = f;
                        rotationLock.data += rotationLock.stride;
                    }
                    {
                        f32 s = record->size * scale;
                        ((f32 *)sizeLock.data)[0] = animation.right * s;
                        ((f32 *)sizeLock.data)[1] = animation.bottom * s;
                        sizeLock.data += sizeLock.stride;
                    }
                    animatedActiveCount++;
                }
                animatedTransformedIndex++;
                record++;
            }
        }
        func_004747f0(atomic);
        if (animatedActiveCount != 0) {
            *(u32 *)&materialColor = instance->packedColor;
            material = (RpMaterial *)atomic->geometry->matList.materials[0];
            material->color = materialColor;
            EFFECT_PTANK(atomic)->instanceFlags |= 0x800000;
            EFFECT_PTANK(atomic)->activeCount = animatedActiveCount;
            FldBootChain_Start(instance->geometry, parameters->resourceId);
        }
        break;
    }
    case 5:
        objects = instance->children;
        effectIndex = 0;
        while (effectIndex < particleCount) {
            if (record->age >= 0) {
                u32 particleColor = record->color;
                u32 packedColor;
                u32 color;
                EFFECT_VU_UNPACK_SCALED_V0(particleColor, colorScale);
                effectVuLoad11(&parentColor);
                effectVuMultiply10By11();
                EFFECT_VU_PACK_COLOR_RELOAD_V0(packedColor, color, "sw $2, packedColor\n" "lw %0, packedColor\n");
                FUN_00324af0((s32)*objects, color);
                FUN_003249e0((s32)*objects);
            }
            effectIndex++;
            record++;
            objects++;
        }
        break;
    case 6:
        objects = instance->models;
        modelIndex = 0;
        while (modelIndex < particleCount) {
            if (record->age >= 0) {
                u32 particleColor = record->color;
                u32 packedColor;
                u32 color;
                EFFECT_VU_UNPACK_SCALED_V0(particleColor, colorScale);
                effectVuLoad11(&parentColor);
                effectVuMultiply10By11();
                EFFECT_VU_PACK_COLOR_RELOAD_V0(packedColor, color, "sw $2, packedColor\n" "lw %0, packedColor\n");
                FUN_00326030((MdlEffectRoot *)*objects, color);
                FUN_00325500((MdlEffectRoot *)*objects);
            }
            modelIndex++;
            record++;
            objects++;
        }
        break;
    case 7:
        FUN_00321260(instance, emitter->parameters->resourceId);
        break;
    }
}


/* Draw the type-7 particle billboards: unpack the packed colour, project each live particle (directly, or through the
 * emitter basis when its flag is set) and submit one four-vertex strip per particle. */
/* measured: nd 20 -> 0 once the call-cast macro for RwV3dTransformPoint is gone (the cast on the third argument made
 * the compiler set the camera view matrix before the two stack-address arguments; retail sets it last). The second
 * path re-reads the particle age through a const view (nd 1309 without it), and its preloaded float constants stay
 * locals (literals nd 3106, loop invariants nd 1523). */
// FUN_003282E0
void FUN_003282e0(EffParticleInstance *instance)
{
    RwV3d worldPosition;
    RwV3d cameraPosition;
    EffectVuVector parent;
    MdlEffectScreenVertex vertices[4];
    u32 snapB[4] __attribute__((aligned(16)));
    u32 snapA[4] __attribute__((aligned(16)));
    EffectVuVector basis[4];
    MdlEffectFrameResult selection;
    WaveSpawnEmitter *emitter;
    SpawnParticle *record;
    s32 particleCount;
    s32 i;
    f32 nearDepth;
    f32 farDepth;
    f32 cameraNear;
    f32 cameraFar;
    PackedRgba packed;
    s32 w;
    s32 sourceColor;
    s32 transformedColor;
    u32 packedColor;
    u32 transformedPackedColor;
    f32 colorScale;
    w = instance->packedColor;
    EFFECT_VU_UNPACK_SCALED_V0_LOADING(w, colorScale, fGpffff8218);
    effectVuStore10(&parent);
    emitter = (WaveSpawnEmitter *)instance->emitter;
    record = emitter->particles;
    farDepth = RwIm2DGetFarScreenZ();
    nearDepth = RwIm2DGetNearScreenZ();
    cameraFar = kwlnGetMainCamera()->farPlane;
    cameraNear = kwlnGetMainCamera()->nearPlane;
    particleCount = (s32)emitter->totalCount;
    switch (instance->kind) {
    case 7:
    if (((s32)emitter->flags & 1) == 0) {
        f32 reciprocalDepth;
        f32 projectedDepth;
        f32 planeSpan;
        i = 0;
        planeSpan = cameraNear - cameraFar;
        nearDepth = nearDepth - farDepth;
        while (i < particleCount) {
            SpawnParticle *entry = record;
            if (entry->age >= 0) {
                u32 work;
                sourceColor = (s32)entry->color;
                EFFECT_VU_UNPACK_SCALED_V0(sourceColor, colorScale);
                effectVuLoad11(&parent);
                effectVuMultiply10By11();
                work = 0x437F0000U;
                __asm__ volatile(
                    "qmtc2.ni %0, $vf2\n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x\n"
                    "vftoi0.xyzw $vf10, $vf10\n"
                    "qmfc2.ni %0, $vf10\n"
                    "ppach %0, $0, %0\n"
                    "ppacb %0, $0, %0\n"
                    "sw %0, packedColor\n"
                    : "+r"(work), "=m"(packedColor)
                    :
                    : "$vf2", "$vf10", "memory");
                packed.word = packedColor;
                if (packed.rgba.a != 0) {
                    f32 width;
                    f32 height;
                    FUN_00322fd0(instance->tlpRef, (u32)entry->age, &selection);
                    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, selection.frame->raster);
                    width = entry->size * ((selection.width / 32.0f) * selection.alpha);
                    height = entry->size * ((selection.height / 32.0f) * selection.scale);
                    vertices[0].red = (f32)(u32)packed.rgba.r;
                    vertices[0].green = (f32)(u32)packed.rgba.g;
                    vertices[0].blue = (f32)(u32)packed.rgba.b;
                    vertices[0].alpha = (f32)(u32)packed.rgba.a;
                    vertices[1].red = (f32)(u32)packed.rgba.r;
                    vertices[1].green = (f32)(u32)packed.rgba.g;
                    vertices[1].blue = (f32)(u32)packed.rgba.b;
                    vertices[1].alpha = (f32)(u32)packed.rgba.a;
                    vertices[2].red = (f32)(u32)packed.rgba.r;
                    vertices[2].green = (f32)(u32)packed.rgba.g;
                    vertices[2].blue = (f32)(u32)packed.rgba.b;
                    vertices[2].alpha = (f32)(u32)packed.rgba.a;
                    vertices[3].red = (f32)(u32)packed.rgba.r;
                    vertices[3].green = (f32)(u32)packed.rgba.g;
                    vertices[3].blue = (f32)(u32)packed.rgba.b;
                    vertices[3].alpha = (f32)(u32)packed.rgba.a;
                    worldPosition.x = entry->position.lane[0];
                    worldPosition.y = entry->position.lane[1];
                    worldPosition.z = entry->position.lane[2];
                    RwV3dTransformPoint(&cameraPosition, &worldPosition, &kwlnGetMainCamera()->viewMatrix);
                    {
                        f32 ry = cameraPosition.y / cameraPosition.z;
                        f32 rx = cameraPosition.x / cameraPosition.z;
                        s32 bad;
                        if (rx < -2.0f || !(rx <= 2.0f) || ry < -2.0f || !(ry <= 2.0f)) {
                            bad = 1;
                        } else {
                            bad = 0;
                        }
                        if (bad == 0) {
                            f32 cosine;
                            f32 sine;
                            f32 widthCosine;
                            f32 heightCosine;
                            projectedDepth = (cameraNear / cameraPosition.z) * ((cameraPosition.z - cameraFar) * (nearDepth / planeSpan)) + (farDepth + 0.0f);
                            if (projectedDepth < 0.0f) {
                                projectedDepth = 0.0f;
                            }
                            reciprocalDepth = 1.0f / projectedDepth;
                            cosine = cosf(entry->angle);
                            sine = sinf(entry->angle);
                            widthCosine = width * cosine;
                            heightCosine = height * cosine;
                            width = width * sine;
                            height = height * sine;
                            vertices[0].u = 0.0f; vertices[0].v = 0.0f;
                            vertices[1].u = 1.0f; vertices[1].v = 0.0f;
                            vertices[2].u = 0.0f; vertices[2].v = 1.0f;
                            vertices[3].u = 1.0f; vertices[3].v = 1.0f;
                            {
                                vertices[0].x = 640.0f * ((cameraPosition.x + (-widthCosine + height)) / cameraPosition.z);
                                vertices[0].y = 448.0f * ((cameraPosition.y - (-width - heightCosine)) / cameraPosition.z);
                                vertices[0].z = projectedDepth;
                                vertices[0].reciprocalDepth = reciprocalDepth;
                                vertices[1].x = 640.0f * ((cameraPosition.x + (widthCosine + height)) / cameraPosition.z);
                                vertices[1].y = 448.0f * ((cameraPosition.y - (width - heightCosine)) / cameraPosition.z);
                                vertices[1].z = projectedDepth;
                                vertices[1].reciprocalDepth = reciprocalDepth;
                                vertices[2].x = 640.0f * ((cameraPosition.x + (-widthCosine - height)) / cameraPosition.z);
                                vertices[2].y = 448.0f * ((cameraPosition.y - (-width + heightCosine)) / cameraPosition.z);
                                vertices[2].z = projectedDepth;
                                vertices[2].reciprocalDepth = reciprocalDepth;
                                vertices[3].x = 640.0f * ((cameraPosition.x + (widthCosine - height)) / cameraPosition.z);
                                vertices[3].y = 448.0f * ((cameraPosition.y - (width + heightCosine)) / cameraPosition.z);
                                vertices[3].z = projectedDepth;
                                vertices[3].reciprocalDepth = reciprocalDepth;
                            }
                            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)vertices, 4);
                        }
                    }
                }
            }
            i++;
            record++;
        }
    } else {
        f32 full;
        f32 scale32;
        f32 neg2;
        f32 pos2;
        f32 zero;
        f32 one;
        f32 s640;
        f32 s448;
        mdlEffectLoadQuadB((s32)emitter, snapA);
        mdlEffectLoadQuadA((s32)emitter, snapB);
        __asm__ volatile("lqc2 $vf10, 0(%0)\n" : : "r"(snapA) : "$vf10", "memory");
        FUN_00357e30();
        __asm__ volatile("lqc2 $vf31, 0(%0)\n" : : "r"(snapB) : "$vf31", "memory");
        __asm__ volatile("sqc2 $vf28, 0(%0)\nsqc2 $vf29, 16(%0)\nsqc2 $vf30, 32(%0)\nsqc2 $vf31, 48(%0)\n" : : "r"(basis) : "$vf28", "$vf29", "$vf30", "$vf31", "memory");
        i = 0;
        full = 255.0f;
        scale32 = 32.0f;
        neg2 = -2.0f;
        pos2 = 2.0f;
        zero = 0.0f;
        one = 1.0f;
        s640 = 640.0f;
        s448 = 448.0f;
        while (i < particleCount) {
            SpawnParticle *entry = record;
            if (entry->age >= 0) {
                __asm__ volatile("lqc2 $vf28, 0(%0)\nlqc2 $vf29, 16(%0)\nlqc2 $vf30, 32(%0)\nlqc2 $vf31, 48(%0)\nlqc2 $vf10, 0(%1)\nvmulax.xyzw $ACC, $vf28, $vf10x\nvmadday.xyzw $ACC, $vf29, $vf10y\nvmaddaz.xyzw $ACC, $vf30, $vf10z\nvmaddw.xyzw $vf10, $vf31, $vf0w\n" : : "r"(basis), "r"(record) : "$vf28", "$vf29", "$vf30", "$vf31", "$vf10", "ACC", "memory");
                __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
                worldPosition.x = gEffectVuResult.lane[0];
                worldPosition.y = gEffectVuResult.lane[1];
                worldPosition.z = gEffectVuResult.lane[2];
                {
                    u32 work;
                    transformedColor = (s32)entry->color;
                    EFFECT_VU_UNPACK_SCALED_V0(transformedColor, colorScale);
                    effectVuLoad11(&parent);
                effectVuMultiply10By11();
                    __asm__ volatile(
                        "mfc1 %0, %2\n"
                        "nop\n"
                        "qmtc2.ni %0, $vf2\n"
                        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
                        "vftoi0.xyzw $vf10, $vf10\n"
                        "qmfc2.ni %0, $vf10\n"
                        "ppach %0, $0, %0\n"
                        "ppacb %0, $0, %0\n"
                        "sw %0, transformedPackedColor\n"
                        : "=&r"(work), "=m"(transformedPackedColor)
                        : "f"(full)
                        : "$vf2", "$vf10", "memory");
                    packed.word = transformedPackedColor;
                    if (packed.rgba.a != 0) {
                        f32 width;
                        f32 height;
                        u32 frameIndex;
                        const SpawnParticle *sample = record;

                        frameIndex = sample->age;
                        FUN_00322fd0(instance->tlpRef, frameIndex, &selection);
                        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, selection.frame->raster);
                        {
                            f32 particleScale = entry->size;
                            f32 dimension = selection.width / scale32;
                            dimension = dimension * selection.alpha;
                            width = particleScale * dimension;
                            dimension = selection.height / scale32;
                            dimension = dimension * selection.scale;
                            height = particleScale * dimension;
                        }
                        vertices[0].red = (f32)(u32)packed.rgba.r;
                        vertices[0].green = (f32)(u32)packed.rgba.g;
                        vertices[0].blue = (f32)(u32)packed.rgba.b;
                        vertices[0].alpha = (f32)(u32)packed.rgba.a;
                        vertices[1].red = (f32)(u32)packed.rgba.r;
                        vertices[1].green = (f32)(u32)packed.rgba.g;
                        vertices[1].blue = (f32)(u32)packed.rgba.b;
                        vertices[1].alpha = (f32)(u32)packed.rgba.a;
                        vertices[2].red = (f32)(u32)packed.rgba.r;
                        vertices[2].green = (f32)(u32)packed.rgba.g;
                        vertices[2].blue = (f32)(u32)packed.rgba.b;
                        vertices[2].alpha = (f32)(u32)packed.rgba.a;
                        vertices[3].red = (f32)(u32)packed.rgba.r;
                        vertices[3].green = (f32)(u32)packed.rgba.g;
                        vertices[3].blue = (f32)(u32)packed.rgba.b;
                        vertices[3].alpha = (f32)(u32)packed.rgba.a;
                        RwV3dTransformPoint(&cameraPosition, &worldPosition, &kwlnGetMainCamera()->viewMatrix);
                        {
                            f32 ry2 = cameraPosition.y / cameraPosition.z;
                            f32 rx2 = cameraPosition.x / cameraPosition.z;
                            s32 bad2;
                            if (rx2 < neg2 || !(rx2 <= pos2) || ry2 < neg2 || !(ry2 <= pos2)) {
                                bad2 = 1;
                            } else {
                                bad2 = 0;
                            }
                            if (bad2 == 0) {
                                f32 projectedDepth;
                                f32 inv2;
                                f32 cosine;
                                f32 sine;
                                f32 widthCosine;
                                f32 heightCosine;
                                projectedDepth = (cameraNear / cameraPosition.z) * ((cameraPosition.z - cameraFar) * ((nearDepth - farDepth) / (cameraNear - cameraFar))) + (farDepth + 0.0f);
                                if (projectedDepth < zero) {
                                    projectedDepth = zero;
                                }
                                inv2 = one / projectedDepth;
                                cosine = cosf(entry->angle);
                                sine = sinf(entry->angle);
                                widthCosine = width * cosine;
                                heightCosine = height * cosine;
                                width = width * sine;
                                height = height * sine;
                                vertices[0].u = zero; vertices[0].v = zero;
                                vertices[1].u = one; vertices[1].v = zero;
                                vertices[2].u = zero; vertices[2].v = one;
                                vertices[3].u = one; vertices[3].v = one;
                                {
                                    vertices[0].x = s640 * ((cameraPosition.x + (-widthCosine + height)) / cameraPosition.z);
                                    vertices[0].y = s448 * ((cameraPosition.y - (-width - heightCosine)) / cameraPosition.z);
                                    vertices[0].z = projectedDepth;
                                    vertices[0].reciprocalDepth = inv2;
                                    vertices[1].x = s640 * ((cameraPosition.x + (widthCosine + height)) / cameraPosition.z);
                                    vertices[1].y = s448 * ((cameraPosition.y - (width - heightCosine)) / cameraPosition.z);
                                    vertices[1].z = projectedDepth;
                                    vertices[1].reciprocalDepth = inv2;
                                    vertices[2].x = s640 * ((cameraPosition.x + (-widthCosine - height)) / cameraPosition.z);
                                    vertices[2].y = s448 * ((cameraPosition.y - (-width + heightCosine)) / cameraPosition.z);
                                    vertices[2].z = projectedDepth;
                                    vertices[2].reciprocalDepth = inv2;
                                    vertices[3].x = s640 * ((cameraPosition.x + (widthCosine - height)) / cameraPosition.z);
                                    vertices[3].y = s448 * ((cameraPosition.y - (width + heightCosine)) / cameraPosition.z);
                                    vertices[3].z = projectedDepth;
                                    vertices[3].reciprocalDepth = inv2;
                                }
                                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)vertices, 4);
                            }
                        }
                    }
                }
            }
            i++;
            record++;
        }
    }
    break;
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
}


// FUN_00329350
void ParticleReleaseEmitterAndUpdate(u8 *instance)
{
    u8 *emitter;

    emitter = ((EffParticleInstance *)instance)->emitter;
    if (emitter != 0) {
        mdlEffectAdvanceEmitter(emitter);
        ParticleUpdateScaled(instance, 1.0f);
    }
}


// FUN_003293A0
void mdlEffectSetUnitWeight(int particle)
{
    FUN_003275d0(particle, 1.0f);
}


// FUN_003293D0
void ParticleReleaseEmitterAndProject(int instance)
{
    u8 *emitter;

    emitter = ((EffParticleInstance *)instance)->emitter;
    if (emitter != 0) {
        mdlEffectAdvanceEmitter(emitter);
        ParticleUpdateScaled((u8 *)instance, 1.0f);
    }
    FUN_003275d0(instance, 1.0f);
}


// FUN_00329430
void ParticleSetEmitterPosition(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadA((s32)((EffParticleInstance *)instance)->emitter, position);
}


// FUN_00329460
void FUN_00329460(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadB((s32)((EffParticleInstance *)instance)->emitter, position);
}


/* Writes the object word at offset four. */ void mdlSetObjectHeaderValue(void* object, u32 value);
// FUN_00329490
/* Writes the object word at offset four. */
void mdlSetObjectHeaderValue(void* object, u32 value)
{
    ((MdlCallbackObject*)object)->unk04 = value;
}


// FUN_003294A0
void mdlEffectSetScaleAndNotify(int instance, f32 scale)
{
  ((EffParticleInstance *)instance)->scale = scale;
  EffEmitterApplyScale((u16 *)((EffParticleInstance *)instance)->emitter, scale);
  return;
}


// FUN_003294D0
void mdlFileEmitMaskedFrame1Packet(void)
{
  u64 lo;
  u32 hi;
  u8 *packet;
  u_long128 packed;

  FUN_004d59d0(0x80000000,2);
  hi = 0xe;
  lo = 0x1000000000008001;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  packet = puGpffffbd04;
  *(u_long128 *)packet = packed;
  hi = 0x4c;
  lo = uGpffffbd48 | 0xffffff00000000;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  ((u_long128 *)packet)[1] = packed;
  puGpffffbd04 = puGpffffbd04 + 0x20;
}

// FUN_00329550
void mdlFileRestoreFrame1Packet(void)
{
  u64 lo;
  u32 hi;
  u8 *packet;
  u_long128 packed;

  FUN_004d59d0(0x80000000,2);
  hi = 0xe;
  lo = 0x1000000000008001;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  packet = puGpffffbd04;
  *(u_long128 *)packet = packed;
  hi = 0x4c;
  lo = uGpffffbd48;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  ((u_long128 *)packet)[1] = packed;
  puGpffffbd04 = puGpffffbd04 + 0x20;
}

// FUN_003295C0
void mdlFileEmitClamp1Packet(u64 value)
{
  u64 lo;
  u32 hi;
  u8 *packet;
  u_long128 packed;

  FUN_004d59d0(0x80000000,2);
  hi = 0xe;
  lo = 0x1000000000008001;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  packet = puGpffffbd04;
  *(u_long128 *)packet = packed;
  hi = 8;
  lo = value;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  ((u_long128 *)packet)[1] = packed;
  puGpffffbd04 = puGpffffbd04 + 0x20;
}

// FUN_00329630
void mdlFileRestoreClamp1Packet(void)
{
  u64 lo;
  u32 hi;
  u8 *packet;
  u_long128 packed;

  FUN_004d59d0(0x80000000,2);
  hi = 0xe;
  lo = 0x1000000000008001;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  packet = puGpffffbd04;
  *(u_long128 *)packet = packed;
  hi = 8;
  lo = uGpffffbd68;
  __asm__ volatile (
      "pcpyld %0, %1, %2"
      : "=&r"(packed)
      : "r"(hi), "r"(lo));
  ((u_long128 *)packet)[1] = packed;
  puGpffffbd04 = puGpffffbd04 + 0x20;
}

// FUN_003296A0
void mdlEffectBuildBasisRows(RwMatrix* matrix, const f32 orientation[4])
{
    f32 work[4];

    effectVuLoad10((const EffectVuVector *)orientation);
    effMiscNormalizeVU();
    FUN_00357e30();
    __asm__ volatile("sqc2 $vf28, 0(%0)" : : "r"(work) : "memory");
    matrix->right.x = work[0];
    matrix->right.y = work[1];
    matrix->right.z = work[2];
    __asm__ volatile("sqc2 $vf29, 0(%0)" : : "r"(work) : "memory");
    matrix->up.x = work[0];
    matrix->up.y = work[1];
    matrix->up.z = work[2];
    __asm__ volatile("sqc2 $vf30, 0(%0)" : : "r"(work) : "memory");
    matrix->at.x = work[0];
    matrix->at.y = work[1];
    matrix->at.z = work[2];
    matrix->pos.x = 0.0f;
    matrix->pos.y = 0.0f;
    matrix->pos.z = 0.0f;
}

// FUN_00329740
void mdlEffectCopyCameraOrigin(EffectVuVector *output)
{
    u8 *obj;

    obj = (u8 *)RwFrameGetLTM((RwFrame*)((s32)((MdlEffectCamera *)(u32)kwlnGetMainCamera())->frame));
    output->lane[0] = ((RwMatrix *)obj)->at.x;
    output->lane[1] = ((RwMatrix *)obj)->at.y;
    output->lane[2] = ((RwMatrix *)obj)->at.z;
    output->lane[3] = 0.0f;
}


// FUN_003297A0
void mdlEffectCopyCameraAim(EffectVuVector *output)
{
    u8 *obj;

    obj = (u8 *)RwFrameGetLTM((RwFrame*)((s32)((MdlEffectCamera *)(u32)FUN_00198590())->frame));
    output->lane[0] = ((RwMatrix *)obj)->pos.x;
    output->lane[1] = ((RwMatrix *)obj)->pos.y;
    output->lane[2] = ((RwMatrix *)obj)->pos.z;
    output->lane[3] = 0.0f;
}


// FUN_00329800
void mdlEffectAimDirection(u8 *position, u8 *output)
{
    u8 *obj;
    f32 temp[4];

    obj = (u8 *)RwFrameGetLTM((RwFrame*)((s32)((MdlEffectCamera *)(u32)FUN_00198590())->frame));
    temp[0] = ((RwMatrix *)obj)->pos.x;
    temp[1] = ((RwMatrix *)obj)->pos.y;
    temp[2] = ((RwMatrix *)obj)->pos.z;
    temp[3] = 0.0f;
    __asm__ volatile(
        "lqc2 $vf10, 0(%0)         \n"
        :
        : "r"(position)
        : "$vf10", "memory");
    __asm__ volatile(
        "lqc2 $vf11, 0(%0)         \n"
        "vsub.xyzw $vf10, $vf10, $vf11 \n"
        "vmul.xyz $vf2, $vf10, $vf10 \n"
        "vmulax.w $ACC, $vf0, $vf2x \n"
        "vmadday.w $ACC, $vf0, $vf2y \n"
        "vmaddz.w $vf2, $vf0, $vf2z \n"
        "vrsqrt $Q, $vf0w, $vf2w \n"
        "vwaitq                   \n"
        "vmulq.xyz $vf10, $vf10, $Q \n"
        "sqc2 $vf10, 0(%1)         \n"
        :
        : "r"(temp), "r"(output)
        : "$vf10", "$vf11", "$vf2", "ACC", "Q", "memory");
}


// FUN_00329890


void mdlFileBuildAxisRotation(f32 angle)
{
  f32 square;
  f32 cosine;
  f32 sine;
  f32 oneMinusCosine;
  f32 xy;
  f32 xz;
  f32 yz;
  f32 xSine;
  f32 ySine;
  f32 zSine;
  RwMatrix matrix;
  f32 axis[4];

  cosine = cosf(angle);
  sine = sinf(angle);
  __asm__ volatile ("sqc2 vf10, 0(%0)" : : "r"(axis) : "memory");
  square = axis[0] * axis[0];
  matrix.right.x = square + (1.0f - square) * cosine;
  xy = axis[0] * axis[1];
  oneMinusCosine = 1.0f - cosine;
  zSine = axis[2] * sine;
  xy = xy * oneMinusCosine;
  matrix.right.y = zSine + xy;
  xz = axis[0] * axis[2];
  ySine = axis[1] * sine;
  xz = xz * oneMinusCosine;
  matrix.right.z = xz - ySine;
  matrix.flags = 0;
  matrix.up.x = xy - zSine;
  square = axis[1] * axis[1];
  matrix.up.y = square + (1.0f - square) * cosine;
  yz = axis[1] * axis[2];
  xSine = axis[0] * sine;
  yz = yz * oneMinusCosine;
  matrix.up.z = xSine + yz;
  matrix.pad1 = 0;
  matrix.at.x = ySine + xz;
  matrix.at.y = yz - xSine;
  square = axis[2] * axis[2];
  matrix.at.z = square + (1.0f - square) * cosine;
  matrix.pad2 = 0;
  __asm__ volatile (
      "lqc2 vf28, 0(%0)\n"
      "lqc2 vf29, 16(%0)\n"
      "lqc2 vf30, 32(%0)"
      : : "r"(&matrix) : "memory");
}


// FUN_003299B0
f32 mdlEffectProjectAnchorDepth(void)
{
    RwV3d transformed, input;
    f32 depth;
    RwMatrix *view;
    EffectVuVector output;

    effectVuStore10(&gEffectVuResult);
    input.x = gEffectVuResult.lane[0];
    input.y = gEffectVuResult.lane[1];
    input.z = gEffectVuResult.lane[2];
    view = &kwlnGetMainCamera()->viewMatrix;
    RwV3dTransformPoint(&transformed, &input, view);
    depth = transformed.z;
    output.lane[0] = 640.0f * (transformed.x / depth);
    output.lane[1] = 448.0f * (transformed.y / depth);
    output.lane[2] = 0.0f;
    output.lane[3] = 0.0f;
    effectVuLoad10(&output);
    return depth;
}

// FUN_00329A60
s32 mdlEffectAnchorOnScreen(void)
{
    struct {
        EffectVuVector anchor;
        u8 pad10[8];
        f32 screenX;
        f32 screenY;
        RwV3d point;
        u8 pad2C[4];
        RwV3d view;
        u8 pad3C[4];
    } work;
    f32 farPlane;
    f32 depthOrY;
    f32 nearPlane;
    f32 screenX;
    u8 *ptr;

    __asm__ volatile(
        "sqc2 $vf10, 0(%0) \n"
        :
        : "r"(&gEffectVuResult)
        : "$vf10", "memory");
    work.point.x = gEffectVuResult.lane[0];
    work.point.y = gEffectVuResult.lane[1];
    work.point.z = gEffectVuResult.lane[2];
    RwV3dTransformPoint(&work.view, &work.point,
                  (const RwMatrix *)mdlEffectCameraMatrix((u8 *)(u32)FUN_00198590()));
    ptr = (u8 *)(u32)FUN_00198590();
    nearPlane = ((MdlEffectCamera *)ptr)->nearPlane;
    ptr = (u8 *)(u32)FUN_00198590();
    farPlane = ((MdlEffectCamera *)ptr)->farPlane;
    depthOrY = work.view.z;
    if ((depthOrY <= nearPlane) || !(depthOrY < farPlane)) {
        return 0;
    }
    screenX = 640.0f * (work.view.x / depthOrY);
    work.screenX = screenX;
    depthOrY = 448.0f * (work.view.y / depthOrY);
    work.screenY = depthOrY;
    if (!(screenX < 0.0f) && !(depthOrY < 0.0f) &&
        (screenX <= 640.0f) && (depthOrY <= 448.0f)) {
        work.anchor.lane[0] = screenX;
        work.anchor.lane[1] = depthOrY;
        work.anchor.lane[2] = 0.0f;
        work.anchor.lane[3] = 0.0f;
        __asm__ volatile(
            "lqc2 $vf10, 0(%0) \n"
            :
            : "r"(&work.anchor)
            : "$vf10", "memory");
        return 1;
    }
    return 0;
}

// FUN_00329BA0
float mdlEffectAnchorScreenScale(float scale)
{
    s32 camera;
    MdlEffectFramePosition *frame;
    f32 depth;
    f32 nearPlane;
    f32 farPlane;
    f32 length;
    f32 result;
    struct {
        EffectVuVector projected;
        EffectVuVector input;
        EffectVuVector projectedSaved;
        EffectVuVector source;
        EffectVuVector transformed;
    } work;

    effectVuStore10(&work.input);
    effectVuStore10(&gEffectVuResult);
    work.source.lane[0] = gEffectVuResult.lane[0];
    work.source.lane[1] = gEffectVuResult.lane[1];
    work.source.lane[2] = gEffectVuResult.lane[2];
    camera = FUN_00198590();
    FUN_004c6be0(work.transformed.lane, work.source.lane, (s32)((MdlEffectCamera *)camera)->viewMatrix);
    depth = work.transformed.lane[2];
    work.projected.lane[0] = 640.0f * (work.transformed.lane[0] / depth);
    work.projected.lane[1] = 448.0f * (work.transformed.lane[1] / depth);
    work.projected.lane[2] = 0.0f;
    work.projected.lane[3] = 0.0f;
    effectVuLoad10(&work.projected);
    effectVuStore10(&work.projectedSaved);
    camera = FUN_00198590();
    nearPlane = ((MdlEffectCamera *)camera)->nearPlane;
    camera = FUN_00198590();
    farPlane = ((MdlEffectCamera *)camera)->farPlane;
    if (depth <= nearPlane || !(depth < farPlane)) {
        result = 0.0f;
    } else {
        camera = FUN_00198590();
        frame = (MdlEffectFramePosition *)((MdlEffectCamera *)camera)->frame;
        effectVuLoad10(&work.input);
        gEffectVuResult.lane[0] = frame->x;
        gEffectVuResult.lane[1] = frame->y;
        gEffectVuResult.lane[2] = frame->z;
        length = effectVuDistance3(&gEffectVuResult);
        effectVuLoad10(&work.projectedSaved);
        result = (scale * 650.0f) / length;
        if (!(result <= 1500.0f)) {
            result = 1500.0f;
        }
    }
    return result;
}


/* Retail's 364-byte Catmull-Rom interpolator builds tangents and returns its VU0 vector in vf10. */
// FUN_00329D60
void mdlEffectCatmullRomVU(const EffectVuVector *points, float t)
{
    EffectVuVector work[7];
    f32 square;
    f32 cube;
    f32 coefficient;

    square = t * t;
    cube = square * t;
    work[4].lane[0] = 0.5f;
    work[4].lane[1] = 0.5f;
    work[4].lane[2] = 0.5f;
    effectVuLoad10(&points[1]);
    effectVuLoad11(&points[0]);
    effectVuSubtract10By11();
    effectVuCopy10To12();
    effectVuLoad10(&points[2]);
    effectVuLoad11(&points[1]);
    effectVuSubtract10By11();
    effectVuAdd10();
    effectVuLoad11(&work[4]);
    effectVuMultiply10By11();
    effectVuStore10(&work[6]);
    effectVuLoad10(&points[2]);
    effectVuLoad11(&points[1]);
    effectVuSubtract10By11();
    effectVuCopy10To12();
    effectVuLoad10(&points[3]);
    effectVuLoad11(&points[2]);
    effectVuSubtract10By11();
    effectVuAdd10();
    effectVuLoad11(&work[4]);
    effectVuMultiply10By11();
    effectVuStore10(&work[5]);
    coefficient = cube * 2.0f - square * 3.0f + 1.0f;
    work[0].lane[0] = coefficient;
    work[0].lane[1] = coefficient;
    work[0].lane[2] = coefficient;
    coefficient = t + (cube - square * 2.0f);
    work[1].lane[0] = coefficient;
    work[1].lane[1] = coefficient;
    work[1].lane[2] = coefficient;
    coefficient = cube - square;
    work[2].lane[0] = coefficient;
    work[2].lane[1] = coefficient;
    work[2].lane[2] = coefficient;
    coefficient = cube * -2.0f + square * 3.0f;
    work[3].lane[0] = coefficient;
    work[3].lane[1] = coefficient;
    work[3].lane[2] = coefficient;
    effectVuLoad10(&work[0]);
    effectVuLoad11(&points[1]);
    effectVuMultiply10By11();
    effectVuCopy10To12();
    effectVuLoad10(&work[1]);
    effectVuLoad11(&work[6]);
    effectVuMultiply10By11();
    effectVuAdd12();
    effectVuLoad10(&work[2]);
    effectVuLoad11(&work[5]);
    effectVuMultiply10By11();
    effectVuAdd12();
    effectVuLoad10(&work[3]);
    effectVuLoad11(&points[2]);
    effectVuMultiply10By11();
    effectVuAdd10();
}


/* Convert the rotation rows to a quaternion in VU0 VF10. */
// FUN_00329ED0
void effMiscMatrixToQuatVU(const EffectVuVector rows[4])
{
    EffectVuVector q;
    f32 zz, yy, xx;
    f32 one;
    f32 traceXY, traceXYZ, trace;

    yy = rows[1].lane[1];
    xx = rows[0].lane[0];
    zz = rows[2].lane[2];
    one = 1.0f;
    traceXY = xx + yy;
    traceXYZ = zz + traceXY;
    trace = one + traceXYZ;
    if (!(trace < one)) {
        f32 s = 2.0f * sqrtf(trace);
        q.lane[3] = -(s / 4.0f);
        q.lane[0] = (rows[1].lane[2] - rows[2].lane[1]) / s;
        q.lane[1] = (rows[2].lane[0] - rows[0].lane[2]) / s;
        q.lane[2] = (rows[0].lane[1] - rows[1].lane[0]) / s;
    } else {
        u8 selected = !(xx > yy);
        s32 i;
        s32 j, k;
        s32 axisCount;
        s32 next;
        f32 dj, delta, radicand, sum;
        f32 sqrtSum;
        f32 root;
        f32 identity;
        f32 zero;

        if (!(zz <= rows[selected].lane[selected])) {
            selected = 2;
        }
        i = selected;
        next = i + 1;
        axisCount = 3;
        j = (u8)(next % axisCount);
        k = (u8)((j + 1) % axisCount);
        dj = rows[j].lane[j];
        delta = rows[i].lane[i] - dj;
        radicand = delta - rows[k].lane[k];
        identity = 1.0f;
        sum = identity + radicand;
        rwSqrt(&sqrtSum, sum);
        root = 2.0f * sqrtSum;
        zero = 0.0f;
        if (zero != root) {
            q.lane[i] = root / 4.0f;
            q.lane[j] = (rows[i].lane[j] + rows[j].lane[i]) / root;
            q.lane[k] = (rows[i].lane[k] + rows[k].lane[i]) / root;
            q.lane[3] = -((rows[j].lane[k] - rows[k].lane[j]) / root);
        } else {
            q.lane[i] = identity;
            q.lane[j] = zero;
            q.lane[k] = zero;
            q.lane[3] = zero;
        }
    }
    /* The quaternion is returned through the established VU0 vf10 ABI. */
    effectVuLoadAddress10(&q);
}


/* Evaluate the fade-in, full-opacity plateau and fade-out portions of a color key. */
static inline f32 mdlEffectColorOpacity(s32 frame, s32 duration, s32 fadeIn, s32 fadeOut, f32 fullOpacity)
{
    if (frame < fadeIn) {
        return (f32)frame / (f32)fadeIn;
    }
    if (fadeOut < frame) {
        return (f32)(duration - frame) / (f32)(duration - fadeOut);
    }
    return fullOpacity;
}
/* Interpolate the configured RGB keys in VU0 and apply the independent alpha envelope. Packed RGBA
 * returns as a sign-extended 32-bit word. */
// FUN_0032A120
s32 mdlEffectSamplePackedColor(u8 *colorData, u8 *opacityData, s32 frame, s32 duration)
{
    const EffectPackedColorKeys *colors = (const EffectPackedColorKeys *)colorData;
    const EffectPackedOpacityKeys *opacityKeys = (const EffectPackedOpacityKeys *)opacityData;
    s32 secondColor;
    s32 firstColor;
    s32 packedRgb;
    s32 mixedColor;
    const s32 *colorSource;
    f32 normalization;
    f32 blend;
    f32 durationFloat;
    f32 scaledAlpha;
    f32 alphaFloat;
    f32 opacity;
    s32 baseAlpha;
    s32 alpha;
    s32 endColor;
    s32 startColor;
    u8 mode;
    f32 inverseBlend;
    f32 segmentSpan;
    s32 endFrame;
    s32 startFrame;

    if (duration == 0) {
        return (s32)((colors->startColor & 0xFFFFFFU) |
                     (opacityKeys->alpha << 24));
    }
    durationFloat = (f32)duration;
    mode = colors->mode;
    switch (mode) {
    case 0:
        startColor = (s32)colors->startColor;
        endColor = (s32)colors->endColor;
        blend = (f32)frame / durationFloat;
        break;
    case 1:
        endFrame = (s32)(colors->firstFraction * durationFloat);
        if (frame < endFrame) {
            startColor = (s32)colors->startColor;
            endColor = (s32)colors->firstMiddleColor;
            blend = (f32)frame / (f32)endFrame;
        } else {
            startColor = (s32)colors->firstMiddleColor;
            endColor = (s32)colors->endColor;
            segmentSpan = (f32)(duration - endFrame);
            blend = (f32)(frame - endFrame) / segmentSpan;
        }
        break;
    case 2:
        startFrame = (s32)(colors->firstFraction * durationFloat);
        if (frame < startFrame) {
            startColor = (s32)colors->startColor;
            endColor = (s32)colors->firstMiddleColor;
            blend = (f32)frame / (f32)startFrame;
        } else {
            endFrame = (s32)(colors->secondFraction * durationFloat);
            if (frame < endFrame) {
                startColor = (s32)colors->firstMiddleColor;
                endColor = (s32)colors->secondMiddleColor;
                segmentSpan = (f32)(endFrame - startFrame);
                blend = (f32)(frame - startFrame) / segmentSpan;
            } else {
                startColor = (s32)colors->secondMiddleColor;
                endColor = (s32)colors->endColor;
                segmentSpan = (f32)(duration - endFrame);
                blend = (f32)(frame - endFrame) / segmentSpan;
            }
        }
        break;
    default:
        startColor = (s32)colors->startColor;
        endColor = (s32)colors->endColor;
        blend = 0.0f;
        break;
    }
    secondColor = endColor;
    colorSource = &secondColor;
    normalization = 0.003921569f;
    effectVuUnpackColor10((const u32 *)colorSource, normalization);
    __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf10", "$vf11");
    firstColor = startColor;
    effectVuUnpackColor10((const u32 *)&firstColor, normalization);
    opacity = 1.0f; /* Full alpha between the two independently configured ramps. */
    inverseBlend = opacity - blend;
    effectVuScale10(inverseBlend);
    effectVuScale11(blend);
    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
    {
        u32 colorWork = 0x437F0000U; /* Binary32 255.0f for the VU color scale. */
        __asm__ volatile(
            "qmtc2.ni %0, $vf2\n"
            "vmulx.xyzw $vf10, $vf10, $vf2x\n"
            "vftoi0.xyzw $vf10, $vf10\n"
            "qmfc2.ni %0, $vf10\n"
            "ppach %0, $zero, %0\n"
            "ppacb %0, $zero, %0\n"
            "sw %0, packedRgb\n"
            : "+r"(colorWork), "=m"(packedRgb)
            : : "$vf2", "$vf10");
    }
    mixedColor = packedRgb;
    {
        s32 fadeIn = (s32)(opacityKeys->fadeInFraction * durationFloat);
        s32 fadeOut = (s32)(opacityKeys->fadeOutFraction * durationFloat);
        opacity = mdlEffectColorOpacity(frame, duration, fadeIn, fadeOut, opacity);
    }
    baseAlpha = (s32)opacityKeys->alpha;
    alphaFloat = (f32)(u32)baseAlpha;
    scaledAlpha = alphaFloat * opacity;
    alpha = (s32)(u32)scaledAlpha;
    return (s32)(((u32)mixedColor & 0xFFFFFFU) | ((u32)alpha << 24));
}


#pragma opt_propagation off
// FUN_0032A540
f32 mdlEffectSampleScalarKeys(u8 *keys, s32 frame, s32 duration)
{
    u8 mode;
    f32 from;
    f32 to;
    f32 t;
    f32 durationFloat;

    if (duration == 0) {
        return ((MdlEffectScalarKeys *)keys)->start;
    }

    durationFloat = (f32)duration;
    mode = ((MdlEffectScalarKeys *)keys)->mode;
    switch (mode) {
    case 0:
        from = ((MdlEffectScalarKeys *)keys)->start;
        to = ((MdlEffectScalarKeys *)keys)->end;
        t = (f32)frame / durationFloat;
        break;
    case 1: {
        s32 middleFrame = (s32)(((MdlEffectScalarKeys *)keys)->firstFraction * durationFloat);
        if (frame < middleFrame) {
            from = ((MdlEffectScalarKeys *)keys)->start;
            to = ((MdlEffectScalarKeys *)keys)->firstMiddle;
            t = (f32)frame / (f32)middleFrame;
        } else {
            f32 denom;
            from = ((MdlEffectScalarKeys *)keys)->firstMiddle;
            to = ((MdlEffectScalarKeys *)keys)->end;
            denom = (f32)(duration - middleFrame);
            t = (f32)(frame - middleFrame) / denom;
        }
        break;
    }
    case 2: {
        s32 firstFrame = (s32)(((MdlEffectScalarKeys *)keys)->firstFraction * durationFloat);
        if (frame < firstFrame) {
            from = ((MdlEffectScalarKeys *)keys)->start;
            to = ((MdlEffectScalarKeys *)keys)->firstMiddle;
            t = (f32)frame / (f32)firstFrame;
        } else {
            s32 secondFrame = (s32)(((MdlEffectScalarKeys *)keys)->secondFraction * durationFloat);
            if (frame < secondFrame) {
                from = ((MdlEffectScalarKeys *)keys)->firstMiddle;
                to = ((MdlEffectScalarKeys *)keys)->secondMiddle;
                {
                    f32 denom = (f32)(secondFrame - firstFrame);
                    t = (f32)(frame - firstFrame) / denom;
                }
            } else {
                f32 denom;
                from = ((MdlEffectScalarKeys *)keys)->secondMiddle;
                to = ((MdlEffectScalarKeys *)keys)->end;
                denom = (f32)(duration - secondFrame);
                t = (f32)(frame - secondFrame) / denom;
            }
        }
        break;
    }
    default:
        from = ((MdlEffectScalarKeys *)keys)->start;
        to = ((MdlEffectScalarKeys *)keys)->end;
        t = 0.0f;
        break;
    }

    return from + t * (to - from);
}
#pragma opt_propagation on


// FUN_0032A770
void mdlEffectSampleKeyState(u8 *particle, u8 *parameters, s32 frame, u_long128 *previousPosition)
{
    MdlEffectEmitterParameters *params;
    u_long128 projectedDelta;
    s32 size;

    params = (MdlEffectEmitterParameters *)parameters;
    size = params->lifetime;
    ((SpawnParticle *)particle)->color =
        mdlEffectSamplePackedColor(parameters + 0x2C, parameters + 0x50, frame, size);
    size = params->lifetime;
    ((SpawnParticle *)particle)->size =
        mdlEffectSampleScalarKeys(parameters + 0x60, frame, size);
    if (params->angleMode != 2) {
        size = params->lifetime;
        ((SpawnParticle *)particle)->angle =
            mdlEffectSampleScalarKeys(parameters + 0x8C, frame, size);
        return;
    }
    __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(particle) : "$vf10", "memory");
    mdlEffectProjectAnchorDepth();
    __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf10", "$vf11", "memory");
    __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(previousPosition) : "$vf10", "memory");
    mdlEffectProjectAnchorDepth();
    __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11", "memory");
    __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&projectedDelta) : "$vf10", "memory");
    if ((((EffectVuVector *)&projectedDelta)->lane[0] != 0.0f) ||
        (((EffectVuVector *)&projectedDelta)->lane[1] != 0.0f)) {
        ((SpawnParticle *)particle)->angle =
            FUN_0052ea18(((EffectVuVector *)&projectedDelta)->lane[1],
                          ((EffectVuVector *)&projectedDelta)->lane[0]);
        return;
    }
    ((SpawnParticle *)particle)->angle = 0.0f;
}


/* Update a particle's trail: shift the trail slots back by one trail width, fading their alpha, copy the particle into
 * the head slot and interpolate the slots between the head and the next stored sample (a Catmull-Rom spline through the
 * last four samples once enough history exists, a linear blend before that), together with size, angle and packed colour.
 * Ported from the Persona 4 twin (mdlEffectUpdateParticleTrail at 0x0048B340, found by name).
 * Residual (measured 21 edits, 423 of 423 instructions, the opcode sequence and every stack slot as retail): the else (linear blend) branch declares
 * `const f32 one3 = 1.0f` like the twin, which is what gives retail's fresh `lui 0x3F80`/`mtc1` there instead of sharing the saved `$f20` (`one`)
 * with the spline branch; the per-branch locals are block-scoped as in the twin, including `packedTmp`/`colorTransfer` of the colour pack (the
 * twin's asm in the function body: the helper's own inline local took its frame slot after the else branch's locals, retail's order is the
 * source order, 0x14C..0x138), and the call-free blend loop has its own counter `m` (a caller-saved register; the counter shared with the
 * spline loop took `$s3`). What is left is register naming in that branch (retail: counter `$t0`, 255.0 transfer `$t1`, loop bound `$a0`, anchor
 * `$a3`; ours: `$t1`, `$t0`, `$a1`, `$a0`) and two `addu` with swapped operands (`last` index first, `anchor` base first). The allocator spills
 * here, so tools/ra_want.py does not apply; 100 shuffles of the block locals, 160 of the function-level locals and the twin's pragma set
 * (`opt_lifetimes on`, no `opt_propagation off`: 73 edits) measured no better. `opt_propagation off` and `opt_lifetimes off` keep `one`, the
 * `src1 = clear` copy and the long-lived variable ranges; the width copy `step` gives the head-slot address its own shift as retail does; the
 * spline control points are passed first (retail evaluates the pointer before the float). */
#pragma push
/* measured: retail keeps the constant `one` in a saved FPR and the `src1 = clear` copy; whole-variable lifetimes. */
#pragma opt_propagation off
#pragma opt_lifetimes off
#pragma opt_loop_invariants on
// FUN_0032A890 NONMATCHING
void mdlEffectUpdateParticleTrail(void *emitterData, SpawnParticle *particle)
{
    MdlEffectTrailEmitter *emitter = emitterData;
    SpawnParticle *trailParticle;
    EffectVuVector controlPoints[4];
    EffectVuVector colorVector;
    EffectVuVector colorStep;
    u32 k;
    u32 i;
    SpawnParticle *src1;
    SpawnParticle *iter;
    SpawnParticle *clear;
    u32 j;
    SpawnParticle *dst1;
    s32 trailWidth;
    MdlEffectEmitterParameters *config;
    u32 trailCount;
    u32 shiftCount;
    s32 step;
    u32 trailLength;
    s32 age;
    f32 one;
    f32 acc;
    f32 invN;
    f32 scaleTop;
    f32 inv2;
    f32 acc2;
    f32 baseX;
    f32 diffX;
    f32 baseY;
    f32 diffY;
    f32 ftmp;
    u32 alpha;
    u32 lo;
    SpawnParticle *second;
    u32 particleIndex;

    config = emitter->parameters;
    trailWidth = config->trailWidth;
    trailCount = config->trailCount;
    trailLength = trailCount * (u32)trailWidth;
    if (trailLength == 0) {
        return;
    }
    age = particle->age;
    /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
    particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
    clear = emitter->particles + (emitter->primaryCount + particleIndex * trailLength);
    if (age == 0) {
        memcpy(clear, particle, 32);
        src1 = clear;
        i = 0;
        while (i < trailLength) {
            src1->age = -1;
            src1++;
            i += 1;
        }
        return;
    }
    trailParticle = clear;
    trailParticle->age = age - 1;
    one = 1.0f;
    invN = one / (f32)(u32)trailLength;
    acc = 0.0f;
    scaleTop = (f32)(u32)(particle->color >> 24);
    shiftCount = trailLength - (u32)trailWidth;
    dst1 = clear + trailLength - 1;
    step = trailWidth;
    src1 = dst1 - trailWidth;
    j = 0;
    while (j < shiftCount) {
        memcpy(dst1, src1, 32);
        lo = ((EffTrailColor *)&src1->color)->rgb;
        ftmp = scaleTop * acc;
        alpha = (u32)ftmp;
        dst1->color = lo | (alpha << 24);
        acc = acc + invN;
        dst1--;
        src1--;
        j += 1;
    }
    memcpy(clear, particle, 32);
    clear->age = -1;
    if (trailWidth == 1 || trailCount < 2) {
        return;
    }
    if (age >= 2 && trailCount >= 3) {
        SpawnParticle *last;
        u32 colTmpA;
        u32 colTmpB;
        f32 scale;
        u32 packedTmp;
        u32 colorTransfer;

        last = clear + trailWidth * 2;
        if (last->age < 0) {
            return;
        }
        {
            EffectVuVector *dst = &controlPoints[0];

            *dst = *(EffectVuVector *)last;
            dst = &controlPoints[1];
            second = clear + step;
            *dst = *(EffectVuVector *)second;
            dst = &controlPoints[2];
            *dst = *(EffectVuVector *)clear;
            dst = &controlPoints[3];
            *dst = *(EffectVuVector *)clear;
        }
        iter = second - 1;
        acc2 = 0.0f;
        inv2 = one / (f32)(u32)((u32)trailWidth + 1);
        baseX = second->size;
        diffX = clear->size - baseX;
        baseY = second->angle;
        diffY = clear->angle - baseY;
        colTmpA = clear->color;
        EFFECT_VU_UNPACK_SCALED_V0_LOADING(colTmpA, scale, 0.003921569f);
        __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
        colTmpB = second->color;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(colTmpB, scale);
        effectVuStore10(&colorVector);
        __asm__ volatile(
            "vsub.xyzw $vf11, $vf11, $vf10\n"
            "vaddw.xyz $vf10, $vf0, $vf0w\n"
            "vmulx.w $vf10, $vf0, $vf0x\n" : : : "$vf10", "$vf11");
        effectVuScale10(inv2);
        __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
        effectVuStore10(&colorStep);
        for (k = 0; k < (u32)trailWidth - 1; iter--, k++) {
            acc2 = acc2 + inv2;
            mdlEffectCatmullRomVU(controlPoints, acc2);
            effectVuStore10((EffectVuVector *)iter);
            iter->size = baseX + diffX * acc2;
            iter->angle = baseY + diffY * acc2;
            effectVuLoad10(&colorVector);
            effectVuLoad11(&colorStep);
            __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            effectVuStore10(&colorVector);
            __asm__ volatile(
                "qmtc2.ni %2, $vf2
"
                "vmulx.xyzw $vf10, $vf10, $vf2x
"
                "vftoi0.xyzw $vf10, $vf10
"
                "qmfc2.ni %0, $vf10
"
                "ppach %0, $zero, %0
"
                "ppacb %0, $zero, %0
"
                "sw %0, packedTmp
"
                : "=&r"(colorTransfer), "=m"(packedTmp)
                : "r"(255.0f)
                : "$vf2", "$vf10");
            iter->color = packedTmp;
            iter->age = age;
        }
    } else {
        SpawnParticle *anchor;
        u32 colTmpA3;
        u32 colTmpB3;
        f32 scale3;
        f32 inv3;
        const f32 one3 = 1.0f;
        f32 acc3;
        f32 bx;
        f32 dx;
        f32 by;
        f32 dy;
        u32 m;
        u32 packedTmp;
        u32 colorTransfer;

        if (age <= 0) {
            return;
        }
        anchor = clear + trailWidth;
        if (anchor->age < 0) {
            return;
        }
        src1 = anchor - 1;
        acc3 = 0.0f;
        inv3 = one3 / (f32)(u32)((u32)trailWidth + 1);
        bx = anchor->size;
        dx = clear->size - bx;
        by = anchor->angle;
        dy = clear->angle - by;
        colTmpA3 = clear->color;
        EFFECT_VU_UNPACK_SCALED_V0_LOADING(colTmpA3, scale3, 0.003921569f);
        __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
        colTmpB3 = anchor->color;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(colTmpB3, scale3);
        effectVuStore10(&colorVector);
        __asm__ volatile(
            "vsub.xyzw $vf11, $vf11, $vf10\n"
            "vaddw.xyz $vf10, $vf0, $vf0w\n"
            "vmulx.w $vf10, $vf0, $vf0x\n" : : : "$vf10", "$vf11");
        effectVuScale10(inv3);
        __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
        effectVuStore10(&colorStep);
        for (m = 0; m < (u32)trailWidth - 1; src1--, m++) {
            acc3 = acc3 + inv3;
            effectVuLoad10(&anchor->position);
            effectVuLoad11(&clear->position);
            effectVuBlend10With11(acc3);
            effectVuStore10(&src1->position);
            src1->size = bx + dx * acc3;
            src1->angle = by + dy * acc3;
            effectVuLoad10(&colorVector);
            effectVuLoad11(&colorStep);
            __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            effectVuStore10(&colorVector);
            __asm__ volatile(
                "qmtc2.ni %2, $vf2
"
                "vmulx.xyzw $vf10, $vf10, $vf2x
"
                "vftoi0.xyzw $vf10, $vf10
"
                "qmfc2.ni %0, $vf10
"
                "ppach %0, $zero, %0
"
                "ppacb %0, $zero, %0
"
                "sw %0, packedTmp
"
                : "=&r"(colorTransfer), "=m"(packedTmp)
                : "r"(255.0f)
                : "$vf2", "$vf10");
            src1->color = packedTmp;
            src1->age = age;
        }
    }
}
#pragma pop


/* measured: retail's byte-valued preroll flag and the position snapshot pointer survive only with
 * propagation off, and retail hoists loop invariants in EffWaveUpdate. */
// FUN_0032AF30
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
void EffWaveUpdate(u8 *emitterData)
{
    EffectVuVector direction;
    EffectVuVector spreadVector;
    u_long128 previousPosition;
    u32 count;
    u32 flags;
    SpawnParticle *particle;
    WaveSpawnState *state;
    WaveSpawnParameters *parameters;
    WaveSpawnEmitter *const emitter = (WaveSpawnEmitter *)emitterData;
    s32 lifetime;
    s32 emissionDuration;
    u8 angleMode;
    f32 gravity;
    f32 zero;
    f32 one, half, two;
    f32 angleScale;
    s32 spawnBudget;
    s32 preroll;
    u32 index;
    s32 sample;
    f32 scaledValue;
    f32 sampleValue;
    s32 age;
    s32 trailCount;
    s32 trailWidth;
    s32 trailLength;
    SpawnParticle *trail;
    s32 trailIndex;
    u32 particleIndex;
    f32 a;
    f32 finalAmplitudeVariation;
    f32 b;
    f32 c;
    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->emissionDuration;
    angleMode = parameters->angleMode;
    gravity = parameters->gravity;
    /* VU multiplication consumes W as well as the three spatial lanes. */
    spreadVector.lane[3] = 0.0f;
    effectVuLoad10(&parameters->rotation);
    effMiscBuildRotationVU();
    if ((emissionDuration != 0) && (emitter->ticks >= emissionDuration)) {
        preroll = 0;
        spawnBudget = 0;
    } else if ((emitter->ticks == 0) && (parameters->preroll != 0)) {
        /* Keep the byte-valued enable phase distinct from its loop flag. */
        u8 initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->emissionVariation <= 0.0f)) {
            scaledValue = (gFldShadowViewScale - parameters->emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scaledValue;
        } else {
            sample = parameters->emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    zero = 0.0f;
    one = 1.0f;
    half = 0.5f;
    two = 2.0f;
    angleScale = gFullTurnRadians;
    while (index < count) {
        if (particle->age >= lifetime) {
        if (emissionDuration != 0) {
            sample = -2;
        } else {
            sample = -1;
        }
        particle->age = sample;
        trailCount = emitter->parameters->trailCount;
        trailWidth = emitter->parameters->trailWidth;
        trailLength = trailCount * trailWidth;
        if (trailLength != 0) {
            /* The live emitter base/count may differ from the loop capture. */
            /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
            particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
            trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
            trailIndex = 0;
            while (trailIndex < trailLength) {
                trail->age = -1;
                trail += 1;
                trailIndex += 1;
            }
        }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
            if ((flags & 1) != 0) {
                state->direction[0] = zero;
                state->direction[1] = one;
                state->direction[2] = zero;
            } else {
                effectVuLoad10(&gEffectVuUpA);
                spawnVuTransform10();
                effectVuStore10(&direction);
                state->direction[0] = direction.lane[0];
                state->direction[1] = direction.lane[1];
                state->direction[2] = direction.lane[2];
            }
            b = effMiscRandFloat(NULL);
            direction.lane[0] = two * (b - half);
            direction.lane[1] = zero;
            b = effMiscRandFloat(NULL);
            direction.lane[2] = two * (b - half);
            direction.lane[3] = zero;
            effectVuLoad10(&direction);
            spawnVuNormalize10();
            if ((flags & 1) == 0) {
                spawnVuTransform10();
            }
            effectVuStore10(&direction);
            state->waveDirection[0] = direction.lane[0];
            state->waveDirection[1] = direction.lane[1];
            state->waveDirection[2] = direction.lane[2];
            a = parameters->speedVariation;
            b = effMiscRandFloat(NULL);
            state->speed = parameters->speed * ((one - a) + a * b);
            a = parameters->initialAmplitudeVariation;
            b = effMiscRandFloat(NULL);
            c = parameters->initialAmplitude * ((one - a) + a * b);
            finalAmplitudeVariation = parameters->finalAmplitudeVariation;
            b = effMiscRandFloat(NULL);
            scaledValue = parameters->finalAmplitude * ((one - finalAmplitudeVariation) + finalAmplitudeVariation * b);
            state->amplitude = c;
            state->amplitudeStep = (scaledValue - c) / (f32)lifetime;
            a = parameters->phaseStepVariation;
            b = effMiscRandFloat(NULL);
            state->phaseStep = parameters->phaseStep * ((one - a) + a * b);
            b = effMiscRandFloat(NULL);
            state->phase = angleScale * b;
            state->previousSine = sinf(state->phase);
            b = effMiscRandFloat(NULL);
            c = parameters->spread * (two * (b - half));
            spreadVector.lane[0] = c;
            spreadVector.lane[1] = c;
            spreadVector.lane[2] = c;
            if ((flags & 1) != 0) {
                effectVuLoad10(&direction);
                effectVuLoad11(&spreadVector);
                spawnVuMultiply10();
            } else {
                effectVuLoad10(&direction);
                effectVuLoad11(&spreadVector);
                spawnVuMultiply10();
                effectVuLoad11(&parameters->position);
                spawnVuAdd10();
            }
            effectVuStore10(&particle->position);
            a = parameters->sizeVariation;
            b = effMiscRandFloat(NULL);
            state->sizeScale = (one - a) + a * b;
            if (angleMode != 2) {
                a = parameters->angleVariation;
                b = effMiscRandFloat(NULL);
                state->angleScale = (one - a) + a * b;
                if (angleMode == 1) {
                    b = effMiscRandFloat(NULL);
                    state->angleOffset = angleScale * b;
                    if ((effMiscRand(NULL) & 1) != 0) {
                        state->angleScale = state->angleScale * -1.0f;
                    }
                } else {
                    state->angleOffset = zero;
                }
            } else {
                state->angleOffset = zero;
                state->angleScale = one;
            }
            particle->age = 0;
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            if (preroll != 0) {
                f32 prerollElapsed;
                f32 travelled;
                f32 gravityDistance;
                f32 gravitySquaredDistance;
                sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                prerollElapsed = (f32)(u32)sample;
                travelled = state->speed * prerollElapsed;
                gravityDistance = gravity * prerollElapsed;
                gravitySquaredDistance = prerollElapsed * gravityDistance;
                sampleValue = travelled - half * gravitySquaredDistance;
                particle->position.lane[0] = particle->position.lane[0] + state->direction[0] * sampleValue;
                particle->position.lane[1] = particle->position.lane[1] + state->direction[1] * sampleValue;
                particle->position.lane[2] = particle->position.lane[2] + state->direction[2] * sampleValue;
                state->phase = state->phase + state->phaseStep * prerollElapsed;
                state->amplitude = state->amplitude + state->amplitudeStep * prerollElapsed;
                a = sinf(state->phase);
                c = state->amplitude * a;
                particle->position.lane[0] = particle->position.lane[0] + state->waveDirection[0] * c;
                particle->position.lane[1] = particle->position.lane[1] + state->waveDirection[1] * c;
                particle->position.lane[2] = particle->position.lane[2] + state->waveDirection[2] * c;
                state->phase = state->phase + state->phaseStep;
                state->amplitude = state->amplitude + state->amplitudeStep;
                state->previousSine = a;
                particle->age = (s32)prerollElapsed;
            }
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, (s32)(particle->age), (u_long128 *)(&previousPosition));
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            if (preroll != 0) {
                trailLength = emitter->parameters->trailCount * emitter->parameters->trailWidth;
                if (trailLength != 0) {
                    /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                    particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                    trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                    memcpy(trail, particle, sizeof(*particle));
                    trail->age = -1;
                }
                particle->age = particle->age + 1;
            }
            spawnBudget -= 1;
            }
        } else {
        {
            u_long128 *snapshot = &previousPosition;
            *snapshot = *(u_long128 *)&particle->position;
        }
        scaledValue = sinf(state->phase);
        sampleValue = state->amplitude * (scaledValue - state->previousSine);
        particle->position.lane[0] = particle->position.lane[0] + state->waveDirection[0] * sampleValue;
        particle->position.lane[1] = particle->position.lane[1] + state->waveDirection[1] * sampleValue;
        particle->position.lane[2] = particle->position.lane[2] + state->waveDirection[2] * sampleValue;
        sampleValue = state->speed - gravity * (f32)age;
        particle->position.lane[0] = particle->position.lane[0] + state->direction[0] * sampleValue;
        particle->position.lane[1] = particle->position.lane[1] + state->direction[1] * sampleValue;
        particle->position.lane[2] = particle->position.lane[2] + state->direction[2] * sampleValue;
        state->phase = state->phase + state->phaseStep;
        state->amplitude = state->amplitude + state->amplitudeStep;
        state->previousSine = scaledValue;
        mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, (s32)(age), (u_long128 *)(&previousPosition));
        particle->size = particle->size * state->sizeScale;
        particle->angle = particle->angle * state->angleScale;
        particle->angle = particle->angle + state->angleOffset;
        mdlEffectUpdateParticleTrail(emitter, particle);
        particle->age = age + 1;
        }
        index += 1;
        state += 1;
        particle += 1;
    }
}
#pragma pop
// FUN_0032B990
void EffWaveApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkCC = ((MdlEffectScaleParameters *)sourceParameters)->unkCC * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD4 = ((MdlEffectScaleParameters *)sourceParameters)->unkD4 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD8 = ((MdlEffectScaleParameters *)sourceParameters)->unkD8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE0 = ((MdlEffectScaleParameters *)sourceParameters)->unkE0 * scale;
}


/* Emit radial-motion particles and integrate speed, acceleration, gravity and keyed appearance;
 * scoped locals keep scalar operands live across RNG calls. Measured: retail code generation
 * depends on propagation off and on loop-invariant hoisting; the default settings produce
 * different output. */
// FUN_0032BA30
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
void EffMotionEmitterUpdate(u8 *emitterData)
{
    EffectVuVector direction;
    /* LQC2 reads the complete representation of this aligned XYZ vector.
     * The fourth word is the struct's unspecified tail padding, not a float
     * member. Preserve the hardware load and all four VU result lanes. */
    typedef struct MotionScale3 {
        f32 lane[3];
    } __attribute__((aligned(16))) MotionScale3;
    typedef char MotionScale3Size[(sizeof(MotionScale3) == 16) ? 1 : -1];
    MotionScale3 spreadVector;
    u_long128 previousPosition;
    u32 count;
    u32 flags;
    SpawnParticle *particle;
    MdlEffectMotionState *state;
    MdlEffectMotionParameters *parameters;
    MdlEffectMotionEmitter *const emitter = (MdlEffectMotionEmitter *)emitterData;
    s32 lifetime;
    s32 emissionDuration;
    u8 angleMode;
    f32 gravity;
    f32 acceleration;
    f32 half;
    f32 two;
    f32 one;
    f32 zero;
    f32 angleScale;
    f32 negativeOne;
    s32 spawnBudget;
    s32 preroll;
    u8 initialPreroll;
    u32 index;
    s32 sample;
    f32 scaledValue;
    f32 sampleValue;
    s32 age;
    s32 trailCount;
    s32 trailWidth;
    s32 trailLength;
    SpawnParticle *trail;
    s32 trailIndex;
    u32 particleIndex;
    f32 speedVariation;
    f32 spreadVariation;
    f32 sizeVariation;
    f32 angleVariation;
    f32 b;
    SpawnParticle *sampleParticle;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    acceleration = parameters->acceleration;
    direction.lane[3] = 0.0f;
    if ((emissionDuration != 0) && (emitter->ticks >= emissionDuration)) {
        preroll = 0;
        spawnBudget = 0;
    } else if ((emitter->ticks == 0) && (parameters->common.preroll != 0)) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            scaledValue = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scaledValue;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    half = 0.5f;
    two = 2.0f;
    one = 1.0f;
    zero = 0.0f;
    angleScale = gFullTurnRadians;
    negativeOne = -1.0f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
        if (emissionDuration != 0) {
            sample = -2;
        } else {
            sample = -1;
        }
        particle->age = sample;
        trailCount = emitter->parameters->common.trailCount;
        trailWidth = emitter->parameters->common.trailWidth;
        trailLength = trailCount * trailWidth;
        if (trailLength != 0) {
            /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
            particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
            trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
            trailIndex = 0;
            while (trailIndex < trailLength) {
                trail->age = -1;
                trail++;
                trailIndex += 1;
            }
        }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
            direction.lane[0] = (effMiscRandFloat(NULL) - half) * two;
            direction.lane[1] = (effMiscRandFloat(NULL) - half) * two;
            direction.lane[2] = (effMiscRandFloat(NULL) - half) * two;
            effectVuLoad10(&direction);
            spawnVuNormalize10();
            effectVuStore10(&direction);
            state->direction[0] = direction.lane[0];
            state->direction[1] = direction.lane[1];
            state->direction[2] = direction.lane[2];
            speedVariation = parameters->speedVariation;
            b = effMiscRandFloat(NULL);
            state->speed = fabsf(parameters->speed * ((one - speedVariation) + speedVariation * b));
            spreadVariation = parameters->spreadVariation;
            b = effMiscRandFloat(NULL);
            spreadVector.lane[0] = parameters->spread * ((one - spreadVariation) + spreadVariation * b);
            spreadVector.lane[1] = spreadVector.lane[0];
            spreadVector.lane[2] = spreadVector.lane[0];
            effectVuLoad10(&direction);
            if (parameters->speed < zero) {
                __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10", "memory");
            }
            if ((flags & 1) != 0) {
                __asm__ volatile("lqc2 $vf11, 0(%0)"
                    : : "r"(&spreadVector), "m"(*(const u8 (*)[sizeof(spreadVector)])&spreadVector)
                    : "$vf11");
                spawnVuMultiply10();
            } else {
                __asm__ volatile("lqc2 $vf11, 0(%0)"
                    : : "r"(&spreadVector), "m"(*(const u8 (*)[sizeof(spreadVector)])&spreadVector)
                    : "$vf11");
                spawnVuMultiply10();
                effectVuLoad11((const EffectVuVector *)parameters->common.position);
                spawnVuAdd10();
            }
            effectVuStore10(&particle->position);
            sizeVariation = parameters->common.sizeVariation;
            b = effMiscRandFloat(NULL);
            state->sizeScale = (one - sizeVariation) + sizeVariation * b;
            if (angleMode != 2) {
                angleVariation = parameters->common.angleVariation;
                b = effMiscRandFloat(NULL);
                state->angleScale = (one - angleVariation) + angleVariation * b;
                if (angleMode == 1) {
                    b = effMiscRandFloat(NULL);
                    state->angleOffset = angleScale * b;
                    if ((effMiscRand(NULL) & 1) != 0) {
                        state->angleScale = state->angleScale * negativeOne;
                    }
                } else {
                    state->angleOffset = zero;
                }
            } else {
                state->angleOffset = zero;
                state->angleScale = one;
            }
            sampleParticle->age = 0;
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            if (preroll != 0) {
                f32 prerollElapsed;
                f32 prerollDistance;
                f32 travelled;
                f32 accelerationDistance;
                f32 accelerationSquaredDistance;
                f32 gravityDistance;
                f32 gravitySquaredDistance;
                sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                prerollElapsed = (f32)(u32)sample;
                effectVuLoad11(&particle->position);
                travelled = state->speed * prerollElapsed;
                accelerationDistance = acceleration * prerollElapsed;
                accelerationSquaredDistance = prerollElapsed * accelerationDistance;
                prerollDistance = travelled + half * accelerationSquaredDistance;
                if (prerollDistance < zero) {
                    prerollDistance = zero;
                }
                direction.lane[0] = prerollDistance * state->direction[0];
                direction.lane[1] = prerollDistance * state->direction[1];
                direction.lane[2] = prerollDistance * state->direction[2];
                gravityDistance = gravity * prerollElapsed;
                gravitySquaredDistance = prerollElapsed * gravityDistance;
                direction.lane[1] = direction.lane[1] - half * gravitySquaredDistance;
                effectVuLoad10(&direction);
                spawnVuAdd10();
                effectVuStore10(&particle->position);
                particle->age = (s32)prerollElapsed;
            }
            mdlEffectSampleKeyState((u8 *)(particle), (u8 *)(parameters), (s32)(sampleParticle->age), (u_long128 *)(&previousPosition));
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            if (preroll != 0) {
                trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                if (trailLength != 0) {
                    /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                    particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                    trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                    memcpy(trail, particle, sizeof(*particle));
                    trail->age = -1;
                }
                particle->age = particle->age + 1;
            }
            spawnBudget -= 1;
            }
        } else {
        {
        f32 liveDistance;
        {
            u_long128 *snapshot = &previousPosition;
            *snapshot = *(u_long128 *)&particle->position;
        }
        effectVuLoad11(&particle->position);
        liveDistance = state->speed + acceleration * (f32)age;
        if (liveDistance < zero) {
            liveDistance = zero;
        }
        direction.lane[0] = liveDistance * state->direction[0];
        direction.lane[1] = liveDistance * state->direction[1];
        direction.lane[2] = liveDistance * state->direction[2];
        direction.lane[1] = direction.lane[1] - gravity * (f32)age;
        effectVuLoad10(&direction);
        spawnVuAdd10();
        effectVuStore10(&particle->position);
        mdlEffectSampleKeyState((u8 *)(particle), (u8 *)(parameters), (s32)(age), (u_long128 *)(&previousPosition));
        particle->size = particle->size * state->sizeScale;
        particle->angle = particle->angle * state->angleScale;
        particle->angle = particle->angle + state->angleOffset;
        mdlEffectUpdateParticleTrail(emitter, particle);
        particle->age = age + 1;
        }
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_0032C2B0
void EffMotionApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD0 = ((MdlEffectScaleParameters *)sourceParameters)->unkD0 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD8 = ((MdlEffectScaleParameters *)sourceParameters)->unkD8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkDC = ((MdlEffectScaleParameters *)sourceParameters)->unkDC * scale;
}

/* Update the helix emitters: each particle winds around its axis with a radius that grows linearly, rising at its own
 * speed and falling under gravity, the angular speed accelerating; spawn and preroll build the orientation through
 * the VU0 rotation matrix unless the emitter is world-space. Ported from the Persona 4 twin (found by name,
 * mdlEffectUpdateHelixEmitter at 0x0048CDF0).
 * measured: nd 1793 -> 54 with the origin and orientation copies through `$v0` (EFFECT_VU_COPY_QUAD_V0 into a pointer,
 * so the destination address is formed in `$v1`), 54 -> 0 with the declaration order below, which is retail's saved
 * register order: the four pointers take `$s4`..`$s1` in the order particle, state, parameters, emitter only when
 * `emitter` is declared after the temporaries. */
/* measured: opt_propagation off and loop-invariant hoisting on, as the sibling EffMotionEmitterUpdate. */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_0032C340
void mdlEffectUpdateHelixEmitter(u8 *emitterData)
{
    EffectVuVector direction;
    EffectVuVector radiusVector;
    EffectVuVector rotation;
    EffectVuVector orientation;
    EffectVuVector position;
    EffectVuVector origin;
    u_long128 previousPosition;
    s32 spawnBudget;
    s32 age;
    s32 preroll;
    u32 index;
    u8 angleMode;
    SpawnParticle *sampleParticle;
    SpawnParticle *particle;
    SpawnParticle *trail;
    MdlEffectHelixState *state;
    f32 a;
    f32 gravity;
    f32 angularAcceleration;
    f32 c;
    f32 one;
    f32 angleScale;
    f32 zero;
    f32 negativeOne;
    f32 half;
    MdlEffectHelixParameters *parameters;
    s32 trailLength;
    s32 trailCount;
    u32 particleIndex;
    s32 trailWidth;
    f32 scaledValue;
    f32 sampleValue;
    s32 emissionDuration;
    s32 sample;
    MdlEffectHelixEmitter *const emitter = (MdlEffectHelixEmitter *)emitterData;
    s32 lifetime;
    u32 flags;
    u32 count;
    u8 initialPreroll;
    f32 b;
    s32 trailIndex;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    angularAcceleration = parameters->angularAcceleration;
    direction.lane[3] = 0.0f;
    position.lane[3] = 0.0f;
    radiusVector.lane[3] = 0.0f;
    {
        EffectVuVector *capture = &origin;

        EFFECT_VU_COPY_QUAD_V0(*capture, *(const EffectVuVector *)parameters->common.position);
        capture = &orientation;
        EFFECT_VU_COPY_QUAD_V0(*capture, *(const EffectVuVector *)parameters->common.rotation);
    }
    if (emissionDuration != 0 && emitter->ticks >= emissionDuration) {
        preroll = 0;
        spawnBudget = 0;
    } else if (emitter->ticks == 0 && parameters->common.preroll != 0) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 scale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scale;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    one = 1.0f;
    angleScale = gFullTurnRadians;
    zero = 0.0f;
    negativeOne = -1.0f;
    half = 0.5f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
            if (emissionDuration != 0) {
                sample = -2;
            } else {
                sample = -1;
            }
            particle->age = sample;
            trailCount = emitter->parameters->common.trailCount;
            trailWidth = emitter->parameters->common.trailWidth;
            trailLength = trailCount * trailWidth;
            if (trailLength != 0) {
                /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                trailIndex = 0;
                while (trailIndex < trailLength) {
                    trail->age = -1;
                    trail++;
                    trailIndex += 1;
                }
            }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
                c = parameters->radiusVariation;
                b = effMiscRandFloat(NULL);
                c = parameters->radius * ((one - c) + c * b);
                a = parameters->endRadiusVariation;
                b = effMiscRandFloat(NULL);
                scaledValue = parameters->endRadius * ((one - a) + a * b);
                state->radius = c;
                state->radiusStep = (scaledValue - c) / (f32)lifetime;
                b = effMiscRandFloat(NULL);
                state->phase = angleScale * b;
                a = parameters->angularSpeedVariation;
                b = effMiscRandFloat(NULL);
                state->angularSpeed = parameters->angularSpeed * ((one - a) + a * b);
                a = parameters->speedVariation;
                b = effMiscRandFloat(NULL);
                state->speed = parameters->speed * ((one - a) + a * b);
                direction.lane[0] = cosf(state->phase);
                direction.lane[1] = zero;
                direction.lane[2] = sinf(state->phase);
                b = effMiscRandFloat(NULL);
                state->height = parameters->heightRange * b;
                radiusVector.lane[0] = c;
                radiusVector.lane[1] = c;
                radiusVector.lane[2] = c;
                effectVuLoad10(&direction);
                effectVuLoad11(&radiusVector);
                spawnVuMultiply10();
                EFFECT_VU_SET_Y10_WORD_V0(state->height);
                if ((flags & 1) == 0) {
                    effectVuStore10(&position);
                    state->origin[0] = origin.lane[0];
                    state->origin[1] = origin.lane[1];
                    state->origin[2] = origin.lane[2];
                    state->orientation[0] = orientation.lane[0];
                    state->orientation[1] = orientation.lane[1];
                    state->orientation[2] = orientation.lane[2];
                    state->orientation[3] = orientation.lane[3];
                    effectVuLoad10(&orientation);
                    FUN_00357e30();
                    effectVuLoad10(&position);
                    spawnVuTransform10();
                    effectVuLoad11(&origin);
                    spawnVuAdd10();
                }
                effectVuStore10(&particle->position);
                c = parameters->common.sizeVariation;
                b = effMiscRandFloat(NULL);
                state->sizeScale = (one - c) + c * b;
                if (angleMode != 2) {
                    c = parameters->common.angleVariation;
                    b = effMiscRandFloat(NULL);
                    state->angleScale = (one - c) + c * b;
                    if (angleMode == 1) {
                        b = effMiscRandFloat(NULL);
                        state->angleOffset = angleScale * b;
                        if ((effMiscRand(NULL) & 1) != 0) {
                            state->angleScale = state->angleScale * negativeOne;
                        }
                    } else {
                        state->angleOffset = zero;
                    }
                } else {
                    state->angleOffset = zero;
                    state->angleScale = one;
                }
                sampleParticle->age = 0;
                {
                    u_long128 *snapshot = &previousPosition;
                    *snapshot = *(u_long128 *)&particle->position;
                }
                if (preroll != 0) {
                    sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                    c = (f32)(u32)sample;
                    state->height = state->height + state->speed * c;
                    state->height = state->height - half * (c * (gravity * c));
                    state->radius = state->radius + state->radiusStep * c;
                    position.lane[0] = state->radius * cosf(state->phase);
                    position.lane[1] = state->height;
                    position.lane[2] = state->radius * sinf(state->phase);
                    if ((flags & 1) == 0) {
                        effectVuLoad10(&orientation);
                        FUN_00357e30();
                        effectVuLoad10(&position);
                        spawnVuTransform10();
                        effectVuLoad11(&origin);
                        spawnVuAdd10();
                    } else {
                        effectVuLoad10(&position);
                    }
                    effectVuStore10(&particle->position);
                    particle->age = (s32)c;
                }
                mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, sampleParticle->age, &previousPosition);
                particle->size = particle->size * state->sizeScale;
                particle->angle = particle->angle * state->angleScale;
                particle->angle = particle->angle + state->angleOffset;
                if (preroll != 0) {
                    trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                    if (trailLength != 0) {
                        /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                        particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                        trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                        memcpy(trail, particle, 32);
                        trail->age = -1;
                    }
                    particle->age = particle->age + 1;
                }
                spawnBudget -= 1;
            }
        } else {
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            scaledValue = (f32)age;
            c = scaledValue * (state->angularSpeed + half * (angularAcceleration * scaledValue));
            c = c + state->phase;
            state->height = state->height + state->speed;
            state->height = state->height - gravity * scaledValue;
            state->radius = state->radius + state->radiusStep;
            position.lane[0] = state->radius * cosf(c);
            position.lane[1] = state->height;
            position.lane[2] = state->radius * sinf(c);
            if ((flags & 1) == 0) {
                rotation.lane[0] = state->orientation[0];
                rotation.lane[1] = state->orientation[1];
                rotation.lane[2] = state->orientation[2];
                rotation.lane[3] = state->orientation[3];
                effectVuLoad10(&rotation);
                FUN_00357e30();
                effectVuLoad10(&position);
                spawnVuTransform10();
                effectVuStore10(&position);
                position.lane[0] = position.lane[0] + state->origin[0];
                position.lane[1] = position.lane[1] + state->origin[1];
                position.lane[2] = position.lane[2] + state->origin[2];
            }
            particle->position.lane[0] = position.lane[0];
            particle->position.lane[1] = position.lane[1];
            particle->position.lane[2] = position.lane[2];
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, age, &previousPosition);
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            mdlEffectUpdateParticleTrail(emitterData, particle);
            particle->age = age + 1;
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop



#pragma opt_loop_invariants off
// FUN_0032CD70
void EffEmitterKind3ApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkCC = ((MdlEffectScaleParameters *)sourceParameters)->unkCC * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD4 = ((MdlEffectScaleParameters *)sourceParameters)->unkD4 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE4 = ((MdlEffectScaleParameters *)sourceParameters)->unkE4 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkF0 = ((MdlEffectScaleParameters *)sourceParameters)->unkF0 * scale;
}

/* Update the orbit emitters: each particle circles the emitter on a tilted ring whose radius moves linearly to its end
 * value, the angular speed accelerating and gravity pulling the height down; the ring tilt goes through the VU0
 * rotation matrix and the position is offset by the emitter origin unless the emitter is world-space. Ported from the
 * Persona 4 twin (mdlEffectUpdateOrbitEmitter at 0x0048D8C0, found by name).
 * measured: the declaration order of the locals is retail's saved-register order (nd 142 with the P4 order). */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_0032CE10
void mdlEffectUpdateOrbitEmitter(u8 *emitterData)
{
    EffectVuVector orbitPosition;
    EffectVuVector unusedVector;
    EffectVuVector position;
    EffectVuVector origin;
    u_long128 previousPosition;
    s32 sample;
    s32 trailWidth;
    u8 angleMode;
    s32 spawnBudget;
    s32 preroll;
    s32 trailCount;
    s32 emissionDuration;
    u32 flags;
    s32 lifetime;
    f32 gravity;
    f32 angularAcceleration;
    f32 one;
    f32 orbitScale;
    f32 zero;
    f32 half;
    f32 two;
    f32 tiltScale;
    f32 angleScale;
    f32 negativeOne;
    s32 age;
    SpawnParticle *particle;
    u32 index;
    MdlEffectOrbitEmitter *const emitter = (MdlEffectOrbitEmitter *)emitterData;
    SpawnParticle *sampleParticle;
    f32 scaledValue;
    f32 sampleValue;
    MdlEffectOrbitState *state;
    u8 initialPreroll;
    SpawnParticle *trail;
    u32 particleIndex;
    s32 trailIndex;
    s32 trailLength;
    MdlEffectOrbitParameters *parameters;
    f32 a;
    f32 b;
    f32 c;
    u32 count;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    angularAcceleration = parameters->angularAcceleration;
    orbitPosition.lane[3] = 0.0f;
    position.lane[3] = 0.0f;
    unusedVector.lane[3] = 0.0f;
    {
        EffectVuVector *capture = &origin;

        EFFECT_VU_COPY_QUAD_V0(*capture, *(const EffectVuVector *)parameters->common.position);
    }
    if (emissionDuration != 0 && emitter->ticks >= emissionDuration) {
        preroll = 0;
        spawnBudget = 0;
    } else if (emitter->ticks == 0 && parameters->common.preroll != 0) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 scale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scale;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    one = 1.0f;
    orbitScale = gHalfPi;
    zero = 0.0f;
    half = 0.5f;
    two = 2.0f;
    tiltScale = 3.1415927f;
    angleScale = gFullTurnRadians;
    negativeOne = -1.0f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
            if (emissionDuration != 0) {
                sample = -2;
            } else {
                sample = -1;
            }
            particle->age = sample;
            trailCount = emitter->parameters->common.trailCount;
            trailWidth = emitter->parameters->common.trailWidth;
            trailLength = trailCount * trailWidth;
            if (trailLength != 0) {
                /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                trailIndex = 0;
                while (trailIndex < trailLength) {
                    trail->age = -1;
                    trail++;
                    trailIndex += 1;
                }
            }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
                c = parameters->radiusVariation;
                b = effMiscRandFloat(NULL);
                c = parameters->radius * ((one - c) + c * b);
                a = parameters->endRadiusVariation;
                b = effMiscRandFloat(NULL);
                scaledValue = parameters->endRadius * ((one - a) + a * b);
                state->radius = c;
                state->radiusStep = (scaledValue - c) / (f32)lifetime;
                a = parameters->angularSpeedVariation;
                b = effMiscRandFloat(NULL);
                state->angularSpeed = parameters->angularSpeed * ((one - a) + a * b);
                b = effMiscRandFloat(NULL);
                state->phase = orbitScale * b;
                state->height = zero;
                b = effMiscRandFloat(NULL);
                state->tiltX = tiltScale * (two * (b - half));
                b = effMiscRandFloat(NULL);
                state->tiltY = tiltScale * (two * (b - half));
                effMiscRotateXVU(state->tiltX);
                effMiscRotateYVU(state->tiltY);
                effMiscCombineRotationVU();
                orbitPosition.lane[0] = c * cosf(state->phase);
                orbitPosition.lane[1] = zero;
                orbitPosition.lane[2] = c * sinf(state->phase);
                effectVuLoad10(&orbitPosition);
                spawnVuTransform10();
                if ((flags & 1) == 0) {
                    state->origin[0] = origin.lane[0];
                    state->origin[1] = origin.lane[1];
                    state->origin[2] = origin.lane[2];
                    effectVuLoad11(&origin);
                    spawnVuAdd10();
                }
                effectVuStore10(&particle->position);
                c = parameters->common.sizeVariation;
                b = effMiscRandFloat(NULL);
                state->sizeScale = (one - c) + c * b;
                if (angleMode != 2) {
                    c = parameters->common.angleVariation;
                    b = effMiscRandFloat(NULL);
                    state->angleScale = (one - c) + c * b;
                    if (angleMode == 1) {
                        b = effMiscRandFloat(NULL);
                        state->angleOffset = angleScale * b;
                        if ((effMiscRand(NULL) & 1) != 0) {
                            state->angleScale = state->angleScale * negativeOne;
                        }
                    } else {
                        state->angleOffset = zero;
                    }
                } else {
                    state->angleOffset = zero;
                    state->angleScale = one;
                }
                sampleParticle->age = 0;
                {
                    u_long128 *snapshot = &previousPosition;
                    *snapshot = *(u_long128 *)&particle->position;
                }
                if (preroll != 0) {
                    sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                    scaledValue = (f32)(u32)sample;
                    state->height = state->height - half * (scaledValue * (gravity * scaledValue));
                    c = state->radius + state->radiusStep * scaledValue;
                    state->radius = c;
                    orbitPosition.lane[0] = c * cosf(state->phase);
                    orbitPosition.lane[1] = zero;
                    orbitPosition.lane[2] = c * sinf(state->phase);
                    effectVuLoad10(&orbitPosition);
                    spawnVuTransform10();
                    if ((flags & 1) == 0) {
                        __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
                        effectVuLoad10(&origin);
                        spawnVuAdd10();
                    }
                    effectVuStore10(&particle->position);
                    particle->position.lane[1] = particle->position.lane[1] + state->height;
                    particle->age = (s32)scaledValue;
                }
                mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, sampleParticle->age, &previousPosition);
                particle->size = particle->size * state->sizeScale;
                particle->angle = particle->angle * state->angleScale;
                particle->angle = particle->angle + state->angleOffset;
                if (preroll != 0) {
                    trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                    if (trailLength != 0) {
                        /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                        particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                        trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                        memcpy(trail, particle, 32);
                        trail->age = -1;
                    }
                    particle->age = particle->age + 1;
                }
                spawnBudget -= 1;
            }
        } else {
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            scaledValue = (f32)age;
            sampleValue = scaledValue * (state->angularSpeed + half * (angularAcceleration * scaledValue));
            sampleValue = sampleValue + state->phase;
            state->height = state->height - gravity * scaledValue;
            state->radius = state->radius + state->radiusStep;
            effMiscRotateXVU(state->tiltX);
            effMiscRotateYVU(state->tiltY);
            effMiscCombineRotationVU();
            c = state->radius;
            orbitPosition.lane[0] = c * cosf(sampleValue);
            orbitPosition.lane[1] = zero;
            orbitPosition.lane[2] = c * sinf(sampleValue);
            effectVuLoad10(&orbitPosition);
            spawnVuTransform10();
            effectVuStore10(&position);
            if ((flags & 1) == 0) {
                position.lane[0] = position.lane[0] + state->origin[0];
                position.lane[1] = position.lane[1] + state->origin[1];
                position.lane[2] = position.lane[2] + state->origin[2];
            }
            particle->position.lane[0] = position.lane[0];
            particle->position.lane[1] = position.lane[1] + state->height;
            particle->position.lane[2] = position.lane[2];
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, age, &previousPosition);
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            mdlEffectUpdateParticleTrail(emitterData, particle);
            particle->age = age + 1;
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_0032D7C0
void EffEmitterKind4ApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD0 = ((MdlEffectScaleParameters *)sourceParameters)->unkD0 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE4 = ((MdlEffectScaleParameters *)sourceParameters)->unkE4 * scale;
}

/* Emit randomized cone directions and integrate speed, acceleration and gravity. Measured:
 * retail code generation needs copy propagation turned off and loop-invariant hoisting on. */
// FUN_0032D840
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
void EffConeEmitterUpdate(u8 *emitterData)
{
    EffectVuVector direction;
    typedef struct MotionScale3 {
        f32 lane[3];
    } __attribute__((aligned(16))) MotionScale3;
    typedef char MotionScale3Size[(sizeof(MotionScale3) == 16) ? 1 : -1];
    MotionScale3 spreadVector;
    u_long128 previousPosition;
    u32 count;
    u32 flags;
    SpawnParticle *particle;
    /* angleScale is accessed as an array to keep retail's addressing. */
    MdlEffectMotionState *state;
    MdlEffectConeParameters *parameters;
    MdlEffectConeEmitter *const emitter = (MdlEffectConeEmitter *)emitterData;
    s32 lifetime;
    s32 emissionDuration;
    u8 angleMode;
    f32 gravity;
    f32 acceleration;
    f32 variation;
    f32 one;
    f32 half;
    f32 two;
    f32 zero;
    f32 angleScale;
    f32 negativeOne;
    s32 spawnBudget;
    s32 preroll;
    u8 initialPreroll;
    u32 index;
    s32 sample;
    f32 scaledValue;
    f32 sampleValue;
    s32 age;
    s32 trailCount;
    s32 trailWidth;
    s32 trailLength;
    SpawnParticle *trail;
    s32 trailIndex;
    u32 particleIndex;
    f32 b;
    SpawnParticle *sampleParticle;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    acceleration = parameters->acceleration;
    direction.lane[3] = 0.0f;
    effectVuLoad10((const EffectVuVector *)parameters->common.rotation);
    effMiscBuildRotationVU();
    if ((emissionDuration != 0) && (emitter->ticks >= emissionDuration)) {
        preroll = 0;
        spawnBudget = 0;
    } else if ((emitter->ticks == 0) && (parameters->common.preroll != 0)) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            scaledValue = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scaledValue;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    one = 1.0f;
    half = 0.5f;
    two = 2.0f;
    zero = 0.0f;
    angleScale = gFullTurnRadians;
    negativeOne = -1.0f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
        if (emissionDuration != 0) {
            sample = -2;
        } else {
            sample = -1;
        }
        particle->age = sample;
        trailCount = emitter->parameters->common.trailCount;
        trailWidth = emitter->parameters->common.trailWidth;
        trailLength = trailCount * trailWidth;
        if (trailLength != 0) {
            /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
            particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
            trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
            trailIndex = 0;
            while (trailIndex < trailLength) {
                trail->age = -1;
                trail++;
                trailIndex += 1;
            }
        }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
            variation = parameters->coneVariation;
            b = effMiscRandFloat(NULL);
            variation = parameters->cone * ((one - variation) + variation * b);
            direction.lane[0] = variation * ((effMiscRandFloat(NULL) - half) * two);
            direction.lane[1] = one - variation;
            direction.lane[2] = variation * ((effMiscRandFloat(NULL) - half) * two);
            effectVuLoad10(&direction);
            spawnVuNormalize10();
            if ((flags & 1) == 0) {
                spawnVuTransform10();
            }
            effectVuStore10(&direction);
            state->direction[0] = direction.lane[0];
            state->direction[1] = direction.lane[1];
            state->direction[2] = direction.lane[2];
            variation = parameters->speedVariation;
            b = effMiscRandFloat(NULL);
            state->speed = fabsf(parameters->speed * ((one - variation) + variation * b));
            variation = parameters->spreadVariation;
            b = effMiscRandFloat(NULL);
            spreadVector.lane[0] = parameters->spread * ((one - variation) + variation * b);
            spreadVector.lane[1] = spreadVector.lane[0];
            spreadVector.lane[2] = spreadVector.lane[0];
            effectVuLoad10(&direction);
            if (parameters->speed < zero) {
                __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10", "memory");
            }
            if ((flags & 1) != 0) {
                __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&spreadVector), "m"(*(const u8 (*)[sizeof(spreadVector)])&spreadVector) : "$vf11");
                spawnVuMultiply10();
            } else {
                __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&spreadVector), "m"(*(const u8 (*)[sizeof(spreadVector)])&spreadVector) : "$vf11");
                spawnVuMultiply10();
                effectVuLoad11((const EffectVuVector *)parameters->common.position);
                spawnVuAdd10();
            }
            effectVuStore10(&particle->position);
            variation = parameters->common.sizeVariation;
            b = effMiscRandFloat(NULL);
            state->sizeScale = (one - variation) + variation * b;
            if (angleMode != 2) {
                variation = parameters->common.angleVariation;
                b = effMiscRandFloat(NULL);
                state->angleScale = (one - variation) + variation * b;
                if (angleMode == 1) {
                    b = effMiscRandFloat(NULL);
                    state->angleOffset = angleScale * b;
                    if ((effMiscRand(NULL) & 1) != 0) {
                        state->angleScale = state->angleScale * negativeOne;
                    }
                } else {
                    state->angleOffset = zero;
                }
            } else {
                state->angleOffset = zero;
                state->angleScale = one;
            }
            sampleParticle->age = 0;
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            if (preroll != 0) {
                f32 prerollElapsed;
                f32 prerollDistance;
                f32 travelled;
                f32 accelerationDistance;
                f32 accelerationSquaredDistance;
                f32 gravityDistance;
                f32 gravitySquaredDistance;
                sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                prerollElapsed = (f32)(u32)sample;
                effectVuLoad11(&particle->position);
                travelled = state->speed * prerollElapsed;
                accelerationDistance = acceleration * prerollElapsed;
                accelerationSquaredDistance = prerollElapsed * accelerationDistance;
                prerollDistance = travelled + half * accelerationSquaredDistance;
                if (prerollDistance < zero) {
                    prerollDistance = zero;
                }
                direction.lane[0] = prerollDistance * state->direction[0];
                direction.lane[1] = prerollDistance * state->direction[1];
                direction.lane[2] = prerollDistance * state->direction[2];
                gravityDistance = gravity * prerollElapsed;
                gravitySquaredDistance = prerollElapsed * gravityDistance;
                direction.lane[1] = direction.lane[1] - half * gravitySquaredDistance;
                effectVuLoad10(&direction);
                spawnVuAdd10();
                effectVuStore10(&particle->position);
                particle->age = (s32)prerollElapsed;
            }
            mdlEffectSampleKeyState((u8 *)(particle), (u8 *)(parameters), (s32)(sampleParticle->age), (u_long128 *)(&previousPosition));
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            if (preroll != 0) {
                trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                if (trailLength != 0) {
                    /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                    particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                    trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                    memcpy(trail, particle, sizeof(*particle));
                    trail->age = -1;
                }
                particle->age = particle->age + 1;
            }
            spawnBudget -= 1;
            }
        } else {
        {
        f32 liveDistance;
        {
            u_long128 *snapshot = &previousPosition;
            *snapshot = *(u_long128 *)&particle->position;
        }
        effectVuLoad11(&particle->position);
        liveDistance = state->speed + acceleration * (f32)age;
        if (liveDistance < zero) {
            liveDistance = zero;
        }
        direction.lane[0] = liveDistance * state->direction[0];
        direction.lane[1] = liveDistance * state->direction[1];
        direction.lane[2] = liveDistance * state->direction[2];
        direction.lane[1] = direction.lane[1] - gravity * (f32)age;
        effectVuLoad10(&direction);
        spawnVuAdd10();
        effectVuStore10(&particle->position);
        mdlEffectSampleKeyState((u8 *)(particle), (u8 *)(parameters), (s32)(age), (u_long128 *)(&previousPosition));
        particle->size = particle->size * state->sizeScale;
        particle->angle = particle->angle * state->angleScale;
        particle->angle = particle->angle + state->angleOffset;
        mdlEffectUpdateParticleTrail(emitter, particle);
        particle->age = age + 1;
        }
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_0032E110
void EffConeApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD8 = ((MdlEffectScaleParameters *)sourceParameters)->unkD8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE0 = ((MdlEffectScaleParameters *)sourceParameters)->unkE0 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE4 = ((MdlEffectScaleParameters *)sourceParameters)->unkE4 * scale;
}

/* Angular cone emitter; the symmetric random phase is computed before the signed angle-span
 * conversion, keeping retail's multiply order. Measured: retail code generation needs copy
 * propagation disabled and loop-invariant hoisting on. */
// FUN_0032E1A0
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
void EffConeAngleEmitterUpdate(u8 *emitterData)
{
    EffectVuVector direction;
    typedef struct MotionScale3 {
        f32 lane[3];
    } __attribute__((aligned(16))) MotionScale3;
    typedef char MotionScale3Size[(sizeof(MotionScale3) == 16) ? 1 : -1];
    MotionScale3 spreadVector;
    u_long128 previousPosition;
    u32 count;
    u32 flags;
    SpawnParticle *particle;
    MdlEffectMotionState *state;
    MdlEffectConeParameters *parameters;
    MdlEffectConeEmitter *const emitter = (MdlEffectConeEmitter *)emitterData;
    s32 lifetime;
    s32 emissionDuration;
    u8 angleMode;
    f32 variation;
    f32 transient;
    f32 gravity;
    f32 acceleration;
    f32 half;
    f32 two;
    f32 angleScale;
    f32 angleOffset;
    f32 one;
    f32 zero;
    f32 randomAngleScale;
    f32 negativeOne;
    s32 spawnBudget;
    s32 preroll;
    u8 initialPreroll;
    u32 index;
    s32 sample;
    f32 scaledValue;
    f32 sampleValue;
    s32 age;
    s32 trailCount;
    s32 trailWidth;
    s32 trailLength;
    SpawnParticle *trail;
    s32 trailIndex;
    u32 particleIndex;
    f32 b;
    SpawnParticle *sampleParticle;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    acceleration = parameters->acceleration;
    direction.lane[3] = 0.0f;
    effectVuLoad10((const EffectVuVector *)parameters->common.rotation);
    effMiscBuildRotationVU();
    if ((emissionDuration != 0) && (emitter->ticks >= emissionDuration)) {
        preroll = 0;
        spawnBudget = 0;
    } else if ((emitter->ticks == 0) && (parameters->common.preroll != 0)) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            scaledValue = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scaledValue;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    half = 0.5f;
    two = 2.0f;
    angleScale = gEffectDegToRad;
    angleOffset = gHalfPi;
    one = 1.0f;
    zero = 0.0f;
    randomAngleScale = gFullTurnRadians;
    negativeOne = -1.0f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
        if (emissionDuration != 0) {
            sample = -2;
        } else {
            sample = -1;
        }
        particle->age = sample;
        trailCount = emitter->parameters->common.trailCount;
        trailWidth = emitter->parameters->common.trailWidth;
        trailLength = trailCount * trailWidth;
        if (trailLength != 0) {
            /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
            particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
            trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
            trailIndex = 0;
            while (trailIndex < trailLength) {
                trail->age = -1;
                trail++;
                trailIndex += 1;
            }
        }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
            b = effMiscRandFloat(NULL);
            scaledValue = two * (b - half);
            transient = angleScale * (half * ((f32)parameters->angleSpan * scaledValue)) - angleOffset;
            variation = parameters->coneVariation;
            b = effMiscRandFloat(NULL);
            variation = parameters->cone * ((one - variation) + variation * b);
            direction.lane[0] = variation * cosf(transient);
            direction.lane[1] = -(one - variation);
            direction.lane[2] = variation * sinf(transient);
            effectVuLoad10(&direction);
            spawnVuNormalize10();
            if ((flags & 1) == 0) {
                spawnVuTransform10();
            }
            effectVuStore10(&direction);
            state->direction[0] = direction.lane[0];
            state->direction[1] = direction.lane[1];
            state->direction[2] = direction.lane[2];
            transient = parameters->speedVariation;
            b = effMiscRandFloat(NULL);
            state->speed = fabsf(parameters->speed * ((one - transient) + transient * b));
            transient = parameters->spreadVariation;
            b = effMiscRandFloat(NULL);
            spreadVector.lane[0] = parameters->spread * ((one - transient) + transient * b);
            spreadVector.lane[1] = spreadVector.lane[0];
            spreadVector.lane[2] = spreadVector.lane[0];
            effectVuLoad10(&direction);
            if (parameters->speed < zero) {
                __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10", "memory");
            }
            if ((flags & 1) != 0) {
                __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&spreadVector), "m"(*(const u8 (*)[sizeof(spreadVector)])&spreadVector) : "$vf11");
                spawnVuMultiply10();
            } else {
                __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&spreadVector), "m"(*(const u8 (*)[sizeof(spreadVector)])&spreadVector) : "$vf11");
                spawnVuMultiply10();
                effectVuLoad11((const EffectVuVector *)parameters->common.position);
                spawnVuAdd10();
            }
            effectVuStore10(&particle->position);
            transient = parameters->common.sizeVariation;
            b = effMiscRandFloat(NULL);
            state->sizeScale = (one - transient) + transient * b;
            if (angleMode != 2) {
                transient = parameters->common.angleVariation;
                b = effMiscRandFloat(NULL);
                state->angleScale = (one - transient) + transient * b;
                if (angleMode == 1) {
                    b = effMiscRandFloat(NULL);
                    state->angleOffset = randomAngleScale * b;
                    if ((effMiscRand(NULL) & 1) != 0) {
                        state->angleScale = state->angleScale * negativeOne;
                    }
                } else {
                    state->angleOffset = zero;
                }
            } else {
                state->angleOffset = zero;
                state->angleScale = one;
            }
            sampleParticle->age = 0;
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            if (preroll != 0) {
                f32 prerollElapsed;
                f32 prerollDistance;
                f32 travelled;
                f32 accelerationDistance;
                f32 accelerationSquaredDistance;
                f32 gravityDistance;
                f32 gravitySquaredDistance;
                sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                prerollElapsed = (f32)(u32)sample;
                effectVuLoad11(&particle->position);
                travelled = state->speed * prerollElapsed;
                accelerationDistance = acceleration * prerollElapsed;
                accelerationSquaredDistance = prerollElapsed * accelerationDistance;
                prerollDistance = travelled + half * accelerationSquaredDistance;
                if (prerollDistance < zero) {
                    prerollDistance = zero;
                }
                direction.lane[0] = prerollDistance * state->direction[0];
                direction.lane[1] = prerollDistance * state->direction[1];
                direction.lane[2] = prerollDistance * state->direction[2];
                gravityDistance = gravity * prerollElapsed;
                gravitySquaredDistance = prerollElapsed * gravityDistance;
                direction.lane[1] = direction.lane[1] - half * gravitySquaredDistance;
                effectVuLoad10(&direction);
                spawnVuAdd10();
                effectVuStore10(&particle->position);
                particle->age = (s32)prerollElapsed;
            }
            mdlEffectSampleKeyState((u8 *)(particle), (u8 *)(parameters), (s32)(sampleParticle->age), (u_long128 *)(&previousPosition));
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            if (preroll != 0) {
                trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                if (trailLength != 0) {
                    /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                    particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                    trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                    memcpy(trail, particle, sizeof(*particle));
                    trail->age = -1;
                }
                particle->age = particle->age + 1;
            }
            spawnBudget -= 1;
            }
        } else {
        {
        f32 liveDistance;
        {
            u_long128 *snapshot = &previousPosition;
            *snapshot = *(u_long128 *)&particle->position;
        }
        effectVuLoad11(&particle->position);
        liveDistance = state->speed + acceleration * (f32)age;
        if (liveDistance < zero) {
            liveDistance = zero;
        }
        direction.lane[0] = liveDistance * state->direction[0];
        direction.lane[1] = liveDistance * state->direction[1];
        direction.lane[2] = liveDistance * state->direction[2];
        direction.lane[1] = direction.lane[1] - gravity * (f32)age;
        effectVuLoad10(&direction);
        spawnVuAdd10();
        effectVuStore10(&particle->position);
        mdlEffectSampleKeyState((u8 *)(particle), (u8 *)(parameters), (s32)(age), (u_long128 *)(&previousPosition));
        particle->size = particle->size * state->sizeScale;
        particle->angle = particle->angle * state->angleScale;
        particle->angle = particle->angle + state->angleOffset;
        mdlEffectUpdateParticleTrail(emitter, particle);
        particle->age = age + 1;
        }
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_0032EAB0
void FUN_0032eab0(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD8 = ((MdlEffectScaleParameters *)sourceParameters)->unkD8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE0 = ((MdlEffectScaleParameters *)sourceParameters)->unkE0 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE4 = ((MdlEffectScaleParameters *)sourceParameters)->unkE4 * scale;
}

/* Update the Bezier emitters: each particle follows a cubic curve from the start point through two control points
 * (the blend points of the start-to-end offset, displaced along a perpendicular that is turned about the curve
 * axis) to the end point offset on a ring; the progress along the curve comes from the travel speed and
 * acceleration, and the spin about the curve axis from the rotation speed. Ported from the Persona 4 twin
 * (EffBezierEmitterUpdate at 0x0048F5F0, found by name).
 * measured: the declaration order of the locals is retail's saved-register order: with `emitter` declared early the
 * saved registers of `emitter` and `particle` are swapped (nd 52), as in mdlEffectUpdateHelixEmitter. */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_0032EB40
void EffBezierEmitterUpdate(u8 *emitterData)
{
    EffectVuVector endPosition;
    EffectVuVector axis;
    u_long128 previousPosition;
    EffectVuVector startPosition;
    EffectVuVector controlVector;
    EffectVuVector perpendicular;
    EffectVuVector direction;
    EffectVuVector secondBlend;
    EffectVuVector firstBlend;
    EffectVuVector prerollWeights;
    EffectVuVector prerollPosition;
    EffectVuVector weights;
    EffectVuVector position;
    f32 scaledValue;
    f32 travelAcceleration;
    f32 rotationAcceleration;
    f32 angle;
    f32 half, two, orbitScale, hundred, degreeScale, one, zero, spinScale, negativeOne, thousand, three;
    f32 progress;
    f32 inverseProgress;
    f32 inverseSquared;
    f32 inverseCubed;
    f32 progressInverseSquared;
    f32 firstWeight;
    f32 progressSquared;
    f32 inverseProgressSquared;
    f32 secondWeight;
    f32 progressCubed;
    f32 firstControlX;
    f32 firstControlY;
    f32 firstControlZ;
    f32 secondControlX;
    f32 secondControlY;
    f32 secondControlZ;
    f32 originX;
    f32 originY;
    f32 originZ;
    f32 elapsed;
    f32 travelDistance;
    f32 spinDistance;
    s32 preroll;
    SpawnParticle *trail;
    MdlEffectBezierEmitter *const emitter = (MdlEffectBezierEmitter *)emitterData;
    s32 spawnBudget;
    s32 trailLength;
    u32 count;
    u32 index;
    s32 age;
    s32 lifetime;
    u8 angleMode;
    s32 sample;
    s32 trailWidth;
    SpawnParticle *particle;
    f32 sampleValue;
    f32 rotationDistance;
    s32 trailIndex;
    s32 trailCount;
    s32 emissionDuration;
    u8 initialPreroll;
    SpawnParticle *sampleParticle;
    MdlEffectBezierState *state;
    u32 particleIndex;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    MdlEffectBezierParameters *parameters;

    count = emitter->primaryCount;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    rotationAcceleration = parameters->rotationAcceleration;
    travelAcceleration = parameters->travelAcceleration;
    startPosition.lane[0] = parameters->start[0];
    startPosition.lane[1] = parameters->start[1];
    startPosition.lane[2] = parameters->start[2];
    effectVuLoad10((const EffectVuVector *)parameters->common.rotation);
    FUN_00357e30();
    if (emissionDuration != 0 && emitter->ticks >= emissionDuration) {
        preroll = 0;
        spawnBudget = 0;
    } else if (emitter->ticks == 0 && parameters->common.preroll != 0) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 scale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scale;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    half = 0.5f;
    two = 2.0f;
    orbitScale = 3.1415927f;
    hundred = 100.0f;
    degreeScale = gEffectDegToRad;
    one = 1.0f;
    zero = 0.0f;
    spinScale = gFullTurnRadians;
    negativeOne = -1.0f;
    thousand = 1000.0f;
    three = 3.0f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
            if (emissionDuration != 0) {
                sample = -2;
            } else {
                sample = -1;
            }
            particle->age = sample;
            trailCount = emitter->parameters->common.trailCount;
            trailWidth = emitter->parameters->common.trailWidth;
            trailLength = trailCount * trailWidth;
            if (trailLength != 0) {
                /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                trailIndex = 0;
                while (trailIndex < trailLength) {
                    trail->age = -1;
                    trail++;
                    trailIndex += 1;
                }
            }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
                b = effMiscRandFloat(NULL);
                c = two * (b - half);
                angle = orbitScale * c;
                a = parameters->offsetRadius * cosf(angle);
                state->offset[0] = a;
                state->offset[1] = -parameters->offsetHeight;
                a = parameters->offsetRadius * sinf(angle);
                state->offset[2] = a;
                controlVector.lane[0] = parameters->end[0] + state->offset[0];
                controlVector.lane[1] = parameters->end[1] + state->offset[1];
                controlVector.lane[2] = parameters->end[2] + state->offset[2];
                effectVuLoad12(&startPosition);
                __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
                effectVuLoad11(&controlVector);
                effectVuBlend10With11((f32)parameters->firstBlend / hundred);
                effectVuStore10(&firstBlend);
                __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
                effectVuBlend10With11((f32)parameters->secondBlend / hundred);
                effectVuStore10(&secondBlend);
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vsub.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10");
                EFFECT_VU_LENGTH3_STORE_V0(state->length);
                spawnVuNormalize10();
                effectVuStore10(&axis);
                __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
                effectVuLoad11(&gEffectVuAxisY);
                __asm__ volatile(
                    "vopmula.xyz $ACC, $vf10, $vf11\n"
                    "vopmsub.xyz $vf10, $vf11, $vf10\n" : : : "$vf10");
                __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                __asm__ volatile(
                    "vopmula.xyz $ACC, $vf10, $vf11\n"
                    "vopmsub.xyz $vf10, $vf11, $vf10\n" : : : "$vf10");
                effectVuStore10(&perpendicular);
                {
                    f32 rotationDegrees;

                    b = effMiscRandFloat(NULL);
                    c = two * (b - half);
                    rotationDegrees = (f32)parameters->rotationSpan * c;
                    scaledValue = half * rotationDegrees;
                    effMiscAxisAngleVU(degreeScale * scaledValue, &axis);
                }
                {
                    angle = parameters->firstVariation;
                    b = effMiscRandFloat(NULL);
                    {
                        f32 firstDisplacementFactor = (one - angle) + angle * b;
                        f32 firstDisplacement = parameters->firstDisplacement * firstDisplacementFactor;

                        effectVuLoad10(&firstBlend);
                        effectVuLoad12(&perpendicular);
                        __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                        effectVuScale11(firstDisplacement);
                        __asm__ volatile(
                            "vmulax.xyzw $ACC, $vf28, $vf11x\n"
                            "vmadday.xyzw $ACC, $vf29, $vf11y\n"
                            "vmaddz.xyzw $vf11, $vf30, $vf11z\n"
                            "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10", "$vf11");
                        effectVuStore10(&direction);
                        state->control0[0] = direction.lane[0];
                        state->control0[1] = direction.lane[1];
                        state->control0[2] = direction.lane[2];
                    }
                }
                {
                    angle = parameters->secondVariation;
                    b = effMiscRandFloat(NULL);
                    {
                        f32 secondDisplacementFactor = (one - angle) + angle * b;
                        f32 secondDisplacement = parameters->secondDisplacement * secondDisplacementFactor;

                        effectVuLoad10(&secondBlend);
                        __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                        effectVuScale11(secondDisplacement);
                        __asm__ volatile(
                            "vmulax.xyzw $ACC, $vf28, $vf11x\n"
                            "vmadday.xyzw $ACC, $vf29, $vf11y\n"
                            "vmaddz.xyzw $vf11, $vf30, $vf11z\n"
                            "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10", "$vf11");
                        effectVuStore10(&direction);
                        state->control1[0] = direction.lane[0];
                        state->control1[1] = direction.lane[1];
                        state->control1[2] = direction.lane[2];
                    }
                }
                angle = parameters->travelVariation;
                b = effMiscRandFloat(NULL);
                state->travelSpeed = parameters->travelSpeed * ((one - angle) + angle * b);
                angle = parameters->rotationVariation;
                b = effMiscRandFloat(NULL);
                state->rotationSpeed = parameters->rotationSpeed * ((one - angle) + angle * b);
                state->progress = zero;
                {
                    const EffectVuVector *origin = &startPosition;

                    particle->position = *origin;
                }
                angle = parameters->common.sizeVariation;
                b = effMiscRandFloat(NULL);
                state->opacity = (one - angle) + angle * b;
                if (angleMode != 2) {
                    angle = parameters->common.angleVariation;
                    b = effMiscRandFloat(NULL);
                    state->scale = (one - angle) + angle * b;
                    if (angleMode == 1) {
                        b = effMiscRandFloat(NULL);
                        state->spin = spinScale * b;
                        if ((effMiscRand(NULL) & 1) != 0) {
                            state->scale = state->scale * negativeOne;
                        }
                    } else {
                        state->spin = zero;
                    }
                } else {
                    state->spin = zero;
                    state->scale = one;
                }
                sampleParticle->age = 0;
                {
                    u_long128 *snapshot = &previousPosition;
                    *snapshot = *(u_long128 *)&particle->position;
                }
                if (preroll != 0) {
                    sample = (u32)effMiscRand(NULL) % (u32)lifetime;
                    scaledValue = (f32)(u32)sample;
                    d = state->travelSpeed * scaledValue;
                    d = d + half * (scaledValue * (travelAcceleration * scaledValue));
                    if (d < zero) {
                        d = zero;
                    }
                    rotationDistance = state->rotationSpeed * scaledValue;
                    rotationDistance = rotationDistance + half * (scaledValue * (rotationAcceleration * scaledValue));
                    if (rotationDistance < zero) {
                        rotationDistance = zero;
                    }
                    c = rotationDistance;
                    angle = d / thousand;
                    if (!(angle <= one)) {
                        angle = one;
                    }
                    if (state->progress > angle) {
                        angle = state->progress;
                    } else {
                        state->progress = angle;
                    }
                    endPosition.lane[0] = controlVector.lane[0];
                    endPosition.lane[1] = controlVector.lane[1];
                    endPosition.lane[2] = controlVector.lane[2];
                    progress = angle;
                    inverseProgress = one - progress;
                    inverseSquared = inverseProgress * inverseProgress;
                    inverseCubed = inverseProgress * inverseSquared;
                    prerollWeights.lane[0] = inverseCubed;
                    progressInverseSquared = progress * inverseSquared;
                    firstWeight = three * progressInverseSquared;
                    prerollWeights.lane[1] = firstWeight;
                    progressSquared = progress * progress;
                    inverseProgressSquared = inverseProgress * progressSquared;
                    secondWeight = three * inverseProgressSquared;
                    prerollWeights.lane[2] = secondWeight;
                    progressCubed = progress * progressSquared;
                    prerollWeights.lane[3] = progressCubed;
                    secondControlX = state->control1[0];
                    originX = parameters->start[0];
                    firstControlX = state->control0[0];
                    prerollPosition.lane[0] = endPosition.lane[0] * prerollWeights.lane[3] +
                        (originX * prerollWeights.lane[0] + firstControlX * prerollWeights.lane[1] +
                         secondControlX * prerollWeights.lane[2]);
                    secondControlY = state->control1[1];
                    originY = parameters->start[1];
                    firstControlY = state->control0[1];
                    prerollPosition.lane[1] = endPosition.lane[1] * prerollWeights.lane[3] +
                        (originY * prerollWeights.lane[0] + firstControlY * prerollWeights.lane[1] +
                         secondControlY * prerollWeights.lane[2]);
                    secondControlZ = state->control1[2];
                    originZ = parameters->start[2];
                    firstControlZ = state->control0[2];
                    prerollPosition.lane[2] = endPosition.lane[2] * prerollWeights.lane[3] +
                        (originZ * prerollWeights.lane[0] + firstControlZ * prerollWeights.lane[1] +
                         secondControlZ * prerollWeights.lane[2]);
                    effectVuLoad10(&prerollPosition);
                    if (zero != rotationDistance) {
                        effectVuStore10(&direction);
                        effMiscAxisAngleVU(rotationDistance, &axis);
                        effectVuLoad11(&axis);
                        effectVuScale11(state->length * angle);
                        effectVuLoad10(&direction);
                        __asm__ volatile(
                            "vsub.xyzw $vf10, $vf10, $vf11\n"
                            "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                            "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                            "vmaddz.xyzw $vf10, $vf30, $vf10z\n"
                            "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10", "$vf11");
                    }
                    effectVuStore10(&particle->position);
                    particle->age = (s32)scaledValue;
                }
                mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, sampleParticle->age, &previousPosition);
                particle->size = particle->size * state->opacity;
                particle->angle = particle->angle * state->scale;
                particle->angle = particle->angle + state->spin;
                if (preroll != 0) {
                    trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                    if (trailLength != 0) {
                        /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                        particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                        trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                        memcpy(trail, particle, 32);
                        trail->age = -1;
                    }
                    particle->age = particle->age + 1;
                }
                spawnBudget -= 1;
            }
        } else {
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            {
                elapsed = (f32)age;
                travelDistance = state->travelSpeed * elapsed;
                travelDistance = travelDistance + half * (elapsed * (travelAcceleration * elapsed));
                if (travelDistance < zero) {
                    travelDistance = zero;
                }
                spinDistance = state->rotationSpeed * elapsed;
                spinDistance = spinDistance + half * (elapsed * (rotationAcceleration * elapsed));
                if (spinDistance < zero) {
                    spinDistance = zero;
                }
                angle = travelDistance / thousand;
                if (!(angle <= one)) {
                    angle = one;
                }
                sampleValue = state->progress;
                if (sampleValue > angle) {
                    angle = sampleValue;
                } else {
                    state->progress = angle;
                }
            }
            endPosition.lane[0] = parameters->end[0] + state->offset[0];
            endPosition.lane[1] = parameters->end[1] + state->offset[1];
            endPosition.lane[2] = parameters->end[2] + state->offset[2];
            progress = angle;
            inverseProgress = one - progress;
            inverseSquared = inverseProgress * inverseProgress;
            inverseCubed = inverseProgress * inverseSquared;
            weights.lane[0] = inverseCubed;
            progressInverseSquared = progress * inverseSquared;
            firstWeight = three * progressInverseSquared;
            weights.lane[1] = firstWeight;
            progressSquared = progress * progress;
            inverseProgressSquared = inverseProgress * progressSquared;
            secondWeight = three * inverseProgressSquared;
            weights.lane[2] = secondWeight;
            progressCubed = progress * progressSquared;
            weights.lane[3] = progressCubed;
            secondControlX = state->control1[0];
            originX = parameters->start[0];
            firstControlX = state->control0[0];
            position.lane[0] = endPosition.lane[0] * weights.lane[3] +
                (originX * weights.lane[0] + firstControlX * weights.lane[1] +
                 secondControlX * weights.lane[2]);
            secondControlY = state->control1[1];
            originY = parameters->start[1];
            firstControlY = state->control0[1];
            position.lane[1] = endPosition.lane[1] * weights.lane[3] +
                (originY * weights.lane[0] + firstControlY * weights.lane[1] +
                 secondControlY * weights.lane[2]);
            secondControlZ = state->control1[2];
            originZ = parameters->start[2];
            firstControlZ = state->control0[2];
            position.lane[2] = endPosition.lane[2] * weights.lane[3] +
                (originZ * weights.lane[0] + firstControlZ * weights.lane[1] +
                 secondControlZ * weights.lane[2]);
            effectVuLoad10(&position);
            if (zero != spinDistance) {
                effectVuStore10(&direction);
                controlVector.lane[0] = state->control2[0];
                controlVector.lane[1] = state->control2[1];
                controlVector.lane[2] = state->control2[2];
                effectVuLoad10(&startPosition);
                effectVuLoad11(&controlVector);
                __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                spawnVuNormalize10();
                effectVuStore10(&axis);
                effMiscAxisAngleVU(spinDistance, &axis);
                effectVuLoad11(&axis);
                effectVuScale11(state->length * angle);
                effectVuLoad10(&direction);
                __asm__ volatile(
                    "vsub.xyzw $vf10, $vf10, $vf11\n"
                    "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                    "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                    "vmaddz.xyzw $vf10, $vf30, $vf10z\n"
                    "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10", "$vf11");
            }
            effectVuStore10(&particle->position);
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, age, &previousPosition);
            particle->size = particle->size * state->opacity;
            particle->angle = particle->angle * state->scale;
            particle->angle = particle->angle + state->spin;
            mdlEffectUpdateParticleTrail(emitterData, particle);
            particle->age = age + 1;
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_0032F8B0
void EffBezierApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
}

/* Update the floor emitters: particles leave downwards in a cone, and a particle that falls below the floor height
 * reflects its vertical motion with the bounce factor, decaying it. Ported from the Persona 4 twin
 * (mdlEffectUpdateFloorEmitter at 0x004903C0, found by name).
 * measured: nd 108 (the P4 declaration order) -> 36 -> 0; the declaration order is the one a random shuffle of all 19
 * integer and pointer locals found, with `opt_propagation off` and `opt_loop_invariants on` as in the P4 twin. */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_0032F910
void mdlEffectUpdateFloorEmitter(u8 *emitterData)
{
    EffectVuVector direction;
    typedef struct FloorScale3 {
        f32 lane[3];
    } __attribute__((aligned(16))) FloorScale3;
    FloorScale3 spreadVector;
    u_long128 previousPosition;
    s32 trailCount;
    SpawnParticle *trail;
    s32 lifetime;
    s32 spawnBudget;
    s32 sample;
    s32 trailLength;
    MdlEffectFloorEmitter *const emitter = (MdlEffectFloorEmitter *)emitterData;
    u32 flags;
    s32 trailIndex;
    f32 variation;
    f32 gravity;
    f32 acceleration;
    f32 bounceDecay;
    f32 floorHeight;
    f32 one;
    f32 half;
    f32 two;
    f32 zero;
    f32 angleScale;
    f32 negativeOne;
    u8 angleMode;
    u32 index;
    s32 age;
    f32 scaledValue;
    f32 sampleValue;
    SpawnParticle *particle;
    SpawnParticle *sampleParticle;
    MdlEffectFloorState *state;
    MdlEffectFloorParameters *parameters;
    s32 trailWidth;
    u32 particleIndex;
    u32 count;
    f32 b;
    s32 emissionDuration;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    bounceDecay = parameters->bounceDecay;
    acceleration = parameters->acceleration;
    floorHeight = parameters->floorHeight;
    direction.lane[3] = 0.0f;
    effectVuLoad10((const EffectVuVector *)parameters->common.rotation);
    FUN_00357e30();
    if (emissionDuration != 0 && emitter->ticks >= emissionDuration) {
        spawnBudget = 0;
    } else if (emitter->ticks == 0 && parameters->common.preroll != 0) {
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sampleValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(sampleValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            scaledValue = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);
            sample = parameters->common.emissionRate;
            sampleValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + sampleValue * scaledValue;
        } else {
            sample = parameters->common.emissionRate;
            scaledValue = (f32)(u32)sample;
            emitter->emissionAccumulator = emitter->emissionAccumulator + scaledValue;
        }
        scaledValue = emitter->emissionAccumulator;
        scaledValue = fabsf(scaledValue);
        spawnBudget = (s32)scaledValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    one = 1.0f;
    half = 0.5f;
    two = 2.0f;
    zero = 0.0f;
    angleScale = gFullTurnRadians;
    negativeOne = -1.0f;
    while (index < count) {
        sampleParticle = particle;
        if (sampleParticle->age >= lifetime) {
            if (emissionDuration != 0) {
                sample = -2;
            } else {
                sample = -1;
            }
            particle->age = sample;
            trailCount = emitter->parameters->common.trailCount;
            trailWidth = emitter->parameters->common.trailWidth;
            trailLength = trailCount * trailWidth;
            if (trailLength != 0) {
                /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                trail = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailLength);
                trailIndex = 0;
                while (trailIndex < trailLength) {
                    trail->age = -1;
                    trail++;
                    trailIndex += 1;
                }
            }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
                variation = parameters->coneVariation;
                b = effMiscRandFloat(NULL);
                variation = parameters->cone * ((one - variation) + variation * b);
                direction.lane[0] = variation * ((effMiscRandFloat(NULL) - half) * two);
                direction.lane[1] = -(one - variation);
                direction.lane[2] = variation * ((effMiscRandFloat(NULL) - half) * two);
                effectVuLoad10(&direction);
                spawnVuNormalize10();
                if ((flags & 1) == 0) {
                    spawnVuTransform10();
                }
                effectVuStore10(&direction);
                state->direction[0] = direction.lane[0];
                state->direction[1] = direction.lane[1];
                state->direction[2] = direction.lane[2];
                variation = parameters->speedVariation;
                b = effMiscRandFloat(NULL);
                state->speed = fabsf(parameters->speed * ((one - variation) + variation * b));
                variation = parameters->bounceVariation;
                b = effMiscRandFloat(NULL);
                scaledValue = (one - variation) + variation * b;
                state->bounce = -parameters->bounce * scaledValue;
                variation = parameters->spreadVariation;
                b = effMiscRandFloat(NULL);
                spreadVector.lane[0] = parameters->spread * ((one - variation) + variation * b);
                spreadVector.lane[1] = spreadVector.lane[0];
                spreadVector.lane[2] = spreadVector.lane[0];
                effectVuLoad10(&direction);
                if (parameters->speed < zero) {
                    __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10");
                }
                if ((flags & 1) != 0) {
                    effectVuLoad11((const EffectVuVector *)&spreadVector);
                    spawnVuMultiply10();
                } else {
                    effectVuLoad11((const EffectVuVector *)&spreadVector);
                    spawnVuMultiply10();
                    effectVuLoad11((const EffectVuVector *)parameters);
                    spawnVuAdd10();
                }
                effectVuStore10(&particle->position);
                variation = parameters->common.sizeVariation;
                b = effMiscRandFloat(NULL);
                state->sizeScale = (one - variation) + variation * b;
                if (angleMode != 2) {
                    variation = parameters->common.angleVariation;
                    b = effMiscRandFloat(NULL);
                    state->angleScale = (one - variation) + variation * b;
                    if (angleMode == 1) {
                        b = effMiscRandFloat(NULL);
                        state->angleOffset = angleScale * b;
                        if ((effMiscRand(NULL) & 1) != 0) {
                            state->angleScale = state->angleScale * negativeOne;
                        }
                    } else {
                        state->angleOffset = zero;
                    }
                } else {
                    state->angleOffset = zero;
                    state->angleScale = one;
                }
                particle->age = 0;
                mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, 0, (u_long128 *)particle);
                particle->size = particle->size * state->sizeScale;
                particle->angle = particle->angle * state->angleScale;
                particle->angle = particle->angle + state->angleOffset;
                spawnBudget -= 1;
            }
        } else {
            f32 liveDistance;
            f32 height;

            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            effectVuLoad11(&particle->position);
            liveDistance = state->speed + acceleration * (f32)age;
            if (liveDistance < zero) {
                liveDistance = zero;
            }
            state->direction[1] = state->direction[1] - gravity;
            direction.lane[0] = liveDistance * state->direction[0];
            direction.lane[1] = state->direction[1];
            direction.lane[2] = liveDistance * state->direction[2];
            effectVuLoad10(&direction);
            spawnVuAdd10();
            effectVuStore10(&particle->position);
            EFFECT_VU_GET_Y10_V0(height);
            if (height < floorHeight) {
                state->bounce = state->bounce * bounceDecay;
                state->direction[1] = state->direction[1] * state->bounce;
                scaledValue = state->bounce;
                particle->position.lane[1] = floorHeight + scaledValue * (particle->position.lane[1] - floorHeight);
            }
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, age, &previousPosition);
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            mdlEffectUpdateParticleTrail(emitterData, particle);
            particle->age = age + 1;
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_00330100
void EffEmitterKind8ApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkDC = ((MdlEffectScaleParameters *)sourceParameters)->unkDC * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE4 = ((MdlEffectScaleParameters *)sourceParameters)->unkE4 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE8 = ((MdlEffectScaleParameters *)sourceParameters)->unkE8 * scale;
}

// W417 negative: replacing both FUN_00330190 normalization VU blocks with mdlVuNormalize3 worsened nd2860/object3480 to nd2997/object3580 over the 2592-byte retail window; retained fake VU code.
/* Update the bounded emitters: particles leave in random directions inside a radius that moves linearly to its end
 * value; a particle whose distance from the emitter origin reaches the radius is reflected about the radial
 * direction, with a random sway added to the bounce. Ported from the Persona 4 twin (mdlEffectUpdateBoundedEmitter at
 * 0x00490C40, found by name).
 * measured: nd 1457 -> 0 (47 edits, 649 instructions against retail's 648 before). `swayRange` is the named gp constant
 * and the 0.925f factor stays a literal in the sway expression, so retail's loop hoists one and spills the other
 * to 0xDC($sp); the declaration order is the best of a hill climb over all locals (`opt_lifetimes on` made it worse).
 * `opt_propagation off` and `opt_loop_invariants on` are the settings of the P4 twin. */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_00330190
void mdlEffectUpdateBoundedEmitter(u8 *emitterData)
{
    EffectVuVector dir;
    u_long128 previousPosition;
    EffectVuVector origin;
    s32 spawnBudget;
    s32 age;
    u8 angleMode;
    SpawnParticle *particle;
    s32 lifetime;
    u32 count;
    u32 flags;
    MdlEffectBoundState *state;
    s64 preroll;
    f32 dist;
    s32 sample;
    f32 half;
    u32 particleIndex;
    s32 trailWidth;
    SpawnParticle *trail;
    s32 radiusDuration;
    u32 index;
    f32 two;
    f32 one;
    f32 zero;
    f32 speed;
    f32 spin;
    f32 negativeOne;
    f32 swayRange;
    f32 growth;
    f32 t;
    f32 travel;
    f32 swayBase;
    f32 reach;
    f32 accumulated;
    s32 emissionDuration;
    s32 trailIndex;
    s32 trailLength;
    MdlEffectBoundEmitter *const emitter = (MdlEffectBoundEmitter *)emitterData;
    s32 trailCount;
    MdlEffectBoundParameters *parameters;
    EffectVuVector bounce;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    if (parameters->common.lifetime == 0) {
        return;
    }
    if ((flags & 1) == 0) {
        EffectVuVector *capture = &origin;

        EFFECT_VU_COPY_QUAD_V0(*capture, *(const EffectVuVector *)parameters->common.position);
    } else {
        EffectVuVector *capture = &origin;

        EFFECT_VU_COPY_QUAD_V0(*capture, D_00957a80);
    }
    lifetime = parameters->common.lifetime;
    emissionDuration = parameters->common.emissionDuration;
    radiusDuration = parameters->radiusDuration;
    angleMode = parameters->common.angleMode;
    growth = parameters->acceleration;
    dir.lane[3] = 0.0f;
    if (emissionDuration != 0 && emitter->ticks >= emissionDuration) {
        preroll = 0;
        spawnBudget = 0;
    } else if (emitter->ticks == 0 && parameters->common.preroll != 0) {
        u8 on;

        on = 1;
        preroll = on;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            spawnBudget = (s32)((f32)emitter->primaryCount * ((gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL)));
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 scale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);

            emitter->emissionAccumulator = emitter->emissionAccumulator + (f32)(u32)parameters->common.emissionRate * scale;
        } else {
            emitter->emissionAccumulator = emitter->emissionAccumulator + (f32)(u32)parameters->common.emissionRate;
        }
        accumulated = emitter->emissionAccumulator;
        spawnBudget = (s32)fabsf(accumulated);
        emitter->emissionAccumulator = accumulated - (f32)spawnBudget;
    }
    index = 0;
    half = 0.5f;
    two = 2.0f;
    one = 1.0f;
    zero = 0.0f;
    spin = gFullTurnRadians;
    negativeOne = -1.0f;
    swayRange = 0.075f;
    while (index < count) {
        if (particle->age >= lifetime) {
            if (emissionDuration != 0) {
                sample = -2;
            } else {
                sample = -1;
            }
            particle->age = sample;
            trailCount = emitter->parameters->common.trailCount;
            trailWidth = emitter->parameters->common.trailWidth;
            trailLength = trailCount * trailWidth;
            if (trailLength != 0) {
                /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                trail = emitter->particles + (emitter->primaryCount + particleIndex * trailLength);
                trailIndex = 0;
                while (trailIndex < trailLength) {
                    trail->age = -1;
                    trail++;
                    trailIndex += 1;
                }
            }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
                dir.lane[0] = two * (effMiscRandFloat(NULL) - half);
                dir.lane[1] = two * (effMiscRandFloat(NULL) - half);
                dir.lane[2] = two * (effMiscRandFloat(NULL) - half);
                effectVuLoad10(&dir);
                spawnVuNormalize10();
                effectVuStore10(&dir);
                state->direction[0] = dir.lane[0];
                state->direction[1] = dir.lane[1];
                state->direction[2] = dir.lane[2];
                t = parameters->speedVariation;
                state->speed = fabsf(parameters->speed * ((one - t) + t * effMiscRandFloat(NULL)));
                t = parameters->radiusVariation;
                speed = parameters->radius * ((one - t) + t * effMiscRandFloat(NULL));
                t = parameters->endRadiusVariation;
                t = parameters->endRadius * ((one - t) + t * effMiscRandFloat(NULL));
                state->radius = speed;
                state->radiusStep = (t - speed) / (f32)radiusDuration;
                if (preroll != 0) {
                    f32 step;

                    particle->age = effMiscRand(NULL) % (u32)lifetime;
                    state->radius = state->radius + state->radiusStep * (f32)particle->age;
                    step = state->radiusStep;
                    if ((!(step <= zero) && !(state->radius <= t)) || (step < zero && state->radius < t)) {
                        state->radius = t;
                    }
                    speed = state->radius;
                } else {
                    particle->age = 0;
                }
                dir.lane[0] = two * (effMiscRandFloat(NULL) - half);
                dir.lane[1] = two * (effMiscRandFloat(NULL) - half);
                dir.lane[2] = two * (effMiscRandFloat(NULL) - half);
                effectVuLoad10(&dir);
                spawnVuNormalize10();
                effectVuScale10(speed);
                if ((flags & 1) == 0) {
                    effectVuLoad11(&origin);
                    spawnVuAdd10();
                }
                effectVuStore10(&particle->position);
                t = parameters->common.sizeVariation;
                state->sizeScale = (one - t) + t * effMiscRandFloat(NULL);
                if (angleMode != 2) {
                    t = parameters->common.angleVariation;
                    state->angleScale = (one - t) + t * effMiscRandFloat(NULL);
                    if (angleMode == 1) {
                        state->angleOffset = spin * effMiscRandFloat(NULL);
                        if ((effMiscRand(NULL) & 1) != 0) {
                            state->angleScale = state->angleScale * negativeOne;
                        }
                    } else {
                        state->angleOffset = zero;
                    }
                } else {
                    state->angleOffset = zero;
                    state->angleScale = one;
                }
                mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, particle->age, (u_long128 *)particle);
                particle->size = particle->size * state->sizeScale;
                particle->angle = particle->angle * state->angleScale;
                particle->angle = particle->angle + state->angleOffset;
                if (preroll != 0) {
                    trailLength = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                    if (trailLength != 0) {
                        /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                        particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                        trail = emitter->particles + (emitter->primaryCount + particleIndex * trailLength);
                        memcpy(trail, particle, 32);
                        trail->age = -1;
                    }
                    particle->age = particle->age + 1;
                }
                spawnBudget--;
            }
        } else {
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            reach = state->radius;
            if (particle->age < radiusDuration) {
                state->radius = reach + state->radiusStep;
            }
            travel = state->speed + growth * (f32)age;
            if (travel < zero) {
                travel = zero;
            }
            dir.lane[0] = state->direction[0];
            dir.lane[1] = state->direction[1];
            dir.lane[2] = state->direction[2];
            effectVuLoad12(&dir);
            effectVuLoad11(&particle->position);
            __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
            effectVuScale10(travel);
            __asm__ volatile("vadd.xyzw $vf11, $vf11, $vf10" : : : "$vf11");
            effectVuLoad10(&origin);
            EFFECT_VU_SUB_LENGTH3_V0(dist);
            if (!(dist <= reach)) {
                f32 dot;
                f32 over;

                spawnVuNormalize10();
                __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                EFFECT_VU_DOT3_V0(dot);
                effectVuScale10(two * (dot * (0.925f + swayRange * effMiscRandFloat(NULL))));
                __asm__ volatile("vsub.xyzw $vf11, $vf11, $vf10" : : : "$vf11");
                effectVuStore11(&bounce);
                state->direction[0] = bounce.lane[0];
                state->direction[1] = bounce.lane[1];
                state->direction[2] = bounce.lane[2];
                over = dist - reach;
                effectVuLoad10(&particle->position);
                effectVuScale12(travel - over);
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10");
                effectVuScale11(over);
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(&particle->position);
            } else {
                effectVuStore11(&particle->position);
            }
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, age, &previousPosition);
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            mdlEffectUpdateParticleTrail(emitterData, particle);
            particle->age = age + 1;
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_00330BB0
void EffEmitterKind9ApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD0 = ((MdlEffectScaleParameters *)sourceParameters)->unkD0 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkDC = ((MdlEffectScaleParameters *)sourceParameters)->unkDC * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE4 = ((MdlEffectScaleParameters *)sourceParameters)->unkE4 * scale;
}

/* Update the swirl emitters: each particle spirals about the emitter axis with a radius and height that move
 * linearly towards their end values, the angular speed accelerating (every other particle turning the opposite
 * way when the emitter alternates direction); the position goes through the VU0 rotation matrix unless the emitter
 * is world-space. Ported from the Persona 4 twin (mdlEffectUpdateSwirlEmitter at 0x004916F0, found by name).
 * measured: the declaration order of the locals is retail's saved-register order (nd 130 with the P4 order). */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_00330C40
void mdlEffectUpdateSwirlEmitter(u8 *emitterData)
{
    EffectVuVector spawnPosition;
    EffectVuVector motionVector;
    EffectVuVector updatedPosition;
    EffectVuVector origin;
    u_long128 previousPosition;
    s32 spawnBudget;
    s32 age;
    SpawnParticle *particle;
    MdlEffectSwirlState *state;
    u32 flags;
    u8 angleMode;
    s32 trailWidth;
    u32 particleIndex;
    MdlEffectSwirlEmitter *const emitter = (MdlEffectSwirlEmitter *)emitterData;
    f32 variation;
    f32 gravity;
    f32 angularAcceleration;
    f32 angle;
    f32 angleRange;
    f32 one;
    f32 half;
    f32 phaseRange;
    f32 reverseAngle;
    f32 zero;
    u32 index;
    SpawnParticle *clear;
    s32 emissionDuration;
    MdlEffectSwirlParameters *parameters;
    s32 trailIndex;
    f32 firstValue;
    f32 secondValue;
    s32 countValue;
    s32 lifetime;
    s32 trailCount;
    s32 preroll;
    u32 count;
    u8 initialPreroll;
    s32 trailSpan;
    f32 randomSample;
    f32 trigValue;

    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->common.lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->common.emissionDuration;
    angleMode = parameters->common.angleMode;
    gravity = parameters->gravity;
    angularAcceleration = parameters->angularAcceleration;
    spawnPosition.lane[3] = 0.0f;
    updatedPosition.lane[3] = 0.0f;
    motionVector.lane[3] = 0.0f;
    {
        EffectVuVector *capture = &origin;

        EFFECT_VU_COPY_QUAD_V0(*capture, *(const EffectVuVector *)parameters->common.position);
    }
    effectVuLoad10((const EffectVuVector *)parameters->common.rotation);
    FUN_00357e30();
    if (emissionDuration != 0 && emitter->ticks >= emissionDuration) {
        preroll = 0;
        spawnBudget = 0;
    } else if (emitter->ticks == 0 && parameters->common.preroll != 0) {
        initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);

            secondValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(secondValue * prerollScale);
        } else {
            spawnBudget = emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->common.emissionVariation <= 0.0f)) {
            f32 scale = (gFldShadowViewScale - parameters->common.emissionVariation) * effMiscRandFloat(NULL);

            countValue = parameters->common.emissionRate;
            secondValue = (f32)(u32)countValue;
            emitter->emissionAccumulator = emitter->emissionAccumulator + secondValue * scale;
        } else {
            countValue = parameters->common.emissionRate;
            firstValue = (f32)(u32)countValue;
            emitter->emissionAccumulator = emitter->emissionAccumulator + firstValue;
        }
        firstValue = emitter->emissionAccumulator;
        firstValue = fabsf(firstValue);
        spawnBudget = (s32)firstValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    index = 0;
    angleRange = 3.1415927f;
    one = 1.0f;
    half = 0.5f;
    phaseRange = gFullTurnRadians;
    reverseAngle = -1.0f;
    zero = 0.0f;
    while (index < count) {
        if (particle->age >= lifetime) {
            if (emissionDuration != 0) {
                countValue = -2;
            } else {
                countValue = -1;
            }
            particle->age = countValue;
            trailCount = emitter->parameters->common.trailCount;
            trailWidth = emitter->parameters->common.trailWidth;
            trailSpan = trailCount * trailWidth;
            if (trailSpan != 0) {
                /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                clear = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailSpan);
                trailIndex = 0;
                while (trailIndex < trailSpan) {
                    clear->age = -1;
                    clear++;
                    trailIndex += 1;
                }
            }
        }
        age = particle->age;
        if (age == -2) {
        } else if (age == -1) {
            if (spawnBudget != 0) {
                angle = parameters->angleSpan;
                randomSample = effMiscRandFloat(NULL);
                firstValue = angleRange * angle;
                firstValue = firstValue * randomSample;
                angle = firstValue + half * (angleRange * (one - angle));
                trigValue = sinf(angle);
                firstValue = parameters->startRadius * trigValue;
                secondValue = parameters->endRadius * trigValue;
                state->radius = firstValue;
                state->radiusStep = (secondValue - firstValue) / (f32)lifetime;
                if (parameters->alternateDirection == 0 || (index & 1) != 0) {
                    variation = parameters->angularVariation;
                    randomSample = effMiscRandFloat(NULL);
                    state->angularSpeed = parameters->angularSpeed * ((one - variation) + variation * randomSample);
                } else {
                    variation = parameters->angularVariation;
                    randomSample = effMiscRandFloat(NULL);
                    firstValue = (one - variation) + variation * randomSample;
                    state->angularSpeed = -parameters->angularSpeed * firstValue;
                }
                randomSample = effMiscRandFloat(NULL);
                state->phase = phaseRange * randomSample;
                trigValue = cosf(angle);
                firstValue = parameters->startRadius * trigValue;
                secondValue = parameters->endRadius * trigValue;
                state->height = firstValue;
                state->heightStep = (secondValue - firstValue) / (f32)lifetime;
                angle = state->radius;
                spawnPosition.lane[0] = angle * cosf(state->phase);
                spawnPosition.lane[1] = state->height;
                spawnPosition.lane[2] = angle * sinf(state->phase);
                effectVuLoad10(&spawnPosition);
                if ((flags & 1) == 0) {
                    spawnVuTransform10();
                    effectVuLoad11(&origin);
                    spawnVuAdd10();
                }
                effectVuStore10(&particle->position);
                angle = parameters->common.sizeVariation;
                randomSample = effMiscRandFloat(NULL);
                state->sizeScale = (one - angle) + angle * randomSample;
                if (angleMode != 2) {
                    angle = parameters->common.angleVariation;
                    randomSample = effMiscRandFloat(NULL);
                    state->angleScale = (one - angle) + angle * randomSample;
                    if (angleMode == 1) {
                        randomSample = effMiscRandFloat(NULL);
                        state->angleOffset = phaseRange * randomSample;
                        if ((effMiscRand(NULL) & 1) != 0) {
                            state->angleScale = state->angleScale * reverseAngle;
                        }
                    } else {
                        state->angleOffset = zero;
                    }
                } else {
                    state->angleOffset = zero;
                    state->angleScale = one;
                }
                particle->age = 0;
                {
                    u_long128 *snapshot = &previousPosition;
                    *snapshot = *(u_long128 *)&particle->position;
                }
                if (preroll != 0) {
                    countValue = (u32)effMiscRand(NULL) % (u32)lifetime;
                    angle = (f32)(u32)countValue;
                    state->height = state->height - half * (angle * (gravity * angle));
                    variation = state->radius + state->radiusStep * angle;
                    state->radius = variation;
                    spawnPosition.lane[0] = variation * cosf(state->phase);
                    spawnPosition.lane[1] = state->height;
                    spawnPosition.lane[2] = variation * sinf(state->phase);
                    effectVuLoad10(&spawnPosition);
                    if ((flags & 1) == 0) {
                        spawnVuTransform10();
                        effectVuLoad11(&origin);
                        spawnVuAdd10();
                    }
                    effectVuStore10(&particle->position);
                    particle->age = (s32)angle;
                }
                mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, particle->age, &previousPosition);
                particle->size = particle->size * state->sizeScale;
                particle->angle = particle->angle * state->angleScale;
                particle->angle = particle->angle + state->angleOffset;
                if (preroll != 0) {
                    trailSpan = emitter->parameters->common.trailCount * emitter->parameters->common.trailWidth;
                    if (trailSpan != 0) {
                        /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                        particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                        clear = emitter->particles + (emitter->primaryCount + particleIndex * (u32)trailSpan);
                        memcpy(clear, particle, 32);
                        clear->age = -1;
                    }
                    particle->age = particle->age + 1;
                }
                spawnBudget -= 1;
            }
        } else {
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            firstValue = (f32)age;
            if (parameters->alternateDirection == 0 || (index & 1) != 0) {
                angle = firstValue * (state->angularSpeed + half * (angularAcceleration * firstValue));
            } else {
                angle = firstValue * (state->angularSpeed - half * (angularAcceleration * firstValue));
            }
            angle = angle + state->phase;
            state->height = state->height - gravity * firstValue;
            state->radius = state->radius + state->radiusStep;
            state->height = state->height + state->heightStep;
            variation = state->radius;
            updatedPosition.lane[0] = variation * cosf(angle);
            updatedPosition.lane[1] = state->height;
            updatedPosition.lane[2] = variation * sinf(angle);
            effectVuLoad10(&updatedPosition);
            if ((flags & 1) == 0) {
                spawnVuTransform10();
                effectVuLoad11(&origin);
                spawnVuAdd10();
            }
            effectVuStore10(&particle->position);
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, age, &previousPosition);
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            mdlEffectUpdateParticleTrail(emitterData, particle);
            particle->age = age + 1;
        }
        index += 1;
        state++;
        particle++;
    }
}
#pragma pop


// FUN_003315D0
void EffEmitterKind10ApplyScale(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkCC = ((MdlEffectScaleParameters *)sourceParameters)->unkCC * scale;
    ((MdlEffectScaleParameters *)parameters)->unkDC = ((MdlEffectScaleParameters *)sourceParameters)->unkDC * scale;
}

#pragma opt_loop_invariants on

// helper alias + opt_loop_invariants on: 2440B/nd1831 -> 2432B/nd1713; retained for window reduction.
/* Spawn and update sway particles with randomized motion, floor bounces, key sampling and optional
 * trails. */
/* measured: retail schedule needs value propagation off and loop-invariant constants hoisted. */
#pragma push
/* measured: retail keeps values in their own registers instead of propagating copies. */
#pragma opt_propagation off
/* measured: retail hoists loop-invariant constants out of the particle loop. */
#pragma opt_loop_invariants on
// FUN_00331650
void FUN_00331650(u8 *emitterBytes)
{
    /* These are three separately live, complete 16-byte objects. */
    EffectVuVector direction;
    EffectVuVector spread;
    u_long128 previousPosition;
    u32 count;
    u32 flags;
    SpawnParticle *particle;
    SwayParticleState *state;
    SwayParticleParameters *parameters;
    SwayParticleEmitter *const emitter = (SwayParticleEmitter *)emitterBytes;
    s32 lifetime;
    s32 emissionDuration;
    u8 angleMode;
    f32 initialAmplitude;
    f32 bounceDecay;
    f32 floorHeight;
    f32 deceleration;
    f32 zero;
    f32 one, half, two;
    f32 angleRange;
    f32 reverseAngle;
    s32 spawnBudget;
    u32 index;
    s32 preroll;
    s32 countValue;
    f32 firstValue;
    f32 secondValue;
    s32 age;
    s32 trailCount;
    s32 trailWidth;
    s32 trailSpan;
    SpawnParticle *trail;
    s32 trailIndex;
    u32 particleIndex;
    f32 variation;
    f32 randomSample;
    f32 displacement;
    count = emitter->primaryCount;
    flags = emitter->flags;
    particle = emitter->particles;
    state = emitter->state;
    parameters = emitter->parameters;
    lifetime = parameters->lifetime;
    if (lifetime == 0) {
        return;
    }
    emissionDuration = parameters->emissionDuration;
    angleMode = parameters->angleMode;
    deceleration = parameters->deceleration;
    bounceDecay = parameters->bounceDecay;
    floorHeight = parameters->floorHeight;
    spread.lane[3] = 0.0f;
    effectVuLoad10((const EffectVuVector *)&parameters->rotation);
    effMiscBuildRotationVU();
    if ((emissionDuration != 0) && (emitter->ticks >= emissionDuration)) {
        preroll = 0;
        spawnBudget = 0;
    } else if ((emitter->ticks == 0) && (parameters->preroll != 0)) {
        u8 initialPreroll = 1;
        preroll = initialPreroll;
        if (!(parameters->emissionVariation <= 0.0f)) {
            f32 prerollScale = (gFldShadowViewScale - parameters->emissionVariation) * effMiscRandFloat(NULL);
            secondValue = (f32)emitter->primaryCount;
            spawnBudget = (s32)(secondValue * prerollScale);
        } else {
            spawnBudget = (s32)emitter->primaryCount;
        }
    } else {
        preroll = 0;
        if (!(parameters->emissionVariation <= 0.0f)) {
            firstValue = (gFldShadowViewScale - parameters->emissionVariation) * effMiscRandFloat(NULL);
            countValue = parameters->emissionRate;
            secondValue = (f32)(u32)countValue;
            emitter->emissionAccumulator = emitter->emissionAccumulator + secondValue * firstValue;
        } else {
            countValue = parameters->emissionRate;
            firstValue = (f32)(u32)countValue;
            emitter->emissionAccumulator = emitter->emissionAccumulator + firstValue;
        }
        firstValue = emitter->emissionAccumulator;
        firstValue = fabsf(firstValue);
        spawnBudget = (s32)firstValue;
        emitter->emissionAccumulator = emitter->emissionAccumulator - (f32)spawnBudget;
    }
    /* Shared values remain live across all primaries and provider calls. */
    index = 0;
    zero = 0.0f;
    one = 1.0f;
    half = 0.5f;
    two = 2.0f;
    angleRange = gFullTurnRadians;
    reverseAngle = -1.0f;
    while (index < count) {
    if (particle->age >= lifetime) {
        if (emissionDuration != 0) {
            countValue = -2;
        } else {
            countValue = -1;
        }
        particle->age = countValue;
        trailCount = emitter->parameters->trailCount;
        trailWidth = emitter->parameters->trailWidth;
        trailSpan = trailCount * trailWidth;
        if (trailSpan != 0) {
            /* Derive the index from the live emitter base, not the loop count. */
            /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
            particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
            trail = emitter->particles + (emitter->primaryCount + particleIndex * trailSpan);
            trailIndex = 0;
            while (trailIndex < trailSpan) {
                trail->age = -1;
                trail += 1;
                trailIndex += 1;
            }
        }
    }
    age = particle->age;
    if (age != -2) {
        if (age == -1) {
            if (spawnBudget != 0) {
            if ((flags & 1) != 0) {
                state->riseDirection[0] = zero;
                state->riseDirection[1] = one;
                state->riseDirection[2] = zero;
            } else {
                effectVuLoad10(&gEffectVuUpB);
                spawnVuTransform10();
                effectVuStore10(&direction);
                state->riseDirection[0] = direction.lane[0];
                state->riseDirection[1] = direction.lane[1];
                state->riseDirection[2] = direction.lane[2];
            }
            direction.lane[0] = two * (effMiscRandFloat(NULL) - half);
            direction.lane[1] = zero;
            direction.lane[2] = two * (effMiscRandFloat(NULL) - half);
            direction.lane[3] = zero;
            effectVuLoad10(&direction);
            spawnVuNormalize10();
            if ((flags & 1) == 0) {
                spawnVuTransform10();
            }
            effectVuStore10(&direction);
            state->swayDirection[0] = direction.lane[0];
            state->swayDirection[1] = direction.lane[1];
            state->swayDirection[2] = direction.lane[2];
            variation = parameters->speedVariation;
            randomSample = effMiscRandFloat(NULL);
            state->speed = parameters->speed * ((one - variation) + variation * randomSample);
            variation = parameters->bounceVariation;
            randomSample = effMiscRandFloat(NULL);
            randomSample = (one - variation) + variation * randomSample;
            state->bounceScale = -parameters->bounce * randomSample;
            variation = parameters->initialAmplitudeVariation;
            randomSample = effMiscRandFloat(NULL);
            initialAmplitude = parameters->initialAmplitude * ((one - variation) + variation * randomSample);
            variation = parameters->finalAmplitudeVariation;
            randomSample = effMiscRandFloat(NULL);
            firstValue = parameters->finalAmplitude * ((one - variation) + variation * randomSample);
            state->amplitude = initialAmplitude;
            state->amplitudeStep = (firstValue - initialAmplitude) / (f32)lifetime;
            variation = parameters->phaseVariation;
            randomSample = effMiscRandFloat(NULL);
            state->phaseStep = parameters->phaseStep * ((one - variation) + variation * randomSample);
            randomSample = effMiscRandFloat(NULL);
            state->phase = angleRange * randomSample;
            state->previousSine = sinf(state->phase);
            randomSample = effMiscRandFloat(NULL);
            displacement = two * (randomSample - half);
            spread.lane[0] = parameters->spread * displacement;
            spread.lane[1] = spread.lane[0];
            spread.lane[2] = spread.lane[0];
            if ((flags & 1) != 0) {
                effectVuLoad10(&direction);
                effectVuLoad11(&spread);
                spawnVuMultiply10();
            } else {
                effectVuLoad10(&direction);
                effectVuLoad11(&spread);
                spawnVuMultiply10();
                effectVuLoad11((const EffectVuVector *)&parameters->position);
                spawnVuAdd10();
            }
            effectVuStore10(&particle->position);
            variation = parameters->sizeVariation;
            randomSample = effMiscRandFloat(NULL);
            state->sizeScale = (one - variation) + variation * randomSample;
            if (angleMode != 2) {
                variation = parameters->angleVariation;
                randomSample = effMiscRandFloat(NULL);
                state->angleScale = (one - variation) + variation * randomSample;
                if (angleMode == 1) {
                    randomSample = effMiscRandFloat(NULL);
                    state->angleOffset = angleRange * randomSample;
                    if ((effMiscRand(NULL) & 1) != 0) {
                        state->angleScale = state->angleScale * reverseAngle;
                    }
                } else {
                    state->angleOffset = zero;
                }
            } else {
                state->angleOffset = zero;
                state->angleScale = one;
            }
            particle->age = 0;
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, (s32)(particle->age), (u_long128 *)(&previousPosition));
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            if (preroll != 0) {
                trailCount = emitter->parameters->trailCount;
                trailWidth = emitter->parameters->trailWidth;
                trailSpan = trailCount * trailWidth;
                if (trailSpan != 0) {
                    /* unsigned byte distance: retail subu+srl, a signed ptrdiff gives sra+bias */
                    particleIndex = (u32)((u8 *)particle - (u8 *)emitter->particles) / sizeof(*particle);
                    trail = emitter->particles + (emitter->primaryCount + particleIndex * trailSpan);
                    memcpy(trail, particle, sizeof(*particle));
                    trail->age = -1;
                }
                particle->age = particle->age + 1;
            }
                spawnBudget -= 1;
            }
        } else {
            {
                u_long128 *snapshot = &previousPosition;
                *snapshot = *(u_long128 *)&particle->position;
            }
            firstValue = sinf(state->phase);
            secondValue = firstValue - state->previousSine;
            displacement = state->amplitude * secondValue;
            particle->position.lane[0] = particle->position.lane[0] + state->swayDirection[0] * displacement;
            particle->position.lane[1] = particle->position.lane[1] + state->swayDirection[1] * displacement;
            particle->position.lane[2] = particle->position.lane[2] + state->swayDirection[2] * displacement;
            state->speed = state->speed - deceleration;
            displacement = state->speed;
            particle->position.lane[0] = particle->position.lane[0] + state->riseDirection[0] * displacement;
            particle->position.lane[1] = particle->position.lane[1] + state->riseDirection[1] * displacement;
            particle->position.lane[2] = particle->position.lane[2] + state->riseDirection[2] * displacement;
            state->phase = state->phase + state->phaseStep;
            state->amplitude = state->amplitude + state->amplitudeStep;
            state->previousSine = firstValue;
            if (particle->position.lane[1] < floorHeight) {
                state->bounceScale = state->bounceScale * bounceDecay;
                state->speed = state->speed * state->bounceScale;
                particle->position.lane[1] = floorHeight + state->bounceScale * (particle->position.lane[1] - floorHeight);
            }
            mdlEffectSampleKeyState((u8 *)particle, (u8 *)parameters, (s32)(age), (u_long128 *)(&previousPosition));
            particle->size = particle->size * state->sizeScale;
            particle->angle = particle->angle * state->angleScale;
            particle->angle = particle->angle + state->angleOffset;
            mdlEffectUpdateParticleTrail(emitter, particle);
            particle->age = age + 1;
        }
    }
    index += 1;
    state += 1;
    particle += 1;
    }
}
#pragma pop

// FUN_00331FD0
void FUN_00331fd0(u8 *emitter, f32 scale) {
    u32 componentIndex;
    u8 *sourceParameters;
    u8 *parameters;

    parameters = ((EffTrackPath *)emitter)->parameters;
    sourceParameters = ((EffTrackPath *)emitter)->originalParameters;
    ((MdlEffectScaleParameters *)parameters)->unk64 = ((MdlEffectScaleParameters *)sourceParameters)->unk64 * scale;
    ((MdlEffectScaleParameters *)parameters)->unk68 = ((MdlEffectScaleParameters *)sourceParameters)->unk68 * scale;
    componentIndex = 0;
    while (componentIndex < 3U) {
        ((MdlEffectScaleParameters *)parameters)->components[componentIndex].value =
            ((((MdlEffectScaleParameters *)sourceParameters)->components[componentIndex].value) * (scale));
        componentIndex += 1;
    }
    ((MdlEffectScaleParameters *)parameters)->unkC8 = ((MdlEffectScaleParameters *)sourceParameters)->unkC8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkCC = ((MdlEffectScaleParameters *)sourceParameters)->unkCC * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD4 = ((MdlEffectScaleParameters *)sourceParameters)->unkD4 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkD8 = ((MdlEffectScaleParameters *)sourceParameters)->unkD8 * scale;
    ((MdlEffectScaleParameters *)parameters)->unkE0 = ((MdlEffectScaleParameters *)sourceParameters)->unkE0 * scale;
}

/* One 16-byte row per kind of the track emitter table (0x0069c510; row 0 is empty). */
typedef struct EffTrackKindEntry {
    void (*advance)(u8 *emitter);
    void (*applyScale)(u8 *emitter, f32 scale);
    u32 workBytes;      /* per primary sample */
    u32 parameterBytes; /* size of one parameter copy */
} EffTrackKindEntry;
extern EffTrackKindEntry gEffTrackKinds[12];

typedef struct EffTrackAllocation {
    EffTrackPath header;
    EffTrackSample samples[];
} EffTrackAllocation;

/* Separate the allocation header from the live emitter pointer while setting
 * up the two parameter copies. Propagation merges the views too early (nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_00332070
EffTrackPath *FUN_00332070(u16 kind, s32 count, const void *source)
{
    const EffTrackPathParameters *config = source;
    u32 samples;
    EffTrackAllocation *storage;
    EffTrackPath *path;
    EffTrackPath *emitter;
    EffTrackSample *sampleRecords;
    u32 sampleBytes;
    u32 workBytes;
    u32 configBytes;
    u32 configStorageBytes;
    u32 totalBytes;
    u8 *parameterStorage;
    EffTrackPathParameters *active;

    samples = count * (config->trailWidth * config->trailCount + 1);
    sampleBytes = samples * sizeof(EffTrackSample);
    workBytes = count * gEffTrackKinds[kind].workBytes;
    configBytes = gEffTrackKinds[kind].parameterBytes;
    configStorageBytes = configBytes * 2;
    totalBytes = workBytes + (sampleBytes + sizeof(*path));
    totalBytes += configStorageBytes;
    storage = RwMalloc(totalBytes, 0x40000);
    path = &storage->header;
    emitter = path;
    sampleRecords = storage->samples;
    path->samples = sampleRecords;
    /* Runtime-sized blobs: lengths from the kind table. */
    parameterStorage = (u8 *)(sampleRecords + samples);
    path->parameters = parameterStorage;
    parameterStorage += configBytes;
    path->originalParameters = parameterStorage;
    parameterStorage += configBytes;
    path->state = parameterStorage;
    path->kind = kind;
    path->primaryCount = count;
    path->totalCount = samples;
    path->flags = 0;
    path->ticks = 0;
    path->emissionAccumulator = 0.0f;
    path->allocation = storage;
    memcpy(path->parameters, source, configBytes);
    memcpy(emitter->originalParameters, source, configBytes);
    active = (EffTrackPathParameters *)emitter->parameters;
    __asm__ volatile(
        "sqc2 $vf0, 0(%0)\n"
        "sqc2 $vf0, 0x10(%0)\n"
        : : "r"(active) : "memory");
    if (active->positionMode != 0) {
        emitter->flags |= 1;
    }
    return emitter;
}
#pragma pop


// FUN_003321D0
void mdlEffectFreeEmitterAllocation(int instance)
{
    RwFree(((EffTrackPath *)instance)->allocation);
}


// FUN_00332200
void FUN_00332200(int instance)
{
    ((EffTrackPath *)instance)->ticks = 0;
}


// The dispatch goes through the typed kind table (gEffTrackKinds), so the index scales by its 16-byte row.
/* Removing this loses mdlEffectAdvanceEmitter (MATCH nd0 -> MISMATCH nd76) - measured W161. */
#pragma opt_loop_invariants on
// FUN_00332210
void mdlEffectAdvanceEmitter(void *object) {
    EffTrackPath *tickDestination;
    EffTrackPath *tickSource;

    /* measured: retail reads and writes the final tick counter through separate pointer copies. */
    u8 *emitter = object;
    u32 count;
    u32 sampleIndex;
    EffTrackSample *sample;

    if (((EffTrackPath *)emitter)->ticks == 0) {
        count = ((EffTrackPath *)emitter)->totalCount;
        sample = ((EffTrackPath *)emitter)->samples;
        sampleIndex = 0;
        while (sampleIndex < count) {
            sample->mode = -1;
            sample++;
            sampleIndex += 1;
        }
    }
    gEffTrackKinds[*(u16 *)emitter].advance(emitter);
    (tickDestination = (EffTrackPath *)(emitter))->ticks = (tickSource = (EffTrackPath *)(emitter))->ticks + 1;
}
#pragma opt_loop_invariants off


// FUN_003322B0
u_long128 mdlEffectLoadQuadA(int instance, u32 *quadData)
{
  u_long128 value = ((u_long128 *)((EffTrackPath *)instance)->parameters)[0];
  *(u_long128 *)quadData = value;
  return value;
}


#pragma push
#pragma opt_propagation off
// FUN_003322D0
u_long128 mdlEffectStoreQuadA(int instance, u32 *quadData)
{
  u_long128 *dst;
  u_long128 value;

  dst = (u_long128 *)((EffTrackPath *)instance)->parameters;
  value = *(u_long128 *)quadData;
  *dst = value;
  return value;
}
#pragma pop


// FUN_003322F0
u_long128 mdlEffectLoadQuadB(int instance, u32 *quadData)
{
  return *(u_long128 *)quadData =
      ((u_long128 *)((EffTrackPath *)instance)->parameters)[1];
}


#pragma push
#pragma opt_propagation off
// FUN_00332310
u_long128 mdlEffectStoreQuadB(int instance, u32 *quadData)
{
  u_long128 *dst;
  u_long128 value;

  dst = (u_long128 *)((EffTrackPath *)instance)->parameters + 1;
  value = *(u_long128 *)quadData;
  *dst = value;
  return value;
}
#pragma pop


// FUN_00332330
void EffEmitterApplyScale(u16 *emitter, f32 scale) {
    gEffTrackKinds[*emitter].applyScale((u8 *)emitter, scale);
}


// FUN_00332370
u32 FUN_00332370(EffSourceDescriptor *descriptor)
{
  u32 recordAddress;
  EffTrackSourceRecord *record;
  EffTrackInstance *track;
  u32 count;
  u16 kind;
  u32 instance;

  recordAddress = mdlEffectResolveRelPtrA((int)descriptor);
  record = (EffTrackSourceRecord *)recordAddress;
  if (record->parameters.emissionDuration == 0) {
    count = record->parameters.lifetime * record->parameters.emissionRate;
  } else {
    count = record->parameters.emissionDuration * record->parameters.emissionRate;
  }
  if (100 < count) {
    count = 100;
  }
  instance = (u32)RwMalloc(0x38,0x40000);
  FUN_00521408(instance,0,0x38);
  track = (EffTrackInstance *)instance;
  track->count = count;
  track->packedColor = 0xffffffff;
  track->scale = 1.0f;
  track->active = 1;
  kind = descriptor->id;
  TrackLoadRecord((u8 *)instance,kind,(u8 *)record);
  kind = descriptor->id;
  FUN_00332ac0((u8 *)track,kind,(u8 *)&record->parameters);
  return instance;
}


// Confirmed b210 register-colouring floor (W205): +68 ffff2332/ffff2632,
// +72 0800612c/0800c12c, +92 80180300/80180600 (ours/retail).
// FUN_00332470
void FUN_00332470(u8 *instance, u16 mode, s32 *resource)
{
    MdlEffectParticleInstance *owner;
    MdlEffectEntryRef *entry;
    u16 switchParam;
    int created;

    owner = (MdlEffectParticleInstance *)instance;
    if (owner->entry == 0) {
        created = FUN_00326490(owner->id);
        owner->entry = created;
        ((MdlEffectEntryRef *)created)->unk4C = owner->resource;
    }
    switchParam = mode;
    switch (switchParam) {
    case 1:
        ParticleSetMaterialSlot(owner->entry, owner->id, switchParam);
        ParticleSetTextureFromHandle((u8 *)(owner->entry), (s32)((int)resource));
        break;
    case 2:
        ParticleSetMaterialSlot(owner->entry, owner->id, switchParam);
        ParticleSetLinkedGroup(owner->entry, (u32)resource);
        break;
    case 4:
        ParticleSetMaterialSlot(owner->entry, owner->id, switchParam);
        ParticleSetTextureById((u8 *)(owner->entry), *(s32 *)resource);
        break;
    case 5:
        FUN_00326f60((u32 *)(owner->entry), (int)resource);
        break;
    case 6:
        FUN_00327090((u32 *)(owner->entry), (int)resource);
        break;
    case 7:
        ParticleSetMaterialSlot(owner->entry, owner->id, switchParam);
        ParticleSetAuxResource((u8 *)(owner->entry), (s32 *)((u32)resource));
    }
    entry = (MdlEffectEntryRef *)owner->entry;
    entry->mode = mode;
}


// FUN_003325D0
EffTrackInstance *FUN_003325d0(EffSourceDescriptor *descriptor)
{
  u32 recordAddress;
  EffTrackSourceRecord *record;
  EffTrackPathParameters *parameters;
  EffTrackInstance *track;
  u32 count;
  u16 kind;
  u32 instance;
  int extra;

  recordAddress = mdlEffectResolveRelPtrA((int)descriptor);
  record = (EffTrackSourceRecord *)recordAddress;
  parameters = &record->parameters;
  if (record->parameters.emissionDuration == 0) {
    count = parameters->lifetime * parameters->emissionRate;
  } else {
    count = record->parameters.emissionDuration * parameters->emissionRate;
  }
  if (100 < count) {
    count = 100;
  }
  instance = (u32)RwMalloc(0x38,0x40000);
  FUN_00521408(instance,0,0x38);
  track = (EffTrackInstance *)instance;
  track->count = count;
  track->packedColor = 0xffffffff;
  track->scale = 1.0f;
  track->active = 1;
  kind = descriptor->id;
  TrackLoadRecord((u8 *)instance,kind,(u8 *)record);
  kind = descriptor->id;
  FUN_00332ac0((u8 *)track,kind,(u8 *)&record->parameters);
  extra = mdlEffectResolveRelPtrB((int)descriptor);
  if (extra != 0) {
    FUN_00332470((u8 *)track,descriptor->kind,(s32 *)extra);
  }
  return (EffTrackInstance *)instance;
}


// FUN_00332700
void TrackFreeInstance(u8 *instance)
{
    u32 particle;
    EffTrackRibbons *ribbons;
    u8 *path;

    particle = ((EffTrackInstance *)instance)->particle;
    if (particle != 0) {
        FUN_00326740((int)((void *)particle));
    }
    ribbons = ((EffTrackInstance *)instance)->ribbons;
    if (ribbons != NULL) {
        mdlEffectDestroyGeometryPair(ribbons);
    }
    path = ((EffTrackInstance *)instance)->path;
    if (path != NULL) {
        mdlEffectFreeEmitterAllocation((int)path);
    }
    RwFree(instance);
}


// FUN_00332780
u32 FUN_00332780(int object)
{
    MdlEffectParticleInfo *info;
    MdlEffectParticleEmitter30 *emitter;
    u32 raw;
    MdlEffectParticleBlock38 *block;
    u32 value;
    MdlEffectParticleResource *resource;
    u32 index;

    emitter = (MdlEffectParticleEmitter30 *)object;
    info = emitter->resource->info;
    if (info->rate == 0) {
        value = info->fallbackRate * info->life;
    } else {
        value = info->rate * info->life;
    }
    if (100 < value) {
        value = 100;
    }
    raw = (u32)RwMalloc(sizeof(MdlEffectParticleBlock38), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectParticleBlock38));
    block = (MdlEffectParticleBlock38 *)raw;
    block->capacity = value;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    block->ready = 1;
    resource = emitter->resource;
    index = resource->type;
    TrackLoadRecord((u8 *)block, index, emitter->params);
    resource = emitter->resource;
    index = resource->type;
    FUN_00332ac0((u8 *)(raw), index, (u8 *)(info));
    return raw;
}


// FUN_00332880
u32 *FUN_00332880(int *object)
{
    MdlEffectParticleInfo *info;
    MdlEffectParticleEmitter30 *emitter;
    u32 *result;
    MdlEffectParticleBlock38 *block;
    u32 value;
    MdlEffectParticleResource *resource;
    u32 index;

    emitter = (MdlEffectParticleEmitter30 *)object;
    info = emitter->resource->info;
    if (info->rate == 0) {
        value = info->fallbackRate * info->life;
    } else {
        value = info->rate * info->life;
    }
    if (value > 100) {
        value = 100;
    }
    result = (u32 *)RwMalloc(sizeof(MdlEffectParticleBlock38), 0x40000);
    memset(result, 0, sizeof(MdlEffectParticleBlock38));
    block = (MdlEffectParticleBlock38 *)result;
    block->capacity = value;
    block->mark = -1;
    block->scale = 1.0f;
    block->ready = 1;
    resource = emitter->resource;
    index = resource->type;
    TrackLoadRecord((u8 *)result, index, emitter->params);
    resource = emitter->resource;
    index = resource->type;
    FUN_00332ac0((u8 *)result, index, (u8 *)info);
    FUN_00332990(result, (int)object);
    return result;
}


// FUN_00332990
void FUN_00332990(u32 *object, int source)
{
    MdlEffectParticleInstance *owner;
    MdlEffectParticleSourceRef *ref;
    int created;
    EffGeometryBlock *clone;
    u32 entry;
    owner = (MdlEffectParticleInstance *)object;
    ref = (MdlEffectParticleSourceRef *)source;
    if (owner->entry == 0) {
        created = FUN_00326490(owner->id);
        owner->entry = created;
        ((MdlEffectEntryRef *)created)->unk4C = owner->resource;
    }
    if (ref->desc->geometry != 0) {
        clone = GeometryCloneBlock(ref->desc->geometry);
        ((MdlEffectEntryRef *)owner->entry)->geometry = clone;
    }
    entry = owner->entry;
    FUN_003269e0((EffParticleInstance*)entry, (const EffParticleInstance*)ref->desc);
    ((MdlEffectEntryRef *)owner->entry)->mode = ref->desc->mode;
}


// FUN_00332A30
void TrackLoadRecord(u8 *instance, u16 kind, u8 *record)
{
    EffTrackInstance *track = (EffTrackInstance *)instance;
    /* Byte accesses on instance and child are kept; the typed EffTrackInstance layout changes the
     * generated code. */
    EffTrackRibbons *ribbons;

    memcpy(instance + 0xC, record, 0x1C);
    if (track->count != 0) {
        if (track->ribbons != NULL) {
            mdlEffectDestroyGeometryPair(track->ribbons);
        }
        ribbons = FUN_003330e0((u16)track->count, (u32)(*(u16 *)record));
        track->ribbons = ribbons;
        mdlEffectInterpolateRibbonColors(ribbons, (int *)(record + 8));
    }
}


// FUN_00332AC0
void FUN_00332ac0(u8 *instance, int kind, u8 *parameters)
{
    MdlEffectParticleInstance *owner;
    u32 created;

    owner = (MdlEffectParticleInstance *)instance;
    if (owner->resource != 0) {
        mdlEffectFreeEmitterAllocation((int)owner->resource);
    }
    created = (u32)FUN_00332070((u16)kind, owner->id, parameters);
    owner->resource = created;
}


// FUN_00332B30
void TrackReleaseSubobject(u8 *instance)
{
    u8 *path;

    path = ((EffTrackInstance *)instance)->path;
    if (path != NULL) {
        FUN_00332200((int)path);
    }
}


/* Per-frame update: writes each live track sample into its owner slot, then sets the owner's
 * colour and width. The mode == -1 || mode == 0 test keeps two explicit compares. */
/* Residual (10 aligned edits): retail keeps two explicit compares for mode == -1 / mode == 0 with a
 * shared clear block; every jump-free spelling (|| chain, else-if, switch) folds or duplicates it. */
// FUN_00332B60
void TrackUpdateSlots(u8 *instance)
{
    EffTrackInstance *track = (EffTrackInstance *)instance;
    PackedRgba materialColor;
    u32 baseColor;
    u32 sampleColor;
    u32 modulatedColor;
    RwV3d position;
    EffectVuVector colorFactors;
    const u32 *colorWord;
    f32 scale;
    EffTrackPath *path;
    EffTrackSample *sample;
    s32 sampleIndex;
    EffTrackRibbons *ribbons;
    s32 count;
    s32 mode;

    if (track->count == 0) {
        return;
    }
    mdlEffectAdvanceEmitter(track->path);
    path = (EffTrackPath *)track->path;
    baseColor = track->packedColor;
    colorWord = &baseColor;
    scale = 0.003921569f;
    effectVuUnpackColor10(colorWord, scale);
    effectVuStore10(&colorFactors);
    sample = path->samples;
    count = track->count;
    ribbons = track->ribbons;
    mdlEffectCopyOriginAndLockGeometry(ribbons);
    for (sampleIndex = 0; sampleIndex < count; sampleIndex++, sample++) {
        if (mdlEffectSlotIsFree(ribbons, sampleIndex) != 0) {
            continue;
        }
        mode = sample->mode;
        if (mode == -2) {
            FUN_00333970(ribbons, sampleIndex, &gEffectZeroPosition, 0.0f);
            mdlEffectSetRibbonMaterialColor(ribbons, sampleIndex, &gEffectTint);
            mdlEffectSlotRelease(ribbons, sampleIndex);
            continue;
        }
        /* Both inactive modes reset the slot. The two retail compares and shared
         * fall-through need this guard: direct OR nd 211; active arm first nd 199. */
        if (!(mode != -1 && mode != 0)) {
            FUN_00333970(ribbons, sampleIndex, &gEffectZeroPosition, 0.0f);
            mdlEffectSetRibbonMaterialColor(ribbons, sampleIndex, &gEffectTint);
            mdlEffectSlotSetZero(ribbons, sampleIndex);
            continue;
        }
        position.x = sample->position[0];
        position.y = sample->position[1];
        position.z = sample->position[2];
        FUN_00333970(ribbons, sampleIndex, &position, sample->width);
        sampleColor = sample->packedColor;
        colorWord = &sampleColor;
        effectVuUnpackColor10(colorWord, scale);
        effectVuLoad11(&colorFactors);
        effectVuMultiply10By11();
        {
            u32 colorWork = 0x437F0000U; /* Binary32 255.0f for the VU color scale. */
            __asm__ volatile(
                "qmtc2.ni %0, $vf2\n"
                "vmulx.xyzw $vf10, $vf10, $vf2x\n"
                "vftoi0.xyzw $vf10, $vf10\n"
                "qmfc2.ni %0, $vf10\n"
                "ppach %0, $zero, %0\n"
                "ppacb %0, $zero, %0\n"
                "sw %0, modulatedColor\n"
                : "+r"(colorWork), "=m"(modulatedColor) : : "$vf2", "$vf10");
        }
        materialColor.word = modulatedColor;
        mdlEffectSetRibbonMaterialColor(ribbons, sampleIndex, &materialColor.rgba);
    }
    mdlEffectUnlockGeometryPair(ribbons);
    if (track->particle == 0) {
        return;
    }
    if ((u32)((EffTrackPath *)track->path)->ticks < track->record.drawStart) {
        return;
    }
    mdlSetObjectHeaderValue((void *)track->particle, track->packedColor);
    ParticleUpdateScaled((u8 *)track->particle, track->record.width / 10.0f);
}


// Same fix/residual as sibling FUN_00332f10: swapped __int128 stack-local
// declaration order + wrong (float)int cast fixed to raw reinterpret. nd
// 70 -> 10. Residual: retail evaluates the final call's 2nd argument
// before the 1st; not reproduced.
// FUN_00332E10
void TrackApplyWidth(int *instance)
{
    EffTrackInstance *track = (EffTrackInstance *)instance;
    EffTrackPath *path;
    EffTrackRibbons *ribbons;
    EffTrackPathParameters *parameters;
    u_long128 position;
    u_long128 rotation;

    if (track->count != 0) {
        path = (EffTrackPath *)track->path;
        if (path->ticks > 1) {
            ribbons = track->ribbons;
            parameters = (EffTrackPathParameters *)path->parameters;
            if ((path->flags & 1) != 0) {
                mdlEffectLoadQuadB((int)path, (u32 *)&rotation);
                mdlEffectLoadQuadA((s32)track->path, (u32 *)&position);
                FUN_00324470(1.0f, ribbons->ribbon, (u32 *)&position, (const f32 *)&rotation);
                FUN_00324470(1.0f, ribbons->cap, (u32 *)&position, (const f32 *)&rotation);
            }
            if (track->particle != 0) {
                FUN_003275d0(track->particle, track->record.width / 10.0f);
            }
            mdlEffectSetGeometryPairResource(ribbons, parameters->unk54);
        }
    }
}


// Fixed genuine bugs: swapped __int128 stack-local declaration order to
// match retail's slot allocation, and a wrong (float)int numeric-convert
// cast that should have been a raw float reinterpret (*(float*)). nd
// 65 -> 10. Residual: retail evaluates the final call's second argument
// before the first (reversed vs source-written order); not reproduced.
// FUN_00332F10
void TrackRefresh(int *instance)
{
    EffTrackInstance *track = (EffTrackInstance *)instance;
    EffTrackPath *path;
    EffTrackRibbons *ribbons;
    EffTrackPathParameters *parameters;
    u_long128 position;
    u_long128 rotation;

    TrackUpdateSlots((u8 *)instance);
    if (track->count != 0) {
        path = (EffTrackPath *)track->path;
        if (path->ticks > 1) {
            ribbons = track->ribbons;
            parameters = (EffTrackPathParameters *)path->parameters;
            if ((path->flags & 1) != 0) {
                mdlEffectLoadQuadB((int)path, (u32 *)&rotation);
                mdlEffectLoadQuadA((s32)track->path, (u32 *)&position);
                FUN_00324470(1.0f, ribbons->ribbon, (u32 *)&position, (const f32 *)&rotation);
                FUN_00324470(1.0f, ribbons->cap, (u32 *)&position, (const f32 *)&rotation);
            }
            if (track->particle != 0) {
                FUN_003275d0(track->particle, track->record.width / 10.0f);
            }
            mdlEffectSetGeometryPairResource(ribbons, parameters->unk54);
        }
    }
}


// FUN_00333020
void TrackSetPosition(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadA((s32)((EffTrackInstance *)instance)->path, position);
}


// FUN_00333050
void FUN_00333050(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadB((s32)((EffTrackInstance *)instance)->path, position);
}


// FUN_00333080
void TrackSetColor(u8 *instance, u32 color)
{
    u32 particle;

    ((EffTrackInstance *)instance)->packedColor = color;
    particle = ((EffTrackInstance *)instance)->particle;
    if (particle != 0) {
        mdlSetObjectHeaderValue((void *)particle, color);
    }
}


// FUN_003330B0
void TrackSetScale(u8 *instance, f32 scale)
{
    ((EffTrackInstance *)instance)->scale = scale;
    EffEmitterApplyScale((u16 *)((EffTrackInstance *)instance)->path, scale);
}


/* Volatile batch as on the MATCHED twin FUN_00337E10; pragma hoists the
   0xff/0xfe constants into the loop preheader - W295. */
// FUN_003330E0
#pragma opt_loop_invariants on
EffTrackRibbons *FUN_003330e0(u32 count, u32 texture)
{
    int size;
    EffMultipartBlock *model;
    EffTrackRibbons *ribbons;
    u32 index;
    RpMaterial *entry;
    EffMultipartBlock *first;
    EffMultipartBlock *second;

    size = (count & 0xffff) * 2 + 0x1c;
    ribbons = RwMalloc(size, 0x40000);
    memset(ribbons, 0, size);
    ribbons->slots = ribbons->slotTable;
    model = mdlEffectCreateMultipartStripGeometry(count, texture, kEffectGridIndices3x2, 3, 0x48);
    ribbons->ribbon = model;
    model->kind = model->kind & 0xfffb;
    model = FUN_00323e10(count, 1, 6, 8, kEffectFanIndices6, 0x48);
    ribbons->cap = model;
    model->kind = model->kind & 0xfffb;
    for (index = 0; index < (count & 0xffff); index = index + 1) {
        first = ribbons->ribbon;
        if (gEffectTint.a != 0xff) {
            entry = first->materials[index & 0xffff];
            entry->color = gEffectTint;
        } else {
            gEffectTint.a = 0xfe;
            entry = first->materials[index & 0xffff];
            entry->color = gEffectTint;
            gEffectTint.a = 0xff;
        }
        second = ribbons->cap;
        if (gEffectTint.a != 0xff) {
            entry = second->materials[index & 0xffff];
            entry->color = gEffectTint;
        } else {
            gEffectTint.a = 0xfe;
            entry = second->materials[index & 0xffff];
            entry->color = gEffectTint;
            gEffectTint.a = 0xff;
        }
    }
    return ribbons;
}
#pragma opt_loop_invariants off


// FUN_00333300
void mdlEffectSetRibbonMaterialColor(EffTrackRibbons *ribbons, u16 index, RwRGBA *color)
{
    EffMultipartBlock *block;
    RpMaterial *entry;

    block = ribbons->ribbon;
    if (color->a != 0xff) {
        entry = block->materials[index & 0xffff];
        entry->color = *color;
    } else {
        color->a = 0xfe;
        entry = block->materials[index & 0xffff];
        entry->color = *color;
        color->a = 0xff;
    }
    block = ribbons->cap;
    if (color->a != 0xff) {
        entry = block->materials[index & 0xffff];
        entry->color = *color;
    } else {
        color->a = 0xfe;
        entry = block->materials[index & 0xffff];
        entry->color = *color;
        color->a = 0xff;
    }
}


/* Interpolate the four ribbon colours across each row of the ribbon (the first and third towards the second and fourth
 * by the row fraction), repeat the first row down the ribbon, and fill the cap's rows from the first two colours.
 * Ported from the Persona 4 twin (mdlEffectInterpolateRibbonColors at 0x004941F0, found by name).
 * measured: retail rematerialises 1.0f in the loop preheader (`opt_pulloutconstants off`: nd 4 -> 0 over loop
 * invariants alone); the part's vertex count is read as a signed halfword. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_pulloutconstants off
// FUN_00333420
void mdlEffectInterpolateRibbonColors(EffTrackRibbons *ribbons, int *colors)
{
    u32 firstWord;
    u32 secondWord;
    u32 thirdWord;
    u32 fourthWord;
    EffectVuVector first;
    EffectVuVector third;
    EffectVuVector second;
    EffectVuVector fourth;
    EffMultipartBlock *work;
    u32 rowCount;
    u32 vertexCount;
    u32 segmentCount;
    u32 *destination;
    u32 *firstRow;
    f32 fraction;
    f32 fractionStep;
    f32 scale;
    u32 index;
    u32 rowBytes;
    u32 rowIndex;
    RpGeometry *geometry;
    EffMultipartBlock *cap;
    RwRGBA *capColors;
    RwRGBA *nextCapRow;
    u32 capRowIndex;

    work = ribbons->ribbon;
    RpGeometryLock(work->atomic->geometry, 8);
    rowCount = work->partCount;
    vertexCount = (s16)work->vertexCount;
    segmentCount = vertexCount / 3U;
    destination = (u32*)work->atomic->geometry->preLitLum;
    firstRow = destination;
    fractionStep = 1.0f / (f32)segmentCount;
    fraction = 0.0f;
    firstWord = colors[0];
    EFFECT_VU_UNPACK_SCALED_V0_LOADING(firstWord, scale, 0.003921569f);
    effectVuStore10(&first);
    secondWord = colors[1];
    EFFECT_VU_UNPACK_SCALED_V0(secondWord, scale);
    effectVuStore10(&second);
    thirdWord = colors[2];
    EFFECT_VU_UNPACK_SCALED_V0(thirdWord, scale);
    effectVuStore10(&third);
    fourthWord = colors[3];
    EFFECT_VU_UNPACK_SCALED_V0(fourthWord, scale);
    effectVuStore10(&fourth);
    index = 0;
    while (index < segmentCount) {
        f32 inverse;

        effectVuLoad11(&first);
        effectVuLoad10(&third);
        effectVuScale10(fraction);
        inverse = 1.0f - fraction;
        effectVuScale11(inverse);
        __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
        destination[1] = effectVuPackColorBits(0x437F0000U);
        effectVuLoad11(&second);
        effectVuLoad10(&fourth);
        effectVuScale10(fraction);
        effectVuScale11(inverse);
        __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
        destination[0] = effectVuPackColorBits(0x437F0000U);
        ((RwRGBA *)destination)[2] = ((RwRGBA *)destination)[0];
        fraction += fractionStep;
        destination += 3;
        index++;
    }
    rowIndex = 1;
    rowBytes = vertexCount * 4;
    while (rowIndex < rowCount) {
        memcpy(destination, firstRow, rowBytes);
        destination += vertexCount;
        rowIndex++;
    }
    geometry = work->atomic->geometry;
    RpGeometryUnlock(geometry);
    if (work->kind & 4) {
        geometry->lockedSinceLastInst |= 1;
    }
    cap = ribbons->cap;
    RpGeometryLock(cap->atomic->geometry, 8);
    capColors = cap->atomic->geometry->preLitLum;
    ((u32 *)capColors)[0] = colors[0];
    ((u32 *)capColors)[1] = colors[1];
    capColors[2] = capColors[1];
    capColors[3] = capColors[1];
    capColors[4] = capColors[1];
    capColors[5] = capColors[1];
    capColors[6] = capColors[1];
    capColors[7] = capColors[1];
    nextCapRow = capColors + 8;
    capRowIndex = 1;
    while (capRowIndex < rowCount) {
        memcpy(nextCapRow, capColors, 32);
        nextCapRow += 8;
        capRowIndex++;
    }
    geometry = cap->atomic->geometry;
    RpGeometryUnlock(geometry);
    if (cap->kind & 4) {
        geometry->lockedSinceLastInst |= 1;
    }
}
#pragma pop


// FUN_003338B0
void mdlEffectDestroyGeometryPair(EffTrackRibbons *ribbons)
{
    mdlEffectDestroyMultipartGeometry(ribbons->ribbon);
    mdlEffectDestroyMultipartGeometry(ribbons->cap);
    RwFree(ribbons);
}


// FUN_00333900
void mdlEffectSlotSetZero(EffTrackRibbons *ribbons, u16 slotIndex)
{
  u32 index;
  s16 *base;

  index = slotIndex & 0xffff;
  base = ribbons->slots;
  base[index] = 0;

  return;
}


// FUN_00333920
void mdlEffectSlotRelease(EffTrackRibbons *ribbons, u16 slotIndex)
{
  s16 value;
  u32 index;
  s16 *base;

  value = -1;
  index = slotIndex & 0xffff;
  base = ribbons->slots;
  base[index] = value;

  return;

}


// FUN_00333940
s32 mdlEffectSlotIsFree(EffTrackRibbons *ribbons, u16 slotIndex)
{
  u32 index;
  s16 *base;
  s16 value;

  index = slotIndex & 0xffff;
  base = ribbons->slots;
  value = base[index];

  return value == -1;
}


/* measured: FUN_00333970 nd 62 -> 0 with loop invariants on (retail hoists the row-width and scratch
 * address setup out of the row loop); the head row is generated ahead of that loop. The sampled radii at
 * the cap come from the gp words at 1.3f/8198/819c/805c and DAT_007cad94 (read as an integer word;
 * the leading nop is the load-use slot before its VU transfer). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00333970
void FUN_00333970(EffTrackRibbons *ribbons, u16 index, const RwV3d *point, f32 width)
{
    EffectVuVector headTangent;
    EffectVuVector headSide;
    RwV3d *following;
    RwV3d *previous;
    s32 vertexCount;
    u16 shiftedVertex;
    s32 rowCount;
    u32 lastRow;
    s16 *countSlot;
    u32 activeRows;
    RwV3d *row;
    RwV3d *firstRow;
    f32 fraction;
    f32 fractionStep;
    f32 headWidth;
    f32 rotation;
    u16 rowIndex;
    u16 lastActiveRow;
    RwV3d *cap;
    f32 capLength;
    f32 capWidth;

    {
        EffMultipartBlock *ribbon = ribbons->ribbon;
        RwV3d *table;

        vertexCount = ribbon->vertexCount;
        table = ribbon->atomic->geometry->morphTarget->verts;
        row = table + vertexCount * index;
        previous = row + (vertexCount - 5);
        following = row + (vertexCount - 2);
    }
    shiftedVertex = 3;
    while (shiftedVertex < vertexCount) {
        *following = *previous;
        previous -= 3;
        following -= 3;
        shiftedVertex += 3;
    }
    row[1] = *point;
    rowCount = vertexCount / 3 - 1;
    lastRow = (u16)rowCount;
    countSlot = &ribbons->slots[index];
    activeRows = (u16)*countSlot;
    if ((s32)activeRows <= (s32)lastRow) {
        u32 incremented = activeRows + 1;

        activeRows = (u16)incremented;
        *countSlot = (u16)incremented;
    }
    firstRow = row;
    headWidth = 0.0f;
    __asm__ volatile("sqc2 $vf0, 0(%1)" : "=m"(headTangent) : "r"(&headTangent) : "memory");
    __asm__ volatile("sqc2 $vf0, 0(%1)" : "=m"(headSide) : "r"(&headSide) : "memory");
    rowIndex = 0;
    if ((s32)(u16)activeRows > 1) {
        fraction = (f32)(u32)activeRows / (f32)(u32)lastRow;
        fractionStep = fraction / (f32)(u32)activeRows;
        headWidth = width * fraction;
        lastActiveRow = activeRows - 1;
        __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&gEffectVuAxisY), "m"(gEffectVuAxisY) : "$vf10", "memory");
        __asm__ volatile("vmove.xyzw $vf24, $vf10" : : : "$vf24", "memory");
        __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&ribbons->origin), "m"(ribbons->origin) : "$vf11", "memory");
        __asm__ volatile(
            "vmul.xyz $vf2, $vf10, $vf11 \n"
            "vaddy.x $vf2, $vf2, $vf2y \n"
            "vaddz.x $vf2, $vf2, $vf2z \n"
            : : : "$vf2", "memory");
        {
            f32 dot;

            __asm__ volatile("qmfc2.ni %0, $vf2" : "=r"(dot) : : "memory");
            rotation = 1.5707964f * dot;
        }
        gEffectVuResult.lane[0] = row[1].x;
        gEffectVuResult.lane[1] = row[1].y;
        gEffectVuResult.lane[2] = row[1].z;
        __asm__ volatile("lqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "$vf12", "memory");
        gEffectVuResult.lane[0] = row[4].x;
        gEffectVuResult.lane[1] = row[4].y;
        gEffectVuResult.lane[2] = row[4].z;
        __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "$vf10", "memory");
        __asm__ volatile(
            "vsub.xyzw $vf10, $vf10, $vf12 \n"
            "vmul.xyz $vf2, $vf10, $vf10 \n"
            "vmulax.w $ACC, $vf0, $vf2x \n"
            "vmadday.w $ACC, $vf0, $vf2y \n"
            "vmaddz.w $vf2, $vf0, $vf2z \n"
            "vrsqrt $Q, $vf0w, $vf2w \n"
            "vwaitq \n"
            "vmulq.xyz $vf10, $vf10, $Q \n"
            : : : "$vf2", "$vf10", "ACC", "Q", "memory");
        __asm__ volatile("sqc2 $vf10, 0(%1)" : "=m"(headTangent) : "r"(&headTangent) : "memory");
        mdlFileBuildAxisRotation(rotation);
        __asm__ volatile(
            "vmove.xyzw $vf10, $vf24 \n"
            "vmulax.xyzw $ACC, $vf28, $vf10x \n"
            "vmadday.xyzw $ACC, $vf29, $vf10y \n"
            "vmaddz.xyzw $vf10, $vf30, $vf10z \n"
            : : : "$vf10", "ACC", "memory");
        __asm__ volatile("sqc2 $vf10, 0(%1)" : "=m"(headSide) : "r"(&headSide) : "memory");
        {
            f32 rowWidth = width * fraction;

            __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(rowWidth) : "$vf2", "memory");
            __asm__ volatile(
                "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                "vadd.xyzw $vf12, $vf12, $vf10 \n"
                : : : "$vf10", "$vf12", "memory");
        }
        __asm__ volatile("sqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        row[0].x = gEffectVuResult.lane[0];
        row[0].y = gEffectVuResult.lane[1];
        row[0].z = gEffectVuResult.lane[2];
        __asm__ volatile(
            "vsub.xyzw $vf12, $vf12, $vf10 \n"
            "vsub.xyzw $vf12, $vf12, $vf10 \n"
            : : : "$vf12", "memory");
        __asm__ volatile("sqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        row[2].x = gEffectVuResult.lane[0];
        row[2].y = gEffectVuResult.lane[1];
        row[2].z = gEffectVuResult.lane[2];
        fraction = fraction - fractionStep;
        row += 3;
        rowIndex++;
        while (rowIndex < lastActiveRow) {
            gEffectVuResult.lane[0] = row[1].x;
            gEffectVuResult.lane[1] = row[1].y;
            gEffectVuResult.lane[2] = row[1].z;
            __asm__ volatile("lqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "$vf12", "memory");
            gEffectVuResult.lane[0] = row[4].x;
            gEffectVuResult.lane[1] = row[4].y;
            gEffectVuResult.lane[2] = row[4].z;
            __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "$vf10", "memory");
            __asm__ volatile(
                "vsub.xyzw $vf10, $vf10, $vf12 \n"
                "vmul.xyz $vf2, $vf10, $vf10 \n"
                "vmulax.w $ACC, $vf0, $vf2x \n"
                "vmadday.w $ACC, $vf0, $vf2y \n"
                "vmaddz.w $vf2, $vf0, $vf2z \n"
                "vrsqrt $Q, $vf0w, $vf2w \n"
                "vwaitq \n"
                "vmulq.xyz $vf10, $vf10, $Q \n"
                : : : "$vf2", "$vf10", "ACC", "Q", "memory");
            mdlFileBuildAxisRotation(rotation);
            __asm__ volatile(
                "vmove.xyzw $vf10, $vf24 \n"
                "vmulax.xyzw $ACC, $vf28, $vf10x \n"
                "vmadday.xyzw $ACC, $vf29, $vf10y \n"
                "vmaddz.xyzw $vf10, $vf30, $vf10z \n"
                : : : "$vf10", "ACC", "memory");
            {
                f32 rowWidth = width * fraction;

                __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(rowWidth) : "$vf2", "memory");
                __asm__ volatile(
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vadd.xyzw $vf12, $vf12, $vf10 \n"
                    : : : "$vf10", "$vf12", "memory");
            }
            __asm__ volatile("sqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
            row[0].x = gEffectVuResult.lane[0];
            row[0].y = gEffectVuResult.lane[1];
            row[0].z = gEffectVuResult.lane[2];
            __asm__ volatile(
                "vsub.xyzw $vf12, $vf12, $vf10 \n"
                "vsub.xyzw $vf12, $vf12, $vf10 \n"
                : : : "$vf12", "memory");
            __asm__ volatile("sqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
            row[2].x = gEffectVuResult.lane[0];
            row[2].y = gEffectVuResult.lane[1];
            row[2].z = gEffectVuResult.lane[2];
            fraction = fraction - fractionStep;
            row += 3;
            rowIndex++;
        }
    }
    row[0] = row[1];
    row[2] = row[1];
    {
        RwV3d *next = row + 3;

        while (rowIndex < (s32)(u16)lastRow) {
            next[0] = row[0];
            next[1] = row[1];
            next[2] = row[2];
            next += 3;
            rowIndex++;
        }
    }
    {
        EffMultipartBlock *capGeometry = ribbons->cap;
        u32 capVertexCount = capGeometry->vertexCount;
        RwV3d *table = capGeometry->atomic->geometry->morphTarget->verts;
        f32 wide;
        f32 inner;
        f32 blendWide;
        f32 blendInner;

        cap = table + capVertexCount * index;
        cap[0] = firstRow[1];
        cap[1] = firstRow[0];
        cap[7] = firstRow[2];
        __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&headTangent), "m"(headTangent) : "$vf11", "memory");
        __asm__ volatile("vsub.xyz $vf11, $vf0, $vf11" : : : "$vf11", "memory");
        capLength = 2.0f * headWidth;
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(capLength) : "$vf2", "memory");
        __asm__ volatile("vmulx.xyzw $vf11, $vf11, $vf2x" : : : "$vf11", "memory");
        gEffectVuResult.lane[0] = firstRow[1].x;
        gEffectVuResult.lane[1] = firstRow[1].y;
        gEffectVuResult.lane[2] = firstRow[1].z;
        __asm__ volatile("lqc2 $vf12, 0(%0)" : : "r"(&gEffectVuResult) : "$vf12", "memory");
        __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&headSide), "m"(headSide) : "$vf10", "memory");
        wide = 1.3f * headWidth;
        capWidth = wide;
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(capWidth) : "$vf2", "memory");
        __asm__ volatile("vmulx.xyzw $vf10, $vf10, $vf2x" : : : "$vf10", "memory");
        blendWide = gEffectCapBlendWide;
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(blendWide) : "$vf2", "memory");
        __asm__ volatile(
            "vsubx.w $vf3, $vf0, $vf2x \n"
            "vmulax.xyzw $ACC, $vf11, $vf2x \n"
            "vmaddw.xyzw $vf10, $vf10, $vf3w \n"
            "vadd.xyzw $vf10, $vf10, $vf12 \n"
            : : : "$vf3", "$vf10", "ACC", "memory");
        __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        cap[2].x = gEffectVuResult.lane[0];
        cap[2].y = gEffectVuResult.lane[1];
        cap[2].z = gEffectVuResult.lane[2];
        __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&headSide), "m"(headSide) : "$vf10", "memory");
        inner = 1.7f * headWidth;
        capWidth = inner;
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(capWidth) : "$vf2", "memory");
        __asm__ volatile("vmulx.xyzw $vf10, $vf10, $vf2x" : : : "$vf10", "memory");
        blendInner = 0.6666667f;
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(blendInner) : "$vf2", "memory");
        __asm__ volatile(
            "vsubx.w $vf3, $vf0, $vf2x \n"
            "vmulax.xyzw $ACC, $vf11, $vf2x \n"
            "vmaddw.xyzw $vf10, $vf10, $vf3w \n"
            "vadd.xyzw $vf10, $vf10, $vf12 \n"
            : : : "$vf3", "$vf10", "ACC", "memory");
        __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        cap[3].x = gEffectVuResult.lane[0];
        cap[3].y = gEffectVuResult.lane[1];
        cap[3].z = gEffectVuResult.lane[2];
        __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&headSide), "m"(headSide) : "$vf10", "memory");
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(wide) : "$vf2", "memory");
        __asm__ volatile(
            "vmulx.xyzw $vf10, $vf10, $vf2x \n"
            "vsub.xyz $vf10, $vf0, $vf10 \n"
            : : : "$vf10", "memory");
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(blendWide) : "$vf2", "memory");
        __asm__ volatile(
            "vsubx.w $vf3, $vf0, $vf2x \n"
            "vmulax.xyzw $ACC, $vf11, $vf2x \n"
            "vmaddw.xyzw $vf10, $vf10, $vf3w \n"
            "vadd.xyzw $vf10, $vf10, $vf12 \n"
            : : : "$vf3", "$vf10", "ACC", "memory");
        __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        cap[6].x = gEffectVuResult.lane[0];
        cap[6].y = gEffectVuResult.lane[1];
        cap[6].z = gEffectVuResult.lane[2];
        __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(&headSide), "m"(headSide) : "$vf10", "memory");
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(inner) : "$vf2", "memory");
        __asm__ volatile(
            "vmulx.xyzw $vf10, $vf10, $vf2x \n"
            "vsub.xyz $vf10, $vf0, $vf10 \n"
            : : : "$vf10", "memory");
        __asm__ volatile("qmtc2.ni %0, $vf2" : : "r"(blendInner) : "$vf2", "memory");
        __asm__ volatile(
            "vsubx.w $vf3, $vf0, $vf2x \n"
            "vmulax.xyzw $ACC, $vf11, $vf2x \n"
            "vmaddw.xyzw $vf10, $vf10, $vf3w \n"
            "vadd.xyzw $vf10, $vf10, $vf12 \n"
            : : : "$vf3", "$vf10", "ACC", "memory");
        __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        cap[5].x = gEffectVuResult.lane[0];
        cap[5].y = gEffectVuResult.lane[1];
        cap[5].z = gEffectVuResult.lane[2];
        __asm__ volatile("nop 
 qmtc2.ni %0, $vf2" : : "r"(DAT_007cad94) : "$vf2", "memory");
        __asm__ volatile(
            "vmulx.xyzw $vf11, $vf11, $vf2x \n"
            "vadd.xyzw $vf11, $vf11, $vf12 \n"
            : : : "$vf11", "memory");
        __asm__ volatile("sqc2 $vf11, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
        cap[4].x = gEffectVuResult.lane[0];
        cap[4].y = gEffectVuResult.lane[1];
        cap[4].z = gEffectVuResult.lane[2];
    }
}
#pragma pop


// FUN_003341C0


void mdlEffectCopyOriginAndLockGeometry(EffTrackRibbons *ribbons)
{
    mdlEffectCopyCameraOrigin(&ribbons->origin);
    RpGeometryLock(ribbons->ribbon->atomic->geometry, 0xA);
    RpGeometryLock(ribbons->cap->atomic->geometry, 0xA);
}


// FUN_00334220
void mdlEffectUnlockGeometryPair(EffTrackRibbons *ribbons) {
    RpGeometry *firstGeometry;
    RpGeometry *secondGeometry;
    EffMultipartBlock *firstBlock;
    EffMultipartBlock *secondBlock;

    secondBlock = ribbons->cap;
    secondGeometry = secondBlock->atomic->geometry;
    RpGeometryUnlock(secondGeometry);
    if (secondBlock->kind & 4) {
        secondGeometry->lockedSinceLastInst = secondGeometry->lockedSinceLastInst | 1;
    }
    firstBlock = ribbons->ribbon;
    firstGeometry = firstBlock->atomic->geometry;
    RpGeometryUnlock(firstGeometry);
    if (firstBlock->kind & 4) {
        firstGeometry->lockedSinceLastInst = firstGeometry->lockedSinceLastInst | 1;
    }
}


// FUN_003342C0
void mdlEffectSetGeometryPairResource(EffTrackRibbons *ribbons, int value)
{
    FUN_003243d0(ribbons->ribbon);
    FUN_003243d0(ribbons->cap, value);
}


// FUN_00334310
void mdlEffectRandomizeEntryDelays(u8 *instance) {
    u32 entryCount;
    u8 *entry;
    u32 entryIndex;

    entry = *((MdlEffectDelayedObject *)instance)->entries;
    entryCount = ((MdlEffectDelayParameters *)((MdlEffectDelayedObject *)instance)->parameters)->entryCount;
    entryIndex = 0;
    while (entryIndex < entryCount) {
        ((MdlEffectDelayedEntry *)entry)->age = -1 - (effMiscRand(0) & 3);
        entryIndex += 1;
        entry += 0x10;
    }
}


/* Triangle indices for the quads between two five-vertex thunder rows. */
static const u16 sThunderStripIndices[24] = {
    0, 1, 6, 0, 6, 5,
    1, 2, 7, 1, 7, 6,
    2, 3, 8, 2, 8, 7,
    3, 4, 9, 3, 9, 8,
};

/* The strip writes the first three colours as packed words, then mirrors the
 * two outer colours with RenderWare's bytewise RGBA copy. */
typedef struct ThunderPrelightRow {
    u32 outer, inner, center;
    RwRGBA mirroredInner, mirroredOuter;
} ThunderPrelightRow;

typedef char ThunderPrelightRowSize[(sizeof(ThunderPrelightRow) == 0x14) ? 1 : -1];

/* measured: loop invariants hoist the fade and alpha conversion setup (nd 665 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00334390
void *FUN_00334390(EffThunderParameters *params)
{
    const u32 copies = params->copies;
    EffThunderList *list;
    EffThunderBolt *bolt;
    u32 center, inner, outer;
    u32 centerRgb, innerRgb, outerRgb;
    u32 centerAlpha, innerAlpha, outerAlpha;
    f32 segments;
    s32 fadeStart, fadeEnd;
    u32 copy;

    list = RwMalloc(sizeof(*list) + copies * sizeof(*bolt), 0x40000);
    list->entries = (u8 *)(list + 1);
    if (params->segments < 3) {
        params->segments = 3;
    }
    center = params->centerColor;
    centerRgb = ((center) & 0xffffffU);
    inner = params->innerColor;
    innerRgb = ((inner) & 0xffffffU);
    outer = params->outerColor;
    outerRgb = ((outer) & 0xffffffU);
    centerAlpha = center >> 24;
    innerAlpha = inner >> 24;
    outerAlpha = outer >> 24;
    bolt = (EffThunderBolt *)list->entries;
    segments = (f32)((s32)params->segments + 1);
    fadeStart = (s32)(params->fadeStart * segments);
    fadeEnd = (s32)(params->fadeEnd * segments);
    for (copy = 0; copy < copies;) {
        EffGeometryBlock *block;
        s32 rowCount;
        u32 i;
        ThunderPrelightRow *row;

        block = mdlEffectCreateStripGeometry((u16)params->segments, sThunderStripIndices, 5, 0x48);
        bolt->geometry = block;
        rowCount = block->vertexCount / 5;
        row = (ThunderPrelightRow *)block->atomic->geometry->preLitLum;
        for (i = 0; i < (u32)rowCount; ) {
            f32 envelope;

            if (i < (u32)fadeStart) {
                envelope = (f32)i / (f32)fadeStart;
            } else if (i > (u32)fadeEnd) {
                envelope = (f32)(rowCount - i) / (f32)(u32)(rowCount - fadeEnd);
            } else {
                envelope = 1.0f;
            }
            row->outer = outerRgb | (u32)((f32)outerAlpha * envelope) << 24;
            row->inner = innerRgb | (u32)((f32)innerAlpha * envelope) << 24;
            row->center = centerRgb | (u32)((f32)centerAlpha * envelope) << 24;
            row->mirroredInner = *(const RwRGBA *)&row->inner;
            row->mirroredOuter = *(const RwRGBA *)&row->outer;
            i++;
            row++;
        }
        bolt->age = -1 - copy * 4;
        bolt->baseAngle = 0.0f;
        copy++;
        bolt++;
    }
    return list;
}
#pragma pop


// FUN_00334820
void ThunderGeometryDestroy(u8 *effect)
{
    u8 *block;
    EffThunderBolt *bolt;
    u32 copyCount;
    u32 copyIndex;

    block = ((EffThunderInstance *)effect)->work;
    bolt = (EffThunderBolt *)((EffThunderList *)block)->entries;
    copyCount = ((EffThunderParameters *)((EffThunderInstance *)effect)->parameters)->copies;
    copyIndex = 0;
    while (copyIndex < copyCount)
    {
        GeometryBlockDestroy(bolt->geometry);
        copyIndex++;
        bolt++;
    }
    RwFree(block);
}


/* Rebuild a live thunder bolt strip: the first row spreads across the travel direction, every further row follows a
 * sine-wave heading whose axis-angle turn is jittered; the five columns accumulate a tangent drift. Ported from the
 * Persona 4 twin (found by name in effPolygonThunder.c).
 * measured: ThunderBoltUpdateStrip nd 946 -> 12 with loop invariants on (retail hoists the scratch-quad and vertex
 * addresses out of the row loops), then 12 -> 0 with effMiscAxisAngleVU taking the angle first (retail sets $f12
 * before $a0) and the three sums of the next heading written as running additions. The 3.1415927f literal is
 * retail's pooled pi (gp-0x7E98), loaded twice because the phase step is computed after the first use. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003348B0
void ThunderBoltUpdateStrip(u8 *effect)
{
    f32 drift[5];
    f32 widths[5];
    EffectVuVector forward;
    EffectVuVector up;
    EffectVuVector axis;
    f32 segmentLength;
    f32 segmentScale;
    f32 phase;
    f32 wave;
    f32 amplitude;
    f32 previous;
    f32 angle;
    f32 jitter;
    f32 offset;
    f32 length;
    f32 negone;
    f32 zero;
    f32 phaseStep;
    f32 shift;
    f32 base;
    f32 lengthScale;
    f32 lengthSpread;
    f32 hypot;
    f32 one;
    f32 twoPi;
    f32 waveRange;
    f32 waveBase;
    f32 jitterRange;
    f32 jitterBase;
    f32 half;
    f32 next;
    f32 nextAngle;
    EffThunderParameters *parameters;
    EffThunderBolt *boltEntry;
    EffThunderList *block;
    u32 state;
    s32 copyIndex;
    s32 copyCount;
    s32 respawnRange;
    EffGeometryBlock *geometryBlock;
    s32 rowIndex;
    RwV3d *vertices;
    s32 rowCount;
    s32 columnIndex;
    s32 nextColumnIndex;
    u32 lastFrame;
    u32 frame;

    block = (EffThunderList *)((EffThunderInstance *)effect)->work;
    parameters = ((EffThunderInstance *)effect)->parameters;
    boltEntry = (EffThunderBolt *)block->entries;
    lastFrame = parameters->duration;
    frame = ((EffThunderInstance *)effect)->age;
    if (lastFrame < frame && lastFrame != 0) {
        return;
    }
    copyCount = parameters->copies;
    respawnRange = parameters->respawnRange;
    lengthScale = parameters->lengthScale;
    lengthSpread = parameters->lengthSpread;
    segmentScale = (f32)parameters->segments;
    segmentLength = parameters->length / segmentScale;
    twoPi = 3.1415927f;
    phaseStep = (3.1415927f * (f32)parameters->waves) / segmentScale;
    amplitude = parameters->amplitude;
    if (segmentLength <= 0.0f) {
        return;
    }
    mdlEffectCopyCameraOrigin(&up);
    effectVuLoad10(&((EffThunderInstance *)effect)->rotation);
    FUN_00357e30();
    effectVuLoad10(&gEffectVuAxisY);
    __asm__ volatile(
        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
        "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
    effectVuStore10(&forward);
    jitter = gEffectJitterAngle;
    zero = 0.0f;
    widths[0] = 0.0f;
    widths[1] = parameters->outerWidth;
    widths[2] = widths[1] + parameters->innerWidth;
    widths[3] = widths[2] + parameters->innerWidth;
    widths[4] = widths[3] + widths[1];
    copyIndex = 0;
    one = 1.0f;
    negone = -1.0f;
    waveRange = gBtlCameraWideRadiusScale;
    waveBase = 0.100000024f;
    jitterRange = 0.75f;
    jitterBase = 0.25f;
    half = 0.5f;
    for (; copyIndex < copyCount; copyIndex++, boltEntry++) {
        if (boltEntry->age == -1) {
            boltEntry->color = -1;
        } else {
            length = (lengthScale * ((one - lengthSpread) + lengthSpread * effMiscRandFloat(0))) / segmentScale;
            base = boltEntry->baseAngle;
            if ((effMiscRand(0) & 1) != 0) {
                length = length * negone;
            }
            offset = length;
            state = boltEntry->color;
            if ((state & 0xFF000000) > 0x40000000U) {
                boltEntry->color = state + 0xC0000000;
            } else {
                boltEntry->age = -1;
                if (respawnRange > 0) {
                    boltEntry->age = boltEntry->age - effMiscRand(0) % respawnRange;
                }
                continue;
            }
            geometryBlock = boltEntry->geometry;
            rowCount = geometryBlock->vertexCount / 5;
            RpGeometryLock(geometryBlock->atomic->geometry, 2);
            vertices = geometryBlock->atomic->geometry->morphTarget->verts;
            if ((effMiscRand(0) & 1) != 0) {
                amplitude = amplitude * negone;
            }
            phase = twoPi * effMiscRandFloat(0);
            wave = amplitude * (waveBase + waveRange * effMiscRandFloat(0));
            angle = wave * sinf(phase);
            phase += phaseStep;
            previous = wave * sinf(phase);
            {
                f32 rise = previous - angle;
                f32 inner;
                f32 outer;

                angle = FUN_0052ea00(rise / sqrtf(rise * rise + segmentLength * segmentLength));
                inner = parameters->innerWidth;
                outer = inner + parameters->outerWidth;
                angle = angle + base;
                effectVuLoad10(&forward);
                effectVuLoad11(&up);
                __asm__ volatile(
                    "vopmula.xyz $ACC, $vf10, $vf11\n"
                    "vopmsub.xyz $vf10, $vf11, $vf10\n"
                    "vmul.xyz $vf2, $vf10, $vf10\n"
                    "vmulax.w $ACC, $vf0, $vf2x\n"
                    "vmadday.w $ACC, $vf0, $vf2y\n"
                    "vmaddz.w $vf2, $vf0, $vf2z\n"
                    "vrsqrt $Q, $vf0w, $vf2w\n"
                    "vwaitq\n"
                    "vmulq.xyz $vf10, $vf10, $Q\n"
                    "vmove.xyzw $vf12, $vf10\n" : : : "$vf2", "$vf10", "$vf12");
                effectVuLoad11(&forward);
                __asm__ volatile(
                    "vopmula.xyz $ACC, $vf10, $vf11\n"
                    "vopmsub.xyz $vf10, $vf11, $vf10\n" : : : "$vf10");
                effectVuStore10(&axis);
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vmove.xyzw $vf11, $vf12\n" : : : "$vf10", "$vf11");
                effectVuScale10(outer);
                effectVuStore10(&gEffectVuResult);
                vertices[0].x = gEffectVuResult.lane[0];
                vertices[0].y = gEffectVuResult.lane[1];
                vertices[0].z = gEffectVuResult.lane[2];
                __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10");
                effectVuStore10(&gEffectVuResult);
                vertices[4].x = gEffectVuResult.lane[0];
                vertices[4].y = gEffectVuResult.lane[1];
                vertices[4].z = gEffectVuResult.lane[2];
                effectVuScale11(inner);
                effectVuStore11(&gEffectVuResult);
                vertices[1].x = gEffectVuResult.lane[0];
                vertices[1].y = gEffectVuResult.lane[1];
                vertices[1].z = gEffectVuResult.lane[2];
                __asm__ volatile("vsub.xyz $vf11, $vf0, $vf11" : : : "$vf11");
                effectVuStore11(&gEffectVuResult);
                vertices[3].x = gEffectVuResult.lane[0];
                vertices[3].y = gEffectVuResult.lane[1];
                vertices[3].z = gEffectVuResult.lane[2];
                vertices[2].x = zero;
                vertices[2].y = zero;
                vertices[2].z = zero;
                __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                effectVuScale11(previous);
            }
            for (columnIndex = 0; columnIndex < 5; columnIndex++) {
                RwV3d *vertex = &vertices[columnIndex];

                gEffectVuResult.lane[0] = vertex->x;
                gEffectVuResult.lane[1] = vertex->y;
                gEffectVuResult.lane[2] = vertex->z;
                effectVuLoad10(&gEffectVuResult);
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(&gEffectVuResult);
                vertex->x = gEffectVuResult.lane[0];
                vertex->y = gEffectVuResult.lane[1];
                vertex->z = gEffectVuResult.lane[2];
                drift[columnIndex] = zero;
            }
            vertices += 5;
            for (rowIndex = 1; rowIndex < rowCount; rowIndex++, vertices += 5) {
                f32 slope;

                shift = jitter * (jitterBase + jitterRange * effMiscRandFloat(0));
                if ((effMiscRand(0) & 1) != 0) {
                    jitter = jitter * negone;
                }
                phase += phaseStep;
                if (!(phase < twoPi)) {
                    phase -= twoPi;
                    amplitude = amplitude * negone;
                    wave = amplitude * (waveBase + waveRange * effMiscRandFloat(0));
                }
                next = wave * sinf(phase);
                {
                    f32 rise = next - previous;

                    hypot = sqrtf(rise * rise + segmentLength * segmentLength);
                    nextAngle = FUN_0052ea00(rise / hypot);
                    nextAngle += shift + offset;
                    nextAngle += base;
                }
                effMiscAxisAngleVU(angle, &axis);
                effectVuLoad10(&forward);
                __asm__ volatile(
                    "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                    "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                    "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
                previous = half * (nextAngle - angle);
                angle = sinf(previous);
                slope = angle / cosf(previous);
                previous = next;
                angle = nextAngle;
                offset += length;
                __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
                for (nextColumnIndex = 0; nextColumnIndex < 5; nextColumnIndex++) {
                    RwV3d *vertex;
                    f32 step = slope * widths[nextColumnIndex];

                    drift[nextColumnIndex] = drift[nextColumnIndex] + step;
                    __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                    vertex = &vertices[nextColumnIndex];
                    gEffectVuResult.lane[0] = vertex[-5].x;
                    gEffectVuResult.lane[1] = vertex[-5].y;
                    gEffectVuResult.lane[2] = vertex[-5].z;
                    effectVuLoad10(&gEffectVuResult);
                    effectVuScale11(hypot + drift[nextColumnIndex]);
                    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertex->x = gEffectVuResult.lane[0];
                    vertex->y = gEffectVuResult.lane[1];
                    vertex->z = gEffectVuResult.lane[2];
                    drift[nextColumnIndex] = step;
                }
            }
            {
                RpGeometry *geometry = geometryBlock->atomic->geometry;

                RpGeometryUnlock(geometry);
                if ((geometryBlock->kind & 4) != 0) {
                    geometry->lockedSinceLastInst |= 1;
                }
            }
        }
        boltEntry->age = boltEntry->age + 1;
    }
}
#pragma pop



// W408 measurement: splitting the VU asm block around `inv255 = gColorByteScale` fixes the load order (nd19 -> nd12; object 612/624 unchanged).
// Negative probes: direct global input regressed to nd224; volatile-cast load stayed nd19; pointer-cast with the split also stayed nd12.
// The remaining six rows are the same register-colouring family as FUN_003377f0 (nd43), a confirmed b210 floor; this is a LOAD-ORDER fix, not a register fix.
// FUN_00335180
void ThunderBoltWriteRows(EffThunderInstance *effect)
{
    RwRGBA tint;
    EffectVuVector tintVector;
    RwMatrix matrix;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    u32 boltColor;
    f32 normalization;
    s32 copies;
    s32 age;
    s32 duration;
    EffThunderList *list = (EffThunderList *)effect->work;
    EffThunderParameters *params = effect->parameters;
    EffThunderBolt *bolt = (EffThunderBolt *)list->entries;
    s32 copyIndex;
    EffGeometryBlock *geometry;

    age = effect->age;
    duration = params->duration;
    if (duration >= age || duration == 0) {
        copies = params->copies;
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, age, duration);
        parentColor = effect->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0_LOADING(parentColor, normalization, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, normalization);
        effectVuMultiply10By11();
        effectVuStore10(&tintVector);
        GeometryMatrixBuild(&matrix, effect, 0, effect->scale);
        copyIndex = 0;
        while (copyIndex < copies) {
            if (bolt->age > 0) {
                geometry = bolt->geometry;
                RwFrameTransform((RwFrame *)geometry->frame, &matrix, 0);
                boltColor = bolt->color;
                EFFECT_VU_UNPACK_SCALED_V0(boltColor, normalization);
                effectVuLoad11(&tintVector);
                effectVuMultiply10By11();
                *(u32 *)&tint = effectVuPackColorViaSlotV0();
                if (tint.a != 255) {
                    ((RpMaterial *)geometry->material)->color = tint;
                } else {
                    tint.a = 254;
                    ((RpMaterial *)geometry->material)->color = tint;
                    tint.a = 255;
                }
                if (params->visible != 0) {
                    geometry->kind |= 1;
                } else {
                    geometry->kind &= ~1;
                }
                FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
            }
            copyIndex++;
            bolt++;
        }
    }
}


// FUN_003353F0
void ThunderBoltInitFade(u8 *effect)
{
    u8 *block;
    u8 *parameters;
    u32 *boltWords;
    s32 durationOrCopies;
    f32 spread;
    f32 startRadius;
    u32 copyIndex;

    block = ((EffThunderInstance *)effect)->work;
    parameters = (u8 *)((EffThunderInstance *)effect)->parameters;
    boltWords = *(u32 **)block;
    durationOrCopies = ((EffThunderParameters *)parameters)->duration;
    spread = ((EffThunderOrbitParameters *)parameters)->startRadiusSpread;
    startRadius = ((EffThunderOrbitParameters *)parameters)->startRadius * (spread * effMiscRandFloat(0) + (1.0f - spread));
    if (durationOrCopies > 0)
    {
        f32 endSpread = ((EffThunderOrbitParameters *)parameters)->endRadiusSpread;
        f32 endRadius = ((EffThunderOrbitParameters *)parameters)->endRadius * (endSpread * effMiscRandFloat(0) + (1.0f - endSpread));
        ((EffThunderOrbitList *)block)->radius = startRadius;
        ((EffThunderOrbitList *)block)->radiusStep = (endRadius - startRadius) / (f32)durationOrCopies;
    }
    else
    {
        ((EffThunderOrbitList *)block)->radius = startRadius;
        ((EffThunderOrbitList *)block)->radiusStep = 0.0f;
    }
    durationOrCopies = ((EffThunderParameters *)parameters)->copies;
    copyIndex = 0;
    while (copyIndex < (u32)durationOrCopies)
    {
        boltWords[5] = -1 - (effMiscRand(0) & 7);
        copyIndex++;
        boltWords += 0xC;
    }
}


/* measured: loop invariants hoist the fade and alpha conversion setup (nd 657 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00335540
void *FUN_00335540(EffThunderParameters *params)
{
    const u32 copies = params->copies;
    EffThunderOrbitList *list;
    EffThunderOrbitBolt *bolt;
    u32 center, inner, outer;
    u32 centerRgb, innerRgb, outerRgb;
    u32 centerAlpha, innerAlpha, outerAlpha;
    f32 segments;
    s32 fadeStart, fadeEnd;
    u32 copy;

    list = RwMalloc(sizeof(*list) + copies * sizeof(*bolt), 0x40000);
    list->entries = (u8 *)(list + 1);
    list->allocation = list;
    if (params->segments < 3) {
        params->segments = 3;
    }
    center = params->centerColor;
    centerRgb = ((center) & 0xffffffU);
    inner = params->innerColor;
    innerRgb = ((inner) & 0xffffffU);
    outer = params->outerColor;
    outerRgb = ((outer) & 0xffffffU);
    centerAlpha = center >> 24;
    innerAlpha = inner >> 24;
    outerAlpha = outer >> 24;
    bolt = (EffThunderOrbitBolt *)list->entries;
    segments = (f32)((s32)params->segments + 1);
    fadeStart = (s32)(params->fadeStart * segments);
    fadeEnd = (s32)(params->fadeEnd * segments);
    for (copy = 0; copy < copies;) {
        EffGeometryBlock *block;
        s32 rowCount;
        u32 i;
        ThunderPrelightRow *row;

        block = mdlEffectCreateStripGeometry((u16)params->segments, sThunderStripIndices, 5, 0x48);
        bolt->geometry = block;
        rowCount = block->vertexCount / 5;
        row = (ThunderPrelightRow *)block->atomic->geometry->preLitLum;
        for (i = 0; i < (u32)rowCount; ) {
            f32 envelope;

            if (i < (u32)fadeStart) {
                envelope = (f32)i / (f32)fadeStart;
            } else if (i > (u32)fadeEnd) {
                envelope = (f32)(rowCount - i) / (f32)(u32)(rowCount - fadeEnd);
            } else {
                envelope = 1.0f;
            }
            row->outer = outerRgb | (u32)((f32)outerAlpha * envelope) << 24;
            row->inner = innerRgb | (u32)((f32)innerAlpha * envelope) << 24;
            row->center = centerRgb | (u32)((f32)centerAlpha * envelope) << 24;
            row->mirroredInner = *(const RwRGBA *)&row->inner;
            row->mirroredOuter = *(const RwRGBA *)&row->outer;
            i++;
            row++;
        }
        bolt->age = -1 - copy * 4;
        copy++;
        bolt++;
    }
    return list;
}
#pragma pop


// FUN_003359E0
void ThunderPaddedGeometryDestroy(u8 *effect)
{
    u8 *block;
    EffThunderOrbitBolt *bolt;
    u32 copyCount;
    u32 copyIndex;

    block = ((EffThunderInstance *)effect)->work;
    bolt = (EffThunderOrbitBolt *)((EffThunderList *)block)->entries;
    copyCount = ((EffThunderParameters *)((EffThunderInstance *)effect)->parameters)->copies;
    copyIndex = 0;
    while (copyIndex < copyCount)
    {
        GeometryBlockDestroy(bolt->geometry);
        copyIndex++;
        bolt++;
    }
    RwFree(((EffThunderOrbitList *)block)->allocation);
}


/* Update an orbiting thunder bolt: a bolt in the spawn state draws its orbit tilt, yaw and speed and places its anchor
 * through the VU0 rotation matrix; a live bolt advances along the orbit and rebuilds its five-column strip, each row
 * turned by a jittered axis-angle about the heading and a drop about the side vector. Ported from the Persona 4 twin
 * (found by name in effPolygonThunder.c).
 * measured: ThunderOrbitBoltUpdateStrip nd 0 with loop invariants on (retail hoists the scratch-quad and vertex
 * addresses out of the row loops). The 3.1415927f literals are retail's pooled pi (gp-0x7E98), loaded again for the
 * phase step because it is computed before the first use of the variable. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00335A70
void ThunderOrbitBoltUpdateStrip(u8 *effect)
{
    f32 drift[5];
    f32 widths[5];
    EffectVuVector delta;
    EffectVuVector heading;
    EffectVuVector side;
    EffectVuVector up;
    EffectVuVector point;
    EffectVuVector position;
    EffectVuVector step;
    f32 segmentLength;
    f32 phase;
    f32 wave;
    f32 amplitude;
    f32 previous;
    f32 angle;
    f32 jitter;
    f32 radius;
    f32 zero;
    f32 half;
    f32 two;
    f32 twoPi;
    f32 outer;
    f32 inner;
    f32 phaseStep;
    f32 shift;
    f32 spin;
    f32 dropScale;
    f32 drop;
    f32 stepLength;
    f32 one;
    f32 tilt;
    f32 negone;
    f32 waveRange;
    f32 waveBase;
    f32 dropRange;
    f32 dropBase;
    f32 jitterRange;
    f32 jitterBase;
    f32 orbit;
    f32 next;
    f32 nextAngle;
    EffThunderOrbitParameters *parameters;
    EffThunderOrbitBolt *boltEntry;
    EffThunderOrbitList *block;
    u32 state;
    s32 copyIndex;
    s32 copyCount;
    s32 respawnRange;
    EffGeometryBlock *geometryBlock;
    s32 rowIndex;
    RwV3d *vertices;
    s32 rowCount;
    s32 columnIndex;
    s32 nextColumnIndex;
    u8 mode;
    u32 lastFrame;
    u32 frame;

    block = (EffThunderOrbitList *)((EffThunderInstance *)effect)->work;
    parameters = (EffThunderOrbitParameters *)((EffThunderInstance *)effect)->parameters;
    boltEntry = (EffThunderOrbitBolt *)block->entries;
    lastFrame = parameters->base.duration;
    frame = ((EffThunderInstance *)effect)->age;
    if (lastFrame < frame && lastFrame != 0) {
        return;
    }
    copyCount = parameters->base.copies;
    respawnRange = parameters->base.respawnRange;
    {
        f32 segmentScale = (f32)parameters->base.segments;

        segmentLength = parameters->base.length / segmentScale;
        phaseStep = (3.1415927f * (f32)parameters->base.waves) / segmentScale;
    }
    amplitude = parameters->base.amplitude;
    spin = parameters->orbitAcceleration;
    mode = parameters->orbitMode;
    if (segmentLength <= 0.0f) {
        return;
    }
    mdlEffectCopyCameraOrigin(&up);
    jitter = 0.34906584f;
    dropScale = -(0.08726646f * (segmentLength / 10.0f));
    zero = 0.0f;
    widths[0] = 0.0f;
    widths[1] = parameters->base.outerWidth;
    widths[2] = widths[1] + parameters->base.innerWidth;
    widths[3] = widths[2] + parameters->base.innerWidth;
    widths[4] = widths[3] + widths[1];
    one = 1.0f;
    delta.lane[3] = 1.0f;
    point.lane[3] = 1.0f;
    radius = block->radius;
    block->radius = radius + block->radiusStep;
    copyIndex = 0;
    half = 0.5f;
    two = 2.0f;
    twoPi = 3.1415927f;
    tilt = 0.7853982f;
    negone = -1.0f;
    waveRange = 0.95f;
    waveBase = 0.050000012f;
    dropRange = 0.7f;
    dropBase = 0.3f;
    jitterRange = 0.75f;
    jitterBase = 0.25f;
    for (; copyIndex < copyCount; copyIndex++, boltEntry++) {
        if (boltEntry->age == -1) {
            f32 spread = parameters->orbitSpeedSpread;

            boltEntry->speed = parameters->orbitSpeed * ((one - spread) + spread * effMiscRandFloat(0));
            boltEntry->angle = zero;
            if (mode == 0) {
                boltEntry->tilt = twoPi * (two * (effMiscRandFloat(0) - half));
                boltEntry->height = zero;
            } else {
                boltEntry->tilt = tilt * (two * (effMiscRandFloat(0) - half));
                boltEntry->height = parameters->heightRange * effMiscRandFloat(0);
            }
            boltEntry->yaw = twoPi * (two * (effMiscRandFloat(0) - half));
            effMiscRotateXVU(boltEntry->tilt);
            effMiscRotateYVU(boltEntry->yaw);
            effMiscCombineRotationVU();
            angle = boltEntry->angle;
            point.lane[0] = radius * cosf(angle);
            point.lane[1] = zero;
            point.lane[2] = radius * sinf(angle);
            effectVuLoad10(&point);
            __asm__ volatile(
                "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
            effectVuStore10(&point);
            boltEntry->previousPosition[0] = point.lane[0];
            boltEntry->previousPosition[1] = point.lane[1];
            boltEntry->previousPosition[2] = point.lane[2];
            boltEntry->color = -1;
        } else {
            state = boltEntry->color;
            if ((state & 0xFF000000) > 0x40000000U) {
                boltEntry->color = state + 0xC0000000;
            } else {
                boltEntry->age = -1;
                if (respawnRange > 0) {
                    boltEntry->age = boltEntry->age - effMiscRand(0) % respawnRange;
                }
                continue;
            }
            geometryBlock = boltEntry->geometry;
            rowCount = geometryBlock->vertexCount / 5;
            RpGeometryLock(geometryBlock->atomic->geometry, 2);
            vertices = geometryBlock->atomic->geometry->morphTarget->verts;
            if ((effMiscRand(0) & 1) != 0) {
                amplitude = amplitude * negone;
            }
            phase = twoPi * effMiscRandFloat(0);
            wave = amplitude * (waveBase + waveRange * effMiscRandFloat(0));
            angle = wave * sinf(phase);
            phase += phaseStep;
            previous = wave * sinf(phase);
            {
                f32 rise = previous - angle;
                f32 tilted = FUN_0052ea00(rise / sqrtf(rise * rise + segmentLength * segmentLength));

                inner = parameters->base.innerWidth;
                outer = inner + parameters->base.outerWidth;
                angle = tilted;
            }
            drop = dropScale * (dropBase + dropRange * effMiscRandFloat(0));
            {
                f32 t = (f32)(boltEntry->age + 1);

                orbit = t * (boltEntry->speed + half * (spin * t));
                orbit += boltEntry->angle;
            }
            effMiscRotateXVU(boltEntry->tilt);
            effMiscRotateYVU(boltEntry->yaw);
            effMiscCombineRotationVU();
            point.lane[0] = radius * cosf(orbit);
            point.lane[1] = zero;
            point.lane[2] = radius * sinf(orbit);
            effectVuLoad10(&point);
            __asm__ volatile(
                "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
            effectVuStore10(&point);
            effectVuStore10(&position);
            __asm__ volatile(
                "vmul.xyz $vf2, $vf10, $vf10\n"
                "vmulax.w $ACC, $vf0, $vf2x\n"
                "vmadday.w $ACC, $vf0, $vf2y\n"
                "vmaddz.w $vf2, $vf0, $vf2z\n"
                "vrsqrt $Q, $vf0w, $vf2w\n"
                "vwaitq\n"
                "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
            effectVuStore10(&heading);
            delta.lane[0] = position.lane[0] - boltEntry->previousPosition[0];
            delta.lane[1] = position.lane[1] - boltEntry->previousPosition[1];
            delta.lane[2] = position.lane[2] - boltEntry->previousPosition[2];
            effectVuLoad10(&delta);
            __asm__ volatile(
                "vmul.xyz $vf2, $vf10, $vf10\n"
                "vmulax.w $ACC, $vf0, $vf2x\n"
                "vmadday.w $ACC, $vf0, $vf2y\n"
                "vmaddz.w $vf2, $vf0, $vf2z\n"
                "vrsqrt $Q, $vf0w, $vf2w\n"
                "vwaitq\n"
                "vmulq.xyz $vf10, $vf10, $Q\n"
                "vmove.xyzw $vf12, $vf10\n" : : : "$vf2", "$vf10", "$vf12");
            effectVuLoad11(&heading);
            effectVuStore10(&delta);
            __asm__ volatile(
                "vopmula.xyz $ACC, $vf10, $vf11\n"
                "vopmsub.xyz $vf10, $vf11, $vf10\n" : : : "$vf10");
            effectVuStore10(&side);
            effectVuLoad11(&up);
            __asm__ volatile(
                "vmove.xyzw $vf10, $vf12\n"
                "vopmula.xyz $ACC, $vf10, $vf11\n"
                "vopmsub.xyz $vf10, $vf11, $vf10\n"
                "vmul.xyz $vf2, $vf10, $vf10\n"
                "vmulax.w $ACC, $vf0, $vf2x\n"
                "vmadday.w $ACC, $vf0, $vf2y\n"
                "vmaddz.w $vf2, $vf0, $vf2z\n"
                "vrsqrt $Q, $vf0w, $vf2w\n"
                "vwaitq\n"
                "vmulq.xyz $vf10, $vf10, $Q\n"
                "vmove.xyzw $vf12, $vf10\n"
                "vmove.xyzw $vf11, $vf10\n" : : : "$vf2", "$vf10", "$vf11", "$vf12");
            effectVuScale10(outer);
            effectVuStore10(&gEffectVuResult);
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10");
            effectVuStore10(&gEffectVuResult);
            vertices[4].x = gEffectVuResult.lane[0];
            vertices[4].y = gEffectVuResult.lane[1];
            vertices[4].z = gEffectVuResult.lane[2];
            effectVuScale11(inner);
            effectVuStore11(&gEffectVuResult);
            vertices[1].x = gEffectVuResult.lane[0];
            vertices[1].y = gEffectVuResult.lane[1];
            vertices[1].z = gEffectVuResult.lane[2];
            __asm__ volatile("vsub.xyz $vf11, $vf0, $vf11" : : : "$vf11");
            effectVuStore11(&gEffectVuResult);
            vertices[3].x = gEffectVuResult.lane[0];
            vertices[3].y = gEffectVuResult.lane[1];
            vertices[3].z = gEffectVuResult.lane[2];
            vertices[2].x = zero;
            vertices[2].y = zero;
            vertices[2].z = zero;
            point.lane[1] = point.lane[1] + boltEntry->height;
            effectVuLoad11(&point);
            for (columnIndex = 0; columnIndex < 5; columnIndex++) {
                RwV3d *vertex = &vertices[columnIndex];

                gEffectVuResult.lane[0] = vertex->x;
                gEffectVuResult.lane[1] = vertex->y;
                gEffectVuResult.lane[2] = vertex->z;
                effectVuLoad10(&gEffectVuResult);
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(&gEffectVuResult);
                vertex->x = gEffectVuResult.lane[0];
                vertex->y = gEffectVuResult.lane[1];
                vertex->z = gEffectVuResult.lane[2];
                drift[columnIndex] = zero;
            }
            vertices += 5;
            boltEntry->previousPosition[0] = position.lane[0];
            boltEntry->previousPosition[1] = position.lane[1];
            boltEntry->previousPosition[2] = position.lane[2];
            for (rowIndex = 1; rowIndex < rowCount; rowIndex++, vertices += 5) {
                f32 slope;

                shift = jitter * (jitterBase + jitterRange * effMiscRandFloat(0));
                if ((effMiscRand(0) & 1) != 0) {
                    jitter = jitter * negone;
                }
                phase += phaseStep;
                if (!(phase < twoPi)) {
                    phase -= twoPi;
                    amplitude = amplitude * negone;
                    wave = amplitude * (waveBase + waveRange * effMiscRandFloat(0));
                    drop = dropScale * (dropBase + dropRange * effMiscRandFloat(0));
                }
                next = wave * sinf(phase);
                {
                    f32 rise = next - previous;

                    nextAngle = FUN_0052ea00(rise / sqrtf(rise * rise + segmentLength * segmentLength));
                    nextAngle += shift;
                }
                effMiscAxisAngleVU(angle, &heading);
                effectVuLoad10(&delta);
                __asm__ volatile(
                    "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                    "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                    "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
                effectVuStore10(&step);
                effMiscAxisAngleVU(drop, &side);
                effectVuLoad10(&delta);
                __asm__ volatile(
                    "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                    "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                    "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
                effectVuStore10(&delta);
                effectVuLoad10(&position);
                __asm__ volatile(
                    "vmove.xyzw $vf11, $vf10\n"
                    "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                    "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                    "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10", "$vf11");
                effectVuStore10(&position);
                EFFECT_VU_SUB_LENGTH3_V0(stepLength);
                slope = atanf(half * (nextAngle - angle));
                previous = next;
                angle = nextAngle;
                effectVuLoad12(&step);
                for (nextColumnIndex = 0; nextColumnIndex < 5; nextColumnIndex++) {
                    RwV3d *vertex;
                    f32 offset = slope * widths[nextColumnIndex];

                    drift[nextColumnIndex] = drift[nextColumnIndex] + offset;
                    __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
                    vertex = &vertices[nextColumnIndex];
                    gEffectVuResult.lane[0] = vertex[-5].x;
                    gEffectVuResult.lane[1] = vertex[-5].y;
                    gEffectVuResult.lane[2] = vertex[-5].z;
                    effectVuLoad10(&gEffectVuResult);
                    effectVuScale11(stepLength + drift[nextColumnIndex]);
                    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertex->x = gEffectVuResult.lane[0];
                    vertex->y = gEffectVuResult.lane[1];
                    vertex->z = gEffectVuResult.lane[2];
                    drift[nextColumnIndex] = offset;
                }
            }
            {
                RpGeometry *geometry = geometryBlock->atomic->geometry;

                RpGeometryUnlock(geometry);
                if ((geometryBlock->kind & 4) != 0) {
                    geometry->lockedSinceLastInst |= 1;
                }
            }
        }
        boltEntry->age = boltEntry->age + 1;
    }
}
#pragma pop



/* Residual: retail copies the sampled colour into $v1 right after the call and stores it to its
 * stack slot after the first unpack; the donor reproduces that only by pinning $2 in the asm
 * (fnalign: 2 real edits). */
// FUN_00336630
void ThunderOrbitBoltWriteRows(EffThunderInstance *effect)
{
    RwRGBA tint;
    EffectVuVector tintVector;
    RwMatrix matrix;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    u32 boltColor;
    f32 normalization;
    s32 copies;
    s32 age;
    s32 duration;
    EffThunderOrbitList *list = (EffThunderOrbitList *)effect->work;
    EffThunderParameters *params = effect->parameters;
    EffThunderOrbitBolt *bolt = (EffThunderOrbitBolt *)list->entries;
    s32 copyIndex;
    EffGeometryBlock *geometry;

    age = effect->age;
    duration = params->duration;
    if (duration >= age || duration == 0) {
        copies = params->copies;
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, age, duration);
        parentColor = effect->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0_LOADING(parentColor, normalization, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, normalization);
        effectVuMultiply10By11();
        effectVuStore10(&tintVector);
        GeometryMatrixBuild(&matrix, effect, effect->rotation.lane, effect->scale);
        copyIndex = 0;
        while (copyIndex < copies) {
            if (bolt->age > 0) {
                geometry = bolt->geometry;
                RwFrameTransform((RwFrame *)geometry->frame, &matrix, 0);
                boltColor = bolt->color;
                EFFECT_VU_UNPACK_SCALED_V0(boltColor, normalization);
                effectVuLoad11(&tintVector);
                effectVuMultiply10By11();
                *(u32 *)&tint = effectVuPackColorViaSlotV0();
                if (tint.a != 255) {
                    ((RpMaterial *)geometry->material)->color = tint;
                } else {
                    tint.a = 254;
                    ((RpMaterial *)geometry->material)->color = tint;
                    tint.a = 255;
                }
                if (params->visible != 0) {
                    geometry->kind |= 1;
                } else {
                    geometry->kind &= ~1;
                }
                FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
            }
            copyIndex++;
            bolt++;
        }
    }
}


// FUN_003368A0
void ThunderPairedInitStates(u8 *effect)
{
    u32 *boltWords;
    u32 copyCount;
    u32 copyIndex;

    boltWords = (u32 *)((EffThunderList *)((EffThunderInstance *)effect)->work)->entries;
    copyCount = ((EffThunderParameters *)((EffThunderInstance *)effect)->parameters)->copies;
    copyIndex = 0;
    while (copyIndex < copyCount)
    {
        boltWords[1] = -1 - (effMiscRand(0) & 3);
        copyIndex++;
        boltWords += 3;
    }
}
/* measured: loop invariants hoist the fade and alpha conversion setup (nd 683 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00336920
void *FUN_00336920(EffThunderParameters *params)
{
    const u32 copies = params->copies;
    EffThunderList *list;
    EffThunderPairedBolt *bolt;
    u32 center, inner, outer;
    u32 centerRgb, innerRgb, outerRgb;
    u32 centerAlpha, innerAlpha, outerAlpha;
    f32 segments;
    s32 fadeStart, fadeEnd;
    u32 copy;
    f32 envelope;

    list = RwMalloc(sizeof(*list) + copies * sizeof(*bolt), 0x40000);
    list->entries = (u8 *)(list + 1);
    if (params->segments < 3) {
        params->segments = 3;
    }
    if ((params->segments & 1) == 0) {
        params->segments++;
    }
    center = params->centerColor;
    centerRgb = ((center) & 0xffffffU);
    inner = params->innerColor;
    innerRgb = ((inner) & 0xffffffU);
    outer = params->outerColor;
    outerRgb = ((outer) & 0xffffffU);
    centerAlpha = center >> 24;
    innerAlpha = inner >> 24;
    outerAlpha = outer >> 24;
    bolt = (EffThunderPairedBolt *)list->entries;
    segments = (f32)((s32)params->segments + 1);
    fadeStart = (s32)(params->fadeStart * segments);
    fadeEnd = (s32)(params->fadeEnd * segments);
    envelope = 0.0f;
    for (copy = 0; copy < copies;) {
        EffGeometryBlock *block;
        s32 rowCount;
        u32 i;
        ThunderPrelightRow *row;

        block = mdlEffectCreateStripGeometry((u16)params->segments, sThunderStripIndices, 5, 0x48);
        bolt->geometry = block;
        rowCount = block->vertexCount / 5;
        row = (ThunderPrelightRow *)block->atomic->geometry->preLitLum;
        for (i = 0; i < (u32)rowCount; ) {
            /* Even rows share the fade of the preceding odd row. */
            if ((i & 1) != 0 || i == 0) {
                if (i < (u32)fadeStart) {
                    envelope = (f32)i / (f32)fadeStart;
                } else if (i > (u32)fadeEnd) {
                    envelope = (f32)(rowCount - i - 1) / (f32)(u32)(rowCount - fadeEnd);
                } else {
                    envelope = 1.0f;
                }
            }
            row->outer = outerRgb | (u32)((f32)outerAlpha * envelope) << 24;
            row->inner = innerRgb | (u32)((f32)innerAlpha * envelope) << 24;
            row->center = centerRgb | (u32)((f32)centerAlpha * envelope) << 24;
            row->mirroredInner = *(const RwRGBA *)&row->inner;
            row->mirroredOuter = *(const RwRGBA *)&row->outer;
            row++;
            i++;
        }
        bolt->age = -1 - copy * 4;
        copy++;
        bolt++;
    }
    return list;
}
#pragma pop


// FUN_00336DF0
void ThunderPairedGeometryDestroy(u8 *effect)
{
    u8 *block;
    EffThunderPairedBolt *bolt;
    u32 copyCount;
    u32 copyIndex;

    block = ((EffThunderInstance *)effect)->work;
    bolt = (EffThunderPairedBolt *)((EffThunderList *)block)->entries;
    copyCount = ((EffThunderParameters *)((EffThunderInstance *)effect)->parameters)->copies;
    copyIndex = 0;
    while (copyIndex < copyCount)
    {
        GeometryBlockDestroy(bolt->geometry);
        copyIndex++;
        bolt++;
    }
    RwFree(block);
}


// Genuine VU0 macro-mode asm: complete 190-operation retail graph reconstruction.
// The aligned f32[4] buffers preserve the retail vector interfaces and ribbon-state flow.
// W414 failed typed 12-byte copy probes: scalar/struct field copies regressed to nd1824/nd1823 (object 2364/2416); retain memcpy.
/* Rebuild the paired thunder strip: a sine-modulated centre line is walked row by row, each row writing five
 * vertices on each side of a camera-facing side vector; the next row direction is jittered by a random axis-angle
 * turn. Ported from the Persona 4 twin (found by name in effPolygonThunder.c). measured: nd 784 -> 0. Retail keeps
 * `vertices + 5` (the second half of the row) live in `$v1` from the first half to the pointer advance, which pushed
 * every stack-address register of the row loop one up: the second half is written through `upper = vertices + 5` and
 * the row ends with `vertices = upper + 5`. The unit-direction length and the dot product go through the
 * fixed-register macros. */
// FUN_00336E80
void ThunderPairedUpdateStrip(u8 *effect)
{
    EffectVuVector innerExtent;
    EffectVuVector outerExtent;
    EffectVuVector outerFlip;
    EffectVuVector direction;
    EffectVuVector side;
    EffectVuVector tangent;
    EffectVuVector previousTangent;
    EffectVuVector position;
    EffectVuVector nextPosition;
    EffectVuVector up;
    EffectVuVector step;
    f32 spacing;
    f32 phase;
    f32 cycle;
    f32 sample;
    f32 wave;
    f32 amplitude;
    f32 period;
    f32 twoPi;
    f32 four;
    f32 waveRange;
    f32 two;
    f32 current;
    f32 one;
    f32 half;
    f32 swing;
    f32 zero;
    f32 previous;
    f32 rise;
    EffThunderParameters *parameters;
    EffThunderList *block;
    u8 *bolt;
    EffThunderPairedBolt *boltEntry;
    s32 copyCount;
    s32 respawnRange;
    s32 rowIndex;
    s32 copyIndex;
    EffGeometryBlock *geometryBlock;
    s32 rowCount;
    RwV3d *vertices;
    RwV3d *upper;
    u32 state;
    u32 invalid;
    u32 lastFrame;
    u32 frame;

    block = (EffThunderList *)((EffThunderInstance *)effect)->work;
    parameters = ((EffThunderInstance *)effect)->parameters;
    bolt = block->entries;
    lastFrame = parameters->duration;
    frame = ((EffThunderInstance *)effect)->age;
    if (lastFrame < frame && lastFrame != 0) {
        return;
    }
    copyCount = parameters->copies;
    respawnRange = parameters->respawnRange;
    mdlEffectCopyCameraOrigin(&up);
    effectVuLoad10(&gEffectVuOnes);
    __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
    {
        f32 inner = parameters->innerWidth;

        effectVuScale10(inner);
        effectVuStore10(&innerExtent);
        __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
        effectVuScale10(inner + parameters->outerWidth);
    }
    effectVuStore10(&outerExtent);
    __asm__ volatile("vsub.xyz $vf10, $vf0, $vf10" : : : "$vf10");
    effectVuStore10(&outerFlip);
    effectVuLoad10(&((EffThunderInstance *)effect)->rotation);
    FUN_00357e30();
    effectVuLoad10(&gEffectVuAxisY);
    __asm__ volatile(
        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
        "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
    effectVuScale10(parameters->length);
    {
        f32 length;

        EFFECT_VU_LENGTH_NORMALIZE_V0(length);
        effectVuStore10(&direction);
        spacing = (f32)parameters->segments;
        two = 2.0f;
        spacing = (two * length) / spacing;
    }
    amplitude = parameters->pairedAmplitude;
    wave = amplitude;
    copyIndex = 0;
    invalid = 0xFFFFFFFF;
    period = gEffectCircleRadians;
    zero = 0.0f;
    twoPi = gPI;
    four = 4.0f;
    waveRange = 0.95f;
    one = 1.0f;
    half = 0.5f;
    swing = 0.34906584f;
    for (; copyIndex < copyCount; copyIndex++, bolt += sizeof(EffThunderPairedBolt)) {
        boltEntry = (EffThunderPairedBolt *)bolt;
        if (boltEntry->age == -1) {
            boltEntry->color = invalid;
        } else {
            state = boltEntry->color;
            if ((state & 0xFF000000) > 0x40000000U) {
                boltEntry->color = state + 0xC0000000;
            } else {
                boltEntry->age = -1;
                if (respawnRange > 0) {
                    boltEntry->age = boltEntry->age - effMiscRand(0) % respawnRange;
                }
                continue;
            }
            geometryBlock = boltEntry->geometry;
            rowCount = (geometryBlock->vertexCount / 5) >> 1;
            RpGeometryLock(geometryBlock->atomic->geometry, 2);
            vertices = geometryBlock->atomic->geometry->morphTarget->verts;
            effectVuLoad10(&up);
            effectVuLoad11(&direction);
            __asm__ volatile(
                "vopmula.xyz $ACC, $vf10, $vf11\n"
                "vopmsub.xyz $vf10, $vf11, $vf10\n"
                "vmul.xyz $vf2, $vf10, $vf10\n"
                "vmulax.w $ACC, $vf0, $vf2x\n"
                "vmadday.w $ACC, $vf0, $vf2y\n"
                "vmaddz.w $vf2, $vf0, $vf2z\n"
                "vrsqrt $Q, $vf0w, $vf2w\n"
                "vwaitq\n"
                "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
            effectVuStore10(&side);
            phase = period * effMiscRandFloat(0);
            cycle = phase - period;
            sample = wave * sinf(phase);
            effectVuLoad10(&side);
            effectVuScale10(sample);
            effectVuStore10(&position);
            current = wave * sinf(phase);
            rise = current - sample;
            {
                effectVuLoad10(&direction);
                effectVuScale10(spacing);
                __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
                effectVuLoad10(&side);
                effectVuScale10(rise);
            }
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf12\n"
                "vmove.xyzw $vf12, $vf10\n" : : : "$vf10", "$vf12");
            effectVuLoad11(&position);
            __asm__ volatile("vadd.xyzw $vf11, $vf11, $vf10" : : : "$vf11");
            effectVuStore11(&nextPosition);
            __asm__ volatile(
                "vmove.xyzw $vf10, $vf12\n"
                "vmul.xyz $vf2, $vf10, $vf10\n"
                "vmulax.w $ACC, $vf0, $vf2x\n"
                "vmadday.w $ACC, $vf0, $vf2y\n"
                "vmaddz.w $vf2, $vf0, $vf2z\n"
                "vrsqrt $Q, $vf0w, $vf2w\n"
                "vwaitq\n"
                "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
            effectVuStore10(&tangent);
            sample = four * (twoPi / (f32)rowCount);
            for (rowIndex = 0; rowIndex < rowCount; rowIndex++) {
                effectVuLoad10(&tangent);
                effectVuLoad11(&up);
                __asm__ volatile(
                    "vopmula.xyz $ACC, $vf10, $vf11\n"
                    "vopmsub.xyz $vf10, $vf11, $vf10\n"
                    "vmul.xyz $vf2, $vf10, $vf10\n"
                    "vmulax.w $ACC, $vf0, $vf2x\n"
                    "vmadday.w $ACC, $vf0, $vf2y\n"
                    "vmaddz.w $vf2, $vf0, $vf2z\n"
                    "vrsqrt $Q, $vf0w, $vf2w\n"
                    "vwaitq\n"
                    "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
                effectVuStore10(&tangent);
                __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
                effectVuLoad10(&position);
                effectVuStore10(&gEffectVuResult);
                vertices[2].x = gEffectVuResult.lane[0];
                vertices[2].y = gEffectVuResult.lane[1];
                vertices[2].z = gEffectVuResult.lane[2];
                __asm__ volatile("vmove.xyzw $vf10, $vf11" : : : "$vf10");
                effectVuLoad11(&innerExtent);
                __asm__ volatile(
                    "vmul.xyzw $vf10, $vf10, $vf11\n"
                    "vmove.xyzw $vf12, $vf10\n" : : : "$vf10", "$vf12");
                effectVuLoad10(&position);
                __asm__ volatile(
                    "vmove.xyzw $vf11, $vf10\n"
                    "vadd.xyzw $vf10, $vf10, $vf12\n" : : : "$vf10", "$vf11");
                effectVuStore10(&gEffectVuResult);
                vertices[1].x = gEffectVuResult.lane[0];
                vertices[1].y = gEffectVuResult.lane[1];
                vertices[1].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vsub.xyzw $vf11, $vf11, $vf10\n" : : : "$vf10", "$vf11");
                effectVuStore11(&gEffectVuResult);
                vertices[3].x = gEffectVuResult.lane[0];
                vertices[3].y = gEffectVuResult.lane[1];
                vertices[3].z = gEffectVuResult.lane[2];
                effectVuLoad10(&tangent);
                effectVuLoad11(&outerExtent);
                __asm__ volatile(
                    "vmul.xyzw $vf10, $vf10, $vf11\n"
                    "vmove.xyzw $vf12, $vf10\n" : : : "$vf10", "$vf12");
                effectVuLoad10(&position);
                __asm__ volatile(
                    "vmove.xyzw $vf11, $vf10\n"
                    "vadd.xyzw $vf10, $vf10, $vf12\n" : : : "$vf10", "$vf11");
                effectVuStore10(&gEffectVuResult);
                vertices[0].x = gEffectVuResult.lane[0];
                vertices[0].y = gEffectVuResult.lane[1];
                vertices[0].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vsub.xyzw $vf11, $vf11, $vf10\n" : : : "$vf10", "$vf11");
                effectVuStore11(&gEffectVuResult);
                vertices[4].x = gEffectVuResult.lane[0];
                vertices[4].y = gEffectVuResult.lane[1];
                vertices[4].z = gEffectVuResult.lane[2];
                upper = vertices + 5;
                EFFECT_VU_COPY_QUAD_V0(previousTangent, tangent);
                EFFECT_VU_COPY_QUAD_V0(position, nextPosition);
                effectVuLoad10(&position);
                effectVuStore10(&gEffectVuResult);
                upper[2].x = gEffectVuResult.lane[0];
                upper[2].y = gEffectVuResult.lane[1];
                upper[2].z = gEffectVuResult.lane[2];
                effectVuLoad10(&tangent);
                effectVuLoad11(&innerExtent);
                __asm__ volatile(
                    "vmul.xyzw $vf10, $vf10, $vf11\n"
                    "vmove.xyzw $vf12, $vf10\n" : : : "$vf10", "$vf12");
                effectVuLoad10(&position);
                __asm__ volatile(
                    "vmove.xyzw $vf11, $vf10\n"
                    "vadd.xyzw $vf10, $vf10, $vf12\n" : : : "$vf10", "$vf11");
                effectVuStore10(&gEffectVuResult);
                upper[1].x = gEffectVuResult.lane[0];
                upper[1].y = gEffectVuResult.lane[1];
                upper[1].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vsub.xyzw $vf11, $vf11, $vf10\n" : : : "$vf10", "$vf11");
                effectVuStore11(&gEffectVuResult);
                upper[3].x = gEffectVuResult.lane[0];
                upper[3].y = gEffectVuResult.lane[1];
                upper[3].z = gEffectVuResult.lane[2];
                effectVuLoad10(&tangent);
                effectVuLoad11(&outerExtent);
                __asm__ volatile(
                    "vmul.xyzw $vf10, $vf10, $vf11\n"
                    "vmove.xyzw $vf12, $vf10\n" : : : "$vf10", "$vf12");
                effectVuLoad10(&position);
                __asm__ volatile(
                    "vmove.xyzw $vf11, $vf10\n"
                    "vadd.xyzw $vf10, $vf10, $vf12\n" : : : "$vf10", "$vf11");
                effectVuStore10(&gEffectVuResult);
                upper[0].x = gEffectVuResult.lane[0];
                upper[0].y = gEffectVuResult.lane[1];
                upper[0].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vsub.xyzw $vf11, $vf11, $vf10\n" : : : "$vf10", "$vf11");
                effectVuStore11(&gEffectVuResult);
                upper[4].x = gEffectVuResult.lane[0];
                upper[4].y = gEffectVuResult.lane[1];
                upper[4].z = gEffectVuResult.lane[2];
                vertices = upper + 5;
                phase += sample;
                cycle += sample;
                if (!(cycle <= twoPi)) {
                    cycle -= twoPi;
                    wave = amplitude * (one - waveRange * effMiscRandFloat(0));
                }
                previous = current;
                current = wave * sinf(phase);
                rise = current - previous;
                {
                    effectVuLoad10(&direction);
                    effectVuScale10(spacing);
                    __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
                    effectVuLoad10(&side);
                    effectVuScale10(rise);
                }
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10");
                effectVuStore10(&step);
                effMiscAxisAngleVU(swing * (two * (effMiscRandFloat(0) - half)), &up);
                effectVuLoad10(&step);
                __asm__ volatile(
                    "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                    "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                    "vmaddz.xyzw $vf10, $vf30, $vf10z\n"
                    "vmove.xyzw $vf12, $vf10\n" : : : "$vf10", "$vf12");
                effectVuLoad11(&position);
                __asm__ volatile("vadd.xyzw $vf11, $vf11, $vf10" : : : "$vf11");
                effectVuStore11(&nextPosition);
                __asm__ volatile(
                    "vmove.xyzw $vf10, $vf12\n"
                    "vmul.xyz $vf2, $vf10, $vf10\n"
                    "vmulax.w $ACC, $vf0, $vf2x\n"
                    "vmadday.w $ACC, $vf0, $vf2y\n"
                    "vmaddz.w $vf2, $vf0, $vf2z\n"
                    "vrsqrt $Q, $vf0w, $vf2w\n"
                    "vwaitq\n"
                    "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
                effectVuStore10(&tangent);
                {
                    f32 dot;
                    RwV3d *anchor;

                    effectVuLoad10(&nextPosition);
                    effectVuLoad11(&position);
                    __asm__ volatile(
                        "vsub.xyzw $vf10, $vf10, $vf11\n"
                        "vmul.xyz $vf2, $vf10, $vf10\n"
                        "vmulax.w $ACC, $vf0, $vf2x\n"
                        "vmadday.w $ACC, $vf0, $vf2y\n"
                        "vmaddz.w $vf2, $vf0, $vf2z\n"
                        "vrsqrt $Q, $vf0w, $vf2w\n"
                        "vwaitq\n"
                        "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
                    effectVuLoad11(&previousTangent);
                    EFFECT_VU_DOT3_V0(dot);
                    if (dot < zero) {
                        anchor = vertices - 1;
                        effectVuLoad12(&outerExtent);
                    } else {
                        anchor = vertices - 5;
                        effectVuLoad12(&outerFlip);
                    }
                    effectVuLoad10(&tangent);
                    effectVuLoad11(&up);
                    __asm__ volatile(
                        "vopmula.xyz $ACC, $vf10, $vf11\n"
                        "vopmsub.xyz $vf10, $vf11, $vf10\n"
                        "vmul.xyz $vf2, $vf10, $vf10\n"
                        "vmulax.w $ACC, $vf0, $vf2x\n"
                        "vmadday.w $ACC, $vf0, $vf2y\n"
                        "vmaddz.w $vf2, $vf0, $vf2z\n"
                        "vrsqrt $Q, $vf0w, $vf2w\n"
                        "vwaitq\n"
                        "vmulq.xyz $vf10, $vf10, $Q\n"
                        "vmove.xyzw $vf11, $vf12\n"
                        "vmul.xyzw $vf10, $vf10, $vf11\n" : : : "$vf2", "$vf10", "$vf11");
                    gEffectVuResult.lane[0] = anchor->x;
                    gEffectVuResult.lane[1] = anchor->y;
                    gEffectVuResult.lane[2] = anchor->z;
                    effectVuLoad11(&gEffectVuResult);
                    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&position);
                }
            }
            {
                RpGeometry *geometry = geometryBlock->atomic->geometry;

                RpGeometryUnlock(geometry);
                if ((geometryBlock->kind & 4) != 0) {
                    geometry->lockedSinceLastInst |= 1;
                }
            }
        }
        boltEntry->age = boltEntry->age + 1;
    }
}


// FUN_003377F0
void ThunderPairedWriteRows(EffThunderInstance *effect)
{
    RwRGBA tint;
    EffectVuVector tintVector;
    RwMatrix matrix;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    u32 boltColor;
    f32 normalization;
    s32 copies;
    s32 age;
    s32 duration;
    EffThunderList *list = (EffThunderList *)effect->work;
    EffThunderParameters *params = effect->parameters;
    EffThunderPairedBolt *bolt = (EffThunderPairedBolt *)list->entries;
    s32 copyIndex;
    EffGeometryBlock *geometry;

    age = effect->age;
    duration = params->duration;
    if (duration >= age || duration == 0) {
        copies = params->copies;
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, age, duration);
        parentColor = effect->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0_LOADING(parentColor, normalization, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, normalization);
        effectVuMultiply10By11();
        effectVuStore10(&tintVector);
        GeometryMatrixBuild(&matrix, effect, 0, effect->scale);
        copyIndex = 0;
        while (copyIndex < copies) {
            if (bolt->age > 0) {
                geometry = bolt->geometry;
                RwFrameTransform((RwFrame *)geometry->frame, &matrix, 0);
                boltColor = bolt->color;
                EFFECT_VU_UNPACK_SCALED_V0(boltColor, normalization);
                effectVuLoad11(&tintVector);
                effectVuMultiply10By11();
                *(u32 *)&tint = effectVuPackColorViaSlotV0();
                if (tint.a != 255) {
                    ((RpMaterial *)geometry->material)->color = tint;
                } else {
                    tint.a = 254;
                    ((RpMaterial *)geometry->material)->color = tint;
                    tint.a = 255;
                }
                if (params->visible != 0) {
                    geometry->kind |= 1;
                } else {
                    geometry->kind &= ~1;
                }
                FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
            }
            copyIndex++;
            bolt++;
        }
    }
}


typedef struct ThunderAllocation {
    EffThunderInstance header;
    u8 payload[];
} ThunderAllocation;
/* One 24-byte row per kind of the thunder table (0x0069c5d0; row 0 holds no kind): the same shape as MdlTypeDispatch. */
typedef struct EffThunderKindEntry {
    void (*setup)(u8 *instance);
    void *(*create)(EffThunderParameters *parameters);
    void (*release)(u8 *work);
    code advance;
    code update;
    u32 parameterSize;
} EffThunderKindEntry;
extern EffThunderKindEntry gEffThunderKinds[5];

// FUN_00337A60
EffThunderInstance *FUN_00337a60(u32 kind, EffThunderParameters *source)
{
    EffThunderInstance *effect;
    u32 index;
    u32 size;
    ThunderAllocation *storage;
    EffThunderInstance *header;

    index = (u16)kind;
    size = gEffThunderKinds[index].parameterSize;
    storage = RwMalloc(size + sizeof(*header), 0x40000);
    header = &storage->header;
    effect = header;
    header->parameters = (EffThunderParameters *)storage->payload;
    header->age = 0;
    header->kind = (u16)kind;
    header->packedColor = -1;
    header->scale = 1.0f;
    __asm__ volatile("sqc2 $vf0, %0\nsqc2 $vf0, %1" : "=m"(effect->position), "=m"(effect->rotation) : : "memory");
    memcpy(header->parameters, source, size);
    /* The kind constructor may adjust the source; the instance keeps its copy. */
    effect->work = gEffThunderKinds[(u16)kind].create(source);
    gEffThunderKinds[(u16)kind].setup((u8 *)effect);
    return effect;
}


// FUN_00337B70
void FUN_00337b70(int script)
{
    u32 value;

    value = mdlEffectResolveRelPtrA(script);
    FUN_00337a60(((MdlEffectScript *)script)->id, (EffThunderParameters *)value);
}

// FUN_00337BB0
void ThunderInstanceDestroy(u8 *instance) {
    gEffThunderKinds[((EffThunderInstance *)instance)->kind].release(instance);
    RwFree(instance);
}


// FUN_00337C10
u32 ThunderTextureForRecord(int source)
{
    return (u32)FUN_00337a60((u16)((EffThunderInstance *)source)->kind, ((EffThunderInstance *)source)->parameters);
}


// FUN_00337C40
void ThunderInstanceStop(u8 *instance) {
    gEffThunderKinds[((EffThunderInstance *)instance)->kind].setup(instance);
    ((EffThunderInstance *)instance)->age = 0;
}


// FUN_00337C90
void ThunderInstanceAdvance(u8 *instance) {
    gEffThunderKinds[((EffThunderInstance *)instance)->kind].advance(instance);
    ((EffThunderInstance *)instance)->age = ((EffThunderInstance *)instance)->age + 1;
}


// FUN_00337CF0
void ThunderInstanceUpdateIfActive(u8 *instance) {
    if (((EffThunderInstance *)instance)->age > 0) {
        gEffThunderKinds[((EffThunderInstance *)instance)->kind].update(instance);
    }
}


// FUN_00337D40
void FUN_00337d40(int instance)
{
    EffThunderInstance *record = (EffThunderInstance *)instance;
    s32 age;

    gEffThunderKinds[record->kind].advance();
    age = record->age + 1;
    record->age = age;
    if (age > 0) {
        gEffThunderKinds[record->kind].update(instance);
    }
}

// FUN_00337DD0
u_long128 FUN_00337dd0(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_00337DE0
u_long128 ThunderSetSecondQuad(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}
// FUN_00337DF0
void ThunderSetPackedColor(u8 *instance, s32 packedColor) {
    ((EffThunderInstance *)instance)->packedColor = packedColor;
}

// FUN_00337E00
void ThunderSetScale(u8 *instance, f32 scale) {
    ((EffThunderInstance *)instance)->scale = scale;
}
// FUN_00337E10
void FUN_00337e10(int instance)
{
    FlashEffect *effect = (FlashEffect *)instance;
    EffGeometryBlock *geometry = *(EffGeometryBlock **)effect->state;

    if (gEffectTint.a != 0xff) {
        ((RpMaterial *)geometry->material)->color = gEffectTint;
        return;
    }
    gEffectTint.a = 0xfe;
    ((RpMaterial *)geometry->material)->color = gEffectTint;
    gEffectTint.a = 0xff;
}


// FUN_00337E90
u32 FUN_00337e90(u32 *object)
{
    MdlEffectFlareParams *params;
    u32 colorA;
    u32 colorB;
    u32 colorC;
    EffGeometryBlock *model;
    u32 raw;
    int quadCount;
    u32 index;
    u32 *colors;

    params = (MdlEffectFlareParams *)object;
    raw = (u32)RwMalloc(4, 0x40000);
    if (params->count < 3) {
        params->count = 3;
    }
    model = mdlEffectCreateStripGeometry((u16)params->count, kEffectGridIndices4x2, 4, 0x48);
    *(EffGeometryBlock **)raw = model;
    quadCount = model->vertexCount / 4;
    colors = (u32*)model->atomic->geometry->preLitLum;
    colorA = params->colorA;
    colorB = params->colorB;
    colorC = params->colorC;
    for (index = 0; index < (u32)quadCount; colors = colors + 4) {
        colors[0] = colorA;
        colors[1] = colorB;
        colors[2] = colorB;
        colors[3] = colorC;
        index = index + 1;
    }
    return raw;
}


// FUN_00337F80
void FUN_00337f80(EffGeometryBlock **instance)
{
    GeometryBlockDestroy(*instance);
    RwFree(instance);
}


/* measured: RingRebuildCircle nd 517 -> 0; preserve the fused average-speed
 * calculation and the separate multiply/add for travel distance and base radius. */
#pragma push
#pragma opt_propagation off
// FUN_00337FD0
void RingRebuildCircle(EffRingInstance *ring)
{
    EffectVuVector direction;
    EffectVuVector innerRadiusVector;
    EffectVuVector middleRadiusVector;
    EffectVuVector outerRadiusVector;
    f32 elapsed;
    f32 acceleration;
    f32 speed;
    f32 radius;
    f32 angle;
    f32 angleStep;
    f32 innerRadius, middleRadius, outerRadius;
    s32 duration;
    s32 age;
    s32 rowCount;
    u32 rowIndex;
    EffGeometryBlock *const *handle;
    EffGeometryBlock *block;
    EffRingCircleParameters *params;
    RpGeometry *geometry;
    RwV3d *vertices;
    EffectVuVector *scratch;

    handle = (EffGeometryBlock *const *)ring->work;
    params = (EffRingCircleParameters *)ring->parameters;
    block = *handle;
    age = ring->age;
    duration = params->duration;
    if (duration >= age || duration == 0) {
        if (params->reverse != 0) {
            elapsed = (f32)(duration - age);
        } else {
            elapsed = (f32)age;
        }
        speed = fabsf(params->speed);
        acceleration = params->acceleration;
        if (acceleration < 0.0f) {
            f32 half = 0.5f;
            f32 negativeSpeed = -speed;
            f32 deceleration = half * acceleration;
            f32 timeToStop = negativeSpeed / deceleration;
            f32 stop = half * timeToStop;
            if (!(elapsed <= stop)) {
                elapsed = stop;
            }
        }
        {
            f32 speedChange = acceleration * elapsed;
            f32 averageSpeed = 0.5f * speedChange + speed;
            f32 distance = elapsed * averageSpeed;
            radius = distance + params->radius;
        }
        rowCount = block->vertexCount / 4;
        RpGeometryLock(block->atomic->geometry, 2);
        vertices = block->atomic->geometry->morphTarget->verts;
        angle = 0.0f;
        angleStep = gEffectCircleRadians / (f32)params->segments;
        direction.lane[1] = 0.0f;
        direction.lane[3] = 1.0f;
        innerRadius = params->innerWidth + radius;
        middleRadius = innerRadius + params->middleWidth;
        outerRadius = middleRadius + params->outerWidth;
        effectVuLoadAddress10(&gEffectVuOnes);
        effectVuCopy10To11();
        effectVuScaleFloat10(innerRadius);
        effectVuStore10(&innerRadiusVector);
        __asm__ volatile("vmove.xyzw $vf10, $vf11" : : : "$vf10", "$vf11");
        effectVuScaleFloat10(middleRadius);
        effectVuScaleFloat11(outerRadius);
        effectVuStore10(&middleRadiusVector);
        effectVuStore11(&outerRadiusVector);
        rowIndex = 0;
        while (rowIndex < (u32)rowCount) {
            direction.lane[0] = cosf(angle);
            direction.lane[2] = sinf(angle);
            effectVuLoadAddress10(&direction);
            effectVuCopy10To11();
            effectVuScaleFloat10(radius);
            scratch = &gEffectVuResult;
            effectVuStore10(scratch);
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            effectVuLoadAddress10(&innerRadiusVector);
            effectVuMultiply10By11();
            effectVuStore10(scratch);
            vertices[1].x = gEffectVuResult.lane[0];
            vertices[1].y = gEffectVuResult.lane[1];
            vertices[1].z = gEffectVuResult.lane[2];
            effectVuLoadAddress10(&middleRadiusVector);
            effectVuMultiply10By11();
            effectVuStore10(scratch);
            vertices[2].x = gEffectVuResult.lane[0];
            vertices[2].y = gEffectVuResult.lane[1];
            vertices[2].z = gEffectVuResult.lane[2];
            effectVuLoadAddress10(&outerRadiusVector);
            effectVuMultiply10By11();
            effectVuStore10(scratch);
            vertices[3].x = gEffectVuResult.lane[0];
            vertices[3].y = gEffectVuResult.lane[1];
            vertices[3].z = gEffectVuResult.lane[2];
            angle += angleStep;
            rowIndex++;
            vertices += 4;
        }
        geometry = block->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (block->kind & 4) {
            geometry->lockedSinceLastInst |= 1;
        }
    }
}
#pragma pop


// FUN_00338360
void FUN_00338360(MdlEffectVectorInstance *ring)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    EffGeometryBlock **handle = (EffGeometryBlock **)ring->child;
    MdlEffectRingParameters *params = (MdlEffectRingParameters *)ring->parameters;
    EffGeometryBlock *geometry = *handle;
    u32 age = ring->age;
    u32 lastFrame = params->lastFrame;

    if (lastFrame >= age || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, age, lastFrame);
        parentColor = ring->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV1();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        if (((RpMaterial *)geometry->material)->color.a != 0) {
            FUN_003238d0(geometry, (RwV3d *)ring, (void *)&ring->rotation, (RwV3d *)&ring->scale);
            if (params->geometryFlag) {
                geometry->kind |= 1;
            } else {
                geometry->kind &= ~1;
            }
            FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
        }
    }
}


// Fixed gEffectTint-547 mistyped u32 (should be u8 packed color bytes);
// fixed the u8==-1 int-promotion bug (never true) by comparing 0xff;
// fixed if/else body order to get retail's positive beq-into-body shape.
/* The volatile qualifier batch is the one banked on the MATCHED twin
   FUN_00337E10 (W170): without it b210 CSEs the DAT_007ce547 test load and
   forwards the 0xfe store, losing two lbu per branch - measured W295. */
// FUN_00338530
void RingWriteLineColour(int instance)
{
    FlashEffect *effect = (FlashEffect *)instance;
    EffRingRandomBlock *block = (EffRingRandomBlock *)effect->state;
    EffGeometryBlock *geometry = block->geometry;

    if (gEffectTint.a != 0xff) {
        ((RpMaterial *)geometry->material)->color = gEffectTint;
    } else {
        gEffectTint.a = 0xfe;
        ((RpMaterial *)geometry->material)->color = gEffectTint;
        gEffectTint.a = 0xff;
    }
    RingInstanceStop(block->sourceInstance);
}


/* W295 finding: retail stores the 0x003233a0 call result at element 2 of the
   output (sw $v0,8($s4)) where this source has a dead float copy, and retail
   advances the counter before both pointers in the loop increment. Applying
   both gives the exact 416B size but the object is then uniformly shifted by
   one early address hoist (`addiu $v1,$s5,0x38`) that no source form tried
   (parameter vs local base, pre-loaded clamp, opt_loop_invariants) removes,
   so nd goes 140 -> 231. Reverted; fix the hoist first, then re-apply. */
typedef struct RingRandomSettings {
    u8 unknown00[0x34];
    s32 duration;
    u32 lineCount;
    u8 unknown3c[8];
    u32 lineColor;
    u32 joinColor;
    u8 unknown4c[0x10];
} RingRandomSettings;

typedef struct RingRandomParameters {
    RingRandomSettings outer;
    RingRandomSettings inner;
    u8 unknownB8[0xC];
    u8 skipVertices;
    u8 unknownC5[3];
    f32 lineScale;
    f32 scaleVariation;
} RingRandomParameters;

extern const u16 kEffectQuadIndicesFlipped[];

// FUN_003385D0
EffRingRandomBlock* FUN_003385d0(RingRandomParameters* parameters)
{
    u32 count;
    void* allocation;
    EffRingRandomBlock* block;
    f32* scales;
    EffGeometryBlock* geometry;
    u32 color;
    u32 join;
    u32 blended;
    u32 i;
    u32 (*colors)[4];

    if (parameters->outer.lineCount < 3) {
        parameters->outer.lineCount = 3;
    }
    count = parameters->outer.lineCount;
    allocation = RwMalloc(count * sizeof(*scales) + sizeof(*block), 0x40000);
    scales = allocation;
    block = (EffRingRandomBlock*)(scales + count);
    block->scales = (u8*)scales;
    block->allocation = allocation;
    memcpy(&parameters->inner, &parameters->outer, sizeof(parameters->outer));
    block->sourceInstance = FUN_003393d0(1, &parameters->inner);
    geometry = FUN_003233a0((u16)count, 2, 4, kEffectQuadIndicesFlipped, 0x48);
    block->geometry = geometry;
    colors = (u32(*)[4])((RpAtomic*)geometry->atomic)->geometry->preLitLum;
    color = parameters->outer.lineColor;
    join = parameters->outer.joinColor;
    i = 0;
    blended = (color & join) + (((color ^ join) & 0xfefefefe) >> 1);
    while (i < count) {
        f32 variation;
        f32 randomScale;
        (*colors)[0] = color;
        (*colors)[1] = color;
        (*colors)[2] = blended;
        (*colors)[3] = color;
        variation = parameters->scaleVariation;
        randomScale = effMiscRandFloat(NULL);
        // Start the blend at +0.0, as in the retail floating-point accumulator.
        *scales = parameters->lineScale * (0.0f + (1.0f - variation) + variation * randomScale);
        i++;
        colors++;
        scales++;
    }
    return block;
}


// FUN_00338770
void RingDestroyBlock(u8 *block)
{
    GeometryBlockDestroy(((EffRingRandomBlock *)block)->geometry);
    RingInstanceDestroy(((EffRingRandomBlock *)block)->sourceInstance);
    RwFree(((EffRingRandomBlock *)block)->allocation);
}


/* measured: FUN_003387C0 nd 380 -> 0 with the wrap row addressed as a byte displacement (retail adds a -0x48
 * held in its own register to the scaled last-vertex offset; element arithmetic folds it into the load).
 * Loop invariants hoist the scratch addresses. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003387C0
void FUN_003387c0(MdlEffectVectorInstance *ring)
{
    EffRingRandomBlock *block;
    MdlEffectVectorInstance *source;
    EffGeometryBlock **sourceHandle;
    RingRandomParameters *parameters;
    EffGeometryBlock *geometry;
    const f32 *scales;
    s32 age;
    s32 duration;
    f32 step;
    u32 limit;
    EffGeometryBlock *sourceBlock;
    s32 lastVertex;
    u32 counter;
    RwV3d *vertices;
    RwV3d *sourceVertices;
    s32 bias;
    const u8 *wrapBytes;
    const RwV3d *wrapVertex;
    f32 offset;
    s32 transfer;

    block = (EffRingRandomBlock *)ring->child;
    source = (MdlEffectVectorInstance *)block->sourceInstance;
    sourceHandle = (EffGeometryBlock **)source->child;
    parameters = (RingRandomParameters *)ring->parameters;
    geometry = block->geometry;
    scales = (const f32 *)block->scales;
    age = ring->age;
    duration = parameters->outer.duration;
    if (duration >= age || duration == 0) {
        RingInstanceAdvance(source);
        step = (f32)age / (f32)duration;
        RpGeometryLock(geometry->atomic->geometry, 2);
        RpGeometryLock((*sourceHandle)->atomic->geometry, 2);
        limit = parameters->outer.lineCount;
        sourceBlock = *sourceHandle;
        lastVertex = sourceBlock->vertexCount - 1;
        vertices = geometry->atomic->geometry->morphTarget->verts;
        sourceVertices = sourceBlock->atomic->geometry->morphTarget->verts;
        if (parameters->skipVertices == 0) {
            counter = 0;
            bias = -6 * (s32)sizeof(RwV3d);
            while (counter < limit) {
                gEffectVuResult.lane[0] = sourceVertices[1].x;
                gEffectVuResult.lane[1] = sourceVertices[1].y;
                gEffectVuResult.lane[2] = sourceVertices[1].z;
                __asm__ volatile(
                    "lqc2 $vf10, 0(%0) \n"
                    "vmove.xyzw $vf12, $vf10 \n"
                    : : "r"(&gEffectVuResult) : "$vf10", "$vf12", "memory");
                gEffectVuResult.lane[0] = sourceVertices[3].x;
                gEffectVuResult.lane[1] = sourceVertices[3].y;
                gEffectVuResult.lane[2] = sourceVertices[3].z;
                __asm__ volatile(
                    "lqc2 $vf11, 0(%0) \n"
                    "sqc2 $vf10, 0(%0) \n"
                    : : "r"(&gEffectVuResult) : "$vf10", "$vf11", "memory");
                vertices[2].x = gEffectVuResult.lane[0];
                vertices[2].y = gEffectVuResult.lane[1];
                vertices[2].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vsub.xyzw $vf10, $vf10, $vf11 \n"
                    "vmul.xyz $vf2, $vf10, $vf10 \n"
                    "vmulax.w $ACC, $vf0, $vf2x \n"
                    "vmadday.w $ACC, $vf0, $vf2y \n"
                    "vmaddz.w $vf2, $vf0, $vf2z \n"
                    "vrsqrt $Q, $vf0w, $vf2w \n"
                    "vwaitq \n"
                    "vmulq.xyz $vf10, $vf10, $Q \n"
                    : : : "$vf2", "$vf10", "$vf11", "$vf12", "ACC", "Q", "memory");
                offset = *scales * step;
                __asm__ volatile(
                    "mfc1 %0, %1 \n"
                    "nop \n"
                    "qmtc2.ni %0, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vadd.xyzw $vf10, $vf10, $vf12 \n"
                    : "=&r"(transfer) : "f"(offset) : "$vf2", "$vf10", "memory");
                __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r"(&gEffectVuResult) : "memory");
                vertices[0].x = gEffectVuResult.lane[0];
                vertices[0].y = gEffectVuResult.lane[1];
                vertices[0].z = gEffectVuResult.lane[2];
                vertices[1] = sourceVertices[5];
                if (counter == 0) {
                    wrapBytes = (const u8 *)(sourceVertices + lastVertex);
                    wrapVertex = (const RwV3d *)(wrapBytes + bias);
                    vertices[3] = *wrapVertex;
                } else {
                    vertices[3] = sourceVertices[-3];
                }
                counter++;
                vertices += 4;
                sourceVertices += 4;
                scales++;
            }
        }
        sourceBlock = *sourceHandle;
        {
            RpGeometry *rwGeometry = sourceBlock->atomic->geometry;
            RpGeometryUnlock(rwGeometry);
            if (sourceBlock->kind & 4) {
                rwGeometry->lockedSinceLastInst |= 1;
            }
        }
        {
            RpGeometry *rwGeometry = geometry->atomic->geometry;
            RpGeometryUnlock(rwGeometry);
            if (geometry->kind & 4) {
                rwGeometry->lockedSinceLastInst |= 1;
            }
        }
    }
}
#pragma pop


// FUN_00338AC0
void RingUpdateLineSegment(MdlEffectVectorInstance *ring)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    EffRingRandomBlock *block = (EffRingRandomBlock *)ring->child;
    MdlEffectRingParameters *params = (MdlEffectRingParameters *)ring->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 age = ring->age;
    u32 lastFrame = params->lastFrame;

    if (lastFrame >= age || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, age, lastFrame);
        parentColor = ring->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV1();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        if (((RpMaterial *)geometry->material)->color.a != 0) {
            block->sourceInstance->packedColor = ring->packedColor;
            block->sourceInstance->scale = ring->scale;
            block->sourceInstance->position = ring->position;
            block->sourceInstance->rotation = ring->rotation;
            RingInstanceUpdateIfActive(block->sourceInstance);
            FUN_003238d0(geometry, (RwV3d *)ring, (void *)&ring->rotation, (RwV3d *)&ring->scale);
            if (params->geometryFlag) {
                geometry->kind |= 1;
            } else {
                geometry->kind &= ~1;
            }
            FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
        }
    }
}
/* The volatile qualifier batch below is the same one banked on the MATCHED twin
   FUN_00337E10 (W170): without it b210 CSEs the gEffectTint.a test load and
   forwards the 0xfe store, losing two lbu (size 124 -> 116) - measured W295. */
// FUN_00338CE0
void FUN_00338ce0(int instance)
{
    FlashEffect *effect = (FlashEffect *)instance;
    EffGeometryBlock *geometry = *(EffGeometryBlock **)effect->state;

    if (gEffectTint.a != 0xff) {
        ((RpMaterial *)geometry->material)->color = gEffectTint;
        return;
    }
    gEffectTint.a = 0xfe;
    ((RpMaterial *)geometry->material)->color = gEffectTint;
    gEffectTint.a = 0xff;
}


// FUN_00338D60
u32 FUN_00338d60(u32 *object)
{
    MdlEffectFlareParams *params;
    u32 colorA;
    u32 colorB;
    u32 colorC;
    EffGeometryBlock *model;
    u32 raw;
    int quadCount;
    u32 index;
    u32 *colors;

    params = (MdlEffectFlareParams *)object;
    raw = (u32)RwMalloc(4, 0x40000);
    if (params->count < 3) {
        params->count = 3;
    }
    model = mdlEffectCreateStripGeometry((u16)params->count, kEffectGridIndices4x2, 4, 0x48);
    *(EffGeometryBlock **)raw = model;
    quadCount = model->vertexCount / 4;
    colors = (u32*)model->atomic->geometry->preLitLum;
    colorA = params->colorA;
    colorB = params->colorB;
    colorC = params->colorC;
    for (index = 0; index < (u32)quadCount; colors = colors + 4) {
        colors[0] = colorA;
        colors[1] = colorB;
        colors[2] = colorB;
        colors[3] = colorC;
        index = index + 1;
    }
    return raw;
}


// FUN_00338E50
void FUN_00338e50(EffGeometryBlock **instance)
{
    GeometryBlockDestroy(*instance);
    RwFree(instance);
}


/* measured: RingRebuildCircleScaled nd 482 -> 0; preserve the same fused
 * average-speed calculation and separate distance and radius operations. */
#pragma push
#pragma opt_propagation off
// FUN_00338EA0
void RingRebuildCircleScaled(EffRingInstance *ring)
{
    EffectVuVector direction;
    EffectVuVector innerRadiusVector;
    EffectVuVector middleRadiusVector;
    EffectVuVector outerRadiusVector;
    f32 elapsed;
    f32 acceleration;
    f32 speed;
    f32 radius;
    f32 angle;
    f32 angleStep;
    f32 zero;
    f32 innerRadius, middleRadius, outerRadius;
    s32 duration;
    s32 age;
    s32 rowCount;
    u32 rowIndex;
    EffGeometryBlock *const *handle;
    EffGeometryBlock *block;
    EffRingCircleScaledParameters *params;
    RpGeometry *geometry;
    RwV3d *vertices;
    EffectVuVector *scratch;

    handle = (EffGeometryBlock *const *)ring->work;
    params = (EffRingCircleScaledParameters *)ring->parameters;
    block = *handle;
    age = ring->age;
    duration = params->duration;
    if (duration >= age || duration == 0) {
        if (params->reverse != 0) {
            elapsed = (f32)(duration - age);
        } else {
            elapsed = (f32)age;
        }
        speed = fabsf(params->speed);
        acceleration = params->acceleration;
        if (acceleration < 0.0f) {
            f32 half = 0.5f;
            f32 negativeSpeed = -speed;
            f32 deceleration = half * acceleration;
            f32 timeToStop = negativeSpeed / deceleration;
            f32 stop = half * timeToStop;
            if (!(elapsed <= stop)) {
                elapsed = stop;
            }
        }
        {
            f32 speedChange = acceleration * elapsed;
            f32 averageSpeed = 0.5f * speedChange + speed;
            f32 distance = elapsed * averageSpeed;
            radius = distance + params->radius;
        }
        rowCount = block->vertexCount / 4;
        RpGeometryLock(block->atomic->geometry, 2);
        vertices = block->atomic->geometry->morphTarget->verts;
        angle = 0.0f;
        angleStep = gEffectCircleRadians / (f32)params->segments;
        zero = 0.0f;
        direction.lane[1] = 0.0f;
        direction.lane[3] = 1.0f;
        innerRadius = params->innerWidth + radius;
        middleRadius = innerRadius + params->middleWidth;
        outerRadius = middleRadius + params->outerWidth;
        effectVuLoadAddress10(&gEffectVuOnes);
        effectVuCopy10To11();
        effectVuScaleFloat10(innerRadius);
        effectVuStore10(&innerRadiusVector);
        __asm__ volatile("vmove.xyzw $vf10, $vf11" : : : "$vf10", "$vf11");
        effectVuScaleFloat10(middleRadius);
        effectVuScaleFloat11(outerRadius);
        effectVuStore10(&middleRadiusVector);
        effectVuStore11(&outerRadiusVector);
        rowIndex = 0;
        while (rowIndex < (u32)rowCount) {
            direction.lane[0] = cosf(angle);
            direction.lane[2] = sinf(angle);
            vertices[0].x = zero;
            vertices[0].y = zero;
            vertices[0].z = zero;
            effectVuLoad11(&direction);
            effectVuLoadAddress10(&innerRadiusVector);
            effectVuMultiply10By11();
            scratch = &gEffectVuResult;
            effectVuStore10(scratch);
            vertices[1].x = gEffectVuResult.lane[0];
            vertices[1].y = gEffectVuResult.lane[1];
            vertices[1].z = gEffectVuResult.lane[2];
            effectVuLoadAddress10(&middleRadiusVector);
            effectVuMultiply10By11();
            effectVuStore10(scratch);
            vertices[2].x = gEffectVuResult.lane[0];
            vertices[2].y = gEffectVuResult.lane[1];
            vertices[2].z = gEffectVuResult.lane[2];
            effectVuLoadAddress10(&outerRadiusVector);
            effectVuMultiply10By11();
            effectVuStore10(scratch);
            vertices[3].x = gEffectVuResult.lane[0];
            vertices[3].y = gEffectVuResult.lane[1];
            vertices[3].z = gEffectVuResult.lane[2];
            angle += angleStep;
            rowIndex++;
            vertices += 4;
        }
        geometry = block->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (block->kind & 4) {
            geometry->lockedSinceLastInst |= 1;
        }
    }
}
#pragma pop


// FUN_00339200
void FUN_00339200(MdlEffectVectorInstance *ring)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    EffGeometryBlock **handle = (EffGeometryBlock **)ring->child;
    MdlEffectRingParameters *params = (MdlEffectRingParameters *)ring->parameters;
    EffGeometryBlock *geometry = *handle;
    u32 age = ring->age;
    u32 lastFrame = params->lastFrame;

    if (lastFrame >= age || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, age, lastFrame);
        parentColor = ring->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV1();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        if (((RpMaterial *)geometry->material)->color.a != 0) {
            FUN_003238d0(geometry, (RwV3d *)ring, (void *)&ring->rotation, (RwV3d *)&ring->scale);
            if (params->geometryFlag) {
                geometry->kind |= 1;
            } else {
                geometry->kind &= ~1;
            }
            FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
        }
    }
}


// FUN_003393D0
MdlEffectVectorInstance *FUN_003393d0(u32 kind, const void *parameters)
{
    MdlEffectVectorInstance *raw;
    MdlEffectVectorInstance *effect;
    u32 type = (u16)kind;
    u32 size = gEffRingKinds[type].allocationSize;

    raw = RwMalloc(size + sizeof(*raw), 0x40000);
    effect = raw;
    raw->parameters = (u8 *)(raw + 1);
    raw->age = 0;
    raw->kind = type;
    raw->packedColor = -1;
    {
        const EffectVuVector *initialScale = &gEffectVuOnes;
        EFFECT_VU_COPY_QUAD_V0(raw->scale, *initialScale);
    }
    __asm__ volatile("sqc2 $vf0, 0(%2)\n"
                     "sqc2 $vf0, 16(%2)"
                     : "=m"(raw->position), "=m"(raw->rotation) : "r"(raw) : "memory");
    memcpy(effect->parameters, parameters, size);
    effect->child = (u8 *)gEffRingKinds[(u16)kind].create(parameters);
    gEffRingKinds[(u16)kind].setup(effect);
    return effect;
}


// FUN_003394F0
void FUN_003394f0(int script)
{
    u32 value;

    value = mdlEffectResolveRelPtrA(script);
    FUN_003393d0(((MdlEffectScript *)script)->id, (const void*)value);
}

// FUN_00339530
void RingInstanceDestroy(MdlEffectVectorInstance *instance) {
    gEffRingKinds[instance->kind].release(instance->child);
    RwFree(instance);
}


// FUN_003395A0
u32 RingCreateInstanceForRecord(int source)
{
    return (u32)FUN_003393d0((u16)((MdlEffectVectorInstance *)source)->kind, ((MdlEffectVectorInstance *)source)->parameters);
}


// FUN_003395D0
void RingInstanceStop(MdlEffectVectorInstance *instance) {
    gEffRingKinds[instance->kind].setup(instance);
    instance->age = 0;
}


// FUN_00339620
void RingInstanceAdvance(MdlEffectVectorInstance *instance)
{
    gEffRingKinds[instance->kind].advance(instance);
    instance->age = instance->age + 1;
}


// FUN_00339680
void RingInstanceUpdateIfActive(MdlEffectVectorInstance *instance)
{
    if (instance->age > 0) {
        gEffRingKinds[instance->kind].update(instance);
    }
}


// FUN_003396D0
void mdlAdvanceStateCallback(int object)
{
    int count;
    int address;
    MdlCallbackState *callbackState = (MdlCallbackState *)object;

    address = object;
    gEffRingKinds[((MdlCallbackState *)address)->callbackIndex].advance();
    count = ((MdlCallbackState *)address)->count + 1;
    ((MdlCallbackState *)address)->count = count;
    if (count > 0)
    {
        gEffRingKinds[callbackState->callbackIndex].update(object);
    }
}

// FUN_00339760
u_long128 FUN_00339760(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_00339770
u_long128 FUN_00339770(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}
// FUN_00339780
void RingSetPackedColor(u8 *instance, s32 packedColor) {
    ((MdlEffectVectorInstance *)instance)->packedColor = packedColor;
}

// FUN_00339790
void RingSetUniformScale(u8 *instance, f32 scale) {
    ((MdlEffectVectorInstance *)instance)->scale.lane[0] = scale;
    ((MdlEffectVectorInstance *)instance)->scale.lane[1] = scale;
    ((MdlEffectVectorInstance *)instance)->scale.lane[2] = scale;
}

// FUN_003397B0
void RingSetVec3(u8 *instance, f32 *scale) {
    ((MdlEffectVectorInstance *)instance)->scale.lane[0] = scale[0];
    ((MdlEffectVectorInstance *)instance)->scale.lane[1] = scale[1];
    ((MdlEffectVectorInstance *)instance)->scale.lane[2] = scale[2];
}


/* Removing this loses FUN_003397d0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003397D0
void FUN_003397d0(int instance)
{
    MdlEffectWindWork *work = (MdlEffectWindWork *)((MdlEffectVectorInstance *)instance)->child;
    u32 *entry = (u32 *)work->entries;
    EffGeometryBlock *block = work->geometry;
    s32 count = ((MdlEffectWindParameters *)((MdlEffectVectorInstance *)instance)->parameters)->meshCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(block->atomic->geometry, 2);
    FUN_00521408((u32)block->atomic->geometry->morphTarget->verts, 0, block->vertexCount * 0xC);
    geometry = block->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((block->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 6;
    }
}
#pragma opt_loop_invariants off
typedef struct FlashRotatingAllocation {
    FlashRotatingState state;
    FlashRotatingParticle particles[];
} FlashRotatingAllocation;

/* Preserve distinct initialization and live state views (propagation nd 3). */
#pragma push
#pragma opt_propagation off
// FUN_003398C0
FlashRotatingState *FUN_003398c0(const FlashRotatingConfig *params)
{
    u32 count = params->count;
    FlashRotatingAllocation *allocation;
    FlashRotatingState *header;
    FlashRotatingState *state;

    allocation = RwMalloc(count * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    state->geometryOwner = FUN_003233a0((u16)count, 3, 5, kEffectTriIndices5, 0x48);
    return state;
}
#pragma pop


// FUN_00339950
void FUN_00339950(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


/* Particle age is scalar state. Its wide spill slots are generated by MWCC;
 * the vector/color transfers use the Effect VU0 object boundaries.
 */
// Emits the rotating flash quads for one effect, using the particle angle, radius and width.
/* measured: retail hoists the loop-invariant colour and constant conversions; without
 * opt_loop_invariants the function differs in 517 words. */
// FUN_003399A0
#pragma push
#pragma opt_loop_invariants on
void FlashRotatingEmitQuads(u8 *effect)
{
    u32 innerWord;
    u32 outerWord;
    u32 innerPacked;
    u32 outerPacked;
    EffectVuVector innerColor;
    EffectVuVector outerColor;
    EffectVuVector direction;
    EffectVuVector radial;
    EffectVuVector side;
    EffectVuVector end;
    s32 firstFrame;
    s32 count;
    s32 fadeIn;
    s32 fadeOut;
    s32 recycle;
    FlashRotatingState *state;
    FlashRotatingParticle *particle;
    FlashRotatingConfig *config;
    EffGeometryBlock *owner;
    EffGeometryBlock *geometryBlock;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    f32 randomness;
    f32 angle;
    f32 acceleration;
    f32 fullTurn;
    f32 normalization;
    const u32 *colorInput;
    u32 frame;
    u32 lastFrame;
    s32 index;
    s32 births;

    config = (FlashRotatingConfig *)((FlashEffect *)effect)->parameters;
    lastFrame = config->lastFrame;
    frame = ((FlashEffect *)effect)->frame;
    if (lastFrame < frame && lastFrame != 0) {
        return;
    }
    state = (FlashRotatingState *)((FlashEffect *)effect)->state;
    particle = state->particles;
    owner = state->geometryOwner;
    geometryBlock = owner;
    count = config->count;
    life = config->life;
    if (life == 0) {
        return;
    }
    if (config->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = config->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 0xa);
    vertices = (FlashVertex*)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    direction.lane[1] = 0.0f;
    direction.lane[3] = 0.0f;
    innerWord = config->innerColor & 0x00ffffff;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = config->outerColor & 0x00ffffff;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);
    fadeIn = (s32)(config->fadeIn * (f32)life);
    fadeOut = (s32)(config->fadeOut * (f32)life);
    acceleration = config->angularAcceleration;
    recycle = config->recycle;
    for (index = 0, fullTurn = gEffectCircleRadians; index < count; index++, particle++, vertices += 5, colors += 5) {
        s32 age = particle->age;
        if (age == -2) {
            continue;
        }
        if (age == -1) {
            if (births != 0) {
                f32 factor;
                particle->angle = fullTurn * effMiscRandFloat(NULL);
                randomness = config->angularRandomness;
                factor = 0.0f + (1.0f - randomness) + randomness * effMiscRandFloat(NULL);
                particle->angularVelocity = config->angularVelocity * factor;
                if (effMiscRand(NULL) & 1) {
                    particle->angularVelocity *= -1.0f;
                }
                randomness = config->radiusRandomness;
                factor = 0.0f + (1.0f - randomness) + randomness * effMiscRandFloat(NULL);
                particle->radius = config->radius * factor;
                randomness = config->sizeRandomness;
                factor = 0.0f + (1.0f - randomness) + randomness * effMiscRandFloat(NULL);
                particle->width = config->width * factor;
                particle->length = config->length * factor;
                if (firstFrame) {
                    particle->age = effMiscRand(NULL) % (u32)life;
                } else {
                    particle->age = 0;
                }
                births--;
            }
            continue;
        }
        if (age >= life) {
            s32 vertex;
            for (vertex = 0; vertex < 5; vertex++) {
                vertices[vertex].x = 0.0f;
                vertices[vertex].y = 0.0f;
                vertices[vertex].z = 0.0f;
                colors[vertex] = 0;
            }
            particle->age = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 x;
            f32 z;
            f32 fade;
            u32 innerValue;
            EffectVuVector *sidePointer;
            EffectVuVector *endPointer;
            EffectVuVector *scratch;
            if (particle->angularVelocity > 0.0f) {
                angle = time * (0.0f + particle->angularVelocity + 0.5f * (acceleration * time));
            } else {
                angle = time * (0.0f + particle->angularVelocity - 0.5f * (acceleration * time));
            }
            angle += particle->angle;
            effectVuLoad10(&gEffectVuOnes);
            __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
            effectVuScale10(particle->radius);
            effectVuStore10(&radial);
            __asm__ volatile("vmove.xyzw $vf10, $vf11" : : : "$vf10");
            effectVuScale10(particle->width);
            effectVuScale11(particle->length);
            effectVuStore10(&side);
            effectVuStore11(&end);
            direction.lane[0] = cosf(angle);
            direction.lane[2] = sinf(angle);
            effectVuLoad10(&direction);
            __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
            x = effectVuGetX10();
            z = effectVuGetZ10();
            effectVuSetX10(z);
            effectVuSetZ10(-x);
            __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
            sidePointer = &side;
            effectVuLoad10(sidePointer);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            effectVuStore10(sidePointer);
            endPointer = &end;
            effectVuLoad10(endPointer);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            effectVuStore10(endPointer);
            __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
            effectVuLoad11(&radial);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11\nvmove.xyzw $vf12, $vf10"
                : : : "$vf10", "$vf12");
            effectVuLoad10(sidePointer);
            __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
            scratch = &gEffectVuResult;
            effectVuStore10(scratch);
            vertices[2].x = gEffectVuResult.lane[0];
            vertices[2].y = gEffectVuResult.lane[1];
            vertices[2].z = gEffectVuResult.lane[2];
            __asm__ volatile("vsub.xyz $vf11, $vf0, $vf11" : : : "$vf11");
            effectVuStore11(scratch);
            vertices[4].x = gEffectVuResult.lane[0];
            vertices[4].y = gEffectVuResult.lane[1];
            vertices[4].z = gEffectVuResult.lane[2];
            effectVuLoad10(endPointer);
            __asm__ volatile("vmove.xyzw $vf11, $vf10\nvadd.xyzw $vf10, $vf10, $vf12\nvsub.xyz $vf11, $vf0, $vf11"
                : : : "$vf10", "$vf11");
            effectVuStore10(scratch);
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            __asm__ volatile("vadd.xyzw $vf11, $vf11, $vf12" : : : "$vf11");
            effectVuStore11(scratch);
            vertices[1].x = gEffectVuResult.lane[0];
            vertices[1].y = gEffectVuResult.lane[1];
            vertices[1].z = gEffectVuResult.lane[2];
            if (age < fadeIn) {
                fade = (f32)age / (f32)fadeIn;
            } else if (age > fadeOut) {
                fade = (f32)(life - age) / (f32)(life - fadeOut);
            } else {
                fade = 1.0f;
            }
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, outerPacked \n"
                    : "=&r"(transfer), "=m"(outerPacked)
                    : "r"(255.0f) : "$vf2", "$vf10");
            }
            colors[0] = outerPacked;
            ((Color4 *)colors)[1] = *(Color4 *)colors;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, innerPacked \n"
                    : "=&r"(transfer), "=m"(innerPacked)
                    : "r"(255.0f) : "$vf2", "$vf10");
            }
            innerValue = innerPacked;
            if (index & 1) {
                u32 alpha;
                colors[3] = innerValue | 0xff000000;
                alpha = (u32)(128.0f * fade) << 24;
                colors[2] = alpha;
                colors[4] = alpha;
            } else {
                u32 alpha;
                colors[3] = innerValue | 0x40000000;
                alpha = (u32)(255.0f * fade) << 24;
                colors[2] = alpha;
                colors[4] = alpha;
            }
            particle->age = age + 1;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (owner->kind & 4) {
            ((RpGeometry *)geometry)->lockedSinceLastInst |= 1;
        }
    }
}
#pragma pop


// FUN_0033A220
void FUN_0033a220(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033a3e0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033A3E0
void FlashRotatingUpdateGeometry(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 7;
    }
}
#pragma opt_loop_invariants off


typedef struct FlashRadialAllocation {
    FlashRadialState state;
    FlashRadialParticle particles[];
} FlashRadialAllocation;

/* Preserve distinct initialization and live state views (propagation nd 3). */
#pragma push
#pragma opt_propagation off
// FUN_0033A4D0
FlashRadialState *FUN_0033a4d0(const FlashRadialConfig *params)
{
    u32 count = params->count;
    FlashRadialAllocation *allocation;
    FlashRadialState *header;
    FlashRadialState *state;

    allocation = RwMalloc(count * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    state->geometryOwner = FUN_003233a0((u16)count, 12, 13, kEffectFanIndices12, 0x48);
    return state;
}
#pragma pop


// FUN_0033A560
void FUN_0033a560(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


/* measured: retail hoists the scratch-vector and table base addresses out of the vertex loops
 * (opt_loop_invariants) and keeps the packed-colour reload ahead of the alpha conversion
 * (opt_dead_assignments off); nd 56 -> 0 per tools/pragma_sweep.py. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
// FUN_0033A5B0
void FUN_0033a5b0(FlashEffect *effect)
{
    u32 innerWord;
    u32 outerWord;
    u32 outerPacked;
    u32 innerPacked;
    EffectVuVector innerColor;
    EffectVuVector outerColor;
    EffectVuVector center;
    EffectVuVector direction;
    EffectVuVector width;
    EffectVuVector second;
    EffectVuVector first;
    s32 firstFrame;
    s32 count;
    s32 index;
    s32 fadeIn;
    s32 fadeOut;
    s32 initialAge;
    s32 terminalAge;
    s32 ageStep;
    s32 recycle;
    FlashRadialState *state;
    FlashRadialParticle *particle;
    FlashRadialConfig *config;
    EffGeometryBlock *geometryBlock;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    f32 acceleration;
    f32 distance;
    f32 radiusRandomness;
    f32 fullTurn;
    f32 unit;
    f32 zero;
    f32 half;
    f32 byteScale;
    f32 phase;
    f32 normalization;
    const u32 *colorInput;
    u32 frame;
    u32 lastFrame;
    s32 births;

    config = (FlashRadialConfig *)effect->parameters;
    lastFrame = config->lastFrame;
    frame = effect->frame;
    if (lastFrame < frame && lastFrame != 0) {
        return;
    }
    state = (FlashRadialState *)effect->state;
    particle = state->particles;
    geometryBlock = state->geometryOwner;
    count = config->count;
    life = config->life;
    if (life == 0) {
        return;
    }
    if (config->reverse) {
        initialAge = life;
        terminalAge = 0;
        ageStep = -1;
        fadeIn = (s32)((1.0f - config->fadeOut) * (f32)life);
        fadeOut = (s32)((1.0f - config->fadeIn) * (f32)life);
    } else {
        initialAge = 0;
        terminalAge = life;
        ageStep = 1;
        fadeIn = (s32)(config->fadeIn * (f32)life);
        fadeOut = (s32)(config->fadeOut * (f32)life);
    }
    if (config->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = config->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 0xa);
    vertices = (FlashVertex *)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    direction.lane[1] = zero;
    direction.lane[3] = zero;
    innerWord = config->innerColor & 0x00ffffff;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = config->outerColor & 0x00ffffff;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);
    acceleration = config->acceleration;
    recycle = config->recycle;
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle++, vertices += 13, colors += 13) {
        s32 age = particle->age;
        if (age == -2) {
            continue;
        }
        if (age == -1) {
            if (births != 0) {
                f32 factor;
                particle->angle = fullTurn * effMiscRandFloat(0);
                radiusRandomness = config->radiusRandomness;
                phase = unit - radiusRandomness;
                factor = 0.0f + phase + radiusRandomness * effMiscRandFloat(0);
                particle->firstRadius = config->radius * factor;
                factor = 0.0f + phase + radiusRandomness * effMiscRandFloat(0);
                particle->secondRadius = config->radius * factor;
                phase = config->baseRandomness;
                factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(0);
                particle->baseRadius = config->baseRadius * factor;
                phase = config->velocityRandomness;
                factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(0);
                particle->velocity = config->velocity * factor;
                phase = config->sizeRandomness;
                factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(0);
                particle->width = config->width * factor;
                if (firstFrame) {
                    particle->age = effMiscRand(0) % (u32)life;
                } else {
                    particle->age = initialAge;
                }
                births--;
            }
            continue;
        }
        if (age == terminalAge) {
            s32 vertex;
            for (vertex = 0; vertex < 13; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            particle->age = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 x;
            f32 z;
            f32 fade;
            u32 innerValue;
            u32 outerValue;
            s32 vertex;
            EffectVuVector *firstPointer;
            EffectVuVector *widthPointer;
            EffectVuVector *scratch;
            s32 secondVertex;
            phase = particle->angle;
            if (acceleration < zero) {
                f32 maximumTime = half * (-particle->velocity / (half * acceleration));
                if (!(time <= maximumTime)) {
                    time = maximumTime;
                }
            }
            distance = time * (0.0f + particle->velocity + half * (acceleration * time));
            distance += particle->baseRadius;
            effectVuLoad10(&gEffectVuOnes);
            effectVuScale10(particle->width);
            effectVuStore10(&width);
            direction.lane[0] = cosf(phase);
            direction.lane[2] = sinf(phase);
            effectVuLoad10(&direction);
            __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
            effectVuScale10(particle->firstRadius);
            __asm__ volatile("vmove.xyzw $vf11, $vf12" : : : "$vf11");
            firstPointer = &first;
            effectVuStore10(firstPointer);
            effectVuScale11(particle->secondRadius);
            effectVuStore11(&second);
            __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
            effectVuScale10(distance);
            effectVuStore10(&center);
            __asm__ volatile("vmove.xyzw $vf2, $vf10\nvmove.xyzw $vf10, $vf12\nvmove.xyzw $vf12, $vf2"
                : : : "$vf2", "$vf10", "$vf12");
            x = effectVuGetX10();
            z = effectVuGetZ10();
            effectVuSetX10(z);
            effectVuSetZ10(-x);
            widthPointer = &width;
            effectVuLoad11(widthPointer);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            effectVuStore10(widthPointer);
            scratch = &gEffectVuResult;
            __asm__ volatile("sqc2 $vf12, 0(%1)" : "=m"(*scratch) : "r"(scratch) : "memory");
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            /* The tables contain raw IEEE-754 words. The transfer latency
             * nop belongs to the COP2 bridge, not to scalar computation. */
            for (vertex = 0; vertex < 6; vertex++) {
                effectVuLoad10(firstPointer);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf10, $vf10, $vf2x"
                    : : "r"(gEffectCircleSinBits[vertex]) : "$vf2", "$vf10");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10");
                effectVuLoad11(widthPointer);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf11, $vf11, $vf2x"
                    : : "r"(gEffectCircleCosBits[vertex]) : "$vf2", "$vf11");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(scratch);
                vertices[vertex + 1].x = gEffectVuResult.lane[0];
                vertices[vertex + 1].y = gEffectVuResult.lane[1];
                vertices[vertex + 1].z = gEffectVuResult.lane[2];
            }
            for (secondVertex = 6; secondVertex < 12; secondVertex++) {
                effectVuLoad10(&second);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf10, $vf10, $vf2x"
                    : : "r"(gEffectCircleSinBits[secondVertex]) : "$vf2", "$vf10");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10");
                effectVuLoad11(&width);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf11, $vf11, $vf2x"
                    : : "r"(gEffectCircleCosBits[secondVertex]) : "$vf2", "$vf11");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(&gEffectVuResult);
                vertices[secondVertex + 1].x = gEffectVuResult.lane[0];
                vertices[secondVertex + 1].y = gEffectVuResult.lane[1];
                vertices[secondVertex + 1].z = gEffectVuResult.lane[2];
            }
            if (age < fadeIn) {
                fade = (f32)age / (f32)fadeIn;
            } else if (age > fadeOut) {
                fade = (f32)(life - age) / (f32)(life - fadeOut);
            } else {
                fade = unit;
            }
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, outerPacked \n"
                    : "=&r"(transfer), "=m"(outerPacked)
                    : "r"(byteScale) : "$vf2", "$vf10");
            }
            {
                s32 colorIndex;
                outerValue = outerPacked;
                for (colorIndex = 1; colorIndex <= 12; colorIndex++) {
                    colors[colorIndex] = outerValue;
                }
            }
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, innerPacked \n"
                    : "=&r"(transfer), "=m"(innerPacked)
                    : "r"(byteScale) : "$vf2", "$vf10");
            }
            innerValue = innerPacked;
            colors[0] = innerValue | ((u32)(byteScale * fade) << 24);
            particle->age = age + ageStep;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) {
            geometry->lockedSinceLastInst |= 1;
        }
    }
}
#pragma pop


// FUN_0033AF10
void FUN_0033af10(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033b0d0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033B0D0
void FUN_0033b0d0(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 11;
    }
}

#pragma opt_loop_invariants off


typedef struct FlashEvolvingRadialAllocation {
    FlashEvolvingRadialState state;
    FlashEvolvingRadialParticle particles[];
} FlashEvolvingRadialAllocation;

/* Preserve distinct initialization and live state views (propagation nd 3). */
#pragma push
#pragma opt_propagation off
// FUN_0033B1C0
FlashEvolvingRadialState *FUN_0033b1c0(const FlashEvolvingRadialConfig *params)
{
    u32 count = params->count;
    FlashEvolvingRadialAllocation *allocation;
    FlashEvolvingRadialState *header;
    FlashEvolvingRadialState *state;

    allocation = RwMalloc(count * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    state->geometryOwner = FUN_003233a0((u16)count, 12, 13, kEffectFanIndices12, 0x48);
    return state;
}
#pragma pop


// FUN_0033B250
void FUN_0033b250(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


/* measured: see FUN_0033a5b0 (loop-invariant addresses, packed-colour reload order). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
// FUN_0033B2A0
void FUN_0033b2a0(FlashEffect *effect)
{
    u32 innerWord;
    u32 outerWord;
    u32 outerPacked;
    u32 innerPacked;
    EffectVuVector innerColor;
    EffectVuVector outerColor;
    EffectVuVector direction;
    EffectVuVector width;
    EffectVuVector second;
    EffectVuVector first;
    s32 firstFrame;
    s32 count;
    s32 index;
    s32 fadeIn;
    s32 fadeOut;
    s32 recycle;
    FlashEvolvingRadialState *state;
    FlashEvolvingRadialParticle *particle;
    FlashEvolvingRadialConfig *config;
    EffGeometryBlock *geometryBlock;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    f32 acceleration;
    f32 gravity;
    f32 height;
    f32 distance;
    f32 radiusRandomness;
    f32 phase;
    f32 fullTurn;
    f32 unit;
    f32 zero;
    f32 half;
    f32 byteScale;
    f32 normalization;
    const u32 *colorInput;
    u32 frame;
    u32 lastFrame;
    s32 births;

    config = (FlashEvolvingRadialConfig *)effect->parameters;
    lastFrame = config->lastFrame;
    frame = effect->frame;
    if (lastFrame < frame && lastFrame != 0) {
        return;
    }
    state = (FlashEvolvingRadialState *)effect->state;
    particle = state->particles;
    geometryBlock = state->geometryOwner;
    count = config->count;
    life = config->life;
    if (life == 0) {
        return;
    }
    fadeIn = (s32)(config->fadeIn * (f32)life);
    fadeOut = (s32)(config->fadeOut * (f32)life);
    if (config->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = config->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 0xa);
    vertices = (FlashVertex *)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    direction.lane[1] = zero;
    direction.lane[3] = zero;
    innerWord = config->innerColor & 0x00ffffff;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = config->outerColor & 0x00ffffff;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);
    acceleration = config->angularAcceleration;
    gravity = config->gravity;
    recycle = config->recycle;
    __asm__ volatile("sqc2 $vf0, 0(%1)" : "=m"(first) : "r"(&first) : "memory");
    __asm__ volatile("sqc2 $vf0, 0(%1)" : "=m"(second) : "r"(&second) : "memory");
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle++, vertices += 13, colors += 13) {
        s32 age = particle->age;
        if (age == -2) {
            continue;
        }
        if (age == -1) {
            if (births != 0) {
                f32 factor;
                f32 endpoint;
                particle->angle = fullTurn * effMiscRandFloat(0);
                phase = config->radiusRandomness;
                radiusRandomness = unit - phase;
                factor = 0.0f + radiusRandomness + phase * effMiscRandFloat(0);
                particle->firstRadius = config->radius * factor;
                factor = 0.0f + radiusRandomness + phase * effMiscRandFloat(0);
                particle->secondRadius = config->radius * factor;
                radiusRandomness = config->startRadiusRandomness;
            factor = 0.0f + (unit - radiusRandomness) + radiusRandomness * effMiscRandFloat(0);
            radiusRandomness = config->startRadius * factor;
            phase = config->endRadiusRandomness;
            factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(0);
            endpoint = config->endRadius * factor;
            particle->baseRadius = radiusRandomness;
            particle->radiusStep = (endpoint - radiusRandomness) / (f32)life;
            radiusRandomness = config->angularRandomness;
            factor = 0.0f + (unit - radiusRandomness) + radiusRandomness * effMiscRandFloat(0);
            particle->angularVelocity = config->angularVelocity * factor;
            radiusRandomness = config->verticalRandomness;
            factor = 0.0f + (unit - radiusRandomness) + radiusRandomness * effMiscRandFloat(0);
            particle->verticalVelocity = config->verticalVelocity * factor;
            radiusRandomness = config->sizeRandomness;
            factor = 0.0f + (unit - radiusRandomness) + radiusRandomness * effMiscRandFloat(0);
            particle->width = config->width * factor;
            if (firstFrame) {
                    particle->age = effMiscRand(0) % (u32)life;
                } else {
                    particle->age = 0;
                }
                births--;
            }
            continue;
        }
        if (age >= life) {
            s32 vertex;
            for (vertex = 0; vertex < 13; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            particle->age = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 x;
            f32 z;
            f32 fade;
            u32 innerValue;
            u32 outerValue;
            s32 vertex;
            EffectVuVector *widthPointer;
            EffectVuVector *scratch;
            EffectVuVector *firstPointer;
            s32 secondVertex;
            f32 offset = half * (acceleration * time);
            phase = time * (particle->verticalVelocity + offset);
            phase += particle->angle;
            height = time * (particle->angularVelocity + offset);
            { f32 falling; f32 fallen; falling = gravity * time; fallen = time * falling; height = height - half * fallen; }
            distance = 0.0f + particle->baseRadius + particle->radiusStep * time;
            first.lane[1] = particle->firstRadius;
            second.lane[1] = particle->secondRadius;
            effectVuLoad10(&gEffectVuOnes);
            effectVuScale10(particle->width);
            effectVuStore10(&width);
            direction.lane[0] = cosf(phase);
            direction.lane[2] = sinf(phase);
            effectVuLoad10(&direction);
            __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
            effectVuScale10(distance);
            __asm__ volatile("qmtc2.ni %0, $vf2\n"
                             "vaddx.y $vf10, $vf0, $vf2x\n"
                             : : "r"(height) : "$vf2", "$vf10");
            __asm__ volatile("vmove.xyzw $vf2, $vf10\n"
                             "vmove.xyzw $vf10, $vf12\n"
                             "vmove.xyzw $vf12, $vf2\n"
                             : : : "$vf2", "$vf10", "$vf12");
            x = effectVuGetX10();
            z = effectVuGetZ10();
            effectVuSetX10(z);
            effectVuSetZ10(-x);
            widthPointer = &width;
            effectVuLoad11(widthPointer);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            effectVuStore10(widthPointer);
            scratch = &gEffectVuResult;
            __asm__ volatile("sqc2 $vf12, 0(%1)" : "=m"(*scratch) : "r"(scratch) : "memory");
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            /* The tables contain raw IEEE-754 words. The transfer latency
             * nop belongs to the COP2 bridge, not to scalar computation. */
            vertex = 0;
            firstPointer = &first;
            for (; vertex < 6; vertex++) {
                effectVuLoad10(firstPointer);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf10, $vf10, $vf2x"
                    : : "r"(gEffectCircleSinBits[vertex]) : "$vf2", "$vf10");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10");
                effectVuLoad11(widthPointer);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf11, $vf11, $vf2x"
                    : : "r"(gEffectCircleCosBits[vertex]) : "$vf2", "$vf11");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(scratch);
                vertices[vertex + 1].x = gEffectVuResult.lane[0];
                vertices[vertex + 1].y = gEffectVuResult.lane[1];
                vertices[vertex + 1].z = gEffectVuResult.lane[2];
            }
            for (secondVertex = 6; secondVertex < 12; secondVertex++) {
                effectVuLoad10(&second);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf10, $vf10, $vf2x"
                    : : "r"(gEffectCircleSinBits[secondVertex]) : "$vf2", "$vf10");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10");
                effectVuLoad11(&width);
                __asm__ volatile("nop\nqmtc2.ni %0, $vf2\nvmulx.xyzw $vf11, $vf11, $vf2x"
                    : : "r"(gEffectCircleCosBits[secondVertex]) : "$vf2", "$vf11");
                __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuStore10(&gEffectVuResult);
                vertices[secondVertex + 1].x = gEffectVuResult.lane[0];
                vertices[secondVertex + 1].y = gEffectVuResult.lane[1];
                vertices[secondVertex + 1].z = gEffectVuResult.lane[2];
            }
            if (age < fadeIn) {
                fade = (f32)age / (f32)fadeIn;
            } else if (age > fadeOut) {
                fade = (f32)(life - age) / (f32)(life - fadeOut);
            } else {
                fade = unit;
            }
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, outerPacked \n"
                    : "=&r"(transfer), "=m"(outerPacked)
                    : "r"(byteScale) : "$vf2", "$vf10");
            }
            {
                s32 colorIndex;
                outerValue = outerPacked;
                for (colorIndex = 1; colorIndex <= 12; colorIndex++) {
                    colors[colorIndex] = outerValue;
                }
            }
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, innerPacked \n"
                    : "=&r"(transfer), "=m"(innerPacked)
                    : "r"(byteScale) : "$vf2", "$vf10");
            }
            innerValue = innerPacked;
            colors[0] = innerValue | ((u32)(byteScale * fade) << 24);
            particle->age = age + 1;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) {
            geometry->lockedSinceLastInst |= 1;
        }
    }
}
#pragma pop


// FUN_0033BBE0
void FUN_0033bbe0(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033bda0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033BDA0
void FUN_0033bda0(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 6;
    }
}
#pragma opt_loop_invariants off


/* Removing this loses FUN_0033be90 (MATCH nd0 -> MISMATCH nd142) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033BE90
void FUN_0033be90(int owner, int params)
{
    u32 count;
    EffGeometryBlock *model;
    RpGeometry *geometry;
    u32 index;
    MdlEffectUvQuad *quad;
    MdlEffectQuadOwner *effect;

    effect = (MdlEffectQuadOwner *)owner;
    count = ((MdlEffectQuadCount *)params)->count;
    if (count != 0) {
        RpGeometryLock(effect->model->atomic->geometry, 0xff0);
        quad = (MdlEffectUvQuad *)effect->model->atomic->geometry->texCoords[0];
        for (index = 0; index < count;) {
            if ((index & 1) != 0) {
                quad->u0 = 0.0f;
                quad->v0 = 0.0f;
                quad->u1 = 0.5f;
                quad->v1 = 0.0f;
                quad->u2 = 0.0f;
                quad->v2 = 1.0f;
                quad->u3 = 0.5f;
                quad->v3 = 1.0f;
            } else {
                quad->u0 = 0.5f;
                quad->v0 = 0.0f;
                quad->u1 = 1.0f;
                quad->v1 = 0.0f;
                quad->u2 = 0.5f;
                quad->v2 = 1.0f;
                quad->u3 = 1.0f;
                quad->v3 = 1.0f;
            }
            index = index + 1;
            quad = quad + 1;
        }
        model = effect->model;
        geometry = model->atomic->geometry;
        RpGeometryUnlock(geometry);
        if ((model->kind & 4) != 0) {
            geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
        }
    }
}
#pragma opt_loop_invariants off


typedef struct FlashDirectionalParticle {
    s32 age;
    f32 angularVelocity;
    f32 angle;
    f32 length;
    f32 lengthStep;
    f32 width;
} FlashDirectionalParticle;

typedef struct FlashDirectionalState {
    FlashDirectionalParticle *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 reserved[4];
} FlashDirectionalState;

typedef struct FlashDirectionalAllocation {
    FlashDirectionalState state;
    FlashDirectionalParticle particles[];
} FlashDirectionalAllocation;

/* Separate initialization and live state views (propagation nd 3). */
#pragma push
#pragma opt_propagation off
// FUN_0033BFA0
u32 FUN_0033bfa0(u32 *object, int texture)
{
    MdlEffectBillboardParams *params;
    EffGeometryBlock *geometry;
    RwTexture *defaultTexture;
    FlashDirectionalAllocation *allocation;
    FlashDirectionalState *header;
    FlashDirectionalState *block;

    params = (MdlEffectBillboardParams *)object;
    allocation = RwMalloc(params->count * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    block = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    if (params->minimum == 0) {
        params->minimum = 1;
    }
    geometry = FUN_003233a0((u16)params->count, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    block->geometry = geometry;
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x12);
        RpMaterialSetTexture((RpMaterial *)block->geometry->material, defaultTexture);
    } else {
        GeometryBlockSetTextureFromHandle(block->geometry, texture);
    }
    FUN_0033be90((int)block, (int)object);
    return (u32)block;
}
#pragma pop


/* Separate initialization and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033C0A0
u32 FUN_0033c0a0(int object)
{
    FlashBlock *source;
    MdlEffectBillboardParams *params;
    EffGeometryBlock *geometry;
    FlashDirectionalAllocation *allocation;
    FlashDirectionalState *header;
    FlashDirectionalState *block;

    source = ((MdlEffectBillboardOwner *)object)->source;
    params = ((MdlEffectBillboardOwner *)object)->params;
    allocation = RwMalloc(params->count * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    block = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    if (params->minimum == 0)
        params->minimum = 1;
    geometry = GeometryCloneBlock(source->geometry);
    block->geometry = geometry;
    FUN_0033be90((u32)block, (int)params);
    return (u32)block;
}
#pragma pop


// FUN_0033C150
void FUN_0033c150(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


// Emits quads from the direction, length and width vectors (no centre) for one evolving radial flash effect.
// FUN_0033C1A0
void FlashEvolvingRadialEmitDirectionalQuads(u8 *effect)
{
    u32 innerWord, outerWord, outerPacked, innerPacked;
    EffectVuVector innerColor, outerColor;
    EffectVuVector direction, lengthVector, widthVector;
    s32 firstFrame, count, index, fadeIn, fadeOut, recycle;
    u8 *state, *config;
    EffGeometryBlock *geometryBlock;
    s32 *particle;
    f32 *particleData;
    s32 life, period;
    FlashVertex *vertices;
    u32 *colors;
    f32 phase, acceleration, factor, fullTurn, unit, negativeUnit, zero, half, byteScale, normalization;
    const u32 *colorInput;
    u32 frame, lastFrame;
    s32 births;

    config = ((FlashEffect *)effect)->parameters;
    lastFrame = ((FlashParameters *)config)->lastFrame;
    frame = ((FlashEffect *)effect)->frame;
    if (lastFrame < frame && lastFrame != 0) return;
    state = ((FlashEffect *)effect)->state;
    particle = *(s32 **)state;
    geometryBlock = ((FlashBlock *)state)->geometry;
    count = ((FlashParameters *)config)->vertexCount;
    life = ((FlashParameters *)config)->life;
    if (life == 0) return;

    if (((FlashParameters *)config)->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = ((FlashParameters *)config)->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 10);
    vertices = (FlashVertex*)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    direction.lane[1] = zero;
    direction.lane[3] = zero;
    innerWord = ((FlashParameters *)config)->innerColor;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = ((FlashParameters *)config)->outerColor;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);

fadeIn = (s32)(((FlashParameters *)config)->fadeIn * (f32)life);
fadeOut = (s32)(((FlashParameters *)config)->fadeOut * (f32)life);
    acceleration = ((FlashParameters *)config)->unk7C;
period = ((FlashParameters *)config)->unk70.period;
    recycle = ((FlashParameters *)config)->recycle;
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    negativeUnit = -1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle += 6, vertices += 4, colors += 4) {
        s32 age = *particle;
        particleData = (f32 *)particle;
        if (age == -2) continue;
        if (age == -1) {
            if (births == 0) continue;
            particleData[2] = fullTurn * effMiscRandFloat(NULL);
phase = ((FlashParameters *)config)->unk78;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[1] = ((FlashParameters *)config)->unk74 * factor;
if (effMiscRand(NULL) & 1) particleData[1] *= negativeUnit;
particleData[3] = zero;
phase = ((FlashParameters *)config)->unk6C;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[4] = (((FlashParameters *)config)->unk68 * factor) / (f32)period;
phase = ((FlashParameters *)config)->unk64;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[5] = ((FlashParameters *)config)->unk60 * factor;

            if (firstFrame) {
                *particle = effMiscRand(NULL) % (u32)life;
                particleData[3] = 0.0f + particleData[3] + particleData[4] * (f32)(*particle % period);
            } else {
                *particle = 0;
            }
            births--;
            continue;
        }
        if (age >= life) {
            s32 vertex;
            for (vertex = 0; vertex < 4; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            *particle = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 distance;
            f32 fade;
            f32 sine, cosine;
            if (particleData[1] > zero) distance = time * (0.0f + particleData[1] + half * (acceleration * time));
else distance = time * (0.0f + particleData[1] - half * (acceleration * time));
distance += particleData[2];
if (age < period) particleData[3] = particleData[3] + particleData[4];
effectVuLoad10(&gEffectVuOnes);
__asm__ volatile(
    "vmove.xyzw $vf11, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale10(particleData[3]);
effectVuStore10(&lengthVector);
__asm__ volatile(
    "vmove.xyzw $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale10(particleData[5]);
effectVuStore10(&widthVector);
direction.lane[0] = cosf(distance);
direction.lane[2] = sinf(distance);
effectVuLoad10(&direction);
__asm__ volatile(
    "vmove.xyzw $vf12, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
cosine = effectVuGetX10();
sine = effectVuGetZ10();
effectVuSetX10(sine);
effectVuSetZ10(-cosine);
__asm__ volatile(
    "vmove.xyzw $vf11, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad10(&widthVector);
__asm__ volatile(
    "vmul.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&widthVector);
__asm__ volatile(
    "vmove.xyzw $vf10, $vf12 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad11(&lengthVector);
__asm__ volatile(
    "vmul.xyzw $vf10, $vf10, $vf11 \n"
    "vmove.xyzw $vf12, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad10(&widthVector);
__asm__ volatile(
    "vmove.xyzw $vf11, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[2].x = gEffectVuResult.lane[0];
vertices[2].y = gEffectVuResult.lane[1];
vertices[2].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyz $vf11, $vf0, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore11(&gEffectVuResult);
vertices[3].x = gEffectVuResult.lane[0];
vertices[3].y = gEffectVuResult.lane[1];
vertices[3].z = gEffectVuResult.lane[2];
effectVuLoad10(&widthVector);
__asm__ volatile(
    "vmove.xyzw $vf11, $vf10 \n"
    "vadd.xyzw $vf10, $vf10, $vf12 \n"
    "vsub.xyz $vf11, $vf0, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[0].x = gEffectVuResult.lane[0];
vertices[0].y = gEffectVuResult.lane[1];
vertices[0].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vadd.xyzw $vf11, $vf11, $vf12 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore11(&gEffectVuResult);
vertices[1].x = gEffectVuResult.lane[0];
vertices[1].y = gEffectVuResult.lane[1];
vertices[1].z = gEffectVuResult.lane[2];

            if (age < fadeIn) fade = (f32)age / (f32)fadeIn;
            else if (age > fadeOut) fade = (f32)(life - age) / (f32)(life - fadeOut);
            else fade = unit;
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, outerPacked \n"
        : "=&r"(transfer), "=m"(outerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[0] = outerPacked;
            colors[1] = outerPacked;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, innerPacked \n"
        : "=&r"(transfer), "=m"(innerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[2] = innerPacked;
            colors[3] = innerPacked;
            *particle = age + 1;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) ((RpGeometry *)geometry)->lockedSinceLastInst |= 1;
    }
}


// FUN_0033C960
void FUN_0033c960(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033cb20 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on

// FUN_0033CB20
void FUN_0033cb20(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 6;
    }
}
#pragma opt_loop_invariants off


/* Removing this loses FUN_0033cc10 (MATCH nd0 -> MISMATCH nd142) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033CC10
void FUN_0033cc10(int owner, int params)
{
    u32 count;
    EffGeometryBlock *model;
    RpGeometry *geometry;
    u32 index;
    MdlEffectUvQuad *quad;
    MdlEffectQuadOwner *effect;

    effect = (MdlEffectQuadOwner *)owner;
    count = ((MdlEffectQuadCount *)params)->count;
    if (count != 0) {
        RpGeometryLock(effect->model->atomic->geometry, 0xff0);
        quad = (MdlEffectUvQuad *)effect->model->atomic->geometry->texCoords[0];
        for (index = 0; index < count;) {
            if ((index & 1) != 0) {
                quad->u0 = 0.0f;
                quad->v0 = 0.0f;
                quad->u1 = 0.5f;
                quad->v1 = 0.0f;
                quad->u2 = 0.0f;
                quad->v2 = 1.0f;
                quad->u3 = 0.5f;
                quad->v3 = 1.0f;
            } else {
                quad->u0 = 0.5f;
                quad->v0 = 0.0f;
                quad->u1 = 1.0f;
                quad->v1 = 0.0f;
                quad->u2 = 0.5f;
                quad->v2 = 1.0f;
                quad->u3 = 1.0f;
                quad->v3 = 1.0f;
            }
            index = index + 1;
            quad = quad + 1;
        }
        model = effect->model;
        geometry = model->atomic->geometry;
        RpGeometryUnlock(geometry);
        if ((model->kind & 4) != 0) {
            geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
        }
    }
}
#pragma opt_loop_invariants off


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033CD20
FlashTexturedDirectionalState *FUN_0033cd20(const FlashParameters *config, int texture)
{
    EffGeometryBlock *geometry;
    RwTexture *defaultTexture;
    FlashTexturedDirectionalAllocation *allocation;
    FlashTexturedDirectionalState *header;
    FlashTexturedDirectionalState *state;

    allocation = RwMalloc(config->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = FUN_003233a0((u16)config->vertexCount, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    state->geometry = geometry;
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x13);
        RpMaterialSetTexture((RpMaterial *)state->geometry->material, defaultTexture);
    } else {
        GeometryBlockSetTextureFromHandle(state->geometry, texture);
    }
    FUN_0033cc10((u32)state, (int)config);
    return state;
}
#pragma pop


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033CE10
FlashTexturedDirectionalState *FUN_0033ce10(int object)
{
    FlashBlock *source;
    FlashParameters *params;
    EffGeometryBlock *geometry;
    FlashTexturedDirectionalAllocation *allocation;
    FlashTexturedDirectionalState *header;
    FlashTexturedDirectionalState *state;

    source = ((MdlEffectFlashOwner *)object)->source;
    params = ((MdlEffectFlashOwner *)object)->params;
    allocation = RwMalloc(params->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = GeometryCloneBlock(source->geometry);
    state->geometry = geometry;
    FUN_0033cc10((u32)state, (int)params);
    return state;
}
#pragma pop

// FUN_0033CEB0
void FUN_0033ceb0(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


// Emits quads from the direction, length and width vectors (no centre) for one textured flash effect.
// FUN_0033CF00
void FlashTexturedEmitDirectionalQuads(u8 *effect)
{
    u32 innerWord, outerWord, outerPacked, innerPacked;
    EffectVuVector innerColor, outerColor;
    EffectVuVector direction, widthVector, lengthVector;
    s32 firstFrame, count, index, fadeIn, fadeOut, initialAge, terminalAge, ageStep, recycle;
    u8 *state, *config;
    EffGeometryBlock *geometryBlock;
    s32 *particle;
    f32 *particleData;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    f32 acceleration, phase, factor, fullTurn, unit, zero, half, byteScale, normalization;
    const u32 *colorInput;
    u32 frame, lastFrame;
    s32 births;

    config = ((FlashEffect *)effect)->parameters;
    lastFrame = ((FlashParameters *)config)->lastFrame;
    frame = ((FlashEffect *)effect)->frame;
    if (lastFrame < frame && lastFrame != 0) return;
    state = ((FlashEffect *)effect)->state;
    particle = *(s32 **)state;
    geometryBlock = ((FlashBlock *)state)->geometry;
    count = ((FlashParameters *)config)->vertexCount;
    life = ((FlashParameters *)config)->life;
    if (life == 0) return;
    if (((FlashParameters *)config)->unk84.reverse) {
        initialAge = life; terminalAge = 0; ageStep = -1;
        fadeIn = (s32)((1.0f - ((FlashParameters *)config)->fadeOut) * (f32)life);
        fadeOut = (s32)((1.0f - ((FlashParameters *)config)->fadeIn) * (f32)life);
    } else {
        initialAge = 0; terminalAge = life; ageStep = 1;
        fadeIn = (s32)(((FlashParameters *)config)->fadeIn * (f32)life);
        fadeOut = (s32)(((FlashParameters *)config)->fadeOut * (f32)life);
    }
    if (((FlashParameters *)config)->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = ((FlashParameters *)config)->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 10);
    vertices = (FlashVertex*)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    direction.lane[1] = zero;
    direction.lane[3] = zero;
    innerWord = ((FlashParameters *)config)->innerColor;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = ((FlashParameters *)config)->outerColor;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);
    acceleration = ((FlashParameters *)config)->unk80;
    recycle = ((FlashParameters *)config)->recycle;
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle += 6, vertices += 4, colors += 4) {
        s32 age = *particle;
        particleData = (f32 *)particle;
        if (age == -2) continue;
        if (age == -1) {
            if (births == 0) continue;
            particleData[2] = fullTurn * effMiscRandFloat(NULL);
phase = ((FlashParameters *)config)->unk6C;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[3] = ((FlashParameters *)config)->unk68 * factor;
phase = ((FlashParameters *)config)->unk74;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[4] = ((FlashParameters *)config)->unk70.scalar * factor;
phase = ((FlashParameters *)config)->unk7C;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[1] = ((FlashParameters *)config)->unk78 * factor;
phase = ((FlashParameters *)config)->unk64;
factor = 0.0f + (unit - phase) + phase * effMiscRandFloat(NULL);
particleData[5] = ((FlashParameters *)config)->unk60 * factor;

            if (firstFrame) {
                *particle = effMiscRand(NULL) % (u32)life;

            } else {
                *particle = initialAge;
            }
            births--;
            continue;
        }
        if (age == terminalAge) {
            s32 vertex;
            for (vertex = 0; vertex < 4; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            *particle = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 distance;
            f32 fade;
            f32 sine, cosine;
            phase = particleData[2];
if (acceleration < zero) {
    f32 maximum = half * (-particleData[1] / (half * acceleration));
    if (time > maximum) time = maximum;
}
distance = time * (0.0f + particleData[1] + half * (acceleration * time));
distance += particleData[4];
direction.lane[0] = cosf(phase);
direction.lane[2] = sinf(phase);
effectVuLoad10(&direction);
__asm__ volatile(
    "vmove.xyzw $vf11, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale10(particleData[3]);
effectVuStore10(&lengthVector);
__asm__ volatile(
    "vmove.xyzw $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale10(distance);
__asm__ volatile(
    "vmove.xyzw $vf12, $vf10 \n"
    "vmove.xyzw $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
cosine = effectVuGetX10();
sine = effectVuGetZ10();
effectVuSetX10(sine);
effectVuSetZ10(-cosine);
effectVuScale10(particleData[5]);
effectVuStore10(&widthVector);
effectVuLoad10(&lengthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf12 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad11(&widthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[0].x = gEffectVuResult.lane[0];
vertices[0].y = gEffectVuResult.lane[1];
vertices[0].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[1].x = gEffectVuResult.lane[0];
vertices[1].y = gEffectVuResult.lane[1];
vertices[1].z = gEffectVuResult.lane[2];
effectVuLoad10(&lengthVector);
__asm__ volatile(
    "vsub.xyz $vf10, $vf0, $vf10 \n"
    "vadd.xyzw $vf10, $vf10, $vf12 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad11(&widthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[2].x = gEffectVuResult.lane[0];
vertices[2].y = gEffectVuResult.lane[1];
vertices[2].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[3].x = gEffectVuResult.lane[0];
vertices[3].y = gEffectVuResult.lane[1];
vertices[3].z = gEffectVuResult.lane[2];

            if (age < fadeIn) fade = (f32)age / (f32)fadeIn;
            else if (age > fadeOut) fade = (f32)(life - age) / (f32)(life - fadeOut);
            else fade = unit;
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, outerPacked \n"
        : "=&r"(transfer), "=m"(outerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[0] = outerPacked;
            colors[1] = outerPacked;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, innerPacked \n"
        : "=&r"(transfer), "=m"(innerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[2] = innerPacked;
            colors[3] = innerPacked;
            *particle = age + ageStep;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) ((RpGeometry *)geometry)->lockedSinceLastInst |= 1;
    }
}


// FUN_0033D6D0
void FUN_0033d6d0(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033d890 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033D890
void FUN_0033d890(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 10;
    }
}
#pragma opt_loop_invariants off


/* Removing this loses FUN_0033d980 (MATCH nd0 -> MISMATCH nd142) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033D980
void FUN_0033d980(int owner, int params)
{
    u32 count;
    EffGeometryBlock *model;
    RpGeometry *geometry;
    u32 index;
    MdlEffectUvQuad *quad;
    MdlEffectQuadOwner *effect;

    effect = (MdlEffectQuadOwner *)owner;
    count = ((MdlEffectQuadCount *)params)->count;
    if (count != 0) {
        RpGeometryLock(effect->model->atomic->geometry, 0xff0);
        quad = (MdlEffectUvQuad *)effect->model->atomic->geometry->texCoords[0];
        for (index = 0; index < count;) {
            if ((index & 1) != 0) {
                quad->u0 = 0.0f;
                quad->v0 = 0.0f;
                quad->u1 = 0.5f;
                quad->v1 = 0.0f;
                quad->u2 = 0.0f;
                quad->v2 = 1.0f;
                quad->u3 = 0.5f;
                quad->v3 = 1.0f;
            } else {
                quad->u0 = 0.5f;
                quad->v0 = 0.0f;
                quad->u1 = 1.0f;
                quad->v1 = 0.0f;
                quad->u2 = 0.5f;
                quad->v2 = 1.0f;
                quad->u3 = 1.0f;
                quad->v3 = 1.0f;
            }
            index = index + 1;
            quad = quad + 1;
        }
        model = effect->model;
        geometry = model->atomic->geometry;
        RpGeometryUnlock(geometry);
        if ((model->kind & 4) != 0) {
            geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
        }
    }
}
#pragma opt_loop_invariants off


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033DA90
FlashCenteredStripState *FUN_0033da90(const FlashParameters *config, int texture)
{
    EffGeometryBlock *geometry;
    RwTexture *defaultTexture;
    FlashCenteredStripAllocation *allocation;
    FlashCenteredStripState *header;
    FlashCenteredStripState *state;

    allocation = RwMalloc(config->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = FUN_003233a0((u16)config->vertexCount, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    state->geometry = geometry;
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x12);
        RpMaterialSetTexture((RpMaterial *)state->geometry->material, defaultTexture);
    } else {
        GeometryBlockSetTextureFromHandle(state->geometry, texture);
    }
    FUN_0033d980((u32)state, (int)config);
    return state;
}
#pragma pop


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033DB80
FlashCenteredStripState *FUN_0033db80(int object)
{
    FlashBlock *source;
    FlashParameters *params;
    EffGeometryBlock *geometry;
    FlashCenteredStripAllocation *allocation;
    FlashCenteredStripState *header;
    FlashCenteredStripState *state;

    source = ((MdlEffectFlashOwner *)object)->source;
    params = ((MdlEffectFlashOwner *)object)->params;
    allocation = RwMalloc(params->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = GeometryCloneBlock(source->geometry);
    state->geometry = geometry;
    FUN_0033d980((u32)state, (int)params);
    return state;
}
#pragma pop


// FUN_0033DC20
void FUN_0033dc20(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


// Emits centred-strip flash quads from the centre, direction and width vectors.
// FUN_0033DC70
void FlashCenteredStripEmitQuads(u8 *effect)
{
    u32 innerWord, outerWord, outerPacked, innerPacked;
    EffectVuVector innerColor, outerColor;
    EffectVuVector center, direction, widthVector;
    s32 firstFrame, count, index, fadeIn, fadeOut, recycle;
    u8 *state, *config;
        EffGeometryBlock *geometryBlock;
    s32 *particle;
    f32 *particleData;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    f32 acceleration, phase, factor, endpoint, inclination, fullTurn, unit, zero, half, byteScale, normalization, cosine, radialPosition;
    const u32 *colorInput;
    u32 frame, lastFrame;
    s32 births;

    config = ((FlashEffect *)effect)->parameters;
    lastFrame = ((FlashParameters *)config)->lastFrame;
    frame = ((FlashEffect *)effect)->frame;
    if (lastFrame < frame && lastFrame != 0) return;
    state = ((FlashEffect *)effect)->state;
    particle = *(s32 **)state;
    geometryBlock = ((FlashBlock *)state)->geometry;
    count = ((FlashParameters *)config)->vertexCount;
    life = ((FlashParameters *)config)->life;
    if (life == 0) return;

    if (((FlashParameters *)config)->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = ((FlashParameters *)config)->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 10);
    vertices = (FlashVertex*)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    center.lane[1] = zero;
    center.lane[3] = zero;
    innerWord = ((FlashParameters *)config)->innerColor;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = ((FlashParameters *)config)->outerColor;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);

fadeIn = (s32)(((FlashParameters *)config)->fadeIn * (f32)life);
fadeOut = (s32)(((FlashParameters *)config)->fadeOut * (f32)life);
    acceleration = ((FlashParameters *)config)->unkA0;
    recycle = ((FlashParameters *)config)->recycle;
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle += 10, vertices += 4, colors += 4) {
        s32 age = *particle;
        particleData = (f32 *)particle;
        if (age == -2) continue;
        if (age == -1) {
            if (births == 0) continue;
            particleData[1] = fullTurn * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk6C;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk68 * factor;
inclination = ((FlashParameters *)config)->unk74;
 factor = 0.0f + (unit - inclination) + inclination * effMiscRandFloat(NULL);
 endpoint = ((FlashParameters *)config)->unk70.scalar * factor;
particleData[3] = cosine;
particleData[4] = (endpoint - cosine) / (f32)life;
cosine = ((FlashParameters *)config)->unk7C;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk78 * factor;
inclination = ((FlashParameters *)config)->unk84.scalar;
 factor = 0.0f + (unit - inclination) + inclination * effMiscRandFloat(NULL);
 endpoint = ((FlashParameters *)config)->unk80 * factor;
particleData[5] = cosine;
particleData[6] = (endpoint - cosine) / (f32)life;
cosine = ((FlashParameters *)config)->unk8C;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk88 * factor;
inclination = ((FlashParameters *)config)->unk94.scalar;
 factor = 0.0f + (unit - inclination) + inclination * effMiscRandFloat(NULL);
 endpoint = ((FlashParameters *)config)->unk90 * factor;
particleData[7] = cosine;
particleData[8] = (endpoint - cosine) / (f32)life;
cosine = ((FlashParameters *)config)->unk64;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
particleData[9] = ((FlashParameters *)config)->unk60 * factor;
cosine = ((FlashParameters *)config)->unk9C;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
particleData[2] = ((FlashParameters *)config)->unk98 * factor;

if (firstFrame) {
    f32 remainder = (f32)(u32)(effMiscRand(NULL) % (u32)life);
    particleData[3] = particleData[3] + particleData[4] * remainder;
    particleData[5] = particleData[5] + particleData[6] * remainder;
    particleData[7] = particleData[7] + particleData[8] * remainder;
    *particle = (s32)remainder;
} else { *particle = 0; }

            births--;
            continue;
        }
        if (age >= life) {
            s32 vertex;
            for (vertex = 0; vertex < 4; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            *particle = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 fade;
            f32 sine;
            factor = 0.0f + particleData[2] + half * (acceleration * time);
phase = time * factor;
phase += particleData[1];
inclination = particleData[7];
radialPosition = particleData[5];
cosine = cosf(phase);
sine = sinf(phase);
center.lane[0] = cosine * radialPosition;
center.lane[2] = sine * radialPosition;
direction.lane[0] = cosine * inclination;
direction.lane[1] = unit - inclination;
direction.lane[2] = sine * inclination;
effectVuLoad10(&direction);
__asm__ volatile(
    "vmul.xyz $vf2, $vf10, $vf10 \n"
    "vmulax.w $ACC, $vf0, $vf2x \n"
    "vmadday.w $ACC, $vf0, $vf2y \n"
    "vmaddz.w $vf2, $vf0, $vf2z \n"
    "vrsqrt $Q, $vf0w, $vf2w \n"
    "vwaitq \n"
    "vmulq.xyz $vf10, $vf10, $Q \n"
    "vmove.xyzw $vf12, $vf10 \n"
    : :  : "$vf2", "$vf10", "$vf12", "ACC", "Q");
direction.lane[0] = sine;
direction.lane[1] = zero;
direction.lane[2] = -cosine;
effectVuLoad10(&direction);
effectVuScale10(particleData[9]);
effectVuStore10(&widthVector);
effectVuLoad10(&center);
effectVuLoad11(&widthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[2].x = gEffectVuResult.lane[0];
vertices[2].y = gEffectVuResult.lane[1];
vertices[2].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[3].x = gEffectVuResult.lane[0];
vertices[3].y = gEffectVuResult.lane[1];
vertices[3].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vmove.xyzw $vf11, $vf12 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale11(particleData[3]);
effectVuLoad10(&center);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad11(&widthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[0].x = gEffectVuResult.lane[0];
vertices[0].y = gEffectVuResult.lane[1];
vertices[0].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[1].x = gEffectVuResult.lane[0];
vertices[1].y = gEffectVuResult.lane[1];
vertices[1].z = gEffectVuResult.lane[2];
particleData[3] = particleData[3] + particleData[4];
particleData[7] = particleData[7] + particleData[8];
particleData[5] = particleData[5] + particleData[6];

            if (age < fadeIn) fade = (f32)age / (f32)fadeIn;
            else if (age > fadeOut) fade = (f32)(life - age) / (f32)(life - fadeOut);
            else fade = unit;
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, outerPacked \n"
        : "=&r"(transfer), "=m"(outerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[0] = outerPacked;
            colors[1] = outerPacked;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, innerPacked \n"
        : "=&r"(transfer), "=m"(innerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[2] = innerPacked;
            colors[3] = innerPacked;
            *particle = age + 1;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) ((RpGeometry *)geometry)->lockedSinceLastInst |= 1;
    }
}


// FUN_0033E540
void FUN_0033e540(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033e700 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033E700
void FUN_0033e700(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 11;
    }
}
#pragma opt_loop_invariants off


/* Separate header and live state views (propagation nd 3). */
#pragma push
#pragma opt_propagation off
// FUN_0033E7F0
FlashBoxState *FUN_0033e7f0(const FlashParameters *config)
{
    FlashBoxAllocation *allocation;
    FlashBoxState *header;
    FlashBoxState *state;
    EffGeometryBlock *geometry;

    allocation = RwMalloc(config->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->header;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = FUN_003233a0((u16)config->vertexCount, 3, 5, kEffectTriIndices5, 0x48);
    state->geometry = geometry;
    return state;
}
#pragma pop


// FUN_0033E890
void FUN_0033e890(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


// Emits box flash quads from the centre, direction, length and width vectors.
/* measured: retail hoists the loop-invariant constants; without opt_loop_invariants the function
 * differs in 507 words. */
// FUN_0033E8E0
#pragma push
#pragma opt_loop_invariants on
void FlashBoxEmitQuads(u8 *effect)
{
    u32 innerWord, outerWord, outerPacked, innerPacked;
    EffectVuVector innerColor, outerColor;
    EffectVuVector center, direction, lengthVector, widthVector;
    s32 firstFrame, count, index, fadeIn, fadeOut, recycle;
    u8 *state, *config;
        EffGeometryBlock *geometryBlock;
    s32 *particle;
    f32 *particleData;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    f32 acceleration, phase, factor, endpoint, inclination, fullTurn, unit, zero, half, byteScale, normalization, cosine, radialPosition;
    const u32 *colorInput;
    u32 frame, lastFrame;
    s32 births;

    config = ((FlashEffect *)effect)->parameters;
    lastFrame = ((FlashParameters *)config)->lastFrame;
    frame = ((FlashEffect *)effect)->frame;
    if (lastFrame < frame && lastFrame != 0) return;
    state = ((FlashEffect *)effect)->state;
    particle = *(s32 **)state;
    geometryBlock = ((FlashBlock *)state)->geometry;
    count = ((FlashParameters *)config)->vertexCount;
    life = ((FlashParameters *)config)->life;
    if (life == 0) return;

    if (((FlashParameters *)config)->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = ((FlashParameters *)config)->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 10);
    vertices = (FlashVertex*)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    center.lane[1] = zero;
    center.lane[3] = zero;
    innerWord = ((FlashParameters *)config)->innerColor & 0x00ffffff;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = ((FlashParameters *)config)->outerColor & 0x00ffffff;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);

fadeIn = (s32)(((FlashParameters *)config)->fadeIn * (f32)life);
fadeOut = (s32)(((FlashParameters *)config)->fadeOut * (f32)life);
    acceleration = ((FlashParameters *)config)->unkA4;
    recycle = ((FlashParameters *)config)->recycle;
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle += 11, vertices += 5, colors += 5) {
        s32 age = *particle;
        particleData = (f32 *)particle;
        if (age == -2) continue;
        if (age == -1) {
            if (births == 0) continue;
            particleData[1] = fullTurn * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk70.scalar;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk6C * factor;
inclination = ((FlashParameters *)config)->unk78;
 factor = 0.0f + (unit - inclination) + inclination * effMiscRandFloat(NULL);
 endpoint = ((FlashParameters *)config)->unk74 * factor;
particleData[3] = cosine;
particleData[4] = (endpoint - cosine) / (f32)life;
cosine = ((FlashParameters *)config)->unk80;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk7C * factor;
inclination = ((FlashParameters *)config)->unk88;
 factor = 0.0f + (unit - inclination) + inclination * effMiscRandFloat(NULL);
 endpoint = ((FlashParameters *)config)->unk84.scalar * factor;
particleData[5] = cosine;
particleData[6] = (endpoint - cosine) / (f32)life;
cosine = ((FlashParameters *)config)->unk90;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
cosine = ((FlashParameters *)config)->unk8C * factor;
inclination = ((FlashParameters *)config)->unk98;
 factor = 0.0f + (unit - inclination) + inclination * effMiscRandFloat(NULL);
 endpoint = ((FlashParameters *)config)->unk94.scalar * factor;
particleData[7] = cosine;
particleData[8] = (endpoint - cosine) / (f32)life;
cosine = ((FlashParameters *)config)->unk68;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
particleData[9] = ((FlashParameters *)config)->unk60 * factor;
particleData[10] = ((FlashParameters *)config)->unk64 * factor;
cosine = ((FlashParameters *)config)->unkA0;
factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
particleData[2] = ((FlashParameters *)config)->unk9C * factor;

if (firstFrame) {
    f32 remainder = (f32)(u32)(effMiscRand(NULL) % (u32)life);
    particleData[3] = particleData[3] + particleData[4] * remainder;
    particleData[5] = particleData[5] + particleData[6] * remainder;
    particleData[7] = particleData[7] + particleData[8] * remainder;
    *particle = (s32)remainder;
} else { *particle = 0; }

            births--;
            continue;
        }
        if (age >= life) {
            s32 vertex;
            for (vertex = 0; vertex < 5; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            *particle = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 fade;
            f32 sine;
            factor = 0.0f + particleData[2] + half * (acceleration * time);
phase = time * factor;
phase += particleData[1];
inclination = particleData[7];
radialPosition = particleData[5];
cosine = cosf(phase);
sine = sinf(phase);
center.lane[0] = cosine * radialPosition;
center.lane[2] = sine * radialPosition;
direction.lane[0] = cosine * inclination;
direction.lane[1] = unit - inclination;
direction.lane[2] = sine * inclination;
effectVuLoad10(&direction);
__asm__ volatile(
    "vmul.xyz $vf2, $vf10, $vf10 \n"
    "vmulax.w $ACC, $vf0, $vf2x \n"
    "vmadday.w $ACC, $vf0, $vf2y \n"
    "vmaddz.w $vf2, $vf0, $vf2z \n"
    "vrsqrt $Q, $vf0w, $vf2w \n"
    "vwaitq \n"
    "vmulq.xyz $vf10, $vf10, $Q \n"
    "vmove.xyzw $vf12, $vf10 \n"
    : :  : "$vf2", "$vf10", "$vf12", "ACC", "Q");
direction.lane[0] = sine;
direction.lane[1] = zero;
direction.lane[2] = -cosine;
effectVuLoad10(&direction);
__asm__ volatile(
    "vmove.xyzw $vf11, $vf10 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale10(particleData[9]);
effectVuScale11(particleData[10]);
effectVuStore10(&lengthVector);
effectVuStore11(&widthVector);
effectVuLoad10(&center);
effectVuStore10(&gEffectVuResult);
vertices[3].x = gEffectVuResult.lane[0];
vertices[3].y = gEffectVuResult.lane[1];
vertices[3].z = gEffectVuResult.lane[2];
effectVuLoad11(&lengthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[2].x = gEffectVuResult.lane[0];
vertices[2].y = gEffectVuResult.lane[1];
vertices[2].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[4].x = gEffectVuResult.lane[0];
vertices[4].y = gEffectVuResult.lane[1];
vertices[4].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vmove.xyzw $vf11, $vf12 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuScale11(particleData[3]);
effectVuLoad10(&center);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuLoad11(&widthVector);
__asm__ volatile(
    "vadd.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[0].x = gEffectVuResult.lane[0];
vertices[0].y = gEffectVuResult.lane[1];
vertices[0].z = gEffectVuResult.lane[2];
__asm__ volatile(
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    "vsub.xyzw $vf10, $vf10, $vf11 \n"
    : :  : "$vf10", "$vf11", "$vf12");
effectVuStore10(&gEffectVuResult);
vertices[1].x = gEffectVuResult.lane[0];
vertices[1].y = gEffectVuResult.lane[1];
vertices[1].z = gEffectVuResult.lane[2];
particleData[3] = particleData[3] + particleData[4];
particleData[7] = particleData[7] + particleData[8];
particleData[5] = particleData[5] + particleData[6];

            if (age < fadeIn) fade = (f32)age / (f32)fadeIn;
            else if (age > fadeOut) fade = (f32)(life - age) / (f32)(life - fadeOut);
            else fade = unit;
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, outerPacked \n"
        : "=&r"(transfer), "=m"(outerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            colors[0] = outerPacked;
            colors[1] = outerPacked;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2 \n"
        "vmulx.xyzw $vf10, $vf10, $vf2x \n"
        "vftoi0.xyzw $vf10, $vf10 \n"
        "qmfc2.ni %0, $vf10 \n"
        "ppach %0, $zero, %0 \n"
        "ppacb %0, $zero, %0 \n"
        "sw %0, innerPacked \n"
        : "=&r"(transfer), "=m"(innerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
}

            {
                u32 innerValue = innerPacked;
                u32 alpha;
                if ((index & 1) != 0) {
                    colors[3] = innerValue | 0xff000000;
                    alpha = ((u32)(128.0f * fade)) << 24;
                    colors[2] = alpha;
                    colors[4] = alpha;
                } else {
                    colors[3] = innerValue | 0x80000000;
                    alpha = ((u32)(byteScale * fade)) << 24;
                    colors[2] = alpha;
                    colors[4] = alpha;
                }
            }
            *particle = age + 1;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) ((RpGeometry *)geometry)->lockedSinceLastInst |= 1;
    }
}
#pragma pop


// FUN_0033F2E0
void FUN_0033f2e0(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_0033f4a0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033F4A0
void FlashAgedBoxUpdateGeometry(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 8;
    }
}
#pragma opt_loop_invariants off


/* Removing this loses FUN_0033f590 (MATCH nd0 -> MISMATCH nd142) - measured W161. */
#pragma opt_loop_invariants on
// FUN_0033F590
void FUN_0033f590(int owner, int params)
{
    u32 count;
    EffGeometryBlock *model;
    RpGeometry *geometry;
    u32 index;
    MdlEffectUvQuad *quad;
    MdlEffectQuadOwner *effect;

    effect = (MdlEffectQuadOwner *)owner;
    count = ((MdlEffectQuadCount *)params)->count;
    if (count != 0) {
        RpGeometryLock(effect->model->atomic->geometry, 0xff0);
        quad = (MdlEffectUvQuad *)effect->model->atomic->geometry->texCoords[0];
        for (index = 0; index < count;) {
            if ((index & 1) != 0) {
                quad->u0 = 0.0f;
                quad->v0 = 0.0f;
                quad->u1 = 0.5f;
                quad->v1 = 0.0f;
                quad->u2 = 0.0f;
                quad->v2 = 1.0f;
                quad->u3 = 0.5f;
                quad->v3 = 1.0f;
            } else {
                quad->u0 = 0.5f;
                quad->v0 = 0.0f;
                quad->u1 = 1.0f;
                quad->v1 = 0.0f;
                quad->u2 = 0.5f;
                quad->v2 = 1.0f;
                quad->u3 = 1.0f;
                quad->v3 = 1.0f;
            }
            index = index + 1;
            quad = quad + 1;
        }
        model = effect->model;
        geometry = model->atomic->geometry;
        RpGeometryUnlock(geometry);
        if ((model->kind & 4) != 0) {
            geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
        }
    }
}
#pragma opt_loop_invariants off


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033F6A0
FlashAgedBoxState *FUN_0033f6a0(const FlashParameters *config, int texture)
{
    EffGeometryBlock *geometry;
    RwTexture *defaultTexture;
    FlashAgedBoxAllocation *allocation;
    FlashAgedBoxState *header;
    FlashAgedBoxState *state;

    allocation = RwMalloc(config->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = FUN_003233a0((u16)config->vertexCount, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    state->geometry = geometry;
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x13);
        RpMaterialSetTexture((RpMaterial *)state->geometry->material, defaultTexture);
    } else {
        GeometryBlockSetTextureFromHandle(state->geometry, texture);
    }
    FUN_0033f590((u32)state, (int)config);
    return state;
}
#pragma pop


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_0033F780
FlashAgedBoxState *FUN_0033f780(int object)
{
    FlashBlock *source;
    FlashParameters *params;
    EffGeometryBlock *geometry;
    FlashAgedBoxAllocation *allocation;
    FlashAgedBoxState *header;
    FlashAgedBoxState *state;

    source = ((MdlEffectFlashOwner *)object)->source;
    params = ((MdlEffectFlashOwner *)object)->params;
    allocation = RwMalloc(params->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = GeometryCloneBlock(source->geometry);
    state->geometry = geometry;
    FUN_0033f590((u32)state, (int)params);
    return state;
}
#pragma pop


// FUN_0033F810
void FUN_0033f810(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


static inline f32 flashRandomFactor(f32 unit, f32 variation)
{
    return 0.0f + (unit - variation) + variation * effMiscRandFloat(NULL);
}

/* Emit the four-vertex strip quads of the aged box flash: each particle has an age, an angular velocity and angle,
 * a length, an expanding radius and a width; the age counts down when the reverse flag is set. The scale and lane transfers of the
 * update path are the fixed-`$2` EFFECT_VU_SCALE10_MEM_V0 / EFFECT_VU_FLOAT_TRANSFER_V0 macros: the address of `direction` then lives in `$v1` as in retail (compiler-allocated
 * transfers put it in `$v0`, nd 16). The six spawn blends are one multi-user helper (each use then has its own register), the update
 * temporaries (`time`, `distance`, `fade`) are function-scope and the declaration order is the best of a hill climb over all locals. */
// FUN_0033F860
void FlashAgedBoxEmitQuads(u8 *effect)
{
    u32 innerWord;
    u32 outerWord;
    u32 outerPacked;
    u32 innerPacked;
    EffectVuVector innerColor;
    EffectVuVector outerColor;
    EffectVuVector direction;
    EffectVuVector widthVector;
    EffectVuVector lengthVector;
    s32 firstFrame;
    s32 count;
    s32 index;
    s32 fadeIn;
    s32 fadeOut;
    s32 initialAge;
    s32 terminalAge;
    f32 acceleration;
    s32 recycle;
    FlashAgedBoxState *state;
    f32 distance;
    FlashEffect *flash = (FlashEffect *)effect;
    FlashParameters *config;
    EffGeometryBlock *geometryBlock;
    FlashAgedBoxParticle *particle;
    s32 life;
    FlashVertex *vertices;
    u32 *colors;
    s32 ageStep;
    f32 phase;
    f32 factor;
    f32 inclination;
    f32 fullTurn;
    f32 unit;
    f32 zero;
    f32 normalization;
    f32 radius;
    f32 endpoint;
    f32 cosine;
    f32 sine;
    const u32 *colorInput;
    u32 frame;
    u32 lastFrame;
    f32 half;
    s32 births;
    f32 time;
    f32 byteScale;
    f32 fade;

    config = (FlashParameters *)flash->parameters;
    lastFrame = config->lastFrame;
    frame = flash->frame;
    if (lastFrame < frame && lastFrame != 0) return;
    state = (FlashAgedBoxState *)flash->state;
    particle = state->particles;
    geometryBlock = state->geometry;
    count = config->vertexCount;
    life = config->life;
    if (life == 0) return;
    if (config->unk94.reverse) {
        initialAge = life; terminalAge = 0; ageStep = -1;
        fadeIn = (s32)((1.0f - config->fadeOut) * (f32)life);
        fadeOut = (s32)((1.0f - config->fadeIn) * (f32)life);
    } else {
        initialAge = 0; terminalAge = life; ageStep = 1;
        fadeIn = (s32)(config->fadeIn * (f32)life);
        fadeOut = (s32)(config->fadeOut * (f32)life);
    }
    if (config->burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = config->births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 10);
    vertices = (FlashVertex*)geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32*)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    direction.lane[1] = zero;
    direction.lane[3] = zero;
    innerWord = config->innerColor;
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = config->outerColor;
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);
    acceleration = config->unk90;
    recycle = config->recycle;
    index = 0;
    fullTurn = gEffectCircleRadians;
    unit = 1.0f;
    half = 0.5f;
    byteScale = 255.0f;
    for (; index < count; index++, particle++, vertices += 4, colors += 4) {
        s32 age = particle->age;
        if (age == -2) continue;
        if (age == -1) {
            if (births == 0) continue;
            particle->angle = fullTurn * effMiscRandFloat(NULL);
            factor = flashRandomFactor(unit, config->unk6C);
            particle->length = config->unk68 * factor;
            factor = flashRandomFactor(unit, config->unk74);
            radius = config->unk70.scalar * factor;
            factor = flashRandomFactor(unit, config->unk7C);
            endpoint = config->unk78 * factor;
            particle->radius = radius;
            particle->radiusStep = (endpoint - radius) / (f32)life;
            factor = flashRandomFactor(unit, config->unk8C);
            particle->angularVelocity = config->unk88 * factor;
            factor = flashRandomFactor(unit, config->unk64);
            particle->width = config->unk60 * factor;
            factor = flashRandomFactor(unit, config->unk84.scalar);
            particle->inclination = config->unk80 * factor;
            if (firstFrame) {
                particle->age = effMiscRand(NULL) % (u32)life;
            } else {
                particle->age = initialAge;
            }
            births--;
            continue;
        }
        if (age == terminalAge) {
            s32 vertex;
            for (vertex = 0; vertex < 4; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            particle->age = recycle ? -1 : -2;
        } else {
            time = (f32)age;
            phase = particle->angle;
            if (acceleration < zero) {
                f32 maximum = half * (-particle->angularVelocity / (half * acceleration));
                if (time > maximum) time = maximum;
            }
            distance = time * (0.0f + particle->angularVelocity + half * (acceleration * time));
            radius = 0.0f + particle->radius + particle->radiusStep * time;
            inclination = particle->inclination;
            cosine = cosf(phase);
            sine = sinf(phase);
            direction.lane[0] = cosine * inclination;
            direction.lane[1] = unit - inclination;
            direction.lane[2] = sine * inclination;
            effectVuLoad10(&direction);
            __asm__ volatile(
                "vmove.xyzw $vf11, $vf10 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            EFFECT_VU_SCALE10_MEM_V0(particle->length);
            effectVuStore10(&lengthVector);
            __asm__ volatile(
                "vmove.xyzw $vf10, $vf11 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            EFFECT_VU_FLOAT_TRANSFER_V0(distance, "vmulx.xyzw $vf10, $vf10, $vf2x\n");
            effectVuStore10(&direction);
            direction.lane[0] = 0.0f + direction.lane[0] + cosine * radius;
            direction.lane[2] = 0.0f + direction.lane[2] + sine * radius;
            EFFECT_VU_FLOAT_TRANSFER_V0(sine, "vaddx.x $vf10, $vf0, $vf2x\n");
            EFFECT_VU_FLOAT_TRANSFER_V0(zero, "vaddx.y $vf10, $vf0, $vf2x\n");
            EFFECT_VU_FLOAT_TRANSFER_V0(-cosine, "vaddx.z $vf10, $vf0, $vf2x\n");
            EFFECT_VU_SCALE10_MEM_V0(particle->width);
            effectVuStore10(&widthVector);
            effectVuLoad12(&direction);
            effectVuLoad10(&lengthVector);
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf12 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            effectVuLoad11(&widthVector);
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf11 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            __asm__ volatile(
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[1].x = gEffectVuResult.lane[0];
            vertices[1].y = gEffectVuResult.lane[1];
            vertices[1].z = gEffectVuResult.lane[2];
            effectVuLoad10(&lengthVector);
            __asm__ volatile(
                "vsub.xyz $vf10, $vf0, $vf10 \n"
                "vadd.xyzw $vf10, $vf10, $vf12 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            effectVuLoad11(&widthVector);
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf11 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[2].x = gEffectVuResult.lane[0];
            vertices[2].y = gEffectVuResult.lane[1];
            vertices[2].z = gEffectVuResult.lane[2];
            __asm__ volatile(
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                : :  : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[3].x = gEffectVuResult.lane[0];
            vertices[3].y = gEffectVuResult.lane[1];
            vertices[3].z = gEffectVuResult.lane[2];

            if (age < fadeIn) fade = (f32)age / (f32)fadeIn;
            else if (age > fadeOut) fade = (f32)(life - age) / (f32)(life - fadeOut);
            else fade = unit;
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, outerPacked \n"
                    : "=&r"(transfer), "=m"(outerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
            }
            colors[0] = outerPacked;
            colors[1] = outerPacked;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, innerPacked \n"
                    : "=&r"(transfer), "=m"(innerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
            }
            colors[2] = innerPacked;
            colors[3] = innerPacked;
            particle->age = age + ageStep;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) geometry->lockedSinceLastInst |= 1;
    }
}


// FUN_00340100
void FUN_00340100(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashParameters *params = (FlashParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* Removing this loses FUN_003402c0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003402C0
void FUN_003402c0(int input)
{
    FlashEffect *effect = (FlashEffect *)input;
    FlashBlock *block = (FlashBlock *)effect->state;
    u32 *entry = (u32 *)block->particles;
    EffGeometryBlock *geometryBlock = block->geometry;
    s32 count = ((FlashParameters *)effect->parameters)->vertexCount;
    RpGeometry *geometry;
    s32 i;

    RpGeometryLock(geometryBlock->atomic->geometry, 2);
    FUN_00521408((u32)geometryBlock->atomic->geometry->morphTarget->verts, 0, geometryBlock->vertexCount * 0xC);
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    for (i = 0; i < count; i++) {
        *entry = -1;
        entry += 10;
    }
}
#pragma opt_loop_invariants off


/* opt_loop_invariants on: FUN_003403b0 596B -> 580B, under its 592B window. */
#pragma opt_loop_invariants on
// FUN_003403B0
void FUN_003403b0(int owner, int params)
{
    u32 count;
    EffGeometryBlock *model;
    RpGeometry *geometry;
    u32 index;
    MdlEffectUvPair *pair;
    MdlEffectQuadOwner *effect;
    MdlEffectUvParams *uv;

    effect = (MdlEffectQuadOwner *)owner;
    uv = (MdlEffectUvParams *)params;
    count = uv->count;
    if (count != 0) {
        RpGeometryLock(effect->model->atomic->geometry, 0xff0);
        pair = (MdlEffectUvPair *)effect->model->atomic->geometry->texCoords[0];
        for (index = 0; index < count;) {
            if ((index & 1) != 0) {
                if (uv->flip == 0) {
                    pair->quad[0].u0 = 0.5f;
                    pair->quad[0].v0 = uv->vTop;
                    pair->quad[0].u1 = 1.0f;
                    pair->quad[0].v1 = uv->vTop;
                    pair->quad[0].u2 = 0.5f;
                    pair->quad[0].v2 = 1.0f;
                    pair->quad[0].u3 = 1.0f;
                    pair->quad[0].v3 = 1.0f;
                    pair->quad[1].u0 = 0.5f;
                    pair->quad[1].v0 = uv->vBottom;
                    pair->quad[1].u1 = 1.0f;
                    pair->quad[1].v1 = uv->vBottom;
                    pair->quad[1].u2 = 0.5f;
                    pair->quad[1].v2 = 0.0f;
                    pair->quad[1].u3 = 1.0f;
                    pair->quad[1].v3 = 0.0f;
                } else {
                    pair->quad[0].u0 = 0.0f;
                    pair->quad[0].v0 = uv->vTop;
                    pair->quad[0].u1 = 1.0f;
                    pair->quad[0].v1 = uv->vTop;
                    pair->quad[0].u2 = 0.0f;
                    pair->quad[0].v2 = 1.0f;
                    pair->quad[0].u3 = 1.0f;
                    pair->quad[0].v3 = 1.0f;
                    pair->quad[1].u0 = 0.0f;
                    pair->quad[1].v0 = uv->vBottom;
                    pair->quad[1].u1 = 1.0f;
                    pair->quad[1].v1 = uv->vBottom;
                    pair->quad[1].u2 = 0.0f;
                    pair->quad[1].v2 = 0.0f;
                    pair->quad[1].u3 = 1.0f;
                    pair->quad[1].v3 = 0.0f;
                }
            } else if (uv->flip == 0) {
                pair->quad[0].u0 = 0.0f;
                pair->quad[0].v0 = uv->vTop;
                pair->quad[0].u1 = 0.5f;
                pair->quad[0].v1 = uv->vTop;
                pair->quad[0].u2 = 0.0f;
                pair->quad[0].v2 = 1.0f;
                pair->quad[0].u3 = 0.5f;
                pair->quad[0].v3 = 1.0f;
                pair->quad[1].u0 = 0.0f;
                pair->quad[1].v0 = uv->vBottom;
                pair->quad[1].u1 = 0.5f;
                pair->quad[1].v1 = uv->vBottom;
                pair->quad[1].u2 = 0.0f;
                pair->quad[1].v2 = 0.0f;
                pair->quad[1].u3 = 0.5f;
                pair->quad[1].v3 = 0.0f;
            } else {
                pair->quad[0].u0 = 0.0f;
                pair->quad[0].v0 = uv->vTop;
                pair->quad[0].u1 = 1.0f;
                pair->quad[0].v1 = uv->vTop;
                pair->quad[0].u2 = 0.0f;
                pair->quad[0].v2 = 1.0f;
                pair->quad[0].u3 = 1.0f;
                pair->quad[0].v3 = 1.0f;
                pair->quad[1].u0 = 0.0f;
                pair->quad[1].v0 = uv->vBottom;
                pair->quad[1].u1 = 1.0f;
                pair->quad[1].v1 = uv->vBottom;
                pair->quad[1].u2 = 0.0f;
                pair->quad[1].v2 = 0.0f;
                pair->quad[1].u3 = 1.0f;
                pair->quad[1].v3 = 0.0f;
            }
            index = index + 1;
            pair = pair + 1;
        }
        model = effect->model;
        geometry = model->atomic->geometry;
        RpGeometryUnlock(geometry);
        if ((model->kind & 4) != 0) {
            geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
        }
    }
}
#pragma opt_loop_invariants reset


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_00340600
FlashCenteredStripState *FUN_00340600(const FlashParameters *config, int texture)
{
    EffGeometryBlock *geometry;
    RwTexture *defaultTexture;
    FlashCenteredStripAllocation *allocation;
    FlashCenteredStripState *header;
    FlashCenteredStripState *state;

    allocation = RwMalloc(config->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = FUN_003233a0((u16)config->vertexCount, 6, 8, kEffectRibbonIndices8, 0x4c);
    state->geometry = geometry;
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x12);
        RpMaterialSetTexture((RpMaterial *)state->geometry->material, defaultTexture);
    } else {
        GeometryBlockSetTextureFromHandle(state->geometry, texture);
    }
    FUN_003403b0((u32)state, (int)config);
    return state;
}
#pragma pop


/* Separate header and live state views (propagation nd 2). */
#pragma push
#pragma opt_propagation off
// FUN_003406F0
FlashCenteredStripState *FUN_003406f0(int object)
{
    FlashBlock *source;
    FlashParameters *params;
    EffGeometryBlock *geometry;
    FlashCenteredStripAllocation *allocation;
    FlashCenteredStripState *header;
    FlashCenteredStripState *state;

    source = ((MdlEffectFlashOwner *)object)->source;
    params = ((MdlEffectFlashOwner *)object)->params;
    allocation = RwMalloc(params->vertexCount * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->state;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = GeometryCloneBlock(source->geometry);
    state->geometry = geometry;
    FUN_003403b0((u32)state, (int)params);
    return state;
}
#pragma pop

// FUN_00340790
void FUN_00340790(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


/* The textured strip kind extends the shared flash parameter block with its second texture coordinate bound, four editable palette colours and the
 * texture flip flag; the debug editor copies the edited values to the defaults block at 0x00957aa0. */
typedef struct FlashStripParameters {
    FlashParameters flash; /* +0x00 */
    f32 unkA8; /* +0xA8 */
    RwRGBA palette[4]; /* +0xAC */
    u32 extraColor[2]; /* +0xBC */
    s8 flip; /* +0xC4 */
} FlashStripParameters;
extern void func_00195710(KwlnTask *task, s32 flags, s32 value);
extern s32 iGpffff9d4c;
extern FlashStripParameters D_00957aa0;
extern KwlnTask* gEffectColorBoxTask;
extern KwlnTask *K_Draw_CreateColorBoxTask(KwlnTask *parent, RwRGBA *color);



/* Emit one frame of the textured flash strip (the P3 variant of FlashCenteredStrip with a camera-facing, texture-mapped eight-vertex strip per particle):
 * each live particle places a centre line from its cosine/sine path and widens it along the camera's side vector (the camera position crossed with the
 * strip frame's up row, which this pass resets to +Y), builds the inner quad pair from the two texture coordinate bounds (FlashStripParameters.flash.unkA4
 * and unkA8) and extends the outer edges by the remaining length. The tail is the in-game strip editor: the pad bits pick a palette colour editor
 * task, step the texture coordinate bounds or flip the texture, then publish the edited values to the defaults block. Measured: `opt_loop_invariants on`
 * is needed for the palette copy's base register (nd 4 -> 0); the constants are locals declared in retail's vreg order (acceleration, reach,
 * zero, unit, fullTurn, two, byteScale ascending) and the spawn path's spread is its own local; `bound` and `step` keep the bound and the step in
 * registers across the stores (retail loads the bound before the step and uses the step again after the store); the stack layout follows the
 * declaration order (words, vectors, spilled counters); the palette index starts before the defaults block address is formed. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003407E0
void FUN_003407e0(FlashEffect *effect)
{
    u32 innerWord;
    u32 outerWord;
    u32 extraWord0;
    u32 extraWord1;
    u32 outerPacked;
    u32 innerPacked;
    u32 extraPacked1;
    u32 extraPacked0;
    RwV3d toCamera;
    RwV3d pointA;
    RwV3d offset;
    RwV3d centerPoint;
    RwV3d pointB;
    RwV3d mid;
    RwV3d strip;
    RwV3d across;
    RwV3d delta;
    RwV3d tip1;
    RwV3d base1;
    RwV3d base4;
    RwV3d base3;
    RwV3d tip2;
    RwV3d tip4;
    RwV3d tip3;
    RwV3d base2;
    EffectVuVector innerColor;
    EffectVuVector outerColor;
    EffectVuVector center;
    EffectVuVector direction;
    EffectVuVector widthVector;
    EffectVuVector extraColor0;
    EffectVuVector extraColor1;
    s32 firstFrame;
    s32 index;
    s32 count;
    s32 fadeIn;
    s32 fadeOut;
    s32 recycle;
    const u32 *colorInput;
    f32 factor;
    f32 spread;
    FlashCenteredStripState *state;
    FlashStripParameters *config;
    EffGeometryBlock *geometryBlock;
    FlashCenteredStripParticle *particle;
    s32 life;
    RwV3d *vertices;
    u32 *colors;
    f32 lengthTop;
    f32 cosine;
    f32 sine;
    f32 acceleration;
    f32 lengthBottom;
    s32 births;
    f32 reach;
    f32 zero;
    f32 unit;
    f32 fullTurn;
    f32 half;
    f32 two;
    f32 byteScale;
    f32 phase;
    f32 inclination;
    f32 endpoint;
    f32 normalization;
    u32 frame;
    u32 lastFrame;
    f32 radialPosition;
    f32 widthOffset;

    config = (FlashStripParameters *)effect->parameters;
    lastFrame = config->flash.lastFrame;
    frame = effect->frame;
    if (lastFrame < frame && lastFrame != 0) return;
    state = (FlashCenteredStripState *)effect->state;
    particle = state->particles;
    geometryBlock = state->geometry;
    count = config->flash.vertexCount;
    life = config->flash.life;
    if (life == 0) return;

    if (config->flash.burst != 0 && frame == 0) {
        firstFrame = 1;
        births = count;
    } else {
        firstFrame = 0;
        births = config->flash.births;
    }
    RpGeometryLock(geometryBlock->atomic->geometry, 10);
    vertices = geometryBlock->atomic->geometry->morphTarget->verts;
    colors = (u32 *)geometryBlock->atomic->geometry->preLitLum;
    zero = 0.0f;
    center.lane[1] = zero;
    center.lane[3] = zero;
    innerWord = config->flash.innerColor = *(const u32 *)&config->palette[0];
    colorInput = &innerWord;
    normalization = 0.003921569f;
    effectVuUnpackColor10(colorInput, normalization);
    effectVuStore10(&innerColor);
    outerWord = config->flash.outerColor = *(const u32 *)&config->palette[3];
    effectVuUnpackColor10(&outerWord, normalization);
    effectVuStore10(&outerColor);
    extraWord0 = config->extraColor[0] = *(const u32 *)&config->palette[1];
    effectVuUnpackColor10(&extraWord0, normalization);
    effectVuStore10(&extraColor0);
    extraWord1 = config->extraColor[1] = *(const u32 *)&config->palette[2];
    effectVuUnpackColor10(&extraWord1, normalization);
    effectVuStore10(&extraColor1);

    fadeIn = (s32)(config->flash.fadeIn * (f32)life);
    fadeOut = (s32)(config->flash.fadeOut * (f32)life);
    acceleration = config->flash.unkA0;
    recycle = config->flash.recycle;
    index = 0;
    unit = 1.0f;
    fullTurn = gEffectCircleRadians;
    half = 0.5f;
    two = 2.0f;
    byteScale = 255.0f;
    for (; index < count; index++, particle++, vertices += 8, colors += 8) {
        s32 age;
        RwV3d *up;
        RwMatrix *cameraLtm;
        RwFrame *stripFrame;

        stripFrame = (RwFrame *)state->geometry->atomic->object.object.parent;
        up = &stripFrame->modelling.up;
        up->z = zero;
        up->x = zero;
        up->y = unit;
        cameraLtm = RwFrameGetLTM((RwFrame *)kwlnGetMainCamera()->object.object.parent);
        toCamera = cameraLtm->pos;
        strip.x = toCamera.y * up->z - toCamera.z * up->y;
        strip.y = toCamera.z * up->x - toCamera.x * up->z;
        strip.z = toCamera.x * up->y - toCamera.y * up->x;
        age = particle->age;
        if (age == -2) continue;
        if (age == -1) {
            if (births == 0) continue;
            particle->angle = fullTurn * effMiscRandFloat(NULL);
            cosine = config->flash.unk6C;
            factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
            cosine = config->flash.unk68 * factor;
            spread = config->flash.unk74;
            factor = 0.0f + (unit - spread) + spread * effMiscRandFloat(NULL);
            endpoint = config->flash.unk70.scalar * factor;
            particle->length = cosine;
            particle->lengthStep = (endpoint - cosine) / (f32)life;
            cosine = config->flash.unk7C;
            factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
            cosine = config->flash.unk78 * factor;
            spread = config->flash.unk84.scalar;
            factor = 0.0f + (unit - spread) + spread * effMiscRandFloat(NULL);
            endpoint = config->flash.unk80 * factor;
            particle->radius = cosine;
            particle->radiusStep = (endpoint - cosine) / (f32)life;
            cosine = config->flash.unk8C;
            factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
            cosine = config->flash.unk88 * factor;
            spread = config->flash.unk94.scalar;
            factor = 0.0f + (unit - spread) + spread * effMiscRandFloat(NULL);
            endpoint = config->flash.unk90 * factor;
            particle->inclination = cosine;
            particle->inclinationStep = (endpoint - cosine) / (f32)life;
            cosine = config->flash.unk64;
            factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
            particle->width = config->flash.unk60 * factor;
            cosine = config->flash.unk9C;
            factor = 0.0f + (unit - cosine) + cosine * effMiscRandFloat(NULL);
            particle->angularVelocity = config->flash.unk98 * factor;

            if (firstFrame) {
                f32 remainder = (f32)(u32)(effMiscRand(NULL) % (u32)life);
                particle->length = particle->length + particle->lengthStep * remainder;
                particle->radius = particle->radius + particle->radiusStep * remainder;
                particle->inclination = particle->inclination + particle->inclinationStep * remainder;
                particle->age = (s32)remainder;
            } else {
                particle->age = 0;
            }

            births--;
            continue;
        }
        if (age >= life) {
            s32 vertex;
            for (vertex = 0; vertex < 8; vertex++) {
                vertices[vertex].x = zero;
                vertices[vertex].y = zero;
                vertices[vertex].z = zero;
                colors[vertex] = 0;
            }
            particle->age = recycle ? -1 : -2;
        } else {
            f32 time = (f32)age;
            f32 fade;
            factor = 0.0f + particle->angularVelocity + half * (acceleration * time);
            phase = time * factor;
            phase += particle->angle;
            inclination = particle->inclination;
            radialPosition = particle->radius;
            cosine = cosf(phase);
            sine = sinf(phase);
            center.lane[0] = cosine * radialPosition;
            center.lane[2] = sine * radialPosition;
            direction.lane[0] = cosine * inclination;
            direction.lane[1] = unit - inclination;
            direction.lane[2] = sine * inclination;
            effectVuLoad10(&direction);
            __asm__ volatile(
                "vmul.xyz $vf2, $vf10, $vf10 \n"
                "vmulax.w $ACC, $vf0, $vf2x \n"
                "vmadday.w $ACC, $vf0, $vf2y \n"
                "vmaddz.w $vf2, $vf0, $vf2z \n"
                "vrsqrt $Q, $vf0w, $vf2w \n"
                "vwaitq \n"
                "vmulq.xyz $vf10, $vf10, $Q \n"
                "vmove.xyzw $vf12, $vf10 \n"
                : : : "$vf2", "$vf10", "$vf12", "ACC", "Q");
            centerPoint.x = center.lane[0];
            centerPoint.y = center.lane[1];
            centerPoint.z = center.lane[2];
            RwV3dNormalize(&across, &strip);
            widthOffset = particle->width / two;
            offset.x = across.x * widthOffset;
            offset.y = across.y * widthOffset;
            offset.z = across.z * widthOffset;
            pointA.x = centerPoint.x + offset.x;
            pointA.y = centerPoint.y + offset.y;
            pointA.z = centerPoint.z + offset.z;
            pointB.x = centerPoint.x - offset.x;
            pointB.y = centerPoint.y - offset.y;
            pointB.z = centerPoint.z - offset.z;
            direction.lane[0] = sine;
            direction.lane[1] = zero;
            direction.lane[2] = -cosine;
            effectVuLoad10(&direction);
            effectVuScale10(particle->width);
            effectVuStore10(&widthVector);
            effectVuLoad10(&center);
            effectVuLoad11(&widthVector);
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf11 \n"
                : : : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[2].x = gEffectVuResult.lane[0];
            vertices[2].y = gEffectVuResult.lane[1];
            vertices[2].z = gEffectVuResult.lane[2];
            __asm__ volatile(
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                : : : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[3].x = gEffectVuResult.lane[0];
            vertices[3].y = gEffectVuResult.lane[1];
            vertices[3].z = gEffectVuResult.lane[2];
            lengthBottom = particle->length * config->flash.unkA4;
            lengthTop = 0.0f + particle->length - particle->length * config->unkA8;
            reach = particle->length - (lengthBottom + lengthTop);
            __asm__ volatile(
                "vmove.xyzw $vf11, $vf12 \n"
                : : : "$vf10", "$vf11", "$vf12");
            effectVuScale11(lengthTop);
            effectVuLoad10(&center);
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf11 \n"
                : : : "$vf10", "$vf11", "$vf12");
            effectVuLoad11(&widthVector);
            __asm__ volatile(
                "vadd.xyzw $vf10, $vf10, $vf11 \n"
                : : : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[0].x = gEffectVuResult.lane[0];
            vertices[0].y = gEffectVuResult.lane[1];
            vertices[0].z = gEffectVuResult.lane[2];
            __asm__ volatile(
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                "vsub.xyzw $vf10, $vf10, $vf11 \n"
                : : : "$vf10", "$vf11", "$vf12");
            effectVuStore10(&gEffectVuResult);
            vertices[1].x = gEffectVuResult.lane[0];
            vertices[1].y = gEffectVuResult.lane[1];
            vertices[1].z = gEffectVuResult.lane[2];
            vertices[2] = pointA;
            vertices[3] = pointB;
            center.lane[0] = cosine * radialPosition;
            center.lane[2] = sine * radialPosition;
            direction.lane[0] = cosine * inclination;
            direction.lane[1] = unit - inclination;
            direction.lane[2] = sine * inclination;
            centerPoint.x = center.lane[0];
            centerPoint.y = center.lane[1];
            centerPoint.z = center.lane[2];
            offset.x = direction.lane[0];
            offset.y = direction.lane[1];
            offset.z = direction.lane[2];
            mid.x = (vertices[0].x + vertices[1].x) / two;
            mid.y = (vertices[0].y + vertices[1].y) / two;
            mid.z = (vertices[0].z + vertices[1].z) / two;
            RwV3dNormalize(&across, &strip);
            widthOffset = particle->width / two;
            offset.x = across.x * widthOffset;
            offset.y = across.y * widthOffset;
            offset.z = across.z * widthOffset;
            pointA.x = mid.x + offset.x;
            pointA.y = mid.y + offset.y;
            pointA.z = mid.z + offset.z;
            pointB.x = mid.x - offset.x;
            pointB.y = mid.y - offset.y;
            pointB.z = mid.z - offset.z;
            vertices[0] = pointA;
            vertices[1] = pointB;
            tip1 = vertices[0];
            base1 = vertices[2];
            delta.x = tip1.x - base1.x;
            delta.y = tip1.y - base1.y;
            delta.z = tip1.z - base1.z;
            RwV3dNormalize(&delta, &delta);
            delta.x = delta.x * reach;
            delta.y = delta.y * reach;
            delta.z = delta.z * reach;
            vertices[4].x = tip1.x + delta.x;
            vertices[4].y = tip1.y + delta.y;
            vertices[4].z = tip1.z + delta.z;
            tip2 = vertices[1];
            base2 = vertices[3];
            delta.x = tip2.x - base2.x;
            delta.y = tip2.y - base2.y;
            delta.z = tip2.z - base2.z;
            RwV3dNormalize(&delta, &delta);
            delta.x = delta.x * reach;
            delta.y = delta.y * reach;
            delta.z = delta.z * reach;
            vertices[5].x = tip2.x + delta.x;
            vertices[5].y = tip2.y + delta.y;
            vertices[5].z = tip2.z + delta.z;
            base3 = vertices[0];
            tip3 = vertices[4];
            delta.x = tip3.x - base3.x;
            delta.y = tip3.y - base3.y;
            delta.z = tip3.z - base3.z;
            RwV3dNormalize(&delta, &delta);
            delta.x = delta.x * lengthBottom;
            delta.y = delta.y * lengthBottom;
            delta.z = delta.z * lengthBottom;
            vertices[6].x = tip3.x + delta.x;
            vertices[6].y = tip3.y + delta.y;
            vertices[6].z = tip3.z + delta.z;
            base4 = vertices[1];
            tip4 = vertices[5];
            delta.x = tip4.x - base4.x;
            delta.y = tip4.y - base4.y;
            delta.z = tip4.z - base4.z;
            RwV3dNormalize(&delta, &delta);
            delta.x = delta.x * lengthBottom;
            delta.y = delta.y * lengthBottom;
            delta.z = delta.z * lengthBottom;
            vertices[7].x = tip4.x + delta.x;
            vertices[7].y = tip4.y + delta.y;
            vertices[7].z = tip4.z + delta.z;
            particle->length = particle->length + particle->lengthStep;
            particle->inclination = particle->inclination + particle->inclinationStep;
            particle->radius = particle->radius + particle->radiusStep;

            if (age < fadeIn) fade = (f32)age / (f32)fadeIn;
            else if (age > fadeOut) fade = (f32)(life - age) / (f32)(life - fadeOut);
            else fade = unit;
            effectVuLoad11(&gEffectVuOnes);
            effectVuScale11(fade);
            effectVuLoad10(&outerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, outerPacked \n"
                    : "=&r"(transfer), "=m"(outerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
            }
            colors[2] = outerPacked;
            colors[3] = outerPacked;
            effectVuLoad10(&innerColor);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, innerPacked \n"
                    : "=&r"(transfer), "=m"(innerPacked) : "r"(byteScale) : "$vf2", "$vf10", "memory");
            }
            colors[6] = innerPacked;
            colors[7] = innerPacked;
            effectVuLoad10(&extraColor1);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, extraPacked1 \n"
                    : "=&r"(transfer), "=m"(extraPacked1) : "r"(byteScale) : "$vf2", "$vf10", "memory");
            }
            colors[0] = extraPacked1;
            colors[1] = extraPacked1;
            effectVuLoad10(&extraColor0);
            __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
            {
                u32 transfer;
                __asm__ volatile(
                    "qmtc2.ni %2, $vf2 \n"
                    "vmulx.xyzw $vf10, $vf10, $vf2x \n"
                    "vftoi0.xyzw $vf10, $vf10 \n"
                    "qmfc2.ni %0, $vf10 \n"
                    "ppach %0, $zero, %0 \n"
                    "ppacb %0, $zero, %0 \n"
                    "sw %0, extraPacked0 \n"
                    : "=&r"(transfer), "=m"(extraPacked0) : "r"(byteScale) : "$vf2", "$vf10", "memory");
            }
            colors[4] = extraPacked0;
            colors[5] = extraPacked0;
            particle->age = age + 1;
        }
    }
    {
        RpGeometry *geometry = geometryBlock->atomic->geometry;
        RpGeometryUnlock(geometry);
        if (geometryBlock->kind & 4) geometry->lockedSinceLastInst |= 1;
    }
    if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_CIRCLE) {
        RwV3d *debugVertices = geometryBlock->atomic->geometry->morphTarget->verts;
        s32 debugIndex;
        for (debugIndex = 0; debugIndex < 4; debugIndex++) {
            RwV3d *debugVertex = &debugVertices[debugIndex];
            printf("%d: %f , %f , %f\n", debugIndex, debugVertex->x, debugVertex->y, debugVertex->z);
        }
    }
    if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_CROSS) {
        iGpffff9d4c = 0;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_SQUARE) {
        config->flip = 0;
        FUN_003403b0((int)state, (int)config);
        DAT_00957b64[0] = config->flip;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_TRIANGLE) {
        config->flip = 1;
        FUN_003403b0((int)state, (int)config);
        DAT_00957b64[0] = config->flip;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_CIRCLE) {
        iGpffff9d4c = 1;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_UP) {
        f32 bound = config->flash.unkA4;
        if (bound > 0.01f) {
            config->flash.unkA4 = bound - 0.01f;
        }
        FUN_003403b0((int)state, (int)config);
        DAT_00957b44[0] = config->flash.unkA4;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_DOWN) {
        f32 step;
        config->flash.unkA4 = config->flash.unkA4 + (step = 0.01f);
        if (config->flash.unkA4 >= config->unkA8) {
            config->flash.unkA4 = config->unkA8 - step;
        }
        FUN_003403b0((int)state, (int)config);
        DAT_00957b44[0] = config->flash.unkA4;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_LEFT) {
        f32 step;
        config->unkA8 = config->unkA8 - (step = 0.01f);
        if (config->flash.unkA4 >= config->unkA8) {
            config->unkA8 = step + config->flash.unkA4;
        }
        FUN_003403b0((int)state, (int)config);
        DAT_00957b48[0] = config->unkA8;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_RIGHT) {
        if (config->unkA8 < 0.99f) {
            config->unkA8 = config->unkA8 + 0.01f;
        }
        FUN_003403b0((int)state, (int)config);
        DAT_00957b48[0] = config->unkA8;
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_R1) {
        gEffectColorBoxTask = K_Draw_CreateColorBoxTask(NULL, &config->palette[0]);
        kwlnTaskEnableFlags(gEffectColorBoxTask, 0x10, 3);
        func_00195710(gEffectColorBoxTask, 0x10, 2);
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_L1) {
        gEffectColorBoxTask = K_Draw_CreateColorBoxTask(NULL, &config->palette[1]);
        kwlnTaskEnableFlags(gEffectColorBoxTask, 0x10, 3);
        func_00195710(gEffectColorBoxTask, 0x10, 2);
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_R2) {
        gEffectColorBoxTask = K_Draw_CreateColorBoxTask(NULL, &config->palette[2]);
        kwlnTaskEnableFlags(gEffectColorBoxTask, 0x10, 3);
        func_00195710(gEffectColorBoxTask, 0x10, 2);
    } else if (gPads[HPAD_PORT_2].btn[0].pressed & HPAD_BTN_L2) {
        gEffectColorBoxTask = K_Draw_CreateColorBoxTask(NULL, &config->palette[3]);
        kwlnTaskEnableFlags(gEffectColorBoxTask, 0x10, 3);
        func_00195710(gEffectColorBoxTask, 0x10, 2);
    }
    if (kwlnTaskExists(gEffectColorBoxTask) == 0) {
        FlashStripParameters *defaults;
        s32 paletteIndex;
        func_00195710(gEffectColorBoxTask, 0x10, 3);
        gEffectColorBoxTask = 0;
        paletteIndex = 0;
        defaults = &D_00957aa0;
        for (; paletteIndex < 4; paletteIndex++) {
            defaults->palette[paletteIndex] = config->palette[paletteIndex];
        }
    }
}
#pragma pop
#undef fStack_b0
#undef fStack_ac
#undef fStack_a8
#undef fStack_a0
#undef fStack_9c
#undef fStack_98
#undef fStack_90
#undef fStack_8c
#undef fStack_88
#undef fStack_80
#undef fStack_7c
#undef fStack_78
#undef fStack_70
#undef fStack_6c
#undef fStack_68
#undef fStack_60
#undef fStack_5c
#undef fStack_58
#undef fStack_50
#undef fStack_4c
#undef fStack_48
#undef fStack_40
#undef fStack_3c
#undef fStack_38
#undef fStack_30
#undef fStack_2c
#undef fStack_28


typedef struct FlashQuadParameters {
    EffectTintKeys tint; /* +0x00 */
    u32 lastFrame; /* +0x34 */
    u8 pad38[0x1E];
    u8 geometryFlag; /* +0x56 */
    u8 pad57[0x4D];
    f32 topU; /* +0xA4 */
    f32 bottomU; /* +0xA8 */
    RwRGBA corners[4]; /* +0xAC */
    u8 padBC[8];
    s8 backgroundMode; /* +0xC4 */
} FlashQuadParameters;
extern RwV2d vGpffff9d50;

// FUN_00341BA0
void FUN_00341ba0(FlashEffect *effect)
{
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    RwV2d cursor;
    RwV2d column;
    FlashBlock *block = (FlashBlock *)effect->state;
    FlashQuadParameters *params = (FlashQuadParameters *)effect->parameters;
    EffGeometryBlock *geometry = block->geometry;
    u32 frame = effect->frame;
    u32 lastFrame = params->lastFrame;

    if (frame <= lastFrame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = effect->color;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            ((RpMaterial *)geometry->material)->color = tint;
        } else {
            tint.a = 254;
            ((RpMaterial *)geometry->material)->color = tint;
            tint.a = 255;
        }
        FUN_003238d0(geometry, (RwV3d *)effect->position, effect->rotation, (RwV3d *)effect->scale);
        if (params->geometryFlag) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FldBootChain_Start(geometry, params->tint.opacity.resourceId.half[0]);
        if (iGpffff9d4c == 0) {
            cursor = vGpffff9d50;
            column = vGpffff9d50;
            H_Dbprt_FmtAt(cursor, "top u   = %3.2f\n", params->topU);
            column.y += 2.0f;
            H_Dbprt_FmtAt(column, "bottom u= %3.2f\n", params->bottomU);
            column.y += 2.0f;
            column.x -= 4.0f;
            H_Dbprt_FmtAt(column, "1: %d, %d, %d, %d\n", params->corners[0].r, params->corners[0].g, params->corners[0].b, params->corners[0].a);
            column.y += 2.0f;
            H_Dbprt_FmtAt(column, "2: %d, %d, %d, %d\n", params->corners[1].r, params->corners[1].g, params->corners[1].b, params->corners[1].a);
            column.y += 2.0f;
            H_Dbprt_FmtAt(column, "3: %d, %d, %d, %d\n", params->corners[2].r, params->corners[2].g, params->corners[2].b, params->corners[2].a);
            column.y += 2.0f;
            H_Dbprt_FmtAt(column, "4: %d, %d, %d, %d\n", params->corners[3].r, params->corners[3].g, params->corners[3].b, params->corners[3].a);
            column.y += 2.0f;
            H_Dbprt_FmtAt(column, "BgMode = %d\n", params->backgroundMode);
        }
    }
}


/* measured: FUN_00341F10 nd 5 -> 0 with propagation off, the raw allocation kept apart from its live view and the quad copy through the fixed-register idiom. */
#pragma push
#pragma opt_propagation off
// FUN_00341F10
MdlEffectVectorInstance *FUN_00341f10(u32 kind, const void *parameters)
{
    MdlEffectVectorInstance *raw;
    MdlEffectVectorInstance *effect;
    u32 type = (u16)kind;
    u32 size = gEffFlashQuadKinds[type].allocationSize;

    raw = RwMalloc(size + sizeof(*raw), 0x40000);
    effect = raw;
    raw->parameters = (u8 *)(raw + 1);
    raw->age = 0;
    raw->kind = type;
    raw->packedColor = -1;
    {
        const EffectVuVector *initialScale = &gEffectVuOnes;
        EFFECT_VU_COPY_QUAD_V0(raw->scale, *initialScale);
    }
    __asm__ volatile("sqc2 $vf0, 0(%2)\n"
                     "sqc2 $vf0, 16(%2)"
                     : "=m"(raw->position), "=m"(raw->rotation) : "r"(raw) : "memory");
    memcpy(effect->parameters, parameters, size);
    return effect;
}
#pragma pop


// FUN_00341FD0
MdlEffectVectorInstance *FUN_00341fd0(u32 object)
{
    MdlEffectSpawnSource *source;
    u32 kind;
    u32 created;
    u32 relA;
    u32 relB;
    MdlEffectVectorInstance *effect;

    source = (MdlEffectSpawnSource *)object;
    relB = mdlEffectResolveRelPtrB(object);
    switch (source->argument) {
    case 1:
        break;
    case 4:
        relB = 0;
        break;
    }
    relA = mdlEffectResolveRelPtrA(object);
    kind = source->kind;
    effect = FUN_00341f10(kind, (const void *)relA);
    created = gEffFlashQuadKinds[kind & 0xffff].create(relA, relB);
    effect->child = (u8 *)created;
    gEffFlashQuadKinds[kind & 0xffff].setup(effect);
    return effect;
}


// FUN_003420C0
void FlashQuadDestroy(u8 *instance) {
    gEffFlashQuadKinds[((MdlEffectVectorInstance *)instance)->kind].release(((MdlEffectVectorInstance *)instance)->child);
    RwFree(instance);
}


// FUN_00342130
MdlEffectVectorInstance* FlashQuadCopyAllocFromRecord(const MdlEffectVectorInstance* source)
{
    MdlEffectVectorInstance* result;
    const u8* parameters;
    s32 kind;
    u32 kindIndex;

    kind = source->kind;
    if (gEffFlashQuadKinds[kind].cloneFromRecord == NULL) {
        parameters = source->parameters;
        kindIndex = (u16)kind;
        result = FUN_00341f10(kindIndex, parameters);
        result->child = (u8*)gEffFlashQuadKinds[(u16)kindIndex].create(parameters, NULL);
        gEffFlashQuadKinds[(u16)kindIndex].setup(result);
    } else {
        result = FUN_00341f10((u16)kind, source->parameters);
        result->child = (u8*)gEffFlashQuadKinds[source->kind].cloneFromRecord(source);
        gEffFlashQuadKinds[source->kind].setup(result);
    }
    return result;
}

// FUN_00342280
void FUN_00342280(u8 *instance) {
    gEffFlashQuadKinds[((MdlEffectVectorInstance *)instance)->kind].setup();
    ((MdlEffectVectorInstance *)instance)->age = 0;
}


// FUN_003422D0
void FUN_003422d0(u8 *instance) {
    gEffFlashQuadKinds[((MdlEffectVectorInstance *)instance)->kind].advance();
    (((MdlEffectVectorInstance *)instance)->age)++;
}


// FUN_00342330
void FUN_00342330(u8 *instance) {
    if (((MdlEffectVectorInstance *)instance)->age > 0) {
        gEffFlashQuadKinds[((MdlEffectVectorInstance *)instance)->kind].update();
    }
}


// FUN_00342380
void FUN_00342380(int instance)
{
    MdlEffectVectorInstance *record = (MdlEffectVectorInstance *)instance;
    s32 age;

    gEffFlashQuadKinds[record->kind].advance();
    age = record->age + 1;
    record->age = age;
    if (age > 0) {
        gEffFlashQuadKinds[record->kind].update(instance);
    }
}

// FUN_00342410
u_long128 FUN_00342410(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_00342420
u_long128 FUN_00342420(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}
// FUN_00342430
void FUN_00342430(u8 *instance, s32 packedColor) {
    ((MdlEffectVectorInstance *)instance)->packedColor = packedColor;
}

// FUN_00342440
void FUN_00342440(u8 *instance, f32 scale) {
    ((MdlEffectVectorInstance *)instance)->scale.lane[0] = scale;
    ((MdlEffectVectorInstance *)instance)->scale.lane[1] = scale;
    ((MdlEffectVectorInstance *)instance)->scale.lane[2] = scale;
}

// FUN_00342460
void FUN_00342460(u8 *instance, f32 *scale) {
    ((MdlEffectVectorInstance *)instance)->scale.lane[0] = scale[0];
    ((MdlEffectVectorInstance *)instance)->scale.lane[1] = scale[1];
    ((MdlEffectVectorInstance *)instance)->scale.lane[2] = scale[2];
}
/* Same shape as MATCHED FUN_00343790; the pragma hoists the 0xff/0xfe/-1
   constants and the count load into the preheader - measured W161/W295. */
#pragma opt_loop_invariants on
// FUN_00342480
void FUN_00342480(int object)
{
    MdlEffectMultipartBlock *chain;
    MdlEffectEntry30 *cursor;
    MdlRuntimeState *state;
    EffMultipartBlock *geometry;
    RpMaterial *entry;
    u32 count;
    u32 n;

    chain = ((MdlEffectMultipartOwner *)object)->source;
    cursor = (MdlEffectEntry30 *)chain->entries;
    state = ((MdlEffectMultipartOwner *)object)->state;
    count = state->allocationCount;
    for (n = 0; n < count; n = n + 1, cursor = cursor + 1) {
        geometry = chain->geometry;
        if (gEffectTint.a != 0xff) {
            entry = geometry->materials[(u16)n];
            entry->color = gEffectTint;
        } else {
            gEffectTint.a = 0xfe;
            entry = geometry->materials[(u16)n];
            entry->color = gEffectTint;
            gEffectTint.a = 0xff;
        }
        cursor->mark = 0xffffffff;
    }
}
#pragma opt_loop_invariants off


/* measured: FUN_00342550 nd 469 -> 0 with loop-invariant hoisting. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00342550
void FUN_00342550(MdlEffectMultipartBlock *instance, const MdlRuntimeState *parameters)
{
  u32 meshCount;
  RpGeometry *geometry;
  PackedRgba *colors;
  PackedRgba *colorsBase;
  WindTexCoord *verticesBase;
  WindTexCoord *vertices;
  s32 frames;
  u32 fadeIn;
  u32 fadeOut;
  u32 pointCount;
  u32 i;
  f32 opacity;
  f32 step;
  u32 colorBytes;
  u32 vertexCount;
  u32 vertexBytes;
  u32 copies;
  EffMultipartBlock *model;

  meshCount = parameters->allocationCount;
  if (meshCount != 0) {
    geometry = instance->geometry->atomic->geometry;
    RpGeometryLock((RpGeometry *)geometry, 0xFF8);
    geometry = instance->geometry->atomic->geometry;
    colorsBase = (PackedRgba *)geometry->preLitLum;
    colors = colorsBase;
    verticesBase = (WindTexCoord *)geometry->texCoords[0];
    vertices = verticesBase;
    step = parameters->width / 3.0f;
    frames = parameters->duration;
    fadeIn = (s32)(parameters->fadeIn * (f32)frames);
    fadeOut = (s32)(parameters->fadeOut * (f32)frames);
    pointCount = frames + 1;
    vertexCount = pointCount * 4;
    i = 0;
    while (i < pointCount) {
      if (i < fadeIn) {
        opacity = (f32)i / (f32)(s32)fadeIn;
      } else if (fadeOut < i) {
        opacity = (f32)(u32)(frames - i) / (f32)(s32)(frames - fadeOut);
      } else {
        opacity = 1.0f;
      }
      colors[0].word = 0xFFFFFF;
      colors[1].word = ((u32)(opacity * 255.0f) << 24) | 0xFFFFFF;
      colors[2].rgba = colors[1].rgba;
      colors[3].word = 0xFFFFFF;
      colors += 4;
      vertices[0].u = 0.0f;
      vertices[1].u = step;
      vertices[2].u = step * 2.0f;
      vertices[3].u = step * 3.0f;
      vertices += 4;
      i += 1;
    }
    copies = 1;
    colorBytes = vertexCount * sizeof(PackedRgba);
    vertexBytes = vertexCount * sizeof(vertices[0]);
    while (copies < meshCount) {
      memcpy(colors, colorsBase, colorBytes);
      colors += vertexCount;
      memcpy(vertices, verticesBase, vertexBytes);
      vertices += vertexCount;
      copies += 1;
    }
    model = instance->geometry;
    geometry = model->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((model->kind & 4) != 0) {
      geometry->lockedSinceLastInst |= 1;
    }
  }
}
#pragma pop

// FUN_00342890
u32 FUN_00342890(u32 *object, int texture)
{
    MdlRuntimeState *state;
    u32 raw;
    RwTexture *defaultTexture;
    MdlEffectMultipartBlock *block;

    state = (MdlRuntimeState *)object;
    raw = (u32)RwMalloc(state->allocationCount * 0x30 + sizeof(MdlEffectMultipartBlock), 0x40000);
    block = (MdlEffectMultipartBlock *)raw;
    block->entries = block + 1;
    block->self = block;
    if (state->duration < 3) {
        state->duration = 3;
    }
    block->geometry = mdlEffectCreateMultipartStripGeometry(((u16 *)object)[0x1c], ((u16 *)object)[0x46], kEffectGridIndices4x2, 4, 0x4c);
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x14);
        mdlEffectSetGeometryTexture(block->geometry, defaultTexture);
    } else {
        mdlEffectUploadGeometryTexture(block->geometry, texture);
    }
    FUN_00342550(block, state);
    return raw;
}


// FUN_00342990
u32 FUN_00342990(int object)
{
    u32 raw;
    MdlRuntimeState *state;
    MdlEffectMultipartBlock *source;
    MdlEffectMultipartBlock *block;

    source = ((MdlEffectMultipartOwner *)object)->source;
    state = ((MdlEffectMultipartOwner *)object)->state;
    raw = (u32)RwMalloc(state->allocationCount * 0x30 + sizeof(MdlEffectMultipartBlock), 0x40000);
    block = (MdlEffectMultipartBlock *)raw;
    block->entries = block + 1;
    block->self = block;
    if (state->duration < 3) {
        state->duration = 3;
    }
    block->geometry = mdlEffectCloneMultipartGeometry(source->geometry);
    FUN_00342550(block, state);
    return raw;
}


// FUN_00342A40
void FUN_00342a40(u8 *effect) {
    MdlEffectMultipartBlock *block;

    block = ((WindEffect *)effect)->block;
    mdlEffectDestroyMultipartGeometry(block->geometry);
    RwFree(block->self);
}


/* Update the funnel wind strips: each live particle sits on a ring whose radius grows with the squared distance of
 * the sample from the ring centre, rising as it goes; the strip is widened along the normalised ring offset and its
 * v coordinate scrolls. Spawning draws every per-particle range from the parameter block. Ported from the Persona 4
 * twin (found by name in effPolygonWind.c). The part's vertex count is read as a signed halfword here. */
// FUN_00342A90
void FunnelWindUpdateStrip(WindEffect *effect)
{
    EffectVuVector point;
    EffectVuVector normal;
    f32 width;
    f32 vStep;
    f32 angle;
    f32 step;
    f32 height;
    f32 rise;
    f32 c;
    f32 t;
    f32 sampleScale;
    f32 radius;
    f32 end;
    f32 one;
    f32 zero;
    f32 v0;
    f32 base;
    f32 accel;
    f32 vSpan;
    f32 swell;
    f32 centre;
    f32 spin;
    f32 half;
    f32 quarter;
    u32 index;
    s32 segmentCount;
    EffMultipartBlock *geometryBlock;
    u32 lifetime;
    MdlEffectFunnelParticle *entry;
    u32 sample;
    RwV3d *vertices;
    WindTexCoord *texCoords;
    MdlEffectFunnelParameters *config;
    u32 particleCount;
    u32 respawn;
    u32 sampleCount;
    s32 spawnAll;
    u32 pending;
    u32 elapsed;
    u32 limit;
    MdlEffectMultipartBlock *list;
    RpGeometry *geometry;
    u32 state;

    config = effect->config;
    limit = config->lastFrame;
    elapsed = effect->elapsed;
    if (limit < elapsed && limit != 0) {
        return;
    }
    particleCount = config->particleCount;
    lifetime = config->lifetime;
    if (lifetime == 0) {
        return;
    }
    if (config->spawnAll != 0 && elapsed == 0) {
        spawnAll = 1;
        pending = particleCount;
    } else {
        spawnAll = 0;
        pending = config->spawnCount;
    }
    list = effect->block;
    entry = list->entries;
    geometryBlock = list->geometry;
    respawn = config->respawn;
    accel = config->spinAcceleration;
    RpGeometryLock(geometryBlock->atomic->geometry, 0xFF2);
    geometry = geometryBlock->atomic->geometry;
    vertices = geometry->morphTarget->verts;
    texCoords = (WindTexCoord *)geometry->texCoords[0];
    segmentCount = (s16)geometryBlock->vertexCount;
    sampleCount = config->segments + 1;
    sampleScale = (f32)sampleCount;
    vSpan = config->vSpan;
    centre = config->centre;
    vStep = config->vStep;
    index = 0;
    one = 1.0f;
    spin = gFullTurnRadians;
    half = 0.5f;
    zero = 0.0f;
    quarter = 0.25f;
    for (; index < particleCount; index++, entry++) {
        state = entry->age;
        if (state != (u32)-2) {
            if (state == (u32)-1) {
                memset(vertices, 0, segmentCount * sizeof(RwV3d));
                if (pending != 0) {
                    t = config->radiusStartVariation;
                    t = config->radiusStart * ((one - t) + t * effMiscRandFloat(0));
                    end = config->radiusEndVariation;
                    entry->radiusStep = (config->radiusEnd * ((one - end) + end * effMiscRandFloat(0)) - t) / (f32)lifetime;
                    entry->radius = t;
                    t = config->riseStartVariation;
                    t = config->riseStart * ((one - t) + t * effMiscRandFloat(0));
                    end = config->riseEndVariation;
                    entry->riseStep = (config->riseEnd * ((one - end) + end * effMiscRandFloat(0)) - t) / (f32)lifetime;
                    entry->rise = t;
                    t = config->swellVariation;
                    entry->swell = config->swell * ((one - t) + t * effMiscRandFloat(0));
                    entry->angle = spin * effMiscRandFloat(0);
                    t = config->spinSpeedVariation;
                    entry->spinSpeed = config->spinSpeed * ((one - t) + t * effMiscRandFloat(0));
                    t = config->stripWidthVariation;
                    entry->width = config->stripWidth * ((one - t) + t * effMiscRandFloat(0));
                    t = config->angleStepVariation;
                    entry->angleStep = config->angleStep * ((one - t) + t * effMiscRandFloat(0));
                    t = config->vSpanVariation;
                    entry->vOffset = config->vSpan * ((one - t) + t * effMiscRandFloat(0));
                    if (spawnAll != 0) {
                        entry->age = effMiscRand(0) % lifetime;
                        t = (f32)(s32)entry->age;
                        entry->rise = entry->rise + entry->riseStep * t;
                        entry->radius = entry->radius + entry->radiusStep * t;
                    } else {
                        entry->age = 0;
                    }
                    pending--;
                }
            } else if (state >= lifetime) {
                if (respawn != 0) {
                    entry->age = (u32)-1;
                } else {
                    memset(vertices, 0, segmentCount * sizeof(RwV3d));
                    entry->age = (u32)-2;
                }
                if (gEffectTint.a != 0xFF) {
                    geometryBlock->materials[(u16)index]->color = gEffectTint;
                } else {
                    gEffectTint.a = 0xFE;
                    geometryBlock->materials[(u16)index]->color = gEffectTint;
                    gEffectTint.a = 0xFF;
                }
            } else {
                t = (f32)(s32)state;
                angle = t * (entry->spinSpeed + half * (accel * t));
                angle += entry->angle;
                entry->rise = entry->rise + entry->riseStep;
                entry->radius = entry->radius + entry->radiusStep;
                height = zero;
                rise = entry->rise / sampleScale;
                base = entry->radius;
                width = quarter * entry->width;
                if (!(entry->spinSpeed < zero)) {
                    step = entry->angleStep / sampleScale;
                } else {
                    step = -entry->angleStep / sampleScale;
                }
                normal.lane[1] = rise;
                swell = entry->swell;
                v0 = entry->vOffset;
                for (sample = 0; sample < sampleCount; sample++) {
                    f32 s;

                    c = (f32)sample / sampleScale - centre;
                    end = swell * (c * c);
                    radius = base + end;
                    t = cosf(angle);
                    s = sinf(angle);
                    point.lane[0] = t * radius;
                    point.lane[1] = height;
                    point.lane[2] = s * radius;
                    normal.lane[0] = t * end;
                    normal.lane[2] = s * end;
                    effectVuLoad10(&normal);
                    __asm__ volatile(
                        "vmul.xyz $vf2, $vf10, $vf10\n"
                        "vmulax.w $ACC, $vf0, $vf2x\n"
                        "vmadday.w $ACC, $vf0, $vf2y\n"
                        "vmaddz.w $vf2, $vf0, $vf2z\n"
                        "vrsqrt $Q, $vf0w, $vf2w\n"
                        "vwaitq\n"
                        "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
                    effectVuScale10(width);
                    __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
                    effectVuLoad10(&point);
                    __asm__ volatile(
                        "vmove.xyzw $vf12, $vf10\n"
                        "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10", "$vf12");
                    effectVuStore10(&gEffectVuResult);
                    vertices[1].x = gEffectVuResult.lane[0];
                    vertices[1].y = gEffectVuResult.lane[1];
                    vertices[1].z = gEffectVuResult.lane[2];
                    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertices[0].x = gEffectVuResult.lane[0];
                    vertices[0].y = gEffectVuResult.lane[1];
                    vertices[0].z = gEffectVuResult.lane[2];
                    __asm__ volatile(
                        "vmove.xyzw $vf10, $vf12\n"
                        "vsub.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertices[2].x = gEffectVuResult.lane[0];
                    vertices[2].y = gEffectVuResult.lane[1];
                    vertices[2].z = gEffectVuResult.lane[2];
                    __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertices[3].x = gEffectVuResult.lane[0];
                    vertices[3].y = gEffectVuResult.lane[1];
                    vertices[3].z = gEffectVuResult.lane[2];
                    vertices += 4;
                    {
                        f32 v = v0 + vSpan * ((f32)sample / sampleScale);

                        texCoords[0].v = v;
                        texCoords[1].v = v;
                        texCoords[2].v = v;
                        texCoords[3].v = v;
                    }
                    texCoords += 4;
                    angle += step;
                    height += rise;
                }
                entry->vOffset = entry->vOffset + vStep;
                entry->age = entry->age + 1;
                continue;
            }
        }
        vertices += segmentCount;
        texCoords += segmentCount;
    }
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst |= 1;
    }
}



/* Per-particle colour of the three wind tint callbacks below: sample the particle's key track, modulate
 * it with the effect colour and pack. */
static __inline u32 windModulateParticleColor(const MdlEffectWindParameters *params, u32 age, u32 lifetime, u32 combined)
{
    u32 particleColor;
    u32 effectColor;

    particleColor = mdlEffectSamplePackedColor((u8 *)&params->particleTint.color, (u8 *)&params->particleTint.opacity, age, lifetime);
    EFFECT_VU_UNPACK_SCALED_V0(particleColor, 0.003921569f);
    effectVuCopy10To11();
    effectColor = combined;
    EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
    effectVuMultiply10By11();
    return effectVuPackColorViaSlotV0();
}
// FUN_00343410
void FUN_00343410(MdlEffectVectorInstance *effect)
{
    RwRGBA tint;
    u32 tintColor;
    u32 sampleColor;
    u32 sampledColor;
    MdlEffectMultipartBlock *block = (MdlEffectMultipartBlock *)effect->child;
    u32 combined;
    MdlEffectEntry30 *entry;
    MdlEffectWindParameters *params = (MdlEffectWindParameters *)effect->parameters;
    u32 particleIndex;
    u32 lifetime;
    u32 particleCount;
    EffMultipartBlock *geometry = block->geometry;
    u32 elapsed;
    u32 lastFrame;

    elapsed = effect->age;
    lastFrame = params->lastFrame;
    if (lastFrame >= elapsed || lastFrame == 0) {
        entry = (MdlEffectEntry30 *)block->entries;
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, elapsed, lastFrame);
        tintColor = effect->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(tintColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        combined = effectVuPackColorViaSlotV0();
        particleCount = params->meshCount;
        lifetime = params->lifetime;
        particleIndex = 0;
        while (particleIndex < particleCount) {
            if (entry->mark < lifetime) {
                *(u32 *)&tint = windModulateParticleColor(params, entry->mark, lifetime, combined);
                if (tint.a != 0xff) {
                    geometry->materials[(u16)particleIndex]->color = tint;
                } else {
                    tint.a = 0xfe;
                    geometry->materials[(u16)particleIndex]->color = tint;
                    tint.a = 0xff;
                }
            } else if (gEffectTint.a != 0xff) {
                geometry->materials[(u16)particleIndex]->color = gEffectTint;
            } else {
                gEffectTint.a = 0xfe;
                geometry->materials[(u16)particleIndex]->color = gEffectTint;
                gEffectTint.a = 0xff;
            }
            particleIndex++;
            entry++;
        }
        FUN_003244c0(geometry, (RwV3d *)effect, &effect->rotation, (RwV3d *)&effect->scale);
        if (params->drawFlag != 0) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FUN_003243d0(geometry, params->tint.opacity.resourceId.half[0]);
    }
}
/* Fixed the records base offset (byte 0xa -> word 0xa, retail lw 0x28) and
   recomputed it per iteration; volatile batch as on MATCHED twin FUN_00337E10;
   the pragma hoists the 0xff/0xfe/-1 constants into the preheader - W295. */
// FUN_00343790
#pragma opt_loop_invariants on
void FUN_00343790(int object)
{
    MdlEffectMultipartBlock *chain;
    MdlEffectEntry30 *cursor;
    MdlRuntimeState *state;
    EffMultipartBlock *geometry;
    RpMaterial *entry;
    u32 count;
    u32 n;

    chain = ((MdlEffectMultipartOwner *)object)->source;
    cursor = (MdlEffectEntry30 *)chain->entries;
    state = ((MdlEffectMultipartOwner *)object)->state;
    count = state->allocationCount;
    for (n = 0; n < count; n = n + 1, cursor = cursor + 1) {
        geometry = chain->geometry;
        if (gEffectTint.a != 0xff) {
            entry = geometry->materials[(u16)n];
            entry->color = gEffectTint;
        } else {
            gEffectTint.a = 0xfe;
            entry = geometry->materials[(u16)n];
            entry->color = gEffectTint;
            gEffectTint.a = 0xff;
        }
        cursor->mark = 0xffffffff;
    }
}
#pragma opt_loop_invariants off


/* measured: FallingFunnelWindInitEntries nd 451 -> 87 with loop invariants -> 0 with lifetimes.
 * The fade-out span and row-copy byte span have disjoint lifetimes. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00343860
void FallingFunnelWindInitEntries(MdlEffectMultipartBlock *instance, const MdlRuntimeState *parameters)
{
    PackedRgba *colors;
    PackedRgba *colorsBase;
    RpGeometry *geometry;
    WindTexCoord *texCoords;
    WindTexCoord *texCoordsBase;
    u32 sampleIndex;
    u32 particleCount;
    u32 alpha;
    s32 vertexCount;
    s32 sampleCount;
    s32 span; /* Fade-out sample boundary, reused as the color byte span below. */
    s32 fadeIn;
    s32 texCoordBytes;
    s32 segments;
    s32 remaining;
    f32 remainingFloat;
    f32 opacity;
    f32 sampleFloat;
    f32 scaledAlpha;
    f32 segmentScale;
    f32 scale;
    f32 thirdU;
    f32 secondU;
    f32 uStep;

    particleCount = parameters->allocationCount;
    if (particleCount != 0) {
        RpGeometryLock(instance->geometry->atomic->geometry, 0xFF8);
        geometry = instance->geometry->atomic->geometry;
        colorsBase = (PackedRgba *)geometry->preLitLum;
        colors = colorsBase;
        texCoordsBase = (WindTexCoord *)geometry->texCoords[0];
        texCoords = texCoordsBase;
        scale = 3.0f;
        uStep = parameters->width / scale;
        segments = parameters->duration;
        segmentScale = (f32)segments;
        fadeIn = (s32)(parameters->fadeIn * segmentScale);
        span = (s32)(parameters->fadeOut * segmentScale);
        sampleCount = segments + 1;
        vertexCount = sampleCount * 4;
        scale = 255.0f;
        sampleIndex = 0;
        while (sampleIndex < (u32)sampleCount) {
            if (sampleIndex < (u32)fadeIn) {
                sampleFloat = (f32)sampleIndex;
                opacity = sampleFloat / (f32)fadeIn;
            } else if ((u32)span < sampleIndex) {
                remaining = segments - sampleIndex;
                remainingFloat = (f32)(u32)remaining;
                opacity = remainingFloat / (f32)(segments - span);
            } else {
                opacity = 1.0f;
            }
            colors[0].word = 0xFFFFFF;
            scaledAlpha = scale * opacity;
            alpha = (u32)scaledAlpha;
            colors[1].word = (alpha << 24) | 0xFFFFFF;
            colors[2].rgba = colors[1].rgba;
            colors[3].word = 0xFFFFFF;
            colors += 4;
            texCoords[0].u = 0.0f;
            secondU = 2.0f * uStep;
            thirdU = 3.0f * uStep;
            texCoords[1].u = uStep;
            texCoords[2].u = secondU;
            texCoords[3].u = thirdU;
            texCoords += 4;
            sampleIndex += 1;
        }
        sampleIndex = 1;
        span = vertexCount * (s32)sizeof(*colors);
        texCoordBytes = vertexCount * (s32)sizeof(*texCoords);
        while (sampleIndex < particleCount) {
            memcpy(colors, colorsBase, (u32)span);
            colors += vertexCount;
            memcpy(texCoords, texCoordsBase, (u32)texCoordBytes);
            texCoords += vertexCount;
            sampleIndex += 1;
        }
    }
}
#pragma pop

// FUN_00343B60
u32 FUN_00343b60(u32 *object, int texture)
{
    MdlRuntimeState *state;
    u32 raw;
    RwTexture *defaultTexture;
    MdlEffectMultipartBlock *block;

    state = (MdlRuntimeState *)object;
    raw = (u32)RwMalloc(state->allocationCount * 0x30 + sizeof(MdlEffectMultipartBlock), 0x40000);
    block = (MdlEffectMultipartBlock *)raw;
    block->entries = block + 1;
    block->self = block;
    if (state->duration < 3) {
        state->duration = 3;
    }
    block->geometry = mdlEffectCreateMultipartStripGeometry(((u16 *)object)[0x1c], ((u16 *)object)[0x46], kEffectGridIndices4x2, 4, 0x4c);
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x14);
        mdlEffectSetGeometryTexture(block->geometry, defaultTexture);
    } else {
        mdlEffectUploadGeometryTexture(block->geometry, texture);
    }
    FallingFunnelWindInitEntries(block, state);
    return raw;
}


// FUN_00343C60
u32 FUN_00343c60(int object)
{
    u32 raw;
    MdlRuntimeState *state;
    MdlEffectMultipartBlock *source;
    MdlEffectMultipartBlock *block;

    source = ((MdlEffectMultipartOwner *)object)->source;
    state = ((MdlEffectMultipartOwner *)object)->state;
    raw = (u32)RwMalloc(state->allocationCount * 0x30 + sizeof(MdlEffectMultipartBlock), 0x40000);
    block = (MdlEffectMultipartBlock *)raw;
    block->entries = block + 1;
    block->self = block;
    if (state->duration < 3) {
        state->duration = 3;
    }
    block->geometry = mdlEffectCloneMultipartGeometry(source->geometry);
    FallingFunnelWindInitEntries(block, state);
    return raw;
}


// FUN_00343D10
void FUN_00343d10(u8 *effect) {
    MdlEffectMultipartBlock *block;

    block = ((WindEffect *)effect)->block;
    mdlEffectDestroyMultipartGeometry(block->geometry);
    RwFree(block->self);
}


/* Update the falling funnel wind strips: like the funnel strip, but each particle also falls under gravity and the
 * strip steps along the normalised direction between its ring position now and one frame on, so the sample loop makes
 * no calls. Ported from the Persona 4 twin (found by name in effPolygonWind.c).
 * measured: FallingFunnelWindUpdateStrip nd 331 -> 75 with loop invariants on (retail hoists the scratch-quad address
 * and twelve `lui` halves out of the sample loop and spills one), then 75 -> 2 with the next ring radius summed
 * before the swell term, and 2 -> 0 with the next radius in a variable of its own (retail holds the two radii in
 * different registers). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00343D60
void FallingFunnelWindUpdateStrip(WindEffect *effect)
{
    EffectVuVector point;
    EffectVuVector direction;
    f32 t;
    f32 vStep;
    f32 gravity;
    f32 angle;
    f32 height;
    f32 sampleScale;
    f32 c;
    f32 swell;
    f32 centre;
    f32 one;
    f32 half;
    f32 end;
    f32 v0;
    f32 accel;
    f32 vSpan;
    f32 spin;
    f32 ten;
    f32 quarter;
    f32 zero;
    u32 index;
    s32 segmentCount;
    EffMultipartBlock *geometryBlock;
    u32 lifetime;
    MdlEffectFallingFunnelParticle *entry;
    u32 sample;
    RwV3d *vertices;
    WindTexCoord *texCoords;
    MdlEffectFallingFunnelParameters *config;
    u32 particleCount;
    u32 respawn;
    u32 sampleCount;
    s32 spawnAll;
    u32 pending;
    u32 elapsed;
    u32 limit;
    MdlEffectMultipartBlock *list;
    RpGeometry *geometry;
    s32 state;

    config = effect->config;
    limit = config->lastFrame;
    elapsed = effect->elapsed;
    if (limit < elapsed && limit != 0) {
        return;
    }
    particleCount = config->particleCount;
    lifetime = config->lifetime;
    if (lifetime == 0) {
        return;
    }
    if (config->spawnAll != 0 && elapsed == 0) {
        spawnAll = 1;
        pending = particleCount;
    } else {
        spawnAll = 0;
        pending = config->spawnCount;
    }
    list = effect->block;
    entry = list->entries;
    geometryBlock = list->geometry;
    respawn = config->respawn;
    accel = config->spinAcceleration;
    gravity = config->gravity;
    RpGeometryLock(geometryBlock->atomic->geometry, 0xFF2);
    geometry = geometryBlock->atomic->geometry;
    vertices = geometry->morphTarget->verts;
    texCoords = (WindTexCoord *)geometry->texCoords[0];
    segmentCount = (s16)geometryBlock->vertexCount;
    sampleCount = config->segments + 1;
    sampleScale = (f32)sampleCount;
    vSpan = config->vSpan;
    centre = config->centre;
    vStep = config->vStep;
    index = 0;
    one = 1.0f;
    spin = gFullTurnRadians;
    ten = 10.0f;
    half = 0.5f;
    quarter = 0.25f;
    zero = 0.0f;
    for (; index < particleCount; index++, entry++) {
        state = entry->age;
        if (state != -2) {
            if (state == -1) {
                memset(vertices, 0, segmentCount * sizeof(RwV3d));
                if (pending != 0) {
                    t = config->radiusStartVariation;
                    t = config->radiusStart * ((one - t) + t * effMiscRandFloat(0));
                    end = config->radiusEndVariation;
                    entry->radiusStep = (config->radiusEnd * ((one - end) + end * effMiscRandFloat(0)) - t) / (f32)lifetime;
                    entry->radius = t;
                    t = config->riseSpeedVariation;
                    entry->riseSpeed = config->riseSpeed * ((one - t) + t * effMiscRandFloat(0));
                    entry->height = config->heightRange * effMiscRandFloat(0);
                    t = config->swellVariation;
                    entry->swell = config->swell * ((one - t) + t * effMiscRandFloat(0));
                    entry->angle = spin * effMiscRandFloat(0);
                    t = config->spinSpeedVariation;
                    entry->spinSpeed = config->spinSpeed * ((one - t) + t * effMiscRandFloat(0));
                    t = config->stripWidthVariation;
                    entry->width = config->stripWidth * ((one - t) + t * effMiscRandFloat(0));
                    t = config->stepLengthVariation;
                    entry->stepLength = ten * (config->stepLength * ((one - t) + t * effMiscRandFloat(0)));
                    t = config->vSpanVariation;
                    entry->vOffset = config->vSpan * ((one - t) + t * effMiscRandFloat(0));
                    if (spawnAll != 0) {
                        entry->age = effMiscRand(0) % lifetime;
                        t = (f32)entry->age;
                        entry->height = entry->height + entry->riseSpeed * t;
                        entry->height = entry->height - half * (t * (gravity * t));
                        entry->radius = entry->radius + entry->radiusStep * t;
                    } else {
                        entry->age = 0;
                    }
                    pending--;
                }
            } else if ((u32)state >= lifetime) {
                if (respawn != 0) {
                    entry->age = -1;
                } else {
                    memset(vertices, 0, segmentCount * sizeof(RwV3d));
                    entry->age = -2;
                }
                if (gEffectTint.a != 0xFF) {
                    geometryBlock->materials[(u16)index]->color = gEffectTint;
                } else {
                    gEffectTint.a = 0xFE;
                    geometryBlock->materials[(u16)index]->color = gEffectTint;
                    gEffectTint.a = 0xFF;
                }
            } else {
                v0 = entry->vOffset;
                end = (f32)state;
                angle = end * (entry->spinSpeed + half * (accel * end));
                angle += entry->angle;
                {
                    f32 base = entry->radius;
                    f32 next;
                    f32 offset;
                    f32 width;
                    f32 stepLength;
                    f32 s;

                    height = entry->height;
                    swell = entry->swell;
                    offset = end / (f32)lifetime - centre;
                    t = base + swell * (offset * offset);
                    c = cosf(angle);
                    s = sinf(angle);
                    point.lane[0] = c * t;
                    point.lane[1] = height;
                    point.lane[2] = s * t;
                    effectVuLoad11(&point);
                    __asm__ volatile("vmove.xyzw $vf12, $vf11" : : : "$vf12");
                    height = (height + entry->riseSpeed) - gravity * end;
                    next = entry->radius + entry->radiusStep;
                    offset = (one + end) / (f32)lifetime - centre;
                    next = next + swell * (offset * offset);
                    point.lane[0] = c * next;
                    point.lane[1] = height;
                    point.lane[2] = s * next;
                    effectVuLoad10(&point);
                    __asm__ volatile(
                        "vsub.xyzw $vf10, $vf10, $vf11\n"
                        "vmul.xyz $vf2, $vf10, $vf10\n"
                        "vmulax.w $ACC, $vf0, $vf2x\n"
                        "vmadday.w $ACC, $vf0, $vf2y\n"
                        "vmaddz.w $vf2, $vf0, $vf2z\n"
                        "vrsqrt $Q, $vf0w, $vf2w\n"
                        "vwaitq\n"
                        "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10");
                    effectVuStore10(&direction);
                    entry->height = height;
                    entry->radius = entry->radius + entry->radiusStep;
                    width = quarter * entry->width;
                    stepLength = entry->stepLength / sampleScale;
                    point.lane[0] = c;
                    point.lane[1] = zero;
                    point.lane[2] = s;
                    effectVuLoad11(&point);
                    __asm__ volatile(
                        "vopmula.xyz $ACC, $vf10, $vf11\n"
                        "vopmsub.xyz $vf10, $vf11, $vf10\n" : : : "$vf10");
                    effectVuScale10(width);
                    __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
                    for (sample = 0; sample < sampleCount; sample++) {
                        __asm__ volatile(
                            "vmove.xyzw $vf10, $vf12\n"
                            "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10");
                        effectVuStore10(&gEffectVuResult);
                        vertices[1].x = gEffectVuResult.lane[0];
                        vertices[1].y = gEffectVuResult.lane[1];
                        vertices[1].z = gEffectVuResult.lane[2];
                        __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                        effectVuStore10(&gEffectVuResult);
                        vertices[0].x = gEffectVuResult.lane[0];
                        vertices[0].y = gEffectVuResult.lane[1];
                        vertices[0].z = gEffectVuResult.lane[2];
                        __asm__ volatile(
                            "vmove.xyzw $vf10, $vf12\n"
                            "vsub.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10");
                        effectVuStore10(&gEffectVuResult);
                        vertices[2].x = gEffectVuResult.lane[0];
                        vertices[2].y = gEffectVuResult.lane[1];
                        vertices[2].z = gEffectVuResult.lane[2];
                        __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                        effectVuStore10(&gEffectVuResult);
                        vertices[3].x = gEffectVuResult.lane[0];
                        vertices[3].y = gEffectVuResult.lane[1];
                        vertices[3].z = gEffectVuResult.lane[2];
                        vertices += 4;
                        {
                            f32 v = v0 + vSpan * ((f32)sample / sampleScale);

                            texCoords[0].v = v;
                            texCoords[1].v = v;
                            texCoords[2].v = v;
                            texCoords[3].v = v;
                        }
                        texCoords += 4;
                        effectVuLoad10(&direction);
                        effectVuScale10(stepLength);
                        __asm__ volatile("vadd.xyzw $vf12, $vf12, $vf10" : : : "$vf12");
                    }
                }
                entry->vOffset = entry->vOffset + vStep;
                entry->age = entry->age + 1;
                continue;
            }
        }
        vertices += segmentCount;
        texCoords += segmentCount;
    }
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst |= 1;
    }
}
#pragma pop


// FUN_00344720
void FUN_00344720(MdlEffectVectorInstance *effect)
{
    RwRGBA tint;
    u32 tintColor;
    u32 sampleColor;
    u32 sampledColor;
    MdlEffectMultipartBlock *block = (MdlEffectMultipartBlock *)effect->child;
    u32 combined;
    MdlEffectEntry30 *entry;
    MdlEffectWindParameters *params = (MdlEffectWindParameters *)effect->parameters;
    u32 particleIndex;
    u32 lifetime;
    u32 particleCount;
    EffMultipartBlock *geometry = block->geometry;
    u32 elapsed;
    u32 lastFrame;

    elapsed = effect->age;
    lastFrame = params->lastFrame;
    if (lastFrame >= elapsed || lastFrame == 0) {
        entry = (MdlEffectEntry30 *)block->entries;
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, elapsed, lastFrame);
        tintColor = effect->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(tintColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        combined = effectVuPackColorViaSlotV0();
        particleCount = params->meshCount;
        lifetime = params->lifetime;
        particleIndex = 0;
        while (particleIndex < particleCount) {
            if (entry->mark < lifetime) {
                *(u32 *)&tint = windModulateParticleColor(params, entry->mark, lifetime, combined);
                if (tint.a != 0xff) {
                    geometry->materials[(u16)particleIndex]->color = tint;
                } else {
                    tint.a = 0xfe;
                    geometry->materials[(u16)particleIndex]->color = tint;
                    tint.a = 0xff;
                }
            } else if (gEffectTint.a != 0xff) {
                geometry->materials[(u16)particleIndex]->color = gEffectTint;
            } else {
                gEffectTint.a = 0xfe;
                geometry->materials[(u16)particleIndex]->color = gEffectTint;
                gEffectTint.a = 0xff;
            }
            particleIndex++;
            entry++;
        }
        FUN_003244c0(geometry, (RwV3d *)effect, &effect->rotation, (RwV3d *)&effect->scale);
        if (params->drawFlag != 0) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FUN_003243d0(geometry, params->tint.opacity.resourceId.half[0]);
    }
}
/* Same shape as MATCHED FUN_00343790: records base is word 0xa (retail lw 0x28)
   recomputed per iteration, volatile batch as on MATCHED twin FUN_00337E10,
   pragma hoists the 0xff/0xfe/-1 constants into the preheader - W295. */
// FUN_00344AA0
#pragma opt_loop_invariants on
void FUN_00344AA0(int object)
{
    MdlEffectMultipartBlock *chain;
    MdlEffectEntry2C *cursor;
    MdlRuntimeState *state;
    EffMultipartBlock *geometry;
    RpMaterial *entry;
    u32 count;
    u32 n;

    chain = ((MdlEffectMultipartOwner *)object)->source;
    cursor = (MdlEffectEntry2C *)chain->entries;
    state = ((MdlEffectMultipartOwner *)object)->state;
    count = state->allocationCount;
    for (n = 0; n < count; n = n + 1, cursor = cursor + 1) {
        geometry = chain->geometry;
        if (gEffectTint.a != 0xff) {
            entry = geometry->materials[(u16)n];
            entry->color = gEffectTint;
        } else {
            gEffectTint.a = 0xfe;
            entry = geometry->materials[(u16)n];
            entry->color = gEffectTint;
            gEffectTint.a = 0xff;
        }
        cursor->mark = 0xffffffff;
    }
}
#pragma opt_loop_invariants off


/* measured: FUN_00344b70 nd 469 -> 0 with loop-invariant hoisting. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00344B70
void FUN_00344b70(MdlEffectMultipartBlock *instance, const MdlRuntimeState *parameters)
{
  u32 meshCount;
  RpGeometry *geometry;
  PackedRgba *colors;
  PackedRgba *colorsBase;
  WindTexCoord *verticesBase;
  WindTexCoord *vertices;
  s32 frames;
  u32 fadeIn;
  u32 fadeOut;
  u32 pointCount;
  u32 i;
  f32 opacity;
  f32 step;
  u32 colorBytes;
  u32 vertexCount;
  u32 vertexBytes;
  u32 copies;
  EffMultipartBlock *model;

  meshCount = parameters->allocationCount;
  if (meshCount != 0) {
    geometry = instance->geometry->atomic->geometry;
    RpGeometryLock((RpGeometry *)geometry, 0xFF8);
    geometry = instance->geometry->atomic->geometry;
    colorsBase = (PackedRgba *)geometry->preLitLum;
    colors = colorsBase;
    verticesBase = (WindTexCoord *)geometry->texCoords[0];
    vertices = verticesBase;
    step = parameters->width / 3.0f;
    frames = parameters->duration;
    fadeIn = (s32)(parameters->fadeIn * (f32)frames);
    fadeOut = (s32)(parameters->fadeOut * (f32)frames);
    pointCount = frames + 1;
    vertexCount = pointCount * 4;
    i = 0;
    while (i < pointCount) {
      if (i < fadeIn) {
        opacity = (f32)i / (f32)(s32)fadeIn;
      } else if (fadeOut < i) {
        opacity = (f32)(u32)(frames - i) / (f32)(s32)(frames - fadeOut);
      } else {
        opacity = 1.0f;
      }
      colors[0].word = 0xFFFFFF;
      colors[1].word = ((u32)(opacity * 255.0f) << 24) | 0xFFFFFF;
      colors[2].rgba = colors[1].rgba;
      colors[3].word = 0xFFFFFF;
      colors += 4;
      vertices[0].u = 0.0f;
      vertices[1].u = step;
      vertices[2].u = step * 2.0f;
      vertices[3].u = step * 3.0f;
      vertices += 4;
      i += 1;
    }
    copies = 1;
    colorBytes = vertexCount * sizeof(PackedRgba);
    vertexBytes = vertexCount * sizeof(vertices[0]);
    while (copies < meshCount) {
      memcpy(colors, colorsBase, colorBytes);
      colors += vertexCount;
      memcpy(vertices, verticesBase, vertexBytes);
      vertices += vertexCount;
      copies += 1;
    }
    model = instance->geometry;
    geometry = model->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((model->kind & 4) != 0) {
      geometry->lockedSinceLastInst |= 1;
    }
  }
}
#pragma pop

// FUN_00344EB0
u32 FUN_00344eb0(u32 *object, int texture)
{
    MdlRuntimeState *state;
    u32 raw;
    RwTexture *defaultTexture;
    MdlEffectMultipartBlock *block;

    state = (MdlRuntimeState *)object;
    raw = (u32)RwMalloc(state->allocationCount * 0x2c + sizeof(MdlEffectMultipartBlock), 0x40000);
    block = (MdlEffectMultipartBlock *)raw;
    block->entries = block + 1;
    block->self = block;
    if (state->duration < 3) {
        state->duration = 3;
    }
    block->geometry = mdlEffectCreateMultipartStripGeometry(((u16 *)object)[0x1c], ((u16 *)object)[0x46], kEffectGridIndices4x2, 4, 0x4c);
    if (texture == 0) {
        defaultTexture = FUN_003210a0(0x14);
        mdlEffectSetGeometryTexture(block->geometry, defaultTexture);
    } else {
        mdlEffectUploadGeometryTexture(block->geometry, texture);
    }
    FUN_00344b70(block, state);
    return raw;
}


// FUN_00344FC0
u32 FUN_00344fc0(int object)
{
    u32 raw;
    MdlRuntimeState *state;
    MdlEffectMultipartBlock *source;
    MdlEffectMultipartBlock *block;

    source = ((MdlEffectMultipartOwner *)object)->source;
    state = ((MdlEffectMultipartOwner *)object)->state;
    raw = (u32)RwMalloc(state->allocationCount * 0x2c + sizeof(MdlEffectMultipartBlock), 0x40000);
    block = (MdlEffectMultipartBlock *)raw;
    block->entries = block + 1;
    block->self = block;
    if (state->duration < 3) {
        state->duration = 3;
    }
    block->geometry = mdlEffectCloneMultipartGeometry(source->geometry);
    FUN_00344b70(block, state);
    return raw;
}


// FUN_00345080
void FUN_00345080(u8 *effect) {
    MdlEffectMultipartBlock *block;

    block = ((WindEffect *)effect)->block;
    mdlEffectDestroyMultipartGeometry(block->geometry);
    RwFree(block->self);
}


/* Update the spiral wind strips: each live particle tilts its ring plane through the VU0 rotation matrix, samples
 * points around the ring and widens the strip along the normalised cross product of the ring step and the offset.
 * Ported from the Persona 4 twin (found by name in effPolygonWind.c). */
// FUN_003450D0
void SpiralWindUpdateStrip(WindEffect *effect)
{
    EffectVuVector point;
    f32 sampleScale;
    f32 one;
    f32 half;
    f32 two;
    f32 spread;
    f32 zero;
    f32 start;
    f32 end;
    f32 t;
    f32 width;
    f32 vStep;
    f32 v0;
    f32 angle;
    f32 step;
    f32 radius;
    f32 accel;
    f32 vSpan;
    f32 spin;
    f32 quarter;
    u32 index;
    s32 segmentCount;
    EffMultipartBlock *geometryBlock;
    u32 lifetime;
    MdlEffectSpiralParticle *entry;
    u32 sample;
    RwV3d *vertices;
    WindTexCoord *texCoords;
    MdlEffectSpiralParameters *config;
    u32 particleCount;
    u32 respawn;
    u32 sampleCount;
    s32 spawnAll;
    u32 pending;
    u32 elapsed;
    u32 limit;
    MdlEffectMultipartBlock *list;
    RpGeometry *geometry;
    u32 state;

    config = effect->config;
    limit = config->lastFrame;
    elapsed = effect->elapsed;
    if (limit < elapsed && limit != 0) {
        return;
    }
    particleCount = config->particleCount;
    lifetime = config->lifetime;
    if (lifetime == 0) {
        return;
    }
    if (config->spawnAll != 0 && elapsed == 0) {
        spawnAll = 1;
        pending = particleCount;
    } else {
        spawnAll = 0;
        pending = config->spawnCount;
    }
    list = effect->block;
    entry = list->entries;
    geometryBlock = list->geometry;
    respawn = config->respawn;
    accel = config->spinAcceleration;
    RpGeometryLock(geometryBlock->atomic->geometry, 0xFF2);
    geometry = geometryBlock->atomic->geometry;
    vertices = geometry->morphTarget->verts;
    texCoords = (WindTexCoord *)geometry->texCoords[0];
    segmentCount = (s16)geometryBlock->vertexCount;
    sampleCount = config->segments + 1;
    sampleScale = (f32)sampleCount;
    vSpan = config->vSpan;
    vStep = config->vStep;
    index = 0;
    one = 1.0f;
    half = 0.5f;
    two = 2.0f;
    spread = 3.1415927f;
    spin = gFullTurnRadians;
    quarter = 0.25f;
    zero = 0.0f;
    for (; index < particleCount; index++, entry++) {
        state = entry->age;
        if (state != (u32)-2) {
            if (state == (u32)-1) {
                memset(vertices, 0, segmentCount * sizeof(RwV3d));
                if (pending != 0) {
                    start = config->radiusStartVariation;
                    start = config->radiusStart * ((one - start) + start * effMiscRandFloat(0));
                    end = config->radiusEndVariation;
                    entry->radiusStep = (config->radiusEnd * ((one - end) + end * effMiscRandFloat(0)) - start) / (f32)lifetime;
                    entry->radius = start;
                    entry->tiltX = spread * (two * (effMiscRandFloat(0) - half));
                    entry->tiltY = spread * (two * (effMiscRandFloat(0) - half));
                    entry->angle = spin * effMiscRandFloat(0);
                    t = config->spinSpeedVariation;
                    entry->spinSpeed = config->spinSpeed * ((one - t) + t * effMiscRandFloat(0));
                    t = config->stripWidthVariation;
                    entry->width = config->stripWidth * ((one - t) + t * effMiscRandFloat(0));
                    t = config->angleStepVariation;
                    entry->angleStep = config->angleStep * ((one - t) + t * effMiscRandFloat(0));
                    t = config->vSpanVariation;
                    entry->vOffset = config->vSpan * ((one - t) + t * effMiscRandFloat(0));
                    if (spawnAll != 0) {
                        entry->age = effMiscRand(0) % lifetime;
                        t = (f32)(s32)entry->age;
                        entry->radius = entry->radius + entry->radiusStep * t;
                    } else {
                        entry->age = 0;
                    }
                    pending--;
                }
            } else if (state >= lifetime) {
                if (respawn != 0) {
                    entry->age = (u32)-1;
                } else {
                    memset(vertices, 0, segmentCount * sizeof(RwV3d));
                    entry->age = (u32)-2;
                }
                if (gEffectTint.a != 0xFF) {
                    geometryBlock->materials[(u16)index]->color = gEffectTint;
                } else {
                    gEffectTint.a = 0xFE;
                    geometryBlock->materials[(u16)index]->color = gEffectTint;
                    gEffectTint.a = 0xFF;
                }
            } else {
                t = (f32)(s32)state;
                angle = t * (entry->spinSpeed + half * (accel * t));
                angle += entry->angle;
                radius = entry->radius += entry->radiusStep;
                width = quarter * entry->width;
                if (!(entry->spinSpeed < zero)) {
                    step = entry->angleStep / sampleScale;
                } else {
                    step = -entry->angleStep / sampleScale;
                }
                v0 = entry->vOffset;
                effMiscRotateXVU(entry->tiltX);
                effMiscRotateYVU(entry->tiltY);
                effMiscCombineRotationVU();
                point.lane[0] = cosf(angle);
                point.lane[1] = zero;
                point.lane[2] = sinf(angle);
                for (sample = 0; sample < sampleCount; sample++) {
                    effectVuLoad10(&point);
                    __asm__ volatile(
                        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                        "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
                    effectVuScale10(radius);
                    __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
                    angle += step;
                    point.lane[0] = cosf(angle);
                    point.lane[1] = zero;
                    point.lane[2] = sinf(angle);
                    effectVuLoad10(&point);
                    __asm__ volatile(
                        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
                        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
                        "vmaddz.xyzw $vf10, $vf30, $vf10z\n" : : : "$vf10");
                    effectVuScale10(radius);
                    __asm__ volatile(
                        "vmove.xyzw $vf11, $vf12\n"
                        "vsub.xyzw $vf10, $vf10, $vf11\n"
                        "vopmula.xyz $ACC, $vf10, $vf11\n"
                        "vopmsub.xyz $vf10, $vf11, $vf10\n"
                        "vmul.xyz $vf2, $vf10, $vf10\n"
                        "vmulax.w $ACC, $vf0, $vf2x\n"
                        "vmadday.w $ACC, $vf0, $vf2y\n"
                        "vmaddz.w $vf2, $vf0, $vf2z\n"
                        "vrsqrt $Q, $vf0w, $vf2w\n"
                        "vwaitq\n"
                        "vmulq.xyz $vf10, $vf10, $Q\n" : : : "$vf2", "$vf10", "$vf11");
                    effectVuScale10(width);
                    __asm__ volatile(
                        "vmove.xyzw $vf11, $vf10\n"
                        "vmove.xyzw $vf10, $vf12\n"
                        "vadd.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10", "$vf11");
                    effectVuStore10(&gEffectVuResult);
                    vertices[1].x = gEffectVuResult.lane[0];
                    vertices[1].y = gEffectVuResult.lane[1];
                    vertices[1].z = gEffectVuResult.lane[2];
                    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertices[0].x = gEffectVuResult.lane[0];
                    vertices[0].y = gEffectVuResult.lane[1];
                    vertices[0].z = gEffectVuResult.lane[2];
                    __asm__ volatile(
                        "vmove.xyzw $vf10, $vf12\n"
                        "vsub.xyzw $vf10, $vf10, $vf11\n" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertices[2].x = gEffectVuResult.lane[0];
                    vertices[2].y = gEffectVuResult.lane[1];
                    vertices[2].z = gEffectVuResult.lane[2];
                    __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                    effectVuStore10(&gEffectVuResult);
                    vertices[3].x = gEffectVuResult.lane[0];
                    vertices[3].y = gEffectVuResult.lane[1];
                    vertices[3].z = gEffectVuResult.lane[2];
                    vertices += 4;
                    {
                        f32 v = v0 + vSpan * ((f32)sample / sampleScale);

                        texCoords[0].v = v;
                        texCoords[1].v = v;
                        texCoords[2].v = v;
                        texCoords[3].v = v;
                    }
                    texCoords += 4;
                }
                entry->vOffset = entry->vOffset + vStep;
                entry->age = entry->age + 1;
                continue;
            }
        }
        vertices += segmentCount;
        texCoords += segmentCount;
    }
    geometry = geometryBlock->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((geometryBlock->kind & 4) != 0) {
        geometry->lockedSinceLastInst |= 1;
    }
}


// FUN_00345970
void FUN_00345970(MdlEffectVectorInstance *effect)
{
    RwRGBA tint;
    u32 tintColor;
    u32 sampleColor;
    u32 sampledColor;
    MdlEffectMultipartBlock *block = (MdlEffectMultipartBlock *)effect->child;
    u32 combined;
    MdlEffectEntry2C *entry;
    MdlEffectWindParameters *params = (MdlEffectWindParameters *)effect->parameters;
    u32 particleIndex;
    u32 lifetime;
    u32 particleCount;
    EffMultipartBlock *geometry = block->geometry;
    u32 elapsed;
    u32 lastFrame;

    elapsed = effect->age;
    lastFrame = params->lastFrame;
    if (lastFrame >= elapsed || lastFrame == 0) {
        entry = (MdlEffectEntry2C *)block->entries;
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, elapsed, lastFrame);
        tintColor = effect->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(tintColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        combined = effectVuPackColorViaSlotV0();
        particleCount = params->meshCount;
        lifetime = params->lifetime;
        particleIndex = 0;
        while (particleIndex < particleCount) {
            if (entry->mark < lifetime) {
                *(u32 *)&tint = windModulateParticleColor(params, entry->mark, lifetime, combined);
                if (tint.a != 0xff) {
                    geometry->materials[(u16)particleIndex]->color = tint;
                } else {
                    tint.a = 0xfe;
                    geometry->materials[(u16)particleIndex]->color = tint;
                    tint.a = 0xff;
                }
            } else if (gEffectTint.a != 0xff) {
                geometry->materials[(u16)particleIndex]->color = gEffectTint;
            } else {
                gEffectTint.a = 0xfe;
                geometry->materials[(u16)particleIndex]->color = gEffectTint;
                gEffectTint.a = 0xff;
            }
            particleIndex++;
            entry++;
        }
        FUN_003244c0(geometry, (RwV3d *)effect, &effect->rotation, (RwV3d *)&effect->scale);
        if (params->drawFlag != 0) {
            geometry->kind |= 1;
        } else {
            geometry->kind &= ~1;
        }
        FUN_003243d0(geometry, params->tint.opacity.resourceId.half[0]);
    }
}


/* measured: FUN_00345CF0 nd 5 -> 0 with propagation off, the raw allocation kept apart from its live view and the quad copy through the fixed-register idiom. */
#pragma push
#pragma opt_propagation off
// FUN_00345CF0
MdlEffectVectorInstance *FUN_00345cf0(u32 kind, const void *parameters)
{
    MdlEffectVectorInstance *raw;
    MdlEffectVectorInstance *effect;
    u32 type = (u16)kind;
    u32 size = gEffWindKinds[type].allocationSize;

    raw = RwMalloc(size + sizeof(*raw), 0x40000);
    effect = raw;
    raw->parameters = (u8 *)(raw + 1);
    raw->age = 0;
    raw->kind = type;
    raw->packedColor = -1;
    {
        const EffectVuVector *initialScale = &gEffectVuOnes;
        EFFECT_VU_COPY_QUAD_V0(raw->scale, *initialScale);
    }
    __asm__ volatile("sqc2 $vf0, 0(%2)\n"
                     "sqc2 $vf0, 16(%2)"
                     : "=m"(raw->position), "=m"(raw->rotation) : "r"(raw) : "memory");
    memcpy(effect->parameters, parameters, size);
    return effect;
}
#pragma pop


// FUN_00345DB0
MdlEffectVectorInstance *FUN_00345db0(int params)
{
    MdlEffectSpawnSource *source;
    u16 type;
    u32 model;
    int extra;
    MdlEffectVectorInstance *object;
    u32 data;

    source = (MdlEffectSpawnSource *)params;
    extra = mdlEffectResolveRelPtrB(params);
    switch (source->argument) {
    case 1:
        break;
    case 4:
        extra = 0;
        break;
    }
    model = mdlEffectResolveRelPtrA(params);
    type = source->kind;
    object = FUN_00345cf0(type, (const void *)model);
    data = gEffWindKinds[type & 0xffff].create(model, extra);
    object->child = (u8 *)data;
    gEffWindKinds[type & 0xffff].setup(object);
    return object;
}


// FUN_00345EA0
void WindInstanceDestroy(u8 *instance)
{
    gEffWindKinds[((MdlEffectVectorInstance *)instance)->kind].release(instance);
    RwFree(instance);
}


// FUN_00345F00
MdlEffectVectorInstance *WindCreateKindEntryAlt(MdlEffectVectorInstance *descriptor)
{
    MdlEffectVectorInstance *instance;
    u32 child;

    instance = FUN_00345cf0((u16)descriptor->kind, descriptor->parameters);
    child = gEffWindKinds[descriptor->kind].cloneFromRecord(descriptor);
    instance->child = (u8 *)child;
    gEffWindKinds[descriptor->kind].setup(instance);
    return instance;
}


// FUN_00345FA0
void FUN_00345fa0(u8 *instance) {
    gEffWindKinds[((MdlEffectVectorInstance *)instance)->kind].setup();
    ((MdlEffectVectorInstance *)instance)->age = 0;
}


// FUN_00345FF0
void FUN_00345ff0(u8 *instance) {
    gEffWindKinds[((MdlEffectVectorInstance *)instance)->kind].advance();
    (((MdlEffectVectorInstance *)instance)->age)++;
}


// FUN_00346050
void FUN_00346050(u8 *instance) {
    if (((MdlEffectVectorInstance *)instance)->age > 0) {
        gEffWindKinds[((MdlEffectVectorInstance *)instance)->kind].update();
    }
}


// FUN_003460A0
void FUN_003460a0(int instance)
{
    MdlEffectVectorInstance *record = (MdlEffectVectorInstance *)instance;
    s32 age;

    gEffWindKinds[record->kind].advance();
    age = record->age + 1;
    record->age = age;
    if (age > 0) {
        gEffWindKinds[record->kind].update(instance);
    }
}

// FUN_00346130
u_long128 FUN_00346130(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_00346140
u_long128 FUN_00346140(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}
// FUN_00346150
void FUN_00346150(u8 *instance, s32 packedColor) {
    ((MdlEffectVectorInstance *)instance)->packedColor = packedColor;
}

// FUN_00346160
void FUN_00346160(u8 *instance, f32 scale) {
    ((MdlEffectVectorInstance *)instance)->scale.lane[0] = scale;
    ((MdlEffectVectorInstance *)instance)->scale.lane[1] = scale;
    ((MdlEffectVectorInstance *)instance)->scale.lane[2] = scale;
}

// FUN_00346180
void FUN_00346180(u8 *instance, f32 *scale) {
    ((MdlEffectVectorInstance *)instance)->scale.lane[0] = scale[0];
    ((MdlEffectVectorInstance *)instance)->scale.lane[1] = scale[1];
    ((MdlEffectVectorInstance *)instance)->scale.lane[2] = scale[2];
}


// FUN_003461A0
u32 FUN_003461a0(u32 object)
{
    MdlEffectSpriteWork *work;
    EffGeometryBlock *model;
    u32 *colors;
    u32 value;
    MdlEffectSpawnSource *source;

    source = (MdlEffectSpawnSource *)object;
    work = (MdlEffectSpriteWork *)RwMalloc(sizeof(MdlEffectSpriteWork), 0x40000);
    memset(work, 0, sizeof(MdlEffectSpriteWork));
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(work) : "memory");
    __asm__ volatile ("sqc2 vf0, 16(%0)" : : "r"(work) : "memory");
    work->packedColor = 0xffffffff;
    work->scale = 1.0f;
    if (object == 0) {
        return (u32)work;
    }
    model = FUN_003233a0(1, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    work->geometry = model;
    colors = (u32*)work->geometry->atomic->geometry->preLitLum;
    colors[0] = 0xffffffff;
    colors[1] = 0xffffffff;
    colors[2] = 0xffffffff;
    colors[3] = 0xffffffff;
    work->kind = source->kind;
    memcpy(&work->params, (void *)mdlEffectResolveRelPtrA(object), sizeof(work->params));
    value = mdlEffectResolveRelPtrB(object);
    if (value != 0) {
        switch (source->argument) {
        case 1:
            GeometryBlockSetTextureFromHandle(work->geometry, value);
            break;
        case 2:
            work->tracks = FUN_00322530(value);
            break;
        case 4:
            RpMaterialSetTexture((RpMaterial *)work->geometry->material, FUN_003210a0(*(u16 *)value));
            break;
        case 7:
            work->tlp = FUN_00322dc0((u32 *)value);
            break;
        }
    }
    return (u32)work;
}


// FUN_00346350
void mdlEffectDestroyInstance(int instance)
{
    s32 tlpRef;
    s32 trackInstance;

    tlpRef = ((MdlEffectSpriteInstance *)instance)->tlpRef;
    if (tlpRef != 0) {
        FUN_00322f20(tlpRef);
    }
    trackInstance = ((MdlEffectSpriteInstance *)instance)->tracks;
    if (trackInstance != 0) {
        FUN_00322660(trackInstance);
    }
    GeometryBlockDestroy(((MdlEffectSpriteInstance *)instance)->geometry);
    RwFree((void *)instance);
}


// FUN_003463C0
void *mdlEffectCloneInstance(void *source)
{
    u8 *original = (u8 *)source;
    u8 *clone;
    EffGeometryBlock *geometryBlock;
    u8 *colors;

    clone = (void *)FUN_003461a0((u32)NULL);
    geometryBlock = GeometryCloneBlock(((MdlEffectSpriteInstance *)original)->geometry);
    ((MdlEffectSpriteInstance *)clone)->geometry = geometryBlock;
    colors = (u8 *)geometryBlock->atomic->geometry->preLitLum;
    ((s32 *)colors)[0] = -1;
    ((s32 *)colors)[1] = -1;
    ((s32 *)colors)[2] = -1;
    ((s32 *)colors)[3] = -1;
    memcpy(clone + 0x30, original + 0x30, 0x98);
    mdlEffectCopyReferences((int)clone, (int)original);
    return clone;
}


// FUN_00346460
void mdlEffectCopyReferences(int destination, int source)
{
    MdlEffectSpriteInstance *to = (MdlEffectSpriteInstance *)destination;
    MdlEffectSpriteInstance *from = (MdlEffectSpriteInstance *)source;

    if (from->tracks != 0) {
        if (to->tracks != 0) {
            FUN_00322660(to->tracks);
        }
        to->tracks = FUN_003225d0((int *)from->tracks);
    } else if (from->tlpRef != 0) {
        if (to->tlpRef != 0) {
            FUN_00322f20(to->tlpRef);
        }
        to->tlpRef = FUN_00322fb0(from->tlpRef);
    }
}

// FUN_00346500
void EffSpriteClearFrameCount(u8 *instance)
{
    ((MdlEffectSpriteInstance *)instance)->age = 0;
}

// FUN_00346510
void EffSpriteIncrementFrameCount(u8 *instance) {
    (((MdlEffectSpriteInstance *)instance)->age)++;
}


/* Update one sprite quad: sample the colour, size and rotation keys, take the texture rectangle from the raster set,
 * the frame animation or the plain texture, and rewrite the four vertices and UVs. measured: nd 481 -> 0. The size is
 * sampled and then multiplied by the size scale in two statements; the frame-animation width and height are rescaled
 * in place before the zero bounds are stored; the right/left corner term `sumH * cosine` is kept for the fourth
 * vertex (the old draft reused the diffV product there, a decompiler slip with the same opcodes), `sumH` is
 * recomputed for the last z (retail does not share the two `sumH * sine` products), and the geometry block is read
 * again through its own local after the UV stores. The eight UV conversions are direct `(u16)` casts: unlike
 * `(u16)(u32)` they are not folded together (retail converts each of its eight values separately). The declaration
 * order is the best of a hill climb over all locals. */
// FUN_00346530
void EffSpriteUpdate(u8 *instance)
{
    f32 right;
    RwRGBA tint;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    EffTextureInfo info;
    MdlEffectTrackOutput track;
    MdlEffectFrameResult frameResult;
    MdlEffectSpriteWork *sprite = (MdlEffectSpriteWork *)instance;
    MdlEffectSpriteQuad quad;
    s32 age;
    EffGeometryBlock *model;
    f32 bottom;
    s32 duration;
    RwV3d *vertices;
    f32 *texCoords;
    f32 colorScale;
    f32 scale;
    f32 left;
    f32 top;
    f32 rotation;
    f32 cosine;
    f32 sine;
    f32 sumH;
    f32 sumV;
    f32 diffH;
    f32 diffV;
    f32 sineTop;
    f32 cosineTop;
    f32 cosineLeft;
    f32 sineLeft;
    f32 inverseWidth;
    f32 inverseHeight;
    f32 sumH2;
    f32 cosineBottom;

    duration = sprite->params.duration;
    age = sprite->age;
    model = sprite->geometry;
    if (age == 0) {
        return;
    }
    if (age >= duration && duration > 0) {
        if (sprite->params.size.repeat != 0) {
            sprite->age = 0;
            age = 0;
        } else {
            return;
        }
    }
    GeometryBlockSetFrameMatrix(model, (RwV3d *)sprite->position, sprite->rotation, sprite->scale);
    sampledColor = mdlEffectSamplePackedColor((u8 *)&sprite->params.tint.color, (u8 *)&sprite->params.tint.opacity, age, duration);
    parentColor = sprite->packedColor;
    EFFECT_VU_UNPACK_SCALED_V0_LOADING(parentColor, colorScale, 0.003921569f);
    effectVuCopy10To11();
    sampleColor = sampledColor;
    EFFECT_VU_UNPACK_SCALED_V0(sampleColor, colorScale);
    effectVuMultiply10By11();
    *(u32 *)&tint = effectVuPackColorViaSlotV0();
    if (tint.a != 255) {
        model->material->color = tint;
    } else {
        tint.a = 254;
        model->material->color = tint;
        tint.a = 255;
    }
    scale = mdlEffectSampleScalarKeys((u8 *)&sprite->params.size, age, duration);
    scale = scale * sprite->params.sizeScale;
    rotation = mdlEffectSampleScalarKeys((u8 *)&sprite->params.rotation, age, duration);
    if (sprite->tracks != 0) {
        f32 scaleU;
        f32 scaleV;

        mdlEffectWrapTrackFrames(sprite->tracks, age);
        mdlEffectEvalSubPose(sprite->tracks, &track);
        scaleU = 16.0f * track.textureWidth;
        scaleV = 16.0f * track.textureHeight;
        quad.uv[0] = (u16)(track.u0 * scaleU);
        quad.uv[1] = (u16)(track.v0 * scaleV);
        quad.uv[2] = (u16)(track.u1 * scaleU);
        quad.uv[3] = (u16)(track.v0 * scaleV);
        quad.uv[4] = (u16)(track.u1 * scaleU);
        quad.uv[5] = (u16)(track.v1 * scaleV);
        quad.uv[6] = (u16)(track.u0 * scaleU);
        quad.uv[7] = (u16)(track.v1 * scaleV);
        quad.left = track.left;
        quad.top = track.top;
        quad.right = track.right / 16.0f;
        quad.bottom = track.bottom / 16.0f;
        quad.width = (u32)track.textureWidth;
        quad.height = (u32)track.textureHeight;
        rotation += track.value;
        RpMaterialSetTexture(model->material, track.texture);
    } else if (sprite->tlp != 0) {
        s32 width;
        s32 height;

        FUN_00322fd0(sprite->tlp, age, &frameResult);
        width = (s32)(16.0f * frameResult.width);
        height = (s32)(16.0f * frameResult.height);
        quad.uv[0] = 0;
        quad.uv[1] = 0;
        quad.uv[2] = width;
        quad.uv[3] = 0;
        quad.uv[4] = width;
        quad.uv[5] = height;
        quad.uv[6] = 0;
        quad.uv[7] = height;
        width = (s32)((f32)width * frameResult.alpha);
        height = (s32)((f32)height * frameResult.scale);
        quad.left = 0.0f;
        quad.top = 0.0f;
        quad.right = (f32)(width >> 5) / 16.0f;
        quad.bottom = (f32)(height >> 5) / 16.0f;
        quad.width = (u32)frameResult.width;
        quad.height = (u32)frameResult.height;
        RpMaterialSetTexture(model->material, frameResult.frame);
    } else {
        s32 width;
        s32 height;

        GeometryBlockGetTextureInfo(model, &info);
        width = info.width << 4;
        height = info.height << 4;
        quad.uv[0] = 0;
        quad.uv[1] = 0;
        quad.uv[2] = width;
        quad.uv[3] = 0;
        quad.uv[4] = width;
        quad.uv[5] = height;
        quad.uv[6] = 0;
        quad.uv[7] = height;
        quad.left = 0.0f;
        quad.top = 0.0f;
        quad.right = ((f32)width / 32.0f) / 16.0f;
        quad.bottom = ((f32)height / 32.0f) / 16.0f;
        quad.width = info.width;
        quad.height = info.height;
    }
    RpGeometryLock(model->atomic->geometry, 0xFF2);
    vertices = model->atomic->geometry->morphTarget->verts;
    texCoords = (f32 *)model->atomic->geometry->texCoords[0];
    left = quad.left * scale;
    top = quad.top * scale;
    right = quad.right * scale;
    bottom = quad.bottom * scale;
    cosine = cosf(rotation);
    sine = sinf(rotation);
    sumH = left + right;
    sumV = top + bottom;
    sineTop = sumV * sine;
    cosineTop = sumH * cosine;
    vertices[0].x = cosineTop - sineTop;
    vertices[0].y = 0.0f;
    cosineLeft = sumV * cosine;
    vertices[0].z = 0.0f + cosineLeft + sumH * sine;
    diffH = left - right;
    sineLeft = diffH * cosine;
    vertices[1].x = sineLeft - sineTop;
    vertices[1].y = 0.0f;
    sineTop = diffH * sine;
    vertices[1].z = sineTop + cosineLeft;
    diffV = top - bottom;
    cosineLeft = diffV * sine;
    vertices[3].x = sineLeft - cosineLeft;
    vertices[3].y = 0.0f;
    cosineBottom = diffV * cosine;
    vertices[3].z = sineTop + cosineBottom;
    vertices[2].x = cosineTop - cosineLeft;
    vertices[2].y = 0.0f;
    sumH2 = left + right;
    vertices[2].z = 0.0f + cosineBottom + sumH2 * sine;
    inverseWidth = 1.0f / (f32)(u32)(quad.width << 4);
    inverseHeight = 1.0f / (f32)(u32)(quad.height << 4);
    texCoords[2] = (f32)(u32)quad.uv[0] * inverseWidth;
    texCoords[3] = (f32)(u32)quad.uv[1] * inverseHeight;
    texCoords[0] = (f32)(u32)quad.uv[2] * inverseWidth;
    texCoords[1] = (f32)(u32)quad.uv[3] * inverseHeight;
    texCoords[6] = (f32)(u32)quad.uv[6] * inverseWidth;
    texCoords[7] = (f32)(u32)quad.uv[7] * inverseHeight;
    texCoords[4] = (f32)(u32)quad.uv[4] * inverseWidth;
    texCoords[5] = (f32)(u32)quad.uv[5] * inverseHeight;
    {
        EffGeometryBlock *owner = sprite->geometry;
        RpGeometry *geometry = owner->atomic->geometry;

        RpGeometryUnlock(geometry);
        if (owner->kind & 4) {
            geometry->lockedSinceLastInst |= 1;
        }
    }
    if (sprite->params.geometryFlag != 0) {
        model->kind |= 1;
    } else {
        model->kind &= ~1;
    }
    FldBootChain_Start(model, sprite->params.tint.opacity.resourceId.half[0]);
}


// FUN_00347100
void EffSpriteAdvanceFrame(u8 *instance) {
    (((MdlEffectSpriteInstance *)instance)->age)++;
    EffSpriteUpdate(instance);
}
// FUN_00347130
u_long128 FUN_00347130(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_00347140
u_long128 FUN_00347140(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}

// FUN_00347150
void FUN_00347150(u8 *instance, s32 packedColor) {
    ((EffThunderInstance *)instance)->packedColor = packedColor;
}

// FUN_00347160
void FUN_00347160(u8 *instance, f32 scale) {
    ((EffThunderInstance *)instance)->scale = scale;
}


/* Removing this loses FUN_00347170 (MATCH nd0 -> MISMATCH): retail hoists the
   -1 fill constant into the loop preheader - measured W295. */
#pragma opt_loop_invariants on
// FUN_00347170
u32 FUN_00347170(u32 matrixAddress)
{
    RpGeometry *geometry;
    EffMultipartBlock *model;
    u32 raw;
    u32 *colors;
    u32 index;
    MdlEffectBeamWork *work;

    raw = (u32)RwMalloc(sizeof(MdlEffectBeamWork), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectBeamWork));
    work = (MdlEffectBeamWork *)raw;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(work) : "memory");
    memcpy(&work->matrix, (void *)matrixAddress, sizeof(work->matrix));
    model = FUN_00323e10(0xd, 4, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    work->model = model;
    model->kind = model->kind & 0xfffe;
    work->model->kind = work->model->kind & 0xfffb;
    RpGeometryLock(work->model->atomic->geometry, 8);
    colors = (u32*)work->model->atomic->geometry->preLitLum;
    for (index = 0; index < 0x34; index = index + 1) {
        colors[0] = 0xffffffff;
        colors[1] = 0xffffffff;
        colors[2] = 0xffffffff;
        colors[3] = 0xffffffff;
        colors = colors + 4;
    }
    model = work->model;
    geometry = model->atomic->geometry;
    RpGeometryUnlock(geometry);
    if ((model->kind & 4) != 0) {
        geometry->lockedSinceLastInst = geometry->lockedSinceLastInst | 1;
    }
    return raw;
}
#pragma opt_loop_invariants off

// FUN_003472D0
u32 mdlEffectCreateGridForObject(int source)
{
    int record;

    record = mdlEffectResolveRelPtrA(source);
    return FUN_00347170(record);
}


// FUN_00347300
void mdlEffectDestroyGridObject(u8 *instance)
{
    mdlEffectDestroyMultipartGeometry(((MdlEffectFlareInstance *)instance)->geometry);
    RwFree(instance);
}
// FUN_00347350
void *mdlEffectCreateGridFromInstance(void *source) {
    u8 *instance = (u8 *)source;
    return (u8 *)FUN_00347170((u32)(instance + 0x18));
}

// FUN_00347380
void mdlEffectResetEmitterTicks(u8 *instance)
{
    ((EffTrackPath *)instance)->ticks = 0;
}

// FUN_00347390
void mdlEffectIncrementCounter(int instance)
{
  ((MdlEffectFlareInstance *)instance)->age = ((MdlEffectFlareInstance *)instance)->age + 1;
}

/* Draw the lens flares of a light source: project the anchor to the screen, then fill 13 four-quad flare elements
 * (a hidden element gets its quads collapsed to a point) along the line to the screen centre, each tinted by the
 * sampled colour, its own colour and the source scale, and queue the geometry in the flare draw layer. Ported from
 * the Persona 4 twin (mdlEffectRenderFlares at 0x004A6E70). */
/* measured: opt_loop_invariants is off for the element loop (material and scale values are reloaded per element), on for
 * the hidden-element copy loop and the projection loop (see the notes at each switch); the pragma is reset after the
 * function. */
#pragma opt_loop_invariants off
// FUN_003473B0
void mdlEffectRenderFlares(MdlEffectFlareInstance *instance)
{
    RwRGBA color;
    u32 sampledColor;
    EffectVuVector anchor;
    EffectVuVector tintScale;
    s32 baseColor;
    u32 flareColor;
    u32 entryColor;
    s32 age;
    f32 maxDistance;
    f32 dist;
    s32 duration;
    MdlEffectFlareEntry *entry;
    f32 scale;
    u32 outer;
    EffMultipartBlock *geometry;
    RwV3d *vertexBase;
    RwV3d *vertex;
    f32 dx;
    WindTexCoord *uv;
    u32 inner;
    f32 dy;

    effectVuLoad10(&instance->position);
    if (mdlEffectAnchorOnScreen() == 0) {
        return;
    }
    effectVuStore10(&anchor);
    dx = anchor.lane[0] - 320.0f;
    dy = anchor.lane[1] - 224.0f;
    duration = instance->duration;
    age = instance->age;
    geometry = instance->geometry;
    if (!(duration <= 0 || age < duration)) {
        return;
    }
    dist = sqrtf(dx * dx + dy * dy);
    if (dist <= 0.0f) {
        return;
    }
    maxDistance = sqrtf(152576.0f);
    scale = (maxDistance - dist) / maxDistance;
    scale = scale * instance->scale;
    sampledColor = mdlEffectSamplePackedColor((u8 *)&instance->tint.color, (u8 *)&instance->tint.opacity, age, duration);
    EFFECT_VU_UNPACK_SCALED_V0_TO11(sampledColor, 0.003921569f);
    baseColor = instance->packedColor;
    EFFECT_VU_UNPACK_SCALED_V0(baseColor, 0.003921569f);
    effectVuMultiply10By11();
    effectVuStore10(&tintScale);
    RpGeometryLock(geometry->atomic->geometry, 0xFF2);
    vertex = geometry->atomic->geometry->morphTarget->verts;
    vertexBase = vertex;
    uv = (WindTexCoord *)geometry->atomic->geometry->texCoords[0];
    entry = gEffectFlareEntries[instance->variant];
    outer = 0;
    while (outer < 13) {
        if ((entry->packedColor & 0xFF000000) == 0) {
            uv += 16;
/* measured: hoist the address bases of the hidden-flare position copies. */
#pragma opt_loop_invariants on
            for (inner = 0; inner < 4; inner++) {
                vertex[0] = gEffectZeroPosition;
                vertex[1] = gEffectZeroPosition;
                vertex[2] = gEffectZeroPosition;
                vertex[3] = gEffectZeroPosition;
                vertex += 4;
            }
/* measured: the outer loop reloads its material table and scale values instead of hoisting them. */
#pragma opt_loop_invariants off
            if (gEffectTint.a != 0xff) {
                geometry->materials[outer & 0xffff]->color = gEffectTint;
            } else {
                gEffectTint.a = 0xfe;
                geometry->materials[outer & 0xffff]->color = gEffectTint;
                gEffectTint.a = 0xff;
            }
        } else {
            RwTexture *texture;
            f32 fx;
            f32 fy;
            f32 size;
            f32 ratio;
            s32 centerX;
            s32 centerY;
            s32 half;
            u32 outWord;
            f32 left;
            f32 top;
            f32 span;

            texture = FUN_003210a0(entry->texture);
            RpMaterialSetTexture(geometry->materials[outer & 0xffff], texture);
            fx = dx * entry->positionFactor;
            fy = dy * entry->positionFactor;
            centerX = (s32)(320.0f + fx);
            centerY = (s32)(224.0f + fy);
            size = sqrtf(fx * fx + fy * fy);
            ratio = size / dist;
            ratio = ratio * scale;
            size = 128.0f;
            size = size * entry->sizeFactor;
            size = size * ratio;
            half = (s32)(0.5f * size);
            flareColor = ((u32)(255.0f * sqrtf(ratio)) << 24) | 0xFFFFFF;
            EFFECT_VU_UNPACK_SCALED_V0_TO11(flareColor, 0.003921569f);
            entryColor = entry->packedColor;
            EFFECT_VU_UNPACK_SCALED_V0(entryColor, 0.003921569f);
            effectVuMultiply10By11();
            effectVuLoad11(&tintScale);
            effectVuMultiply10By11();
            outWord = effectVuPackColorBits(0x437F0000U);
            *(u32 *)&color = outWord;
            if (color.a != 0xff) {
                geometry->materials[outer & 0xffff]->color = color;
            } else {
                color.a = 0xfe;
                geometry->materials[outer & 0xffff]->color = color;
                color.a = 0xff;
            }
            uv[0].u = 0.0f;
            uv[0].v = 0.0f;
            uv[1].u = 0.9375f;
            uv[1].v = 0.0f;
            uv[2].u = 0.0f;
            uv[2].v = 0.9375f;
            uv[3].u = 0.9375f;
            uv[3].v = 0.9375f;
            half = (half >> 1) - 1;
            left = (f32)(centerX - half);
            vertex[0].x = left;
            top = (f32)(centerY - half);
            vertex[0].y = top;
            span = (f32)half;
            vertex[1].x = vertex[0].x + span;
            vertex[1].y = vertex[0].y;
            vertex[2].x = vertex[0].x;
            vertex[2].y = vertex[0].y + span;
            vertex[3].x = vertex[0].x + span;
            vertex[3].y = vertex[0].y + span;
            uv[4].u = 0.9375f;
            uv[4].v = 0.0f;
            uv[5].u = 0.0f;
            uv[5].v = 0.0f;
            uv[6].u = 0.9375f;
            uv[6].v = 0.9375f;
            uv[7].u = 0.0f;
            uv[7].v = 0.9375f;
            vertex[4].x = (f32)centerX;
            vertex[4].y = top;
            vertex[5].x = vertex[4].x + span;
            vertex[5].y = vertex[4].y;
            vertex[6].x = vertex[4].x;
            vertex[6].y = vertex[4].y + span;
            vertex[7].x = vertex[4].x + span;
            vertex[7].y = vertex[4].y + span;
            uv[8].u = 0.0f;
            uv[8].v = 0.9375f;
            uv[9].u = 0.9375f;
            uv[9].v = 0.9375f;
            uv[10].u = 0.0f;
            uv[10].v = 0.0f;
            uv[11].u = 0.9375f;
            uv[11].v = 0.0f;
            vertex[8].x = left;
            vertex[8].y = (f32)centerY;
            vertex[9].x = vertex[8].x + span;
            vertex[9].y = vertex[8].y;
            vertex[10].x = vertex[8].x;
            vertex[10].y = vertex[8].y + span;
            vertex[11].x = vertex[8].x + span;
            vertex[11].y = vertex[8].y + span;
            uv[12].u = 0.9375f;
            uv[12].v = 0.9375f;
            uv[13].u = 0.0f;
            uv[13].v = 0.9375f;
            uv[14].u = 0.9375f;
            uv[14].v = 0.0f;
            uv[15].u = 0.0f;
            uv[15].v = 0.0f;
            vertex[12].x = (f32)centerX;
            vertex[12].y = (f32)centerY;
            vertex[13].x = vertex[12].x + span;
            vertex[13].y = vertex[12].y;
            vertex[14].x = vertex[12].x;
            vertex[14].y = vertex[12].y + span;
            vertex[15].x = vertex[12].x + span;
            vertex[15].y = vertex[12].y + span;
            vertex += 16;
            uv += 16;
        }
        outer++;
        entry++;
    }
    {
        RwV2d *viewWindow;
        f32 nearPlane;
        f32 farPlane;
        f32 deviceDepth;
        f32 denominator;
        f32 numerator;
        f32 depth;
        f32 halfWidth;
        f32 halfHeight;
        u32 index;
        RwV3d *corner;
        RpGeometry *lockedGeometry;

        viewWindow = &kwlnGetMainCamera()->viewWindow;
        nearPlane = kwlnGetMainCamera()->nearPlane;
        farPlane = kwlnGetMainCamera()->farPlane;
        deviceDepth = -65535.0f;
        denominator = deviceDepth * farPlane - -255.0f * (farPlane - nearPlane);
        numerator = deviceDepth * nearPlane;
        depth = numerator * farPlane / denominator;
        halfWidth = 2.0f * (viewWindow->x * depth);
        halfHeight = 2.0f * (viewWindow->y * depth);
        corner = vertexBase;
/* measured: retain the screen dimensions across the projection loop. */
#pragma opt_loop_invariants on
        for (index = 0; index < 0xD0; index++) {
            corner->x = (0.5f + -corner->x / 640.0f) * halfWidth;
            corner->y = (0.5f + -corner->y / 448.0f) * halfHeight;
            corner->z = 1.0f + depth;
            corner++;
        }
        lockedGeometry = geometry->atomic->geometry;
        RpGeometryUnlock(lockedGeometry);
        if (geometry->kind & 4) {
            lockedGeometry->lockedSinceLastInst |= 1;
        }
        RwFrameTransform((RwFrame *)geometry->frame, RwFrameGetLTM(kwlnGetMainCamera()->object.object.parent), rwCOMBINEREPLACE);
        {
            u16 layer;

            layer = kwlnGetDrawLayer();
            kwlnSetDrawLayer(5);
            FUN_003243d0(geometry, instance->tint.opacity.resourceId.half[0]);
            kwlnSetDrawLayer(layer);
        }
    }
}
#pragma opt_loop_invariants reset


// FUN_00347CB0
void mdlEffectIncrementAndRender(int instance)
{
    (((MdlEffectFlareInstance *)instance)->age)++;
    mdlEffectRenderFlares((MdlEffectFlareInstance *)instance);
}
// FUN_00347CE0
u_long128 FUN_00347ce0(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_00347CF0
void mdlEffectSetWord5(u32 *instance, u32 value)
{
  instance[5] = value;
}


// FUN_00347D00
void FUN_00347d00(void)
{
    MdlEffectDevice *device;

    gEffectShakePending = 0;
    DAT_007ce550 = 0;
    gEffectShakeAmplitudeH = 0;
    gEffectShakeAmplitudeV = 0;
    gEffectShakeDisplacement[0] = 0;
    gEffectShakeDisplacement[1] = 0;
    gEffectShakeFrame = func_004caf10();
    device = (MdlEffectDevice *)FUN_00198590();
    func_004cb420(gEffectShakeFrame, device->frame);
}

/* Randomize and clamp the two camera-shake displacements, then translate the shake frame by the camera's right axis.
 * Ported from the Persona 4 twin (mdlEffectUpdateShakeFrame at 0x004A7830, found by name), with its pragma set
 * (optimization level 3, scheduling, loop rotation, tail calls, common subexpressions, propagation and loop invariants
 * off).
 * Residual (measured nd 306 / 25 edits, 136 of 136 instructions and the 0x70 frame as retail): retail computes the
 * byte offset of the axis (`idx * 4`) once into a third saved register and forms the three axis addresses lazily
 * after the random call; this compile forms the three axis pointers at the top of the iteration (each with its own
 * shift in a saved register), the lazy form recomputes the shift per use. The twin's byte-offset pointer arithmetic is
 * what keeps the shared offset; no typed spelling measured did (array subscripts, pointer locals, all pragma subsets, a local record of
 * {initial[2], delta[2]}: 42 edits). Measured byte-exact variant (0 edits, relocation words only; banned raw-offset form, not used):
 * `axisOffset = idx * 4;` then `axisAmplitude = (f32 *)((u8 *)delta + axisOffset)` and the same two spellings for the displacement table and the
 * threshold, as the Persona 4 twin writes it. */
#pragma push
#pragma optimization_level 3
/* Removing this loses FUN_00347D60 (NONMATCHING nd304 -> NONMATCHING nd316) - measured. */
#pragma schedule off
#pragma opt_loop_invariants off
#pragma opt_rotateloops off
#pragma tailcall off
/* Removing this loses FUN_00347D60 (NONMATCHING nd304 -> NONMATCHING nd351) - measured. */
#pragma opt_common_subs off
#pragma opt_propagation off
// FUN_00347D60 NONMATCHING
void mdlEffectUpdateShakeFrame(void)
{
    f32 *axisThreshold;
    f32 delta[2];
    f32 initial[2] = {0.6f, 0.6f};
    RwV3d translation;
    s32 idx;
    f32 *axisDisplacement;
    f32 *axisAmplitude;
    f32 amplitude;
    f32 step;
    f32 horizontalDisplacement;
    f32 magnitude;
    f32 percentScale;
    f32 signZero;
    f32 displacement;
    f32 randomSample;
    RwFrame *cameraFrame;

    if (gEffectShakePending == 0) {
        return;
    }
    gEffectShakePending = 0;
    percentScale = 0.01f;
    delta[0] = percentScale * gEffectShakeAmplitudeH;
    delta[1] = percentScale * gEffectShakeAmplitudeV;
    for (idx = 0; idx < 2; idx++) {
        axisAmplitude = &delta[idx];
        axisDisplacement = &gEffectShakeDisplacement[idx];
        axisThreshold = &initial[idx];
        amplitude = *axisAmplitude;
        if (amplitude != 0.0f) {
            step = 0.5f;
            randomSample = effMiscRandFloat(NULL);
            {
                const f32 weightedRandom = 0.5f * (amplitude * randomSample);

                signZero = 0.0f;
                step = step * amplitude + weightedRandom;
            }
            displacement = *axisDisplacement;
            magnitude = fabsf(displacement);
            if (!(magnitude < (amplitude * *axisThreshold))) {
                if (displacement <= signZero) {
                    *axisDisplacement = displacement + step;
                } else {
                    *axisDisplacement = displacement - step;
                }
            } else {
                f32 random2 = effMiscRandFloat(NULL);

                magnitude = step * (random2 - 0.5f);
                *axisDisplacement = 0.0f + *axisDisplacement + 2.0f * magnitude;
            }
            displacement = -amplitude;
            if (*axisDisplacement < displacement) {
                *axisDisplacement = displacement;
            }
            if (!(*axisDisplacement <= amplitude)) {
                *axisDisplacement = amplitude;
            }
        }
    }
    cameraFrame = kwlnGetMainCamera()->object.object.parent;
    horizontalDisplacement = gEffectShakeDisplacement[0];
    magnitude = gEffectShakeFade;
    translation.x = magnitude * (cameraFrame->modelling.right.x * horizontalDisplacement);
    translation.y = magnitude * (gEffectShakeDisplacement[1] + cameraFrame->modelling.right.y * horizontalDisplacement);
    translation.z = magnitude * (cameraFrame->modelling.right.z * horizontalDisplacement);
    RwFrameTranslate(gEffectShakeFrame, &translation, rwCOMBINEREPLACE);
}
#pragma pop


#pragma push
// FUN_00347F80
void FUN_00347f80(void)
{
  RwFrameTranslate(gEffectShakeFrame,&gEffectZeroPosition,0);
  gEffectShakePending = 0;
}
#pragma pop


// FUN_00347FC0
u32 FUN_00347fc0(int object)
{
    int source;
    u32 raw;

    source = mdlEffectResolveRelPtrA(object);
    raw = (u32)RwMalloc(sizeof(MdlEffectCopyBlock), 0x40000);
    ((MdlEffectCopyBlock *)raw)->unk0 = 0;
    memcpy(((MdlEffectCopyBlock *)raw)->data, (void *)source, sizeof(((MdlEffectCopyBlock *)raw)->data));
    return raw;
}



// FUN_00348030
void mdlEffectReleaseSequenceFrame(int instance)
{
    RwFrameTranslate(gEffectShakeFrame, &gEffectZeroPosition, 0);
    gEffectShakePending = 0;
    RwFree((void *)instance);
}


// FUN_00348090
u32 FUN_00348090(int object)
{
    MdlEffectCopyBlock *block;
    u32 raw;

    raw = (u32)RwMalloc(sizeof(MdlEffectCopyBlock), 0x40000);
    block = (MdlEffectCopyBlock *)raw;
    block->unk0 = 0;
    memcpy(block->data, ((MdlEffectCopyBlock *)object)->data, sizeof(block->data));
    return raw;
}

// FUN_00348100
void mdlEffectListClear(u32 *list)
{
    *list = 0;
}


// FUN_00348110
void mdlEffectApplyShakeEnvelope(const MdlEffectShakeRecord *record, s32 elapsed)
{
    f32 scaledValue;
    f32 fadeInDuration;
    f32 fadeOutDuration;
    f32 amplitude;
    f32 fade;
    s32 fadeOutTicks;
    s32 duration;
    s32 amplitudeWord;
    u32 frame;
    s32 interval;

    frame = elapsed;
    duration = record->duration;
    fade = 1.0f;
    if (duration < (s32)frame) {
        if (duration != 0) {
            return;
        }
    }
    if (duration > 0) {
        interval = record->fadeIn;
        if ((u32)frame < interval) {
            scaledValue = (f32)(s32)frame;
            fadeInDuration = (f32)(u32)interval;
            fade = scaledValue / fadeInDuration;
        } else {
            fadeOutTicks = record->fadeOut;
            if ((u32)(duration - fadeOutTicks) < (u32)frame) {
                if (fadeOutTicks != 0) {
                    interval = duration - (s32)frame;
                    scaledValue = (f32)interval;
                    fadeOutDuration = (f32)(u32)fadeOutTicks;
                    fade = scaledValue / fadeOutDuration;
                } else {
                    fade = 0.0f;
                }
            }
        }
    }
    amplitudeWord = record->amplitude;
    amplitude = (f32)(u16)amplitudeWord;
    scaledValue = 10.0f * amplitude;
    gEffectShakeAmplitudeV = scaledValue;
    gEffectShakeAmplitudeH = (f32)((4.0f * scaledValue) / 10.0f);
    gEffectShakeFade = fade;
    gEffectShakePending = 1;
}


// FUN_003482B0
void mdlEffectAdvanceSequenceCallback(MdlEffectShakeTask *instance) {
    mdlEffectApplyShakeEnvelope(&instance->record, instance->frame);
    instance->frame += 1;
}


// FUN_003482F0
void FUN_003482f0(void)
{
}

// FUN_00348300
void FUN_00348300(MdlEffectShakeTask *instance) {
    mdlEffectApplyShakeEnvelope(&instance->record, instance->frame);
    instance->frame += 1;
}


/* Build four screen-space vertices for a billboard quad from the parameters' bounds, color and
 * scale, and fill in depth, color and UV values. Return 0 if the quad is off-screen or its UV
 * extent is degenerate or too large. */
/* measured: mdlEffectProjectBillboardQuad nd 647 -> 0 with loop invariants enabled;
 * retail converts the color channels before the vertex loop. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00348340
u32 mdlEffectProjectBillboardQuad(u8 *parameters, u8 *vertexData)
{
    const MdlEffectBillboardParameters *source = (const MdlEffectBillboardParameters *)parameters;
    MdlEffectScreenVertex *vertices = (MdlEffectScreenVertex *)vertexData;
    f32 value;
    f32 sine;
    f32 component;
    f32 centerU;
    f32 centerV;
    f32 leftU;
    f32 topV;
    f32 rightU;
    f32 bottomV;
    f32 cosine;
    f32 secondComponent;
    f32 firstComponent;
    f32 coordinate;
    f32 scale;
    f32 left;
    f32 uExtent, vExtent;
    f32 firstTerm;
    f32 secondTerm;
    u32 vertexIndex;
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;

    if (source->left > 640.0f ||
        source->top > 448.0f ||
        source->right < 0.0f ||
        source->bottom < 0.0f) {
        return 0;
    }
    red = source->color[0];
    green = source->color[1];
    blue = source->color[2];
    alpha = source->color[3];
    firstTerm = 1.0f / kwlnGetMainCamera()->nearPlane;
    secondTerm = RwIm2DGetNearScreenZ();
    for (vertexIndex = 0; vertexIndex < 4; vertexIndex++) {
        vertices[vertexIndex].reciprocalDepth = firstTerm;
        vertices[vertexIndex].red = (f32)red;
        vertices[vertexIndex].green = (f32)green;
        vertices[vertexIndex].blue = (f32)blue;
        vertices[vertexIndex].alpha = (f32)alpha;
        vertices[vertexIndex].z = secondTerm;
    }
    centerU = source->centerX / gEffectScreenCapture.width;
    centerV = source->centerY / gEffectScreenCapture.height;
    scale = source->scale;
    left = source->left;
    coordinate = left / gEffectScreenCapture.width;
    firstComponent = source->top / gEffectScreenCapture.height;
    secondComponent = source->right / gEffectScreenCapture.width;
    component = source->bottom / gEffectScreenCapture.height;
    value = coordinate - centerU;
    leftU = scale * value;
    value = firstComponent - centerV;
    topV = scale * value;
    value = secondComponent - centerU;
    rightU = scale * value;
    value = component - centerV;
    bottomV = scale * value;
    value = leftU - rightU;
    uExtent = fabsf(value);
    value = topV - bottomV;
    vExtent = fabsf(value);
    if (!(uExtent > 0.0f &&
          vExtent > 0.0f &&
          uExtent < 7.0f &&
          vExtent < 7.0f)) {
        return 0;
    }
    vertices[0].x = left;
    vertices[0].y = source->top;
    vertices[1].x = source->left;
    vertices[1].y = source->bottom;
    vertices[2].x = source->right;
    vertices[2].y = source->bottom;
    vertices[3].x = source->right;
    vertices[3].y = source->top;
    if (source->angle == 0.0f) {
        firstComponent = leftU + centerU;
        secondComponent = rightU + centerU;
        component = topV + centerV;
        value = bottomV + centerV;
        vertices[0].u = firstComponent;
        vertices[0].v = component;
        vertices[1].u = firstComponent;
        vertices[1].v = value;
        vertices[2].u = secondComponent;
        vertices[2].v = value;
        vertices[3].u = secondComponent;
        vertices[3].v = component;
    } else {
        cosine = cosf(source->angle);
        sine = sinf(source->angle);
        /* Reuse the two scratch terms for the top-edge rotation. */
        firstTerm = topV * sine;
        firstComponent = leftU * cosine;
        component = firstComponent - firstTerm;
        vertices[0].u = centerU + component;
        secondTerm = topV * cosine;
        secondComponent = leftU * sine;
        component = secondComponent + secondTerm;
        vertices[0].v = centerV + component;
        coordinate = bottomV * sine;
        component = firstComponent - coordinate;
        vertices[1].u = centerU + component;
        firstComponent = bottomV * cosine;
        component = secondComponent + firstComponent;
        vertices[1].v = centerV + component;
        secondComponent = rightU * cosine;
        component = secondComponent - coordinate;
        vertices[2].u = centerU + component;
        component = rightU * sine;
        value = component + firstComponent;
        vertices[2].v = centerV + value;
        value = secondComponent - firstTerm;
        vertices[3].u = centerU + value;
        value = component + secondTerm;
        vertices[3].v = centerV + value;
    }
    return 1;
}
#pragma pop
/* opt_loop_invariants on: mdlEffectBuildRectQuad 504B -> 488B, under its 496B window. */
#pragma opt_loop_invariants on


// FUN_00348760
void mdlEffectBuildRectQuad(u8 *parameters, float *vertexData)
{
    MdlEffectBillboardParameters *source = (MdlEffectBillboardParameters *)parameters;
    MdlEffectScreenVertex *vertices = (MdlEffectScreenVertex *)vertexData;
    f32 reciprocalDepth;
    f32 screenDepth;
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
    u32 index;

    red = source->color[0];
    green = source->color[1];
    blue = source->color[2];
    alpha = source->color[3];
    reciprocalDepth = 1.0f / ((MdlEffectCamera *)FUN_00198590())->nearPlane;
    screenDepth = RwIm2DGetNearScreenZ();
    index = 0;
    while (index < 4) {
        vertices[index].reciprocalDepth = reciprocalDepth;
        vertices[index].red = (f32)red;
        vertices[index].green = (f32)green;
        vertices[index].blue = (f32)blue;
        vertices[index].alpha = (f32)alpha;
        vertices[index].z = screenDepth;
        index = index + 1;
    }
    vertices[0].x = source->left;
    vertices[0].y = source->top;
    vertices[1].x = source->left;
    vertices[1].y = source->bottom;
    vertices[2].x = source->right;
    vertices[2].y = source->bottom;
    vertices[3].x = source->right;
    vertices[3].y = source->top;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].u = 0.0f;
    vertices[1].v = 1.0f;
    vertices[2].u = 1.0f;
    vertices[2].v = 1.0f;
    vertices[3].u = 1.0f;
    vertices[3].v = 0.0f;
}
#pragma opt_loop_invariants reset


/* Build rectangle vertices with UVs shifted by the angle and magnitude in the input parameters. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00348950
void mdlEffectBuildOffsetQuad(MdlEffectBillboardParameters *parameters, MdlEffectScreenVertex *vertices)
{
    extern RwCamera* kwlnGetMainCamera();
    f32 value;
    f32 component;
    f32 verticalOffset;
    f32 horizontalOffset;
    f32 angleRadians;
    f32 secondComponent;
    f32 coordinate;
    f32 reciprocalDepth;
    f32 screenDepth;
    u32 index;
    u32 red;
    u32 green;
    u32 blue;
    u32 alpha;
    MdlEffectScreenVertex *currentVertex;

    red = parameters->color[0];
    green = parameters->color[1];
    blue = parameters->color[2];
    alpha = parameters->color[3];
    angleRadians = gEffectDegToRad * parameters->angle;
    horizontalOffset = parameters->scale;
    verticalOffset = horizontalOffset * sinf(angleRadians);
    horizontalOffset = horizontalOffset * cosf(angleRadians);
    reciprocalDepth = 1.0f / kwlnGetMainCamera()->nearPlane;
    screenDepth = RwIm2DGetNearScreenZ();
    index = 0;
    while (index < 4U) {
        currentVertex = &vertices[index];
        currentVertex->reciprocalDepth = reciprocalDepth;
        currentVertex->red = (f32)(u32)red;
        currentVertex->green = (f32)(u32)green;
        currentVertex->blue = (f32)(u32)blue;
        currentVertex->alpha = (f32)(u32)alpha;
        currentVertex->z = screenDepth;
        index += 1;
    }
    vertices[0].x = parameters->left;
    vertices[0].y = parameters->top;
    vertices[1].x = parameters->left;
    vertices[1].y = parameters->bottom;
    vertices[2].x = parameters->right;
    vertices[2].y = parameters->bottom;
    vertices[3].x = parameters->right;
    vertices[3].y = parameters->top;
    coordinate = (parameters->left + verticalOffset) / gEffectScreenCapture.width;
    secondComponent = (parameters->top + horizontalOffset) / gEffectScreenCapture.height;
    component = (parameters->right + verticalOffset) / gEffectScreenCapture.width;
    value = (parameters->bottom + horizontalOffset) / gEffectScreenCapture.height;
    vertices[0].u = coordinate;
    vertices[0].v = secondComponent;
    vertices[1].u = coordinate;
    vertices[1].v = value;
    vertices[2].u = component;
    vertices[2].v = value;
    vertices[3].u = component;
    vertices[3].v = secondComponent;
}
#pragma pop

/* opt_loop_invariants on: mdlEffectBuildDirectRectQuad 468B -> 452B, under its 464B window. */
#pragma opt_loop_invariants on

// FUN_00348BD0
void mdlEffectBuildDirectRectQuad(u8 *parameters, float *vertexData)
{
    MdlEffectRectParameters *source = (MdlEffectRectParameters *)parameters;
    MdlEffectScreenVertex *vertices = (MdlEffectScreenVertex *)vertexData;
    f32 reciprocalDepth;
    f32 screenDepth;
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
    u32 index;

    red = source->color[0];
    green = source->color[1];
    blue = source->color[2];
    alpha = source->color[3];
    reciprocalDepth = 1.0f / ((MdlEffectCamera *)FUN_00198590())->nearPlane;
    screenDepth = RwIm2DGetNearScreenZ();
    index = 0;
    while (index < 4) {
        vertices[index].reciprocalDepth = reciprocalDepth;
        vertices[index].red = (f32)red;
        vertices[index].green = (f32)green;
        vertices[index].blue = (f32)blue;
        vertices[index].alpha = (f32)alpha;
        vertices[index].z = screenDepth;
        index = index + 1;
    }
    vertices[0].x = source->left;
    vertices[0].y = source->top;
    vertices[1].x = source->left;
    vertices[1].y = source->bottom;
    vertices[2].x = source->right;
    vertices[2].y = source->bottom;
    vertices[3].x = source->right;
    vertices[3].y = source->top;
}
#pragma opt_loop_invariants reset


// FUN_00348DA0
void mdlEffectDrawProjectedBillboard(MdlEffectChainBody *body,u32 *handle)
{
  int projected;
  u8 quadBuffer [256];
  u8 projectedBuffer [256];
  u32 savedState;
  FUN_004d81b0(2,&savedState);
  RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (*handle));
  mdlFileEmitMaskedFrame1Packet();
  RpSkyRenderStateSet(2, (void*)0x44);
  RpSkyRenderStateSet(3, (void*)0x31001);
  mdlEffectBuildRectQuad((u8 *)&body->params,(float *)(&quadBuffer));
  RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(quadBuffer), 4, gEffectQuadIndices, 6);
  mdlFileRestoreFrame1Packet();
  RpSkyRenderStateSet(2, (void*)(savedState | 0x10));
  projected = mdlEffectProjectBillboardQuad((u8 *)&body->params,(u8 *)(projectedBuffer));
  if (projected != 0) {
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (gEffectScreenCapture.raster));
    RpSkyRenderStateSet(3, (void*)0x31001);
    FUN_003295c0(0x6fc009fc00a);
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(projectedBuffer), 4, gEffectQuadIndices, 6);
    FUN_00329630();
  }
  RpSkyRenderStateSet(2, (void*)savedState);
}


// FUN_00348F30
void mdlEffectInitRandomQuad(int parameters, float *entry)
{
    MdlEffectQuadParameters *source = (MdlEffectQuadParameters *)parameters;
    MdlEffectQuadEntry *quad = (MdlEffectQuadEntry *)entry;
    MdlEffectQuadState *rectangle;
    f32 centerY;
    f32 spread;
    f32 halfSize;
    f32 centerX;

    quad->frame = effMiscRand(0) % (u32)(source->frameRange + 1);
    quad->progress = gNegPI;
    rectangle = &quad->state;
    rectangle->unk8 = source->unk10;
    rectangle->unkC = source->unk14;
    rectangle->unk4 = source->unkC;
    halfSize = 0.5f * (f32)source->size;
    spread = source->spread;
    centerX = source->centerX + spread * (2.0f * (FUN_00358030(0) - 0.5f));
    centerY = source->centerY + spread * (2.0f * (FUN_00358030(0) - 0.5f));
    rectangle->centerX = centerX;
    rectangle->centerY = centerY;
    rectangle->left = centerX - halfSize;
    rectangle->top = centerY - halfSize;
    rectangle->right = centerX + halfSize;
    rectangle->bottom = centerY + halfSize;
}


// FUN_00349090
void FUN_00349090(BlurFilterParameters *params, BlurFilterSlot *slot)
{
    int count;
    PackedRgba colour;
    int index;
    u8 alphaByte;
    float sine;
    float scaled;
    float alpha;
    float wave;

    count = params->unk00.signedValue;
    colour.word = params->unk0C.colour.word;
    alpha = (float)colour.rgba.a;
    for (index = 0; index < count; index = index + 1) {
        if (slot->unk00.unsignedValue == 0) {
            if (slot->unk04.scalar > gPI) {
                mdlEffectInitRandomQuad((int)params, (float *)slot);
            }
            sine = FUN_0052e878(slot->unk04.scalar);
            slot->unk18 = params->unk18.scalar * sine + 1.0f;
            wave = uGpffff8018 * (uGpffff8020 - fabs(slot->unk04.scalar));
            scaled = alpha * wave;
            alphaByte = (u8)scaled;
            slot->unk0C.byte[3] = alphaByte;
            slot->unk04.scalar = slot->unk04.scalar + params->unk08.scalar;
        } else {
            slot->unk0C.byte[3] = 0;
            slot->unk00.unsignedValue = slot->unk00.unsignedValue - 1;
        }
        slot = slot + 1;
    }
}


// FUN_00349260
void effBlurFilterSpawnSlot(int object, float *slotData)
{
    BlurFilterParameters *parameters = (BlurFilterParameters *)object;
    BlurFilterSlot *slot = (BlurFilterSlot *)slotData;
    BlurFilterQuad *drawData;
    f32 centerY;
    f32 angle;
    f32 centerX;
    f32 halfSize;

    slot->unk00.unsignedValue = effMiscRand(0) % (u32)(parameters->unk04.unsignedValue + 1);
    slot->unk04.scalar = gNegPI;
    drawData = (BlurFilterQuad *)&slot->pad08;
    slot->unk10 = parameters->unk10.signedValue;
    slot->unk14 = parameters->unk14.scalar;
    slot->unk0C.signedValue = parameters->unk0C.colour.word;
    halfSize = 0.5f * (f32)parameters->unk28.signedValue;
    angle = gPI * (2.0f * (FUN_00358030(0) - 0.5f));
    centerX = parameters->unk30;
    centerX = centerX + (810.0f - halfSize - centerX) * FUN_00358030(0);
    centerX = (f32)(0.5f * centerX);
    centerY = parameters->unk2C;
    centerY = centerY + (650.0f - halfSize - centerY) * FUN_00358030(0);
    centerY = (f32)(0.5f * centerY);
    centerX = centerX + 0.85f * halfSize;
    centerY = centerY + 0.85f * halfSize;
    centerX = parameters->unk1C + centerX * (f32)cosf(angle);
    centerY = parameters->unk20 + centerY * (f32)sinf(angle);
    drawData->unk14 = centerX;
    drawData->unk18 = centerY;
    drawData->unk1C = centerX - halfSize;
    drawData->unk20 = centerY - halfSize;
    drawData->unk24 = centerX + halfSize;
    drawData->unk28 = centerY + halfSize;
}


// FUN_00349450
void FUN_00349450(BlurFilterParameters *params, BlurFilterSlot *slot)
{
    int count;
    PackedRgba colour;
    int index;
    u8 alphaByte;
    float sine;
    float scaled;
    float alpha;
    float wave;

    count = params->unk00.signedValue;
    colour.word = params->unk0C.colour.word;
    alpha = (float)colour.rgba.a;
    for (index = 0; index < count; index = index + 1) {
        if (slot->unk00.unsignedValue == 0) {
            if (slot->unk04.scalar > gPI) {
                effBlurFilterSpawnSlot((int)params, (float *)slot);
            }
            sine = FUN_0052e878(slot->unk04.scalar);
            slot->unk18 = params->unk18.scalar * sine + 1.0f;
            wave = uGpffff8018 * (uGpffff8010 - fabs(slot->unk04.scalar));
            scaled = alpha * wave;
            alphaByte = (u8)scaled;
            slot->unk0C.byte[3] = alphaByte;
            slot->unk04.scalar = slot->unk04.scalar + params->unk08.scalar;
        } else {
            slot->unk0C.byte[3] = 0;
            slot->unk00.unsignedValue = slot->unk00.unsignedValue - 1;
        }
        slot = slot + 1;
    }
}


// FUN_00349620
void effBlurFilterAdvanceSlots(BlurFilterParameters *parameters, BlurFilterSlot *slot)
{
    s32 slotCount;
    PackedRgba color;
    s32 slotIndex;
    s32 centerY;
    f32 wave;
    s32 radius;
    f32 fraction;
    f32 alphaF;
    s32 centerX;

    slotCount = parameters->unk00.signedValue;
    color.word = (u32)parameters->unk0C.colour.word;
    alphaF = (f32)color.rgba.a;
    for (slotIndex = 0; slotIndex < slotCount; slotIndex++) {
        if (!(slot->unk00.scalar < 0.0f)) {
            wave = sinf(slot->unk04.scalar);
            slot->unk18 = parameters->unk18.scalar * wave * (1.0f - slot->unk00.scalar) + 1.0f;
            slot->unk0C.signedValue = parameters->unk0C.colour.word;
            wave = alphaF * (1.0f - slot->unk00.scalar);
            slot->unk0C.byte[3] = (u8)(u32)wave;
            radius = (s32)((f32)parameters->unk28.signedValue * slot->unk00.scalar);
            centerX = (s32)parameters->unk20;
            centerY = (s32)parameters->unk24;
            slot->unk1C = (f32)centerX;
            slot->unk20 = (f32)centerY;
            slot->unk24 = (f32)(centerX - radius);
            slot->unk28 = (f32)(centerY - radius);
            slot->unk2C = (f32)(centerX + radius);
            slot->unk30 = (f32)(centerY + radius);
            slot->unk04.scalar = slot->unk04.scalar + parameters->unk1C;
            wave = parameters->unk04.scalar;
            fraction = slot->unk00.scalar;
            slot->unk00.scalar = fraction + wave;
            if (!(fraction + wave <= 1.0f)) {
                slot->unk04.scalar = 0.0f;
                slot->unk00.scalar = 0.0f;
                slot->unk10 = parameters->unk10.signedValue;
                slot->unk14 = parameters->unk14.scalar;
            }
        } else {
            slot->unk00.scalar = slot->unk00.scalar + parameters->unk04.scalar;
        }
        slot++;
    }
}


// FUN_00349870
void effBlurFilterUpdateScreenRect(BlurFilterNode *node)
{
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 duration = config->duration;
    s32 elapsed;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (elapsed == 0) {
        base->unk10.signedValue = 0x43A00000;
        base->unk14.signedValue = 0x43600000;
        base->unk18.signedValue = 0;
        base->unk1C = 0.0f;
        base->unk20 = 640.0f;
        base->unk24 = 448.0f;
        base->unk04.unsignedValue = config->tint.opacity.resourceId.signedValue;
    }
    if (duration >= elapsed) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk00.signedValue = effectVuPackColorViaSlotV0();
        base->unk0C.scalar = 1.0f + 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->intensity.keys, elapsed, duration);
        base->unk08.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->spread.keys, elapsed, duration);
        return;
    }
    base->unk00.signedByte[3] = 0;
}


// FUN_00349A30
void FUN_00349a30(int object)
{
    u8 buffer[256];
    MdlEffectDrawDesc *desc;
    RwRGBA *color;
    int projected;

    desc = ((MdlEffectDrawOwner *)object)->desc;
    color = &desc->color;
    if ((color->a > 0) &&
        ((projected = mdlEffectProjectBillboardQuad((u8 *)color, (u8 *)(buffer))) != 0)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gEffectScreenCapture.raster);
        RpSkyRenderStateSet(3, (void*)0x31001);
        FUN_003295c0(0x6fc009fc00a);
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(buffer), 4, gEffectQuadIndices, 6);
        FUN_00329630();
    }
}


// FUN_00349AF0
void effBlurFilterUpdateRectFromScale(BlurFilterNode *node)
{
    EffectVuVector anchor;
    f32 extent;
    f32 anchorScale;
    f32 radius;
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 elapsed;
    s32 duration = config->duration;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (duration >= elapsed) {
        extent = mdlEffectSampleScalarKeys((u8 *)&config->extent.keys, elapsed, duration);
        if (config->screenSpace != 0) {
            base->unk14.scalar = 320.0f;
            base->unk18.scalar = 224.0f;
            base->unk1C = 320.0f - extent;
            base->unk20 = 224.0f - extent;
            base->unk24 = 320.0f + extent;
            base->unk28.scalar = 224.0f + extent;
        } else {
            anchorScale = extent * node->scale.scalar;
            effectVuLoadAddress10((const EffectVuVector *)node);
            radius = mdlEffectAnchorScreenScale(anchorScale);
            effectVuStore10(&anchor);
            base->unk14.scalar = anchor.lane[0];
            base->unk18.scalar = anchor.lane[1];
            base->unk1C = anchor.lane[0] - radius;
            base->unk20 = anchor.lane[1] - radius;
            base->unk24 = anchor.lane[0] + radius;
            base->unk28.scalar = anchor.lane[1] + radius;
        }
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk04.colour.word = effectVuPackColorViaSlotV0();
        base->unk10.scalar = 1.0f + 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->intensity.keys, elapsed, duration);
        base->unk0C.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->spread.keys, elapsed, duration);
        base->unk08.signedValue = config->tint.opacity.resourceId.signedValue;
        return;
    }
    base->unk04.colour.rgba.a = 0;
}


// Reconstructed from the matched draw sibling: unsigned control byte, typed
// state subobject, cached render callbacks, two correctly ordered buffers,
// and a 32-bit draw result. Residual is call-argument setup ordering.
// FUN_00349D30
void FUN_00349d30(int object)
{
    MdlEffectDrawDescC4 *desc;
    u32 *handle;
    int projected;
    MdlEffectDrawStateA *state;
    u8 quadBuffer[256];
    u8 projectedBuffer[256];
    u32 savedState;

    desc = ((MdlEffectDrawOwnerC4 *)object)->desc;
    state = &desc->state;
    if (state->color.a > 0) {
        handle = ((MdlEffectDrawOwnerC4 *)object)->source->handle;
        FUN_004d81b0(2, &savedState);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (*handle));
        mdlFileEmitMaskedFrame1Packet();
        RpSkyRenderStateSet(2, (void*)0x44);
        RpSkyRenderStateSet(3, (void*)0x31001);
        mdlEffectBuildRectQuad((u8 *)&state->color, (float *)quadBuffer);
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(quadBuffer), 4, gEffectQuadIndices, 6);
        mdlFileRestoreFrame1Packet();
        RpSkyRenderStateSet(2, (void*)(savedState | 0x10));
        projected = mdlEffectProjectBillboardQuad((u8 *)&state->color, (u8 *)projectedBuffer);
        if (projected != 0) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (gEffectScreenCapture.raster));
            RpSkyRenderStateSet(3, (void*)0x31001);
            FUN_003295c0(0x6fc009fc00a);
            RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(projectedBuffer), 4, gEffectQuadIndices, 6);
            FUN_00329630();
        }
        RpSkyRenderStateSet(2, (void*)savedState);
    }
}


// FUN_00349ED0
u32 FUN_00349ed0(int object)
{
    int index;
    u32 raw;
    int count;
    int *params;
    MdlEffectChainLink *link;
    MdlEffectChainParams *desc;

    desc = (MdlEffectChainParams *)object;
    params = &desc->count;
    count = *params;
    raw = (u32)RwMalloc(count * sizeof(MdlEffectChainLink), 0x40000);
    for (index = 0; index < count; index = index + 1) {
        link = (MdlEffectChainLink *)raw + index;
        mdlEffectInitRandomQuad((int)params, (float *)link);
        link->y = 4.141593f;
    }
    return raw;
}


// FUN_00349FA0


void FUN_00349fa0(void *instance)


{

  RwFree(instance);

  return;

}


// FUN_00349FD0
void FUN_00349fd0(BlurFilterNode *node)
{
    EffectVuVector anchor;
    f32 extent;
    f32 anchorScale;
    f32 radius;
    BlurFilterSlot *slots = (BlurFilterSlot *)node->slots;
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 elapsed;
    s32 duration = config->duration;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (duration >= elapsed) {
        extent = mdlEffectSampleScalarKeys((u8 *)&config->extent.keys, elapsed, duration);
        if (config->screenSpace != 0) {
            base->unk1C = 320.0f;
            base->unk20 = 224.0f;
            base->unk24 = extent;
        } else {
            anchorScale = extent * node->scale.scalar;
            effectVuLoadAddress10((const EffectVuVector *)node);
            radius = mdlEffectAnchorScreenScale(anchorScale);
            base->unk24 = radius;
            effectVuStore10(&anchor);
            base->unk1C = anchor.lane[0];
            base->unk20 = anchor.lane[1];
        }
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk0C.colour.word = effectVuPackColorViaSlotV0();
        base->unk18.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->intensity.keys, elapsed, duration);
        base->unk14.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->spread.keys, elapsed, duration);
        base->unk10.signedValue = config->tint.opacity.resourceId.signedValue;
        FUN_00349090(base, slots);
        return;
    }
    base->unk0C.colour.word = 0;
}


// FUN_0034A1D0
void FUN_0034a1d0(int object)
{
    MdlEffectChainEntry *entry;
    MdlEffectChainParams *desc;
    int *params;
    u32 handle;
    int count;
    int index;

    entry = ((MdlEffectChainOwner *)object)->entries;
    desc = ((MdlEffectChainOwner *)object)->params;
    params = &desc->count;
    if ((desc->colorWord & 0xff000000) != 0) {
        handle = ((MdlEffectChainOwner *)object)->source->handle;
        count = *params;
        for (index = 0; index < count; index = index + 1) {
            if ((entry->skip == 0) && (entry->body.params.color[3] > 0)) {
                mdlEffectDrawProjectedBillboard(&entry->body, (u32 *)handle);
            }
            entry = entry + 1;
        }
    }
}


// FUN_0034A280
void FUN_0034a280(int params)
{
    MdlEffectChainParams *chain;
    MdlEffectChainLink *links;
    MdlEffectChainLink *link;
    int count;
    int index;

    chain = (MdlEffectChainParams *)params;
    count = chain->count;
    links = (MdlEffectChainLink *)RwMalloc(count * sizeof(MdlEffectChainLink), 0x40000);
    for (index = 0; index < count; index = index + 1) {
        link = &links[index];
        link->y = 0.0f;
        link->offset = 0.0f;
        link->value = chain->value;
        link->scale = chain->scale;
        link->offset = -(chain->spacing * (float)index);
    }
}


// FUN_0034A340


void FUN_0034a340(void *instance)


{

  RwFree(instance);

  return;

}


// FUN_0034A370
void effBlurFilterStepSlotsC(BlurFilterNode *node)
{
    EffectVuVector anchor;
    f32 extent;
    f32 anchorScale;
    f32 radius;
    BlurFilterSlot *slots = (BlurFilterSlot *)node->slots;
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 elapsed;
    s32 duration = config->duration;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (duration >= elapsed) {
        extent = mdlEffectSampleScalarKeys((u8 *)&config->extent.keys, elapsed, duration);
        if (config->screenSpace != 0) {
            base->unk20 = 320.0f;
            base->unk24 = 224.0f;
            base->unk28.signedValue = (s32)extent;
        } else {
            anchorScale = extent * node->scale.scalar;
            effectVuLoadAddress10((const EffectVuVector *)node);
            radius = mdlEffectAnchorScreenScale(anchorScale);
            base->unk28.signedValue = (s32)radius;
            effectVuStore10(&anchor);
            base->unk20 = anchor.lane[0];
            base->unk24 = anchor.lane[1];
        }
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk0C.colour.word = effectVuPackColorViaSlotV0();
        base->unk1C = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->intensity.keys, elapsed, duration);
        base->unk14.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->spread.keys, elapsed, duration);
        base->unk10.signedValue = config->tint.opacity.resourceId.signedValue;
        effBlurFilterAdvanceSlots(base, slots);
        return;
    }
    base->unk0C.colour.word = 0;
}


// FUN_0034A590
void effBlurFilterSubmitActiveSlots(int object)
{
    BlurFilterNode *node = (BlurFilterNode *)object;
    BlurFilterSlot *slot = (BlurFilterSlot *)node->slots;
    BlurFilterConfiguration *configuration = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *state = &configuration->params;
    u32 surface;
    s32 count;
    s32 index;

    if ((state->unk0C.colour.word & 0xff000000) != 0) {
        surface = (u32)((BlurFilterRef *)node->reference)->resource;
        count = state->unk00.signedValue;
        for (index = 0; index < count; slot++, index++) {
            if (slot->unk00.scalar < 0.0f) {
                continue;
            }
            if (slot->unk0C.byte[3] <= 0) {
                continue;
            }
            mdlEffectDrawProjectedBillboard((MdlEffectChainBody *)&slot->pad08, (u32 *)surface);
        }
    }
}


// FUN_0034A650
void effBlurFilterUpdateScreenRectSimple(BlurFilterNode *node)
{
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 duration = config->duration;
    s32 elapsed;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (elapsed == 0) {
        base->unk10.signedValue = 0x43A00000;
        base->unk14.signedValue = 0x43600000;
        base->unk18.signedValue = 0;
        base->unk1C = 0.0f;
        base->unk20 = 640.0f;
        base->unk24 = 448.0f;
        base->unk04.unsignedValue = config->tint.opacity.resourceId.signedValue;
    }
    if (duration >= elapsed) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk00.signedValue = effectVuPackColorViaSlotV0();
        base->unk0C.scalar = 1.0f + mdlEffectSampleScalarKeys((u8 *)&config->intensity.keys, elapsed, duration);
        base->unk08.scalar = mdlEffectSampleScalarKeys((u8 *)&config->spread.keys, elapsed, duration);
        return;
    }
    base->unk00.signedByte[3] = 0;
}


// FUN_0034A800
void FUN_0034a800(int object)
{
    u8 buffer[256];
    MdlEffectDrawDesc *desc;
    RwRGBA *color;

    desc = ((MdlEffectDrawOwner *)object)->desc;
    color = &desc->color;
    if (color->a > 0) {
        mdlEffectBuildOffsetQuad((MdlEffectBillboardParameters *)color, (MdlEffectScreenVertex *)buffer);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gEffectScreenCapture.raster);
        RpSkyRenderStateSet(3, (void*)0x31001);
        FUN_003295c0(0x6fc009fc00a);
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(buffer), 4, gEffectQuadIndices, 6);
        FUN_00329630();
    }
}


// FUN_0034A8C0
u32 FUN_0034a8c0(int object)
{
    int index;
    u32 raw;
    int count;
    int *params;
    MdlEffectChainLink *link;
    MdlEffectChainParams *desc;

    desc = (MdlEffectChainParams *)object;
    params = &desc->count;
    count = *params;
    raw = (u32)RwMalloc(count * sizeof(MdlEffectChainLink), 0x40000);
    for (index = 0; index < count; index = index + 1) {
        link = (MdlEffectChainLink *)raw + index;
        effBlurFilterSpawnSlot((int)params, (float *)link);
        link->y = 4.141593f;
    }
    return raw;
}


// FUN_0034A990


void FUN_0034a990(void *instance)


{

  RwFree(instance);

  return;

}


// FUN_0034A9C0
void FUN_0034a9c0(BlurFilterNode *node)
{
    EffectVuVector anchor;
    f32 extent;
    f32 anchorScale;
    f32 radius;
    BlurFilterSlot *slots = (BlurFilterSlot *)node->slots;
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 elapsed;
    s32 duration = config->duration;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (duration >= elapsed) {
        extent = mdlEffectSampleScalarKeys((u8 *)&config->extent.keys, elapsed, duration);
        if (config->screenSpace != 0) {
            base->unk1C = 320.0f;
            base->unk20 = 224.0f;
            base->unk24 = extent;
        } else {
            anchorScale = extent * node->scale.scalar;
            effectVuLoadAddress10((const EffectVuVector *)node);
            radius = mdlEffectAnchorScreenScale(anchorScale);
            base->unk24 = radius;
            effectVuStore10(&anchor);
            base->unk1C = anchor.lane[0];
            base->unk20 = anchor.lane[1];
        }
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk0C.colour.word = effectVuPackColorViaSlotV0();
        base->unk18.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->intensity.keys, elapsed, duration);
        base->unk14.scalar = 0.01f * mdlEffectSampleScalarKeys((u8 *)&config->spread.keys, elapsed, duration);
        base->unk10.signedValue = config->tint.opacity.resourceId.signedValue;
        FUN_00349450(base, slots);
        return;
    }
    base->unk0C.colour.word = 0;
}


// FUN_0034ABC0
void FUN_0034abc0(int object)
{
    MdlEffectChainEntry *entry;
    MdlEffectChainParams *desc;
    int *params;
    u32 handle;
    int count;
    int index;

    entry = ((MdlEffectChainOwner *)object)->entries;
    desc = ((MdlEffectChainOwner *)object)->params;
    params = &desc->count;
    if ((desc->colorWord & 0xff000000) != 0) {
        handle = ((MdlEffectChainOwner *)object)->source->handle;
        count = *params;
        for (index = 0; index < count; index = index + 1) {
            if ((entry->skip == 0) && (entry->body.params.color[3] > 0)) {
                mdlEffectDrawProjectedBillboard(&entry->body, (u32 *)handle);
            }
            entry = entry + 1;
        }
    }
}


// FUN_0034AC70
void effBlurFilterUpdateScreenRectFlagged(BlurFilterNode *node)
{
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 duration = config->duration;
    s32 elapsed;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (elapsed == 0) {
        base->unk08.signedValue = 0;
        base->unk0C.colour.word = 0;
        base->unk10.signedValue = 0x44200000;
        base->unk14.signedValue = 0x43E00000;
        base->unk04.unsignedValue = config->tint.opacity.resourceId.signedValue;
    }
    if (duration >= elapsed) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk00.signedValue = effectVuPackColorViaSlotV1();
        return;
    }
    base->unk00.signedByte[3] = 0;
}


// Fixed unsigned byte compare (u8>0 not char!=0), DAT_00960090/DAT_009600a4
// _abs vtable caching, and address-before-flag-check ordering (98% match).
// Residual: retail materializes 0x69cb80 via lui+addiu(-0x3480), MWCC here
// chooses lui+ori(0xcb80) for the identical value -- literal-encoding floor.
// FUN_0034ADA0
void FUN_0034ada0(int object)
{
    u8 buffer[256];
    MdlEffectDrawDesc *desc;
    RwRGBA *color;

    desc = ((MdlEffectDrawOwner *)object)->desc;
    color = &desc->color;
    if (color->a > 0) {
        mdlEffectBuildDirectRectQuad((u8 *)color, (float *)(buffer));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
        RpSkyRenderStateSet(3, (void*)0x31001);
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(buffer), 4, gEffectQuadIndices, 6);
    }
}


// FUN_0034AE30
void effBlurFilterUpdateRectFromScaleAux(BlurFilterNode *node)
{
    EffectVuVector anchor;
    f32 extent;
    f32 anchorScale;
    f32 radius;
    u32 effectColor;
    u32 sampleColor;
    u32 sampledColor;
    BlurFilterConfiguration *config = (BlurFilterConfiguration *)node->configuration.bytes;
    BlurFilterParameters *base = &config->params;
    s32 elapsed;
    s32 duration = config->duration;

    if (duration == 0) {
        elapsed = 0;
    } else {
        elapsed = node->elapsed;
    }
    if (duration >= elapsed) {
        extent = mdlEffectSampleScalarKeys((u8 *)&config->extent.keys, elapsed, duration);
        if (config->screenSpace != 0) {
            base->unk04.scalar = 320.0f;
            base->unk08.scalar = 224.0f;
            base->unk14.scalar = 320.0f - extent;
            base->unk18.scalar = 224.0f - extent;
            base->unk1C = 320.0f + extent;
            base->unk20 = 224.0f + extent;
        } else {
            anchorScale = extent * node->scale.scalar;
            effectVuLoadAddress10((const EffectVuVector *)node);
            radius = mdlEffectAnchorScreenScale(anchorScale);
            effectVuStore10(&anchor);
            base->unk04.scalar = anchor.lane[0];
            base->unk08.scalar = anchor.lane[1];
            base->unk14.scalar = anchor.lane[0] - radius;
            base->unk18.scalar = anchor.lane[1] - radius;
            base->unk1C = anchor.lane[0] + radius;
            base->unk20 = anchor.lane[1] + radius;
        }
        sampledColor = mdlEffectSamplePackedColor((u8 *)&config->tint.color, (u8 *)&config->tint.opacity, elapsed, duration);
        effectColor = node->color;
        EFFECT_VU_UNPACK_SCALED_V0(effectColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        base->unk0C.colour.word = effectVuPackColorViaSlotV1();
        base->unk10.signedValue = config->tint.opacity.resourceId.signedValue;
        return;
    }
    base->unk0C.colour.rgba.a = 0;
}


// Reconstructed from the matched draw sibling: unsigned control byte, typed
// state subobject, cached render callbacks, and correctly ordered buffers.
// Residual is two independent call-argument setup-order pairs.
// FUN_0034B010
void FUN_0034b010(int object)
{
    MdlEffectDrawDescCC *desc;
    u32 *handle;
    MdlEffectDrawStateB *state;
    float quadBuffer[4][16];
    u8 projectedBuffer[256];
    u32 savedState;

    desc = ((MdlEffectDrawOwnerCC *)object)->desc;
    state = &desc->state;
    if (state->color.a > 0) {
        handle = ((MdlEffectDrawOwnerCC *)object)->source->handle;
        FUN_004d81b0(2, &savedState);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (*handle));
        mdlFileEmitMaskedFrame1Packet();
        RpSkyRenderStateSet(2, (void*)0x44);
        RpSkyRenderStateSet(3, (void*)0x31001);
        mdlEffectBuildDirectRectQuad((u8 *)&state->color, quadBuffer[0]);
        quadBuffer[0][4] = 0.0f;
        quadBuffer[0][5] = 0.0f;
        quadBuffer[1][4] = 0.0f;
        quadBuffer[1][5] = 1.0f;
        quadBuffer[2][4] = 1.0f;
        quadBuffer[2][5] = 1.0f;
        quadBuffer[3][4] = 1.0f;
        quadBuffer[3][5] = 0.0f;
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(quadBuffer), 4, gEffectQuadIndices, 6);
        mdlFileRestoreFrame1Packet();
        RpSkyRenderStateSet(2, (void*)(savedState | 0x10));
        mdlEffectBuildDirectRectQuad((u8 *)&state->color, (float *)projectedBuffer);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (0));
        RpSkyRenderStateSet(3, (void*)0x31001);
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, (RwIm2DVertex *)(projectedBuffer), 4, gEffectQuadIndices, 6);
        RpSkyRenderStateSet(2, (void*)savedState);
    }
}


// FUN_0034B1A0
u32 FUN_0034b1a0(u32 object)
{
    MdlEffectSpawnSource *source;
    MdlEffectKindBlock *block;
    u16 kind;
    u32 payload;
    u8 *storage;
    u8 *destination;
    size_t headerSize;
    int size;
    u32 created;
    int shared;
    int total;

    source = (MdlEffectSpawnSource *)object;
    payload = mdlEffectResolveRelPtrA((int)(object));
    kind = source->kind;
    headerSize = sizeof(MdlEffectKindBlock);
    size = gEffBlurFilterKindsA[kind].allocationSize;
    total = size + headerSize;
    storage = RwMalloc(total, 0x40000);
    memset(storage, 0, total);
    block = (MdlEffectKindBlock *)storage;
    block->kind = (u32)kind;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    block->shared = 0;
    block->unk2C = 0;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    /* One allocation holds the typed header followed by the variable-sized payload. */
    destination = storage + headerSize;
    block->payload = destination;
    memcpy(destination, (void *)payload, size);
    if (gEffBlurFilterKindsA[kind].create != (code)0x0) {
        created = gEffBlurFilterKindsA[kind].create(block->payload);
        block->handle = created;
    }
    shared = mdlEffectResolveRelPtrB((int)(object));
    if ((shared != 0) && (gEffBlurFilterKindsA[block->kind].sharesHandle != '\0')) {
        created = FUN_0034bbc0(shared, source->argument);
        block->shared = created;
    }
    return (u32)storage;
}


// FUN_0034B320
void FUN_0034b320(void *object) {
    if (((BlurFilterNode *)object)->slots != 0) {
        gEffBlurFilterKindsA[((BlurFilterNode *)object)->kind.signedValue].destroy(((BlurFilterNode *)object)->slots);
    }
    if (((BlurFilterNode *)object)->reference != 0) {
        FUN_0034bc80((u32)(((BlurFilterNode *)object)->reference));
    }
    RwFree(object);
}


// FUN_0034B3A0
u32 FUN_0034b3a0(int object)
{
    MdlEffectKindSource *source;
    MdlEffectKindBlock *block;
    u32 payload;
    u8 *storage;
    u8 *destination;
    size_t headerSize;
    u16 kind;
    int size;
    int total;

    source = (MdlEffectKindSource *)object;
    payload = source->payload;
    kind = source->kind;
    headerSize = sizeof(MdlEffectKindBlock);
    size = gEffBlurFilterKindsA[kind].allocationSize;
    total = size + headerSize;
    storage = RwMalloc(total, 0x40000);
    memset(storage, 0, total);
    block = (MdlEffectKindBlock *)storage;
    block->kind = (u32)kind;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    block->shared = 0;
    block->unk2C = 0;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    /* One allocation holds the typed header followed by the variable-sized payload. */
    destination = storage + headerSize;
    block->payload = destination;
    memcpy(destination, (void *)payload, size);
    if (gEffBlurFilterKindsA[kind].create != (code)0x0) {
        payload = gEffBlurFilterKindsA[kind].create(block->payload);
        block->handle = payload;
    }
    if ((source->shared != 0) && (gEffBlurFilterKindsA[block->kind].sharesHandle != '\0')) {
        payload = FUN_0034bcf0(source->shared);
        block->shared = payload;
    }
    return (u32)storage;
}


// FUN_0034B510
void effBlurFilterCopiedResetCounter(void *object) {
    ((BlurFilterNode *)object)->elapsed = 0;
}

// FUN_0034B520
void FUN_0034b520(void *object) {
    gEffBlurFilterKindsA[((BlurFilterNode *)object)->kind.signedValue].advance(object);
    ((BlurFilterNode *)object)->elapsed += 1;
}


// FUN_0034B580
void effBlurFilterCopiedDispatch(void *object) {
    gEffBlurFilterKindsA[((BlurFilterNode *)object)->kind.signedValue].update(object);
}


// FUN_0034B5C0
void FUN_0034b5c0(int instance)
{
    MdlPoolSprite *node;

    node = (MdlPoolSprite *)instance;
    if (0 < node->count) {
        FUN_00321180(instance, node->source->column);
    }
}


// FUN_0034B600
void FUN_0034b600(int object)
{
    MdlPoolSprite *node;

    node = (MdlPoolSprite *)object;
    gEffBlurFilterKindsA[node->kind].advance();
    node->count = node->count + 1;
    if (0 < node->count) {
        FUN_00321180(object, node->source->column);
    }
}


// FUN_0034B680
u_long128 FUN_0034b680(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}


// FUN_0034B690
void effBlurFilterCopiedSetCount(void *object, s32 value) {
    ((BlurFilterNode *)object)->color = value;
}


// FUN_0034B6A0
void effBlurFilterCopiedSetScale(void *object, f32 value) {
    ((BlurFilterNode *)object)->scale.scalar = value;
}


// FUN_0034B6B0
u32 FUN_0034b6b0(u32 object)
{
    MdlEffectSpawnSource *source;
    MdlEffectKindBlock *block;
    u16 kind;
    u32 payload;
    u8 *storage;
    u8 *destination;
    size_t headerSize;
    int size;
    u32 created;
    int shared;
    int total;

    source = (MdlEffectSpawnSource *)object;
    payload = mdlEffectResolveRelPtrA((int)(object));
    kind = source->kind;
    headerSize = sizeof(MdlEffectKindBlock);
    size = gEffBlurFilterKindsB[kind].allocationSize;
    total = size + headerSize;
    storage = RwMalloc(total, 0x40000);
    memset(storage, 0, total);
    block = (MdlEffectKindBlock *)storage;
    block->kind = (u32)kind;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    block->shared = 0;
    block->unk2C = 0;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    /* One allocation holds the typed header followed by the variable-sized payload. */
    destination = storage + headerSize;
    block->payload = destination;
    memcpy(destination, (void *)payload, size);
    if (gEffBlurFilterKindsB[kind].create != (code)0x0) {
        created = gEffBlurFilterKindsB[kind].create(payload);
        block->handle = created;
    }
    shared = mdlEffectResolveRelPtrB((int)(object));
    if ((shared != 0) && (gEffBlurFilterKindsB[block->kind].sharesHandle != '\0')) {
        created = FUN_0034bbc0(shared, source->argument);
        block->shared = created;
    }
    return (u32)storage;
}

// FUN_0034B830
void FUN_0034b830(void *object) {
    if (((BlurFilterNode *)object)->slots != 0) {
        gEffBlurFilterKindsB[((BlurFilterNode *)object)->kind.signedValue].destroy(((BlurFilterNode *)object)->slots);
    }
    if (((BlurFilterNode *)object)->reference != 0) {
        FUN_0034bc80((u32)(((BlurFilterNode *)object)->reference));
    }
    RwFree(object);
}


// FUN_0034B8B0
u32 FUN_0034b8b0(int object)
{
    MdlEffectKindSource *source;
    MdlEffectKindBlock *block;
    u32 payload;
    u8 *storage;
    u8 *destination;
    size_t headerSize;
    u16 kind;
    int size;
    int total;

    source = (MdlEffectKindSource *)object;
    payload = source->payload;
    kind = source->kind;
    headerSize = sizeof(MdlEffectKindBlock);
    size = gEffBlurFilterKindsB[kind].allocationSize;
    total = size + headerSize;
    storage = RwMalloc(total, 0x40000);
    memset(storage, 0, total);
    block = (MdlEffectKindBlock *)storage;
    block->kind = (u32)kind;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    block->shared = 0;
    block->unk2C = 0;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    /* One allocation holds the typed header followed by the variable-sized payload. */
    destination = storage + headerSize;
    block->payload = destination;
    memcpy(destination, (void *)payload, size);
    if (gEffBlurFilterKindsB[kind].create != (code)0x0) {
        payload = gEffBlurFilterKindsB[kind].create(payload);
        block->handle = payload;
    }
    if ((source->shared != 0) && (gEffBlurFilterKindsB[block->kind].sharesHandle != '\0')) {
        payload = FUN_0034bcf0(source->shared);
        block->shared = payload;
    }
    return (u32)storage;
}


// FUN_0034BA20
void FUN_0034ba20(void *object) {
    ((BlurFilterNode *)object)->elapsed = 0;
}


// FUN_0034BA30
void FUN_0034ba30(void *object) {
    gEffBlurFilterKindsB[((BlurFilterNode *)object)->kind.signedValue].advance(object);
    ((BlurFilterNode *)object)->elapsed += 1;
}


// FUN_0034BA90
void FUN_0034ba90(void *object) {
    gEffBlurFilterKindsB[((BlurFilterNode *)object)->kind.signedValue].update(object);
}


// FUN_0034BAD0
void FUN_0034bad0(int instance)
{
    MdlPoolSprite *node;

    node = (MdlPoolSprite *)instance;
    if (0 < node->count) {
        FUN_003211d0(instance, node->source->column);
    }
}


// FUN_0034BB10
void FUN_0034bb10(int object)
{
    MdlPoolSprite *node;

    node = (MdlPoolSprite *)object;
    gEffBlurFilterKindsB[node->kind].advance();
    node->count = node->count + 1;
    if (0 < node->count) {
        FUN_003211d0(object, node->source->column);
    }
}


// FUN_0034BB90
u_long128 FUN_0034bb90(u_long128 *dst, const u_long128 *src)
{
    return *dst = *src;
}


// FUN_0034BBA0
void FUN_0034bba0(void *object, s32 value) {
    ((BlurFilterNode *)object)->color = value;
}


// FUN_0034BBB0
void FUN_0034bbb0(void *object, f32 value) {
    ((BlurFilterNode *)object)->scale.scalar = value;
}


// FUN_0034BBC0
u32 FUN_0034bbc0(int object, u16 kind)
{
    RwTexture *texture;
    u32 raw;
    MdlEffectTextureRef *ref;

    raw = (u32)RwMalloc(sizeof(MdlEffectTextureRef), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectTextureRef));
    kind = kind & 0xffff;
    ref = (MdlEffectTextureRef *)raw;
    ref->kind = kind;
    ref->references = 1;
    switch (kind) {
    case 1:
        texture = FUN_003210c0((const TmxHeader *)object);
        ref->texture = texture;
        break;
    case 4:
        texture = FUN_003210a0(*(const u16 *)object);
        ref->texture = texture;
        break;
    }
    return raw;
}


// FUN_0034BC80
void FUN_0034bc80(u32 handle)
{
    MdlEffectTextureRef *ref;

    ref = (MdlEffectTextureRef *)handle;
    ref->references = ref->references - 1;
    if (ref->references == 0) {
        if (ref->kind != 4) {
            RwTextureDestroy(ref->texture);
        }
        RwFree((void *)(handle));
    }
}

// FUN_0034BCF0
u32 FUN_0034bcf0(u32 handle)
{
    ((MdlEffectHandle *)handle)->references = ((MdlEffectHandle *)handle)->references + 1;
    return handle;
}


// FUN_0034BD10
void mdlEffectCacheDisplayRaster(void)
{
    u8 *raster;

    raster = FUN_004e3630();
    gEffectScreenCapture.raster = raster;
    gEffectScreenCapture.width = (f32)((MdlEffectRaster *)raster)->width;
    gEffectScreenCapture.height = (f32)((MdlEffectRaster *)raster)->height;
}


// FUN_0034BD60
void FUN_0034bd60(u32 model)
{
    long found;

    FUN_00318b10();
    found = FUN_003185b0(model, 0);
    if (found != 0) {
        FUN_003182d0(model, 0, 0, 0, 0);
        FUN_003189f0(model, 0, 1.0f);
    }
    ((Model *)model)->flags = ((Model *)model)->flags & 0xfffd;
}


// b210 floor: the only residual is pre-JAL argument setup order at +0x140..+0x148:
// ours mov.s $f12,$f20; move $a0,$s0; move $a1,$zero, retail emits the two moves first.
// FUN_0034BDF0
u32 FUN_0034bdf0(u32 memory, u32 size)
{
    u32 model;

    while (FUN_00316910(6, sGpffffb880, 0) != 0) {
        sGpffffb880 = sGpffffb880 + 1;
    }
    model = FUN_00316bd0(6, sGpffffb880, memory, size, 1);
    FUN_00318b10(model);
    if (FUN_003185b0(model, 0) != 0) {
        FUN_003182d0(model, 0, 0, 0, 0);
        FUN_003189f0(model, 0, 1.0f);
    }
    ((Model *)model)->flags = ((Model *)model)->flags & 0xfffd;
    sGpffffb880 = sGpffffb880 + 1;
    return model;
}


// FUN_0034BEF0


void FUN_0034bef0()


{

  FUN_003174e0();

  return;

}


// Fixed genuine misdecompilation: retail calls FUN_0034c250(dst,src) to
// transfer/re-acquire a resource handle for the cloned object, not a raw
// memcpy of 16 bytes (confirmed via direct retail disasm at 0x34c250,
// which matches FUN_0034c250's exact body). This flips FUN_0034c250 to
// Retail explicitly re-zeros the first two quadword slots via VU0 macro-mode
// sqc2 $vf0 after the memset. Genuine hardware asm restores those stores:
// 152/160 nd47 -> 160/160 nd2.
// Confirmed b210 call-argument setup-order floor (W211): +96/+100 merely
// swap the independent addiu a1,s1,0x2c and addiu a0,s0,0x2c.
// FUN_0034BF10
u32 FUN_0034bf10(int object)
{
    u32 model;
    long found;
    Model *source;

    source = (Model *)object;
    model = FUN_00316e00(source->type, source->id, 1);
    FUN_00318b10(model);
    found = FUN_003185b0(model, 0);
    if (found != 0) {
        FUN_003182d0(model, 0, 0, 0, 0);
        FUN_003189f0(model, 0, 1.0f);
    }
    ((Model *)model)->flags = ((Model *)model)->flags & 0xfffd;
    return model;
}


// FUN_0034BFC0
u32 FUN_0034bfc0(u32 object)
{
    int shared;
    u32 memory;
    u32 raw;
    u32 model;
    Model *created;
    MdlEffectInstance *instance;
    f32 one;

    raw = (u32)RwMalloc(sizeof(MdlEffectInstance), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectInstance));
    instance = (MdlEffectInstance *)raw;
    instance->elapsed = 0;
    instance->tint = 0xffffffff;
    one = 1.0f;
    instance->scale = one;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(instance) : "memory");
    __asm__ volatile ("sqc2 vf0, 16(%0)" : : "r"(instance) : "memory");
    if (object != 0) {
        memcpy(&instance->params, (void *)mdlEffectResolveRelPtrA((int)object), sizeof(instance->params));
        shared = mdlEffectResolveRelPtrB((int)(object));
        if (shared != 0) {
            memory = ((MdlEffectSpawnSource *)object)->extra;
            while (FUN_00316910(6, sGpffffb880, 0) != 0) {
                sGpffffb880 = sGpffffb880 + 1;
            }
            model = FUN_00316bd0(6, sGpffffb880, shared, memory, 1);
            FUN_00318b10(model);
            if (FUN_003185b0(model, 0) != 0) {
                FUN_003182d0(model, 0, 0, 0, 0);
                FUN_003189f0(model, 0, one);
            }
            created = (Model *)model;
            created->flags = created->flags & 0xfffd;
            sGpffffb880 = sGpffffb880 + 1;
            instance->model = created;
        }
    }
    return raw;
}


// FUN_0034C160
void EffModelFree(u32 effect)
{
    if (((MdlEffectInstance *)effect)->model != NULL) {
        FUN_003174e0((u32)((MdlEffectInstance *)effect)->model);
    }
    RwFree((void *)effect);
}

// FUN_0034C1B0
u32 FUN_0034c1b0(int object)
{
    MdlEffectInstance *instance;
    u32 raw;

    raw = (u32)RwMalloc(sizeof(MdlEffectInstance), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectInstance));
    instance = (MdlEffectInstance *)raw;
    instance->elapsed = 0;
    instance->tint = 0xffffffff;
    instance->scale = 1.0f;
    __asm__ volatile (
        "sqc2 $vf0, 0(%0)\n"
        "sqc2 $vf0, 16(%0)"
        : : "r"(instance) : "memory");
    memcpy(&instance->params, &((MdlEffectInstance *)object)->params, sizeof(instance->params));
    FUN_0034c250((int)raw, object);
    return raw;
}

// FUN_0034C250
void FUN_0034c250(int object, int source)
{
    MdlEffectInstance *instance;
    MdlEffectInstance *original;
    u32 created;
    long found;
    Model *model;

    instance = (MdlEffectInstance *)object;
    original = (MdlEffectInstance *)source;
    if (instance->model != NULL) {
        FUN_003174e0((u32)instance->model);
    }
    created = FUN_00316e00(original->model->type, original->model->id, 0);
    FUN_00318b10(created);
    found = FUN_003185b0(created, 0);
    if (found != 0) {
        FUN_003182d0(created, 0, 0, 0, 0);
        FUN_003189f0(created, 0, 1.0f);
    }
    model = (Model *)created;
    model->flags = model->flags & 0xfffd;
    instance->model = model;
}


// FUN_0034C320
void EffModelResetLayerTime(u8 *effect) {
    mdlAnim00318770((Model*)(((MdlEffectInstance *)effect)->model), (u16)0, 0.0f);
}


// FUN_0034C350
void EffModelRollCycle(u32 *effect)
{
    MdlEffectInstance *ageFields3;
    MdlEffectInstance *ageFields4;

  if ((((MdlEffectInstance *)effect)->params.duration >= ((MdlEffectInstance *)effect)->elapsed) || (((MdlEffectInstance *)effect)->params.duration == 0)) {
    ((MdlEffectInstance *)effect)->layerWeight = 1.0f;
    (ageFields3 = (MdlEffectInstance *)(effect))->elapsed = (ageFields4 = (MdlEffectInstance *)(effect))->elapsed + 1;
  }
}

// FUN_0034C390
void FUN_0034c390(MdlEffectInstance *effect)
{
    RwRGBA color;
    u32 parentColor;
    u32 sampleColor;
    u32 sampledColor;
    f32 size;
    f32 scale;
    f32 vec[3];
    RwMatrix matrix;
    u32 elapsed = effect->elapsed;
    u32 duration = effect->params.duration;

    if (duration >= elapsed || duration == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&effect->params.tint.color, (u8 *)&effect->params.tint.opacity, elapsed, duration);
        parentColor = effect->tint;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, fGpffff8218);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, fGpffff8218);
        effectVuMultiply10By11();
        *(u32 *)&color = effectVuPackColorViaSlotV0();
        mdlSetColor(effect->model, &color);
        size = mdlEffectSampleScalarKeys((u8 *)&effect->params.size.keys, elapsed, duration) / 10.0f;
        mdlEffectBuildBasisRows(&matrix, effect->rotation);
        mdl00318a70(effect->model, &matrix, 0);
        scale = effect->scale * size;
        vec[2] = scale;
        vec[1] = scale;
        vec[0] = scale;
        mdlScale(effect->model, (const RwV3d *)vec, rwCOMBINEPOSTCONCAT);
        vec[0] = effect->positionX;
        vec[1] = effect->positionY;
        vec[2] = effect->positionZ;
        mdlTranslate(effect->model, (const RwV3d *)vec, rwCOMBINEPOSTCONCAT);
        if (effect->params.drawFlags != 0) {
            effect->model->flags |= 0x18;
        } else {
            effect->model->flags &= ~0x18;
        }
        mdlAnimSetSpeed(effect->model, 0, effect->layerWeight);
        FUN_00317a20(effect->model);
        effect->layerWeight = 0.0f;
    }
}

// FUN_0034C5A0
void FUN_0034c5a0(int instance)
{
    FUN_003212e0(instance, ((MdlEffectInstance *)instance)->params.tint.opacity.resourceId.half[0]);
}

// FUN_0034C5D0
void FUN_0034c5d0(int instance)
{
    MdlEffectInstance *sprite;

    sprite = (MdlEffectInstance *)instance;
    if ((sprite->elapsed <= sprite->params.duration) || (sprite->params.duration == 0)) {
        sprite->layerWeight = 1.0f;
        sprite->elapsed = sprite->elapsed + 1;
    }
    FUN_003212e0(instance, sprite->params.tint.opacity.resourceId.half[0]);
}

// FUN_0034C630
u_long128 FUN_0034c630(u_long128 *dst, const u_long128 *src)
{
    return *dst = *src;
}


// FUN_0034C640
u_long128 FUN_0034c640(u_long128 *dst, const u_long128 *src)
{
    return dst[1] = *src;
}


// FUN_0034C650
void EffModelSetLookupIndex(int effect, int packedColor)
{
  ((MdlEffectInstance *)effect)->tint = packedColor;
}


// FUN_0034C660
void FUN_0034c660(u8 *instance, f32 scale) {
    ((EffThunderInstance *)instance)->scale = scale;
}


// FUN_0034C670
EffHlpWork *EffHelperCreate(const MdlEffectSource *source)
{
    EffHlpWork *work;
    s32 headerSize;
    const u8 *payload;
    const u8 *effect;
    u32 index;
    u32 *list;
    u32 count;

    work = RwMalloc(sizeof(*work), 0x40000);
    memset(work, 0, sizeof(*work));
    work->lastTex = -1;
    work->alpha = 1.0f;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(work) : "memory");
    __asm__ volatile ("sqc2 vf0, 16(%0)" : : "r"(work) : "memory");
    if (source == NULL) {
        return work;
    }
    payload = (const u8 *)mdlEffectResolveRelPtrA((s32)source);
    /* Format zero begins with helper data ahead of the embedded model. */
    switch (source->helperFormat) {
    case 0:
        headerSize = 0x70;
        memcpy(&work->data, payload, sizeof(work->data));
        break;
    default:
        headerSize = 0;
        break;
    }
    work->model = (Model*)FUN_0034bdf0((u32)(payload + headerSize), source->count - headerSize);
    if (mdlAnim003185b0(work->model, 0)) {
        if (work->data.mode != 0) {
            mdlAnimSet(work->model, 0, 0, 0, 0);
        } else {
            mdlAnimSet(work->model, 0, 0, 0, 1);
        }
    }
    count = func_00318fc0(work->model);
    work->count = count;
    if (count == 0) {
        return work;
    }
    effect = (const u8 *)mdlEffectResolveRelPtrB((s32)source);
    if (effect != NULL) {
        list = RwMalloc(work->count * sizeof(*work->list), 0x40000);
        work->listAlloc = list;
        work->list = list;
        work->list[0] = (u32)FUN_00324bd0((void *)effect);
        for (index = 1; index < work->count; index++) {
            work->list[index] = (u32)FUN_00325920((const MdlEffectRoot *)work->list[0]);
        }
    }
    return work;
}


// FUN_0034C890
void EffHelperFree(EffHlpWork *work)
{
    u32 entryIndex;

    if (work->model != NULL) {
        FUN_0034bef0((u8 *)work->model);
    }
    if (work->listAlloc != NULL) {
        for (entryIndex = 0; entryIndex < work->count; entryIndex++) {
            FUN_003257e0((void *)work->list[entryIndex]);
        }
        RwFree(work->listAlloc);
    }
    RwFree(work);
}


// FUN_0034C940
void *EffHelperClone(void *source)
{
    EffHlpWork *work;

    work = EffHelperCreate(NULL);
    memcpy(&work->data, &((EffHlpWork *)source)->data, 0x68);
    FUN_0034c9b0((int)work, (int)((EffHlpWork *)source));
    return work;
}


// FUN_0034C9B0
void FUN_0034c9b0(int object, int source)
{
    MdlEffectModelInstance *dst;
    MdlEffectModelInstance *src;
    u32 frameCount;
    u32 handle;
    long found;
    u32 index;

    dst = (MdlEffectModelInstance *)object;
    src = (MdlEffectModelInstance *)source;
    if (dst->model != 0) {
        FUN_0034bef0((u32)dst->model);
    }
    handle = FUN_00316e00(src->model->type, src->model->id, 0);
    dst->model = (Model *)handle;
    FUN_0034bd60(handle);
    found = FUN_003185b0((u32)dst->model, 0);
    if (found != 0) {
        if (dst->drawMode != 0) {
            FUN_003182d0((u32)dst->model, 0, 0, 0, 0);
        } else {
            FUN_003182d0((u32)dst->model, 0, 0, 0, 1);
        }
    }
    frameCount = FUN_00318fc0((u32)dst->model);
    dst->frameCount = frameCount;
    if (src->entryBuffer != 0) {
        if (dst->entryBuffer != 0) {
            for (index = 0; index < dst->frameCount; index = index + 1) {
                FUN_003257e0((void *)dst->entries[index]);
            }
            RwFree((void *)(dst->entryBuffer));
        }
        frameCount = (u32)RwMalloc(dst->frameCount << 2, 0x40000);
        dst->entryBuffer = frameCount;
        dst->entries = (u32 *)frameCount;
        for (index = 0; index < dst->frameCount; index = index + 1) {
            frameCount = (u32)FUN_00325920((const MdlEffectRoot *)(*src->entries));
            dst->entries[index] = frameCount;
        }
    }
}


// FUN_0034CB60
void EffModelDrawableReset(u8 *instance)
{
    u8 **child;
    u32 childCount;
    u32 childIndex;

    if (((MdlEffectSpriteInstance *)instance)->drawable != 0) {
        childCount = ((MdlEffectSpriteInstance *)instance)->childCount;
        child = ((MdlEffectSpriteInstance *)instance)->children;
        childIndex = 0;
        while (childIndex < childCount) {
            FUN_00325b80(*child);
            child++;
            childIndex += 1;
        }
    }
    mdlAnim00318770(((MdlEffectSpriteInstance *)instance)->model, (u16)0, 0.0f);
    ((MdlEffectSpriteInstance *)instance)->age = 0;
}

/* Animate the source model and propagate its indexed transforms, sampled scale and color to child
 * trees. */
/* Residual: same as ThunderOrbitBoltWriteRows; retail copies the sampled colour into $v1 after the
 * call (daddu) and stores it later, which the donor gets only from a pinned $2 in the asm. */
// FUN_0034CC00
void mdlEffectCommitTreeFrame(MdlEffectSpriteInstance *instance)
{
    s32 baseColor;
    s32 sampleColor;
    s32 sampledColor;
    f32 vec[3];
    f32 position[4];
    EffectVuVector rotation;
    RwMatrix matrix;
    EffectVuVector values[4];
    u32 childCount;
    u8 **child;
    s32 age;
    s32 duration;
    u32 index;
    f32 size;
    f32 scale;
    f32 childScale;
    f32 zero;
    s32 color;

    age = instance->age;
    duration = instance->duration;
    childCount = instance->childCount;
    child = instance->children;
    if (age < duration || duration == 0) {
        mdlEffectBuildBasisRows(&matrix, instance->rotation);
        mdl00318a70(instance->model, &matrix, 0);
        scale = instance->scale;
        vec[2] = scale;
        vec[1] = scale;
        vec[0] = scale;
        mdlScale(instance->model, (const RwV3d *)vec, rwCOMBINEPOSTCONCAT);
        vec[0] = instance->position[0];
        vec[1] = instance->position[1];
        vec[2] = instance->position[2];
        mdlTranslate(instance->model, (const RwV3d *)vec, rwCOMBINEPOSTCONCAT);
        mdlAnimSetSpeed(instance->model, 0, instance->animationSpeed);
        mdl00317730(instance->model);
        if (instance->drawable != 0) {
            sampledColor = mdlEffectSamplePackedColor((u8 *)&instance->tint.color, (u8 *)&instance->tint.opacity, age, duration);
            baseColor = instance->packedColor;
            EFFECT_VU_UNPACK_SCALED_V0(baseColor, 0.003921569f);
            effectVuCopy10To11();
            sampleColor = sampledColor;
            EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
            effectVuMultiply10By11();
            color = effectVuPackColorViaSlotV0();
            size = mdlEffectSampleScalarKeys((u8 *)&instance->size, age, duration) / 10.0f;
            childScale = size * instance->scale;
            index = 0;
            zero = 0.0f;
            while (index < childCount) {
                if (func_00318d10(instance->model, index, &matrix) != 0) {
                    position[0] = matrix.pos.x;
                    position[1] = matrix.pos.y;
                    position[2] = matrix.pos.z;
                    position[3] = zero;
                    FUN_00325c10(*child, position);
                    values[0].lane[0] = matrix.right.x;
                    values[0].lane[1] = matrix.right.y;
                    values[0].lane[2] = matrix.right.z;
                    values[0].lane[3] = zero;
                    values[1].lane[0] = matrix.up.x;
                    values[1].lane[1] = matrix.up.y;
                    values[1].lane[2] = matrix.up.z;
                    values[1].lane[3] = zero;
                    values[2].lane[0] = matrix.at.x;
                    values[2].lane[1] = matrix.at.y;
                    values[2].lane[2] = matrix.at.z;
                    values[2].lane[3] = zero;
                    values[3].lane[0] = matrix.pos.x;
                    values[3].lane[1] = matrix.pos.y;
                    values[3].lane[2] = matrix.pos.z;
                    values[3].lane[3] = zero;
                    effMiscMatrixToQuatVU(values);
                    effectVuStore10(&rotation);
                    FUN_00325d60((MdlEffectNode *)*child, &rotation);
                    func_00325e40(*child, childScale);
                    FUN_00326030((MdlEffectRoot *)*child, color);
                    FUN_003252a0(*child);
                }
                index++;
                child++;
            }
        }
    }
    instance->age++;
}

// FUN_0034CF30
void FUN_0034cf30(int instance)
{
    MdlEffectSpriteInstance *effect = (MdlEffectSpriteInstance *)instance;
    struct {
        RwMatrix matrix;
        u8 pad40[0x0c];
        RwRGBA color;
    } frame;
    u8 **child;
    long duration;
    u32 childCount;
    u32 matrixIndex;
    u32 childIndex;

    if (effect->drawable == 0) {
        frame.color.r = 0xFF;
        frame.color.g = 0xFF;
        frame.color.b = 0;
        frame.color.a = 0xFF;
        for (matrixIndex = 0; matrixIndex < effect->childCount; matrixIndex++) {
            if (func_00318d10(effect->model, matrixIndex, &frame.matrix) != 0) {
                FUN_00358a30(4.0f, &frame.matrix.pos, &frame.color, 1);
                FUN_00359380(30.0f, &frame, 1);
            }
        }
    } else {
        duration = effect->duration;
        childCount = effect->childCount;
        child = effect->children;
        if (effect->age < duration || duration == 0) {
            for (childIndex = 0; childIndex < childCount; childIndex++) {
                FUN_00325500((MdlEffectRoot *)*child);
                child++;
            }
        }
    }
}

// FUN_0034D050
void mdlEffectAdvanceAndDrawChildren(MdlEffectSpriteInstance *instance)
{
    mdlEffectCommitTreeFrame(instance);
    mdlEffectFlushTreeFrame((u8 *)instance);
}

// FUN_0034D090
u_long128 FUN_0034d090(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

// FUN_0034D0A0
u_long128 FUN_0034d0a0(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}

// FUN_0034D0B0
void FUN_0034d0b0(u8 *instance, s32 packedColor) {
    ((EffThunderInstance *)instance)->packedColor = packedColor;
}


// FUN_0034D0C0
void FUN_0034d0c0(u8 *instance, f32 scale) {
    ((EffThunderInstance *)instance)->scale = scale;
}


u32 *mdlEffectSetAllColors(u32 *instance, u8 *value);
// FUN_0034D0D0
u32 *mdlEffectSetAllColors(u32 *instance, u8 *value)
{
  RpGeometry *geometry;
  int materialCount;
  int materialIndex;
  RpMaterial *material;

  u8 red;
  u8 green;
  u8 blue;
  u8 alpha;

  geometry = ((RpAtomic *)instance)->geometry;
  materialCount = geometry->matList.numMaterials;
  materialIndex = 0;
  while (materialIndex < materialCount) {
    material = geometry->matList.materials[materialIndex];
    red = value[0];
    green = value[1];
    blue = value[2];
    alpha = value[3];
    red = red;
    green = green;
    blue = blue;
    alpha = alpha;
    material->color.r = red;
    material->color.g = green;
    material->color.b = blue;
    material->color.a = alpha;
    materialIndex = materialIndex + 1;
  }
  return instance;
}


void *mdlEffectSetFlag40(void *instance, void *data);
// FUN_0034D130
void *mdlEffectSetFlag40(void *instance, void *data)
{
  u32 *p;

  p = (u32 *)((RpAtomic *)instance)->geometry;
  p[2] = p[2] | 0x40;
  return instance;
}


// FUN_0034D150
void mdlEffectInitDirectionEntry(u32 parameters, f32 *entryWords)
{
    MdlEffectDirectionParameters *config = (MdlEffectDirectionParameters *)parameters;
    MdlEffectDirectionEntry *entry = (MdlEffectDirectionEntry *)entryWords;
    EffectVuVector direction;
    f32 weight;
    f32 random;
    f32 length;

    if (config->randomDirection == 0) {
        direction.lane[0] = config->direction[0];
        direction.lane[1] = config->direction[1];
        direction.lane[2] = config->direction[2];
    } else {
        direction.lane[0] = (FUN_00358030(0) - 0.5f) * 2.0f;
        direction.lane[1] = (FUN_00358030(0) - 0.5f) * 2.0f;
        direction.lane[2] = (FUN_00358030(0) - 0.5f) * 2.0f;
    }
    EFFECT_VU_LENGTH3_V0(length, direction);
    if (length != 0.0f) {
        effectVuNormalizeStore10(&direction);
        entry->direction[0] = direction.lane[0];
        entry->direction[1] = direction.lane[1];
        entry->direction[2] = direction.lane[2];
    } else {
        entry->direction[0] = 0.0f;
        entry->direction[1] = 1.0f;
        entry->direction[2] = 0.0f;
    }
    weight = config->speedSpread;
    random = FUN_00358030(0);
    entry->speed = config->speed * (weight * random + (1.0f - weight) + 0.0f);
    random = FUN_00358030(0);
    entry->angle = 6.2831855f * random;
    switch (config->faceMode) {
    case 1:
        entry->face = (u8)((u32)effMiscRand(0) % 6);
        break;
    case 2:
        entry->face = (u8)((((u32)((u8 *)entryWords - (u8 *)config->entries)) / 0x18) % 6);
        break;
    default:
        entry->face = -1;
        break;
    }
}



// FUN_0034D3A0
void FUN_0034d3a0(MdlEffectPaletteParameters *palette, MdlEffectDirectionEntry *entry, s32 elapsed)
{
    s32 nextColor;
    s32 currentColor;
    s32 fixedColor;
    s32 colorIndex;
    s32 segmentDuration;
    s32 quotient;
    s32 remainder;
    f32 fraction;

    segmentDuration = palette->duration / 6;
    if (segmentDuration > 0) {
        __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf10", "$vf12");
        quotient = elapsed / segmentDuration;
        remainder = elapsed % segmentDuration;
        fraction = (f32)remainder / (f32)segmentDuration;
        colorIndex = (entry->face + quotient) % 6;
        nextColor = palette->colors[(colorIndex + 1) % 6];
        EFFECT_VU_UNPACK_SCALED_V0_TO11(nextColor, fGpffff8218);
        currentColor = palette->colors[colorIndex];
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(currentColor, fGpffff8218);
        EFFECT_VU_BLEND_TAIL_V1(1.0f - fraction, fraction);
    } else {
        fixedColor = palette->colors[entry->face];
        EFFECT_VU_UNPACK_BITS_V0_TO11(fixedColor, DAT_007caf08);
        effectVuMultiply10By11();
    }
}


// W414 failed fidx-width/direct-expression probes: all stayed nd8 (object 340/352).
// FUN_0034D510
u32 FUN_0034d510(EffSourceDescriptor *descriptor)
{
  EffSourceBlock *source;
  u32 sourceAddress;
  u32 instance;
  u32 resource;
  MdlEffectObjectParticle *particle;
  EffSourceDescriptor *desc;
  u32 count;

  desc = descriptor;
  sourceAddress = mdlEffectResolveRelPtrA((int)desc);
  source = (EffSourceBlock *)sourceAddress;
  if (source->recordCount == 0) {
    count = source->fallbackCount * source->recordMultiplier;
  } else {
    count = source->recordCount * source->recordMultiplier;
  }
  if (100 < count) {
    count = 100;
  }
  instance = (u32)RwMalloc(0x68,0x40000);
  FUN_00521408(instance,0,0x68);
  particle = (MdlEffectObjectParticle *)instance;
  particle->recordCount = count;
  particle->packedColor = -1;
  particle->scale = 1.0f;
  memcpy(particle->header,source,0x44);
  FUN_0034d8a0((u8 *)instance,desc->id,source->field_0x44);
  if (particle->list->count == 0) {
    return instance;
  }
  resource = mdlEffectResolveRelPtrB((int)desc);
  if (resource != 0) {
    switch (desc->kind) {
    case 3:
      FUN_0034d990((u8 *)instance,resource,desc->clumpInput);
      break;
    }
    particle->kind = desc->kind;
  }
  return instance;
}


// FUN_0034D670
void ObjectParticleFree(u8 *particle)
{
    u32 sourceList;
    u32 recordAllocation;
    u8 *clump;
    ObjectParticleInstance *inst = (ObjectParticleInstance *)particle;

    sourceList = (u32)inst->list;
    if (sourceList != 0) {
        mdlEffectFreeEmitterAllocation((int)((void *)sourceList));
    }
    recordAllocation = (u32)inst->recordTable;
    if (recordAllocation != 0) {
        RwFree((void *)recordAllocation);
    }
    clump = inst->clump;
    if (clump != 0) {
        RpClumpDestroy((RpClump *)clump);
    }
    RwFree(particle);
}


// FUN_0034D6F0
u32 FUN_0034d6f0(int object)
{
    MdlEffectParticleInfo *info;
    u32 raw;
    MdlEffectChainBlock *block;
    u32 value;
    MdlEffectChainSource *source;

    source = (MdlEffectChainSource *)object;
    info = source->resource->info;
    if (info->rate == 0) {
        value = info->fallbackRate * info->life;
    } else {
        value = info->rate * info->life;
    }
    if (100 < value) {
        value = 100;
    }
    raw = (u32)RwMalloc(sizeof(MdlEffectChainBlock), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectChainBlock));
    block = (MdlEffectChainBlock *)raw;
    block->capacity = value;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    memcpy(block->params, source->params, sizeof(block->params));
    FUN_0034d8a0((u8 *)raw, source->resource->type, (u8 *)info);
    if (block->resource->count == 0) {
        return raw;
    }
    FUN_0034d810(raw, object);
    return raw;
}


// FUN_0034D810
void FUN_0034d810(int object, int source)
{
    MdlEffectClumpOwner *dst;
    MdlEffectClumpOwner *src;
    u32 clump;

    dst = (MdlEffectClumpOwner *)object;
    src = (MdlEffectClumpOwner *)source;
    switch (src->mode) {
    case 3:
        if (dst->clump != 0) {
            RpClumpDestroy((RpClump *)dst->clump);
        }
        clump = (u32)RpClumpClone((RpClump *)src->clump);
        dst->clump = clump;
        RpClumpForAllAtomics(clump, (void *)mdlEffectSetFlag40, 0);
        break;
    default:
        break;
    }
    dst->mode = src->mode;
}


// FUN_0034D8A0
void FUN_0034d8a0(u8 *particle, int sourceId, u8 *sourceData)
{
    u32 count;
    u32 created;
    MdlEffectChainRecord *records;
    MdlEffectChainBuilder *owner;
    MdlEffectChainRecord *record;
    u32 index;

    if (((MdlEffectChainBuilder *)particle)->resource != 0) {
        mdlEffectFreeEmitterAllocation(((MdlEffectChainBuilder *)particle)->resource);
    }
    owner = (MdlEffectChainBuilder *)particle;
    created = (u32)FUN_00332070((u16)sourceId, owner->id, sourceData);
    owner->resource = created;
    if (((MdlEffectChainBuilder *)particle)->buffer != 0) {
        RwFree((void *)((MdlEffectChainBuilder *)particle)->buffer);
    }
    count = ((MdlEffectEmitterShared *)owner->resource)->count;
    owner->buffer = (u32)RwMalloc(count * sizeof(MdlEffectChainRecord), 0x40000);
    owner->records = (MdlEffectChainRecord *)owner->buffer;
    records = owner->records;
    record = records;
    for (index = 0; index < count; index = index + 1, record = record + 1) {
        mdlEffectInitDirectionEntry((u32)particle, (f32 *)record);
    }
}


// FUN_0034D990
void FUN_0034d990(u8 *particle, u32 resourceId, int resourceInput)
{
    RwStream* handle;
    u32 resource;
    RwTexDictionary* dictionary;
    RwMemory memory;
    RwChunkHeaderInfo chunk;
    KSceneListNode* textureNames;

    resource = 0;
    dictionary = NULL;
    textureNames = NULL;
    memory.start = (u8*)resourceId;
    memory.length = resourceInput;
    handle = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
    while (RwStreamReadChunkHeaderInfo(handle, &chunk) != 0) {
        if (chunk.type == 0) {
            break;
        }
        switch (chunk.type) {
        case 0x16:
            if (dictionary == NULL) {
                dictionary = RwTexDictionaryStreamRead(handle);
                RwTexDictionaryForAllTextures(dictionary, func_001a13b0, &textureNames);
                RwTexDictionaryDestroy(dictionary);
            }
            break;
        case 0x10:
            if (resource == 0) {
                resource = (u32)RpClumpStreamRead(handle);
            }
            break;
        default:
            RwStreamSkip(handle, chunk.length);
            break;
        }
    }
    RwStreamClose(handle, &memory);
    if (textureNames != NULL) {
        func_001a14c0(textureNames);
    }
    ((MdlEffectClumpOwner *)particle)->clump = resource;
    RpClumpForAllAtomics(resource, (void *)mdlEffectSetFlag40, 0);
}


// FUN_0034DB00
void ObjectParticleReleaseSource(u8 *particle)
{
    u32 sourceList;
    ObjectParticleInstance *inst = (ObjectParticleInstance *)particle;

    sourceList = (u32)inst->list;
    if (sourceList != 0) {
        FUN_00332200(sourceList);
    }
}


// FUN_0034DB30
void FUN_0034db30(int object)
{
    int count;
    MdlEffectSpriteEmitter *emitter;
    MdlEffectSpriteSlot *slot;
    MdlEffectSpriteParams *params;
    int index;
    MdlEffectSpriteObject *sprite;

    sprite = (MdlEffectSpriteObject *)object;
    mdlEffectAdvanceEmitter((u8 *)sprite->emitter);
    emitter = sprite->emitter;
    count = emitter->count;
    if (count == 0) {
        return;
    }
    if (emitter->active == 0) {
        return;
    }
    slot = emitter->slots;
    params = sprite->params;
    switch (sprite->mode) {
    case 3:
        for (index = 0; index < count;) {
            if (slot->busy == 0) {
                mdlEffectInitDirectionEntry(object, (f32 *)params);
            }
            index = index + 1;
            slot = slot + 1;
            params = params + 1;
        }
        break;
    }
}


/* Draw the object particle: for each live record, tint the clump with the particle colour modulated by the record's
 * and the palette colour, rotate it by the record's angular motion and place it at the record position (through the
 * VU0 basis when the emitter is world-space), and draw it. Ported from the Persona 4 twin (ObjectParticleDraw at
 * 0x004AED70, found by name). */
// FUN_0034DC00
void ObjectParticleDraw(u8 *particle)
{
    RwV3d vec;
    RwV3d pos;
    RwV3d axisA;
    RwV3d axisB;
    EffectVuVector colorBase;
    EffectVuVector snapB;
    EffectVuVector snapA;
    EffectVuVector snap[4];
    RwMatrix matB;
    RwMatrix base;
    RwMatrix matA;
    u32 packedArg;
    u32 colorWord;
    u32 colorA;
    u32 colorB;
    f32 inv;
    f32 cscale;
    f32 full;
    f32 half;
    f32 zero;
    f32 one;
    f32 gscale;
    s32 i;
    ObjectParticleInstance *self;
    WaveSpawnEmitter *list;
    s32 count;
    SpawnParticle *sourceRecord;
    ObjectParticleRecord *objectRecord;
    RpClump *clump;

    self = (ObjectParticleInstance *)particle;
    colorWord = self->packedColour;
    EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1_LOADING(colorWord, cscale, fGpffff8218);
    effectVuStore10(&colorBase);
    list = (WaveSpawnEmitter *)self->list;
    count = (s32)list->totalCount;
    if (count != 0 && list->ticks != 0) {
        sourceRecord = list->particles;
        objectRecord = (ObjectParticleRecord *)self->entries;
        clump = (RpClump *)self->clump;
        {
            f32 v = self->field_0x08;

            if (v != 0.0f) {
                one = 1.0f;
                inv = one / v;
            } else {
                one = 1.0f;
                inv = one;
            }
        }
        switch (self->kind) {
        case 3:
            if ((list->flags & 1) == 0) {
                mdlEffectLoadQuadB((int)list, (u32 *)&snapA);
                effectVuLoad10(&snapA);
                FUN_00357e30();
                effectVuStoreBasis(snap);
                base.right.x = snap[0].lane[0];
                base.right.y = snap[0].lane[1];
                base.right.z = snap[0].lane[2];
                base.up.x = snap[1].lane[0];
                base.up.y = snap[1].lane[1];
                base.up.z = snap[1].lane[2];
                base.at.x = snap[2].lane[0];
                base.at.y = snap[2].lane[1];
                base.at.z = snap[2].lane[2];
                base.pos.x = snap[3].lane[0];
                base.pos.y = snap[3].lane[1];
                base.pos.z = snap[3].lane[2];
                for (i = 0; i < count; i++, sourceRecord++, objectRecord++) {
                    s32 life = sourceRecord->age;

                    if (life >= 0) {
                        f32 f;

                        colorA = sourceRecord->color;
                        EFFECT_VU_UNPACK_SCALED_V0(colorA, cscale);
                        effectVuLoad11(&colorBase);
                        __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                        if (objectRecord->rotationMode >= 0) {
                            FUN_0034d3a0((MdlEffectPaletteParameters *)self, (MdlEffectDirectionEntry *)objectRecord, life);
                        }
                        packedArg = effectVuPackColorViaSlotV0();
                        RpClumpForAllAtomics((u32)clump, (void *)mdlEffectSetAllColors, &packedArg);
                        {
                            f32 age = (f32)sourceRecord->age;

                            f = objectRecord->angularVelocity * age;
                            f = f + 0.5f * (age * (self->ageFactor * age));
                        }
                        if (f < 0.0f) {
                            matA.right.x = matA.up.y = matA.at.z = 1.0f;
                            matA.right.y = matA.right.z = matA.up.x = 0.0f;
                            matA.up.z = matA.at.x = matA.at.y = 0.0f;
                            matA.pos.x = matA.pos.y = matA.pos.z = 0.0f;
                            matA.flags = matA.flags | 0x20003;
                        } else {
                            axisA.x = objectRecord->axis[0];
                            axisA.y = objectRecord->axis[1];
                            axisA.z = objectRecord->axis[2];
                            RwMatrixRotate(&matA, &axisA, 57.29578f * (f + objectRecord->angle), rwCOMBINEREPLACE);
                        }
                        RwMatrixMultiply(&matB, &matA, &base);
                        if (self->field_0x30 == 0) {
                            vec.x = gEffectVuOnesXyz.lane[0] * sourceRecord->size;
                            vec.y = gEffectVuOnesXyz.lane[1] * sourceRecord->size;
                            vec.z = gEffectVuOnesXyz.lane[2] * sourceRecord->size;
                        } else {
                            f32 s = sourceRecord->size * inv;

                            vec.x = gEffectVuOnesXyz.lane[0] * s;
                            vec.y = gEffectVuOnesXyz.lane[1] * s;
                            vec.z = gEffectVuOnesXyz.lane[2] * s;
                        }
                        RwMatrixScale(&matB, &vec, rwCOMBINEPOSTCONCAT);
                        vec.x = sourceRecord->position.lane[0];
                        vec.y = sourceRecord->position.lane[1];
                        vec.z = sourceRecord->position.lane[2];
                        RwMatrixTranslate(&matB, &vec, rwCOMBINEPOSTCONCAT);
                        FUN_004cb7f0((u32)clump->object.parent, &matB, 0);
                        func_00491630(clump);
                    }
                }
            } else {
                u32 mask;

                mdlEffectLoadQuadB((int)list, (u32 *)&snapA);
                mdlEffectLoadQuadA((int)self->list, (u32 *)&snapB);
                effectVuLoad10(&snapA);
                FUN_00357e30();
                effectVuLoad31(&snapB);
                effectVuStoreBasis(snap);
                i = 0;
                full = 255.0f;
                half = 0.5f;
                zero = 0.0f;
                mask = 0x20003;
                gscale = 57.29578f;
                for (; i < count; i++, sourceRecord++, objectRecord++) {
                    if (sourceRecord->age >= 0) {
                        f32 f;

                        effectVuLoadBasis(snap);
                        effectVuLoad10(&sourceRecord->position);
                        spawnVuTransformW10();
                        effectVuStore10(&gEffectVuResult);
                        pos.x = gEffectVuResult.lane[0];
                        pos.y = gEffectVuResult.lane[1];
                        pos.z = gEffectVuResult.lane[2];
                        colorB = sourceRecord->color;
                        EFFECT_VU_UNPACK_SCALED_V0(colorB, cscale);
                        effectVuLoad11(&colorBase);
                        __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                        if (objectRecord->rotationMode >= 0) {
                            FUN_0034d3a0((MdlEffectPaletteParameters *)self, (MdlEffectDirectionEntry *)objectRecord, sourceRecord->age);
                        }
                        effectVuScale10(full);
                        packedArg = effectVuPackColorAfterScale();
                        RpClumpForAllAtomics((u32)clump, (void *)mdlEffectSetAllColors, &packedArg);
                        {
                            f32 age = (f32)sourceRecord->age;

                            f = objectRecord->angularVelocity * age;
                            f = f + half * (age * (self->ageFactor * age));
                        }
                        if (f < zero) {
                            matB.right.x = matB.up.y = matB.at.z = one;
                            matB.right.y = matB.right.z = matB.up.x = zero;
                            matB.up.z = matB.at.x = matB.at.y = zero;
                            matB.pos.x = matB.pos.y = matB.pos.z = zero;
                            matB.flags = matB.flags | mask;
                        } else {
                            axisB.x = objectRecord->axis[0];
                            axisB.y = objectRecord->axis[1];
                            axisB.z = objectRecord->axis[2];
                            RwMatrixRotate(&matB, &axisB, gscale * (f + objectRecord->angle), rwCOMBINEREPLACE);
                        }
                        effectVuLoad10(&gEffectVuOnes);
                        if (self->field_0x30 == 0) {
                            vec.x = gEffectVuOnesXyz.lane[0] * sourceRecord->size;
                            vec.y = gEffectVuOnesXyz.lane[1] * sourceRecord->size;
                            vec.z = gEffectVuOnesXyz.lane[2] * sourceRecord->size;
                        } else {
                            f32 s = sourceRecord->size * inv;

                            vec.x = gEffectVuOnesXyz.lane[0] * s;
                            vec.y = gEffectVuOnesXyz.lane[1] * s;
                            vec.z = gEffectVuOnesXyz.lane[2] * s;
                        }
                        RwMatrixScale(&matB, &vec, rwCOMBINEPOSTCONCAT);
                        RwMatrixTranslate(&matB, &pos, rwCOMBINEPOSTCONCAT);
                        FUN_004cb7f0((u32)clump->object.parent, &matB, 0);
                        func_00491630(clump);
                    }
                }
            }
            break;
        }
    }
}


// FUN_0034E390
void FUN_0034e390(int instance)
{
    MdlPoolKind3 *node;

    node = (MdlPoolKind3 *)instance;
    if (node->owner != NULL) {
        FUN_00321220(instance, node->owner->instance->params.tint.opacity.resourceId.half[0]);
    }
}
// FUN_0034E3D0
void FUN_0034e3d0(int object)
{
    MdlPoolKind3 *node;

    FUN_0034db30(object);
    node = (MdlPoolKind3 *)object;
    if (node->owner != NULL) {
        FUN_00321220(object, node->owner->instance->params.tint.opacity.resourceId.half[0]);
    }
}


// FUN_0034E420
void ObjectParticleStorePosition(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadA((s32)((ObjectParticleInstance *)instance)->list, position);
}


// FUN_0034E450
void FUN_0034e450(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadB((s32)((ObjectParticleInstance *)instance)->list, position);
}


// FUN_0034E480
/* Writes the object word at offset four. */
void FUN_0034e480(void* object, u32 value)
{
    ((MdlCallbackObject*)object)->unk04 = value;
}


// FUN_0034E490
void ObjectParticleSetScale(u8 *instance, f32 scale) {
    ((ObjectParticleInstance *)instance)->field_0x08 = scale;
    EffEmitterApplyScale((u16 *)((ObjectParticleInstance *)instance)->list, scale);
}


/* Residual: retail passes the texture word to DistortParticleUploadTexture without widening, as if
 * the caller saw a 32-bit parameter while the definition takes u64; the real prototype widens at the
 * call (zero-extension pair). */
// FUN_0034E4C0
u32 FUN_0034e4c0(EffSourceDescriptor *descriptor)
{
  MdlEffectDistortSource *source;
  u32 sourceAddress;
  u32 instance;
  int resource;
  EffSourceDescriptor *desc;
  MdlEffectDistortParticle *particle;
  u32 count;

  desc = descriptor;
  sourceAddress = mdlEffectResolveRelPtrA((int)desc);
  source = (MdlEffectDistortSource *)sourceAddress;
  if (source->recordCount == 0) {
    count = source->fallbackCount * source->recordMultiplier;
  } else {
    count = source->recordCount * source->recordMultiplier;
  }
  if (100 < count) {
    count = 100;
  }
  instance = (u32)RwMalloc(0x70,0x40000);
  FUN_00521408(instance,0,0x70);
  particle = (MdlEffectDistortParticle *)instance;
  particle->recordCount = count;
  particle->packedColor = -1;
  particle->scale = 1.0f;
  particle->unk54 = 0;
  particle->unk58 = 0;
  memcpy(particle->header,source,0x48);
  FUN_0034e820((u8 *)instance,desc->id,source->records);
  if (particle->list->count == 0) {
    return instance;
  }
  resource = mdlEffectResolveRelPtrB((int)desc);
  if (resource != 0) {
    switch (desc->kind) {
    case 1:
      DistortParticleUploadTexture((u8 *)instance,resource);
      break;
    }
  }
  return instance;
}


// FUN_0034E610
void DistortParticleFree(u8 *particle) {
    u8 *allocation;
    DistortParticleInstance *inst = (DistortParticleInstance *)particle;

    RwTexture *texture = inst->texture;
    if (texture != NULL) {
        RwTextureDestroy(texture);
    }
    if (inst->list != NULL) {
        mdlEffectFreeEmitterAllocation((int)inst->list);
    }
    allocation = inst->table;
    if (allocation != NULL) {
        RwFree(allocation);
    }
    RwFree(particle);
}


// FUN_0034E690
u32 FUN_0034e690(int object)
{
    MdlEffectParticleInfo *info;
    u32 raw;
    MdlEffectDistortCopyBlock *block;
    u32 value;
    MdlEffectDistortCopySource *source;

    source = (MdlEffectDistortCopySource *)object;
    info = source->resource->info;
    if (info->rate == 0) {
        value = info->fallbackRate * info->life;
    } else {
        value = info->rate * info->life;
    }
    if (100 < value) {
        value = 100;
    }
    raw = (u32)RwMalloc(sizeof(MdlEffectDistortCopyBlock), 0x40000);
    memset((void *)raw, 0, sizeof(MdlEffectDistortCopyBlock));
    block = (MdlEffectDistortCopyBlock *)raw;
    block->capacity = value;
    block->mark = 0xffffffff;
    block->scale = 1.0f;
    block->unk54 = 0;
    block->unk58 = 0;
    memcpy(block->params, source->params, sizeof(block->params));
    FUN_0034e820((u8 *)raw, source->resource->type, (u8 *)info);
    if (block->resource->count == 0) {
        return raw;
    }
    FUN_0034e800(raw, object);
    return raw;
}


// FUN_0034E7C0
void DistortParticleUploadTexture(u8 *particle, s32 handle) {
    ((DistortParticleInstance *)particle)->texture = FUN_003210c0((const TmxHeader *)handle);
}


// FUN_0034E800
void FUN_0034e800(int dst, int src)
{
    MdlEffectSharedRef *shared;

    shared = ((MdlEffectSharedOwner *)src)->shared;
    ((MdlEffectSharedOwner *)dst)->shared = shared;
    shared->references = shared->references + 1;
}


// Genuine VU0 macro-mode colour scaling is not expressible in C.
// Complete conversion of the fake intrinsic block: 1700/3024 nd1176 -> 1384/3024 nd897.
// FUN_0034E820
void FUN_0034e820(u8 *particle, int sourceId, u8 *sourceData)
{
    u32 count;
    u32 created;
    DistortParticleRecord *records;
    MdlEffectDistortOwner *owner;
    DistortParticleRecord *record;
    u32 index;

    if (((MdlEffectDistortOwner *)particle)->resource != 0) {
        mdlEffectFreeEmitterAllocation(((MdlEffectDistortOwner *)particle)->resource);
    }
    owner = (MdlEffectDistortOwner *)particle;
    created = (u32)FUN_00332070((u16)sourceId, owner->id, sourceData);
    owner->resource = created;
    if (((MdlEffectDistortOwner *)particle)->buffer != 0) {
        RwFree((void *)((MdlEffectDistortOwner *)particle)->buffer);
    }
    count = ((MdlEffectEmitterShared *)owner->resource)->count;
    owner->buffer = (u32)RwMalloc(count * sizeof(DistortParticleRecord), 0x40000);
    owner->records = (DistortParticleRecord *)owner->buffer;
    records = owner->records;
    record = records;
    for (index = 0; index < count; index = index + 1, record = record + 1) {
        DistortParticleSeedRecord((int)(particle), (float *)record);
    }
}


// FUN_0034E910
void DistortParticleReleaseSource(u8 *particle)
{
    u32 sourceList;
    DistortParticleInstance *inst = (DistortParticleInstance *)particle;

    sourceList = (u32)inst->list;
    if (sourceList != 0) {
        FUN_00332200(sourceList);
    }
}


// FUN_0034E940
void DistortParticleSeedRecord(int particle, float *record)
{
    /* Separate typed locals keep the original reload lifetimes. */
    f32 sizeVariation;
    f32 sizeFactor;
    f32 fadeVariation;
    DistortParticleHeader *header = (DistortParticleHeader *)particle;
    DistortParticleRecord *entry = (DistortParticleRecord *)record;

    sizeVariation = header->sizeVariation;
    sizeFactor = (1.0f - sizeVariation) + sizeVariation * effMiscRandFloat(0);
    entry->xPhase = gFullTurnRadians * effMiscRandFloat(0);
    entry->yPhase = gFullTurnRadians * effMiscRandFloat(0);
    entry->xStep = header->phaseStep * (0.5f + 0.5f * effMiscRandFloat(0));
    entry->yStep = header->phaseStep * (0.5f + 0.5f * effMiscRandFloat(0));
    entry->xAmplitude = sizeFactor * (header->xAmplitude * (0.7f + 0.3f * effMiscRandFloat(0)));
    entry->yAmplitude = sizeFactor * (header->yAmplitude * (0.7f + 0.3f * effMiscRandFloat(0)));
    fadeVariation = header->fadeVariation;
    entry->scale = (1.0f - fadeVariation) + fadeVariation * effMiscRandFloat(0);
}


/* Draw one distort-particle sky quad: unpack the source record colour, modulate it by the colour scale and pack it,
 * project the record position through the camera, and submit the quad (mode 0: masked pass with the shared
 * sky texture, then the particle texture with scrolled coordinates; mode 1: a single pass with the alpha
 * scaled by the emitter's divisor). Ported from the Persona 4 twin (DistortParticleDrawSky at 0x004AFE20, found
 * by name).
 * measured: nd 238 -> 0 (58 -> 0 edits). The two size limits are the literal 0.01f (the gp-relative constant at
 * -0x7F50, which as a literal keeps the compares' load order); the plain RwV3dTransformPoint call keeps retail's
 * argument order. `packed` takes its word through its address like the file's other RwRGBA tints: retail keeps
 * the colour in memory (sw 0x1BC, lbu/sb 0x1BF, and the alpha byte store reloads the sizes), and the union,
 * by-value helper, out-parameter helper and member-store forms all measured 23-25 edits with the colour in
 * registers. */
// FUN_0034EAE0
void DistortParticleDrawSky(DistortParticleInstance *instance, DistortParticleRecord *entry, SpawnParticle *source,
                  const EffectVuVector *position, const EffectVuVector *colorScale, const f32 *textureSize, u32 drawMode)
{
    RwRGBA packed;
    u32 savedState;
    s32 sourceColor;
    u32 packedColor;
    RwV3d worldPosition;
    RwV3d cameraPosition;
    MdlEffectScreenVertex quad[4];
    f32 base;
    f32 horizontalScale;
    f32 verticalScale;
    f32 sizeX;
    f32 sizeY;
    u32 mode;
    f32 farDepth;
    f32 nearDepth;
    f32 cameraFar;
    f32 cameraNear;
    f32 recip;
    f32 depth;
    f32 cosine;
    f32 sine;
    f32 xCosine;
    f32 yCosine;
    f32 xSine;
    f32 ySine;
    s32 outsideView;

    sourceColor = source->color;
    EFFECT_VU_UNPACK_BITS_V0(sourceColor, DAT_007caf08);
    effectVuLoad11(colorScale);
    effectVuMultiply10By11();
    packedColor = effectVuPackColorBits(0x437F0000U);
    *(u32 *)&packed = packedColor;
    if (packed.a == 0) {
        return;
    }
    FUN_004d81b0(2, &savedState);
    base = source->size;
    horizontalScale = base + entry->xAmplitude * cosf(entry->xPhase);
    verticalScale = base + entry->yAmplitude * cosf(entry->yPhase);
    mode = drawMode & 0xFF;
    switch (mode) {
    case 0:
        sizeX = (textureSize[0] * horizontalScale) / 32.0f;
        sizeY = (textureSize[1] * verticalScale) / 32.0f;
        quad[0].red = (f32)(u32)packed.r;
        quad[0].green = (f32)(u32)packed.g;
        quad[0].blue = (f32)(u32)packed.b;
        quad[0].alpha = (f32)(u32)packed.a;
        quad[1].red = (f32)(u32)packed.r;
        quad[1].green = (f32)(u32)packed.g;
        quad[1].blue = (f32)(u32)packed.b;
        quad[1].alpha = (f32)(u32)packed.a;
        quad[2].red = (f32)(u32)packed.r;
        quad[2].green = (f32)(u32)packed.g;
        quad[2].blue = (f32)(u32)packed.b;
        quad[2].alpha = (f32)(u32)packed.a;
        quad[3].red = (f32)(u32)packed.r;
        quad[3].green = (f32)(u32)packed.g;
        quad[3].blue = (f32)(u32)packed.b;
        quad[3].alpha = (f32)(u32)packed.a;
        break;
    case 1: {
        f32 scale;

        if (instance->header.xSize < 0.01f || instance->header.ySize < 0.01f) {
            return;
        }
        packed.a = (u8)((255.0f * (f32)(source->color >> 24)) / (f32)instance->list->parameters->alphaDivisor);
        scale = entry->scale;
        sizeX = scale * (instance->header.xSize * ((textureSize[0] * horizontalScale) / 32.0f));
        sizeY = scale * (instance->header.ySize * ((textureSize[1] * verticalScale) / 32.0f));
        quad[0].red = 255.0f;
        quad[0].green = 255.0f;
        quad[0].blue = 255.0f;
        quad[0].alpha = (f32)(u32)packed.a;
        quad[1].red = 255.0f;
        quad[1].green = 255.0f;
        quad[1].blue = 255.0f;
        quad[1].alpha = (f32)(u32)packed.a;
        quad[2].red = 255.0f;
        quad[2].green = 255.0f;
        quad[2].blue = 255.0f;
        quad[2].alpha = (f32)(u32)packed.a;
        quad[3].red = 255.0f;
        quad[3].green = 255.0f;
        quad[3].blue = 255.0f;
        quad[3].alpha = (f32)(u32)packed.a;
        break;
    }
    }
    worldPosition.x = position->lane[0];
    worldPosition.y = position->lane[1];
    worldPosition.z = position->lane[2];
    RwV3dTransformPoint(&cameraPosition, &worldPosition, &kwlnGetMainCamera()->viewMatrix);
    {
        f32 ry = cameraPosition.y / cameraPosition.z;
        f32 rx = cameraPosition.x / cameraPosition.z;

        if (rx < -2.0f || !(rx <= 2.0f) || ry < -2.0f || !(ry <= 2.0f)) {
            outsideView = 1;
        } else {
            outsideView = 0;
        }
    }
    if (outsideView != 0) {
        return;
    }
    farDepth = RwIm2DGetFarScreenZ();
    nearDepth = RwIm2DGetNearScreenZ();
    cameraFar = kwlnGetMainCamera()->farPlane;
    cameraNear = kwlnGetMainCamera()->nearPlane;
    depth = (cameraNear / cameraPosition.z) * ((cameraPosition.z - cameraFar) * ((nearDepth - farDepth) / (cameraNear - cameraFar))) + (farDepth + 0.0f);
    if (depth < 0.0f) {
        depth = 0.0f;
    }
    recip = 1.0f / depth;
    cosine = cosf(3.1415927f + source->angle);
    sine = sinf(3.1415927f + source->angle);
    xCosine = sizeX * cosine;
    yCosine = sizeY * cosine;
    xSine = sizeX * sine;
    ySine = sizeY * sine;
    quad[0].u = 0.0f;
    quad[0].v = 0.0f;
    quad[1].u = 1.0f;
    quad[1].v = 0.0f;
    quad[2].u = 0.0f;
    quad[2].v = 1.0f;
    quad[3].u = 1.0f;
    quad[3].v = 1.0f;
    quad[0].x = 640.0f * ((cameraPosition.x + (-xCosine + ySine)) / cameraPosition.z);
    quad[0].y = 448.0f * ((cameraPosition.y - (-xSine - yCosine)) / cameraPosition.z);
    quad[0].z = depth;
    quad[0].reciprocalDepth = recip;
    quad[1].x = 640.0f * ((cameraPosition.x + (xCosine + ySine)) / cameraPosition.z);
    quad[1].y = 448.0f * ((cameraPosition.y - (xSine - yCosine)) / cameraPosition.z);
    quad[1].z = depth;
    quad[1].reciprocalDepth = recip;
    quad[2].x = 640.0f * ((cameraPosition.x + (-xCosine - ySine)) / cameraPosition.z);
    quad[2].y = 448.0f * ((cameraPosition.y - (-xSine + yCosine)) / cameraPosition.z);
    quad[2].z = depth;
    quad[2].reciprocalDepth = recip;
    quad[3].x = 640.0f * ((cameraPosition.x + (xCosine - ySine)) / cameraPosition.z);
    quad[3].y = 448.0f * ((cameraPosition.y - (xSine + yCosine)) / cameraPosition.z);
    quad[3].z = depth;
    quad[3].reciprocalDepth = recip;
    switch (mode) {
    case 0: {
        RwTexture *texture;
        f32 scrollX;
        f32 scrollY;

        texture = FUN_003210a0(0x15);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture->raster);
        mdlFileEmitMaskedFrame1Packet();
        RpSkyRenderStateSet(2, (void *)0x44);
        RpSkyRenderStateSet(3, (void *)0x31001);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)quad, 4);
        mdlFileRestoreFrame1Packet();
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, instance->texture->raster);
        mdlFileEmitClamp1Packet(0);
        RpSkyRenderStateSet(2, (void *)(savedState | 0x10));
        scrollX = instance->header.xScroll.scalar;
        scrollY = instance->header.yScroll.scalar;
        quad[0].u = scrollX;
        quad[0].v = scrollY;
        quad[1].u = 1.0f + scrollX;
        quad[1].v = scrollY;
        quad[2].u = scrollX;
        quad[2].v = 1.0f + scrollY;
        quad[3].u = 1.0f + scrollX;
        quad[3].v = 1.0f + scrollY;
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)quad, 4);
        mdlFileRestoreClamp1Packet();
        break;
    }
    case 1:
        RpSkyRenderStateSet(2, (void *)0x42);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)quad, 4);
        break;
    }
    RpSkyRenderStateSet(2, (void *)savedState);
}


// FUN_0034F6B0
void DistortParticleUpdateRecords(int particle)
{
    /* Separate typed locals keep the original reload lifetimes. */
    f32 sizeVariation;
    f32 sizeFactor;
    f32 fadeVariation;
    s32 recordCount;
    u8 *sourceRecord;
    u8 *record;
    s32 recordIndex;
    WaveSpawnEmitter *sourceList;
    DistortParticleInstance *instance = (DistortParticleInstance *)particle;
    DistortParticleHeader *header = (DistortParticleHeader *)particle;
    DistortParticleSourceList *list;
    DistortParticleSourceRecord *source;
    DistortParticleRecord *entry;

    mdlEffectAdvanceEmitter(instance->list);
    sourceList = instance->list;
    list = (DistortParticleSourceList *)sourceList;
    recordCount = list->count;
    if ((recordCount != 0) && (list->active != 0)) {
        sourceRecord = list->records;
        record = instance->field_0x64;
        header->xScroll.scalar = header->xScroll.scalar + header->xScrollStep;
        header->yScroll.scalar = header->yScroll.scalar + header->yScrollStep;
        recordIndex = 0;
        while (recordIndex < recordCount) {
            source = (DistortParticleSourceRecord *)sourceRecord;
            entry = (DistortParticleRecord *)record;
            if (source->state == 0) {
                sizeVariation = header->sizeVariation;
                sizeFactor = (1.0f - sizeVariation) + sizeVariation * effMiscRandFloat(0);
                entry->xPhase = gFullTurnRadians * effMiscRandFloat(0);
                entry->yPhase = gFullTurnRadians * effMiscRandFloat(0);
                entry->xStep = header->phaseStep * (0.5f + 0.5f * effMiscRandFloat(0));
                entry->yStep = header->phaseStep * (0.5f + 0.5f * effMiscRandFloat(0));
                entry->xAmplitude = sizeFactor * (header->xAmplitude * (0.7f + 0.3f * effMiscRandFloat(0)));
                entry->yAmplitude = sizeFactor * (header->yAmplitude * (0.7f + 0.3f * effMiscRandFloat(0)));
                fadeVariation = header->fadeVariation;
                entry->scale = (1.0f - fadeVariation) + fadeVariation * effMiscRandFloat(0);
            }
            if (source->state >= 0) {
                entry->xPhase = entry->xPhase + entry->xStep;
                entry->yPhase = entry->yPhase + entry->yStep;
            }
            recordIndex += 1;
            sourceRecord += 0x20;
            record += 0x1C;
        }
    }
}


// FUN_0034F910
void FUN_0034f910(DistortParticleInstance *data, u32 mode)
{
    int count;
    SpawnParticle *vertices;
    RwTexture *texture;
    DistortParticleRecord *record;
    RwRaster *state;
    int i;
    EffectVuVector scale;
    EffectVuVector transformed;
    EffectVuVector localVector;
    EffectVuVector localMatrix;
    EffectVuVector matrix[4];
    float size[2];
    int packed;

    count = data->list->totalCount;
    if ((count != 0) && (data->list->ticks != 0)) {
        vertices = data->list->particles;
        record = (DistortParticleRecord *)data->field_0x64;
        texture = FUN_003210a0(0x15);
        state = texture->raster;
        if ((mode & 0xff) == 1) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, state);
        }
        size[0] = (float)state->width;
        size[1] = (float)state->height;
        packed = data->header.color;
        EFFECT_VU_UNPACK_BITS_V0(packed, DAT_007caf08);
        __asm__ volatile (
            ".set noreorder                     \n"
            "sqc2 vf10, 0(%0)                  \n"
            ".set reorder"
            : : "r" (&scale) : "vf10", "memory");
        if ((data->list->flags & 1) == 0) {
            for (i = 0; i < count;) {
                if (vertices->age >= 0) {
                    DistortParticleDrawSky(data, record, vertices, &vertices->position, &scale, size, mode);
                }
                i = i + 1;
                vertices = vertices + 1;
                record = record + 1;
            }
        } else {
            mdlEffectLoadQuadB((int)data->list, (u32 *)&localMatrix);
            mdlEffectLoadQuadA((u32)data->list, (u32 *)&localVector);
            __asm__ volatile ("lqc2 vf10, 0(%0)" : : "r" (&localMatrix) : "vf10", "memory");
            FUN_00357e30();
            __asm__ volatile (
                ".set noreorder       \n"
                "lqc2 vf31, 0(%0)     \n"
                ".set reorder"
                : : "r" (&localVector) : "vf31", "memory");
            __asm__ volatile (
                ".set noreorder        \n"
                "sqc2 vf28, 0(%0)      \n"
                "sqc2 vf29, 16(%0)     \n"
                "sqc2 vf30, 32(%0)     \n"
                "sqc2 vf31, 48(%0)     \n"
                ".set reorder"
                : : "r" (matrix)
                : "vf28", "vf29", "vf30", "vf31", "memory");
            for (i = 0; i < count;) {
                if (vertices->age >= 0) {
                    __asm__ volatile (
                        ".set noreorder                     \n"
                        "lqc2 vf28, 0(%0)                   \n"
                        "lqc2 vf29, 16(%0)                  \n"
                        "lqc2 vf30, 32(%0)                  \n"
                        "lqc2 vf31, 48(%0)                  \n"
                        "lqc2 vf10, 0(%1)                   \n"
                        "vmulax.xyzw ACC, vf28, vf10x       \n"
                        "vmadday.xyzw ACC, vf29, vf10y      \n"
                        "vmaddaz.xyzw ACC, vf30, vf10z      \n"
                        "vmaddw.xyzw vf10, vf31, vf0w       \n"
                        ".set reorder"
                        : : "r" (matrix), "r" (vertices)
                        : "ACC", "vf0", "vf10", "vf28", "vf29", "vf30", "vf31", "memory");
                    __asm__ volatile (
                        ".set noreorder                     \n"
                        "sqc2 vf10, 0(%0)                   \n"
                        ".set reorder"
                        : : "r" (&transformed) : "vf10", "memory");
                    DistortParticleDrawSky(data, record, vertices, &transformed, &scale, size, mode);
                }
                i = i + 1;
                vertices = vertices + 1;
                record = record + 1;
            }
        }
    }
}


// FUN_0034FB40
void frFontDrawListDefault(DistortParticleInstance *particle)
{
    FUN_0034f910(particle, 0);
}


// FUN_0034FB70
void btlCameraResetToDefault(DistortParticleInstance *particle)
{
    FUN_0034f910(particle, 1);
}


// FUN_0034FBA0
void FUN_0034fba0(int instance)
{
    MdlPoolKind1 *node;

    node = (MdlPoolKind1 *)instance;
    if (node->owner != NULL) {
        FUN_003212a0(instance, node->owner->instance->params.tint.opacity.resourceId.half[0]);
    }
}
// FUN_0034FBE0
void FUN_0034fbe0(u32 object)
{
    MdlPoolKind1 *node;

    DistortParticleUpdateRecords((int)(object));
    node = (MdlPoolKind1 *)object;
    if (node->owner != NULL) {
        FUN_003212a0(object, node->owner->instance->params.tint.opacity.resourceId.half[0]);
    }
}


// FUN_0034FC30
void DistortParticleStorePosition(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadA((s32)((DistortParticleInstance *)instance)->list, position);
}


// FUN_0034FC60
void FUN_0034fc60(u8 *instance, u32 *position)
{
    mdlEffectStoreQuadB((s32)((DistortParticleInstance *)instance)->list, position);
}

// FUN_0034FC90
/* Writes the object word at offset four. */
void FUN_0034fc90(void* object, u32 value)
{
    ((MdlCallbackObject*)object)->unk04 = value;
}


// FUN_0034FCA0
void DistortParticleSetScale(u8 *instance, f32 scale)
{
    ((EffParticleInstance *)instance)->scale = scale;
    EffEmitterApplyScale((u16 *)((DistortParticleInstance *)instance)->list, scale);
}


// FUN_0034FCD0
void* FUN_0034fcd0(const void* source) {
    return FUN_00324bd0((void *)source);
}


// FUN_0034FCF0
void FUN_0034fcf0(void* effect) {
    FUN_003257e0(effect);
}


// FUN_0034FD10
void FUN_0034fd10(void* effect) {
    FUN_00325b80(effect);
}


// FUN_0034FD30
void FUN_0034fd30(void* effect) {
    FUN_003252a0(effect);
}


// FUN_0034FD50
void* FUN_0034fd50(void* source) {
    return (void*)FUN_00325920((const MdlEffectRoot *)source);
}


// FUN_0034FD70
void FUN_0034fd70(u8 *effect, u16 row)
{
    kwlnSetDrawLayer(row);
    FUN_00325500((MdlEffectRoot *)effect);
}


// FUN_0034FDB0
void FUN_0034fdb0(u8 *effect, u16 row)
{
    kwlnSetDrawLayer(row);
    FUN_003257a0(effect);
}


// FUN_0034FDF0
void mdlEffectSetChildPositionVec(void *object, const f32 *position)
{
    f32 work[4];

    work[0] = position[0];
    work[1] = position[1];
    work[2] = position[2];
    work[3] = 0.0f;
    FUN_00325c10(object, work);
}


// FUN_0034FE30
void mdlEffectSetEulerRotation(MdlEffectNode* effect, f32 angleX, f32 angleY, f32 angleZ)
{
    EffectVuVector rotation;

    FUN_00357ea0(gDegToRad * angleX, gDegToRad * angleY, gDegToRad * angleZ);
    __asm__ volatile (
        "sqc2 vf10, 0(%0)"
        :
        : "r"(&rotation)
        : "memory");
    FUN_00325d60(effect, &rotation);
}


// FUN_0034FE80
void mdlEffectSetMatrixPose(MdlEffectNode* effect, const RwMatrix* matrix)
{
    struct {
        f32 position[4];
        EffectVuVector rotation;
        EffectVuVector values[4];
    } work;

    work.position[0] = matrix->pos.x;
    work.position[1] = matrix->pos.y;
    work.position[2] = matrix->pos.z;
    work.position[3] = 0.0f;
    FUN_00325c10((u8 *)effect, work.position);
    work.values[0].lane[0] = matrix->right.x;
    work.values[0].lane[1] = matrix->right.y;
    work.values[0].lane[2] = matrix->right.z;
    work.values[0].lane[3] = 0.0f;
    work.values[1].lane[0] = matrix->up.x;
    work.values[1].lane[1] = matrix->up.y;
    work.values[1].lane[2] = matrix->up.z;
    work.values[1].lane[3] = 0.0f;
    work.values[2].lane[0] = matrix->at.x;
    work.values[2].lane[1] = matrix->at.y;
    work.values[2].lane[2] = matrix->at.z;
    work.values[2].lane[3] = 0.0f;
    work.values[3].lane[0] = matrix->pos.x;
    work.values[3].lane[1] = matrix->pos.y;
    work.values[3].lane[2] = matrix->pos.z;
    work.values[3].lane[3] = 0.0f;
    effMiscMatrixToQuatVU(work.values);
    effectVuStore10(&work.rotation);
    FUN_00325d60(effect, &work.rotation);
}


// FUN_0034FF70
void FUN_0034ff70(void* effect, f32 value) {
    func_00325e40(effect, value);
}


// FUN_0034FF90
void mdlEffectSetPackedColor(void *object, s32 *packedColor) {
    FUN_00326030(object, *packedColor);
}


// FUN_0034FFC0
void mdlEffectBuildObjectMatrix(void* object, RwMatrix* matrix)
{
    struct {
        f32 projected[3];
        u32 alignment;
        f32 orientation[4];
    } scratch;

    mdlEffectGetOrientationVec(object, (u32 *)scratch.orientation);
    mdlEffectBuildBasisRows(matrix, scratch.orientation);
    mdlEffectGetPositionVec(object, (u32 *)scratch.projected);
    matrix->pos.x = scratch.projected[0];
    matrix->pos.y = scratch.projected[1];
    matrix->pos.z = scratch.projected[2];
}


// FUN_00350040
void mdlEffectGetPackedColor(void *object, s32 *color) {
    *color = mdlEffectGetPackedColorWord(object);
}


// FUN_00350070
u32 mdlEffectGetWord84(int instance)
{
    return ((MdlEffectObject *)instance)->unk84;
}


// FUN_00350080
void FUN_00350080(u32 row) {
    FUN_00321f10(row);
}


// Confirmed b210 temporary-register colouring floor (W211): the six residual
// words use v1 where retail uses v0 for two absolute zero stores and the
// GP-relative gEffectShakeSequenceRunning = 1 store; declaration-order changes are inert.
// FUN_003500A0
void mdlEffectSeqStart(s32 duration, s16 sequenceId)
{
    gEffectShakeSequence.duration = duration;
    gEffectShakeSequence.amplitude = sequenceId;
    gEffectShakeSequence.fadeIn = 0;
    gEffectShakeSequence.fadeOut = 0;
    gEffectShakeSequenceFrame = 0;
    gEffectShakeSequenceRunning = 1;
}


// FUN_003500E0


void FUN_003500e0(void)


{

  FUN_00347f80();

  gEffectShakeSequenceRunning = 0;

  return;

}


// FUN_00350110
void mdlEffectSeqStep(void)
{
    s32 frame;
    s32 limit;

    if (gEffectShakeSequenceRunning != 0) {
        limit = gEffectShakeSequence.duration;
        if ((gEffectShakeSequenceFrame < limit) || (limit == 0)) {
            frame = gEffectShakeSequenceFrame;
            mdlEffectApplyShakeEnvelope(&gEffectShakeSequence, frame);
        } else {
            FUN_00347f80();
            gEffectShakeSequenceRunning = 0;
        }
        gEffectShakeSequenceFrame = gEffectShakeSequenceFrame + 1;
    }
}


// FUN_00350190
u32 FUN_00350190(void)
{
    u32 duration;
    u32 selector;
    u32 value;

    duration = scrGetIntPara(0);
    selector = scrGetIntPara(1);
    gEffectShakeSequence.duration = duration;
    gEffectShakeSequence.amplitude = selector;
    gEffectShakeSequence.fadeIn = 0;
    gEffectShakeSequence.fadeOut = 0;
    gEffectShakeSequenceFrame = 0;
    value = 1;
    gEffectShakeSequenceRunning = value;
    return value;
}


// FUN_00350200


u32 FUN_00350200(void)


{

  FUN_00347f80();

  gEffectShakeSequenceRunning = 0;

  return 1;

}


// FUN_00350230
u32 FUN_00350230(u32 object)
{
    MdlEffectGlowWork *work;
    EffGeometryBlock *model;
    u32 *colors;
    u32 value;
    MdlEffectSpawnSource *source;

    source = (MdlEffectSpawnSource *)object;
    work = (MdlEffectGlowWork *)RwMalloc(sizeof(MdlEffectGlowWork), 0x40000);
    memset(work, 0, sizeof(MdlEffectGlowWork));
    work->packedColor = 0xffffffff;
    if (object == 0) {
        return (u32)work;
    }
    work->kind = source->kind;
    memcpy(&work->params, (void *)mdlEffectResolveRelPtrA(object), sizeof(work->params));
    model = FUN_003233a0(1, 2, 4, kEffectQuadIndicesZOrder, 0x4c);
    work->geometry = model;
    model->kind &= 0xfffb;
    colors = (u32*)work->geometry->atomic->geometry->preLitLum;
    colors[0] = 0xffffffff;
    colors[1] = 0xffffffff;
    colors[2] = 0xffffffff;
    colors[3] = 0xffffffff;
    value = mdlEffectResolveRelPtrB(object);
    if (value != 0) {
        switch (source->argument) {
        case 1:
            GeometryBlockSetTextureFromHandle(work->geometry, value);
            break;
        case 2:
            work->tracks = FUN_00322530(value);
            break;
        case 4:
            RpMaterialSetTexture((RpMaterial *)work->geometry->material, FUN_003210a0(*(u16 *)value));
            break;
        case 7:
            work->tlp = FUN_00322dc0((u32 *)value);
            break;
        }
    }
    return (u32)work;
}


// FUN_003503E0
void mdlEffectScreenSpriteRelease(int sprite)
{
    s32 handle;

    handle = ((MdlEffectGlowWork *)sprite)->tlp;
    if (handle != 0) {
        FUN_00322f20(handle);
    }
    handle = ((MdlEffectGlowWork *)sprite)->tracks;
    if (handle != 0) {
        FUN_00322660(handle);
    }
    GeometryBlockDestroy(((MdlEffectGlowWork *)sprite)->geometry);
    RwFree((void *)sprite);
}

// FUN_00350450
void *mdlEffectCloneHelperInstance(void *opaqueSource) {
    MdlEffectGlowWork *source = opaqueSource;
    EffGeometryBlock *geometry;
    MdlEffectGlowWork *clone;
    EffGeometryBlock *geometryBlock;
    u8 *colors;

    clone = (MdlEffectGlowWork *)FUN_00350230((u32)NULL);
    clone->kind = source->kind;
    memcpy(&clone->params, &source->params, sizeof(clone->params));
    geometry = source->geometry;
    if (geometry != 0) {
        geometryBlock = GeometryCloneBlock(geometry);
        clone->geometry = geometryBlock;
        colors = (u8 *)geometryBlock->atomic->geometry->preLitLum;
        ((s32 *)colors)[0] = -1;
        ((s32 *)colors)[1] = -1;
        ((s32 *)colors)[2] = -1;
        ((s32 *)colors)[3] = -1;
    }
    mdlEffectScreenSpriteCopyResource((int)clone, (int)source);
    return clone;
}

// FUN_00350500
void mdlEffectScreenSpriteCopyResource(int destination, int source)
{
    MdlEffectGlowWork *destinationFields = (MdlEffectGlowWork *)(destination);
    MdlEffectGlowWork *sourceFields = (MdlEffectGlowWork *)(source);
    s32 previousTracks;
    s32 previousTlp;

    if (((MdlEffectGlowWork *)(source))->tracks != 0) {
        previousTracks = ((MdlEffectGlowWork *)(destination))->tracks;
        if (previousTracks != 0) {
            FUN_00322660((int)previousTracks);
        }
        destinationFields->tracks = (s32)FUN_003225d0((int *)(sourceFields->tracks));
        return;
    }
    if (((MdlEffectGlowWork *)(source))->tlp != 0) {
        previousTlp = ((MdlEffectGlowWork *)(destination))->tlp;
        if (previousTlp != 0) {
            FUN_00322f20((int)previousTlp);
        }
        destinationFields->tlp = (s32)FUN_00322fb0((u32)(sourceFields->tlp));
    }
}


// FUN_003505A0
void mdlEffectResetHelperAge(u8 *instance)
{
    ((MdlEffectGlowWork *)instance)->age = 0;
}
// FUN_003505B0
void mdlEffectIncrementHelperAge(u8 *instance)
{
    ((MdlEffectGlowWork *)instance)->age = ((MdlEffectGlowWork *)instance)->age + 1;
}


/* Update one glow quad (a screen-space sprite): the sprite update's colour, key and texture sampling, the same
 * quad rebuild in two dimensions, then the corners are projected through the main camera and the block is drawn on
 * layer 5. The projection block is the P4 twin's (mdlEffectUpdateScreenSprite): its own block of locals declared near, far, x offset, depth,
 * half width, half height, z, y offset, counter; the offsets are converted in x-then-y order before the depth and `z = 1.0f + depth` is
 * its own local set after the counter (was 9 edits: the y offset converted first, the depth temporaries and the offset registers swapped).
 * The corner loop walks a vertex pointer advanced at the end of the body, the quad body is the sprite update's (shared products, recomputed
 * sumH, own geometry local), the camera matrix comes from a local (a call in the argument order of retail), the rotation is sampled and then
 * biased in two statements, and `opt_loop_invariants on` hoists the constants. */
#pragma push
/* measured: EffSpriteUpdate-style quad; retail hoists the projection constants and the offset conversions out of the corner loop. */
#pragma opt_loop_invariants on
// FUN_003505D0
void mdlEffectUpdateScreenSprite(u8 *instance)
{
    RwRGBA tint;
    u32 parentColor;
    f32 right;
    u32 sampleColor;
    f32 sineLeft;
    u32 sampledColor;
    EffTextureInfo info;
    f32 bottom;
    MdlEffectTrackOutput track;
    MdlEffectFrameResult frameResult;
    MdlEffectGlowWork *glow = (MdlEffectGlowWork *)instance;
    MdlEffectSpriteQuad quad;
    s32 age;
    s32 duration;
    EffGeometryBlock *model;
    RwV3d *vertices;
    f32 *texCoords;
    f32 scale;
    f32 left;
    f32 cosine;
    f32 sine;
    f32 sumH;
    f32 sumV;
    f32 diffH;
    f32 diffV;
    f32 sineTop;
    f32 cosineTop;
    f32 cosineLeft;
    f32 top;
    f32 cosineBottom;
    f32 sumH2;
    f32 inverseWidth;
    f32 inverseHeight;
    RwV2d *viewWindow;
    RwFrame *cameraFrame;
    f32 rotation;
    u32 corner;
    RwV3d *vertex;
    RwMatrix *cameraMatrix;
    u16 layer;

    duration = glow->params.duration;
    age = glow->age;
    model = glow->geometry;
    if (age != 0 && age < duration) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&glow->params.tint.color, (u8 *)&glow->params.tint.opacity, age, duration);
        parentColor = glow->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0(parentColor, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0(sampleColor, 0.003921569f);
        effectVuMultiply10By11();
        *(u32 *)&tint = effectVuPackColorViaSlotV0();
        if (tint.a != 255) {
            model->material->color = tint;
        } else {
            tint.a = 254;
            model->material->color = tint;
            tint.a = 255;
        }
        scale = mdlEffectSampleScalarKeys((u8 *)&glow->params.size, age, duration) / 100.0f;
        rotation = mdlEffectSampleScalarKeys((u8 *)&glow->params.rotation, age, duration);
        rotation = rotation + gPI;
        if (glow->tracks != 0) {
            f32 scaleU;
            f32 scaleV;

            mdlEffectWrapTrackFrames(glow->tracks, age);
            mdlEffectEvalSubPose(glow->tracks, &track);
            scaleU = 16.0f * track.textureWidth;
            scaleV = 16.0f * track.textureHeight;
            quad.uv[2] = (u16)(track.u0 * scaleU);
            quad.uv[3] = (u16)(track.v0 * scaleV);
            quad.uv[0] = (u16)(track.u1 * scaleU);
            quad.uv[1] = (u16)(track.v0 * scaleV);
            quad.uv[6] = (u16)(track.u1 * scaleU);
            quad.uv[7] = (u16)(track.v1 * scaleV);
            quad.uv[4] = (u16)(track.u0 * scaleU);
            quad.uv[5] = (u16)(track.v1 * scaleV);
            quad.left = track.left;
            quad.top = track.top;
            quad.right = track.right;
            quad.bottom = track.bottom;
            quad.width = (u32)track.textureWidth;
            quad.height = (u32)track.textureHeight;
            rotation += track.value;
            RpMaterialSetTexture(model->material, track.texture);
        } else if (glow->tlp != 0) {
            s32 width;
            s32 height;

            FUN_00322fd0(glow->tlp, age, &frameResult);
            width = (s32)(16.0f * frameResult.width);
            height = (s32)(16.0f * frameResult.height);
            quad.uv[2] = 0;
            quad.uv[3] = 0;
            quad.uv[0] = width;
            quad.uv[1] = 0;
            quad.uv[6] = width;
            quad.uv[7] = height;
            quad.uv[4] = 0;
            quad.uv[5] = height;
            width = (s32)((f32)width * frameResult.alpha);
            height = (s32)((f32)height * frameResult.scale);
            quad.left = 0.0f;
            quad.top = 0.0f;
            quad.right = (f32)(width >> 5);
            quad.bottom = (f32)(height >> 5);
            quad.width = (u32)frameResult.width;
            quad.height = (u32)frameResult.height;
            RpMaterialSetTexture(model->material, frameResult.frame);
        } else {
            s32 width;
            s32 height;

            GeometryBlockGetTextureInfo(model, &info);
            width = info.width << 4;
            height = info.height << 4;
            quad.uv[2] = 0;
            quad.uv[3] = 0;
            quad.uv[0] = width;
            quad.uv[1] = 0;
            quad.uv[6] = width;
            quad.uv[7] = height;
            quad.uv[4] = 0;
            quad.uv[5] = height;
            quad.left = 0.0f;
            quad.top = 0.0f;
            quad.right = (f32)width;
            quad.bottom = (f32)height;
            quad.width = info.width;
            quad.height = info.height;
        }
        RpGeometryLock(model->atomic->geometry, 0xFF2);
        vertices = model->atomic->geometry->morphTarget->verts;
        texCoords = (f32 *)model->atomic->geometry->texCoords[0];
        left = quad.left * scale;
        top = quad.top * scale;
        right = quad.right * scale;
        bottom = quad.bottom * scale;
        cosine = cosf(rotation);
        sine = sinf(rotation);
        sumH = left + right;
        sumV = top + bottom;
        sineTop = sumV * sine;
        cosineTop = sumH * cosine;
        vertices[0].x = cosineTop - sineTop;
        cosineLeft = sumV * cosine;
        vertices[0].y = 0.0f + cosineLeft + sumH * sine;
        diffH = left - right;
        sineLeft = diffH * cosine;
        vertices[1].x = sineLeft - sineTop;
        sineTop = diffH * sine;
        vertices[1].y = sineTop + cosineLeft;
        diffV = top - bottom;
        cosineLeft = diffV * sine;
        vertices[3].x = sineLeft - cosineLeft;
        cosineBottom = diffV * cosine;
        vertices[3].y = sineTop + cosineBottom;
        vertices[2].x = cosineTop - cosineLeft;
        sumH2 = left + right;
        vertices[2].y = 0.0f + cosineBottom + sumH2 * sine;
        inverseWidth = 1.0f / (f32)(u32)(quad.width << 4);
        inverseHeight = 1.0f / (f32)(u32)(quad.height << 4);
        texCoords[2] = (f32)(u32)quad.uv[0] * inverseWidth;
        texCoords[3] = (f32)(u32)quad.uv[1] * inverseHeight;
        texCoords[0] = (f32)(u32)quad.uv[2] * inverseWidth;
        texCoords[1] = (f32)(u32)quad.uv[3] * inverseHeight;
        texCoords[6] = (f32)(u32)quad.uv[6] * inverseWidth;
        texCoords[7] = (f32)(u32)quad.uv[7] * inverseHeight;
        texCoords[4] = (f32)(u32)quad.uv[4] * inverseWidth;
        texCoords[5] = (f32)(u32)quad.uv[5] * inverseHeight;
        {
            RwV2d *camera;
            f32 nearZ;
            f32 farZ;
            f32 offsetX;
            f32 depth;
            f32 halfW;
            f32 halfH;
            f32 z;
            f32 offsetY;
            u32 i;

            camera = &kwlnGetMainCamera()->viewWindow;
            nearZ = kwlnGetMainCamera()->nearPlane;
            farZ = kwlnGetMainCamera()->farPlane;
            offsetX = (f32)glow->params.offsetX;
            offsetY = (f32)glow->params.offsetY;
            depth = (-65535.0f * nearZ * farZ) / (-65535.0f * farZ - -31.0f * (farZ - nearZ));
            halfW = 2.0f * (camera->x * depth);
            halfH = 2.0f * (camera->y * depth);
            vertex = vertices;
            i = 0;
            z = 1.0f + depth;
            for (; i < 4; i++) {
                vertex->x = halfW * (0.5f + -(vertex->x + offsetX) / 640.0f);
                vertex->y = halfH * (0.5f + -(vertex->y + offsetY) / 448.0f);
                vertex->z = z;
                vertex++;
            }
        }
        {
            EffGeometryBlock *owner = glow->geometry;
            RpGeometry *geometry = owner->atomic->geometry;

            RpGeometryUnlock(geometry);
            if (owner->kind & 4) {
                geometry->lockedSinceLastInst |= 1;
            }
        }
        cameraMatrix = &((RwFrame *)kwlnGetMainCamera()->object.object.parent)->modelling;
        RwFrameTransform(model->frame, cameraMatrix, rwCOMBINEREPLACE);
        model->kind &= ~1;
        layer = kwlnGetDrawLayer();
        kwlnSetDrawLayer(5);
        FldBootChain_Start(model, glow->params.tint.opacity.resourceId.half[0]);
        kwlnSetDrawLayer(layer);
    }
}
#pragma pop


// Reconstructed camera-fade full-screen-quad draw; obj 1068B/1072B window (99%).
// The retail frame, seven-call census, unsigned dimension/alpha conversions,
// and all four packed vertex records now match. Residual is 16 words: one
// commutative FPU operand-order floor and relocation-masked global loads.
// Camera typing and DAT_00960090/DAT_009600a0/DAT_0096008c_abs caching follow
// the sibling FUN_00351290 implementation.
/* Retail contains this float-to-unsigned expansion: deleting it leaves the
   function UNDERSIZED at 1008/1072 and nd11 -> nd566, so the conversion is
   real code, not fabrication. No plain (u32) cast reproduces it -- four
   spellings were measured on fcl_misc 003C9000 and all fold to the short
   signed path. Retained until the honest source form is found - measured W176. */
// FUN_00351250
void mdlEffectAdvanceHelper(u8 *instance)
{
    ((MdlEffectGlowWork *)instance)->age = ((MdlEffectGlowWork *)instance)->age + 1;
    mdlEffectUpdateScreenSprite(instance);
}


// FUN_00351280
void mdlEffectStoreWord(u32 *instance, u32 value)
{
  *instance = value;
}


// FUN_00351290
s32 FUN_00351290(MdlEffectCameraTexture *texture)
{
    MdlEffectScreenVertex vertices[4];
    RwRaster *raster;
    f32 textureWidth;
    f32 textureHeight;
    f32 reciprocalFarPlane;
    f32 screenDepth;

    if (RwCameraBeginUpdate(texture->camera) == 0) {
        return 0;
    }
    raster = (RwRaster *)FUN_004e3630();
    textureWidth = 640.0f / (f32)raster->width;
    textureHeight = 448.0f / (f32)raster->height;
    RpSkyRenderStateSet(2, (void*)0x2024);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (0));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (0));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (0));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (2));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (1));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ((int)raster));
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, (3));
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, (3));
    screenDepth = RwIm2DGetFarScreenZ();
    reciprocalFarPlane = 1.0f / texture->camera->farPlane;
    vertices[0].x = 0.0f;
    vertices[0].y = 0.0f;
    vertices[0].z = screenDepth;
    vertices[0].red = 255.0f;
    vertices[0].green = 255.0f;
    vertices[0].blue = 255.0f;
    vertices[0].alpha = 255.0f;
    vertices[0].reciprocalDepth = reciprocalFarPlane;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].x = 0.0f;
    vertices[1].y = 256.0f;
    vertices[1].z = screenDepth;
    vertices[1].red = 255.0f;
    vertices[1].green = 255.0f;
    vertices[1].blue = 255.0f;
    vertices[1].alpha = 255.0f;
    vertices[1].reciprocalDepth = reciprocalFarPlane;
    vertices[1].u = 0.0f;
    vertices[1].v = textureHeight;
    vertices[2].x = 512.0f;
    vertices[2].y = 0.0f;
    vertices[2].z = screenDepth;
    vertices[2].red = 255.0f;
    vertices[2].green = 255.0f;
    vertices[2].blue = 255.0f;
    vertices[2].alpha = 255.0f;
    vertices[2].reciprocalDepth = reciprocalFarPlane;
    vertices[2].u = textureWidth;
    vertices[2].v = 0.0f;
    vertices[3].x = 512.0f;
    vertices[3].y = 256.0f;
    vertices[3].z = screenDepth;
    vertices[3].red = 255.0f;
    vertices[3].green = 255.0f;
    vertices[3].blue = 255.0f;
    vertices[3].alpha = 255.0f;
    vertices[3].reciprocalDepth = reciprocalFarPlane;
    vertices[3].u = textureWidth;
    vertices[3].v = textureHeight;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)(vertices), 4);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (0));
    RwCameraEndUpdate(texture->camera);
    return 1;
}


static inline f32 mdlEffectMulFirst(f32 lhs, f32 rhs)
{
  return lhs * rhs;
}

// W421 row classification: nd5, object 1068/1072 (rate 0.004673); first
// reloc-masked difference +0xf8 is mfc1 $v0,$f0 vs mfc1 $v1,$f0, followed
// by the corresponding alpha-mask register colouring.
// FUN_00351510
void FUN_00351510(MdlEffectCameraTexture *overlay)
{
  RwCamera* camera;
  f32 heightF;
  f32 widthF;
  f32 ratio;
  u32 alpha;
  u32 textureHandle;
  f32 recipFov;
  f32 zScale;
  MdlEffectScreenVertex vertices[4];

  camera = (RwCamera *)FUN_00198590();
  if (RwCameraBeginUpdate(camera) != 0) {
    heightF = (f32)(u32)overlay->elapsed;
    widthF = (f32)(u32)overlay->duration;
    ratio = heightF / widthF;
    ratio = 1.0f - ratio;
    ratio = mdlEffectMulFirst(255.0f, ratio);
    alpha = (u8)ratio;

    textureHandle = (u32)overlay->camera->frameBuffer;

    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);

    RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, textureHandle);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, 3);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, 3);

    zScale = RwIm2DGetFarScreenZ();
    camera = (RwCamera *)FUN_00198590();
    recipFov = 1.0f / camera->farPlane;

    vertices[0].x = 0.0f;
    vertices[0].y = 0.0f;
    vertices[0].z = zScale;
    vertices[0].red = 255.0f;
    vertices[0].green = 255.0f;
    vertices[0].blue = 255.0f;
    vertices[0].alpha = (f32)alpha;
    vertices[0].reciprocalDepth = recipFov;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;

    vertices[1].x = 0.0f;
    vertices[1].y = 448.0f;
    vertices[1].z = zScale;
    vertices[1].red = 255.0f;
    vertices[1].green = 255.0f;
    vertices[1].blue = 255.0f;
    vertices[1].alpha = (f32)alpha;
    vertices[1].reciprocalDepth = recipFov;
    vertices[1].u = 0.0f;
    vertices[1].v = 1.0f;

    vertices[2].x = 640.0f;
    vertices[2].y = 0.0f;
    vertices[2].z = zScale;
    vertices[2].red = 255.0f;
    vertices[2].green = 255.0f;
    vertices[2].blue = 255.0f;
    vertices[2].alpha = (f32)alpha;
    vertices[2].reciprocalDepth = recipFov;
    vertices[2].u = 1.0f;
    vertices[2].v = 0.0f;

    vertices[3].x = 640.0f;
    vertices[3].y = 448.0f;
    vertices[3].z = zScale;
    vertices[3].red = 255.0f;
    vertices[3].green = 255.0f;
    vertices[3].blue = 255.0f;
    vertices[3].alpha = (f32)alpha;
    vertices[3].reciprocalDepth = recipFov;
    vertices[3].u = 1.0f;
    vertices[3].v = 1.0f;

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)vertices, 4);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);

    camera = (RwCamera *)FUN_00198590();
    RwCameraEndUpdate(camera);
  }
  return;
}


// FUN_00351940
void mdlEffectReleaseCameraTexture(MdlEffectCameraTexture *texture)
{
    RwCamera *camera = texture->camera;
    RwFrame *frame;
    RwRaster *depthRaster;

    if (camera != NULL) {
        frame = (RwFrame *)camera->object.object.parent;
        if (frame != NULL) {
            func_004d1840(camera, NULL);
            FUN_004caf80(frame);
        }
        depthRaster = texture->camera->zBuffer;
        if (depthRaster != NULL) {
            texture->camera->zBuffer = NULL;
            func_004cde90(depthRaster);
        }
        if (texture->camera->frameBuffer != NULL) {
            texture->camera->frameBuffer = NULL;
        }
        func_004ca030(texture->camera);
        texture->camera = NULL;
    }
    if (texture->raster != 0) {
        FUN_004f1780((int *)texture->raster, 0);
        func_004cde90(texture->raster);
        texture->raster = 0;
    }
}
// FUN_00351A10
void* mdlEffectUpdateCrossfadeTask(KwlnTask *task)
{
    MdlEffectCameraTexture *overlay = task->workData;
    RwFrame *frame;

    switch (overlay->phase) {
    case 0:
        return NULL;
    case 1:
        overlay->camera = func_004ca090();
        if (overlay->camera == NULL) {
            return NULL;
        }
        frame = func_004caf10();
        func_004d1840(overlay->camera, frame);
        if (overlay->camera->object.object.parent == NULL) {
            return NULL;
        }
        overlay->raster = RwRasterCreate(0x200, 0x100, 0x10, 0x185);
        if (overlay->raster == NULL) {
            return NULL;
        }
        FUN_004f1780((int *)overlay->raster, 1);
        RwCameraSetProjectionType(overlay->camera, rwPARALLEL);
        overlay->camera->frameBuffer = overlay->raster;
        overlay->elapsed = 0;
        /* fall through */
    case 2:
        if (!FUN_00351290(overlay)) {
            return NULL;
        }
        overlay->phase = 3;
        /* fall through */
    case 3:
        FUN_00351510(overlay);
        if (++overlay->elapsed >= overlay->duration) {
            overlay->phase = 4;
        }
        break;
    case 4:
        mdlEffectReleaseCameraTexture(overlay);
        overlay->phase = 0;
        break;
    }
    return NULL;
}


// FUN_00351BB0
u32 FUN_00351bb0(u16 slot)
{
    MdlEffectCameraTexture *state;
    u32 started;
    int task;

    task = FUN_00195340((int)"effect_crossfade");
    if (task == 0) {
        started = 0;
    } else {
        state = ((KwlnTask *)task)->workData;
        if (state->phase != 0) {
            started = 0;
        } else {
            started = 1;
            state->phase = 1;
            state->duration = slot;
        }
    }
    return started;
}


// FUN_00351C20
void mdlEffectCreateCrossfadeTask(void)
{
    MdlEffectCameraTexture *overlay;

    overlay = RwMalloc(sizeof(*overlay), 0x40000);
    memset(overlay, 0, sizeof(*overlay));
    overlay->phase = 0;
    kwlnTaskCreate(NULL, "effect_crossfade", 0x1059, mdlEffectUpdateCrossfadeTask, NULL, overlay);
}


// FUN_00351CA0
void FUN_00351ca0(int *object)
{
    MdlEffectTintOwner *owner;
    MdlEffectTintRecord *record;
    RpMaterial *entry;

    owner = ((MdlEffectTintHolder *)object)->owner;
    record = owner->record;
    if (gEffectTint.a != 0xff) {
        entry = record->entry;
        entry->color = gEffectTint;
    } else {
        gEffectTint.a = 0xfe;
        entry = record->entry;
        entry->color = gEffectTint;
        gEffectTint.a = 0xff;
    }
}


typedef struct FlashRandomParticle {
    u16 angle;
    u8 alpha;
    u8 pad03;
    f32 scale;
} FlashRandomParticle;

typedef struct FlashRandomStateBlock {
    FlashRandomParticle *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 reserved[4];
} FlashRandomStateBlock;

typedef struct FlashRandomAllocation {
    FlashRandomStateBlock header;
    FlashRandomParticle particles[];
} FlashRandomAllocation;

typedef struct FlashGradientPrelight {
    u32 nearEdgeA, nearCenter, nearEdgeB;
    u32 farEdgeA, farCenter, farEdgeB;
} FlashGradientPrelight;

/* Propagation merges the header and live state views (nd 3); common
 * subexpression elimination merges the two independent RGB masks (nd 19). */
#pragma push
#pragma opt_propagation off
/* Removing this loses FUN_00351D20 (MATCH nd0 -> MISMATCH nd19) - measured. */
#pragma opt_common_subs off
// FUN_00351D20
FlashRandomStateBlock *FUN_00351d20(const MdlEffectGradientParams *params)
{
    u32 count;
    FlashRandomAllocation *allocation;
    FlashRandomStateBlock *header;
    FlashRandomStateBlock *state;
    EffGeometryBlock *geometry;
    u32 index;
    u32 colorA;
    u32 colorB;
    u32 maskedA;
    u32 maskedB;
    FlashGradientPrelight *row;

    count = params->count;
    allocation = RwMalloc(count * sizeof(*allocation->particles) + sizeof(*header), 0x40000);
    header = &allocation->header;
    state = header;
    header->particles = allocation->particles;
    header->allocation = allocation;
    geometry = FUN_003233a0((u16)count, 4, 6, kEffectGridIndices3x2, 0x48);
    state->geometry = geometry;
    geometry->kind &= ~1;
    count = params->count;
    row = (FlashGradientPrelight *)state->geometry->atomic->geometry->preLitLum;
    colorA = params->colorA;
    maskedA = colorA & 0xffffff;
    colorB = params->colorB;
    maskedB = colorB & 0xffffff;
    for (index = 0; index < count; index++, row++) {
        row->nearEdgeA = maskedA;
        row->nearCenter = colorA;
        row->nearEdgeB = maskedA;
        row->farEdgeA = maskedB;
        row->farCenter = colorB;
        row->farEdgeB = maskedB;
    }
    return state;
}
#pragma pop


// FUN_00351E20
void FUN_00351e20(u8 *input)
{
    GeometryBlockDestroy(((FlashBlock *)input)->geometry);
    RwFree(((FlashBlock *)input)->allocation);
}


typedef struct FlashRandomParams {
    EffectTintKeys tint;
    s32 duration; /* +0x34 */
    u32 count;
    u8 pad3C[0x10];
    u32 interval;
    u8 pad50[0xC];
    f32 widthSide; /* +0x5C: scaled by the first row's alpha */
    f32 widthCentre; /* +0x60 */
    f32 opacity;
    u8 layerFlag; /* +0x68 */
    u8 pad69[0x13];
    u8 projection; /* +0x7C: 0 projects the effect position, 1 uses the fixed screen point */
    u8 pad7D;
    s16 screenX; /* +0x7E */
    s16 screenY; /* +0x80 */
    u8 pad82[2];
    f32 minScale;
    f32 scatter;
} FlashRandomParams;
typedef struct FlashRandomState {
    u8 pad00[0x10];
    s32 packedColor;
    s32 age;
    u8 pad18[4];
    FlashRandomStateBlock *block;
    const FlashRandomParams *params;
} FlashRandomState;

// FUN_00351E70
void FlashRefreshRandomRows(FlashRandomState *state)
{
    FlashRandomStateBlock *block;
    const FlashRandomParams *params;
    u32 count;
    s32 age;
    s32 duration;

    block = state->block;
    params = state->params;
    count = params->count;
    age = state->age;
    duration = params->duration;
    if (age <= duration || duration == 0) {
        if ((u32)age % params->interval == 0) {
            f32 scatter;
            f32 opacity;
            f32 minScale;
            FlashRandomParticle *row;
            u32 index;
            f32 opacityBase;
            f32 scatterBase;
            f32 scaleRange;
            f32 sample;

            minScale = params->minScale / 100.0f;
            scatter = params->scatter;
            opacity = params->opacity;
            row = block->particles;
            index = 0;
            opacityBase = 1.0f - opacity;
            scatterBase = 1.0f - scatter;
            scaleRange = 1.0f - minScale;
            for (; index < count; index++, row++) {
                sample = effMiscRandFloat(NULL);
                row->angle = (u16)mdlMulFirst(65535.0f, sample);
                sample = effMiscRandFloat(NULL);
                row->alpha = (u8)((opacity * sample + opacityBase + 0.0f) * 255.0f);
                sample = effMiscRandFloat(NULL);
                row->scale = scaleRange * (1.0f - (scatter * sample + scatterBase + 0.0f)) + minScale + 0.0f;
            }
        }
        state->age++;
    }
}


/* Draw the gradient flash's rows as camera-facing six-vertex strips: the packed colour is the effect colour times the sampled key colour (alpha 0xFF is stored as 0xFE while
 * the material is set), the four view-space corners and the centre are built from the camera near plane, the pivot comes from the projected effect position or the
 * fixed screen point, and every row blends an edge point by its angle, scales it about the pivot by its scale and widens the segment along the cross product with
 * the up vector. Measured: `opt_loop_invariants on` hoists the nine scratch-vector addresses (four spill as quads) and the row count; `opt_propagation off` keeps
 * the angle fraction and `length * fraction` ahead of the normalisation; the layer test is a switch (retail `beqz; b` shape); the projected products are locals
 * computed before the constants; the transform takes its matrix through a local (retail sets the third argument first); local declaration order from a shuffle
 * (nd 140 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
// FUN_003520A0
void FUN_003520a0(FlashRandomState *state)
{
    f32 sideWidth;
    RwRGBA tint;
    f32 centreWidth;
    f32 length;
    u32 combined;
    FlashRandomStateBlock *block;
    const FlashRandomParams *params;
    FlashRandomParticle *row;
    f32 normalization;
    f32 amount;
    u32 parentColor;
    u32 frame;
    u32 sampleColor;
    f32 fraction;
    f32 nearPlane;
    EffectVuVector offset;
    u32 sampledColor;
    f32 alpha;
    u32 index;
    EffectVuVector corners[5];
    u16 layer;
    RwV2d *viewWindow;
    EffectVuVector viewPoint;
    u32 lastFrame;
    EffGeometryBlock *geometryBlock;
    u32 count;
    RwV3d *vertices;

    block = state->block;
    params = state->params;
    geometryBlock = block->geometry;
    frame = state->age;
    lastFrame = params->duration;
    if (lastFrame >= frame || lastFrame == 0) {
        sampledColor = mdlEffectSamplePackedColor((u8 *)&params->tint.color, (u8 *)&params->tint.opacity, frame, lastFrame);
        parentColor = state->packedColor;
        EFFECT_VU_UNPACK_SCALED_V0_LOADING(parentColor, normalization, 0.003921569f);
        effectVuCopy10To11();
        sampleColor = sampledColor;
        EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(sampleColor, normalization);
        effectVuMultiply10By11();
        combined = effectVuPackColorViaSlotV1();
        *(u32 *)&tint = combined;
        if (tint.a != 0xff) {
            geometryBlock->material->color = tint;
        } else {
            tint.a = 0xfe;
            geometryBlock->material->color = tint;
            tint.a = 0xff;
        }
        if (geometryBlock->material->color.a != 0) {
            f32 vx;
            f32 vy;

            viewWindow = &kwlnGetMainCamera()->viewWindow;
            nearPlane = kwlnGetMainCamera()->nearPlane;
            vx = viewWindow->x * nearPlane;
            vy = viewWindow->y * nearPlane;
            corners[0].lane[0] = -vx;
            corners[0].lane[1] = -vy;
            corners[0].lane[2] = nearPlane;
            corners[1].lane[0] = vx;
            corners[1].lane[1] = -vy;
            corners[1].lane[2] = nearPlane;
            corners[2].lane[0] = vx;
            corners[2].lane[1] = vy;
            corners[2].lane[2] = nearPlane;
            corners[3].lane[0] = -vx;
            corners[3].lane[1] = vy;
            corners[3].lane[2] = nearPlane;
            corners[4].lane[0] = 0.0f;
            corners[4].lane[1] = 0.0f;
            corners[4].lane[2] = nearPlane;
            switch (params->projection) {
            case 0:
                {
                    RwMatrix *view = &kwlnGetMainCamera()->viewMatrix;

                    RwV3dTransformPoint((RwV3d *)&viewPoint, (RwV3d *)state, view);
                }
                {
                    f32 projectedX = viewWindow->x * viewPoint.lane[2];
                    f32 projectedY = viewWindow->y * viewPoint.lane[2];

                    offset.lane[0] = 2.0f * -projectedX * ((viewPoint.lane[0] / viewPoint.lane[2]) - 0.5f);
                    offset.lane[1] = 2.0f * -projectedY * ((viewPoint.lane[1] / viewPoint.lane[2]) - 0.5f);
                }
                offset.lane[2] = viewPoint.lane[2];
                break;
            case 1: {
                f32 depth = 300.0f * nearPlane;
                f32 projectedX = viewWindow->x * depth;
                f32 projectedY = viewWindow->y * depth;

                offset.lane[0] = 2.0f * -projectedX * (((f32)params->screenX / 640.0f) - 0.5f);
                offset.lane[1] = 2.0f * -projectedY * (((f32)params->screenY / 448.0f) - 0.5f);
                offset.lane[2] = depth;
                break;
            }
            }
            row = block->particles;
            count = params->count;
            RpGeometryLock(geometryBlock->atomic->geometry, 2);
            vertices = geometryBlock->atomic->geometry->morphTarget->verts;
            alpha = (f32)(u32)row->alpha / 255.0f;
            sideWidth = params->widthSide * alpha;
            centreWidth = params->widthCentre * alpha;
            for (index = 0; index < count; index++, row++, vertices += 6) {
                effectVuLoad10(&corners[index & 3]);
                effectVuLoad11(&corners[(index + 1) & 3]);
                EFFECT_VU_SUB_LENGTH3_V0(length);
                fraction = (f32)(u32)row->angle / 65535.0f;
                amount = length * fraction;
                spawnVuNormalize10();
                effectVuScale10(amount);
                spawnVuAdd10();
                __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf12");
                effectVuLoad11(&offset);
                __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                effectVuScale10(row->scale);
                spawnVuAdd10();
                effectVuStore10(&viewPoint);
                __asm__ volatile("vmove.xyzw $vf10, $vf12" : : : "$vf10");
                effectVuLoad11(&corners[4]);
                __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
                spawnVuNormalize10();
                effectVuLoad11(&gEffectVuAxisZ);
                __asm__ volatile(
                    "vopmula.xyz $ACC, $vf10, $vf11\n"
                    "vopmsub.xyz $vf10, $vf11, $vf10\n" : : : "$vf10");
                __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf11");
                effectVuScale10(centreWidth);
                effectVuStore12(&gEffectVuResult);
                vertices[4].x = gEffectVuResult.lane[0];
                vertices[4].y = gEffectVuResult.lane[1];
                vertices[4].z = gEffectVuResult.lane[2];
                __asm__ volatile("vadd.xyzw $vf12, $vf12, $vf10" : : : "$vf12");
                effectVuStore12(&gEffectVuResult);
                vertices[3].x = gEffectVuResult.lane[0];
                vertices[3].y = gEffectVuResult.lane[1];
                vertices[3].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vsub.xyzw $vf12, $vf12, $vf10\n"
                    "vsub.xyzw $vf12, $vf12, $vf10\n" : : : "$vf12");
                effectVuStore12(&gEffectVuResult);
                vertices[5].x = gEffectVuResult.lane[0];
                vertices[5].y = gEffectVuResult.lane[1];
                vertices[5].z = gEffectVuResult.lane[2];
                __asm__ volatile("vmove.xyzw $vf10, $vf11" : : : "$vf10");
                effectVuLoad12(&viewPoint);
                effectVuScale10(sideWidth);
                effectVuStore12(&gEffectVuResult);
                vertices[1].x = gEffectVuResult.lane[0];
                vertices[1].y = gEffectVuResult.lane[1];
                vertices[1].z = gEffectVuResult.lane[2];
                __asm__ volatile("vadd.xyzw $vf12, $vf12, $vf10" : : : "$vf12");
                effectVuStore12(&gEffectVuResult);
                vertices[0].x = gEffectVuResult.lane[0];
                vertices[0].y = gEffectVuResult.lane[1];
                vertices[0].z = gEffectVuResult.lane[2];
                __asm__ volatile(
                    "vsub.xyzw $vf12, $vf12, $vf10\n"
                    "vsub.xyzw $vf12, $vf12, $vf10\n" : : : "$vf12");
                effectVuStore12(&gEffectVuResult);
                vertices[2].x = gEffectVuResult.lane[0];
                vertices[2].y = gEffectVuResult.lane[1];
                vertices[2].z = gEffectVuResult.lane[2];
            }
            {
                RpGeometry *geometry = geometryBlock->atomic->geometry;

                RpGeometryUnlock(geometry);
                if ((geometryBlock->kind & 4) != 0) {
                    geometry->lockedSinceLastInst |= 1;
                }
            }
            RwFrameTransform(geometryBlock->frame, RwFrameGetLTM((RwFrame *)kwlnGetMainCamera()->object.object.parent), rwCOMBINEREPLACE);
            layer = kwlnGetDrawLayer();
            switch (params->layerFlag) {
            case 0:
                kwlnSetDrawLayer(0);
                break;
            default:
                kwlnSetDrawLayer(2);
                break;
            }
            FldBootChain_Start(geometryBlock, params->tint.opacity.resourceId.half[0]);
            kwlnSetDrawLayer(layer);
        }
    }
}
#pragma pop


// FUN_00352800
u32 FUN_00352800(int object)
{
    u16 kind;
    u32 payload;
    u32 raw;
    int size;
    MdlEffectKindBlock20 *block;

    payload = mdlEffectResolveRelPtrA((int)(object));
    kind = ((MdlEffectScript *)object)->id;
    size = gEffLineNovaKinds[kind].allocationSize;
    raw = (u32)RwMalloc(size + sizeof(MdlEffectKindBlock20), 0x40000);
    block = (MdlEffectKindBlock20 *)raw;
    block->payload = (u8 *)(block + 1);
    block->unk14 = 0;
    block->kind = (u32)kind;
    block->mark = 0xffffffff;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    memcpy(block->payload, (void *)payload, size);
    payload = gEffLineNovaKinds[kind].create(payload);
    block->created = payload;
    gEffLineNovaKinds[kind].setup(raw);
    return raw;
}


// FUN_00352910
void FUN_00352910(u32 object)
{
    MdlEffectKind18 *effect;

    effect = (MdlEffectKind18 *)object;
    gEffLineNovaKinds[effect->kind].release(effect->payload);
    RwFree((void *)(object));
}


// FUN_00352980
u32 FUN_00352980(int object)
{
    u16 kind;
    u32 payload;
    u32 raw;
    int size;
    MdlEffectKindBlock20 *block;

    payload = ((MdlEffectKindSource20 *)object)->payload;
    kind = ((MdlEffectKindSource20 *)object)->kind;
    size = gEffLineNovaKinds[kind].allocationSize;
    raw = (u32)RwMalloc(size + sizeof(MdlEffectKindBlock20), 0x40000);
    block = (MdlEffectKindBlock20 *)raw;
    block->payload = (u8 *)(block + 1);
    block->unk14 = 0;
    block->kind = (u32)kind;
    block->mark = 0xffffffff;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    memcpy(block->payload, (void *)payload, size);
    payload = gEffLineNovaKinds[kind].create(payload);
    block->created = payload;
    gEffLineNovaKinds[kind].setup(raw);
    return raw;
}


// FUN_00352A80
void LineNovaInstanceStop(u8 *instance)
{
    gEffLineNovaKinds[((MdlEffectLineNovaInstance *)instance)->kind].setup(instance);
    ((MdlEffectLineNovaInstance *)instance)->age = 0;
}


// FUN_00352AD0
void LineNovaInstanceAdvance(void *instance) {
    gEffLineNovaKinds[((MdlEffectLineNovaInstance *)instance)->kind].advance(instance);
    ((MdlEffectLineNovaInstance *)instance)->age += 1;
}


// FUN_00352B30
void LineNovaInstanceUpdateIfActive(u8 *instance)
{
    if (((MdlEffectLineNovaInstance *)instance)->age > 0) {
        gEffLineNovaKinds[((MdlEffectLineNovaInstance *)instance)->kind].update(instance);
    }
}


// FUN_00352B80
void LineNovaInstanceAdvanceAndUpdate(int instance)
{
    MdlEffectLineNovaInstance *record = (MdlEffectLineNovaInstance *)instance;
    s32 age;

    gEffLineNovaKinds[record->kind].advance();
    age = record->age + 1;
    record->age = age;
    if (age > 0) {
        gEffLineNovaKinds[record->kind].update(instance);
    }
}

// FUN_00352C10
u_long128 ThunderSetFirstQuad(u_long128 *destination, u_long128 *source) {
    return *destination = *source;
}


// FUN_00352C20
void FUN_00352c20(void *object, s32 value) {
    ((BlurFilterNode *)object)->color = value;
}


// FUN_00352C30
void mdlSetFileStatePair(BtlUnit *first, BtlUnit *second)
{
    gEffectSelectedUnits[0] = first;
    gEffectSelectedUnits[1] = second;
}


// FUN_00352C50
void mdlSetFileStateTriple(BtlUnit *first, BtlUnit *second, BtlUnit *third)
{
    gEffectSelectedUnits[2] = first;
    gEffectSelectedUnits[3] = second;
    gEffectSelectedUnits[4] = third;
}


typedef struct BtlEplSelect
{
    u8 kind[2]; // 0x00: for reference slot n (gEffectSelectedUnits[n]) when unit->unkA2 matches it:
                //       0 rejects, 1 accepts only that entry, 2 accepts; other values fall through
    u8 mask;    // 0x02: bit n selects unit slot n + 2
    u8 all;     // 0x03: nonzero accepts every unit
} BtlEplSelect;

#pragma push
#pragma opt_loop_invariants on
/* Removing this loses FUN_00352C70 (MATCH nd0 -> MISMATCH nd106) - measured. */
#pragma opt_rebuildconditionals off
/* measured: loop-invariant hoisting keeps the table base and constant 1 above the scan loop as
 * retail; rebuilt conditionals must stay off for the retail branch shape. */
/* Return whether the unit matches the selection: all units, a masked explicit slot, or the anchor
 * group of the same kind. Kind 1 matches only the anchor itself and kind 2 matches every unit of
 * that kind. */
// FUN_00352C70
static s8 btlEplUnitIsSelected(BtlUnit *unit, BtlEplSelect *select)
{
    BtlUnit **table;
    BtlUnit *entry;
    s32 slot;
    s32 one;
    u32 bit;
    s32 result;

    if (select->all != 0) {
        return 1;
    }
    slot = 0;
    table = gEffectSelectedUnits;
    one = 1;
    while ((bit = slot & 0xFFFF) < 3U) {
        entry = table[2 + (u16)slot];
        if (entry == NULL) {
            break;
        }
        if ((select->mask & (one << bit)) && (entry == unit)) {
            return 1;
        }
        slot = (slot + 1) & 0xFFFF;
    }
    if ((gEffectSelectedUnits[0] != NULL) &&
        (unit->genus == gEffectSelectedUnits[0]->genus)) {
        switch (select->kind[0]) {
        case 0:
            return 0;
        case 1:
            if (gEffectSelectedUnits[0] == unit) {
                result = 1;
            } else {
                result = 0;
            }
            return result;
        case 2:
            return 1;
        }
    }
    if ((gEffectSelectedUnits[1] != NULL) &&
        (unit->genus == gEffectSelectedUnits[1]->genus)) {
        switch (select->kind[1]) {
        case 0:
            return 0;
        case 1:
            if (gEffectSelectedUnits[1] == unit) {
                result = 1;
            } else {
                result = 0;
            }
            return result;
        case 2:
            return 1;
        }
    }
    return 0;
}
#pragma pop

// FUN_00352E10
u32 FUN_00352e10(u32 unused, u16 mode, int source, int arg)
{
    u32 handle;
    u32 block;

    block = (u32)RwMalloc(4, 0x40000);
    if ((source != 0) && (mode == 3)) {
        handle = FUN_0034bdf0(source, arg);
        *(u32 *)block = handle;
    } else {
        *(u32 *)block = 0;
    }
    return block;
}


// FUN_00352EB0
u32 FUN_00352eb0(int source)
{
    u32 *params;
    u32 block;

    params = ((MdlEffectCloneSource *)source)->params;
    block = (u32)RwMalloc(4, 0x40000);
    if (*params != 0) {
        *(u32 *)block = FUN_0034bf10(*params);
    } else {
        *(u32 *)block = 0;
    }
    return block;
}


// FUN_00352F20
void FUN_00352f20(s32 *work) {
    if (*work != 0) {
        FUN_0034bef0((u8 *)(*work));
    }
    RwFree(work);
}


/* Common callback context prefix: every EPL updater reads count/target/params
 * at the same offsets. The complete allocation extends beyond this prefix. */
typedef struct BtlEplEffect {
    f32 position[3];       /* 0x00 */
    u8 pad0C[4];
    f32 rotation[4];       /* 0x10 */
    f32 scale;             /* 0x20 */
    u8 pad24[4];
    u32 count;             /* 0x28 */
    u8 pad2C[4];
    void *target;          /* 0x30: model handle or saved colors */
    u8 pad34[4];
    void *params;          /* 0x38: parameter type depends on callback */
} BtlEplEffect;


typedef struct BtlEplFade2Param
{
    u32 total;          // 0x00
    u16 fadeIn;         // 0x04
    u16 fadeOut;        // 0x06
    PackedRgba color[2]; // 0x08
} BtlEplFade2Param;

/* Normalize packed effect color channels into a four-component vector. */
static inline void btlEplColorToVector(RwRGBAReal *out, const BtlEplColor *rgba)
{
    out->r = (1.0f / 255.0f) * (f32)(u32)rgba->r;
    out->g = (1.0f / 255.0f) * (f32)(u32)rgba->g;
    out->b = (1.0f / 255.0f) * (f32)(u32)rgba->b;
    out->a = (1.0f / 255.0f) * (f32)(u32)rgba->a;
}

typedef struct BtlEplFadeParam {
    u32 total;          // 0x00
    u16 fadeIn;         // 0x04
    u16 fadeOut;        // 0x06
    PackedRgba color;   // 0x08
} BtlEplFadeParam;

typedef struct BtlEplUnitRgbaParam {
    BtlEplFadeParam fade; // 0x00
    BtlEplSelect select;  // 0x0C, read by btlEplUnitIsSelected
} BtlEplUnitRgbaParam;

typedef struct BtlEplUnitParam {
    BtlEplSelect select;   /* +0x00, read by btlEplUnitIsSelected */
    u8 pad04[8];
    BtlEplFadeParam fade;  /* +0x0C */
    f32 animationSpeed;    /* +0x18 */
    f32 scale;             /* +0x1C */
} BtlEplUnitParam;


/* The scene tint read as a normalised vector (the same conversion as btlEplColorToVector). */
static inline void btlEplTintToVector(RwRGBAReal *out, const RwRGBA *tint)
{
    out->r = (1.0f / 255.0f) * (f32)(u32)tint->r;
    out->g = (1.0f / 255.0f) * (f32)(u32)tint->g;
    out->b = (1.0f / 255.0f) * (f32)(u32)tint->b;
    out->a = (1.0f / 255.0f) * (f32)(u32)tint->a;
}

/* Fade a model-attached effect in and out and keep the selected battle units tinted and looking at it (the P4 twin btlEplStepUnitFadeInOut): the effect
 * model is placed like the unit placement effect, and on the first frame each selected unit that is updated by the battle switches to the look-at
 * rotation (a quaternion from a basis that looks from 10000 units above the effect towards the unit's sphere centre).
 * measured: nd 33 -> 0 with `opt_pulloutconstants off` (the 0.0f/1.0f constant chain keeps its retail order) and `inv` assigned at the top of each
 * colour case rather than at the top of the outer loop: both are hoisted out of the unit loops, and the hoist order puts the mode byte first as in
 * retail. `opt_dead_assignments off` is needed by the colour lanes (with the default setting the lanes are reordered, nd 745 / 185 edits: the colour
 * conversions sink into their single uses); the pragma is function-wide (a pragma inside the body is the last one seen). The 0.0f/1.0f are initialised
 * declarations (materialised at the first use, after the direction loads, as in retail). The look-at matrix is the unit-placement matrix (one
 * RwMatrix) and the direction reuses the scale vector (one RwV3d), both as in retail's stack layout. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
#pragma opt_pulloutconstants off
// FUN_00352F70
void FUN_00352f70(BtlEplEffect *effect)
{
    u32 count;
    BtlEplUnitParam *param;
    Model **model;
    u32 total;
    u8 mode;
    f32 scale;
    f32 inv;
    s32 hasPos;
    u32 i;
    BtlUnit *node;
    PackedRgba packed;
    RwV3d pos;
    RwV3d vec;
    RwMatrix matrix;
    RwV3d right;
    RwV3d up;
    RwV3d eye;
    RwV3d center;
    f32 zero = 0.0f;
    f32 one = 1.0f;

    model = effect->target;
    param = effect->params;
    count = effect->count;
    total = param->fade.total;
    if (total < count && total != 0) {
        return;
    }
    mode = 0;
    if (total != 0) {
        if (count <= param->fade.fadeIn) {
            if (param->fade.fadeIn > 0) {
                scale = (f32)count / (f32)param->fade.fadeIn;
            } else {
                scale = 1.0f;
            }
            mode = 1;
        } else if (count >= total - param->fade.fadeOut) {
            if (param->fade.fadeOut > 0) {
                scale = (f32)(total - count) / (f32)param->fade.fadeOut;
            } else {
                scale = 0.0f;
            }
            mode = 2;
        }
    }
    hasPos = 0;
    if (*model != NULL) {
        mdlEffectBuildBasisRows(&matrix, effect->rotation);
        mdl00318a70(*model, &matrix, rwCOMBINEREPLACE);
        vec.z = effect->scale * param->scale;
        vec.y = vec.z;
        vec.x = vec.z;
        mdlScale(*model, &vec, rwCOMBINEPOSTCONCAT);
        vec.x = effect->position[0];
        vec.y = effect->position[1];
        vec.z = effect->position[2];
        mdlTranslate(*model, &vec, rwCOMBINEPOSTCONCAT);
        mdlAnimSetSpeed(*model, 0, param->animationSpeed);
        mdl00317730(*model);
        if (func_00318ed0(*model, 0, &pos) != 0) {
            hasPos = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        for (node = gBtl->unitLists[i].head; node != NULL; node = node->next) {
            if (!btlEplUnitIsSelected(node, &param->select)) {
                continue;
            }
            if (count == 0 && (node->flags2 & BTLUNIT_FLAG2_UPDATE)) {
                node->mdl->unk_388 |= 3;
                node->mdl->unk_388 &= 0xFB;
                node->mdl->lookAtParamA = 0.15f;
                node->mdl->lookAtParamB = gFullTurnRadians;
                btlUnitGetSphereWorldCenter(node, &center);
                if (hasPos) {
                    eye = pos;
                } else {
                    eye.x = effect->position[0];
                    eye.y = effect->position[1];
                    eye.z = effect->position[2];
                }
                eye.y = eye.y + (f32)10000;
                matrix.pos = eye;
                vec.x = center.x - eye.x;
                vec.y = center.y - eye.y;
                vec.z = center.z - eye.z;
                RwV3dNormalize(&vec, &vec);
                matrix.at = vec;
                right.x = one * vec.z - zero * vec.y;
                right.y = zero * vec.x - zero * vec.z;
                right.z = zero * vec.y - one * vec.x;
                RwV3dNormalize(&right, &right);
                matrix.right = right;
                up.x = vec.y * right.z - vec.z * right.y;
                up.y = vec.z * right.x - vec.x * right.z;
                up.z = vec.x * right.y - vec.y * right.x;
                matrix.up = up;
                RtQuatConvertFromMatrix(&node->mdl->lookAtRotation, &matrix);
            }
            switch (mode) {
            case 0:
                if (count == 0) {
                    packed.word = param->fade.color.word;
                    btlEplColorToVector(&node->lightColor, &packed.rgba);
                }
                break;
            case 1:
                inv = 1.0f - scale;
                if (count == 0) {
                    node->startLightColor = node->lightColor;
                }
                packed.word = param->fade.color.word;
                {
                    RwRGBAReal color;
                    f32 a0, a1, a2, a3;
                    f32 b0, b1, b2, b3;

                    btlEplColorToVector(&color, &packed.rgba);
                    a0 = node->startLightColor.r * inv;
                    a1 = node->startLightColor.g * inv;
                    a2 = node->startLightColor.b * inv;
                    a3 = node->startLightColor.a * inv;
                    b0 = color.r * scale;
                    b1 = color.g * scale;
                    b2 = color.b * scale;
                    b3 = color.a;
                    node->lightColor.r = a0 + b0;
                    node->lightColor.g = a1 + b1;
                    node->lightColor.b = a2 + b2;
                    node->lightColor.a = a3 + b3 * scale;
                }
                break;
            case 2:
                inv = 1.0f - scale;
                if (count == total - param->fade.fadeOut) {
                    node->startLightColor = node->lightColor;
                }
                {
                    RwRGBAReal color;
                    f32 a0, a1, a2, a3;
                    f32 b0, b1, b2, b3;

                    btlEplTintToVector(&color, &gEffectTint);
                    a0 = color.r * inv;
                    a1 = color.g * inv;
                    a2 = color.b * inv;
                    a3 = color.a * inv;
                    b0 = node->startLightColor.r * scale;
                    b1 = node->startLightColor.g * scale;
                    b2 = node->startLightColor.b * scale;
                    b3 = node->startLightColor.a;
                    node->lightColor.r = a0 + b0;
                    node->lightColor.g = a1 + b1;
                    node->lightColor.b = a2 + b2;
                    node->lightColor.a = a3 + b3 * scale;
                }
                break;
            }
            if (hasPos) {
                node->unk_54 = pos;
            } else {
                node->unk_54.x = effect->position[0];
                node->unk_54.y = effect->position[1];
                node->unk_54.z = effect->position[2];
            }
        }
    }
}
#pragma pop
#undef fStack_90
#undef fStack_8c
#undef fStack_88
#undef fStack_80
#undef fStack_7c
#undef fStack_78
#undef fStack_70
#undef fStack_6c
#undef fStack_68
#undef fStack_60
#undef fStack_5c
#undef fStack_58
#undef fStack_50
#undef fStack_4c
#undef fStack_48
#undef fStack_40
#undef fStack_3c
#undef fStack_38
#undef fStack_30
#undef fStack_2c
#undef fStack_28
#undef fStack_20
#undef fStack_1c
#undef fStack_18
#undef fStack_10
#undef fStack_c
#undef fStack_8


// FUN_00353960


void FUN_00353960(void)


{

  RwMalloc(0x20, 0x40000);

  return;

}

// FUN_00353990


void FUN_00353990(void *instance)


{

  RwFree(instance);

  return;

}


/* measured: opt_dead_assignments off keeps the colour conversions where the source puts them: the
 * first pair up front, the second pair per component. Blend the two scene color vectors through the
 * requested fade-in/out interval, saving endpoints at each transition. */
/* Fade the two scene colour vectors toward the effect's configured colour pair over the fade-in
 * interval and back over the fade-out interval, saving the starting colours when the effect begins. */
#pragma push
#pragma opt_dead_assignments off
// FUN_003539C0
void btlEplStepColorPairFade(u8 *effect)
{
    u32 count;
    BtlEplFade2Param *param;
    RwRGBAReal *target;
    u32 total;
    u8 mode;
    f32 scale;
    BtlLightSet *dst;
    BtlLightSet *src;
    PackedRgba packed;

    target = ((BtlEplEffect *)effect)->target;
    param = (BtlEplFade2Param *)((BtlEplEffect *)effect)->params;
    count = ((BtlEplEffect *)effect)->count;
    total = param->total;
    if (total < count && total != 0) {
        return;
    }
    dst = FUN_0029ea30();
    src = FUN_0029ea40();
    mode = 0;
    if (total != 0) {
        if (count <= param->fadeIn) {
            if (param->fadeIn > 0) {
                scale = (f32)count / (f32)param->fadeIn;
            } else {
                scale = 1.0f;
            }
            mode = 1;
        } else if (count >= total - param->fadeOut) {
            if (param->fadeOut > 0) {
                scale = (f32)(total - count) / (f32)param->fadeOut;
            } else {
                scale = 0.0f;
            }
            mode = 2;
        }
    }
    switch (mode) {
    case 0:
        if (count != 0) {
            return;
        }
        packed.word = param->color[0].word;
        btlEplColorToVector(&dst->ambient, &packed.rgba);
        packed.word = param->color[1].word;
        btlEplColorToVector(&dst->directional, &packed.rgba);
        break;
    case 1:
        if (count == 0) {
            target[0] = dst->ambient;
            target[1] = dst->directional;
        }
        {
            RwRGBAReal color;
            f32 inv;
            f32 a0, a1, a2, a3;
            f32 b0, b1, b2, b3;

            packed.word = param->color[0].word;
            btlEplColorToVector(&color, &packed.rgba);
            inv = 1.0f - scale;
            a0 = target[0].r * inv;
            a1 = target[0].g * inv;
            a2 = target[0].b * inv;
            a3 = target[0].a * inv;
            b0 = color.r * scale;
            b1 = color.g * scale;
            b2 = color.b * scale;
            b3 = color.a;
            dst->ambient.r = a0 + b0;
            dst->ambient.g = a1 + b1;
            dst->ambient.b = a2 + b2;
            dst->ambient.a = a3 + b3 * scale;

            packed.word = param->color[1].word;
            a0 = target[1].r * inv;
            a1 = target[1].g * inv;
            a2 = target[1].b * inv;
            a3 = target[1].a * inv;
            b0 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.r * scale;
            b1 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.g * scale;
            b2 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.b * scale;
            b3 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.a * scale;
            a0 += b0;
            dst->directional.r = a0;
            a1 += b1;
            dst->directional.g = a1;
            a2 += b2;
            dst->directional.b = a2;
            a3 += b3;
            dst->directional.a = a3;
        }
        break;
    case 2:
        if (count == total - param->fadeOut) {
            target[0] = dst->ambient;
            target[1] = dst->directional;
        }
        {
            f32 inv;
            f32 a0, a1, a2, a3;
            f32 b0, b1, b2, b3;

            inv = 1.0f - scale;
            a0 = src->ambient.r * inv;
            a1 = src->ambient.g * inv;
            a2 = src->ambient.b * inv;
            a3 = src->ambient.a * inv;
            b0 = target[0].r * scale;
            b1 = target[0].g * scale;
            b2 = target[0].b * scale;
            b3 = target[0].a;
            dst->ambient.r = a0 + b0;
            dst->ambient.g = a1 + b1;
            dst->ambient.b = a2 + b2;
            dst->ambient.a = a3 + b3 * scale;
            a0 = src->directional.r * inv;
            a1 = src->directional.g * inv;
            a2 = src->directional.b * inv;
            a3 = src->directional.a * inv;
            b0 = target[1].r * scale;
            b1 = target[1].g * scale;
            b2 = target[1].b * scale;
            b3 = target[1].a;
            dst->directional.r = a0 + b0;
            dst->directional.g = a1 + b1;
            dst->directional.b = a2 + b2;
            dst->directional.a = a3 + b3 * scale;
        }
        break;
    }
}
#pragma pop


// FUN_00354290
void FUN_00354290(void)
{
}


/* Fade the colour of every battle unit the selection picks (the P4 twin btlEplStepUnitRgbaFade): the unit colour moves from the one it had at the
 * start of the fade-in towards the effect colour, and from the colour at the start of the fade-out towards the scene colour.
 * Written as the twin is: the fade-in blends two vectors with separate `from`/`to` products and sums into `color`, the fade-out converts both
 * colours into eight named lanes first (the lane locals are what number the float registers; the vector helper and a/b pair form was 412 edits),
 * and the four bytes are stored in memory order. `btlEplUnitIsSelected` is static (retail keeps the unit and the selection in $a0/$a1 across the
 * call) and its `!` form keeps the caller from re-extending the s8 result. measured: FUN_003542a0 nd 178 -> 0: `opt_loop_invariants on` hoists the mode
 * byte and `1.0f - scale` (121 edits without), `opt_dead_assignments off` keeps the colour conversions ahead of the products (255 without). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
static RwRGBA sEplFadeToWhite = { 255, 255, 255, 255 }; // 007cca38

// FUN_003542A0
void FUN_003542a0(u8 *effect)
{
    u32 count;
    BtlEplUnitRgbaParam *param;
    u32 total;
    u8 mode;
    f32 scale;
    u32 i;
    BtlUnit *node;
    PackedRgba packed;

    param = (BtlEplUnitRgbaParam *)((BtlEplEffect *)effect)->params;
    count = ((BtlEplEffect *)effect)->count;
    total = param->fade.total;
    if (total < count && total != 0) {
        return;
    }
    mode = 0;
    if (total != 0) {
        if (count <= param->fade.fadeIn) {
            if (param->fade.fadeIn > 0) {
                scale = (f32)count / (f32)param->fade.fadeIn;
            } else {
                scale = 1.0f;
            }
            mode = 1;
        } else if (count >= total - param->fade.fadeOut) {
            if (param->fade.fadeOut > 0) {
                scale = (f32)(total - count) / (f32)param->fade.fadeOut;
            } else {
                scale = 0.0f;
            }
            mode = 2;
        }
    }
    for (i = 0; i < 4; i++) {
        for (node = gBtl->unitLists[i].head; node != NULL; node = node->next) {
            if (!btlEplUnitIsSelected(node, &param->select)) {
                continue;
            }
            node->flags2 |= BTLUNIT_FLAG2_DIRTY;
            switch (mode) {
            case 0:
                if (count == 0) {
                    packed.word = param->fade.color.word;
                    node->cols[3] = packed.rgba;
                }
                break;
            case 1:
                if (count == 0) {
                    node->cols[2] = node->cols[3];
                }
                packed.word = param->fade.color.word;
                {
                    const f32 inv = 1.0f - scale;
                    RwRGBAReal color;
                    RwRGBAReal start;
                    RwRGBAReal from;
                    RwRGBAReal to;

                    btlEplColorToVector(&color, &packed.rgba);
                    btlEplColorToVector(&start, &node->cols[2]);
                    from.r = start.r * inv;
                    from.g = start.g * inv;
                    from.b = start.b * inv;
                    from.a = start.a * inv;
                    to.r = color.r * scale;
                    to.g = color.g * scale;
                    to.b = color.b * scale;
                    to.a = color.a * scale;
                    color.r = from.r + to.r;
                    color.g = from.g + to.g;
                    color.b = from.b + to.b;
                    color.a = from.a + to.a;
                    node->cols[3].r = (s32)(0.5f + 255.0f * color.r);
                    node->cols[3].g = (s32)(0.5f + 255.0f * color.g);
                    node->cols[3].b = (s32)(0.5f + 255.0f * color.b);
                    node->cols[3].a = (s32)(0.5f + 255.0f * color.a);
                }
                break;
            case 2:
                if (count == total - param->fade.fadeOut) {
                    node->cols[2] = node->cols[3];
                }
                {
                    const f32 inv = 1.0f - scale;
                    f32 c0, c1, c2, c3;
                    f32 s0, s1, s2, s3;
                    f32 a0, a1, a2, a3;
                    f32 b0, b1, b2, b3;
                    RwRGBAReal out;

                    c0 = (1.0f / 255.0f) * (f32)(u32)sEplFadeToWhite.r;
                    c1 = (1.0f / 255.0f) * (f32)(u32)sEplFadeToWhite.g;
                    c2 = (1.0f / 255.0f) * (f32)(u32)sEplFadeToWhite.b;
                    c3 = (1.0f / 255.0f) * (f32)(u32)sEplFadeToWhite.a;
                    s0 = (1.0f / 255.0f) * (f32)(u32)node->cols[2].r;
                    s1 = (1.0f / 255.0f) * (f32)(u32)node->cols[2].g;
                    s2 = (1.0f / 255.0f) * (f32)(u32)node->cols[2].b;
                    s3 = (1.0f / 255.0f) * (f32)(u32)node->cols[2].a;
                    a0 = c0 * inv;
                    a1 = c1 * inv;
                    a2 = c2 * inv;
                    a3 = c3 * inv;
                    b0 = s0 * scale;
                    b1 = s1 * scale;
                    b2 = s2 * scale;
                    b3 = s3 * scale;
                    out.r = a0 + b0;
                    out.g = a1 + b1;
                    out.b = a2 + b2;
                    out.a = a3 + b3;
                    node->cols[3].r = (s32)(0.5f + 255.0f * out.r);
                    node->cols[3].g = (s32)(0.5f + 255.0f * out.g);
                    node->cols[3].b = (s32)(0.5f + 255.0f * out.b);
                    node->cols[3].a = (s32)(0.5f + 255.0f * out.a);
                }
                break;
            }
        }
    }
}
#pragma pop


// FUN_00354B20


void FUN_00354b20(void)


{

  RwMalloc(0x20, 0x40000);

  return;

}


// FUN_00354B50


void FUN_00354b50(void *instance)


{

  RwFree(instance);

  return;

}


/* measured: with dead-assignment optimization off, the second color pair's blend stays unfused like
 * the first. Fades the resource color value and target vectors after applying scene color
 * multipliers. */
#pragma push
#pragma opt_dead_assignments off
// FUN_00354B80
void btlEplStepColorValueTargetFade(u8 *effect)
{
    u32 count;
    BtlEplFade2Param *param;
    RwRGBAReal *target;
    u32 total;
    u8 mode;
    f32 scale;
    BtlLightSet *mul;
    RwRGBAReal color;
    PackedRgba packed;

    target = ((BtlEplEffect *)effect)->target;
    param = (BtlEplFade2Param *)((BtlEplEffect *)effect)->params;
    count = ((BtlEplEffect *)effect)->count;
    total = param->total;
    if (total < count && total != 0) {
        return;
    }
    mul = FUN_0029ea20();
    mode = 0;
    if (total != 0) {
        if (count <= param->fadeIn) {
            if (param->fadeIn > 0) {
                scale = (f32)count / (f32)param->fadeIn;
            } else {
                scale = 1.0f;
            }
            mode = 1;
        } else if (count >= total - param->fadeOut) {
            if (param->fadeOut > 0) {
                scale = (f32)(total - count) / (f32)param->fadeOut;
            } else {
                scale = 0.0f;
            }
            mode = 2;
        }
    }
    switch (mode) {
    case 0:
        if (count != 0) {
            return;
        }
        packed.word = param->color[0].word;
        btlEplColorToVector(&color, &packed.rgba);
        color.r = color.r * mul->ambient.r;
        color.g = color.g * mul->ambient.g;
        color.b = color.b * mul->ambient.b;
        color.a = color.a * mul->ambient.a;
        *K_Scene_GetFldAmbLightColor() = color;
        packed.word = param->color[1].word;
        btlEplColorToVector(&color, &packed.rgba);
        color.r = color.r * mul->directional.r;
        color.g = color.g * mul->directional.g;
        color.b = color.b * mul->directional.b;
        color.a = color.a * mul->directional.a;
        *func_0019fd70() = color;
        break;
    case 1:
        if (count == 0) {
            target[0] = *K_Scene_GetFldAmbLightColor();
            target[1] = *func_0019fd70();
        }
        {
            f32 inv;
            f32 a0, a1, a2, a3;
            f32 b0, b1, b2, b3;

            packed.word = param->color[0].word;
            btlEplColorToVector(&color, &packed.rgba);
            color.r = color.r * mul->ambient.r;
            color.g = color.g * mul->ambient.g;
            color.b = color.b * mul->ambient.b;
            color.a = color.a * mul->ambient.a;
            inv = 1.0f - scale;
            a0 = target[0].r * inv;
            a1 = target[0].g * inv;
            a2 = target[0].b * inv;
            a3 = target[0].a * inv;
            b0 = color.r * scale;
            b1 = color.g * scale;
            b2 = color.b * scale;
            b3 = color.a;
            color.r = a0 + b0;
            color.g = a1 + b1;
            color.b = a2 + b2;
            color.a = a3 + b3 * scale;
            *K_Scene_GetFldAmbLightColor() = color;

            packed.word = param->color[1].word;
            btlEplColorToVector(&color, &packed.rgba);
            color.r = color.r * mul->directional.r;
            color.g = color.g * mul->directional.g;
            color.b = color.b * mul->directional.b;
            color.a = color.a * mul->directional.a;
            a0 = target[1].r * inv;
            a1 = target[1].g * inv;
            a2 = target[1].b * inv;
            a3 = target[1].a * inv;
            b0 = color.r * scale;
            b1 = color.g * scale;
            b2 = color.b * scale;
            b3 = color.a;
            color.r = a0 + b0;
            color.g = a1 + b1;
            color.b = a2 + b2;
            color.a = a3 + b3 * scale;
            *func_0019fd70() = color;
        }
        break;
    case 2:
        if (count == total - param->fadeOut) {
            target[0] = *K_Scene_GetFldAmbLightColor();
            target[1] = *func_0019fd70();
        }
        {
            f32 inv;
            f32 a0, a1, a2, a3;
            f32 b0, b1, b2, b3;

            inv = 1.0f - scale;
            a0 = mul->ambient.r * inv;
            a1 = mul->ambient.g * inv;
            a2 = mul->ambient.b * inv;
            a3 = mul->ambient.a * inv;
            b0 = target[0].r * scale;
            b1 = target[0].g * scale;
            b2 = target[0].b * scale;
            b3 = target[0].a;
            color.r = a0 + b0;
            color.g = a1 + b1;
            color.b = a2 + b2;
            color.a = a3 + b3 * scale;
            *K_Scene_GetFldAmbLightColor() = color;
            a0 = mul->directional.r * inv;
            a1 = mul->directional.g * inv;
            a2 = mul->directional.b * inv;
            a3 = mul->directional.a * inv;
            b0 = target[1].r * scale;
            b1 = target[1].g * scale;
            b2 = target[1].b * scale;
            b3 = target[1].a;
            color.r = a0 + b0;
            color.g = a1 + b1;
            color.b = a2 + b2;
            color.a = a3 + b3 * scale;
            *func_0019fd70() = color;
        }
        break;
    }
}
#pragma pop


// FUN_00355670


void FUN_00355670(void)


{

  RwMalloc(0x10, 0x40000);

  return;

}


// FUN_003556A0


void FUN_003556a0(void *instance)


{

  RwFree(instance);

  return;

}



/* Fade the scene RGB factors, forcing alpha to one before applying the resource-manager color factors. */
/* The blend keeps the third colour term unscaled until the final add, as in
   btlMainUpdateColorWork (btlMain.c); retail fuses only that last component. */
// FUN_003556D0
void btlEplStepColorFade(u8 *effect)
{
    u32 count;
    BtlEplFadeParam *param;
    RwRGBAReal *target;
    u32 total;
    u8 mode;
    f32 scale;
    RwRGBAReal *heap;
    RwRGBAReal color;
    RwRGBAReal blend;
    PackedRgba packed;
    f32 inv;
    f32 a0;
    f32 a1;
    f32 a2;
    f32 b0;
    f32 b1;
    f32 b2;

    target = ((BtlEplEffect *)effect)->target;
    param = (BtlEplFadeParam *)((BtlEplEffect *)effect)->params;
    count = ((BtlEplEffect *)effect)->count;
    total = param->total;
    if (total < count && total != 0) {
        return;
    }
    mode = 0;
    if (total != 0) {
        if (count <= param->fadeIn) {
            if (param->fadeIn > 0) {
                scale = (f32)count / (f32)param->fadeIn;
            } else {
                scale = 1.0f;
            }
            mode = 1;
        } else if (count >= total - param->fadeOut) {
            if (param->fadeOut > 0) {
                scale = (f32)(total - count) / (f32)param->fadeOut;
            } else {
                scale = 0.0f;
            }
            mode = 2;
        }
    }
    heap = FUN_0029ea50();
    switch (mode) {
    case 0:
        if (count != 0) {
            return;
        }
        packed.word = param->color.word;
        btlEplColorToVector(&color, &packed.rgba);
        color.a = 1.0f;
        *heap = color;
        func_0019f8f0(&color);
        break;
    case 1:
        if (count == 0) {
            *target = *heap;
        }
        packed.word = param->color.word;
        btlEplColorToVector(&color, &packed.rgba);
        inv = 1.0f - scale;
        a0 = target->r * inv;
        a1 = target->g * inv;
        a2 = target->b * inv;
        b0 = color.r * scale;
        b1 = color.g * scale;
        b2 = color.b;
        blend.r = a0 + b0;
        blend.g = a1 + b1;
        blend.b = a2 + b2 * scale;
        blend.a = 1.0f;
        *heap = blend;
        func_0019f8f0(&blend);
        break;
    case 2:
        if (count == total - param->fadeOut) {
            *target = *heap;
        }
        btlEplColorToVector(&color, &sEplFadeToWhite);
        inv = 1.0f - scale;
        a0 = color.r * inv;
        a1 = color.g * inv;
        a2 = color.b * inv;
        b0 = target->r * scale;
        b1 = target->g * scale;
        b2 = target->b;
        blend.r = a0 + b0;
        blend.g = a1 + b1;
        blend.b = a2 + b2 * scale;
        blend.a = 1.0f;
        *heap = blend;
        func_0019f8f0(&blend);
        break;
    }
}


// FUN_00355DD0
u32 FUN_00355dd0(u32 unused, u16 mode, u32 source, u32 arg)
{
    u32 handle;
    u32 block;

    block = (u32)RwMalloc(sizeof(MdlEffectCloneBlock), 0x40000);
    if ((source != 0) && (mode == 3)) {
        handle = FUN_0034bdf0(source, arg);
        *(u32 *)block = handle;
    } else {
        *(u32 *)block = 0;
    }
    return block;
}


// FUN_00355E70
u32 FUN_00355e70(int source)
{
    u32 *params;
    u32 block;

    params = ((MdlEffectCloneSource *)source)->params;
    block = (u32)RwMalloc(sizeof(MdlEffectCloneBlock), 0x40000);
    if (*params != 0) {
        ((MdlEffectCloneBlock *)block)->handle = FUN_0034bf10(*params);
    } else {
        ((MdlEffectCloneBlock *)block)->handle = 0;
    }
    return block;
}


// FUN_00355EE0
void FUN_00355ee0(s32 *work) {
    if (*work != 0) {
        FUN_0034bef0((u8 *)(*work));
    }
    RwFree(work);
}


typedef struct BtlEplLightParam
{
    u32 total;           // 0x00
    u16 fadeIn;          // 0x04
    u16 fadeOut;         // 0x06
    PackedRgba color[2]; // 0x08
    f32 rotate;          // 0x10
    f32 scale;           // 0x14
} BtlEplLightParam;

typedef struct BtlEplLightTarget
{
    u8 *model;    // 0x00
    RwRGBAReal start[2];  // 0x04
} BtlEplLightTarget;


/* Fade both light color vectors and, when available, publish the transformed EPL model matrix. */
#pragma push
#pragma opt_dead_assignments off
// FUN_00355F30
void btlEplStepLightFadeInOut(u8 *effect)
{
    u32 count;
    BtlEplLightParam *param;
    BtlEplLightTarget *target;
    u32 total;
    u8 mode;
    f32 scale;
    BtlLightSet *src;
    s32 hasMatrix;
    PackedRgba packed;
    f32 vec[3];
    RwMatrix matrix;

    target = (BtlEplLightTarget *)((BtlEplEffect *)effect)->target;
    param = (BtlEplLightParam *)((BtlEplEffect *)effect)->params;
    count = ((BtlEplEffect *)effect)->count;
    total = param->total;
    if (total < count && total != 0) {
        return;
    }
    src = FUN_0029ea20();
    mode = 0;
    if (total != 0) {
        if (count <= param->fadeIn) {
            if (param->fadeIn > 0) {
                scale = (f32)count / (f32)param->fadeIn;
            } else {
                scale = 1.0f;
            }
            mode = 1;
        } else if (count >= total - param->fadeOut) {
            if (param->fadeOut > 0) {
                scale = (f32)(total - count) / (f32)param->fadeOut;
            } else {
                scale = 0.0f;
            }
            mode = 2;
        }
    }
    hasMatrix = 0;
    if (target->model != NULL) {
        mdlEffectBuildBasisRows(&matrix, ((BtlEplEffect *)effect)->rotation);
        mdl00318a70((Model *)target->model, &matrix, 0);
        vec[0] = vec[1] = vec[2] = ((BtlEplEffect *)effect)->scale * param->scale;
        mdlScale((Model *)target->model, (const RwV3d *)vec, rwCOMBINEPOSTCONCAT);
        vec[0] = ((BtlEplEffect *)effect)->position[0];
        vec[1] = ((BtlEplEffect *)effect)->position[1];
        vec[2] = ((BtlEplEffect *)effect)->position[2];
        mdlTranslate((Model *)target->model, (const RwV3d *)vec, rwCOMBINEPOSTCONCAT);
        mdlAnimSetSpeed((Model *)target->model, 0, param->rotate);
        FUN_00317730(target->model);
        if (func_00318d10((Model *)target->model, 0, &matrix) != 0) {
            hasMatrix = 1;
        }
    }
    switch (mode) {
    case 0:
        if (count != 0) {
            break;
        }
        packed.word = param->color[0].word;
        btlEplColorToVector(&gEffectLightState.colors[0], &packed.rgba);
        packed.word = param->color[1].word;
        btlEplColorToVector(&gEffectLightState.colors[1], &packed.rgba);
        gEffectLightState.updated = 1;
        break;
    case 1:
        if (count == 0) {
            target->start[0] = gEffectLightState.colors[0];
            target->start[1] = gEffectLightState.colors[1];
        }
        {
            RwRGBAReal color;
            f32 inv;
            f32 a0, a1, a2, a3;
            f32 b0, b1, b2, b3;

            packed.word = param->color[0].word;
            btlEplColorToVector(&color, &packed.rgba);
            inv = 1.0f - scale;
            a0 = target->start[0].r * inv;
            a1 = target->start[0].g * inv;
            a2 = target->start[0].b * inv;
            a3 = target->start[0].a * inv;
            b0 = color.r * scale;
            b1 = color.g * scale;
            b2 = color.b * scale;
            b3 = color.a;
            gEffectLightState.colors[0].r = a0 + b0;
            gEffectLightState.colors[0].g = a1 + b1;
            gEffectLightState.colors[0].b = a2 + b2;
            gEffectLightState.colors[0].a = a3 + b3 * scale;

            packed.word = param->color[1].word;
            a0 = target->start[1].r * inv;
            a1 = target->start[1].g * inv;
            a2 = target->start[1].b * inv;
            a3 = target->start[1].a * inv;
            b0 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.r * scale;
            b1 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.g * scale;
            b2 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.b * scale;
            b3 = (1.0f / 255.0f) * (f32)(u32)packed.rgba.a * scale;
            a0 += b0;
            gEffectLightState.colors[1].r = a0;
            a1 += b1;
            gEffectLightState.colors[1].g = a1;
            a2 += b2;
            gEffectLightState.colors[1].b = a2;
            a3 += b3;
            gEffectLightState.colors[1].a = a3;
        }
        gEffectLightState.updated = 1;
        break;
    case 2:
        if (count == total - param->fadeOut) {
            target->start[0] = gEffectLightState.colors[0];
            target->start[1] = gEffectLightState.colors[1];
        }
        {
            f32 inv;
            f32 a0, a1, a2, a3;
            f32 b0, b1, b2, b3;

            inv = 1.0f - scale;
            a0 = src->ambient.r * inv;
            a1 = src->ambient.g * inv;
            a2 = src->ambient.b * inv;
            a3 = src->ambient.a * inv;
            b0 = target->start[0].r * scale;
            b1 = target->start[0].g * scale;
            b2 = target->start[0].b * scale;
            b3 = target->start[0].a;
            gEffectLightState.colors[0].r = a0 + b0;
            gEffectLightState.colors[0].g = a1 + b1;
            gEffectLightState.colors[0].b = a2 + b2;
            gEffectLightState.colors[0].a = a3 + b3 * scale;
            a0 = src->directional.r * inv;
            a1 = src->directional.g * inv;
            a2 = src->directional.b * inv;
            a3 = src->directional.a * inv;
            b0 = target->start[1].r * scale;
            b1 = target->start[1].g * scale;
            b2 = target->start[1].b * scale;
            b3 = target->start[1].a;
            gEffectLightState.colors[1].r = a0 + b0;
            gEffectLightState.colors[1].g = a1 + b1;
            gEffectLightState.colors[1].b = a2 + b2;
            gEffectLightState.colors[1].a = a3 + b3 * scale;
        }
        gEffectLightState.updated = 1;
        break;
    }
    if (hasMatrix) {
        gEffectLightState.matrix = matrix;
    }
}
#pragma pop


typedef struct MdlEffectMotionCommand {
    BtlEplSelect selection;
    u16 animation;
    u16 mode;
    f32 speed;
    u16 blendFrames;
    u8 skipReset;
} MdlEffectMotionCommand;

typedef struct MdlEffectMotionRequest {
    u8 reserved00[0x28];
    s32 suppressMotion;
    u8 reserved2C[0x0C];
    MdlEffectMotionCommand* command;
} MdlEffectMotionRequest;

// FUN_003569E0
void FUN_003569e0(const MdlEffectMotionRequest* request)
{
    MdlEffectMotionCommand* command;
    s32 suppress;
    BtlUnit* unit;
    u32 index;
    command = request->command;
    suppress = request->suppressMotion;
    for (index = 0; index < UNIT_GENUS_MAX; ++index) {
        const BtlUnitList* list = &gBtl->unitLists[index];
        unit = list->head;
        for (; unit != NULL; unit = unit->next) {
            if (btlEplUnitIsSelected(unit, &command->selection) &&
                (unit->datUnit == NULL || !datCalcIsDead(unit->datUnit, 0))) {
                unit->unk_9cc |= 8;
                if (!suppress) {
                    if (!command->skipReset)
                        FUN_00287cf0(unit, 4);
                    btlUnitAnimate(unit, command->animation, command->blendFrames,
                                   command->speed, command->mode);
                    FUN_00287b20(unit, 4);
                }
            }
        }
    }
}


// FUN_00356B00
u32 FUN_00356b00(u32 unused, u16 mode, u32 source, u32 arg)
{
    u32 *slot;
    u32 block;

    block = (u32)RwMalloc(4, 0x40000);
    slot = (u32 *)block;
    *slot = 0;
    if ((source != 0) && (mode == 3)) {
        *slot = FUN_0034bdf0(source, arg);
    } else {
        *slot = 0;
    }
    return block;
}


// FUN_00356BA0
u32 FUN_00356ba0(int source)
{
    u32 *params;
    u32 *slot;
    u32 block;

    params = ((MdlEffectCloneSource *)source)->params;
    block = (u32)RwMalloc(4, 0x40000);
    slot = (u32 *)block;
    *slot = 0;
    if (*params != 0) {
        *slot = FUN_0034bf10(*params);
    } else {
        *slot = 0;
    }
    return block;
}


// FUN_00356C20
void FUN_00356c20(s32 *work) {
    if (*work != 0) {
        FUN_0034bef0((u8 *)(*work));
    }
    RwFree(work);
}


/* Bit 1 enables the world-space battle effect overlays. */
static inline u32 btlEplDebugDrawEnabled(const Battle *battle)
{
    return (battle->flags2 & 2) != 0;
}

typedef struct BtlEplUnitPlacement {
    BtlEplSelect selection;
    u32 duration;
    f32 animationSpeed;
    f32 scale;
    u32 restoreGridPose;
} BtlEplUnitPlacement;

// FUN_00356C70
void FUN_00356c70(BtlEplEffect *effect)
{
    RwRGBA yellow;
    RwV3d transform;
    RwV3d position;
    RwMatrix joint;
    RwMatrix inverseScale;
    RwMatrix basis;
    RtQuat rotation;
    Model **modelSlot = effect->target;
    BtlEplUnitPlacement *params = effect->params;
    u32 frame = effect->count;
    u32 duration = params->duration;

    if (frame <= duration || duration == 0) {
        if (frame == duration && params->restoreGridPose != 0) {
            u32 genus;
            BtlUnit *unit;

            for (genus = 0; genus < 2; genus++) {
                const BtlUnitList *list = &gBtl->unitLists[genus];
                for (unit = list->head; unit != NULL; unit = unit->next) {
                    if (unit->datUnit != NULL &&
                        btlEplUnitIsSelected(unit, &params->selection) &&
                        !datCalcIsDead(unit->datUnit, 0)) {
                        btlUnit0027f7c0(unit, &position, &rotation, NULL);
                        btlUnitSetPos(unit, &position);
                        btlUnitSetRot(unit, &rotation);
                        func_002831c0(unit, 0);
                        btlUnitAnimate(unit, unit->unk_9e0, 0, unit->unk_9e4, unit->unk_9e8);
                    }
                }
            }
        } else if (*modelSlot != NULL) {
            f32 scale;
            u32 genus;
            BtlUnit *unit;

            mdlEffectBuildBasisRows(&joint, effect->rotation);
            mdl00318a70(*modelSlot, &joint, rwCOMBINEREPLACE);
            scale = effect->scale * params->scale;
            transform.z = scale;
            transform.y = scale;
            transform.x = scale;
            mdlScale(*modelSlot, &transform, rwCOMBINEPOSTCONCAT);
            transform.x = effect->position[0];
            transform.y = effect->position[1];
            transform.z = effect->position[2];
            mdlTranslate(*modelSlot, &transform, rwCOMBINEPOSTCONCAT);
            mdlAnimSetSpeed(*modelSlot, 0, params->animationSpeed);
            mdl00317730(*modelSlot);
            if (func_00318d10(*modelSlot, 0, &joint) != 0) {
                if (btlEplDebugDrawEnabled(gBtl)) {
                    u8 opaque = 255;
                    yellow.r = opaque;
                    yellow.g = opaque;
                    yellow.b = 0;
                    yellow.a = opaque;
                    primQuad3D(&joint.pos, &yellow, 4.0f, 1);
                    primAxisLine3D(&joint, 50.0f, 1);
                }
                for (genus = 0; genus < UNIT_GENUS_MAX; genus++) {
                    const BtlUnitList *list = &gBtl->unitLists[genus];
                    for (unit = list->head; unit != NULL; unit = unit->next) {
                        if (btlEplUnitIsSelected(unit, &params->selection) &&
                            (unit->datUnit == NULL || !datCalcIsDead(unit->datUnit, 0))) {
                            f32 inverse;

                            btlUnitSetPos(unit, &joint.pos);
                            inverse = 1.0f / scale;
                            transform.z = inverse;
                            transform.y = inverse;
                            transform.x = inverse;
                            RwMatrixScale(&inverseScale, &transform, rwCOMBINEREPLACE);
                            RwMatrixMultiply(&basis, &joint, &inverseScale);
                            btlUnitSetRotFromMat(unit, &basis);
                        }
                    }
                }
            }
        }
    }
}


// FUN_00356FD0
u32 FUN_00356fd0(float ignored, u32 matrixAddress, u16 mode, u32 source, u32 arg)
{
    MdlEffectRandomBlock *block;
    u32 raw;
    u32 frameCount;
    u32 seed;
    u32 model;

    raw = (u32)RwMalloc(sizeof(MdlEffectRandomBlock), 0x40000);
    block = (MdlEffectRandomBlock *)raw;
    block->model = 0;
    block->frame = 0;
    if ((source != 0) && (mode == 3)) {
        model = FUN_0034bdf0(source, arg);
        block->model = (int)model;
        frameCount = FUN_00318fc0(model);
        if ((frameCount >> 1) != 0) {
            seed = effMiscRand(0);
            block->frame = (short)(seed % (frameCount / 2) << 1);
        }
    } else {
        block->model = 0;
    }
    return raw;
}


// FUN_003570B0
u32 FUN_003570b0(int object)
{
    MdlEffectRandomBlock *block;
    u32 model;
    u32 frameCount;
    u32 seed;
    u32 *params;

    params = ((MdlEffectCloneSource *)object)->params;
    block = (MdlEffectRandomBlock *)RwMalloc(sizeof(MdlEffectRandomBlock), 0x40000);
    block->model = 0;
    block->frame = 0;
    if (*params != 0) {
        model = FUN_0034bf10(*params);
        block->model = model;
        frameCount = FUN_00318fc0(model);
        if (frameCount >> 1 != 0) {
            seed = effMiscRand(0);
            block->frame = (short)(seed % (frameCount / 2) << 1);
        }
    } else {
        block->model = 0;
    }
    return (u32)block;
}


// FUN_00357170
void FUN_00357170(s32 *work) {
    if (*work != 0) {
        FUN_0034bef0((u8 *)(*work));
    }
    RwFree(work);
}


typedef struct BtlEplCameraModel {
    Model* model;
    u16 joint;
    u16 reserved;
} BtlEplCameraModel;

typedef struct BtlEplCameraParameters {
    u8 reserved[0x2c];
    u32 duration;
    f32 speed;
    f32 scale;
    u16 preservePose;
} BtlEplCameraParameters;

void btlCameraSetState(u16 state, BtlAction* action, u32 resetPose);

// FUN_003571C0
void FUN_003571c0(BtlEplEffect* effect)
{
    BtlEplCameraModel* work = effect->target;
    const BtlEplCameraParameters* params = effect->params;
    u32 frame = effect->count;
    u32 duration = params->duration;

    if (duration >= frame || duration == 0) {
        if (frame == 0) {
            if (params->preservePose == 0) {
                btlCameraSetState(BTLCAMERA_STATE_NOP, NULL, 1);
                btlCameraSetupActionGeometry(NULL, NULL, NULL, 0.0f, 0x40);
            } else {
                btlCameraSetState(BTLCAMERA_STATE_NOP, NULL, 0);
            }
        }
        if (btlCameraGetState() == BTLCAMERA_STATE_NOP && work->model != NULL) {
            RwRGBA yellow;
            RwV3d translation;
            RwMatrix basis;
            RwMatrix target;
            RwMatrix camera;
            BtlCameraKeyFrame pose;
            f32 scale;

            mdlEffectBuildBasisRows(&basis, effect->rotation);
            mdl00318a70(work->model, &basis, rwCOMBINEREPLACE);
            scale = effect->scale * params->scale;
            translation.z = scale;
            translation.y = scale;
            translation.x = scale;
            mdlScale(work->model, &translation, rwCOMBINEPOSTCONCAT);
            translation.x = effect->position[0];
            translation.y = effect->position[1];
            translation.z = effect->position[2];
            mdlTranslate(work->model, &translation, rwCOMBINEPOSTCONCAT);
            mdlAnimSetSpeed(work->model, 0, params->speed);
            mdl00317730(work->model);
            func_00318d10(work->model, work->joint, &camera);
            func_00318d10(work->model, work->joint + 1, &target);
            {
                Battle* battle = gBtl;
                /* Retail materializes the debug enable before checking the battle flags (00357354). */
                u32 drawDebug = btlEplDebugDrawEnabled(battle);

                if (drawDebug && !(battle->flags & 4)) {
                    u8 opaque = 255;
                    yellow.r = opaque;
                    yellow.g = opaque;
                    yellow.b = 0;
                    yellow.a = opaque;
                    primQuad3D(&camera.pos, &yellow, 4.0f, 1);
                    primAxisLine3D(&camera, 50.0f, 1);
                    primQuad3D(&target.pos, &yellow, 4.0f, 1);
                    primAxisLine3D(&target, 50.0f, 1);
                }
            }
            pose.pos = camera.pos;
            btlCameraLookAtQuat(&pose.rot, &camera.pos, &target.pos, &camera.up);
            btlMainCurveReset(&gBtl->camera.curve, &pose);
        }
    }
}


// FUN_00357450
void FUN_00357450(void)
{

    ((MdlEffectManager *)gBtl)->timeScale = 0.6981317f;
}


// FUN_00357470
void FUN_00357470(int object)
{
    MdlEffectTimeline *timeline;
    u32 total;
    u32 elapsed;
    float start;
    float ratio;
    float value;
    timeline = ((MdlEffectTimelineOwner *)object)->timeline;
    elapsed = ((MdlEffectTimelineOwner *)object)->elapsed;
    total = timeline->duration;
    if (total == 0 || total < elapsed) {
        return;
    }
    start = timeline->start;
    ratio = (float)elapsed;
    ratio = ratio / (float)total;
    value = (timeline->end - start) * ratio;
    value = value + start;
    ((MdlEffectManager *)gBtl)->timeScale = 0.017453292f * value;
}


// FUN_00357540
void FUN_00357540(void)
{
}


// W414 failed field-local probes: signed/unsigned locals stayed nd13; state-width probes stayed nd13/nd14.
// FUN_00357550
void FUN_00357550(MdlEffectDarkEffect *effect)
{
  MdlEffectDarkParameters *parameters;
  int style;
  BtlUnit *node;
  u32 handle;
  u32 side;
  RwV3d position;
  RtQuat rotation;

  parameters = effect->parameters;
  if (effect->age == 0) {
    FUN_002a38f0(1,0,1);
    btlCameraSetupActionGeometry(NULL, NULL, NULL, 0.0f, 0x40);
    style = parameters->style;
    switch (style) {
    case 0:
      FUN_002a38f0(0x25,0,1);
      break;
    case 1:
      FUN_002a38f0(0x26,0);
      break;
    case 2:
      handle = FUN_0029a1d0((u32)gEffectSelectedUnits[1]);
      FUN_002a38f0(0x27,handle,1);
      break;
    }
    if (parameters->enabled != 0) {
      for (side = 0; side < 2; side++) {
        const BtlUnitList *list = &gBtl->unitLists[side];
        for (node = list->head; node != NULL; node = node->next) {
          if (node->datUnit != NULL && !datCalcIsDead(node->datUnit, 0)) {
            btlUnit0027f7c0(node, &position, &rotation, NULL);
            btlUnitSetPos(node, &position);
            btlUnitSetRot(node, &rotation);
            func_002831c0(node, 0);
            btlUnitAnimate(node, node->unk_9e0, 0, node->unk_9e4, node->unk_9e8);
          }
        }
      }
    }
  }
  return;
}


// FUN_00357710


void FUN_00357710(void)


{

  H_Pad_StopRumble();

  return;

}


// FUN_00357730
void mdlEffectStartRumble(u8 *command)
{
    const MdlEffectCommand *effect = (const MdlEffectCommand *)command;
    const MdlEffectRumbleParams *params = (const MdlEffectRumbleParams *)effect->parameters;

    if (effect->counter == 0) {
        H_Pad_StartRumblePattern(params->duration, params->intensity, params->onFrames, params->offFrames);
    }
}


// FUN_00357770
u32 FUN_00357770(u32 kind, u32 source)
{
    u32 raw;
    int size;
    MdlEffectKindBlock40 *block;

    size = gEffKindBlockKinds[kind & 0xffff].allocationSize;
    raw = (u32)RwMalloc(size + sizeof(MdlEffectKindBlock40), 0x40000);
    block = (MdlEffectKindBlock40 *)raw;
    block->payload = (u8 *)(block + 1);
    block->state = 0;
    block->kind = kind & 0xffff;
    block->color = 0x80808080;
    block->scale = 1.0f;
    __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(block) : "memory");
    __asm__ volatile ("sqc2 vf0, 16(%0)" : : "r"(block) : "memory");
    memcpy(block->payload, (void *)source, size);
    return raw;
}


// FUN_00357830
u32 FUN_00357830(int object)
{
    MdlEffectSpawnSource *source;
    u32 relA;
    u32 relB;
    u32 extra;
    u32 argument;
    u32 effect;
    u16 kind;

    source = (MdlEffectSpawnSource *)object;
    relA = mdlEffectResolveRelPtrA((int)(object));
    relB = mdlEffectResolveRelPtrB((int)(object));
    argument = source->argument;
    extra = source->extra;
    kind = source->kind;
    effect = FUN_00357770(kind, relA);
    if (gBtl != 0) {
        if (gEffKindBlockKinds[kind & 0xffff].create != (code)0) {
            extra = gEffKindBlockKinds[kind & 0xffff].create(relA, argument, relB, extra);
            ((MdlEffectKindObject *)effect)->payload = extra;
        }
        if (gEffKindBlockKinds[kind & 0xffff].setup != (code)0) {
            gEffKindBlockKinds[kind & 0xffff].setup(effect);
        }
    }
    return effect;
}


/* Retail sibling body starts at offset 0xB0 from 0x00357CE0. */
// FUN_00357930
void FUN_00357930(u32 object)
{
    MdlEffectKindObject *effect;

    effect = (MdlEffectKindObject *)object;
    if (gBtl != 0) {
        if (gEffKindBlockKinds[effect->kind].release != (code)0) {
            gEffKindBlockKinds[effect->kind].release(effect->payload);
        }
    }
    RwFree((void *)(object));
}

/* Retail sibling body starts at offset 0xC0 from 0x00357CE0. */
// FUN_003579B0
MdlEffectKindBlock40 *mdlEffectCloneKindBlock(const MdlEffectKindBlock40 *source)
{
    MdlEffectKindBlock40 *clone;
    u32 kind;
    u8 *spawnData;
    u8 *payload;
    s32 size;
    s32 sourceKind;

    sourceKind = source->kind;
    if (gEffKindBlockKinds[sourceKind].cloneFromRecord == NULL) {
        MdlEffectKindBlock40 *created;
        spawnData = source->payload;
        kind = (u16)sourceKind;
        created = (MdlEffectKindBlock40 *)FUN_00357770(kind, (u32)spawnData);
        if (gBtl != 0) {
            u16 dispatchId = kind;
            if (gEffKindBlockKinds[dispatchId].create != NULL) {
                created->userData = gEffKindBlockKinds[dispatchId].create(spawnData, 0, 0, 0);
            }
            if (gEffKindBlockKinds[dispatchId].setup != NULL) {
                gEffKindBlockKinds[dispatchId].setup(created);
            }
        }
        /* Publish the initialized block after the optional battle callbacks. */
        clone = created;
    } else {
        payload = source->payload;
        kind = (u16)sourceKind;
        size = gEffKindBlockKinds[kind].allocationSize;
        clone = RwMalloc(size + sizeof(*clone), 0x40000);
        clone->payload = (u8 *)(clone + 1);
        clone->state = 0;
        clone->kind = kind;
        clone->color = 0x80808080;
        clone->scale = 1.0f;
        __asm__ volatile ("sqc2 vf0, 0(%0)" : : "r"(clone) : "memory");
        __asm__ volatile ("sqc2 vf0, 16(%0)" : : "r"(clone) : "memory");
        memcpy(clone->payload, payload, size);
        clone->userData = gEffKindBlockKinds[source->kind].cloneFromRecord(source);
        if (gEffKindBlockKinds[source->kind].setup != NULL) {
            gEffKindBlockKinds[source->kind].setup(clone);
        }
    }
    return clone;
}

/* Retail sibling body starts at offset 0xD0 from 0x00357CE0. */
// FUN_00357BA0
void FUN_00357ba0(int object)
{
    MdlEffectKindObject *effect;

    effect = (MdlEffectKindObject *)object;
    if (gBtl != 0) {
        if (gEffKindBlockKinds[effect->kind].setup != (code)0) {
            gEffKindBlockKinds[effect->kind].setup(object);
        }
        effect->state = 0;
    }
}

/* Retail sibling body starts at offset 0xE0 from 0x00357CE0. */
// FUN_00357C10
void FUN_00357c10(int object)
{
    MdlEffectKindObject *effect;

    effect = (MdlEffectKindObject *)object;
    if (gBtl != 0) {
        if (gEffKindBlockKinds[effect->kind].advance != (code)0) {
            gEffKindBlockKinds[effect->kind].advance(object);
        }
        effect->state = effect->state + 1;
    }
}

/* Retail sibling body starts at offset 0x290 from 0x003571C0. */
// FUN_00357C80
void FUN_00357c80(int object)
{
    MdlEffectKindObject *effect;

    effect = (MdlEffectKindObject *)object;
    if (gBtl != 0) {
        if (gEffKindBlockKinds[effect->kind].update != (code)0) {
            gEffKindBlockKinds[effect->kind].update(object);
        }
    }
}

/* Retail sibling body starts at offset 0x2B0 from 0x003571C0. */
// FUN_00357CE0
void FUN_00357ce0(int object)
{
    MdlEffectKindObject *effect;

    effect = (MdlEffectKindObject *)object;
    if (gBtl != 0) {
        if (gEffKindBlockKinds[effect->kind].advance != (code)0) {
            gEffKindBlockKinds[effect->kind].advance(object);
        }
        effect->state = effect->state + 1;
    }
    if ((gBtl != 0) &&
        (gEffKindBlockKinds[effect->kind].update != (code)0)) {
        gEffKindBlockKinds[effect->kind].update(object);
    }
}
// FUN_00357D90
u_long128 FUN_00357d90(u_long128 *dst,const u_long128 *src)
{
  u_long128 value = *(u_long128 *)src;
  *(u_long128 *)dst = value;
  return value;
}

/* Retail sibling body starts at offset 0x80 from 0x0034B600. */
// FUN_00357DA0
u_long128 FUN_00357da0(u_long128 *destination, u_long128 *source) {
    return destination[1] = *source;
}

/* Retail sibling body starts at offset 0x90 from 0x0034B600. */
// FUN_00357DB0
void FUN_00357db0(u8 *instance, s32 packedColor) {
    ((EffThunderInstance *)instance)->packedColor = packedColor;
}

/* Retail sibling body starts at offset 0xA0 from 0x0034B600. */
// FUN_00357DC0
void FUN_00357dc0(u8 *instance, f32 scale) {
    ((EffThunderInstance *)instance)->scale = scale;
}


/* Both entry points forward their incoming argument registers to FUN_00321140 and
 * are called with zero, one or two arguments (the K&R declarations above), so
 * their definitions sit after the last caller. */
// FUN_00323860
void FldBootChain_Start(void *block, u32 slot) {
    FUN_00321140(block, slot);
}

// FUN_003243D0
void FUN_003243d0(void *block, u32 slot) {
    FUN_00321140(block, slot);
}

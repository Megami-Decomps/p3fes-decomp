#ifndef MDL_EFFECT_H
#define MDL_EFFECT_H

#include "rw/rwcore.h"
#include "tmx.h"

struct MdlEffectNode;
struct MdlEffectSpriteInstance;
struct MdlEffectRoot;
struct EffectVuVector;
struct BtlUnit;
struct EffGeometryBlock;
struct MdlEffectCameraTexture;

/* The effect-tree API the battle units call (definitions in mdlEffect.c); the battle code holds the effect root as a struct MdlEffectRoot* (BtlEffectNode::effect, btlFormation's item tables). */
struct MdlEffectRoot* FUN_00324bd0(void* data);
struct MdlEffectRoot* FUN_00325920(const struct MdlEffectRoot* source);
void FUN_00325d60(void* effect, const struct EffectVuVector* rotation);
void FUN_00325500(struct MdlEffectRoot* root);
void mdlEffectApplyPackedColor(struct MdlEffectRoot* root, u32 color);
void mdlEffectSetChildScales(void* object, f32 scale);
void mdlEffectSetSelectedUnitsPair(struct BtlUnit* first, struct BtlUnit* second);
void mdlEffectSetSelectedUnitsTriple(struct BtlUnit* first, struct BtlUnit* second, struct BtlUnit* third);

/* Texture pack loaded during model-effect initialization. */
extern RwTexture *gEffectTextures[22];
RwTexture *mdlEffectGetTexture(u32 index);
RwTexture *mdlFileCreateTmxTexture(const TmxHeader *image);

void mdlEffectSetEulerRotation(struct MdlEffectNode* effect, f32 angleX, f32 angleY, f32 angleZ);
void mdlEffectSetMatrixPose(struct MdlEffectNode* effect, const RwMatrix* matrix);
void mdlEffectSetPackedColor(void *object, const RwRGBA *packedColor);
void mdlEffectGetPackedColor(void *object, RwRGBA *color);
void mdlEffectSeqStart(s32 duration, s16 sequenceId);
void mdlEffectSeqStop(void);
void FUN_0034fd30(void* effect);
void mdlEffectSetChildPositionVec(void *object, const f32 *position);
void* FUN_0034fcd0(const void* source);
void FUN_0034fcf0(void* effect);
void FUN_0034fd10(void* effect);
void* FUN_0034fd50(void* source);
void FUN_0034ff70(void* effect, f32 value);
void FUN_0034fd30(void* effect);
void mdlEffectBuildObjectMatrix(void* object, RwMatrix* matrix);
void kwlnSetDrawLayer(u16 layer);
u16 kwlnGetDrawLayer(void);

/* Copy the camera origin to a 16-byte VU vector. */
void mdlEffectCopyCameraPosition(struct EffectVuVector* output);
void mdlFileEmitMaskedFrame1Packet(void);
void mdlFileRestoreFrame1Packet(void);
struct EffMultipartBlock;
void mdlEffectDestroyMultipartGeometry(struct EffMultipartBlock* block);
u32 mdlEffectStartCrossfade(u16 slot);
void FUN_00321320(RwMatrix *matrix);
void FUN_003252a0(void* effect);
void FUN_00325c10(void *effect, f32 *position);
void FUN_00350080(u32 row);
void FUN_0034fdb0(u8 *effect, u16 row);
void FUN_003257e0(void *effect);


void mdlEffectDrawModelChildren(struct MdlEffectSpriteInstance *instance);

void mdlEffectQueueGeometryBlock(struct EffGeometryBlock *block, u32 slot);

#endif

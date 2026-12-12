#ifndef MDL_EFFECT_H
#define MDL_EFFECT_H

#include "rw/rwcore.h"
#include "tmx.h"

struct MdlEffectSpriteInstance;
struct MdlEffectRoot;
struct EffectVuVector;
struct BtlUnit;
struct EffGeometryBlock;
struct MdlEffectCameraTexture;

/* The effect-tree API the battle units call (definitions in mdlEffect.c); the battle code holds the effect root as a struct MdlEffectRoot* (BtlEffectNode::effect, btlFormation's item tables). */
struct MdlEffectRoot* mdlEffectBuildFromResource(void* data);
struct MdlEffectRoot* mdlEffectCloneWithNodes(const struct MdlEffectRoot* source);
void mdlEffectSetChildRotations(struct MdlEffectRoot *root, const struct EffectVuVector* rotation);
void mdlEffectFlushTreeFrame(struct MdlEffectRoot* root);
void mdlEffectApplyPackedColor(struct MdlEffectRoot* root, u32 color);
void mdlEffectSetChildScales(struct MdlEffectRoot *root, f32 scale);
void mdlEffectSetSelectedUnitsPair(struct BtlUnit* first, struct BtlUnit* target);
void mdlEffectSetSelectedUnitsTriple(struct BtlUnit* first, struct BtlUnit* second, struct BtlUnit* third);

/* Texture pack loaded during model-effect initialization. */
extern RwTexture *gEffectTextures[22];
RwTexture *mdlEffectGetTexture(u32 index);
RwTexture *mdlFileCreateTmxTexture(const TmxHeader *image);

void mdlEffectSetEulerRotation(struct MdlEffectRoot *effect, f32 angleX, f32 angleY, f32 angleZ);
void mdlEffectSetMatrixPose(struct MdlEffectRoot *effect, const RwMatrix* matrix);
void mdlEffectSetPackedColor(void *object, const RwRGBA *packedColor);
void mdlEffectGetPackedColor(void *object, RwRGBA *color);
void mdlEffectStartShakeSequence(s32 duration, s16 sequenceId);
void mdlEffectStopShakeSequence(void);
void mdlEffectCommitAndAdvance(void* effect);
void mdlEffectSetChildPositionVec(struct MdlEffectRoot *object, const f32 *position);
struct MdlEffectRoot *mdlEffectCreateFromResource(const void* source);
void mdlEffectDestroy(struct MdlEffectRoot *effect);
void mdlEffectReset(struct MdlEffectRoot *effect);
struct MdlEffectRoot *mdlEffectClone(const struct MdlEffectRoot *source);
void mdlEffectSetUniformScale(struct MdlEffectRoot *effect, f32 value);
void mdlEffectCommitAndAdvance(void* effect);
void mdlEffectBuildObjectMatrix(void* object, RwMatrix* matrix);
void kwlnSetDrawLayer(u16 layer);
u16 kwlnGetDrawLayer(void);

/* Copy the camera origin to a 16-byte VU vector. */
void mdlEffectCopyCameraPosition(struct EffectVuVector* output);
void mdlFileEmitMaskedFrame1Packet(void);
void mdlFileRestoreFrame1Packet(void);
void mdlFileEmitClamp1Packet(u64 value);
void mdlFileRestoreClamp1Packet(void);
struct EffMultipartBlock;
void mdlEffectDestroyMultipartGeometry(struct EffMultipartBlock* block);
u32 mdlEffectStartCrossfade(u16 slot);
void mdlEffectRequestCustomLayerMatrix(RwMatrix *matrix);
void mdlEffectCommitTreeFrame(struct MdlEffectRoot *root);
void mdlEffectSetChildPositions(struct MdlEffectRoot *root, f32 *position);
void mdlEffectClearLayer(u32 row);
void mdlEffectAdvanceAndFlushInLayer(struct MdlEffectRoot *effect, u16 row);
void mdlEffectDestroyWithNodes(struct MdlEffectRoot *effect);


s32 mdlEffectGetFrameCount(const struct MdlEffectRoot *instance);
void mdlEffectDrawModelChildren(struct MdlEffectSpriteInstance *instance);

void mdlEffectQueueGeometryBlock(struct EffGeometryBlock *block, u32 slot);

#endif

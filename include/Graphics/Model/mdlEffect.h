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
struct MdlEffectRoot* mdlEffectBuildFromResource(void* data);
struct MdlEffectRoot* mdlEffectCloneWithNodes(const struct MdlEffectRoot* source);
void mdlEffectSetChildRotations(void* effectData, const struct EffectVuVector* rotation);
void mdlEffectFlushTreeFrame(struct MdlEffectRoot* root);
void mdlEffectApplyPackedColor(struct MdlEffectRoot* root, u32 color);
void mdlEffectSetChildScales(void* object, f32 scale);
void mdlEffectSetSelectedUnitsPair(struct BtlUnit* first, struct BtlUnit* target);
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
void mdlEffectCommitAndAdvance(void* effect);
void mdlEffectSetChildPositionVec(void *object, const f32 *position);
void* mdlEffectCreateFromResource(const void* source);
void mdlEffectDestroy(void* effect);
void mdlEffectStart(void* effect);
void* mdlEffectClone(void* source);
void mdlEffectSetUniformScale(void* effect, f32 value);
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
void mdlEffectCommitTreeFrame(void* effect);
void mdlEffectSetChildPositions(void *effect, f32 *position);
void mdlEffectClearLayer(u32 row);
void mdlEffectAdvanceAndFlushInLayer(u8 *effect, u16 row);
void mdlEffectDestroyWithNodes(void *effect);


void mdlEffectDrawModelChildren(struct MdlEffectSpriteInstance *instance);

void mdlEffectQueueGeometryBlock(struct EffGeometryBlock *block, u32 slot);

#endif

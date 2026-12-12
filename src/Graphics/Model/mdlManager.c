#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "rw/rpworldTypes.h"
#include "Graphics/Model/mdlManager.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "include_asm.h"
#include "Graphics/Model/mdlFile.h"
#include "Graphics/Model/mdlEffectList.h"
#include "rw/rpworld.h"
#include "rw/rphanim.h"
#include "rw/rpusrdat.h"
#include "libm.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_clump.h"
#include "temporary.h"
#include "h_cdvd.h"
#include "Graphics/Model/mdlManagerTwinTypes.h"
#include "Kosaka/Field/k_fldrc.h"
#include "sce/eestruct.h"
#include "h_sfd_async.h"
#include "rw/rwResourceStream.h"
#include "Graphics/Effect/eff_afpack.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "rw/rpmatfx.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void* mdlAtomicSetSkinHierarchy(void* atomic, void* hierarchy);
RpHAnimHierarchy* func_00466480(RpHAnimHierarchy* parent, s32 startNode, u32 flags, s32 maxKeyFrameSize);
void mdlSetupUvAnims(MdlTrackAnim* uvControl, RpClump* clump);
void mdlCueRetain(void* dst, const void* src);

f32 gFrameDuration = (1.0f / 30.0f);   // 007cadd4. 33.3ms. Not sure where to place this

static Model* sMdlListTails[MODEL_TYPE_MAX]; // 009571f0. Tails of each model type
typedef struct MdlShortVec8 {
    short values[8];
} MdlShortVec8;
typedef struct MdlShortVec10 {
    short values[10];
} MdlShortVec10;

void mdlStreamInit(Model* mdl);
void mdlStreamSetRmdFileMemory(Model* mdl, const MdlRmdFileMemory* rmd);
void mdlStreamRequestCdvd(Model* mdl, const char* path);
void mdlStreamDestroy(Model* mdl);
void mdlAttachedWpnSetHelperId(Model* mdl, u16 wpnIdx, s32 value);
void mdlStreamSetPacked(Model* mdl, u32 value);
void mdlClumpEnableEnvMapState(void* clump);
extern RwSphere* func_004912b0(void* atomic);
extern void mdlAttachmentMarkDirty(void* attachment);
extern void func_00320640(u32 track, f32 start, f32 end);
extern void mdlEffectDrawImmediateLayer(s32 mode);

extern RwMatrix* FUN_004c2f30(RwMatrix* dst, const RwMatrix* left, const RwMatrix* right);
extern s32 K_Clump_CountIntUsrData(void* object, const char* name);
void func_00320290(void* resource);
void mdlAnimSlotInit(MdlAnimSlot* slot);
void mdlAnimSlotRelease(MdlAnimSlot* slot);
void mdlReleaseAnimEntryTable(MdlAnimEntryTable* table);
void mdlReleaseBlendTrack(MdlAnimResource* table);
void mdlUvAnimSet(RpClump* clump, MdlAnimControl* state, s16 id, u16 blendFrameCount, u16 flags);
void mdlAnimSlotSet(MdlAnimSlot* slot, s16 id, u16 blendFrameCount, u16 flags);
RtAnimInterpolator* func_004b6e10(s32 numNodes, s32 maxKeyFrameSize);
void func_004b7020(RtAnimInterpolator* interpolator, RtAnimInterpolator* source);
u32 mdlAnimHasEntry(Model* mdl, u16 slotIdx, s16 id);
void mdlSetAttachedWpnParentMatrix(Model* mdl, RwMatrix* matrix);
void mdlDrawPlanarShadow(Model* mdl);
MdlAnimSlot* mdlAnimSlotUpdate(MdlAnimSlot* slot, MdlAnimSlot* previous);
extern void func_004b7510(RtAnimInterpolator* current, RtAnimInterpolator* from, RtAnimInterpolator* to, MdlAnimEntryTable* table, f32 blend);
void mdlCueOwnerUpdate(MdlCueOwner* owner);
u32 mdlStreamAdvance(Model* mdl);
void func_0031ded0(void* data);
void* mdlEffectListCopy(void* list);
void* mdlCloneSharedWrapper(void* wrapper);
void* mdlMatAnimListCreate(void);
extern u8 DAT_0077e4e0[];
void* func_004b7760(void* list, void* dictionary);
void func_0031dda0(void* data, const RwV3d* scale);
void FUN_004cb7f0(RwFrame* frame, const RwMatrix* matrix, u32 combineOp);
void func_004b74c0(RtAnimInterpolator* interpolator, f32 time);
extern void func_004b74c0(RtAnimInterpolator* interpolator, f32 time);
extern u32 func_00469030(u32 material);
extern RtAnimAnimation* func_004b77f0(void* resource, const char* name);
extern void func_004b92d0(RtAnimAnimation* animation);
extern s32 func_004b6dd0(RtAnimAnimation* animation);
extern void func_004b9350(RtAnimAnimation* animation);
extern void func_004b96f0(u32 object, RtAnimAnimation* animation, s32 type);
extern RtAnimInterpolator* func_004b97b0(u32 object, s32 type);
extern void func_004b7240(RtAnimInterpolator* interpolator, f32 frame);
extern void func_004b9370(u32 object);
extern void func_00468ea0(u32 object, s32 effect);
extern void func_004699b0(u32 object, s32 a, s32 b);
extern void func_004b97d0(u32 object, s32 a, s32 b);
extern u32 func_00466710(void* frame);
extern s32 func_00466720(void* frame);
extern void mdlMatAnimApplyWithPivot(u8 **list, f32 scale1, f32 scale2);
extern void mdlMatAnimBlendLists(int *oldTrack, f32 oldTime, f32 otherTime, f32 blendFactor, int *currentTrack);
extern void func_00320380(int *track, f32 sampleTime);
extern void func_00320770(int *track);
extern f32 func_00320810(void* animation);
void mdlSetupLoadedClump(Model* mdl);
u32 mdlFindFrameHierarchy(void* frame, u32* hierarchyOut);
extern void FUN_004932c0(u32 object, u32 callback, u32 data);

/* Removing this loses FUN_00311310 (MATCH nd0 -> MISMATCH nd178) - measured W161. */

extern s32 FUN_0048a2a0(s32 object, s32 hierarchy);
u64 RpClumpForAllAtomics(void *clump,void *callback,void *data);
typedef int (*code)(...);
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#define CONCAT11(hi, lo) ((u16)((((u16)(u8)(hi)) << 8) | (u8)(lo)))
extern s32 func_0048ef30(RpUserDataArray* array);
extern char* func_0048ef80(RpUserDataArray* array, s32 index);
u32 mdlHierarchyUpdateWithLookAt(RpHAnimHierarchy* hierarchy, MdlAnimSlot* slot, MdlLookAt* lookAt, RwMatrix* parentMatrix);
void mdlHierarchyScaleHook(u8* matrix, int keyFrame);
void mdlHierarchyUpdateWithScaleKey(RpHAnimHierarchy *hierarchy, MdlAnimSlot *slot);
void* mdlSetupAtomicMatFX(void* atomic, void* data);
RtAnimInterpolator* mdlAnimSlotLoopCallback(RtAnimInterpolator* animation, void* data);
void mdlTrackPlayerUpdate(MdlTrackPlayer *player, MdlAnim *anim);
int mdlAppendUniqueListEntry(int entry, void* listData);
void* mdlForEachAtomicListEntry(void* atomic, void* data);
void* mdlAnimLoopRewind(void* interpolator, u16* control);
RtAnimInterpolator* mdlAnimLoopCallback(RtAnimInterpolator* animation, void* control);
const char* mdlGetMaterialNameUserData(void* material);
void* mdlSetupMatFXMaterials(void* atomic, void* data);
void* mdlFindFrameById(void* object, void* data);
int mdlComputeAttachMatrix(RwMatrix* destination, MdlRuntimeBlock* tableData, u32 attachmentId, RpClump* clumpData);
void* mdlEnsureAtomicMatColors(void* atomic, void* data);
void* mdlMatColorScaleCallback(void* atomic, void* context);
void mdlClumpApplyMatColorScale(RpClump* clump, const RwRGBA* color, u16 flags);
u32 mdlMatColorUncoloredCallback(void* atomic, u32* uncolored);
void* mdlDoubleAtomicEntryW(void* atomic);
u32 mdlStreamParseChunks(Model* mdl);
u32 mdlStreamPollRequests(Model* mdl);
/* ---- plausible declarations ---- */

typedef struct MdlMaterial {
    void *texture;
    RwRGBA color;
    void *pipeline;
    RwV3d surfaceProperties;
} MdlMaterial;

typedef struct MdlGeometry {
    u8 pad00[8];
    u32 flags;
    u8 pad0C[0xC];
    s32 morphTargetCount;
    s32 texCoordSetCount;
    MdlMaterial **materials;
    u32 count;
    u8 pad28[0x34];
    u8 *morphTargets;
} MdlGeometry;
void mdlSetupMatFXMaterial(MdlMaterial* material);
extern void* func_0046a890(u32 pipelineId);
void mdlAnimResourceSetUpdate(MdlAnimResourceSet* res, Model* mdl);
void mdlDestroyAttachedWpn(Model* mdl, u16 wpnIdx);
void mdlCreateAttachedWpnFromRmdMemory(Model* mdl, u16 wpnIdx, u16 type, u16 id, void* rmdMemory, u32 rmdSize, u32 readMode);
void* mdlAtomicRefreshMatFXMode(struct RpAtomic* atomic);
void mdlUvAnimSetTime(MdlTrackAnim* state, f32 frame);
u32 mdlFileAttachWeaponsForPcModel(Model *mdl);
typedef struct MdlAnimKeyState {
    u32 keyframeIdx; // 0x00
    RwV3d vec;       // 0x04
    f32 scaleX;      // 0x10 // Provisional name: overlay name of MdlAnim.scaleChunkX: three struct views alias the word
    f32 scaleYZRatio;      // 0x14 // Provisional name: overlay name of MdlAnim.scaleChunkY: three struct views alias the word
} MdlAnimKeyState;
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void mdlKeyFrameBlendCopy(void* destination, void* source, void* second, RwReal alpha);
void mdlKeyFrameInterpolateCopy(void* destination, void* source, void* next, RwReal time, void* customData);
void mdlKeyFrameBlendNoop(void* destination, void* source, void* second, RwReal alpha);
void mdlKeyFrameInterpolateNoop(void* destination, void* source, void* next, RwReal time, void* customData);


/* What mdlHierarchyUpdateWithScaleKey leaves for mdlHierarchyScaleHook while it drives a hierarchy: the callback
 * the hook wraps, the interpolated keyframes to scale, and the slot's scale. 0x18 bytes at
 * 0x009571b0 (config/symbols_recovered.txt). */
typedef struct MdlHierarchyScaleState {
    RtAnimKeyFrameApplyCallBack baseApplyCB; // 0x00
    s32 scaleKeyFrame;                       // 0x04. Keyframe whose matrix is scaled after the callback
    s32 translateKeyFrame;                   // 0x08. Keyframe whose translation is scaled first; 0 when the slot is paused
    RwV3d* scale;                            // 0x0c. MdlAnimKeyState.vec
    f32 scaleX;                              // 0x10. MdlAnimKeyState.unk_10 // Provisional name: three struct views alias the word under different names (chunk scale vs key scale)
    f32 scaleYZRatio;                              // 0x14. MdlAnimKeyState.unk_14 // Provisional name: three struct views alias the word under different names (chunk scale vs ratio)
} MdlHierarchyScaleState;
extern MdlHierarchyScaleState gMdlHierarchyScale;


#pragma opt_loop_invariants on
/* Allocate an animation entry table (header + `animCount` zeroed 0x50-byte entries, reference count 1, identity
 * matrices). One table is made lazily per animation slot while the model stream is parsed. */
// FUN_00311310
MdlAnimEntryTable* mdlCreateAnimEntryTable(u16 animCount)
{
    MdlAnimEntryTable* table;
    u32 size;
    u32 i;
    f32 one;
    u32 matrixFlags;

    size = animCount * sizeof(MdlAnimEntry) + sizeof(MdlAnimEntryTable);
    table = (MdlAnimEntryTable*)RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(table, 0, size);

    table->entries = (MdlAnimEntry*)(table + 1);
    table->count = animCount;

    one = 1.0f;
    matrixFlags = rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
    for (i = 0; i < table->count; i++)
    {
        table->entries[i].identityMat.right.x = table->entries[i].identityMat.up.y =
            table->entries[i].identityMat.at.z = one;
        table->entries[i].identityMat.right.y = table->entries[i].identityMat.right.z =
            table->entries[i].identityMat.up.x = 0.0f;
        table->entries[i].identityMat.up.z = table->entries[i].identityMat.at.x =
            table->entries[i].identityMat.at.y = 0.0f;
        table->entries[i].identityMat.pos.x = table->entries[i].identityMat.pos.y =
            table->entries[i].identityMat.pos.z = 0.0f;
        table->entries[i].identityMat.flags |= matrixFlags;
    }

    table->refCount = 1;

    return table;
}
#pragma opt_loop_invariants reset


/* Per-frame update of one animation slot's resource set: swap in the pending effect list / attachment, push scale and
 * model into them, tick the delay. */
// FUN_00311480
void mdlAnimResourceSetUpdate(MdlAnimResourceSet* resources, Model* mdl)
{
    void* effects;
    void* attachment;

    effects = resources->effects;
    if (resources->pendingEffects != effects) {
        if (effects != NULL) {
            func_0031df80(effects);
        }
        if (resources->pendingEffects != NULL) {
            func_0031ded0(resources->pendingEffects);
        }
        resources->effects = resources->pendingEffects;
    }
    if ((resources->effects != NULL) && (resources->delay == 0)) {
        func_0031dda0(resources->effects, &resources->scale);
        mdlEffectListUpdatePoses(resources->effects, mdl);
    }
    if (resources->attachmentDirty != 0) {
        attachment = resources->attachment;
        if (attachment != NULL) {
            func_0031e2c0(attachment);
        }
        if (resources->pendingAttachment != NULL) {
            func_0031e270(resources->pendingAttachment, mdl);
        }
        resources->attachment = resources->pendingAttachment;
        resources->attachmentDirty = 0;
    }
    if ((resources->attachment != NULL) && (resources->delay == 0)) {
        func_0031e1b0(resources->attachment, mdl);
    }
    if (resources->delay > 0) {
        resources->delay--;
    }
}


// FUN_003115A0
u32 mdlFindFrameHierarchy(void* frame, u32* hierarchyOut)
{
    u32 hierarchy;

    hierarchy = func_00466710(frame);
    if (hierarchy == 0) {
        func_004cb6e0(frame, (void (*)())mdlFindFrameHierarchy, hierarchyOut);
        return (u32)frame;
    }
    *hierarchyOut = hierarchy;
    return 0;
}

// Provisional name: the verb / noun is the lane's wording for: Atomic callback: bind the model's hierarchy to the atomic's skin, no P3 string names the step
// FUN_00311610
void* mdlAtomicSetSkinHierarchy(void* atomic, void* hierarchy)
{
    FUN_0048a2a0((s32)atomic, (s32)hierarchy);
    return atomic;
}

/* Blend two animation interpolators' current keyframes for one frame with blend factor `alpha` (the slot update
 * passes 1.0 when a lower slot's pose is layered under this one). P4 twin mdlBlendAnimInterpolators. */
// FUN_00311640
u32 mdlBlendAnimInterpolators(RtAnimInterpolator* destination, RtAnimInterpolator* first,
                  RtAnimInterpolator* second, f32 blend)
{
    s32 frame;
    s32 offset2;
    s32 offset3;
    s32 offset4;
    f32 alpha;
    u8* out;
    u8* in1;
    u8* in2;

    offset2 = destination->offsetInParent;
    offset3 = first->offsetInParent;
    offset4 = second->offsetInParent;
    for (frame = offset2; frame < destination->numNodes + destination->offsetInParent; frame++)
    {
        in2 = (u8*)(second + 1) + second->currentInterpKeyFrameSize * (frame - offset4);
        out = (u8*)(destination + 1) + destination->currentInterpKeyFrameSize * (frame - offset2);
        in1 = (u8*)(first + 1) + first->currentInterpKeyFrameSize * (frame - offset3);
        alpha = ((MdlKeyFrame *)in2)->blendWeight;
        destination->keyFrameBlendCB(out, in1, in2,
                                 blend * alpha);
    }
    return 1;
}

/* The x^13 sine coefficient (1.589691e-10) sits in three retail slots, read by different slerp copies (docs/tu_split.md section 11). */
extern f32 sMdlManagerSinC13A; /* 0x007CAE3C: the first from/to weight pair of mdlHierarchyUpdateWithLookAt */
extern f32 sMdlManagerSinC13B; /* 0x007CAE48: the second weight pair of mdlHierarchyUpdateWithLookAt */
extern f32 sMdlManagerSinC13C; /* 0x007CAF10: mdlDrawPlanarShadow */

/* Hierarchy pose update: RpHAnimHierarchyUpdateMatrices with the mdl look-at controller spliced in.
 * The node with id MDL_HANIM_NODE_ID_LOOKAT has its rotation driven by MdlLookAt instead of the
 * animation: aim at the target within the pitch and yaw limits, then slerp the controller's rotation
 * toward it (func_004be310 builds the slerp cache, the weights use the sine polynomial).
 * measured: opt_loop_invariants on + opt_propagation off + opt_pulloutconstants off, together, match
 * retail (any one removed: 492 / 40 / 751 edit instructions); RwMatrix uses the PS2 RenderWare 3.7
 * SDK's 16-byte alignment (RWALIGN(RwMatrix, rwMATRIXALIGNMENT) in rw/rwplcore.h), placing the
 * spilled parentMatrix parameter at retail's 0x110($sp). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
#pragma opt_pulloutconstants off
// Provisional name: the verb / noun is the lane's wording for: Hierarchy pose update with the head look-at controller applied ..., no P3 string names the step
// FUN_00311730
u32 mdlHierarchyUpdateWithLookAt(RpHAnimHierarchy* hierarchy, MdlAnimSlot* slot, MdlLookAt* lookAt,
                  RwMatrix* parentMatrix)
{
    s32 keyFrameSize;
    RtAnimKeyFrameApplyCallBack applyKeyFrame;
    s32 limitRotation;
    RwMatrix* nodeParentMatrix;
    RwMatrix* outputMatrix;
    RwFrame* nodeFrame;
    RwFrame* frame;
    u32 hierarchyFlags;
    void* keyFrame;
    RwMatrix** parentStackTop;
    f32 angle;
    s32 nodeIndex;
    RpHAnimNodeInfo* nodeInfo;
    s32 hasParentMatrix;
    RwFrame* parent;
    RtAnimInterpolator* interpolator;
    RwMatrix baseMatrix;
    RwMatrix identityMatrix;
    RwMatrix* parentStack[31];
    RwMatrix scaleMatrix;
    RwMatrix ancestorMatrix;
    RwMatrix frameMatrix;
    RwMatrix axisMatrix;
    RwMatrix rotationMatrix;
    RwMatrix inverseBaseMatrix;
    RwMatrix localMatrix;
    RtQuat rotation;
    RtQuatSlerpCache interpolation;
    RtQuat blendedRotation;
    RtQuat startRotation;
    RtQuat fallbackRotation;
    RwV3d axis;
    RwV3d position;
    RwV3d workingVector;
    RwV3d lookDirection;
    RwV3d eyePoint;

    hasParentMatrix = 0;
    parent = NULL;
    hierarchyFlags = hierarchy->flags;
    if ((hierarchyFlags & rpHANIMHIERARCHYSUBHIERARCHY) != 0 && hierarchy->rootParentOffset != -1) {
        nodeParentMatrix = &hierarchy->parentHierarchy->pMatrixArray[hierarchy->rootParentOffset];
        if ((hierarchyFlags & rpHANIMHIERARCHYUPDATELTMS) != 0 && (hierarchyFlags & rpHANIMHIERARCHYLOCALSPACEMATRICES) != 0) {
            hasParentMatrix = 1;
            parent = hierarchy->parentHierarchy->parentFrame;
        }
    } else if ((hierarchyFlags & rpHANIMHIERARCHYLOCALSPACEMATRICES) != 0) {
        RwMatrixSetIdentity(&identityMatrix);
        nodeParentMatrix = &identityMatrix;
        if ((hierarchyFlags & rpHANIMHIERARCHYUPDATELTMS) != 0) {
            hasParentMatrix = 1;
            parent = hierarchy->parentFrame;
        }
    } else {
        hasParentMatrix = 1;
        parent = hierarchy->parentFrame;
        nodeParentMatrix = &baseMatrix;
    }
    if (hasParentMatrix != 0) {
        if (parent != NULL && parent->object.parent != NULL) {
            frame = parent->object.parent;
            if (RwFrameDirty(frame) == 0) {
                baseMatrix = *RwFrameGetLTM(frame);
            } else {
                baseMatrix = frame->modelling;
                for (frame = frame->object.parent; frame != NULL; frame = frame->object.parent) {
                    ancestorMatrix = baseMatrix;
                    RwMatrixMultiply(&baseMatrix, &ancestorMatrix, &frame->modelling);
                }
            }
        } else {
            RwMatrixSetIdentity(&baseMatrix);
        }
    }
    if ((hierarchyFlags & rpHANIMHIERARCHYUPDATELTMS) != 0 &&
        (hierarchy->parentFrame->root->object.privateFlags &
         (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)) == 0) {
        RwLinkList* dirtyList = &RWSRCGLOBAL(dirtyFrameList);

        hierarchy->parentFrame->root->inDirtyListLink.next = dirtyList->link.next;
        hierarchy->parentFrame->root->inDirtyListLink.prev = &dirtyList->link;
        dirtyList->link.next->prev = &hierarchy->parentFrame->root->inDirtyListLink;
        dirtyList->link.next = &hierarchy->parentFrame->root->inDirtyListLink;
        hierarchy->parentFrame->root->object.privateFlags |= rwFRAMEPRIVATEHIERARCHYSYNCOBJ;
    }
    interpolator = hierarchy->currentAnim;
    applyKeyFrame = interpolator->keyFrameApplyCB;
    keyFrameSize = interpolator->currentInterpKeyFrameSize;
    parentStackTop = &parentStack[1];
    nodeInfo = hierarchy->pNodeInfo;
    outputMatrix = hierarchy->pMatrixArray;
    /* runtime-sized blobs: stride from interpolator->currentInterpKeyFrameSize */
    keyFrame = rtANIMGETINTERPFRAME(interpolator, 0);
    nodeIndex = 0;
    while (nodeIndex < hierarchy->numNodes) {
        if (func_00464760 == applyKeyFrame) {
            RpHAnimKeyFrameToMatrixMacro(&frameMatrix, keyFrame);
        } else {
            applyKeyFrame(&frameMatrix, keyFrame);
        }
        switch (hierarchy->pNodeInfo[nodeIndex].nodeID) {
        case MDL_HANIM_NODE_ID_LOOKAT:
        {
            s32 angleLimited;

            if (parentMatrix == NULL && (lookAt->flags & MDLLOOKAT_FLAG_UNK400) == 0) {
                lookAt->flags |= (MDLLOOKAT_FLAG_SNAP | MDLLOOKAT_FLAG_UNK400);
            }
            angleLimited = 0;
            workingVector.x = 1.0f / lookAt->targetScale.x;
            workingVector.y = 1.0f / lookAt->targetScale.y;
            workingVector.z = 1.0f / lookAt->targetScale.z;
            if ((slot->anim.flags & MDLANIM_FLAG_SCALE_KEY) != 0) {
                workingVector.x = workingVector.x * (1.0f / gMdlHierarchyScale.scaleX);
                angle = (1.0f / gMdlHierarchyScale.scaleX) * gMdlHierarchyScale.scaleYZRatio;
                workingVector.y = workingVector.y * angle;
                workingVector.z = workingVector.z * angle;
            }
            scaleMatrix = *nodeParentMatrix;
            RwMatrixScale(&scaleMatrix, &workingVector, rwCOMBINEPRECONCAT);
            RwMatrixMultiply(&localMatrix, &frameMatrix, &scaleMatrix);
            position = localMatrix.pos;
            if (parentMatrix == NULL) {
                RwMatrixScale(&localMatrix, &workingVector, rwCOMBINEPRECONCAT);
                axis.x = 0.0f;
                axis.y = 1.0f;
                axis.z = 0.0f;
                RwMatrixRotate(&rotationMatrix, &axis, 180.0f, rwCOMBINEREPLACE);
                axis.x = 0.0f;
                axis.y = 0.0f;
                axis.z = 1.0f;
                RwMatrixRotate(&rotationMatrix, &axis, -90.0f, rwCOMBINEPOSTCONCAT);
                RwMatrixMultiply(&axisMatrix, &rotationMatrix, &baseMatrix);
                if ((lookAt->flags & MDLLOOKAT_FLAG_NOTARGET) == 0) {
                    if ((lookAt->flags & MDLLOOKAT_FLAG_XY) == 0) {
                        limitRotation = 1;
                        if ((lookAt->flags & MDLLOOKAT_FLAG_XYZ) != 0) {
                            workingVector.x = position.x - lookAt->targetPos.x;
                            workingVector.y = position.y - lookAt->targetPos.y;
                            workingVector.z = position.z - lookAt->targetPos.z;
                        } else {
                            workingVector = lookAt->targetPos;
                            workingVector.x = -workingVector.x;
                            workingVector.y = -workingVector.y;
                            workingVector.z = -workingVector.z;
                        }
                        RwV3dNormalize(&workingVector, &workingVector);
                        RwMatrixInvert(&inverseBaseMatrix, &baseMatrix);
                        RwV3dTransformVector(&workingVector, &workingVector, &inverseBaseMatrix);
                        RwV3dNormalize(&workingVector, &workingVector);
                        eyePoint.x = 0.0f;
                        eyePoint.y = 0.0f;
                        eyePoint.z = -100.0f;
                        RwV3dTransformPoint(&eyePoint, &eyePoint, &scaleMatrix);
                        lookDirection.x = position.x - eyePoint.x;
                        lookDirection.y = position.y - eyePoint.y;
                        lookDirection.z = position.z - eyePoint.z;
                        RwV3dTransformVector(&lookDirection, &lookDirection, &inverseBaseMatrix);
                        RwV3dNormalize(&lookDirection, &lookDirection);
                        {
                            f32 pitch;
                            f32 yaw;
                            f32 baseYaw;
                            f32 basePitch;
                            f32 limit;

                            basePitch = gRadToDegFactor2 * acosf(lookDirection.y) - 90.0f;
                            baseYaw = gRadToDegFactor2 * atan2f(lookDirection.x, lookDirection.z) + 180.0f;
                            pitch = gRadToDegFactor2 * acosf(workingVector.y) - 90.0f;
                            yaw = gRadToDegFactor2 * atan2f(workingVector.x, workingVector.z) + 180.0f;
                            for (pitch = pitch - basePitch; pitch < 0.0f; pitch = pitch + 360.0f) {
                            }
                            for (; pitch > 360.0f; pitch = pitch - 360.0f) {
                            }
                            limit = lookAt->maxPitchAngle;
                            if (!(pitch <= limit) && pitch < 360.0f - limit) {
                                if (pitch < 180.0f) {
                                    pitch = limit;
                                } else {
                                    pitch = 360.0f - limit;
                                }
                                angleLimited = 1;
                            }
                            RwMatrixRotate(&rotationMatrix, &axisMatrix.up, -(pitch + basePitch),
                                           rwCOMBINEREPLACE);
                            for (yaw = yaw - baseYaw; yaw < 0.0f; yaw = yaw + 360.0f) {
                            }
                            for (; yaw > 360.0f; yaw = yaw - 360.0f) {
                            }
                            limit = lookAt->maxYawAngle;
                            if (!(yaw <= limit) && yaw < 360.0f - limit) {
                                if (yaw < 180.0f) {
                                    yaw = limit;
                                } else {
                                    yaw = 360.0f - limit;
                                }
                                angleLimited = 1;
                            }
                            RwMatrixRotate(&rotationMatrix, &axisMatrix.right, yaw + baseYaw,
                                           rwCOMBINEPOSTCONCAT);
                        }
                    } else {
                        limitRotation = 0;
                        axis.x = 1.0f;
                        axis.y = 0.0f;
                        axis.z = 0.0f;
                        RwMatrixRotate(&rotationMatrix, &axis, lookAt->targetPos.x,
                                       rwCOMBINEREPLACE);
                        axis.x = 0.0f;
                        axis.y = 1.0f;
                        axis.z = 0.0f;
                        RwMatrixRotate(&rotationMatrix, &axis, lookAt->targetPos.y,
                                       rwCOMBINEPOSTCONCAT);
                    }
                    RwMatrixMultiply(outputMatrix, &axisMatrix, &rotationMatrix);
                    RtQuatConvertFromMatrix(&rotation, outputMatrix);
                    if ((lookAt->flags & MDLLOOKAT_FLAG_UNK1000) != 0 && angleLimited != 0) {
                        if ((lookAt->flags & MDLLOOKAT_FLAG_UNK800) == 0) {
                            lookAt->targetRot = rotation;
                        }
                        lookAt->flags |= MDLLOOKAT_FLAG_UNK800;
                    } else {
                        lookAt->flags &= ~MDLLOOKAT_FLAG_UNK800;
                    }
                    if ((lookAt->flags & MDLLOOKAT_FLAG_UNK800) != 0) {
                        rotation = lookAt->targetRot;
                    }
                } else {
                    RtQuatConvertFromMatrix(&rotation, &localMatrix);
                }
                if ((lookAt->flags & MDLLOOKAT_FLAG_SNAP) != 0) {
                    RtQuatConvertFromMatrix(&lookAt->rot, &localMatrix);
                    lookAt->flags &= ~MDLLOOKAT_FLAG_SNAP;
                    if ((lookAt->flags & MDLLOOKAT_FLAG_NOTARGET) != 0) {
                        lookAt->flags &= ~MDLLOOKAT_FLAG_MODE_MASK;
                        lookAt->flags &= ~MDLLOOKAT_FLAG_UNK400;
                        lookAt->flags &= ~MDLLOOKAT_FLAG_UNK800;
                    }
                } else {
                    if ((lookAt->flags & MDLLOOKAT_FLAG_NOTARGET) != 0) {
                        RtQuat negatedRotation;
                        f32 dot;

                        dot = lookAt->rot.imag.x * rotation.imag.x + lookAt->rot.imag.y * rotation.imag.y +
                              lookAt->rot.imag.z * rotation.imag.z;
                        dot += lookAt->rot.real * rotation.real;
                        if (dot < 0.0f) {
                            negatedRotation.real = -rotation.real;
                            negatedRotation.imag.x = -rotation.imag.x;
                            negatedRotation.imag.y = -rotation.imag.y;
                            negatedRotation.imag.z = -rotation.imag.z;
                            dot = lookAt->rot.imag.x * negatedRotation.imag.x + lookAt->rot.imag.y * negatedRotation.imag.y +
                                  lookAt->rot.imag.z * negatedRotation.imag.z + lookAt->rot.real * negatedRotation.real;
                        }
                        angle = acosf(dot);
                        if (angle * 2.0f < 0.08726646f) {
                            lookAt->flags &= ~MDLLOOKAT_FLAG_MODE_MASK;
                            lookAt->flags &= ~MDLLOOKAT_FLAG_UNK400;
                        }
                        lookAt->flags &= ~MDLLOOKAT_FLAG_UNK800;
                    }
                    startRotation = lookAt->rot;
                    func_004be310(&startRotation, &rotation, &interpolation);
                    {
                        f32 interpolationTime = lookAt->blendRotFactor;

                        if (interpolationTime <= 0.0f) {
                            blendedRotation = startRotation;
                        } else if (1.0f <= interpolationTime) {
                            blendedRotation = rotation;
                        } else {
                            f32 fromWeight = 1.0f - interpolationTime;
                            f32 toWeight = interpolationTime;

                            if (interpolation.nearlyZero == 0) {
                                fromWeight = fromWeight * interpolation.omega;
                                {
                                    const f32 z = fromWeight * fromWeight;
                                    f32 polynomial = sMdlManagerSinC13A * z + (-2.505076e-08f);

                                    polynomial = z * polynomial + sBtlCameraSinC9B;
                                    polynomial = z * polynomial + (-0.0001984127f);
                                    polynomial = z * polynomial + 0.008333334f;
                                    polynomial = z * polynomial + gSinPolyC3A;
                                    {
                                        f32 zw = z * fromWeight;

                                        fromWeight = zw * polynomial + fromWeight;
                                    }
                                }
                                toWeight = toWeight * interpolation.omega;
                                {
                                    const f32 z = toWeight * toWeight;
                                    f32 polynomial = sMdlManagerSinC13A * z + (-2.505076e-08f);

                                    polynomial = z * polynomial + sBtlCameraSinC9B;
                                    polynomial = z * polynomial + (-0.0001984127f);
                                    polynomial = z * polynomial + 0.008333334f;
                                    polynomial = z * polynomial + gSinPolyC3A;
                                    {
                                        f32 zw = z * toWeight;

                                        toWeight = zw * polynomial + toWeight;
                                    }
                                }
                            }
                            blendedRotation.imag.x = interpolation.raw[0].imag.x * fromWeight;
                            blendedRotation.imag.y = interpolation.raw[0].imag.y * fromWeight;
                            blendedRotation.imag.z = interpolation.raw[0].imag.z * fromWeight;
                            blendedRotation.imag.x =
                                blendedRotation.imag.x + interpolation.raw[1].imag.x * toWeight;
                            blendedRotation.imag.y =
                                blendedRotation.imag.y + interpolation.raw[1].imag.y * toWeight;
                            blendedRotation.imag.z =
                                blendedRotation.imag.z + interpolation.raw[1].imag.z * toWeight;
                            blendedRotation.real =
                                interpolation.raw[0].real * fromWeight +
                                interpolation.raw[1].real * toWeight;
                        }
                    }
                    if ((lookAt->flags & MDLLOOKAT_FLAG_LIMIT_ROTATION) != 0 && limitRotation != 0) {
                        RtQuatConvertFromMatrix(&fallbackRotation, &localMatrix);
                        {
                            RtQuat negatedRotation;
                            f32 dot;

                            dot = fallbackRotation.imag.x * blendedRotation.imag.x + fallbackRotation.imag.y * blendedRotation.imag.y +
                                  fallbackRotation.imag.z * blendedRotation.imag.z;
                            dot += fallbackRotation.real * blendedRotation.real;
                            if (dot < 0.0f) {
                                negatedRotation.real = -blendedRotation.real;
                                negatedRotation.imag.x = -blendedRotation.imag.x;
                                negatedRotation.imag.y = -blendedRotation.imag.y;
                                negatedRotation.imag.z = -blendedRotation.imag.z;
                                dot = fallbackRotation.imag.x * negatedRotation.imag.x + fallbackRotation.imag.y * negatedRotation.imag.y +
                                      fallbackRotation.imag.z * negatedRotation.imag.z + fallbackRotation.real * negatedRotation.real;
                            }
                            angle = acosf(dot);
                        }
                        if (angle * 2.0f <= 0.017453292f * lookAt->maxYawAngle) {
                            lookAt->rot = blendedRotation;
                        } else {
                            angle = 1.0f - 1.3962634f / (angle * 2.0f);
                            func_004be310(&blendedRotation, &fallbackRotation, &interpolation);
                            if (angle <= 0.0f) {
                                lookAt->rot = blendedRotation;
                            } else if (1.0f <= angle) {
                                lookAt->rot = fallbackRotation;
                            } else {
                                f32 fromWeight = 1.0f - angle;
                                f32 toWeight = angle;

                                if (interpolation.nearlyZero == 0) {
                                    fromWeight = fromWeight * interpolation.omega;
                                    {
                                        const f32 z = fromWeight * fromWeight;
                                        f32 polynomial = sMdlManagerSinC13B * z + (-2.505076e-08f);

                                        polynomial = z * polynomial + sBtlCameraSinC9B;
                                        polynomial = z * polynomial + (-0.0001984127f);
                                        polynomial = z * polynomial + 0.008333334f;
                                        polynomial = z * polynomial + gSinPolyC3A;
                                        {
                                            f32 zw = z * fromWeight;

                                            fromWeight = zw * polynomial + fromWeight;
                                        }
                                    }
                                    toWeight = toWeight * interpolation.omega;
                                    {
                                        const f32 z = toWeight * toWeight;
                                        f32 polynomial = sMdlManagerSinC13B * z + (-2.505076e-08f);

                                        polynomial = z * polynomial + sBtlCameraSinC9B;
                                        polynomial = z * polynomial + (-0.0001984127f);
                                        polynomial = z * polynomial + 0.008333334f;
                                        polynomial = z * polynomial + gSinPolyC3A;
                                        {
                                            f32 zw = z * toWeight;

                                            toWeight = zw * polynomial + toWeight;
                                        }
                                    }
                                }
                                lookAt->rot.imag.x = interpolation.raw[0].imag.x * fromWeight;
                                lookAt->rot.imag.y = interpolation.raw[0].imag.y * fromWeight;
                                lookAt->rot.imag.z = interpolation.raw[0].imag.z * fromWeight;
                                lookAt->rot.imag.x =
                                    lookAt->rot.imag.x + interpolation.raw[1].imag.x * toWeight;
                                lookAt->rot.imag.y =
                                    lookAt->rot.imag.y + interpolation.raw[1].imag.y * toWeight;
                                lookAt->rot.imag.z =
                                    lookAt->rot.imag.z + interpolation.raw[1].imag.z * toWeight;
                                lookAt->rot.real = interpolation.raw[0].real * fromWeight +
                                                   interpolation.raw[1].real * toWeight;
                            }
                        }
                    } else {
                        lookAt->rot = blendedRotation;
                    }
                }
            }
            if (parentMatrix == NULL) {
                RtQuatConvertToMatrix(&lookAt->rot, outputMatrix);
                workingVector = lookAt->targetScale;
                if ((slot->anim.flags & MDLANIM_FLAG_SCALE_KEY) != 0) {
                    workingVector.x = workingVector.x * gMdlHierarchyScale.scaleX;
                    angle = gMdlHierarchyScale.scaleX * gMdlHierarchyScale.scaleYZRatio;
                    workingVector.y = workingVector.y * angle;
                    workingVector.z = workingVector.z * angle;
                }
                RwMatrixScale(outputMatrix, &workingVector, rwCOMBINEPRECONCAT);
                outputMatrix->pos = position;
            } else {
                RtQuatConvertToMatrix(&lookAt->rot, &localMatrix);
                workingVector = lookAt->targetScale;
                if ((slot->anim.flags & MDLANIM_FLAG_SCALE_KEY) != 0) {
                    workingVector.x = workingVector.x * gMdlHierarchyScale.scaleX;
                    angle = gMdlHierarchyScale.scaleX * gMdlHierarchyScale.scaleYZRatio;
                    workingVector.y = workingVector.y * angle;
                    workingVector.z = workingVector.z * angle;
                }
                RwMatrixScale(&localMatrix, &workingVector, rwCOMBINEPRECONCAT);
                localMatrix.pos = position;
                RwMatrixMultiply(outputMatrix, &localMatrix, parentMatrix);
            }
            if (nodeInfo->pFrame != NULL && RwFrameGetParent(nodeInfo->pFrame) != NULL &&
                (RwFrameGetParent(nodeInfo->pFrame)->root->object.privateFlags &
                 rwFRAMEPRIVATEHIERARCHYSYNCLTM) != 0) {
                func_004cf4c0(RwFrameGetParent(nodeInfo->pFrame)->root);
            }
        }
        break;
        default:
            RwMatrixMultiply(outputMatrix, &frameMatrix, nodeParentMatrix);
            break;
        }
        nodeFrame = nodeInfo->pFrame;
        if (nodeFrame != NULL) {
            if ((hierarchyFlags & rpHANIMHIERARCHYUPDATEMODELLINGMATRICES) != 0) {
                nodeFrame->modelling = frameMatrix;
                if ((hierarchyFlags & rpHANIMHIERARCHYUPDATELTMS) == 0) {
                    RwFrameUpdateObjects(nodeFrame);
                }
            }
            if ((hierarchyFlags & rpHANIMHIERARCHYUPDATELTMS) != 0) {
                if ((hierarchyFlags & rpHANIMHIERARCHYLOCALSPACEMATRICES) != 0) {
                    RwMatrixMultiply(&nodeFrame->ltm, outputMatrix, &baseMatrix);
                } else {
                    nodeFrame->ltm = *outputMatrix;
                }
                nodeFrame->object.privateFlags =
                    (nodeFrame->object.privateFlags & ~rwFRAMEPRIVATESUBTREESYNCLTM) |
                    rwFRAMEPRIVATESUBTREESYNCOBJ;
            }
        }
        switch (nodeInfo->flags & (rpHANIMPOPPARENTMATRIX | rpHANIMPUSHPARENTMATRIX)) {
        case 0:
            nodeParentMatrix = outputMatrix;
            break;
        case rpHANIMPOPPARENTMATRIX:
            parentStackTop--;
            nodeParentMatrix = *parentStackTop;
            break;
        case rpHANIMPUSHPARENTMATRIX:
            *parentStackTop = nodeParentMatrix;
            parentStackTop++;
            nodeParentMatrix = outputMatrix;
            break;
        case rpHANIMPOPPARENTMATRIX | rpHANIMPUSHPARENTMATRIX:
            break;
        }
        keyFrame = (RwUInt8*)keyFrame + keyFrameSize;
        outputMatrix++;
        nodeInfo++;
        nodeIndex++;
    }
    return 1;
}
#pragma opt_loop_invariants reset
#pragma pop

#undef fStack_210
#undef fStack_20c
#undef fStack_208
#undef uStack_204
#undef fStack_200
#undef fStack_1fc
#undef fStack_1f8
#undef fStack_1f0
#undef fStack_1ec
#undef fStack_1e8
#undef uStack_1e0
#undef uStack_1dc
#undef uStack_1d8
#undef fStack_310
#undef fStack_30c
#undef fStack_308
#undef uStack_304
#undef fStack_300
#undef fStack_2fc
#undef fStack_2f8
#undef fStack_2f0
#undef fStack_2ec
#undef fStack_2e8
#undef fStack_2e0
#undef fStack_2dc
#undef fStack_2d8
#undef fStack_380
#undef fStack_37c
#undef fStack_378
#undef fStack_374
#undef fStack_370
#undef fStack_36c
#undef fStack_368
#undef fStack_364
#undef fStack_360
#undef fStack_35c
#undef fStack_358
#undef fStack_354
#undef fStack_350
#undef fStack_34c
#undef fStack_348
#undef fStack_344
#undef fStack_340
#undef fStack_33c
#undef fStack_338
#undef fStack_334
#undef fStack_330
#undef iStack_32c
#undef fStack_320
#undef fStack_31c
#undef fStack_318
#undef fStack_314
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
#undef uStack_10
#undef uStack_c
#undef uStack_8

// FUN_00312C70
void mdlHierarchyScaleHook(u8* matrix, int keyFrame)
{
    MdlKeyFrame* key = (MdlKeyFrame*)keyFrame;

    if (gMdlHierarchyScale.translateKeyFrame == keyFrame) {
        key->translation.x = key->translation.x * gMdlHierarchyScale.scale->x;
        key->translation.y = key->translation.y * gMdlHierarchyScale.scale->y;
        key->translation.z = key->translation.z * gMdlHierarchyScale.scale->z;
    }
    gMdlHierarchyScale.baseApplyCB(matrix, key);
    if (gMdlHierarchyScale.scaleKeyFrame == keyFrame) {
        RwMatrixScale((RwMatrix*)matrix, gMdlHierarchyScale.scale, rwCOMBINEPRECONCAT);
    }
    return;
}

/* W323 measured mdlCreateAndResolvePath opt_loop_invariants on: nd202 -> nd191; object 356/368. */
// FUN_00312D40
void mdlHierarchyUpdateWithScaleKey(RpHAnimHierarchy *hierarchy, MdlAnimSlot *slot)
{
    RtAnimInterpolator *interp;
    RtAnimInterpolator *current;
    int frameSize;
    MdlAnimKeyState *key;

    key = (MdlAnimKeyState *)&slot->anim.keyframeIdx;
    interp = hierarchy->currentAnim;
    if (interp != NULL) {
        gMdlHierarchyScale.baseApplyCB = interp->keyFrameApplyCB;
        interp->keyFrameApplyCB = (RtAnimKeyFrameApplyCallBack)mdlHierarchyScaleHook;
        current = hierarchy->currentAnim;
        frameSize = current->currentInterpKeyFrameSize;
        gMdlHierarchyScale.scaleKeyFrame = (s32)(current + 1);
        gMdlHierarchyScale.scaleKeyFrame += frameSize * key->keyframeIdx;
        if (slot->anim.speed != 0.0f) {
            gMdlHierarchyScale.translateKeyFrame = gMdlHierarchyScale.scaleKeyFrame;
        } else {
            gMdlHierarchyScale.translateKeyFrame = 0;
        }
        gMdlHierarchyScale.scale = &key->vec;
        gMdlHierarchyScale.scaleX = key->scaleX;
        gMdlHierarchyScale.scaleYZRatio = key->scaleYZRatio;
        if ((slot->lookAt.flags & MDLLOOKAT_FLAG_MODE_MASK) != 0) {
            mdlHierarchyUpdateWithLookAt(hierarchy, slot, &slot->lookAt, NULL);
            slot->lookAt.flags = slot->lookAt.flags | MDLLOOKAT_FLAG_POSE_BUILT_WITH_LOOKAT;
        } else {
            func_00466ef0(hierarchy);
            slot->lookAt.flags = slot->lookAt.flags & (0xffff & ~MDLLOOKAT_FLAG_POSE_BUILT_WITH_LOOKAT);
        }
        hierarchy->currentAnim->keyFrameApplyCB = gMdlHierarchyScale.baseApplyCB;
    }
}

/* Per-material MatFX setup: switch on RpMatFXMaterialGetEffects (types 1-6) and select the matching render pipeline
 * id (0x10021..0x1002b), default 0x10020. Called for every material of the model's skinned atoms. */
// FUN_00312E80
void mdlSetupMatFXMaterial(MdlMaterial* material)
{
    u32 effects;

    effects = func_00469030((u32)material);
    switch (effects) {
    case rpMATFXEFFECTBUMPMAP:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_BUMP_MAP);
        break;
    case rpMATFXEFFECTENVMAP:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_ENV_MAP);
        break;
    case rpMATFXEFFECTBUMPENVMAP:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_BUMP_ENV_MAP);
        break;
    case rpMATFXEFFECTDUAL:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_DUAL);
        break;
    case rpMATFXEFFECTUVTRANSFORM:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_UV_TRANSFORM);
        break;
    case rpMATFXEFFECTDUALUVTRANSFORM:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_DUAL_UV_TRANSFORM);
        break;
    default:
        material->pipeline = func_0046a890(MDL_PIPELINE_MATFX_DEFAULT);
        break;
    }

    return;
}

/* RpClumpForAllAtomics callback: for a skinned atomic with more than 0x40 bones, select pipeline 0x1001f and run
 * mdlSetupMatFXMaterial on each of its materials. */
// FUN_00312F90
void* mdlSetupAtomicMatFX(void* atomic, void* data)
{
    struct RpAtomic* modelAtomic = (struct RpAtomic*)atomic;
    MdlGeometry* geometry;
    u32 skin;
    u32 boneCount;
    int materialCount;
    int materialIndex;

    geometry = (MdlGeometry*)modelAtomic->geometry;
    if (geometry == NULL) {
        return atomic;
    }

    skin = func_0048a2c0(geometry);
    if (skin == 0) {
        return atomic;
    }

    boneCount = func_0048a3d0(skin);
    if (boneCount <= 0x40) {
        return atomic;
    }

    if (atomic != 0) {
        modelAtomic->pipeline = func_0046a890(MDL_PIPELINE_ATOMIC_SKIN_OVER_64_BONES);
        geometry = (MdlGeometry*)modelAtomic->geometry;
        materialCount = geometry->count;
        for (materialIndex = 0; materialIndex < materialCount; materialIndex = materialIndex + 1) {
            mdlSetupMatFXMaterial(geometry->materials[materialIndex]);
        }
        return atomic;
    }

    return atomic;
}


// W419 measured helper probes: integer static-inline operand-order variants were best unchanged at nd1/object416/window416 (rate 0.00240); base+offset variants regressed to nd25/object416/window416 (rate 0.06010) and nd224/object412/window416 (rate 0.54369). No variant landed.


/* Animation loop callback of a slot: ends or restarts the playing clip and runs the slot's loop callback. The clip is read through the repeated
 * subscript (retail shares `entries + 0x40` between the reads; a `clip` local is 8 edit instructions). */
// Provisional name: the verb / noun is the lane's wording for: Loop callback of an animation slot's interpolator: end a one-shot ..., no P3 string names the step
// FUN_00313090
RtAnimInterpolator* mdlAnimSlotLoopCallback(RtAnimInterpolator* animation, void* data)
{
    MdlAnimSlot* slot = data;
    MdlAnimEntryTable* table;
    MdlAnimResourceSet* resources;
    s32 id;

    id = slot->anim.id;
    table = slot->anim.table;
    if (MDL_ANIM_HAS_CLIP(table, id)) {
        if ((slot->anim.flags & MDLANIM_FLAG_LOOP) == 0) {
            if (MDL_ANIM_IN_RANGE(table, id)) {
                func_004b74c0(slot->anim.hierarchy->currentAnim, MDL_ANIM_CLIP(table, id)->duration);
                slot->anim.isAnimEnd = 1;
            }
        } else {
            resources = slot->anim.resources;
            if (resources != NULL) {
                if (resources->effects != NULL) {
                    mdlEffectListCallFlagged(resources->effects, id);
                }
                if (resources->attachment != NULL) {
                    mdlAttachmentOnLoop(resources->attachment);
                }
            }
            func_004b7010(slot->anim.hierarchy->currentAnim, NULL, 0);
            slot->anim.currTime = gFrameDuration * slot->anim.speed;
            func_004b74c0(slot->anim.hierarchy->currentAnim, slot->anim.currTime);
            func_004b7010(slot->anim.hierarchy->currentAnim, mdlAnimSlotLoopCallback, slot);
        }
    } else if ((slot->anim.flags & MDLANIM_FLAG_LOOP) != 0) {
        slot->anim.currTime = 0.0f;
    }
    if (slot->lookAt.loopCallback != NULL) {
        slot->lookAt.loopCallback(slot->lookAt.loopCallbackArg);
    }
    return animation;
}

// FUN_00313230
void mdlAnimSlotInit(MdlAnimSlot* slot)
{
    memset(slot, 0, sizeof(MdlAnimSlot));
    slot->anim.isAnimEnd = 1;
    slot->anim.id = -1;
    slot->anim.speed = 1.0f;
    slot->anim.currTime = 0.0f;
    slot->anim.oldId = -1;
    slot->anim.blendFactor = 1.0f;
    slot->lookAt.blendRotFactor = 0.2f;
    slot->lookAt.rot.imag.x = 0.0f;
    slot->lookAt.rot.imag.y = 0.0f;
    slot->lookAt.rot.imag.z = 0.0f;
    slot->lookAt.rot.real = 1.0f;
    slot->lookAt.maxPitchAngle = 70.0f;
    slot->lookAt.maxYawAngle = 80.0f;
    slot->lookAt.flags = 0;
    slot->lookAt.targetScale.x = 1.0f;
    slot->lookAt.targetScale.y = 1.0f;
    slot->lookAt.targetScale.z = 1.0f;
}

/* measured: mdlAnimSlotRelease nd 23 -> 0 with shared allocation storage and scoped lifetimes. */
#pragma push
#pragma opt_propagation off
#pragma opt_lifetimes on
/* Release everything an animation slot owns (resources, blend interpolators, entry table reference, owned hierarchy).
 * Frees the slot's resource set (effect lists via mdlEffectListDestroy, attachments via mdlReleaseSharedWrapper, the
 * arrays) and the two blend interpolators. */
// Provisional name: the verb / noun is the lane's wording for: Release everything an animation slot owns (resources, blend ..., no P3 string names the step
// FUN_003132C0
void mdlAnimSlotRelease(MdlAnimSlot* slot)
{
    u32 resourceIndex;
    void* allocation;
    MdlAnim* anim;

    anim = &slot->anim;
    {
        MdlAnimResourceSet* resources;
        resources = anim->resources;
        allocation = resources;
        if (resources != NULL) {
            for (resourceIndex = 0; resourceIndex < resources->count; resourceIndex++) {
                void** primary = resources->primary;
                void* effects = primary[resourceIndex];
                void* wrapper;
                if (effects != NULL) {
                    mdlEffectListDestroy(effects);
                }
                wrapper = resources->secondary[resourceIndex];
                if (wrapper != NULL) {
                    mdlReleaseSharedWrapper(wrapper);
                }
            }
            RwFree(allocation);
            anim->resources = NULL;
        }
    }
    if (anim->oldInterp != NULL) {
        func_004b6eb0(anim->oldInterp);
        anim->oldInterp = NULL;
    }
    if (anim->nextInterp != NULL) {
        func_004b6eb0(anim->nextInterp);
        anim->nextInterp = NULL;
    }
    {
        MdlAnimEntryTable* table;
        table = anim->table;
        allocation = table;
        if (table != NULL) {
            table->refCount--;
            if (table->refCount == 0) {
                u16 index;
                for (index = 0; index < table->count; index++) {
                    MdlAnimEntry* entries = table->entries;
                    MdlAnimEntry* entry = &entries[index];
                    RtAnimAnimation* clip = entry->rtAnim;
                    if (clip != NULL && !(entry->flags & MDL_ANIM_ENTRY_BORROWED) && clip != &gMdlPlaceholderAnimClip) {
                        func_004b6980(clip);
                    }
                }
                RwFree(allocation);
            }
            anim->table = NULL;
        }
    }
    if ((anim->flags & MDLANIM_FLAG_LAYERED) && anim->hierarchy != NULL) {
        func_004663d0(anim->hierarchy);
        anim->hierarchy = NULL;
    }
}
#pragma pop

/* Per-tick update of a slot's animation: blends towards the next clip, advances the time, and applies the pose (lookAt, scale or plain hierarchy update).
 * Returns the slot (the previous one when the slot has no clip). `entries + 0x40` is shared by the repeated rtAnim subscripts (matching-levers E.5). */
// Provisional name: the verb / noun is the lane's wording for: Per-frame step of one animation slot: advance time or blend, update ..., no P3 string names the step
// FUN_00313490
MdlAnimSlot* mdlAnimSlotUpdate(MdlAnimSlot* slot, MdlAnimSlot* previous)
{
    MdlAnimEntryTable* table;
    RtAnimInterpolator* current;
    s32 id;
    f32 step;
    f32 blend;

    id = slot->anim.id;
    if (id < 0) {
        return previous;
    }
    if (slot->anim.isAnimEnd == 1) {
        func_00466ef0(slot->anim.hierarchy);
        return previous;
    }
    step = gFrameDuration * slot->anim.speed;
    if (!(step <= 0.0f) || (slot->anim.flags & (MDLANIM_FLAG_LAYERED | MDLANIM_FLAG_FRAMESET))) {
        blend = slot->anim.blendFactor;
        if (blend < 1.0f) {
            table = slot->anim.table;
            if (MDL_ANIM_HAS_CLIP(table, id) && MDL_ANIM_HAS_CLIP(table, slot->anim.oldId)) {
                func_004b7510(slot->anim.hierarchy->currentAnim, slot->anim.oldInterp, slot->anim.nextInterp, table, blend);
                slot->anim.blendFactor = slot->anim.blendFactor + 1.0f / slot->anim.blendFrameCount;
                if (!(slot->anim.blendFactor < 1.0f)) {
                    func_004b6ec0(slot->anim.hierarchy->currentAnim, slot->anim.nextInterp->pCurrentAnim);
                }
            } else {
                slot->anim.blendFactor += 1.0f / slot->anim.blendFrameCount;
            }
        } else {
            table = slot->anim.table;
            if (MDL_ANIM_HAS_CLIP(table, id)) {
                func_004b7240(slot->anim.hierarchy->currentAnim, step);
            } else if (!MDL_ANIM_IS_PLACEHOLDER(table, id)) {
                slot->anim.currTime += step;
            }
        }
        slot->anim.flags &= ~MDLANIM_FLAG_FRAMESET;
    }
    table = slot->anim.table;
    if (MDL_ANIM_HAS_CLIP(table, id)) {
        if ((slot->anim.flags & MDLANIM_FLAG_LAYERED) && previous != NULL) {
            current = slot->anim.hierarchy->currentAnim;
            mdlBlendAnimInterpolators(current, previous->anim.hierarchy->currentAnim, current, 1.0f);
        }
        if (slot->anim.flags & MDLANIM_FLAG_SCALE_KEY) {
            mdlHierarchyUpdateWithScaleKey(slot->anim.hierarchy, slot);
        } else if (slot->lookAt.flags & MDLLOOKAT_FLAG_MODE_MASK) {
            mdlHierarchyUpdateWithLookAt(slot->anim.hierarchy, slot, &slot->lookAt, NULL);
            slot->lookAt.flags |= MDLLOOKAT_FLAG_POSE_BUILT_WITH_LOOKAT;
        } else {
            func_00466ef0(slot->anim.hierarchy);
            slot->lookAt.flags &= (0xffff & ~MDLLOOKAT_FLAG_POSE_BUILT_WITH_LOOKAT);
        }
        slot->anim.currTime = slot->anim.hierarchy->currentAnim->currentTime;
    }
    return slot;
}

/* Starts animation `id` on a slot (blending from the current one when both exist). rtAnim is read through the repeated subscript, not a held clip pointer:
 * retail shares `entries + 0x40` between the reads (matching-levers E.5; a `clip` local is 20 edit instructions). */
// Provisional name: the verb / noun is the lane's wording for: Start animation `id` on a slot (loop flag, optional blend from the ..., no P3 string names the step
// FUN_003138E0
void mdlAnimSlotSet(MdlAnimSlot* slot, s16 id, u16 blendFrameCount, u16 flags)
{
    MdlAnimEntryTable* table;
    MdlAnimResourceSet* resources;

    slot->anim.flags &= ~MDLANIM_FLAG_LOOP;
    slot->anim.flags |= flags & MDLANIM_FLAG_LOOP;
    slot->anim.isAnimEnd = 0;
    if (blendFrameCount > 0 && slot->anim.id != -1 && MDL_ANIM_HAS_CLIP(slot->anim.table, slot->anim.id) &&
        MDL_ANIM_HAS_CLIP(slot->anim.table, id))
    {
        if (slot->anim.oldInterp == NULL)
        {
            slot->anim.oldInterp = func_004b6e10(slot->anim.hierarchy->numNodes, slot->anim.hierarchy->currentAnim->maxInterpKeyFrameSize);
        }
        if (slot->anim.nextInterp == NULL)
        {
            slot->anim.nextInterp = func_004b6e10(slot->anim.hierarchy->numNodes, slot->anim.hierarchy->currentAnim->maxInterpKeyFrameSize);
        }
        func_004b6ec0(slot->anim.oldInterp, slot->anim.table->entries[slot->anim.id].rtAnim);
        func_004b6ec0(slot->anim.nextInterp, slot->anim.table->entries[id].rtAnim);
        func_004b7020(slot->anim.oldInterp, slot->anim.hierarchy->currentAnim);
        slot->anim.oldId = slot->anim.id;
        slot->anim.oldTime = slot->anim.currTime;
        slot->anim.blendFrameCount = blendFrameCount;
        slot->anim.blendFactor = 0.0f;
    }
    else
    {
        table = slot->anim.table;
        if (MDL_ANIM_HAS_CLIP(table, id))
        {
            func_004b6ec0(slot->anim.hierarchy->currentAnim, table->entries[id].rtAnim);
            func_004b74c0(slot->anim.hierarchy->currentAnim, 0.0f);
            func_004b7010(slot->anim.hierarchy->currentAnim, mdlAnimSlotLoopCallback, slot);
        }
        slot->anim.blendFrameCount = 0;
        slot->anim.blendFactor = 1.0f;
    }
    slot->lookAt.flags &= ~MDLLOOKAT_FLAG_UNK800;
    resources = slot->anim.resources;
    if (resources != NULL)
    {
        resources->pendingEffects = resources->primary[id];
        resources->pendingAttachment = (flags & 0x20) ? NULL : resources->secondary[id];
        resources->attachmentDirty = 1;
        resources->delay = blendFrameCount;
    }
    slot->anim.currTime = 0.0f;
    slot->anim.id = id;
}

// FUN_00313BE0


void mdlReleaseAnimEntryTable(MdlAnimEntryTable* table)
{
    u16 i;

    table->refCount--;
    if (table->refCount == 0) {
        for (i = 0; i < table->count; i++) {
            MdlAnimResourceEntry* entry;

            entry = (MdlAnimResourceEntry*)table->entries;
            entry += i;

            if ((entry->resource != NULL) && ((entry->flags & 1) == 0)) {
                func_00320290(entry->resource);
            }
        }

        RwFree(table);
    }
}


/* Applies the track animation of a player for one tick: blends the previous and next track while a blend is running, otherwise
 * advances the current track (the clip entries are read through the repeated subscript, retail shares `entries + 0x40`). */
// FUN_00313CA0
void mdlTrackPlayerUpdate(MdlTrackPlayer *player, MdlAnim *anim)
{
    s16 id;
    MdlTrackEntry *entries;
    void *track;
    void *oldTrack;
    MdlAnimEntryTable *table;
    f32 time;
    f32 length;

    if (player->tracks == NULL) {
        return;
    }
    id = anim->id;
    if (id < 0) {
        return;
    }
    entries = player->tracks->entries;
    track = entries[id].track;
    if (anim->blendFactor < 1.0f) {
        oldTrack = entries[anim->oldId].track;
        if (oldTrack != NULL) {
            mdlMatAnimBlendLists(oldTrack, anim->oldTime, 0.0f, anim->blendFactor, track);
        } else {
            if (track != NULL) {
                mdlMatAnimApplyWithPivot(track, 0.0f, 1.0f - anim->blendFactor);
            }
        }
        player->current = track;
    } else {
        if (track == NULL) {
            if (player->current != NULL) {
                func_00320770(player->current);
            }
        } else {
            table = anim->table;
            if (MDL_ANIM_HAS_CLIP(table, id)) {
                if (id < 0) {
                    time = 0.0f;
                } else {
                    time = anim->currTime;
                }
                func_00320380(track, time);
            } else {
                func_00320380(track, anim->currTime);
                length = func_00320810(track);
                if (anim->currTime > length) {
                    mdlAnimSlotLoopCallback(NULL, anim);
                }
            }
        }
        player->current = track;
    }
}

// FUN_00313E60
void mdlReleaseBlendTrack(MdlAnimResource* table)
{
    MdlAnimResourceEntry* entry;
    s32 entryIndex;

    table->references = table->references - 1;
    if (table->references == 0) {
        if (table->uvMaterials != 0) {
            func_004c20b0(table->uvMaterials);
        }
        if (table->dictionary != 0) {
            func_004b78b0(table->dictionary);
        }
        for (entryIndex = 0; (entryIndex & 0xffff) < table->count; entryIndex = entryIndex + 1 & 0xffff) {
            entry = table->entries;
            entry += (u16)entryIndex;
            if (entry->resource != 0 && (entry->flags & 1) == 0) {
                func_004b78b0(entry->resource);
            }
        }
        RwFree(table);
    }
}

#pragma push
#pragma opt_propagation off
// FUN_00313F40
int mdlAppendUniqueListEntry(int entry, void* listData)
{
    int* cursor;
    void* list;

    list = listData;
    cursor = (int*)func_004c21d0(list);
    while (cursor != (int*)func_004c21e0(list)) {
        if (entry == *cursor) {
            return entry;
        }
        cursor++;
    }

    *(int*)func_004c1e70(list, 0) = entry;
    return entry;
}
#pragma pop

// FUN_00313FE0
void* mdlForEachAtomicListEntry(void* atomic, void* data)
{
    u32* callbackData = data;

    FUN_004932c0((u32)((struct RpAtomic*)atomic)->geometry, callbackData[0], callbackData[1]);
    return atomic;
}

// FUN_00314020
void mdlKeyFrameBlendCopy(void* destination, void* source, void* second, RwReal alpha)
{
    ((MdlKeyFrame *)destination)->rotation[0] = ((MdlKeyFrame *)source)->rotation[0];
    ((MdlKeyFrame *)destination)->rotation[1] = ((MdlKeyFrame *)source)->rotation[1];
    ((MdlKeyFrame *)destination)->rotation[2] = ((MdlKeyFrame *)source)->rotation[2];
    ((MdlKeyFrame *)destination)->rotation[3] = ((MdlKeyFrame *)source)->rotation[3];
    ((MdlKeyFrame *)destination)->translation.x = ((MdlKeyFrame *)source)->translation.x;
    ((MdlKeyFrame *)destination)->translation.y = ((MdlKeyFrame *)source)->translation.y;
}

// Provisional name: the verb / noun is the lane's wording for: Interpolation callback that copies the source UV keyframe (no ..., no P3 string names the step
// FUN_00314060
void mdlKeyFrameInterpolateCopy(void* destination, void* source, void* next, RwReal time, void* customData)
{
    ((MdlKeyFrame *)destination)->rotation[0] = ((MdlKeyFrame *)source)->rotation[0];
    ((MdlKeyFrame *)destination)->rotation[1] = ((MdlKeyFrame *)source)->rotation[1];
    ((MdlKeyFrame *)destination)->rotation[2] = ((MdlKeyFrame *)source)->rotation[2];
    ((MdlKeyFrame *)destination)->rotation[3] = ((MdlKeyFrame *)source)->rotation[3];
    ((MdlKeyFrame *)destination)->translation.x = ((MdlKeyFrame *)source)->translation.x;
    ((MdlKeyFrame *)destination)->translation.y = ((MdlKeyFrame *)source)->translation.y;
}

// Provisional name: the verb / noun is the lane's wording for: Empty UV keyframe blend callback (material has no animation in the ..., no P3 string names the step, never ran in the 96 traced runs
// FUN_003140A0
void mdlKeyFrameBlendNoop(void* destination, void* source, void* second, RwReal alpha)
{
}


// Provisional name: the verb / noun is the lane's wording for: Empty UV keyframe interpolate callback, no P3 string names the step, never ran in the 96 traced runs
// FUN_003140B0
void mdlKeyFrameInterpolateNoop(void* destination, void* source, void* next, RwReal time, void* customData)
{
}

// FUN_003140C0
void* mdlAnimLoopRewind(void* interpolator, u16* control)
{
    s16 rawIndex;
    u16 count;
    s64 signedIndex;
    MdlAnimResource* resource;

    rawIndex = ((MdlAnimControl*)control)->index;
    resource = ((MdlAnimControl*)control)->resource;
    if (resource != NULL) {
        signedIndex = (s64)rawIndex;
        count = resource->count;
        /* Retail tests the index against the count both before and after the flag test. */
        if (signedIndex < (s64)(u32)count && resource->entries[rawIndex].resource != 0 &&
            (*control & 1) == 0 && signedIndex < (s64)(u32)count && 0 <= rawIndex) {
            func_004b74c0(interpolator, ((RtAnimInterpolator*)interpolator)->pCurrentAnim->duration);
            ((MdlAnimControl*)control)->mode = 1;
        }
    }
    return interpolator;
}



/* Scoped CSE off preserves the second lookup; the best no-comma guard is nd 12.
 * measured: opt_common_subs off, mdlAnimLoopCallback 14 -> 0 edit instructions. */
#pragma push
#pragma opt_common_subs off
// FUN_00314170
RtAnimInterpolator* mdlAnimLoopCallback(RtAnimInterpolator* animation, void* control)
{
    MdlAnimControl* state = control;
    MdlAnimResource* resource;
    s16 index;
    s32 signedIndex;
    s32 keyCount;

    if (state == NULL) {
        goto loopClip; /* shared exit: no-control and clip-found guards share one loop setup; comma, duplicated-block and inline-helper forms nd 12-289 */
    }
    index = state->index;
    resource = state->resource;
    if (resource != NULL) {
        signedIndex = index;
        if (signedIndex < resource->count && resource->entries[signedIndex].resource != NULL &&
            (state->flags & 1) != 0) {
        loopClip:
            func_004b6ec0(animation, animation->pCurrentAnim);
            animation->keyFrameBlendCB = mdlKeyFrameBlendCopy;
            animation->keyFrameInterpolateCB = mdlKeyFrameInterpolateCopy;
            return animation;
        }
    }
    /* Finishing a non-looping clip repeats the resource and bounds checks. */
    index = state->index;
    resource = state->resource;
    if (resource != NULL) {
        signedIndex = index;
        keyCount = resource->count;
        if (signedIndex < keyCount && resource->entries[signedIndex].resource != NULL &&
            (state->flags & 1) == 0 && signedIndex < keyCount && signedIndex >= 0) {
            func_004b74c0(animation, animation->pCurrentAnim->duration);
            state->mode = 1;
        }
    }
    return animation;
}
#pragma pop

/* Read the 'name' string user data of a material (the key of its UV animation). */
// FUN_003142B0
const char* mdlGetMaterialNameUserData(void* material)
{
    s32 valueCount;
    s32 arrayCount;
    s32 arrayIndex;
    char* arrayName;
    s32 valueIndex;
    RpUserDataArray* userData;

    arrayCount = RpMaterialGetUserDataArrayCount(material);
    arrayIndex = 0;
    while (arrayIndex < arrayCount) {
        userData = RpMaterialGetUserDataArray(material, arrayIndex);
        arrayName = RpUserDataArrayGetName(userData);
        if (strcmp(arrayName, "name") == 0) {
            valueCount = func_0048ef30(userData);
            valueIndex = 0;
            while (valueIndex < valueCount) {
                if (RpUserDataArrayGetFormat(userData) == rpSTRINGUSERDATA) {
                    return func_0048ef80(userData, valueIndex);
                }
                valueIndex++;
            }
        }
        arrayIndex++;
    }
    return 0;
}

/* Collect the clump's UV-animated materials and set up their stepped ('step_') UV animations. */
// FUN_003143C0
void mdlSetupUvAnims(MdlTrackAnim* uvControl, RpClump* clump)
{
    u32 frames;
    u32* frameEntry;
    u32* framesEnd;
    const char* userData;
    RtAnimInterpolator* animation;
    struct {
        code callback;
        u32 value;
    } callbackData;
    MdlAnimControl* animationControl = (MdlAnimControl*)uvControl;

    if (animationControl->resource != NULL) {
        animationControl->primaryTime = 0;
        if (animationControl->resource->uvMaterials == NULL) {
            frames = func_004c1d50(4, 0);
            callbackData.callback = (code)mdlAppendUniqueListEntry;
            callbackData.value = frames;
            RpClumpForAllAtomics(clump, mdlForEachAtomicListEntry, &callbackData);
            animationControl->resource->uvMaterials = (void*)frames;
            for (frameEntry = (u32*)func_004c21d0(animationControl->resource->uvMaterials);
                 framesEnd = (u32*)func_004c21e0(animationControl->resource->uvMaterials),
                 frameEntry != framesEnd; frameEntry = frameEntry + 1) {
                userData = mdlGetMaterialNameUserData((void*)*frameEntry);
                if (userData != 0 && strncmp(userData, "step_", 5) == 0) {
                    animation = func_004b97b0(*frameEntry, 0);
                    if (animation != 0) {
                        func_004b7010(animation, mdlAnimLoopCallback, 0);
                        animation->keyFrameBlendCB = mdlKeyFrameBlendCopy;
                        animation->keyFrameInterpolateCB = mdlKeyFrameInterpolateCopy;
                    }
                }
            }
        }
    }
}

/* Atomic callback: refresh the atomic's MatFX mode from whether any of its materials has a MatFX effect. */
// Provisional name: the verb / noun is the lane's wording for: Atomic callback: refresh the atomic's MatFX mode from whether any of ..., no P3 string names the step
// FUN_00314510
void* mdlAtomicRefreshMatFXMode(struct RpAtomic* atomic)
{
    MdlGeometry* geometry;
    int count;
    int index;
    int found;
    s32 state;

    geometry = (MdlGeometry*)atomic->geometry;
    if (geometry == NULL) {
        return atomic;
    }
    state = func_0048a2c0(geometry);
    if (state != 0) {
        found = false;
        count = geometry->count;
        index = 0;
        while ((index < count && (!found))) {
            state = func_00469030((u32)geometry->materials[index]);
            if (state != 0) {
                found = true;
            }
            index = index + 1;
        }
        state = func_0048a480(atomic);
        if (((state == 2) || (state == 1)) || ((state != 3 && (state != 0)))) {
            if (found) {
                func_0048a3f0(atomic, 2);
            } else {
                func_0048a3f0(atomic, 1);
            }
        }
    } else {
        func_00468dc0(atomic);
    }
    return atomic;
}

/* RpClumpForAllAtomics callback: for a skinned atomic with more than 0x40 bones, run mdlSetupMatFXMaterial on each
 * material (the variant that leaves the atomic's own pipeline alone). */
// FUN_00314650
void* mdlSetupMatFXMaterials(void* atomic, void* data)
{
    MdlGeometry* geometry;
    int materialCount;
    u32 skin;
    u32 boneCount;
    int materialIndex;

    geometry = (MdlGeometry*)((struct RpAtomic*)atomic)->geometry;
    if (geometry == NULL) {
        return atomic;
    }

    skin = func_0048a2c0(geometry);
    if (skin == 0) {
        return atomic;
    }

    boneCount = func_0048a3d0(skin);
    if (boneCount <= 0x40) {
        return atomic;
    }

    materialCount = geometry->count;
    for (materialIndex = 0; materialIndex < materialCount; materialIndex = materialIndex + 1) {
        mdlSetupMatFXMaterial(geometry->materials[materialIndex]);
    }

    return atomic;
}

/* Seek the model's UV animations (materials with UV-transform MatFX) to a frame. */
// Provisional name: the verb / noun is the lane's wording for: Seek the model's UV animations (materials with UV-transform MatFX) to ..., no P3 string names the step
// FUN_00314730
void mdlUvAnimSetTime(MdlTrackAnim* state, f32 frame)
{
    u32* item;
    u32 sequence;
    s32 kind;
    RtAnimInterpolator* interp;

    if ((state->blendTrack != NULL) && (state->blendTrack->uvMaterials != 0)) {
        state->currTime = frame;
        state->timeCopy = frame;
        sequence = state->blendTrack->uvMaterials;
        for (item = (u32*)func_004c21d0(sequence); item != (u32*)func_004c21e0(sequence); item++) {
            kind = func_00469030(*item);
            switch (kind) {
            case rpMATFXEFFECTUVTRANSFORM:
            case rpMATFXEFFECTDUALUVTRANSFORM:
                interp = func_004b97b0(*item, 0);
                if (interp != 0) {
                    func_004b74c0(interp, frame);
                }
                if ((state->isAnimEnd != 1) && ((interp = func_004b97b0(*item, 1)) != 0)) {
                    func_004b74c0(interp, frame);
                }
                break;
            }
        }
    }
}

#pragma push
#pragma opt_lifetimes on
// FUN_00314850
void mdlUvAnimSet(RpClump* clump, MdlAnimControl* control, s16 id, u16 blendFrameCount, u16 flags)
{
    MdlAnimResource* resource;
    void* objects;
    u32* object;
    u32* objectsEnd;
    const char* name;
    RtAnimInterpolator* interpolator;
    RtAnimAnimation* animation;
    s32 special;
    s32 nodeCount;
    s32 entryOffset;

    if (control->resource == NULL) {
        return;
    }
    control->flags &= ~1u;
    control->flags |= flags & 1;
    control->mode = 0;
    control->secondaryTime = 0;
    if (blendFrameCount > 0 && control->index != -1 && control->resource != NULL &&
        control->index < control->resource->count &&
        control->resource->entries[control->index].resource != NULL &&
        control->resource != NULL && (s64)id < control->resource->count &&
        control->resource->entries[id].resource != NULL) {
        control->ticks = blendFrameCount;
    } else {
        control->ticks = 0;
    }

    resource = control->resource;
    if (resource != NULL && (s64)id < resource->count && resource->entries[id].resource != NULL) {
        entryOffset = id * sizeof(MdlAnimResourceEntry);
        objects = resource->uvMaterials;
        for (object = (u32*)func_004c21d0(objects);
             objectsEnd = (u32*)func_004c21e0(objects), object != objectsEnd; object++) {
            switch (func_00469030(*object)) {
            case rpMATFXEFFECTUVTRANSFORM:
            case rpMATFXEFFECTDUALUVTRANSFORM:
                func_004699b0(*object, 0, 0);
                break;
            }
            name = mdlGetMaterialNameUserData((void*)*object);
            if (name != 0) {
                /* addu order: the typed entries[id].resource is base-first; retail adds the scaled offset first */
                animation = func_004b77f0(
                    ((MdlAnimResourceEntry*)(entryOffset + (s32)control->resource->entries))->resource, /* addu order: typed entries[id].resource is base-first (nd 53); retail adds the scaled offset first */
                    name);
                if (animation != NULL) {
                    special = strncmp(name, "step_", 5) == 0;
                    interpolator = func_004b97b0(*object, 1);
                    if (interpolator != NULL) {
                        func_004b92d0(interpolator->pCurrentAnim);
                        nodeCount = interpolator->numNodes;
                        if (nodeCount != func_004b6dd0(animation) ||
                            interpolator->currentInterpKeyFrameSize !=
                                animation->interpInfo->interpKeyFrameSize) {
                            func_004b6eb0(interpolator);
                            interpolator = NULL;
                        }
                    }
                    if (interpolator != NULL) {
                        func_004b6ec0(interpolator, animation);
                        func_004b9350(animation);
                    } else {
                        func_004b96f0(*object, animation, 1);
                        interpolator = func_004b97b0(*object, 1);
                    }
                    if (func_004b6dd0(animation) == 1) {
                        func_00468ea0(*object, 5);
                    } else {
                        func_00468ea0(*object, 6);
                    }
                    if (special == 1) {
                        func_004b7010(interpolator, mdlAnimLoopCallback, control);
                        interpolator->keyFrameBlendCB = mdlKeyFrameBlendCopy;
                        interpolator->keyFrameInterpolateCB = mdlKeyFrameInterpolateCopy;
                    } else {
                        func_004b7010(interpolator, mdlAnimLoopRewind, control);
                        interpolator->keyFrameBlendCB = animation->interpInfo->keyFrameBlendCB;
                        interpolator->keyFrameInterpolateCB = animation->interpInfo->keyFrameInterpolateCB;
                    }
                } else {
                    interpolator = func_004b97b0(*object, 1);
                    if (interpolator != NULL) {
                        if (interpolator->pCurrentAnim != NULL) {
                            func_004b74c0(interpolator, 0.0f);
                        }
                        interpolator->keyFrameBlendCB = mdlKeyFrameBlendNoop;
                        interpolator->keyFrameInterpolateCB = mdlKeyFrameInterpolateNoop;
                    }
                }
            }
        }
        RpClumpForAllAtomics(clump, mdlSetupMatFXMaterials, 0);
        RpClumpForAllAtomics(clump, mdlAtomicRefreshMatFXMode, 0);
    } else {
        objects = resource->uvMaterials;
        for (object = (u32*)func_004c21d0(objects);
             objectsEnd = (u32*)func_004c21e0(objects), object != objectsEnd; object++) {
            name = mdlGetMaterialNameUserData((void*)*object);
            if (name != 0) {
                interpolator = func_004b97b0(*object, 1);
                if (interpolator != NULL) {
                    func_004b92d0(interpolator->pCurrentAnim);
                    func_004b6eb0(interpolator);
                    func_004b97d0(*object, 0, 1);
                }
            }
        }
    }
    control->index = id;
}
#pragma opt_lifetimes reset
#pragma pop

/* entry guard as `&&` keeps both early-outs direct beq-to-epilogue (the `|| ... return` form funnels through a b trampoline, +2 words);
   decl order object/objects/interpolator gives retail's $s2 item, $s1 objects, $s0 interpolator; the mode==1 arm uses its own
   short-lived `interp` (retail leaves it in $v0, never saved); both type-1 calls pass 1, a1 set once before the mode branch. */
// Provisional name: the verb / noun is the lane's wording for: Per-frame update of the model's UV animations, no P3 string names the step
// FUN_00314D30
void mdlUvAnimUpdate(MdlAnimControl* state)
{
    u32* object;
    void* objects;
    RtAnimInterpolator* interpolator;
    u32* objectsEnd;
    f32 step;
    RtAnimInterpolator* interp;

    if (state->resource != NULL && state->resource->uvMaterials != NULL) {
        if (state->ticks == 0) {
            step = gFrameDuration * state->speed;
        } else {
            step = 0.0f;
            state->ticks = state->ticks - 1;
        }
        state->primaryTime = state->primaryTime + gFrameDuration;
        state->secondaryTime = state->secondaryTime + step;
        objects = state->resource->uvMaterials;
        for (object = (u32*)func_004c21d0(objects);
             objectsEnd = (u32*)func_004c21e0(objects), object != objectsEnd; object++) {
            switch (func_00469030(*object)) {
            case rpMATFXEFFECTUVTRANSFORM:
            case rpMATFXEFFECTDUALUVTRANSFORM:
                interpolator = func_004b97b0(*object, 0);
                if (interpolator != NULL) {
                    if (interpolator->keyFrameBlendCB == mdlKeyFrameBlendCopy &&
                        interpolator->keyFrameInterpolateCB == mdlKeyFrameInterpolateCopy) {
                        func_004b7240(interpolator, gFrameDuration);
                    } else {
                        func_004b74c0(interpolator, state->primaryTime);
                    }
                    state->primaryTime = interpolator->currentTime;
                }
                if (state->mode != 1) {
                    interpolator = func_004b97b0(*object, 1);
                    if (interpolator != NULL) {
                        if (interpolator->keyFrameBlendCB == mdlKeyFrameBlendCopy &&
                            interpolator->keyFrameInterpolateCB == mdlKeyFrameInterpolateCopy) {
                            func_004b7010(interpolator, mdlAnimLoopCallback, state);
                            func_004b7240(interpolator, step);
                        } else {
                            func_004b7010(interpolator, mdlAnimLoopRewind, state);
                            if (interpolator->keyFrameBlendCB != mdlKeyFrameBlendNoop &&
                                interpolator->keyFrameInterpolateCB != mdlKeyFrameInterpolateNoop) {
                                func_004b74c0(interpolator, state->secondaryTime);
                            }
                        }
                        state->secondaryTime = interpolator->currentTime;
                    }
                } else {
                    interp = func_004b97b0(*object, 1);
                    if (interp != NULL) {
                        if (interp->keyFrameBlendCB == mdlKeyFrameBlendCopy &&
                            interp->keyFrameInterpolateCB == mdlKeyFrameInterpolateCopy) {
                            func_004b7010(interp, mdlAnimLoopCallback, state);
                        } else {
                            func_004b7010(interp, mdlAnimLoopRewind, state);
                        }
                    }
                }
                func_004b9370(*object);
                break;
            }
        }
    }
}

// FUN_00315010
void* mdlFindFrameById(void* object, void* data)
{
    MdlFrameSearch* search = (MdlFrameSearch*)data;

    if (search->id == func_00466720(object)) {
        search->frame = object;
        return NULL;
    }
    func_004cb6e0(object, (void (*)(void))mdlFindFrameById, data);
    return object;
}

/* Find a frame by ID, checking the root before traversing its children. */
static inline u8* mdlFindFrame(u8* frame, s32 id)
{
    MdlFrameSearch data;
    if (id == func_00466720(frame))
        return frame;
    data.id = id;
    data.frame = NULL;
    func_004cb6e0(frame, mdlFindFrameById, &data);
    return data.frame;
}

/* Compute the matrix of attachment `attachmentId` of the model: look the entry up in the attachment table, find its
 * frame under the clump and write entry * frame matrix to the destination; returns 0 when either lookup fails. P4
 * twin mdlComputeAttachMatrix. */
// FUN_00315090
int mdlComputeAttachMatrix(RwMatrix* destination, MdlRuntimeBlock* tableData, u32 attachmentId, RpClump* clumpData)
{
    s32 count;
    u16 entryIndex;
    u32 maskedId;
    MdlMatrixEntry* entry;
    u8* clump;
    s32 frameId;

    count = tableData->count;
    entryIndex = 0;
    maskedId = attachmentId & 0xFFFF;
    while ((s32)(u16)entryIndex < count) {
        entry = &tableData->memory[entryIndex];
        if (maskedId == entry->id) {
            break;
        }
        entryIndex++;
    }
    if ((s32)(u16)entryIndex == count) {
        return 0;
    }

    entry = &tableData->memory[entryIndex];
    frameId = entry->frameId;
    clump = clumpData->object.parent;
    clump = mdlFindFrame(clump, frameId);
    if (clump == 0) {
        return 0;
    }

    FUN_004c2f30(destination, &entry->matrix, RwFrameGetLTM((RwFrame *)clump));
    return 1;
}

/* Address of attached weapon slot `index`, formed again at every use: retail adds base + scaled index after each call
 * in mdlUpdate and a held pointer variable would take a saved register (matching-levers E.5, accessor form; with the
 * subscript or a local pointer: 6 and 50+ edit instructions). */
static inline MdlAttachedWpn* mdlAttachedWpnAt(Model* mdl, u32 index)
{
    return &mdl->attachedWpns[index];
}

/* Entry `index` of an animation table, formed as a pointer at each use (matching-levers E.5, the file's per-use
 * accessor family with mdlAnimSlotAt, mdlTrackAt and mdlAttachedWpnAt): retail adds entries + scaled index base
 * first at both uses in mdlDrawPlanarShadow's weapon pass (subscripts: 2 edit instructions). */
static inline MdlAnimEntry* mdlAnimEntryAt(MdlAnimEntryTable* table, s32 index)
{
    return &table->entries[index];
}

/* The light-space axis the shadow direction is taken from (rotated by shadowLightRotation). */
static const RwV3d sMdlShadowLightAxis = {0.0f, 0.0f, 1.0f}; // 0x0069ab88

/* Planar shadow pass: fades the shadow alpha toward its target, turns the light direction (a slerp of
 * shadowLightRotation toward the light frame's rotation, at most shadowLightMaxAngle per frame) into a projection that
 * flattens the model on y = 0, and draws the model and its attached weapons through it in black. */
// FUN_003151D0
void mdlDrawPlanarShadow(Model* mdl)
{
    RwFrame* lightFrame;
    RwMatrix* lightMatrix;
    RwFrame* frame;
    Model* wpnMdl;
    RpClump* clump;
    KClumpFreeState* state;
    MdlAnimEntryTable* table;
    u16 i;
    s32 animated;
    s32 hasClip;
    s32 hasTable;
    u8 flags;
    f32 dot;
    f32 angle;
    f32 t;
    RwRGBA color;
    u32 fog;
    RwV3d direction;
    RwMatrix transform;
    RwMatrix world;
    RwMatrix projection;
    RtQuatSlerpCache cache;
    RtQuat blended;
    RtQuat target;

    if (mdl->shadowAlpha < mdl->shadowAlphaTarget) {
        if (mdl->shadowAlphaTarget < mdl->shadowAlpha + mdl->shadowAlphaStep) {
            mdl->shadowAlpha = mdl->shadowAlphaTarget;
        } else {
            mdl->shadowAlpha = mdl->shadowAlpha + mdl->shadowAlphaStep;
        }
    } else if (mdl->shadowAlphaTarget < mdl->shadowAlpha) {
        if (mdl->shadowAlpha - mdl->shadowAlphaStep < mdl->shadowAlphaTarget) {
            mdl->shadowAlpha = mdl->shadowAlphaTarget;
        } else {
            mdl->shadowAlpha = mdl->shadowAlpha - mdl->shadowAlphaStep;
        }
    } else {
        mdl->shadowAlpha = mdl->shadowAlphaTarget;
    }
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 255.0f * ((f32)(mdl->shadowAlpha * mdl->color.a) / 65025.0f);

    flags = mdl->shadowFlags;
    if ((flags & MDL_SHADOW_FLAG_DIRECTIONAL_LIGHT) && !(flags & MDL_SHADOW_FLAG_UNK20)) {
        lightFrame = kwlnGetDirectionalLight()->object.object.parent;
    } else {
        lightFrame = kwlnGetSecondaryLight()->object.object.parent;
    }
    flags = mdl->shadowFlags;
    if ((flags & MDL_SHADOW_FLAG_SMOOTH_LIGHT) && !(flags & MDL_SHADOW_FLAG_UNK20)) {
        if (!(flags & MDL_SHADOW_FLAG_STRAIGHT_DOWN)) {
            RtQuatConvertFromMatrix(&target, &lightFrame->modelling);
        } else {
            target.imag.x = 0.707107f;
            target.imag.y = 0.0f;
            target.imag.z = 0.0f;
            target.real = 0.707107f;
        }
        dot = mdl->shadowLightRotation.imag.x * target.imag.x + mdl->shadowLightRotation.imag.y * target.imag.y +
              mdl->shadowLightRotation.imag.z * target.imag.z;
        dot += mdl->shadowLightRotation.real * target.real;
        if (dot < 0.0f) {
            blended.real = -target.real;
            blended.imag.x = -target.imag.x;
            blended.imag.y = -target.imag.y;
            blended.imag.z = -target.imag.z;
            dot = mdl->shadowLightRotation.imag.x * blended.imag.x + mdl->shadowLightRotation.imag.y * blended.imag.y +
                  mdl->shadowLightRotation.imag.z * blended.imag.z + mdl->shadowLightRotation.real * blended.real;
        }
        angle = 2.0f * acosf(dot);
        if (mdl->shadowLightBlend < 1.0f) {
            if (angle > mdl->shadowLightMaxAngle) {
                t = mdl->shadowLightMaxAngle / angle;
                if (t < mdl->shadowLightBlend) {
                    t = mdl->shadowLightBlend;
                }
            } else {
                t = mdl->shadowLightBlend;
            }
            func_004be310(&mdl->shadowLightRotation, &target, &cache);
            if (t <= 0.0f) {
                blended = mdl->shadowLightRotation;
            } else if (1.0f <= t) {
                blended = target;
            } else {
                f32 fromWeight = 1.0f - t;
                f32 toWeight = t;

                if (cache.nearlyZero == 0) {
                    fromWeight = fromWeight * cache.omega;
                    {
                        const f32 z = fromWeight * fromWeight;
                        f32 polynomial = sMdlManagerSinC13C * z + -2.50507597e-08f;

                        polynomial = z * polynomial + 2.75573143e-06f;
                        polynomial = z * polynomial + -0.000198412701f;
                        polynomial = z * polynomial + 0.00833333377f;
                        polynomial = z * polynomial + -0.166666672f;
                        {
                            f32 zw = z * fromWeight;

                            fromWeight = zw * polynomial + fromWeight;
                        }
                    }
                    toWeight = toWeight * cache.omega;
                    {
                        const f32 z = toWeight * toWeight;
                        f32 polynomial = sMdlManagerSinC13C * z + -2.50507597e-08f;

                        polynomial = z * polynomial + 2.75573143e-06f;
                        polynomial = z * polynomial + -0.000198412701f;
                        polynomial = z * polynomial + 0.00833333377f;
                        polynomial = z * polynomial + -0.166666672f;
                        {
                            f32 zw = z * toWeight;

                            toWeight = zw * polynomial + toWeight;
                        }
                    }
                }
                blended.imag.x = cache.raw[0].imag.x * fromWeight;
                blended.imag.y = cache.raw[0].imag.y * fromWeight;
                blended.imag.z = cache.raw[0].imag.z * fromWeight;
                blended.imag.x = blended.imag.x + cache.raw[1].imag.x * toWeight;
                blended.imag.y = blended.imag.y + cache.raw[1].imag.y * toWeight;
                blended.imag.z = blended.imag.z + cache.raw[1].imag.z * toWeight;
                blended.real = cache.raw[0].real * fromWeight + cache.raw[1].real * toWeight;
            }
            mdl->shadowLightRotation = blended;
        } else {
            mdl->shadowLightRotation = target;
        }
        RtQuatTransformVectors(&direction, &sMdlShadowLightAxis, 1, &mdl->shadowLightRotation);
    } else {
        lightMatrix = &lightFrame->modelling;
        RtQuatConvertFromMatrix(&mdl->shadowLightRotation, lightMatrix);
        direction = lightMatrix->at;
    }
    if (color.a != 0) {
        if (!(direction.y < 0.0f)) {
            mdl->shadowLightRotation.imag.x = 0.707107f;
            mdl->shadowLightRotation.imag.y = 0.0f;
            mdl->shadowLightRotation.imag.z = 0.0f;
            mdl->shadowLightRotation.real = 0.707107f;
            RtQuatTransformVectors(&direction, &sMdlShadowLightAxis, 1, &mdl->shadowLightRotation);
        }
        if (mdl->shadowMinDirY != mdl->shadowMinDirYTarget) {
            mdl->shadowMinDirY = mdl->shadowMinDirY + mdl->shadowMinDirYBlend * (mdl->shadowMinDirYTarget - mdl->shadowMinDirY);
        }
        if (fabsf(direction.y) < mdl->shadowMinDirY) {
            if (!(direction.y < 0.0f)) {
                direction.y = mdl->shadowMinDirY;
            } else {
                direction.y = -mdl->shadowMinDirY;
            }
        }
        RwMatrixSetIdentity(&projection);
        projection.up.x = -direction.x / direction.y;
        projection.up.y = 0.01f;
        projection.up.z = -direction.z / direction.y;
        frame = mdl->clump->object.parent;
        RwMatrixMultiply(&world, &mdl->identityMat, &mdl->mat);
        RwMatrixMultiply(&transform, &world, &projection);
        RwFrameTransform(frame, &transform, rwCOMBINEREPLACE);
        if (mdl->animSlots[0].lookAt.flags & MDLLOOKAT_FLAG_POSE_BUILT_WITH_LOOKAT) {
            mdlHierarchyUpdateWithLookAt(mdl->animSlots[0].anim.hierarchy, &mdl->animSlots[0], &mdl->animSlots[0].lookAt, &projection);
        } else {
            func_00466ef0(mdl->animSlots[0].anim.hierarchy);
        }
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
        mdlClumpApplyMatColorScale(mdl->clump, &color, (mdl->shadowFlags & MDL_SHADOW_FLAG_COLOR_SCALE) ? 1 : 0);
        state = mdl->clumpState;
        if (state == NULL) {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 1, 0, 1, 1, 1, 3));
        } else if ((state->lists[2] != NULL || state->lists[5] != NULL) && !(mdl->shadowFlags & MDL_SHADOW_FLAG_UNK80)) {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 8, 3, 1, 1, 1, 3));
        } else {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 1, 1, 1, 3));
        }
        K_Clump_RenderVisibleAtomics(mdl->clump);
        mdlUpdateModelMatrix(mdl);
        for (i = 0; i < MDL_ATTACHED_WPN_COUNT; i++) {
            if ((mdlAttachedWpnAt(mdl, i)->flags & MDL_ATTACHED_WPN_ENABLED) != 0 && mdlAttachedWpnAt(mdl, i)->wpnMdl != NULL &&
                mdlAttachedWpnIsLoaded(mdl, i) != 0) {
                wpnMdl = mdlAttachedWpnAt(mdl, i)->wpnMdl;
                if (!(wpnMdl->flags & MDL_FLAG_NODRAW)) {
                    clump = wpnMdl->clump;
                    frame = clump->object.parent;
                    RwMatrixMultiply(&world, &wpnMdl->identityMat, &wpnMdl->mat);
                    RwMatrixMultiply(&transform, &world, &projection);
                    RwFrameTransform(frame, &transform, rwCOMBINEREPLACE);
                    animated = 0;
                    hasClip = 0;
                    hasTable = 0;
                    table = wpnMdl->animSlots[0].anim.table;
                    if (table != NULL && table->count > wpnMdl->animSlots[0].anim.id) {
                        hasTable = 1;
                    }
                    if (hasTable && mdlAnimEntryAt(table, wpnMdl->animSlots[0].anim.id)->rtAnim != NULL) {
                        hasClip = 1;
                    }
                    if (hasClip && mdlAnimEntryAt(table, wpnMdl->animSlots[0].anim.id)->rtAnim != &gMdlPlaceholderAnimClip) {
                        animated = 1;
                    }
                    if (animated) {
                        func_00466ef0(wpnMdl->animSlots[0].anim.hierarchy);
                    }
                    mdlClumpApplyMatColorScale(clump, &color, (wpnMdl->shadowFlags & MDL_SHADOW_FLAG_COLOR_SCALE) ? 1 : 0);
                    state = mdl->clumpState;
                    if (state == NULL) {
                        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 1, 0, 1, 1, 1, 3));
                    } else if (state->lists[2] != NULL || state->lists[5] != NULL) {
                        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 8, 3, 1, 1, 1, 3));
                    } else {
                        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 1, 1, 1, 3));
                    }
                    K_Clump_RenderVisibleAtomics(clump);
                    if (animated) {
                        mdlUpdateModelMatrix(wpnMdl);
                    }
                }
            }
        }
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, fog);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    }
}

/* Two-pass draw of a model in 'special transparency' mode (alpha-tested pass, then blended pass). */
// FUN_00315C20
void mdlDrawSpecialTransparent(Model* mdl)
{
    u32 fog;
    u16 flags;
    KClumpFreeState* state;

    if (mdl->flags & MDL_FLAG_UNK400) {
        mdlClumpEnableEnvMapState(mdl->clump);
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 2, 1, 0));
    flags = mdl->flags;
    if (!(flags & 0x200) || (flags & 0x400)) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 1, 3));
    } else if ((s32)mdl->color.a > 200) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 6, 79, 0, 0, 0, 1, 3));
    } else {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 6, 8, 0, 0, 0, 1, 3));
    }

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
    state = mdl->clumpState;
    if (state == NULL || (mdl->flags & MDL_FLAG_UNK200)) {
        K_Clump_RenderVisibleAtomics(mdl->clump);
    } else {
        KClumpMaterialNode* node;
        RwCamera* camera;

        camera = RwCameraGetCurrentCamera();
        node = state->lists[0];
        for (; node != NULL; node = node->next) {
            if (RwCameraFrustumTestSphere(camera, func_004912b0(node->object)) != rwSPHEREOUTSIDE) {
                struct RpAtomic* atomic = node->object;
                atomic->renderCallBack(atomic);
            }
        }
    }
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, fog);

    if (mdl->clumpState == NULL || (mdl->flags & MDL_FLAG_SPECIAL_TRANS_VISIBLE_ATOMICS)) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)mdl->gsAlpha1Reg);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)mdl->gsTest1Reg);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        K_Clump_RenderVisibleAtomics(mdl->clump);
    } else {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        state = mdl->clumpState;
        K_Clump_DrawPrimaryPass(state, 0);
        K_Clump_DrawSecondaryPass(state, 0);
        K_Clump_DrawBlendPass(state, 0);
    }
}

// FUN_00315ED0
void* mdlEnsureAtomicMatColors(void* atomic, void* data)
{
    MdlGeometry* geometry;
    u32 materialCount;
    u32 materialIndex;

    geometry = (MdlGeometry*)((struct RpAtomic*)atomic)->geometry;
    materialCount = geometry->count;
    for (materialIndex = 0; materialIndex < materialCount; materialIndex = materialIndex + 1) {
        /* Seed per3modelMatColor only if absent: RGBA at +4 as AARRGGBB. Material channel 0 can change its
         * stored alpha. */
        K_Fldrc_EnsureMaterialColorBackup((u8*)geometry->materials[materialIndex]);
    }

    return atomic;
}


typedef struct MdlColorScale {
    const RwRGBA *color;
    u16 flags;
} MdlColorScale;


/* Material callback of RpClumpForAllAtomics: multiplies each material's 'per3modelMatColor' (user-data colour) by the
 * model tint; the flag word at data + 4 makes it replace the alpha instead of scaling it. */
// FUN_00315F50
void* mdlMatColorScaleCallback(void* atomic, void* context)
{
    MdlGeometry* geometry;
    u32 count;
    const RwRGBA* tint;
    RwRGBAReal scale;
    u32 index;
    geometry = (MdlGeometry*)((struct RpAtomic*)atomic)->geometry;
    /* Geometry mask 0x40, distinct from model Z-test and Z-write. The tint scales the stored backup. */
    geometry->flags |= 0x40;
    count = geometry->count;
    tint = ((MdlColorScale *)context)->color;
    scale.r = (f32)(u32)tint->r * (1.0f / 255.0f);
    scale.g = (f32)(u32)tint->g * (1.0f / 255.0f);
    scale.b = (f32)(u32)tint->b * (1.0f / 255.0f);
    scale.a = (f32)(u32)tint->a * (1.0f / 255.0f);
    for (index = 0; index < count; ++index) {
        MdlMaterial* material = geometry->materials[index];
        RwRGBA color;
        RwRGBAReal real;
        u32 packed = (u32)K_Clump_MatUsrDataGetInt((const RpMaterial*)material, "per3modelMatColor");
        color.b = packed;
        color.g = packed >> 8;
        color.r = packed >> 16;
        color.a = packed >> 24;
        real.r = (f32)(u32)color.r * (1.0f / 255.0f);
        real.g = (f32)(u32)color.g * (1.0f / 255.0f);
        real.b = (f32)(u32)color.b * (1.0f / 255.0f);
        real.a = (f32)(u32)color.a * (1.0f / 255.0f);
        real.r *= scale.r;
        real.g *= scale.g;
        real.b *= scale.b;
        if ((((MdlColorScale *)context)->flags & 1) == 0)
            real.a *= scale.a;
        else
            real.a = scale.a;
        color.r = (s32)(0.5f + 255.0f * real.r);
        color.g = (s32)(0.5f + 255.0f * real.g);
        color.b = (s32)(0.5f + 255.0f * real.b);
        color.a = (s32)(0.5f + 255.0f * real.a);
        material->color = color;
    }
    return atomic;
}

// FUN_00316320
void mdlClumpApplyMatColorScale(RpClump* clump, const RwRGBA* color, u16 flags)
{
    MdlColorScale context;

    context.color = color;
    context.flags = flags;
    RpClumpForAllAtomics(clump, mdlMatColorScaleCallback, &context);
}

// FUN_00316360
u32 mdlMatColorUncoloredCallback(void* atomic, u32* uncolored)
{
    MdlGeometry* geometry;
    u32 materialCount;
    u32 color;
    u32 materialIndex;

    geometry = (MdlGeometry*)((struct RpAtomic*)atomic)->geometry;
    materialCount = geometry->count;
    materialIndex = 0;
    while (materialIndex < materialCount) {
        color = K_Clump_MatUsrDataGetInt((const RpMaterial*)geometry->materials[materialIndex], "per3modelMatColor");
        if (color >> 0x18 != 0) {
            *uncolored = 0;
            return 0;
        }
        materialIndex = materialIndex + 1;
    }
    return (u32)atomic;
}

// Provisional name: the verb / noun is the lane's wording for: Atomic callback: enable the env-map state of the atomic's env-map ..., no P3 string names the step
// FUN_00316410
u32 mdlAtomicEnableEnvMapState(struct RpAtomic* atomic)
{
    extern void func_00469510(u32 material, u32 envMapValue);
    MdlGeometry* geometry;
    u32 count;
    u32 index;
    MdlMaterial* material;

    geometry = (MdlGeometry*)atomic->geometry;
    count = geometry->count;
    for (index = 0; index < count; index++) {
        material = geometry->materials[index];
        if ((func_00469030((u32)material) & rpMATFXEFFECTENVMAP) != 0) {
            func_00469510((u32)material, 1);
        }
    }
    return (u32)atomic;
}

// Provisional name: the verb / noun is the lane's wording for: Run mdlAtomicEnableEnvMapState over the clump, no P3 string names the step
// FUN_003164C0
void mdlClumpEnableEnvMapState(void* clump)
{
    RpClumpForAllAtomics(clump, mdlAtomicEnableEnvMapState, 0);
}

#pragma push
#pragma opt_loop_invariants on
/* Raw RMD scale chunk: loader allocates 0x2b8 and reads its bytes before applying it. */
typedef struct MdlScaleChunk {
    u8 unused_000[0x184];
    f32 baseX;
    f32 baseY;
    f32 scaleX;
    f32 scaleY;
    u8 unused_194[4];
    u16 keyframe[16];
    u8 unused_1b8[0x100];
} MdlScaleChunk;

// FUN_003164F0
void mdlApplyScaleChunk(Model* mdl, const MdlScaleChunk* chunk)
{
    u16 track;
    u16 layer;
    /* If track 0 is absent, retail skips the scale computation at +0x2c
       and still stores $f1/$f5 at +0x84/+0x88 for a later active track. */
    f32 yScale;
    f32 xScale;

    for (track = 0; track < 16; track++) {
        if (chunk->keyframe[track] > 0) {
            if (track == 0) {
                f32 x = chunk->scaleX;
                f32 xInv = 1.0f / chunk->baseX;
                f32 yInv = 1.0f / chunk->baseY;
                yScale = yInv * (xInv * (x * chunk->scaleY));
                xScale = x * xInv;
            }
            for (layer = 0; layer < MDL_ANIM_SLOT_COUNT; layer++) {
                MdlAnim* anim = &mdl->animSlots[layer].anim;
                anim->keyframeVec.x = xScale;
                anim->keyframeVec.y = yScale;
                anim->keyframeVec.z = yScale;
                anim->scaleChunkX = chunk->scaleX;
                anim->scaleChunkY = chunk->scaleY;
                anim->keyframeIdx = chunk->keyframe[track];
                anim->flags |= MDLANIM_FLAG_SCALE_KEY;
            }
        }
    }
}
#pragma pop

#pragma push
/* Removing this loses FUN_003165e0 (MATCH nd0 -> MISMATCH nd51) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003165E0
void* mdlDoubleAtomicEntryW(void* atomic)
{
    MdlGeometry* geometry;
    u32 targetCount;
    u32 targetIndex;
    MdlMorphTarget* target;
    MdlBoundingSphere sphere;

    geometry = (MdlGeometry*)((struct RpAtomic*)atomic)->geometry;
    if (geometry != NULL) {
        targetCount = geometry->morphTargetCount;
        for (targetIndex = 0; targetIndex < targetCount; targetIndex++) {
            target = (MdlMorphTarget*)geometry->morphTargets + targetIndex;
            sphere.center.x = target->sphere.center.x;
            sphere.center.y = target->sphere.center.y;
            sphere.center.z = target->sphere.center.z;
            sphere.radius = 2.0f * target->sphere.radius;
            target->sphere = sphere;
        }
    }
    ((struct RpAtomic*)atomic)->interpolator.flags |= 2;
    return atomic;
}
#pragma pop

/* Allocate and initialise a Model of (type, id): zeroed, fog / z-test / z-write flags, white colour, identity
 * matrices, unit scale, cue mode 2, the four animation slots reset (mdlAnimSlotInit), shadow alpha 0xa0, default GS
 * alpha / test registers; then link it at the tail of its type's model list. */
// FUN_00316690
Model* mdlInit(u16 type, u16 id)
{
    Model* mdl;
    u32 i;
    Model* tail;
    mdl = RwMalloc(sizeof(Model), rwMEMHINTDUR_GLOBAL);
    memset(mdl, 0, sizeof(Model));
    mdl->flags = MDL_FLAG_FOG | MDL_FLAG_ZTEST | MDL_FLAG_ZWRITE;
    mdl->color.r = 0xff;
    mdl->color.g = 0xff;
    mdl->color.b = 0xff;
    mdl->color.a = 0xff;
    mdl->runtimeData.cueState.tint = mdl->color;
    mdl->type = type;
    mdl->id = id;
    mdl->gsAlpha1Reg = 0x44;
    mdl->gsTest1Reg = 0x717fb;
    RwMatrixSetIdentity(&mdl->mat);
    RwMatrixSetIdentity(&mdl->identityMat);
    mdl->scale.x = 1.0f;
    mdl->scale.y = 1.0f;
    mdl->scale.z = 1.0f;
    mdl->runtimeData.cueState.mode = MDL_EFFECT_LAYER_3D;
    for (i = 0; i < MDL_ANIM_SLOT_COUNT; i++)
    {
        mdlAnimSlotInit(&mdl->animSlots[i]);
    }
    mdl->trackCurrent = 0;
    mdl->trackAnim.isAnimEnd = 1;
    mdl->trackAnim.id = -1;
    mdl->trackAnim.speed = 1.0f;
    memset(&mdl->trackAnim.unk_1c, 0, 8);
    mdl->trackAnim.unused001e = 1;
    mdl->trackAnim.unused0020 = 1.0f;
    mdl->shadowFlags = 0;
    mdl->shadowMinDirY = 0;
    mdl->shadowMinDirYTarget = 0;
    mdl->shadowMinDirYBlend = 0;
    mdl->shadowAlpha = 0xa0;
    mdl->shadowAlphaTarget = 0xa0;
    mdl->shadowAlphaStep = 0;
    mdlCueOwnerInit(&mdl->runtimeData.cueState.owner);
    for (i = 0; i < 5; i++)
    {
        mdlAttachedWpnSetHelperId(mdl, i, -1);
    }
    tail = sMdlListTails[type];
    mdl->next = NULL;
    if (tail != NULL)
    {
        tail->next = mdl;
        mdl->prev = tail;
    }
    else
    {
        mdl->prev = NULL;
    }
    sMdlListTails[type] = mdl;
    return mdl;
}

#pragma push
/* Removing this loses FUN_00316910 (MATCH nd0 -> MISMATCH nd26) - measured W161. */
#pragma opt_loop_invariants on
/* Find the live model with the given type and id (and flags); NULL when none. */
// FUN_00316910. Search a model in list by its type, id and flags. Set 'flags' to 0 if no flag filter
Model* mdlSearch(u16 type, u16 id, u16 flags)
{
    Model* mdl;
    u16 modelType;
    u16 modelId;
    u16 modelFlags;

    modelType = type;
    modelId = id;
    modelFlags = flags;
    mdl = sMdlListTails[modelType];

    while (mdl != NULL)
    {
        if (mdl->id == modelId)
        {
            if (modelFlags == 0 || (mdl->flags & modelFlags) != 0)
            {
                break;
            }
        }

        mdl = mdl->prev;
    }

    return mdl;
}

/* W323 followups: base pointer nd197 -> nd184; callback symbols nd184 -> nd168; -1 width nd168 -> nd122; hierarchy local nd122 -> nd107; stack-init order nd107 -> nd101. */
/* Double the atomic entries. If there is a blend track, set up UV animations (mdlSetupUvAnims). If animation
 * slot 0 has data, find the clump hierarchy, attach it to the skins, OR 0x3000 into its flags and run
 * mdlAnimSet for slot 0. In that case each further slot with an entry table gets a layered hierarchy.
 * Then build the clump draw buckets and ensure material colour backups. For models with motionData, also
 * refresh the effect handles (func_0031ded0). */
// Provisional name: the verb / noun is the lane's wording for: Finish a model after its clump arrived: hierarchies, UV animations ..., no P3 string names the step
// FUN_00316970
void mdlSetupLoadedClump(Model* mdl)
{
    RpClump* clump;
    RpHAnimHierarchy* hierarchy;
    RpHAnimHierarchy* base;
    u16 i;
    void** parentField;
    MdlAnimSlot* slot;

    RpClumpForAllAtomics(mdl->clump, mdlDoubleAtomicEntryW, NULL);
    if (mdl->trackAnim.blendTrack != NULL)
    {
        mdlSetupUvAnims(&mdl->trackAnim, mdl->clump);
    }
    if (mdlAnimSlotHasData(mdl, 0) != 0)
    {
        clump = mdl->clump;
        hierarchy = NULL;
        parentField = &clump->object.parent;
        func_004cb6e0(*parentField, mdlFindFrameHierarchy, &hierarchy);
        /* retail stores the field and passes the value at the call */
        RpClumpForAllAtomics(clump, mdlAtomicSetSkinHierarchy, mdl->animSlots[0].anim.hierarchy = hierarchy);
        RpClumpForAllAtomics(clump, mdlSetupAtomicMatFX, *parentField);
        K_Clump_UpdateObjects(clump, mdl->animSlots[0].anim.hierarchy);
        mdl->animSlots[0].anim.hierarchy->flags |= 0x3000;
        mdlAnimSet(mdl, 0, 0, 0, 1);
        for (i = 1; i < MDL_ANIM_SLOT_COUNT; i++)
        {
            slot = &mdl->animSlots[i];
            if (slot->anim.table != NULL)
            {
                mdl->animSlots[i].anim.flags |= MDLANIM_FLAG_LAYERED;
                base = mdl->animSlots[0].anim.hierarchy;
                mdl->animSlots[i].anim.hierarchy = func_00466480(base, 0, base->flags, -1);
            }
        }
    }
    mdl->clumpState = K_Clump_CreateBuckets(mdl->clump);
    RpClumpForAllAtomics(mdl->clump, mdlEnsureAtomicMatColors, NULL);
    if (mdl->runtimeData.motionData != NULL)
    {
        func_0031ded0(mdl->runtimeData.motionData);
    }
}
#pragma pop

// FUN_00316b40
Model* mdlCreateFromPath(u16 type, u16 id, const char* path, u32 readMode)
{
    Model* mdl;

    mdl = mdlInit(type, id);

    if (readMode & MDL_READSYNC)
    {
        mdl->flags |= MDL_FLAG_STREAMSYNC;
    }

    mdlStreamInit(mdl);
    mdlStreamRequestCdvd(mdl, path);

    mdlStreamRead(mdl);

    return mdl;
}

// FUN_00316bd0. Create a model with a loaded .RMD file in memory
Model* mdlCreateFromRmdMemory(u16 type, u16 id, void* rmdMemory, u32 rmdSize, u32 readMode)
{
    Model* mdl;
    MdlRmdFileMemory rmd;

    mdl = mdlInit(type, id);

    if (readMode & MDL_READSYNC)
    {
        mdl->flags |= MDL_FLAG_STREAMSYNC;
    }

    mdlStreamInit(mdl);

    rmd.memory = rmdMemory;
    rmd.size = rmdSize;
    mdlStreamSetRmdFileMemory(mdl, &rmd);

    mdlStreamRead(mdl);

    return mdl;
}

#define MDL_PACK_RMD 0
#define MDL_PACK_CUE 1

/* Create a model from an already loaded CD archive (plain RMD or pack with RMD + cue data). */
// FUN_00316C70
Model* mdlCreateFromArchive(u16 type, u16 id, HCdvd* archive, u32 readMode)
{
    u32 fileSize;

    if (!mdlFileIsTypePac(type, id)) {
        MdlRmdFileMemory rmd;
        void* memory;
        u32 rmdSize;
        Model* model;

        memory = archive->fileMemory;
        fileSize = archive->fileSize;
        rmdSize = fileSize;
        model = mdlInit(type, id);
        if (readMode & MDL_READSYNC) {
            model->flags |= MDL_FLAG_STREAMSYNC;
        }
        mdlStreamInit(model);
        rmd.memory = memory;
        rmd.size = rmdSize;
        mdlStreamSetRmdFileMemory(model, &rmd);
        mdlStreamRead(model);
        return model;
    } else {
        MdlRmdFileMemory rmd;
        Model* model;
        void* memory;
        u32 rmdSize;

        memory = H_Cdvd_ArchiveGetFile(archive, MDL_PACK_RMD, &fileSize);
        rmdSize = fileSize;
        model = mdlInit(type, id);
        if (readMode & MDL_READSYNC) {
            model->flags |= MDL_FLAG_STREAMSYNC;
        }
        mdlStreamInit(model);
        rmd.memory = memory;
        rmd.size = rmdSize;
        mdlStreamSetRmdFileMemory(model, &rmd);
        mdlStreamRead(model);
        memory = H_Cdvd_ArchiveGetFile(archive, MDL_PACK_CUE, &fileSize);
        mdlCueOwnerSetData(&model->runtimeData.cueState.owner, type, id, memory, fileSize);
        return model;
    }
}

/* measured: mdlCreateAndResolvePath nd 212 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
/* Search backwards from the per-type tail for this ID, even among unfinished models. On a hit, append a waiting
 * model (MDL_FLAG_STREAMUNK1) instead of resolving the path again. mdlStreamRead searches again for a
 * STREAMDONE source; mdlCopy clones its clump and takes references on shared animation and track data. The
 * clone uses the source file selection without rechecking the date, outfit or flags. */
// FUN_00316e00
Model* mdlCreateAndResolvePath(u16 type, u16 id, u32 readMode)
{
    Model* prior;
    Model* mdl;
    char path[0x100];

    prior = sMdlListTails[type];
    while (prior != NULL)
    {
        if (prior->id == id)
        {
            break;
        }
        prior = prior->prev;
    }
    if (prior == NULL)
    {
        Model* loadedModel;

        mdlFileResolvePackPath(type, id, path);
        loadedModel = mdlInit(type, id);

        if (readMode & MDL_READSYNC)
        {
            loadedModel->flags |= MDL_FLAG_STREAMSYNC;
        }

        /* The miss path requests a normal file first. If Read reaches loaded in WAIT_OPEN it can already take
         * the whole file rather than PAC members 0/1. Setting packed afterwards requires a live stream and
         * cannot redo that choice. */
        mdlStreamInit(loadedModel);
        mdlStreamRequestCdvd(loadedModel, path);
        mdlStreamRead(loadedModel);

        if (mdlFileIsTypePac(type, id))
        {
            mdlStreamSetPacked(loadedModel, true);
        }
        /* Publish the configured model at the join (retail 0x316f00). */
        mdl = loadedModel;
    }
    else
    {
        Model* sharedModel = mdlInit(type, id);

        if (readMode & MDL_READSYNC)
        {
            sharedModel->flags |= MDL_FLAG_STREAMSYNC;
        }

        sharedModel->flags |= MDL_FLAG_STREAMUNK1;
        mdlStreamRead(sharedModel);
        mdl = sharedModel;
    }

    return mdl;
}
#pragma pop


/* ---- Recovered range 0x311480-0x31D4F0 (Ghidra reference, pending match) ---- */

#ifndef CONCAT44
#endif
#ifndef CONCAT11
#endif

/* Poll the loading of a model: returns 1 once the model is complete (MDL_FLAG_STREAMDONE). Otherwise advances the
 * stream (mdlStreamAdvance), the cue load (mdlCueOwnerPoll) and, for clone shells (MDL_FLAG_STREAMUNK1), copies the
 * model it shares data with (mdlCopy) when that one is done. */
// FUN_00316f70
u32 mdlStreamRead(Model* mdl)
{
    Model* source;
    u32 modelId;
    if (mdl->flags & MDL_FLAG_STREAMDONE)
    {
        return true;
    }

    if ((mdl->flags & MDL_FLAG_STREAMUNK1) == 0)
    {
        if (!mdlStreamAdvance(mdl))
        {
            return false;
        }

        if (!mdlCueOwnerPoll(&mdl->runtimeData.cueState.owner))
        {
            return false;
        }

        mdlStreamDestroy(mdl);
        mdlSetupLoadedClump(mdl);
    }
    else
    {
        if (!mdlCueOwnerPoll(&mdl->runtimeData.cueState.owner))
        {
            return false;
        }
        modelId = mdl->id;
        source = sMdlListTails[mdl->type];
        while (source != NULL)
        {
            if (source->id == modelId)
            {
                if (source->flags & MDL_FLAG_STREAMDONE)
                {
                    break;
                }
            }

            source = source->prev;
        }
        if (source == NULL)
        {
            return false;
        }

        mdlCopy(source, mdl);
        mdl->flags &= ~MDL_FLAG_STREAMUNK1;
    }

    mdl->flags |= MDL_FLAG_STREAMDONE;
    return true;
}




/* Allocators of the per-model animation tables (header and entries in one block), shared by mdlCopy, the stream reader
 * mdlStreamParseChunks and the async collector mdlStreamPollRequests: expanded inline, their locals take the saved registers
 * retail gives the size and the new table (mdlStreamParseChunks: 38 -> 12 edit instructions with the track table and
 * resource set allocators). */
static inline MdlBlendTrack* mdlAllocBlendTrack(u16 count)
{
    MdlBlendTrack* blendTrack;
    u32 size;

    size = count * sizeof(MdlTrackEntry) + sizeof(MdlBlendTrack);
    blendTrack = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(blendTrack, 0, size);
    blendTrack->entries = (MdlTrackEntry*)(blendTrack + 1);
    blendTrack->count = count;
    blendTrack->references = 1;
    return blendTrack;
}

static inline MdlTrackTable* mdlAllocTrackTable(u16 count)
{
    MdlTrackTable* tracks;
    u32 size;

    size = count * sizeof(MdlTrackEntry) + sizeof(MdlTrackTable);
    tracks = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(tracks, 0, size);
    tracks->entries = (MdlTrackEntry*)(tracks + 1);
    tracks->count = count;
    tracks->references = 1;
    return tracks;
}

static inline MdlAnimResourceSet* mdlAllocAnimResources(u16 count)
{
    MdlAnimResourceSet* resources;
    u32 size;

    size = sizeof(MdlAnimResourceSet);
    size += count * sizeof(void*);
    size += count * sizeof(void*);
    resources = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(resources, 0, size);
    resources->count = count;
    resources->primary = (void**)(resources + 1);
    resources->secondary = resources->primary + count;
    return resources;
}

/* Address of animation slot `index`, formed again at every use: retail adds model + scaled index (base first) at each
 * slot access in mdlCopy and folds the slot offset into the displacements (matching-levers E.5, accessor form, as
 * mdlAttachedWpnAt; with subscripts 20 edit instructions, with a held slot pointer more). */
static inline const MdlAnimSlot* mdlAnimSlotAtConst(const Model* mdl, u32 index)
{
    return &mdl->animSlots[index];
}

static inline MdlAnimSlot* mdlAnimSlotAt(Model* mdl, u32 index)
{
    return &mdl->animSlots[index];
}

#pragma push
/* measured: mdlCopy 2 -> 0 edit instructions: opt_loop_invariants loads srcResources->primary before the scaled j in the copy loop */
#pragma opt_loop_invariants on
/* Copy the resources of a loaded model into a new one: share the clump's data, take a reference on each slot's
 * animation entry table, rebuild the hierarchies, copy the slots' effect lists and attachments, the UV animation,
 * runtime data and attached weapons. */
// FUN_003170C0
void mdlCopy(const Model* src, Model* dst)
{
    u32 i;
    u32 j;
    RpClump* clump;
    RpHAnimHierarchy* hierarchy;
    MdlAnimEntryTable* table;
    MdlAnimResourceSet* srcResources;
    MdlAnimResourceSet* dstResources;
    MdlTrackTable* trackTable;
    MdlBlendTrack* blendTrack;
    MdlRuntimeBlock* block;

    if (src->clump != NULL) {
        dst->clump = RpClumpClone(src->clump);
        dst->clumpState = K_Clump_CreateBuckets(dst->clump);
    }
    for (i = 0; i < MDL_ANIM_SLOT_COUNT; i++) {
        if (mdlAnimSlotHasData(src, i) != 0) {
            table = mdlAnimSlotAtConst(src, i)->anim.table;
            table->refCount++;
            mdlAnimSlotAt(dst, i)->anim.table = table;
            if ((mdlAnimSlotAtConst(src, i)->anim.flags & MDLANIM_FLAG_LAYERED) == 0) {
                clump = dst->clump;
                hierarchy = NULL;
                func_004cb6e0(clump->object.parent, mdlFindFrameHierarchy, &hierarchy);
                RpClumpForAllAtomics(clump, mdlAtomicSetSkinHierarchy, mdlAnimSlotAt(dst, i)->anim.hierarchy = hierarchy);
                K_Clump_UpdateObjects(clump, mdlAnimSlotAt(dst, i)->anim.hierarchy);
                mdlAnimSlotAt(dst, i)->anim.hierarchy->flags |= 0x3000;
            } else {
                mdlAnimSlotAt(dst, i)->anim.flags |= MDLANIM_FLAG_LAYERED;
                mdlAnimSlotAt(dst, i)->anim.hierarchy = func_00466480(dst->animSlots[0].anim.hierarchy, 0, dst->animSlots[0].anim.hierarchy->flags, -1);
            }
        }
        srcResources = mdlAnimSlotAtConst(src, i)->anim.resources;
        if (srcResources != NULL) {
            dstResources = mdlAllocAnimResources(srcResources->count);
            for (j = 0; j < dstResources->count; j++) {
                if (srcResources->primary[j] != NULL) {
                    dstResources->primary[j] = mdlEffectListCopy(srcResources->primary[j]);
                }
                if (srcResources->secondary[j] != NULL) {
                    dstResources->secondary[j] = mdlCloneSharedWrapper(srcResources->secondary[j]);
                }
            }
            mdlAnimSlotAt(dst, i)->anim.resources = dstResources;
        }
    }
    trackTable = src->trackTable;
    if (trackTable != NULL) {
        trackTable->references++;
        dst->trackTable = trackTable;
    }
    blendTrack = src->trackAnim.blendTrack;
    if (blendTrack != NULL) {
        blendTrack->references++;
        dst->trackAnim.blendTrack = blendTrack;
        mdlSetupUvAnims(&dst->trackAnim, dst->clump);
        dst->trackAnim.isAnimEnd = 1;
    }
    block = src->runtimeData.refCountedData;
    if (block != NULL) {
        block->references++;
        dst->runtimeData.refCountedData = block;
    }
    if (src->runtimeData.motionData != NULL) {
        dst->runtimeData.motionData = mdlEffectListCopy(src->runtimeData.motionData);
        func_0031ded0(dst->runtimeData.motionData);
    }
    if (src->runtimeData.cueState.owner.cue != NULL) {
        mdlCueRetain(&dst->runtimeData.cueState, &src->runtimeData.cueState);
    }
    if (mdlAnimSlotHasData(dst, 0) != 0) {
        mdlAnimSet(dst, 0, 0, 0, 1);
    }
}
#pragma pop




// FUN_00317450
Model* mdlClone(const Model* mdl)
{
    Model* clone;

    clone = mdlInit(mdl->type, mdl->id);

    if (mdl->flags & MDL_FLAG_STREAMDONE)
    {
        mdlCopy(mdl, clone);

        clone->flags |= MDL_FLAG_STREAMDONE;
    }
    else
    {
        clone->flags |= MDL_FLAG_STREAMUNK1;
    }

    return clone;
}




// Matrix callback storage is contiguous to preserve all RenderWare matrix fields.
/* W389 measured mdlHierarchyUpdateWithLookAt opt_loop_invariants on + opt_lifetimes on: nd 4296 -> 4240; object 5360/5440 -> 5328/5440. */
// FUN_003174E0
void mdlDestroy(Model* mdl)
{
    void* data;
    MdlRuntimeBlock* block;
    u32 i;
    if (mdl->clump != NULL)
    {
        RpClumpDestroy(mdl->clump);
    }
    for (i = 0; i < MDL_ANIM_SLOT_COUNT; i++)
    {
        mdlAnimSlotRelease(&mdl->animSlots[i]);
    }
    if (mdl->unk_35c != NULL)
    {
        mdlReleaseAnimEntryTable(mdl->unk_35c);
        mdl->unk_35c = NULL;
    }
    data = mdl->trackAnim.blendTrack;
    if (data != NULL)
    {
        mdlReleaseBlendTrack(data);
        mdl->trackAnim.blendTrack = NULL;
    }
    block = mdl->runtimeData.refCountedData;
    if (block != NULL)
    {
        block->references = block->references - 1;
        if (block->references == 0)
        {
            RwFree(block->memory);
        }
    }
    if (mdl->clumpState != NULL)
    {
        K_Clump_FreeState(mdl->clumpState);
    }
    for (i = 0; i < MDL_ATTACHED_WPN_COUNT; i++)
    {
        /* first access through the element address: retail adds base + scaled index there and the later subscript reuses that sum (matching-levers E.5) */
        MdlAttachedWpn* wpn = &mdl->attachedWpns[i];
        if ((wpn->flags & MDL_ATTACHED_WPN_ENABLED) != 0 &&
            mdl->attachedWpns[i].wpnMdl != NULL)
        {
            mdlDestroyAttachedWpn(mdl, i);
        }
    }
    AfPackReleaseByOwner(mdl);
    if (mdl->runtimeData.motionData != NULL)
    {
        mdlEffectListDestroy(mdl->runtimeData.motionData);
    }
    mdlCueRelease(&mdl->runtimeData.cueState.owner.cue);
    if (mdl->prev != NULL)
    {
        mdl->prev->next = mdl->next;
    }
    if (mdl->next != NULL)
    {
        mdl->next->prev = mdl->prev;
    }
    else
    {
        sMdlListTails[mdl->type] = mdl->prev;
    }
    RwFree(mdl);
}




// FUN_003176C0
void mdlUpdateModelMatrix(Model* model)
{
    RwMatrix matrix;
    void* frame;

    frame = model->clump->object.parent;
    FUN_004c2f30(&matrix, &model->identityMat, (void*)model);
    FUN_004cb7f0(frame, &matrix, 0);
    mdlSetAttachedWpnParentMatrix(model, &matrix);
}





// FUN_00317730
void mdlUpdate(Model* mdl)
{
    RwMatrix matrix;
    void* frame;
    MdlAnimSlot* previous;
    u32 i;
    u32 j;
    u32 k;
    MdlAnimSlot* slot;

    if (mdl->flags & MDL_FLAG_STREAMDONE)
    {
        frame = mdl->clump->object.parent;
        FUN_004c2f30(&matrix, &mdl->identityMat, (void*)mdl);
        FUN_004cb7f0(frame, &matrix, 0);
        mdlSetAttachedWpnParentMatrix(mdl, &matrix);
        previous = NULL;
        if (mdlLookAtIsActive(mdl) != 0)
        {
            mdlLookAtSetTargetScale(mdl, &mdl->scale);
        }
        for (i = 0; i < MDL_ANIM_SLOT_COUNT; i++)
        {
            if (mdlAnimSlotHasData(mdl, i) != 0)
            {
                previous = mdlAnimSlotUpdate(&mdl->animSlots[i], previous);
            }
        }
        mdlUvAnimUpdate((MdlAnimControl*)&mdl->trackAnim);
        if (mdl->runtimeData.motionData != NULL)
        {
            func_0031dda0(mdl->runtimeData.motionData, &mdl->scale);
            mdlEffectListUpdatePoses(mdl->runtimeData.motionData, mdl);
        }
        for (j = 0; j < MDL_ANIM_SLOT_COUNT; j++)
        {
            /* element pointer on the first access: retail adds base + scaled index there (matching-levers E.5) */
            slot = &mdl->animSlots[j];
            if (slot->anim.resources != NULL)
            {
                mdlAnimResourceSetUpdate(slot->anim.resources, mdl);
            }
        }
        mdlCueOwnerUpdate(&mdl->runtimeData.cueState.owner);
        for (k = 0; k < MDL_ATTACHED_WPN_COUNT; k++)
        {
            if (mdlAttachedWpnAt(mdl, k)->flags & MDL_ATTACHED_WPN_ENABLED)
            {
                if (mdlAttachedWpnAt(mdl, k)->wpnMdl != NULL && mdlAttachedWpnIsLoaded(mdl, k) != 0)
                {
                    mdlAttachedWpnAt(mdl, k)->wpnMdl->identityMat = mdl->identityMat;
                    if (mdlAttachedWpnAt(mdl, k)->helperId != -1)
                    {
                        mdlGetHelperMatrix(mdl, mdlAttachedWpnAt(mdl, k)->helperId, mdlGetMatrix(mdlAttachedWpnAt(mdl, k)->wpnMdl));
                    }
                    else
                    {
                        mdlAttachedWpnAt(mdl, k)->wpnMdl->mat = mdl->mat;
                    }
                    mdlAnimSetSpeed(mdlAttachedWpnAt(mdl, k)->wpnMdl, 0, mdl->animSlots[0].anim.speed);
                    mdlUpdate(mdlAttachedWpnAt(mdl, k)->wpnMdl);
                }
            }
        }
    }
}




/* Draws a model: advances it, sets the render state, applies the colour scale to the clump, draws the clump or its effect buckets, pushes colour/scale to the motion data,
 * the per-slot effect lists and attachments and the attached weapon models, then the lookAt/track tail. */
// FUN_00317A20
void mdlDraw(Model* mdl)
{
    /* retail view (config/retail_view_allowlist.txt): this unit passes the cue mode as the halfword it loads. */
    extern void mdlEffectListDrawInLayer(u8** list, u16 mode);
    KClumpFreeState* state;
    RwRGBAReal real;
    RwRGBAReal tint;
    RwRGBA quantized;
    MdlColorScale scale;
    u32 uncolored;
    RpClump* clump;
    u32 weaponUncolored;
    u16 mode;
    MdlAnimResourceSet* resources;
    MdlAnimSlot* slot;
    MdlTrackPlayer* player;
    u32 drawn;
    u32 plain;
    u16 i;
    u16 j;
    u16 k;
    u16 m;

    if (mdl->flags & MDL_FLAG_STREAMDONE) {
        drawn = 0;
        if (!(mdl->flags & MDL_FLAG_ATTACHED)) {
            mdlUpdate(mdl);
        }
        if (!(mdl->flags & MDL_FLAG_NODRAW) && (s32)mdl->color.a > 0) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (mdl->flags & MDL_FLAG_ZTEST) ? 1 : 0);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (mdl->flags & MDL_FLAG_ZWRITE) ? 1 : 0);
            RwRenderStateSet(rwRENDERSTATEFOGENABLE, (mdl->flags & MDL_FLAG_FOG) ? 1 : 0);
            RwRenderStateSet(rwRENDERSTATECULLMODE, (mdl->flags & MDL_FLAG_CULLFRONT) ? 3 : 2);
            mdlTrackPlayerUpdate((MdlTrackPlayer*)&mdl->trackTable, &mdl->animSlots[0].anim);
            clump = mdl->clump;
            scale.color = &mdl->color;
            scale.flags = 0;
            RpClumpForAllAtomics(clump, mdlMatColorScaleCallback, &scale);
            if (!(mdl->flags & MDL_FLAG_SPECIAL_TRANS) || mdl->color.a == 0xFF) {
                state = mdl->clumpState;
                if (state == NULL) {
                    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)mdl->gsAlpha1Reg);
                    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)mdl->gsTest1Reg);
                    K_Clump_RenderVisibleAtomics(mdl->clump);
                } else if ((mdl->flags & (MDL_FLAG_ZTEST | MDL_FLAG_ZWRITE)) == 0x18) {
                    K_Clump_DrawPrimaryPass(state, 1);
                    K_Clump_DrawSecondaryPass(state, 1);
                    K_Clump_DrawBlendPass(state, 1);
                } else {
                    K_Clump_DrawPrimaryPass(state, 0);
                    K_Clump_DrawSecondaryPass(state, 0);
                    K_Clump_DrawBlendPass(state, 0);
                }
            } else {
                mdlDrawSpecialTransparent(mdl);
            }
            if (mdl->runtimeData.motionData != NULL) {
                plain = 1;
                if (mdl->flags & MDL_FLAG_UNK8000) {
                    clump = mdl->clump;
                    uncolored = 1;
                    RpClumpForAllAtomics(clump, mdlMatColorUncoloredCallback, &uncolored);
                    if (uncolored != 0) {
                        plain = 0;
                    }
                }
                if (plain != 0) {
                    if (!(mdl->flags & MDL_FLAG_KEEP_EFFECT_COLOR)) {
                        real.r = (f32)(u32)mdl->color.r * (1.0f / 255.0f);
                        real.g = (f32)(u32)mdl->color.g * (1.0f / 255.0f);
                        real.b = (f32)(u32)mdl->color.b * (1.0f / 255.0f);
                        real.a = (f32)(u32)mdl->color.a * (1.0f / 255.0f);
                        tint.r = (f32)(u32)mdl->runtimeData.cueState.tint.r * (1.0f / 255.0f);
                        tint.g = (f32)(u32)mdl->runtimeData.cueState.tint.g * (1.0f / 255.0f);
                        tint.b = (f32)(u32)mdl->runtimeData.cueState.tint.b * (1.0f / 255.0f);
                        tint.a = (f32)(u32)mdl->runtimeData.cueState.tint.a * (1.0f / 255.0f);
                        real.r *= tint.r;
                        real.g *= tint.g;
                        real.b *= tint.b;
                        real.a *= tint.a;
                        quantized.r = (s32)(0.5f + 255.0f * real.r);
                        quantized.g = (s32)(0.5f + 255.0f * real.g);
                        quantized.b = (s32)(0.5f + 255.0f * real.b);
                        quantized.a = (s32)(0.5f + 255.0f * real.a);
                        mdlEffectListSetColor(mdl->runtimeData.motionData, &quantized);
                        if ((s32)quantized.a > 0) {
                            mdlEffectListDrawInLayer(mdl->runtimeData.motionData, mdl->runtimeData.cueState.mode);
                        }
                    } else {
                        mdlEffectListDrawInLayer(mdl->runtimeData.motionData, mdl->runtimeData.cueState.mode);
                    }
                    drawn = 1;
                }
            }
            for (i = 0; i < MDL_ANIM_SLOT_COUNT; i++) {
                slot = &mdl->animSlots[i];
                resources = slot->anim.resources;
                if (resources != NULL) {
                    resources->scale = mdl->scale;
                    if (!(mdl->flags & MDL_FLAG_KEEP_EFFECT_COLOR)) {
                        mdl->animSlots[i].anim.resources->color = mdl->color;
                    }
                    mode = mdl->runtimeData.cueState.mode;
                    resources = mdl->animSlots[i].anim.resources;
                    if (resources->effects != NULL) {
                        mdlEffectListSetColor(resources->effects, &resources->color);
                        mdlEffectListDrawInLayer(resources->effects, mode);
                    }
                    if (resources->attachment != NULL) {
                        mdlAttachmentSetColor(resources->attachment, &resources->color);
                        mdlAttachmentMarkDirty(resources->attachment);
                    }
                    drawn = 1;
                }
            }
            for (j = 0; j < MDL_ATTACHED_WPN_COUNT; j++) {
                if (mdlAttachedWpnAt(mdl, j)->flags & MDL_ATTACHED_WPN_ENABLED) {
                    if (mdlAttachedWpnAt(mdl, j)->wpnMdl != NULL && mdlAttachedWpnIsLoaded(mdl, j) != 0) {
                        clump = mdlAttachedWpnAt(mdl, j)->wpnMdl->clump;
                        weaponUncolored = 1;
                        RpClumpForAllAtomics(clump, mdlMatColorUncoloredCallback, &weaponUncolored);
                        if (weaponUncolored == 0) {
                            mdlSetColor(mdlAttachedWpnAt(mdl, j)->wpnMdl, &mdl->color);
                            if (!(mdl->flags & MDL_FLAG_SPECIAL_TRANS)) {
                                mdlAttachedWpnAt(mdl, j)->wpnMdl->flags &= ~MDL_FLAG_SPECIAL_TRANS;
                            } else {
                                mdlAttachedWpnAt(mdl, j)->wpnMdl->flags |= MDL_FLAG_SPECIAL_TRANS;
                            }
                            mdlDraw(mdlAttachedWpnAt(mdl, j)->wpnMdl);
                        }
                    }
                }
            }
        }
        if (!(mdl->flags & MDL_FLAG_NODRAW)) {
            if (mdl->flags & MDL_FLAG_FULLSHADOW) {
                mdlDrawPlanarShadow(mdl);
            }
            if (mdl->type != MODEL_TYPE_NPC && !(mdl->flags & MDL_FLAG_UNK8000) && (s32)mdl->color.a > 0) {
                if (mdl->trackTable != NULL) {
                    if (mdl->trackCurrent != 0) {
                        func_00320640(mdl->trackCurrent, 0.0f, 1.0f);
                    }
                }
                for (m = 0; m < MDL_ATTACHED_WPN_COUNT; m++) {
                    if (mdlAttachedWpnAt(mdl, m)->flags & MDL_ATTACHED_WPN_ENABLED) {
                        if (mdlAttachedWpnAt(mdl, m)->wpnMdl != NULL && mdlAttachedWpnIsLoaded(mdl, m) != 0) {
                            player = (MdlTrackPlayer*)&mdlAttachedWpnAt(mdl, m)->wpnMdl->trackTable;
                            if (player->tracks != NULL) {
                                if (player->current != NULL) {
                                    func_00320640((u32)player->current, 0.0f, 1.0f);
                                }
                            }
                        }
                    }
                }
            }
        }
        if (drawn == 1 && mdl->runtimeData.cueState.mode == MDL_EFFECT_LAYER_IMMEDIATE) {
            mdlEffectDrawImmediateLayer(8);
        }
    }
}




// FUN_003182D0
u32 mdlAnimSet(Model* mdl, u16 slotIdx, s16 id, u16 blendFrameCount, u16 flags)
{
    MdlAnim* anim;
    MdlAnimEntry* entry;
    u16 i;
    if (mdlAnimHasEntry(mdl, slotIdx, id))
    {
        if (slotIdx == 0)
        {
            if (id >= 0 && MDL_ANIM_HAS_CLIP(mdl->animSlots[0].anim.table, id))
            {
                entry = &mdl->animSlots[0].anim.table->entries[id];
                mdl->identityMat = entry->identityMat;
            }
            else
            {
                RwMatrixSetIdentity(&mdl->identityMat);
            }
            mdlUvAnimSet(mdl->clump, (MdlAnimControl*)&mdl->trackAnim, id, blendFrameCount, flags);
        }
        mdlAnimSlotSet(&mdl->animSlots[slotIdx], id, blendFrameCount, flags);
        if (mdl->runtimeData.cueState.owner.cue != NULL && (flags & 0x40) == 0 && slotIdx == 0)
        {
            mdlCueOwnerStartAnimCue(&mdl->runtimeData.cueState.owner, id, blendFrameCount);
        }
        for (i = 0; i < MDL_ATTACHED_WPN_COUNT; i++)
        {
            /* first access through the element address: retail adds base + scaled index there and the later subscript reuses that sum (matching-levers E.5) */
            MdlAttachedWpn* wpn = &mdl->attachedWpns[i];
            if ((wpn->flags & MDL_ATTACHED_WPN_ENABLED) != 0 && mdl->attachedWpns[i].wpnMdl != NULL &&
                mdlAttachedWpnIsLoaded(mdl, i))
            {
                mdlAnimSet(mdl->attachedWpns[i].wpnMdl, 0, id, blendFrameCount, flags);
            }
        }
    }
    return true;
}




// FUN_00318540
s16 mdlAnimGetId(Model* mdl, u16 slotIdx)
{
    if (mdlAnimSlotHasData(mdl, slotIdx))
    {
        return mdl->animSlots[slotIdx].anim.id;
    }

    return -1;
}




// Provisional name: the verb / noun is the lane's wording for: Does this animation slot have any data (clip table, or a material ..., no P3 string names the step
// FUN_003185b0
u32 mdlAnimSlotHasData(const Model* mdl, u16 slotIdx)
{
    if (slotIdx == 0)
    {
        if (mdl->animSlots[0].anim.table == NULL && mdl->unk_35c == NULL)
        {
            return false;
        }
    }
    else
    {
        if (mdl->animSlots[slotIdx].anim.table == NULL)
        {
            return false;
        }
    }
    
    return true;
}




// FUN_00318620
u32 mdlAnimHasEntry(Model* mdl, u16 slotIdx, s16 id)
{
    MdlAnimEntryTable* table;
    MdlTrackTable* tracks;
    u32 valid;

    valid = 0;
    table = mdl->animSlots[slotIdx].anim.table;
    if (table != NULL && id < table->count && table->entries[id].rtAnim != NULL)
    {
        valid = 1;
    }
    if (slotIdx == 0 && ((tracks = mdl->trackTable) != NULL) &&
        id < tracks->count &&
        tracks->entries[id].track != NULL)
    {
        valid = 1;
    }
    return valid;
}




/* W389 measured mdlAnimSlotUpdate opt_propagation off: nd 746 -> 608; object 1104/1104 -> 1100/1104. */
// FUN_003186E0
u32 mdlAnimEntryIsPlaceholder(Model* mdl, u16 slotIdx, s16 id)
{
    MdlAnimEntryTable* table;
    u32 result;
    s32 valid;

    result = 0;
    valid = 0;
    table = mdl->animSlots[slotIdx].anim.table;
    if (table != NULL && table->count > id) {
        valid = 1;
    }
    if (valid) {
        if (table->entries[id].rtAnim == &gMdlPlaceholderAnimClip) {
            result = 1;
        }
    }
    return result;
}




// Provisional name: the verb / noun is the lane's wording for: Set the current frame of the animation on a slot (and of the UV ..., no P3 string names the step
// FUN_00318770
void mdlAnimSetFrame(Model* mdl, u16 slotIdx, f32 frame)
{
    MdlAnimEntryTable* table;
    RpHAnimHierarchy* hierarchy;
    s16 id;
    f32 scaledFrame;

    scaledFrame = gFrameDuration * frame;
    id = mdl->animSlots[slotIdx].anim.id;
    if (id >= 0)
    {
        table = mdl->animSlots[slotIdx].anim.table;
        if (MDL_ANIM_HAS_CLIP(table, id))
        {
            hierarchy = mdl->animSlots[slotIdx].anim.hierarchy;
            func_004b74c0(hierarchy->currentAnim, scaledFrame);
            mdl->animSlots[slotIdx].anim.flags |= MDLANIM_FLAG_FRAMESET;
        }
    }
    if (slotIdx == 0)
    {
        mdlUvAnimSetTime(&mdl->trackAnim, scaledFrame);
    }
}



/* Duration of the slot's current clip in frames (clip duration / gFrameDuration), 0 when the slot has no valid clip. */
// FUN_00318870
f32 mdlAnimGetDurationInFrame(Model* mdl, u16 slotIdx)
{
    f32 duration;

    if (mdl->animSlots[slotIdx].anim.id < 0)
    {
        duration = 0.0f;
    }
    else
    {
        if (mdl->animSlots[slotIdx].anim.hierarchy == NULL ||
           (mdl->animSlots[slotIdx].anim.hierarchy->currentAnim == NULL))
        {
            duration = 0.0f;
        }
        else
        {
            if (mdl->animSlots[slotIdx].anim.hierarchy->currentAnim->pCurrentAnim == NULL)
            {
                duration = 0.0f;
            }
            else
            {
                duration = mdl->animSlots[slotIdx].anim.hierarchy->currentAnim->pCurrentAnim->duration;
            }
        }
    }

    return duration / gFrameDuration;
}




// FUN_00318910
f32 mdlAnimGetDurationInFrameById(Model* mdl, u16 slotIdx, s16 animId)
{
    f32 duration;

    if (mdl->animSlots[slotIdx].anim.hierarchy == NULL)
    {
        duration = 0.0f;
    }
    else
    {
        duration = mdl->animSlots[slotIdx].anim.table->entries[animId].rtAnim->duration;
    }

    return duration / gFrameDuration;
}




// FUN_00318990
f32 mdlAnimGetCurrentFrame(Model* mdl, u16 slotIdx)
{
    f32 currTime;

    if (mdl->animSlots[slotIdx].anim.id < 0)
    {
        currTime = 0.0f;
    }
    else
    {
        currTime = mdl->animSlots[slotIdx].anim.currTime;
    }

    return currTime / gFrameDuration;
}




// FUN_003189F0
void mdlAnimSetSpeed(Model* mdl, u16 slotIdx, f32 speed)
{
    mdl->animSlots[slotIdx].anim.speed = speed;
    if (slotIdx == 0)
    {
        mdl->trackAnim.speed = speed;
    }
}




// FUN_00318a30
void mdlTranslate(Model* mdl, const RwV3d* translation, RwOpCombineType combineOp)
{
    RwMatrixTranslate(&mdl->mat, translation, combineOp);
}

// FUN_00318a50
void mdlRotate(Model* mdl, const RwV3d* axis, f32 angle, RwOpCombineType combineOp)
{
    RwMatrixRotate(&mdl->mat, axis, angle, combineOp);
}

// FUN_00318a70
/* Retail forwards its arguments straight to RwMatrixTransform: the wrapper never
 * touches a0-a2, so its callee inherits them. */
void mdlTransform(Model* mdl, RwMatrix* matrix, RwOpCombineType combineOp)
{
    RwMatrixTransform(&mdl->mat, matrix, combineOp);
}

// FUN_00318a90
void mdlScale(Model* mdl, const RwV3d* scale, RwOpCombineType combineOp)
{
    mdl->scale = *scale;

    RwMatrixScale(&mdl->mat, scale, combineOp);
}

// FUN_00318ad0
void mdlSetColor(Model* mdl, const RwRGBA* color)
{
    mdl->color = *color;
}

// FUN_00318b00
RwRGBA* mdlGetColor(Model* mdl)
{
    return &mdl->color;
}



// FUN_00318B10
void mdlInitIdentityMatrix(RwMatrix* matrix)
{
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
    matrix->flags = matrix->flags | rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
    return;
}



// FUN_00318b60
RwMatrix* mdlGetMatrix(Model* mdl)
{
    return &mdl->mat;
}




// FUN_00318b70
RwFrame* mdlGetClumpFrame(Model* mdl)
{
    return (RwFrame*)mdl->clump->object.parent;
}




// FUN_00318b80
RpClump* mdlGetClump(Model* mdl)
{
    return mdl->clump;
}




/* Recompute the pose matrices of the model and its attached weapons from the current animation time (no time step). */
// Provisional name: the verb / noun is the lane's wording for: Recompute the pose matrices of the model and its attached weapons ..., no P3 string names the step
// FUN_00318B90
u32 mdlUpdatePoseMatrices(Model* mdl)
{
    Model* model = (Model*)mdl;
    MdlAnimEntryTable* table;
    Model* child;
    MdlAnimEntryTable* childTable;
    RtAnimAnimation* clip;
    MdlAnimEntry* childEntries;
    s16 childIndex;
    u16 slotIndex;

    table = model->animSlots[0].anim.table;
    if (MDL_ANIM_HAS_CLIP(table, model->animSlots[0].anim.id))
    {
        func_00466ef0(model->animSlots[0].anim.hierarchy);
        for (slotIndex = 0; slotIndex < MDL_ATTACHED_WPN_COUNT; slotIndex++)
        {
            if ((mdlAttachedWpnAt(model, slotIndex)->flags & MDL_ATTACHED_WPN_ENABLED) != 0 && mdlAttachedWpnAt(model, slotIndex)->wpnMdl != NULL && mdlAttachedWpnIsLoaded(model, slotIndex) != 0)
            {
                child = mdlAttachedWpnAt(model, slotIndex)->wpnMdl;
                childTable = child->animSlots[0].anim.table;
                if (childTable != NULL)
                {
                    childIndex = child->animSlots[0].anim.id;
                    if (childIndex < childTable->count)
                    {
                        childEntries = childTable->entries;
                        childEntries += childIndex;
                        clip = childEntries->rtAnim;
                        if (clip != NULL && clip != &gMdlPlaceholderAnimClip)
                        {
                            func_00466ef0(child->animSlots[0].anim.hierarchy);
                        }
                    }
                }
            }
        }
        return 1;
    }
    return 0;
}




/* measured: retail keeps the separate body, test and found-index masks; with common-subexpression
 * elimination on they merge into one (nd 13 -> 0). */
#pragma push
#pragma opt_common_subs off
/* Resolve a keyed attachment entry and compose its matrix with the matching clump frame. */
static inline s32 mdlMatrixFromTable(MdlRuntimeBlock* list, Model* owner, s32 input, RwMatrix* dst)
{
    u8* container;
    s32 count, key, bodyIndex, testIndex, foundIndex, value, result;
    u16 index;
    MdlMatrixEntry* entry;
    u8* temp;

    container = (u8*)owner->clump;
    count = list->count;
    index = 0;
    key = input & 0xFFFF;
    while ((testIndex = index & 0xFFFF) < count) {
        bodyIndex = index & 0xFFFF;
        entry = list->memory + bodyIndex;
        if (key == entry->id) {
            break;
        }
        index += 1;
    }
    if (testIndex == count) {
        result = 0;
    } else {
        foundIndex = index & 0xFFFF;
        entry = list->memory + foundIndex;
        value = entry->frameId;
        temp = ((RwObject*)container)->parent;
        temp = mdlFindFrame(temp, value);
        if (temp == 0) {
            result = 0;
        } else {
            FUN_004c2f30(dst, &entry->matrix, RwFrameGetLTM((RwFrame *)temp));
            result = 1;
        }
    }
    return result;
}
/* Get the matrix of helper (attach point) `key` of the model into `outMatrix`: from the model's matrix table (or the
 * user-data frame when there is none) times the model matrix; returns 1 when a matrix was produced. P4 twin
 * mdlCopyIndexedMatrix. */
// FUN_00318D10
u32 mdlGetHelperMatrix(Model* mdl, u32 key, RwMatrix* outMatrix)
{
    MdlRuntimeBlock* table;
    u32 result;
    u8* sourceBytes;

    table = mdl->runtimeData.refCountedData;
    if (table != NULL)
    {
        result = mdlMatrixFromTable(table, mdl, key, outMatrix);
    }
    else
    {
        sourceBytes = (u8*)K_Clump_FindIntUsrDataFrame(mdl->clump, "per3HelperId", key);
        if (sourceBytes == NULL)
        {
            result = 0;
        }
        else
        {
            sourceBytes = (u8*)RwFrameGetLTM((RwFrame *)sourceBytes);
            *outMatrix = *(RwMatrix*)sourceBytes;
            result = 1;
        }
    }
    return result;
}
#pragma pop




/* W389 measured mdlUvAnimSet opt_lifetimes on: nd 729 -> 726; object 1208/1248 -> 1208/1248. */
// FUN_00318ED0
s32 mdlGetHelperPosition(Model* mdl, u32 attachId, RwV3d* out)
{
    s32 found;
    RwFrame* frame;
    RwMatrix matrix;

    if (mdl->runtimeData.refCountedData != NULL) {
        found = mdlComputeAttachMatrix(&matrix, mdl->runtimeData.refCountedData, attachId & 0xffff, mdl->clump);
    } else {
        frame = K_Clump_FindIntUsrDataFrame(mdl->clump, "per3HelperId", attachId);
        if (frame == 0) {
            found = 0;
        } else {
            matrix = *RwFrameGetLTM(frame);
            found = 1;
        }
    }
    if (found == 0) {
        return false;
    }
    *out = matrix.pos;
    return true;
}




/* W389 measured mdlUvAnimUpdate opt_lifetimes on: nd 446 -> 415; object 724/736 -> 720/736. */
// FUN_00318FC0
u32 mdlGetHelperCount(Model* mdl)
{
    MdlRuntimeBlock* block;

    block = mdl->runtimeData.refCountedData;
    if (block != NULL) {
        return block->count;
    }
    return K_Clump_CountIntUsrData(mdl->clump, "per3HelperId");
}




// FUN_00319010
void mdlEnableFullShadow(Model* mdl)
{
    mdl->flags |= MDL_FLAG_FULLSHADOW;
}




/* W323 measured func_00315090 opt_loop_invariants on: nd195 -> nd188; object 292/320. */
// FUN_00319030
void mdlDisableFullShadow(Model* mdl)
{
    mdl->flags &= ~MDL_FLAG_FULLSHADOW;
}




// FUN_00319050
void mdlSetSpecialTransparency(Model* mdl)
{
    mdl->flags |= MDL_FLAG_SPECIAL_TRANS;
}




// FUN_00319070
void mdlClearSpecialTransparency(Model* mdl)
{
    mdl->flags &= ~MDL_FLAG_SPECIAL_TRANS;
}




// FUN_00319090
void mdlLookAtSetBlendRotFactor(Model* mdl, f32 blendRotFactor)
{
    mdl->animSlots[0].lookAt.blendRotFactor = blendRotFactor;
}



/* W389 measured func_00315f50 opt_dead_assignments off: nd 563 -> 559; object 892/976 -> 892/976. */
// FUN_003190a0
void mdlLookAtSetMaxAngles(Model* mdl, f32 maxPitchAngle, f32 maxYawAngle)
{
    mdl->animSlots[0].lookAt.maxPitchAngle = maxPitchAngle;
    mdl->animSlots[0].lookAt.maxYawAngle = maxYawAngle;
}




// FUN_003190b0
void mdlLookAtSetTargetPosXYZ(Model* mdl, const RwV3d* target)
{
    mdl->animSlots[0].lookAt.flags |= MDLLOOKAT_FLAG_XYZ;
    mdl->animSlots[0].lookAt.flags &= ~(MDLLOOKAT_FLAG_XYZCS | MDLLOOKAT_FLAG_XY);
    mdl->animSlots[0].lookAt.flags &= ~MDLLOOKAT_FLAG_NOTARGET;

    mdl->animSlots[0].lookAt.targetPos = *target;
}




// FUN_00319100
void mdlLookAtSetTargetPosXYZCS(Model* mdl, const RwV3d* target)
{
    mdl->animSlots[0].lookAt.flags |= MDLLOOKAT_FLAG_XYZCS;
    mdl->animSlots[0].lookAt.flags &= ~(MDLLOOKAT_FLAG_XYZ | MDLLOOKAT_FLAG_XY);
    mdl->animSlots[0].lookAt.flags &= ~MDLLOOKAT_FLAG_NOTARGET;

    mdl->animSlots[0].lookAt.targetPos = *target;
}




// FUN_00319150
void mdlLookAtSetTargetPosXY(Model* mdl, f32 xTarget, f32 yTarget)
{
    mdl->animSlots[0].lookAt.flags |= MDLLOOKAT_FLAG_XY;
    mdl->animSlots[0].lookAt.flags &= ~(MDLLOOKAT_FLAG_XYZCS | MDLLOOKAT_FLAG_XYZ);
    mdl->animSlots[0].lookAt.flags &= ~MDLLOOKAT_FLAG_NOTARGET;

    mdl->animSlots[0].lookAt.targetPos.x = xTarget;
    mdl->animSlots[0].lookAt.targetPos.y = yTarget;
}




// FUN_00319190
void mdlLookAtDisableTarget(Model* mdl)
{
    mdl->animSlots[0].lookAt.flags |= MDLLOOKAT_FLAG_NOTARGET;
}




// Provisional name: the verb / noun is the lane's wording for: Ask the look-at controller to snap back to the animated pose on its ..., no P3 string names the step
// FUN_003191b0
void mdlLookAtRequestSnap(Model* mdl)
{
    mdl->animSlots[0].lookAt.flags |= MDLLOOKAT_FLAG_SNAP;
}




/* W323 measured mdlSetupLoadedClump opt_common_subs off: nd259 -> nd197; object 456/464. */
// FUN_003191d0
u32 mdlLookAtIsActive(Model* mdl)
{
    return (mdl->animSlots[0].lookAt.flags & (MDLLOOKAT_FLAG_XYZCS |
                                              MDLLOOKAT_FLAG_XYZ   |
                                              MDLLOOKAT_FLAG_XY    | 
                                              MDLLOOKAT_FLAG_NOTARGET)) != 0;
}




// FUN_003191f0
void mdlLookAtSetFlags(Model* mdl, u16 flags)
{
    mdl->animSlots[0].lookAt.flags = flags;
}




// FUN_00319200
u16 mdlLookAtGetFlags(Model* mdl)
{
    return mdl->animSlots[0].lookAt.flags;
}




/* W389 measured mdlDraw opt_lifetimes on: nd 1381 -> 1367; object 2164/2224 -> 2164/2224. */
// FUN_00319210
void mdlLookAtSetTargetScale(Model* mdl, const RwV3d* scale)
{
    mdl->animSlots[0].lookAt.targetScale = *scale;
}
























// FUN_00319230
void mdlSetEffectLayer(Model* mdl, u16 layer)
{
    u16 i;

    mdl->runtimeData.cueState.mode = layer;
    for (i = 0; i < MDL_ATTACHED_WPN_COUNT; i++) {
        /* first access through the element address: retail adds base + scaled index there and the later subscript reuses that sum (matching-levers E.5) */
        MdlAttachedWpn* wpn = &mdl->attachedWpns[i];
        if ((wpn->flags & MDL_ATTACHED_WPN_ENABLED) != 0 && mdl->attachedWpns[i].wpnMdl != NULL) {
            mdl->attachedWpns[i].wpnMdl->runtimeData.cueState.mode = layer;
        }
    }
}





// Provisional name: the verb / noun is the lane's wording for: Create and attach a weapon model loaded from a CD path, no P3 string names the step
// FUN_003192A0


void mdlCreateAttachedWpnFromPath(Model* parent, u16 slotIdx, u16 type, u16 id, const char* path,
                   u32 readMode)
{
    Model* mdl;

    mdl = mdlInit(type, id);

    if (readMode & MDL_READSYNC)
    {
        mdl->flags |= MDL_FLAG_STREAMSYNC;
    }

    mdlStreamInit(mdl);
    mdlStreamRequestCdvd(mdl, path);
    mdlStreamRead(mdl);

    parent->attachedWpns[slotIdx].wpnMdl = mdl;
    mdl->flags |= MDL_FLAG_ATTACHED;
    parent->attachedWpns[slotIdx].wpnMdl->flags |= MDL_FLAG_UNK8000;
    parent->attachedWpns[slotIdx].flags |= MDL_ATTACHED_WPN_ENABLED;
}




// Provisional name: the verb / noun is the lane's wording for: Create and attach a weapon model from RMD bytes already in memory, no P3 string names the step
// FUN_00319390
void mdlCreateAttachedWpnFromRmdMemory(Model* mdl, u16 wpnIdx, u16 type, u16 id, void* rmdMemory, u32 rmdSize, u32 readMode)
{
    Model* wpnMdl;
    MdlRmdFileMemory rmd;

    wpnMdl = mdlInit(type, id);
    if ((readMode & 1) != 0) {
        wpnMdl->flags |= MDL_FLAG_STREAMSYNC;
    }
    mdlStreamInit(wpnMdl);
    rmd.memory = rmdMemory;
    rmd.size = rmdSize;
    mdlStreamSetRmdFileMemory(wpnMdl, &rmd);
    mdlStreamRead(wpnMdl);
    mdl->attachedWpns[wpnIdx].wpnMdl = wpnMdl;
    wpnMdl->flags |= MDL_FLAG_ATTACHED;
    mdl->attachedWpns[wpnIdx].wpnMdl->flags |= MDL_FLAG_UNK8000;
    mdl->attachedWpns[wpnIdx].flags |= MDL_ATTACHED_WPN_ENABLED;
}




// Provisional name: the verb / noun is the lane's wording for: Attach the weapon model (type, id) to a slot: load it, or share the ..., no P3 string names the step
// FUN_00319490
void mdlCreateAttachedWpn(Model* mdl, u16 slotIndex, u16 type, u16 id, u32 readMode)
{
    Model* weapon;
    char path[0x100];

    if (mdlSearch(type, id, 0) == NULL) {
        Model* loadedWeapon;

        mdlFileResolvePackPath(type, id, path);
        loadedWeapon = mdlCreateFromPath(type, id, path, readMode);
        if (mdlFileIsTypePac(type, id)) {
            mdlStreamSetPacked(loadedWeapon, true);
        }
        /* Publish the configured weapon at the join (retail 0x319538). */
        weapon = loadedWeapon;
    } else {
        Model* sharedWeapon = mdlInit(type, id);

        if (readMode & MDL_READSYNC) {
            sharedWeapon->flags |= MDL_FLAG_STREAMSYNC;
        }
        sharedWeapon->flags |= MDL_FLAG_STREAMUNK1;
        mdlStreamRead(sharedWeapon);
        weapon = sharedWeapon;
    }

    mdl->attachedWpns[slotIndex].wpnMdl = weapon;
    weapon->flags |= MDL_FLAG_ATTACHED;
    mdl->attachedWpns[slotIndex].wpnMdl->flags |= MDL_FLAG_UNK8000;
    mdl->attachedWpns[slotIndex].flags |= MDL_ATTACHED_WPN_ENABLED;
}




// Template probe: reversing the two top-level branches to match mdlGetHelperPosition
// retained 420/448 bytes but regressed normalized diff 268 -> 287; reverted.
/* W323 measured mdlGetHelperMatrix opt_loop_invariants on: nd268 -> nd266; object 420/448. */
// Provisional name: the verb / noun is the lane's wording for: Attach a copy of an already created model as a weapon, no P3 string names the step, never ran in the 96 traced runs
// FUN_003195F0
void mdlCreateAttachedWpnFromModel(Model* mdl, u16 wpnIdx, Model* src)
{
    Model* wpnMdl;

    wpnMdl = mdlInit(src->type, src->id);
    if ((src->flags & MDL_FLAG_STREAMDONE) != 0) {
        mdlCopy(src, wpnMdl);
        wpnMdl->flags |= MDL_FLAG_STREAMDONE;
    } else {
        wpnMdl->flags |= MDL_FLAG_STREAMUNK1;
    }
    mdl->attachedWpns[wpnIdx].wpnMdl = wpnMdl;
    wpnMdl->flags |= MDL_FLAG_ATTACHED;
    mdl->attachedWpns[wpnIdx].wpnMdl->flags |= MDL_FLAG_UNK8000;
    mdl->attachedWpns[wpnIdx].flags |= MDL_ATTACHED_WPN_ENABLED;
}




// Provisional name: the verb / noun is the lane's wording for: Set which helper (attach point) of the owner an attached weapon is ..., no P3 string names the step
// FUN_003196d0
void mdlAttachedWpnSetHelperId(Model* mdl, u16 wpnIdx, s32 value)
{
    mdl->attachedWpns[wpnIdx].helperId = value;
}




// FUN_003196F0
void mdlDestroyAttachedWpn(Model* mdl, u16 wpnIdx)
{
    if (mdl->attachedWpns[wpnIdx].wpnMdl != NULL) {
        mdlDestroy(mdl->attachedWpns[wpnIdx].wpnMdl);
        mdl->attachedWpns[wpnIdx].wpnMdl = NULL;
        mdl->attachedWpns[wpnIdx].flags &= ~1;
    }
}




// Provisional name: the verb / noun is the lane's wording for: Is the attached weapon in this slot loaded (or absent)? Polls its ..., no P3 string names the step
// FUN_00319770
u32 mdlAttachedWpnIsLoaded(Model* mdl, u16 wpnIdx)
{
    Model* wpnMdl;

    wpnMdl = mdl->attachedWpns[wpnIdx].wpnMdl;
    if (wpnMdl == NULL)
    {
        return true;
    }

    return mdlStreamRead(wpnMdl);
}




#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
// FUN_003197C0
void mdlSetAttachedWpnParentMatrix(Model* mdl, RwMatrix* matrix)
{
    u16 i;

    for (i = 0; i < MDL_ATTACHED_WPN_COUNT; i++)
    {
        if (mdl->attachedWpns[i].wpnMdl != NULL)
        {
            mdl->attachedWpns[i].wpnMdl->attachMat = *matrix;
        }
    }
}
#pragma pop




// FUN_00319840
void mdlStreamInit(Model* mdl)
{
    MdlStream* stream;

    stream = RwMalloc(sizeof(MdlStream), rwMEMHINTDUR_GLOBAL);
    mdl->stream = stream;
    memset(stream, 0, sizeof(MdlStream));
}




// FUN_003198a0
void mdlStreamSetRmdFileMemory(Model* mdl, const MdlRmdFileMemory* rmd)
{
    MdlStream* stream;
    stream = mdl->stream;

    stream->rmd.memory = rmd->memory;
    stream->rmd.size = rmd->size;
}




// FUN_003198c0
void mdlStreamRequestCdvd(Model* mdl, const char* path)
{
    MdlStream* stream;
    stream = mdl->stream;

    stream->cdvd = H_Cdvd_Request(path, HCDVD_FILENORMAL);
    stream->rws = NULL;
}




// Provisional name: the verb / noun is the lane's wording for: Mark the model stream's file as a pack (RMD + cue data) or a plain RMD, no P3 string names the step
// FUN_00319900
void mdlStreamSetPacked(Model* mdl, u32 value)
{
    mdl->stream->isInPacFile = value;
}




/* Required for Mdl matrix aggregate copy under MWCCPS2 b210 (without: nd32). */
// FUN_00319910
void mdlStreamDestroy(Model* mdl)
{
    if (mdl->stream->trackRequests != NULL)
    {
        RwFree(mdl->stream->trackRequests);
    }

    RwFree(mdl->stream);
    mdl->stream = NULL;
}
    



/* W323 measured mdlStreamParseChunks opt_loop_invariants on: nd3132 -> nd3045; object 4304/4448. */
/* W389 measured mdlStreamParseChunks additional opt_lifetimes on: nd 3045 -> 3024; object 4304/4448 -> 4284/4448. */
/* W419 prologue/branch negatives: baseline nd3024/object4284/window4448/rate0.705882; branch-local scratch nd3024/object4284/window4448/rate0.705882; branch-base recompute nd3296/object4276/window4448/rate0.770814. */
/* Animation count every stream slot starts with until a 0xF0F000F0 chunk sets its own. */
#define MDL_STREAM_DEFAULT_CAPACITY 0x20
/* Effect chunk header (0xF0F000E0): the entries first..last share the payload that follows. */
typedef struct MdlEffectChunk {
    u16 first;
    u16 last;
    u32 length;
    u32 skip;
    u32 flags;
    u32 unused0010; /* part of a whole-struct copy; no code reads it */
} MdlEffectChunk;
extern RtAnimAnimation* func_004b6a40(RwStream* stream);
extern void* func_004b79d0(void* dictionaryDescriptor, RwStream* stream);
extern void* mdlEffectListCreate(void);
extern u32 mdlEffectListAddSharedNode(MdlEffectListNode** list, MdlEffectListNode* source, u16 matrixIndex);

/* Track entry `index` of a track table or blend track, formed as a pointer at each use (matching-levers E.5,
 * accessor form): retail scales the index before it loads `entries` in mdlStreamParseChunks's clone copies
 * (subscripts: 4 opcode-level edits). */
static inline MdlTrackEntry* mdlTrackAt(MdlTrackEntry* entries, u32 index)
{
    return &entries[index];
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* RMD chunks have a 12-byte header followed by the payload, without PAC rounding. Async substreams start after
 * the header just read and extend to the end of the RMD. Async mode queues 0x16 (texture dictionary) and keeps
 * the first 0x10 (clump) as clumpSource; sync mode reads both directly. Both modes read 0x23 directly and pass
 * 0x1b to func_004b6a40. A 0x2b before the clump is the UV dictionary; later ones can be per-entry tracks.
 * Unknown chunks are skipped, but 0x1e consumes only its header. A zero type or failed header read ends the
 * scan and returns 1; async texture, clump, track and clone work may still need polling. */
// FUN_00319970
u32 mdlStreamParseChunks(Model* mdl)
{
    MdlStream* stream;
    MdlAnimEntryTable* table;
    MdlAnimEntry* entries;
    MdlMatrixEntry* matrixEntries;
    MdlAnimResourceSet* resources;
    MdlBlendTrack* blendTrack;
    MdlTrackTable* tracks;
    MdlRuntimeBlock* block;
    MdlEffectListNode** list;
    MdlEffectListNode* node;
    MdlScaleChunk* scaleChunk;
    RwTexDictionary* dictionary;
    RwStream* source;
    void* data;
    u16 i;
    u16 j;
    u16 k;
    u16 capacity;
    u16 sourceIndex;
    u16 index;
    u16 from;
    u16 src;
    u16 dst;
    u32 position;
    u16 matrixCount;
    RwMemory section;
    MdlEffectChunk effect;
    RwChunkHeaderInfo chunk;

    stream = mdl->stream;
    capacity = MDL_STREAM_DEFAULT_CAPACITY;
    for (i = 0; i < 4; i++) {
        stream->capacities[i] = MDL_STREAM_DEFAULT_CAPACITY;
    }
    while (RwStreamReadChunkHeaderInfo(stream->rws, &chunk) != NULL) {
        if (chunk.type == 0) {
            break;
        }
        switch (chunk.type) {
        case MDL_RMD_CHUNK_TEXTURE_DICTIONARY:
            if (mdl->flags & MDL_FLAG_STREAMSYNC) {
                dictionary = RwTexDictionaryStreamRead(stream->rws);
                RwTexDictionaryForAllTextures(dictionary, K_Scene_AppendTextureToList, &stream->sceneList);
                RwTexDictionaryDestroy(dictionary);
            } else {
                position = stream->rws->source.memory.position;
                section.start = stream->rmd.memory + position;
                section.length = stream->rmd.size - position;
                stream->textureRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE_DICTIONARY, NULL, NULL, 0, RwStreamOpen(rwSTREAMMEMORY, 1, &section), NULL, 0, NULL, NULL, NULL, __FILE__, 0x13d9);
                RwStreamSkip(stream->rws, chunk.length);
            }
            break;
        case MDL_RMD_CHUNK_PI_TEXTURE_DICTIONARY:
            dictionary = RtPITexDictionaryStreamRead(stream->rws);
            RwTexDictionaryForAllTextures(dictionary, K_Scene_AppendTextureToList, &stream->sceneList);
            RwTexDictionaryDestroy(dictionary);
            break;
        case MDL_RMD_CHUNK_ANIMATION:
            if (mdl->animSlots[stream->layer].anim.table == NULL) {
                mdl->animSlots[stream->layer].anim.table = mdlCreateAnimEntryTable(capacity);
            }
            mdl->animSlots[stream->layer].anim.table->entries[stream->index].rtAnim = func_004b6a40(stream->rws);
            break;
        case MDL_RMD_CHUNK_UV_ANIM_DICTIONARY:
            if (mdl->flags & MDL_FLAG_STREAMSYNC) {
                if (mdl->trackAnim.blendTrack == NULL) {
                    mdl->trackAnim.blendTrack = mdlAllocBlendTrack(capacity);
                }
                data = func_004b79d0(DAT_0077e4e0, stream->rws);
                if (mdl->clump == NULL) {
                    mdl->trackAnim.blendTrack->dictionary = data;
                    func_004b7760(DAT_0077e4e0, data);
                } else {
                    mdl->trackAnim.blendTrack->entries[stream->index].track = data;
                }
            } else {
                if (stream->clumpSource == NULL && stream->clumpRequest == NULL) {
                    position = stream->rws->source.memory.position;
                    section.start = stream->rmd.memory + position;
                    section.length = stream->rmd.size - position;
                    stream->blendRequest = hsfdAsyncRequest(HSFD_ASYNC_ANIMATION, NULL, NULL, 0, RwStreamOpen(rwSTREAMMEMORY, 1, &section), NULL, 0, NULL, DAT_0077e4e0, NULL, __FILE__, 0x1421);
                } else {
                    if (stream->trackRequests == NULL) {
                        stream->trackRequests = RwMalloc(capacity * sizeof(void*), rwMEMHINTDUR_GLOBAL);
                        memset(stream->trackRequests, 0, capacity * sizeof(void*));
                    }
                    position = stream->rws->source.memory.position;
                    section.start = stream->rmd.memory + position;
                    section.length = stream->rmd.size - position;
                    stream->trackRequests[stream->index] = hsfdAsyncRequest(HSFD_ASYNC_ANIMATION, NULL, NULL, 0, RwStreamOpen(rwSTREAMMEMORY, 1, &section), NULL, 0, NULL, DAT_0077e4e0, NULL, __FILE__, 0x142e);
                }
                RwStreamSkip(stream->rws, chunk.length);
            }
            break;
        case MDL_RMD_CHUNK_CLUMP:
            if (mdl->flags & MDL_FLAG_STREAMSYNC) {
                if (mdl->clump == NULL) {
                    mdl->clump = RpClumpStreamRead(stream->rws);
                }
            } else {
                if (mdl->clump == NULL && stream->clumpSource == NULL && stream->clumpRequest == NULL) {
                    position = stream->rws->source.memory.position;
                    section.start = stream->rmd.memory + position;
                    section.length = stream->rmd.size - position;
                    stream->clumpSource = RwStreamOpen(rwSTREAMMEMORY, 1, &section);
                }
                RwStreamSkip(stream->rws, chunk.length);
            }
            break;
        case 0x1e:
            break;
        case MDL_RMD_CHUNK_EMPTY_CLIP:
            if (mdl->animSlots[stream->layer].anim.table == NULL) {
                mdl->animSlots[stream->layer].anim.table = mdlCreateAnimEntryTable(capacity);
            }
            mdl->animSlots[stream->layer].anim.table->entries[stream->index].rtAnim = &gMdlPlaceholderAnimClip;
            RwStreamSkip(stream->rws, chunk.length);
            break;
        case MDL_RMD_CHUNK_CLIP_ENTRY:
            if (mdl->animSlots[stream->layer].anim.table == NULL) {
                mdl->animSlots[stream->layer].anim.table = mdlCreateAnimEntryTable(capacity);
            }
            RwStreamRead(stream->rws, &mdl->animSlots[stream->layer].anim.table->entries[stream->index], chunk.length);
            break;
        case MDL_RMD_CHUNK_NEXT_ENTRY:
            stream->index++;
            RwStreamSkip(stream->rws, chunk.length);
            break;
        case MDL_RMD_CHUNK_NEXT_SLOT:
            stream->layer++;
            stream->index = 0;
            RwStreamSkip(stream->rws, chunk.length);
            break;
        case MDL_RMD_CHUNK_CLONE_CLIP:
            if (mdl->flags & MDL_FLAG_STREAMSYNC) {
                RwStreamRead(stream->rws, &sourceIndex, chunk.length);
                from = sourceIndex;
                index = stream->index;
                table = mdl->animSlots[stream->layer].anim.table;
                entries = table->entries;
                if (entries[from].rtAnim != NULL) {
                    entries[index].rtAnim = entries[from].rtAnim;
                }
                table->entries[index].flags |= MDL_ANIM_ENTRY_BORROWED;
                tracks = mdl->trackTable;
                if (tracks != NULL && tracks->count > sourceIndex) {
                    if (mdlTrackAt(tracks->entries, sourceIndex)->track != NULL) {
                        index = stream->index;
                        mdlTrackAt(tracks->entries, index)->track = mdlTrackAt(tracks->entries, sourceIndex)->track;
                        mdlTrackAt(tracks->entries, index)->flags |= MDL_TRACK_ENTRY_BORROWED;
                    }
                }
                blendTrack = mdl->trackAnim.blendTrack;
                if (blendTrack != NULL && blendTrack->count > sourceIndex) {
                    if (mdlTrackAt(blendTrack->entries, sourceIndex)->track != NULL) {
                        index = stream->index;
                        mdlTrackAt(blendTrack->entries, index)->track = mdlTrackAt(blendTrack->entries, sourceIndex)->track;
                        mdlTrackAt(blendTrack->entries, index)->flags |= MDL_TRACK_ENTRY_BORROWED;
                    }
                }
                resources = mdl->animSlots[stream->layer].anim.resources;
                if (resources != NULL) {
                    src = sourceIndex;
                    dst = stream->index;
                    if (resources->primary[src] != NULL) {
                        resources->primary[dst] = mdlEffectListCopy(resources->primary[src]);
                    }
                    if (resources->secondary[src] != NULL) {
                        resources->secondary[dst] = mdlCloneSharedWrapper(resources->secondary[src]);
                    }
                }
            } else {
                RwStreamRead(stream->rws, &sourceIndex, chunk.length);
                if (stream->cloneSlots[stream->layer] == NULL) {
                    stream->cloneSlots[stream->layer] = RwMalloc(capacity * sizeof(s16), rwMEMHINTDUR_GLOBAL);
                    for (j = 0; j < capacity; j++) {
                        stream->cloneSlots[stream->layer][j] = -1;
                    }
                }
                stream->cloneSlots[stream->layer][stream->index] = sourceIndex;
            }
            break;
        case MDL_RMD_CHUNK_MATANIM_CHANNEL0:
        case MDL_RMD_CHUNK_MATANIM_CHANNEL1:
        case MDL_RMD_CHUNK_MATANIM_CHANNEL3:
        case MDL_RMD_CHUNK_MATANIM_CHANNEL2:
            if (mdl->flags & MDL_FLAG_STREAMSYNC) {
                if (mdl->trackTable == NULL) {
                    mdl->trackTable = mdlAllocTrackTable(capacity);
                }
                if (mdl->trackTable->entries[stream->index].track == NULL) {
                    mdl->trackTable->entries[stream->index].track = mdlMatAnimListCreate();
                }
                mdlMatAnimReadChunk(stream->rws, mdl->trackTable->entries[stream->index].track, chunk.type, mdl->clump);
            } else {
                MdlStreamMaterial* material;

                material = RwMalloc(sizeof(MdlStreamMaterial), rwMEMHINTDUR_GLOBAL);
                position = stream->rws->source.memory.position;
                section.start = stream->rmd.memory + position;
                section.length = stream->rmd.size - position;
                material->kind = chunk.type;
                material->slot = stream->index;
                material->stream = RwStreamOpen(rwSTREAMMEMORY, 1, &section);
                RwStreamSkip(stream->rws, chunk.length);
                material->next = stream->materials;
                stream->materials = material;
            }
            break;
        case MDL_RMD_CHUNK_SCALE:
            scaleChunk = RwMalloc(sizeof(MdlScaleChunk), rwMEMHINTDUR_GLOBAL);
            RwStreamRead(stream->rws, scaleChunk, chunk.length);
            mdlApplyScaleChunk(mdl, scaleChunk);
            RwFree(scaleChunk);
            break;
        case MDL_RMD_CHUNK_MATRIX_TABLE:
            source = stream->rws;
            RwStreamRead(source, &matrixCount, 2);
            matrixEntries = RwMalloc(matrixCount * sizeof(MdlMatrixEntry) + sizeof(MdlRuntimeBlock), rwMEMHINTDUR_GLOBAL);
            block = (MdlRuntimeBlock*)(matrixEntries + matrixCount);
            block->count = matrixCount;
            block->references = 1;
            block->memory = matrixEntries;
            for (k = 0; k < matrixCount; k++) {
                RwStreamRead(source, &block->memory[k].id, 4);
                RwStreamRead(source, &block->memory[k].frameId, 4);
                RwStreamRead(source, &block->memory[k].matrix, 0x40);
            }
            mdl->runtimeData.refCountedData = block;
            break;
        case MDL_RMD_CHUNK_CAPACITY:
            RwStreamRead(stream->rws, &capacity, chunk.length);
            stream->capacities[stream->layer] = capacity;
            break;
        case MDL_RMD_CHUNK_EFFECT_DATA: {
            void* payload;

            RwStreamRead(stream->rws, &effect, 0x14);
            RwStreamSkip(stream->rws, effect.skip);
            payload = stream->rmd.memory + stream->rws->source.memory.position;
            if (mdl->clump == NULL && stream->clumpSource == NULL) {
                if (mdl->runtimeData.motionData == NULL) {
                    mdl->runtimeData.motionData = mdlEffectListCreate();
                }
                list = mdl->runtimeData.motionData;
            } else {
                if (mdl->animSlots[stream->layer].anim.resources == NULL) {
                    mdl->animSlots[stream->layer].anim.resources = mdlAllocAnimResources(capacity);
                }
                if (mdl->animSlots[stream->layer].anim.resources->primary[stream->index] == NULL) {
                    mdl->animSlots[stream->layer].anim.resources->primary[stream->index] = mdlEffectListCreate();
                }
                list = mdl->animSlots[stream->layer].anim.resources->primary[stream->index];
            }
            node = mdlEffectListAddData(list, payload, effect.length, effect.first, effect.flags);
            for (k = effect.first + 1; k < effect.last + 1; k++) {
                mdlEffectListAddSharedNode(list, node, k);
            }
            RwStreamSkip(stream->rws, effect.length);
            break;
        }
        case MDL_RMD_CHUNK_ATTACHMENT_DATA:
            data = stream->rmd.memory + stream->rws->source.memory.position;
            if (mdl->animSlots[stream->layer].anim.resources == NULL) {
                mdl->animSlots[stream->layer].anim.resources = mdlAllocAnimResources(capacity);
            }
            mdl->animSlots[stream->layer].anim.resources->secondary[stream->index] = (void*)mdlCreateSharedWrapper(data, chunk.length);
            RwStreamSkip(stream->rws, chunk.length);
            break;
        default:
            RwStreamSkip(stream->rws, chunk.length);
            break;
        }
    }
    return 1;
}
#pragma pop
#undef uStack_6
#undef uStack_4
#undef uStack_2
#undef iStack_50
#undef uStack_4c




/* Stream poll: collects the async loads started by the model reader (texture dictionary, blend animation
 * dictionary, per-slot track animations, clump, material animation chunks) and, once every one has arrived,
 * copies the cloned animation entries of each slot. Returns 1 when all are ready.
 * measured: opt_loop_invariants on hoists the per-slot animation table address and clone-slot cursor out of
 * the copy loops (without it: 155 edit instructions, matching mdlStreamParseChunks). The declaration order fixes the
 * saved registers: the track request counter, the material cursor and the outer slot index share one register. */
#pragma push
#pragma opt_loop_invariants on
/* Poll the asynchronous requests of the model stream (texture dictionary, UV animation dictionary, per-clip tracks,
 * clump) and install the finished ones; queued material colour chunks are read once the clump exists and the deferred
 * clip clones are resolved when everything is ready. Returns 1 when nothing is pending. */
// FUN_0031AAD0
u32 mdlStreamPollRequests(Model* mdl)
{
    s16 map;
    u32 i;
    s32 allReady;
    MdlAnimResourceSet* resources;
    void* blendDictionary;
    u32 j;
    MdlBlendTrack* blendTrack;
    void* source;
    RwStream* handle;
    s32 textureReady;
    void* data;
    u32 ready;
    MdlStreamMaterial* material;
    RwTexDictionary* dictionary;
    MdlAnimEntryTable* table;
    s32 blendReady;
    MdlTrackTable* tracks;
    MdlStream* stream;

    stream = mdl->stream;
    allReady = 1;
    textureReady = 1;
    blendReady = 1;
    if (stream->textureRequest != NULL) {
        dictionary = hsfdAsyncTakeResult(stream->textureRequest, &ready, &handle);
        if (ready == 1) {
            RwTexDictionaryForAllTextures(dictionary, K_Scene_AppendTextureToList, &stream->sceneList);
            RwTexDictionaryDestroy(dictionary);
            RwStreamClose(handle, NULL);
            stream->textureRequest = NULL;
        } else {
            textureReady = 0;
            allReady = 0;
        }
    }
    if (stream->blendRequest != NULL) {
        blendDictionary = hsfdAsyncTakeResult(stream->blendRequest, &ready, &handle);
        if (ready == 1) {
            if (mdl->trackAnim.blendTrack == NULL) {
                mdl->trackAnim.blendTrack = mdlAllocBlendTrack(stream->capacities[0]);
            }
            mdl->trackAnim.blendTrack->dictionary = blendDictionary;
            func_004b7760(DAT_0077e4e0, blendDictionary);
            RwStreamClose(handle, NULL);
            stream->blendRequest = NULL;
        } else {
            allReady = 0;
            blendReady = 0;
        }
    }
    if (stream->trackRequests != NULL) {
        for (i = 0; i < stream->capacities[0]; i++) {
            if (stream->trackRequests[i] != NULL) {
                data = hsfdAsyncTakeResult(stream->trackRequests[i], &ready, &handle);
                if (ready == 1) {
                    if (mdl->trackAnim.blendTrack == NULL) {
                        mdl->trackAnim.blendTrack = mdlAllocBlendTrack(stream->capacities[0]);
                    }
                    mdl->trackAnim.blendTrack->entries[(u16)i].track = data;
                    RwStreamClose(handle, NULL);
                    stream->trackRequests[i] = NULL;
                } else {
                    allReady = 0;
                }
            }
        }
    }
    source = stream->clumpSource;
    if (source != NULL || stream->clumpRequest != NULL) {
        if (textureReady == 1 && blendReady == 1) {
            if (source != NULL) {
                stream->clumpRequest = hsfdAsyncRequest(HSFD_ASYNC_CLUMP, NULL, NULL, 0, source, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1589);
                stream->clumpSource = NULL;
                allReady = 0;
            } else {
                data = hsfdAsyncTakeResult(stream->clumpRequest, &ready, &handle);
                if (ready == 1) {
                    mdl->clump = data;
                    RwStreamClose(handle, NULL);
                    stream->clumpRequest = NULL;
                } else {
                    allReady = 0;
                }
            }
        } else {
            allReady = 0;
        }
    }
    material = stream->materials;
    if (material != NULL) {
        if (mdl->clump != NULL) {
            while (material != NULL) {
                if (mdl->trackTable == NULL) {
                    mdl->trackTable = mdlAllocTrackTable(stream->capacities[0]);
                }
                if (mdl->trackTable->entries[material->slot].track == NULL) {
                    mdl->trackTable->entries[material->slot].track = mdlMatAnimListCreate();
                }
                mdlMatAnimReadChunk(material->stream, mdl->trackTable->entries[material->slot].track, material->kind, mdl->clump);
                RwStreamClose(material->stream, NULL);
                data = material->next;
                RwFree(material);
                material = data;
            }
            stream->materials = NULL;
        } else {
            allReady = 0;
        }
    }
    if (allReady == 1) {
        for (i = 0; i < MDL_ANIM_SLOT_COUNT; i++) {
            if (stream->cloneSlots[i] != NULL) {
                for (j = 0; j < stream->capacities[i]; j++) {
                    if (stream->cloneSlots[i][j] != -1) {
                        map = stream->cloneSlots[i][j];
                        table = mdl->animSlots[i].anim.table;
                        if (table->entries[(u16)map].rtAnim != NULL) {
                            table->entries[(u16)j].rtAnim = table->entries[(u16)map].rtAnim;
                        }
                        table->entries[(u16)j].flags |= MDL_ANIM_ENTRY_BORROWED;
                        if (i == 0) {
                            if (mdl->trackTable != NULL && map < mdl->trackTable->count &&
                                mdl->trackTable->entries[map].track != NULL) {
                                tracks = mdl->trackTable;
                                tracks->entries[(u16)j].track = tracks->entries[(u16)map].track;
                                tracks->entries[(u16)j].flags |= MDL_TRACK_ENTRY_BORROWED;
                            }
                            if (mdl->trackAnim.blendTrack != NULL && map < mdl->trackAnim.blendTrack->count &&
                                mdl->trackAnim.blendTrack->entries[map].track != NULL) {
                                blendTrack = mdl->trackAnim.blendTrack;
                                blendTrack->entries[(u16)j].track = blendTrack->entries[(u16)map].track;
                                blendTrack->entries[(u16)j].flags |= MDL_TRACK_ENTRY_BORROWED;
                            }
                            resources = mdl->animSlots[i].anim.resources;
                            if (resources != NULL) {
                                if (resources->primary[(u16)map] != NULL) {
                                    resources->primary[(u16)j] = mdlEffectListCopy(resources->primary[(u16)map]);
                                }
                                if (resources->secondary[(u16)map] != NULL) {
                                    resources->secondary[(u16)j] = mdlCloneSharedWrapper(resources->secondary[(u16)map]);
                                }
                            }
                        }
                    }
                }
                RwFree(stream->cloneSlots[i]);
            }
        }
    }
    return allReady;
}
#pragma pop




/* Stream states: 0 waits for the file and opens a memory stream (3, 1); 1 polls before a parse retry; 2 parses
 * (currently always returns 1); 3 waits for async results; 4 releases the scene list, stream and request; 5 is
 * done. Cue polling and STREAMDONE follow in mdlStreamRead. */
/* The decode retry is an irreducible loop (a reviewed direct jump, config/goto_allowlist.txt). Retail's `b` at 0x0031B3C0
 * goes back to 0x0031B378, the wait inside the state-1 block, and the loop it closes (0x0031B378..0x0031B3C0) has two
 * entries: the fall-through from the `state == 1` test (0x0031B368, case 1's table target) and case 2's table target
 * 0x0031B394 (jump table 0x007B9150), which lies inside it. No loop statement of C can own a loop with two entries
 * (it would need a case label inside the loop body), and b210 does not thread a jump (tools/jump_thread_lab.py), least of
 * all through the dispatch's jump table, so the backward jump is a jump of the source. `state = 1; continue;` re-enters
 * the dispatch instead (b to 0x0031B254, nd 1). Project ruling: this applies only where the flow graph is provably
 * irreducible. */
// FUN_0031B220
u32 mdlStreamAdvance(Model* mdl)
{
    MdlStream* stream;
    void* fileData;
    u32 fileSize;
    u32 result;

    stream = mdl->stream;
    if (stream == NULL) {
        return 1;
    }
    result = 0;
    for (;;) {
        switch (stream->state) {
        case MDL_STREAM_WAIT_OPEN:
            if (stream->cdvd != NULL) {
                if ((mdl->flags & MDL_FLAG_STREAMSYNC) != 0) {
                    H_Cdvd_ReadSync(stream->cdvd);
                }
                if (H_Cdvd_IsFileLoaded(stream->cdvd) == 0) {
                    break;
                }
                if (stream->isInPacFile == 0) {
                    stream->rmd.memory = stream->cdvd->fileMemory;
                    stream->rmd.size = stream->cdvd->fileSize;
                } else {
                    stream->rmd.memory = H_Cdvd_ArchiveGetFile(stream->cdvd, MDL_PACK_RMD, &fileSize);
                    stream->rmd.size = fileSize;
                    fileData = H_Cdvd_ArchiveGetFile(stream->cdvd, MDL_PACK_CUE, &fileSize);
                    mdlCueOwnerSetData(&mdl->runtimeData.cueState.owner, mdl->type, mdl->id, fileData, fileSize);
                }
                stream->state = 2;
            }
            if (stream->rws == NULL) {
                stream->rws = (RwStream*)RwStreamOpen(rwSTREAMMEMORY, 1, &stream->rmd);
                stream->state = 2;
            }
            /* fall through */
        case MDL_STREAM_RETRY_POLL:
            if (stream->state == MDL_STREAM_RETRY_POLL) {
            retry:
                if (mdlStreamPollRequests(mdl) == 0) {
                    break;
                }
                stream->state = 2;
            }
            /* fall through */
        case MDL_STREAM_PARSE_CHUNKS:
            if (mdlStreamParseChunks(mdl) != 0) {
                stream->state = 3;
            } else {
                stream->state = MDL_STREAM_RETRY_POLL;
                goto retry; /* direct jump: retail 0x0031B3C0 -> 0x0031B378, the back edge of an irreducible loop (entries 0x0031B368 and case 2's table target 0x0031B394); b210 does not thread (tools/jump_thread_lab.py); structured forms measured: `continue` re-enters the dispatch, nd 1 */
            }
            if ((mdl->flags & MDL_FLAG_STREAMSYNC) != 0) {
                stream->state = 4;
                goto teardown; /* shared exit: guards for state 3 and 4 share one teardown; break/flag forms duplicate the wait (nd 413) */
            }
            /* fall through */
        case MDL_STREAM_WAIT_REQUESTS:
            if (mdlStreamPollRequests(mdl) == 0) {
                break;
            }
            stream->state = 4;
            /* fall through */
        case MDL_STREAM_TEARDOWN:
        teardown:
            if (stream->sceneList != 0) {
                K_Scene_DestroyTextureList(stream->sceneList);
            }
            RwStreamClose(stream->rws, &stream->rmd);
            if (stream->cdvd != NULL) {
                H_Cdvd_Destroy(stream->cdvd);
            }
            stream->state = 5;
            /* fall through */
        case MDL_STREAM_DONE:
            result = 1;
            break;
        default:
            break;
        }
        break;
    }
    return result;
}




// FUN_0031B470


void mdlClearListTails(void)



{

  memset(sMdlListTails, 0, sizeof(sMdlListTails));

  return;

}

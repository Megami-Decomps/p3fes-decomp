#ifndef MDLFILE_H
#define MDLFILE_H

#include "Utils.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffectList.h"
#include "Graphics/Model/mdlFileTypes.h"

u8 mdlFileIsTypePac(u16 type, u16 id);
u32 mdlFileResolvePackPath(u16 type, u16 id, char* dst);
/* Old-style on purpose: retail emits the arguments of mdlFileAttachPcNpcWeapons in source order before the jal at 0031bfc4
 * (daddu a0, then the stack load of a1), which b210 does only for a callee with no prototype in scope; with one it loads
 * the stack argument first. The definition in mdlFile.c is old-style too (a prototype-style definition puts a prototype in scope for
 * mdlFileTryAttachPcNpcWeapons below it). The arguments are (Model* mdl, u32 category). */
void mdlFileAttachPcNpcWeapons();
u32 mdlFileAttachBtlCharWeapons(Model* mdl);
u32 mdlFileRequestModelCue(Model* model);
void mdlEffectListDestroy(u32* list);
void mdlEffectListCallFlagged(u32* list, s16 unusedIndex);
void mdlReleaseSharedWrapper(MdlRefWrapper* wrapper);
void mdlCueOwnerSetData(MdlCueOwner* owner, u16 type, u16 id, void* data, u32 size);
void mdlCueOwnerScheduleAnimCue(MdlCueOwner* owner, s16 animId, u16 delay);
void mdlEffectListReleaseHandles(u32 *list);
void mdlRefreshSecondaryEffect(u8 *attachment, void *model);
void mdlCreateAttachmentAfPack(MdlFileAttachment *wrapper, u32 owner);
MdlEffectListNode* mdlEffectListAddData(MdlEffectListNode** list, const void* source, s32 size, u16 matrixIndex, u32 flags);
void mdlClearWrapperHandle(MdlFileAttachment *wrapper);

void mdlEffectListUpdatePoses(MdlEffectListNode** list, Model* model);
u32 mdlCreateSharedWrapper(const void *source, s32 size);
void mdlAttachmentSetColor(u8 *attachment, void *color);
u32 mdlFileIsAltVariantUnlocked(u16 type, u16 id);
u32 mdlCueOwnerPoll(MdlCueOwner *owner);
void mdlCueOwnerInit(MdlCueOwner *owner);
void mdlCueRelease(MdlCue **slot);
u32 mdlMatAnimReadChunk(RwStream *stream, MdlMatAnimNode **list, u32 chunkTag, RpClump* clump);
void mdlMatAnimSampleAndApply(MdlMatAnimNode **list, f32 sampleTime);
void mdlMatAnimBlendTowardBaseColor(MdlMatAnimNode **list, f32 time, f32 baseWeight);

void mdlEffectListFlushInLayer(u8 **list, s32 mode);
void mdlEffectListSetColor(u8 **list, const RwRGBA *color);

#endif
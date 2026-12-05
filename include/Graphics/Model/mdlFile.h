#ifndef MDLFILE_H
#define MDLFILE_H

#include "Utils.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffectList.h"
#include "Graphics/Model/mdlFileTypes.h"

u8 mdlFileIsTypePac(u16 type, u16 id);
u32 mdlFileResolvePackPath(u16 type, u16 id, char* dst);
/* Old-style on purpose: retail emits the arguments of func_0031b820 in source order before the jal at 0031bfc4
 * (daddu a0, then the stack load of a1), which b210 does only for a callee with no prototype in scope; with one it loads
 * the stack argument first. The definition in mdlFile.c is old-style too (a prototype-style definition puts a prototype in scope for
 * func_0031be80 below it). The arguments are (Model* mdl, u32 category). */
void func_0031b820();
u32 func_0031c1d0(Model* mdl);
u32 func_0031c7e0(Model* model);
void mdlEffectListDestroy(u32* list);
void mdlEffectListCallFlagged(u32* list, s16 unusedIndex);
void mdlReleaseSharedWrapper(MdlRefWrapper* wrapper);
void func_0031e8d0(MdlCueOwner* owner, u16 type, u16 id, void* data, u32 size);
void func_0031ef80(MdlCueOwner* owner, s16 slot, u16 delay);
void mdlEffectListReleaseHandles(u32 *list);
void mdlRefreshSecondaryEffect(u8 *attachment, void *model);
void mdlSetWrapperValue(int wrapper, u32 value);
MdlEffectListNode* FUN_0031d7e0(MdlEffectListNode** list, const void* source, s32 size, u16 matrixIndex, u32 flags);
void mdlClearWrapperHandle(MdlFileAttachment *wrapper);

void func_0031d9c0(MdlEffectListNode** list, Model* model);
u32 mdlCreateSharedWrapper(const void *source, s32 size);
void func_0031e240(u8 *attachment, void *model);
u32 FUN_0031e420(u16 type, u16 id);
u32 func_0031ebe0(MdlCueOwner *owner);
void mdlCueOwnerInit(MdlCueOwner *owner);
void mdlCueRelease(MdlCue **slot);
u32 func_00320880(RwStream *stream, MdlMatAnimNode **list, u32 chunkTag, void *clump);

void func_0031dc80(u8 **list, s32 mode);
void mdlEffectListSetColor(u8 **list, const RwRGBA *color);

#endif
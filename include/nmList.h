#ifndef NMLIST_H
#define NMLIST_H

#include "nmSequence.h"

// nm list library (comuData.c 0x3c4430-0x3c5220): nodes allocated with the game allocator, linked into an NmList
// owned by an NmContext. The context argument of the list operations is only checked, never read.
u32 FUN_003c4400(void* context, void* node);
u32 FUN_003c4410(void* context, void* node);
u32 FUN_003c4420(void* context, void* node);
NmNode* nmListAllocNode(u32 workSize);
NmContext* nmListAllocContext(u32 workSize, NmNodeCallback onCreate, NmNodeCallback onDestroy, NmNodeCallback onCheck);
void nmListDestroyContext(NmContext* ctx);
NmNode* FUN_003c4650(NmContext* ctx, u32 id, u32 workSize);
void nmListInsertAfter(NmList* list, NmNode* after, NmNode* node);
NmNode* nmListUnlinkNode(NmList* list, NmNode* node);
NmNode* nmListAppendNewNode(NmContext* ctx, u32 id, u32 workSize);
NmNode* nmListRemoveAndFreeNode(NmContext* ctx, NmList* list, NmNode* node);
void nmListClear(NmContext* ctx, NmList* list);
NmNode* nmListFindNodeById(NmContext* ctx, NmList* list, u32 id);
NmNode* FUN_003c4bf0(NmContext* ctx, NmList* list, s32 key);
NmNode* FUN_003c4c80(NmContext* ctx, NmList* list);
NmNode* FUN_003c4d20(NmContext* ctx, NmList* list);
void FUN_003c4dc0(NmContext* ctx, NmList* list);
u32 FUN_003c4de0(NmContext* ctx, NmList* list, NmNode* cursor);
NmNode* FUN_003c4df0(NmContext* ctx, NmList* list, s32 index);
NmNode* FUN_003c4e50(NmContext* ctx, NmList* list);
NmNode* FUN_003c4e60(NmContext* ctx, NmList* list);
u32 nmListRemoveCheckedNodes(NmContext* ctx);
void FUN_003c4f30(NmNode* node);
s32 FUN_003c4f80(const char* name);
s32 FUN_003c50b0(NmContext* ctx, NmNode** nodes, s32 count);
NmContext* FUN_003c5180(NmHandlerCallback handler, s32 extraSize);
u32 FUN_003c5210(void* context);
void FUN_003c5220(NmContext* ctx);

// nmSequence.c: default callbacks of a sequence context
u32 FUN_003c57e0(void* context, void* nodeArg);
u32 FUN_003c5810(void* context, void* nodeArg);
void* FUN_003c5840(NmContext* ctx, NmNode* node);

// nmSequence.c (0x3c5240-0x3c5d40): sequence nodes and the list screen helpers
NmNode* FUN_003c5240(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 argA, u16 argB);
void FUN_003c53e0(NmList* list, u32 id, NmNode* node);
void* FUN_003c5460(NmContext* ctx);
void* FUN_003c5470(NmNode* node);
void** FUN_003c5480(NmNode* node);
u32 FUN_003c5490(NmContext* ctx);
u32 FUN_003c5760(NmContext* ctx);
u32 FUN_003c57e0(void* context, void* nodeArg);
u32 FUN_003c5810(void* context, void* nodeArg);
void* FUN_003c5840(NmContext* ctx, NmNode* node);
u32 FUN_003c5870(NmContext* ctx, NmNode* node);
void FUN_003c58a0(void* context);
void FUN_003c58b0(void* context);
void FUN_003c58c0(s32 x, s32 y, u32 alpha, void* context, void* node);
void FUN_003c58d0(s32 drawX, s32 drawY, u32 alpha, void* context);
void FUN_003c58e0(void);
NmContext* FUN_003c58f0(u32 flags, u32 extraSize, s32 itemCount, s32 itemSpacing);
void FUN_003c5a20(NmContext* ctx);
NmNode* FUN_003c5a40(NmContext* ctx, u32 id, u32 workSize, const char* text);
NmNode* FUN_003c5af0(NmContext* ctx);
NmNode* FUN_003c5bb0(NmContext* ctx);
NmNode* FUN_003c5c50(NmContext* ctx);
void FUN_003c5d40(NmContext* ctx, NmNode* node, s32 offset);

#endif

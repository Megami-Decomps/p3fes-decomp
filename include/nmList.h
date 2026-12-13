#ifndef NMLIST_H
#define NMLIST_H

#include "nmSequence.h"

// nm list library (nmlist.c 0x3c4400-0x3c5220): nodes allocated with the game allocator, linked into an NmList
// owned by an NmContext. The context argument of the list operations is only checked, never read.
u32 nmListNoopCreateCallback(void* context, void* node);
u32 nmListNoopDestroyCallback(void* context, void* node);
u32 nmListNoopCheckCallback(void* context, void* node);
NmNode* nmListAllocNode(u32 workSize);
NmContext* nmListAllocContext(u32 workSize, NmNodeCallback onCreate, NmNodeCallback onDestroy, NmNodeCallback onCheck);
void nmListDestroyContext(NmContext* ctx);
NmNode* nmListAllocNodeWithId(NmContext* ctx, u32 id, u32 workSize);
void nmListInsertAfter(NmList* list, NmNode* after, NmNode* node);
NmNode* nmListUnlinkNode(NmList* list, NmNode* node);
NmNode* nmListAppendNewNode(NmContext* ctx, u32 id, u32 workSize);
NmNode* nmListRemoveAndFreeNode(NmContext* ctx, NmList* list, NmNode* node);
void nmListClear(NmContext* ctx, NmList* list);
NmNode* nmListFindNodeById(NmContext* ctx, NmList* list, u32 id);
NmNode* nmListFindNodeByKey(NmContext* ctx, NmList* list, s32 key);
NmNode* nmListStepCursorForward(NmContext* ctx, NmList* list);
NmNode* nmListStepCursorBackward(NmContext* ctx, NmList* list);
void nmListResetCursorWalk(NmContext* ctx, NmList* list);
u32 nmListSetCursor(NmContext* ctx, NmList* list, NmNode* cursor);
NmNode* nmListSelectNodeByIndex(NmContext* ctx, NmList* list, s32 index);
NmNode* nmListCursorToHead(NmContext* ctx, NmList* list);
NmNode* nmListCursorToTail(NmContext* ctx, NmList* list);
u32 nmListRemoveCheckedNodes(NmContext* ctx);
void nmListFreeNode(NmNode* node);
s32 nmCalcKeyHash(const char* name);
s32 nmListRebuildFromArray(NmContext* ctx, NmNode** nodes, s32 count);
NmContext* nmSeqAllocContext(NmHandlerCallback handler, s32 extraSize);
u32 nmSeqDefaultHandler(void* context);
void nmSeqDestroyContext(NmContext* ctx);

// nmSequence.c: default callbacks of a sequence context
u32 nmSeqNodeOnCreate(void* context, void* nodeArg);
u32 nmSeqNodeOnDestroy(void* context, void* nodeArg);
void* nmSeqNodeRunUpdate(NmContext* ctx, NmNode* node);

// nmSequence.c (0x3c5240-0x3c5d40): sequence nodes and the list screen helpers
NmNode* nmSeqCreateNode(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 delayFrames, u16 lingerFrames);
void nmSeqInsertNodeSorted(NmList* list, u32 id, NmNode* node);
void* nmSeqGetExtra(NmContext* ctx);
void* nmSeqNodeGetWork(NmNode* node);
void** nmSeqNodeGetWorkSlot(NmNode* node);
u32 nmSeqUpdate(NmContext* ctx);
u32 nmSeqDraw(NmContext* ctx);
u32 nmSeqNodeOnCreate(void* context, void* nodeArg);
u32 nmSeqNodeOnDestroy(void* context, void* nodeArg);
void* nmSeqNodeRunUpdate(NmContext* ctx, NmNode* node);
u32 nmSeqNodeRunDraw(NmContext* ctx, NmNode* node);
void nmCmdListDefaultUpdateCallback(void* context);
void nmCmdListDefaultInputCallback(void* context);
void nmCmdListDefaultItemCallback(s32 x, s32 y, u32 alpha, void* context, void* node);
void nmCmdListDefaultDrawCallback(s32 drawX, s32 drawY, u32 alpha, void* context);
void nmCmdListDefaultItemExitCallback(void);
NmContext* nmCmdListCreate(u32 flags, u32 extraSize, s32 visibleRows, s32 itemSpacing);
void nmCmdListDestroy(NmContext* ctx);
NmNode* nmCmdListAddItem(NmContext* ctx, u32 id, u32 workSize, const char* label);
NmNode* nmCmdListCursorUp(NmContext* ctx);
NmNode* nmCmdListCursorDown(NmContext* ctx);
NmNode* nmCmdListPageDown(NmContext* ctx);
void nmCmdListSelectNodeAtRow(NmContext* ctx, NmNode* node, s32 offset);

typedef enum NmListFlags
{
    NM_LIST_WALKING = 0x2
} NmListFlags;

#endif

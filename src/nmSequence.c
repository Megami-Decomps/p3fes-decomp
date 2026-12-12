#include "temporary.h"
#include "nmSequence.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "nmCmdList.h"
#include "nmCmdListIds.h"

/* Creates a sequence node from a descriptor: copies the key, params and hash into the node object, sets the delay
 * / linger counts, links it into the delayed list and runs the context's create callback. */
// FUN_003C5240
NmNode* nmSeqCreateNode(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 delayFrames, u16 lingerFrames)
{
    NmSeqWork* work;
    NmNode* node;
    NmObject* obj;

    K_ASSERT(ctx != NULL, 0x86);
    K_ASSERT(desc != NULL, 0x87);
    K_ASSERT(desc->key != NULL, 0x88);
    work = ctx->work;
    K_ASSERT(id != 0, 0x8c);
    node = nmListAllocNodeWithId(ctx, id, desc->workSize + 0x30);
    obj = node->obj;
    obj->hash = nmCalcKeyHash((const char*)desc->key);
    memcpy(obj->key, desc->key, 0x10);
    obj->flags |= NM_OBJECT_DELAYED;
    obj->params[0] = desc->params[0];
    obj->params[1] = desc->params[1];
    obj->params[2] = desc->params[2];
    obj->params[3] = desc->params[3];
    obj->delayFrames = delayFrames;
    obj->lingerFrames = lingerFrames;
    if (desc->workSize != 0) {
        obj->work = obj + 1;
    }
    nmSeqInsertNodeSorted(&work->delayed, node->id, node);
    ctx->onCreate(ctx, node);
    return node;
}
static inline void nmListInsertSorted(NmList* list, u32 id, NmNode* node)
{
    NmNode* cur;

    cur = list->head;
    while (cur != NULL) {
        if (id < cur->id) {
            cur = cur->prev;
            break;
        }
        cur = cur->next;
        if (cur == NULL) {
            nmListInsertAfter(list, list->tail, node);
            return;
        }
    }
    nmListInsertAfter(list, cur, node);
}

// FUN_003C53E0
void nmSeqInsertNodeSorted(NmList* list, u32 id, NmNode* node)
{
    nmListInsertSorted(list, id, node);
}

// FUN_003C5460
void* nmSeqGetExtra(NmContext* ctx)
{
    {
        NmSeqWork* work = ctx->work;
        return work->extra;
    }
}
// FUN_003C5470
void* nmSeqNodeGetWork(NmNode* node)
{
    return nmNodeObject(node)->work;
}
// FUN_003C5480
void** nmSeqNodeGetWorkSlot(NmNode* node)
{
    return &nmNodeObject(node)->work;
}
/* Ticks the sequence manager: counts down the finished and the delayed nodes, runs the manager's handler, then steps every
 * running node until its step function returns NULL.
 * Both countdowns are `timer == 0 || timer-- == 0`: retail jumps from the zero test straight into the expiry block
 * (0x003C54E0 -> 0x003C54F8, 0x003C5538 -> 0x003C5550) and still writes the second test of the same register after the
 * decrement (0x003C54F0, 0x003C5548): the post-decrement's test sees the old, non-zero value, so it never fires. An `if (timer != 0) timer--; if (timer == 0)` pair branches to the retest instead
 * (4 edits; if/else 15, flag 14, switch 21). The id is read into a signed local before the insert call: retail loads it
 * ahead of `&ctx->list` (0x003C5564), the order of an argument that needs a conversion. */
// FUN_003C5490
u32 nmSeqUpdate(NmContext* ctx)
{
    NmSeqWork* work;
    NmSeqWork* delayedWork;
    NmNode* node;
    NmNode* delayedNode;
    NmNode* listNode;
    NmNode* listNext;
    NmNode* next;
    NmObject* obj;
    void* step;
    s32 id;

    if (ctx == NULL) {
        return -1;
    }
    work = ctx->work;
    node = work->finished.head;
    while (node != NULL) {
        obj = node->obj;
        if (obj->lingerFrames == 0 || obj->lingerFrames-- == 0) {
            NmNode* following = nmListRemoveAndFreeNode(ctx, &work->finished, node);

            node = following;
            if (following == NULL) {
                continue;
            }
        }
        node = node->next;
    }
    delayedWork = ctx->work;
    delayedNode = delayedWork->delayed.head;
    while (delayedNode != NULL) {
        obj = delayedNode->obj;
        if (obj->delayFrames == 0 || obj->delayFrames-- == 0) {
            next = nmListUnlinkNode(&delayedWork->delayed, delayedNode);
            id = delayedNode->id;
            nmSeqInsertNodeSorted(&ctx->list, id, delayedNode);
            obj->flags &= ~4;
            delayedNode = next;
            if (delayedNode == NULL) {
                continue;
            }
        }
        delayedNode = delayedNode->next;
    }
    if ((work->flags & 1) != 0) {
        work->flags &= ~1;
        nmListClear(ctx, &work->delayed);
        nmListClear(ctx, &work->finished);
        nmListClear(ctx, &ctx->list);
        return 1;
    }
    if (work->handler(ctx) != 0) {
        work->flags |= 1;
    }
    listNode = ctx->list.head;
    while (listNode != NULL) {
        ctx->list.cursor = listNode;
        obj = listNode->obj;
        step = nmSeqNodeRunUpdate(ctx, listNode);
        if (step != NULL || (obj->flags & NM_OBJECT_FORCE_FINISH) != 0) {
            do {
                if (step == NULL) {
                    break;
                }
                step = ((NmStepFunc)step)(ctx, listNode);
            } while (step != NULL);
            obj->flags &= ~4;
            obj->flags |= NM_OBJECT_FINISHED;
            listNext = listNode->next;
            nmListUnlinkNode(&ctx->list, listNode);
            nmListInsertSorted(&work->finished, listNode->id, listNode);
            listNode = listNext;
        } else {
            listNode = listNode->next;
        }
    }
    return 0;
}

// FUN_003C5760
u32 nmSeqDraw(NmContext* ctx)
{
    NmNode* node;

    K_ASSERT(ctx != NULL, 0x1ce);
    for (node = ctx->list.head; node != NULL; node = node->next) {
        nmSeqNodeRunDraw(ctx, node);
    }
    return 0;
}
/* Retail keeps a0=context and a1=node for all four indirect calls. Create, destroy and draw return zero.
 * Update forwards v0: in nmSeqUpdate a non-null result is a step address, not a Boolean. Steps receive the
 * same pair until null. */
// FUN_003C57E0
u32 nmSeqNodeOnCreate(void* context, void* nodeArg)
{
    NmNode* node = nodeArg;
    ((NmCallback)nmNodeObject(node)->params[0])();
    return 0;
}
// FUN_003C5810
u32 nmSeqNodeOnDestroy(void* context, void* nodeArg)
{
    NmNode* node = nodeArg;
    ((NmCallback)nmNodeObject(node)->params[1])();
    return 0;
}
// FUN_003C5840
void* nmSeqNodeRunUpdate(NmContext* ctx, NmNode* node)
{
    return ((NmStepFunc)nmNodeObject(node)->params[2])();
}
// FUN_003C5870
u32 nmSeqNodeRunDraw(NmContext* ctx, NmNode* node)
{
    ((NmCallback)nmNodeObject(node)->params[3])();
    return 0;
}
// FUN_003C58A0
void nmCmdListDefaultUpdateCallback(void* context)
{
  return;
}
// FUN_003C58B0
void nmCmdListDefaultInputCallback(void* context)
{
  return;
}
// FUN_003C58C0
void nmCmdListDefaultItemCallback(s32 x, s32 y, u32 alpha, void* context, void* node)
{
  return;
}
// FUN_003C58D0
void nmCmdListDefaultDrawCallback(s32 drawX, s32 drawY, u32 alpha, void* context)
{
  return;
}
// FUN_003C58E0
void nmCmdListDefaultExitCallback(void)
{
  return;
}
/* Creates a command list context with its NmManager: visible rows, row spacing, 5-frame fades, the default
 * callbacks and flags; creation flag bit 0 also opens it at once (modal). */
// FUN_003C58F0
NmContext* nmCmdListCreate(u32 flags, u32 extraSize, s32 visibleRows, s32 itemSpacing)
{
    NmContext* ctx;
    NmManager* mgr;

    ctx = nmListAllocContext(extraSize + 0x48, nmCmdListOnCreateItem, nmCmdListOnDestroyItem, nmCmdListDrawItem);
    mgr = ctx->work;
    if (extraSize != 0) {
        mgr->work = mgr + 1;
    }
    mgr->itemSpacing = itemSpacing;
    mgr->fadeInFrames = 5;
    mgr->fadeOutFrames = 5;
    mgr->visibleRows = visibleRows;
    mgr->itemCallback = nmCmdListDefaultItemCallback;
    mgr->drawCallback = nmCmdListDefaultDrawCallback;
    mgr->updateCallback = nmCmdListDefaultUpdateCallback;
    mgr->inputCallback = nmCmdListDefaultInputCallback;
    mgr->exitCallback = (NmCallback)nmCmdListDefaultExitCallback;
    mgr->state = NMCMD_STATE_HIDDEN;
    mgr->flags |= NMCMD_FLAG_IDLE;
    mgr->flags |= NMCMD_FLAG_OWNER_DRAWS;
    if ((flags & 1) != 0) {
        nmCmdListRequestOpen(ctx);
        mgr->flags |= NMCMD_FLAG_MODAL;
    }
    return ctx;
}
// FUN_003C5A20
void nmCmdListDestroy(NmContext* ctx)
{
    nmListDestroyContext(ctx);
}
// FUN_003C5A40
NmNode* nmCmdListAddItem(NmContext* ctx, u32 id, u32 workSize, const char* label)
{
    NmNode* node;
    NmItem* item;
    s32 size;

    size = workSize + 0x20;
    if (label != NULL) {
        size += 0x20;
    }
    node = nmListAppendNewNode(ctx, id, size);
    item = node->obj;
    if (workSize != 0) {
        item->work = item + 1;
    }
    if (label != NULL) {
        item->text = (char*)(item + 1) + workSize;
        strcpy(item->text, label);
    }
    nmContextManager(ctx)->topNode = ctx->list.head;
    return node;
}
/* measured: nmCmdListCursorUp nd 3 -> 0 with opt_propagation off. */
#pragma push
#pragma opt_propagation off
/* Moves the cursor up one row; scrolls the window back when the cursor leaves its top row, and shows the last rows
 * when it wraps to the tail. */
// FUN_003C5AF0
NmNode* nmCmdListCursorUp(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* node;
    NmNode* prev;
    s32 remaining;
    s32 topIndex;
    s32 selectedIndex;

    mgr = ctx->work;
    node = nmListStepCursorBackward(ctx, &ctx->list);
    if (node != NULL) {
        topIndex = (s32)nmNodeObject(mgr->topNode)->key[2];
        selectedIndex = (s32)nmNodeObject(node)->key[2];
        if (selectedIndex <= topIndex) {
            prev = mgr->topNode->prev;
            if (prev != NULL) {
                mgr->topNode = prev;
            }
        } else {
            if (node == ctx->list.tail) {
                remaining = mgr->visibleRows - 1;
                while (remaining > 0) {
                    prev = node->prev;
                    if (prev == NULL) {
                        break;
                    }
                    node = prev;
                    remaining--;
                }
                mgr->topNode = node;
            }
        }
    }
    return node;
}
#pragma pop
#pragma opt_propagation reset
// FUN_003C5BB0
NmNode* nmCmdListCursorDown(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* node;
    u32 limit;

    mgr = ctx->work;
    node = nmListStepCursorForward(ctx, &ctx->list);
    if (node != NULL) {
        limit = mgr->visibleRows + (s32)nmNodeObject(mgr->topNode)->key[2] - 1;
        if (nmNodeObject(node)->key[2] >= limit) {
            if (limit != ctx->list.count) {
                mgr->topNode = mgr->topNode->next;
            }
        } else if (node == ctx->list.head) {
            mgr->topNode = node;
        }
    }
    return node;
}
/* Pages forward by one window: advances the window top and the cursor by up to visibleRows nodes (stops at the
 * tail); returns the last cursor node. */
// FUN_003C5C50
NmNode* nmCmdListPageDown(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* result;
    NmNode* walker;
    s32 itemCount;
    s32 visible;
    s32 last;
    s32 index;
    s32 steps;

    result = NULL;
    mgr = ctx->work;
    itemCount = mgr->visibleRows;
    walker = mgr->topNode;
    visible = nmCmdListGetVisibleCount(ctx);
    index = 0;
    last = visible - 1;
    while (index < last) {
        if (walker == NULL) {
            return NULL;
        }
        walker = walker->next;
        index++;
    }
    steps = 0;
    while (steps < itemCount) {
        if (walker == ctx->list.tail) {
            break;
        }
        walker = walker->next;
        mgr->topNode = mgr->topNode->next;
        result = nmListStepCursorForward(ctx, &ctx->list);
        steps++;
    }
    return result;
}
/* measured: opt_loop_invariants on hoists (visible - offset) - 1 out of the forward walk (retail computes it once before the loop): 31 -> 8 edits. */
#pragma push
#pragma opt_loop_invariants on
/* Selects `node` and places the window so that it sits at the given row of the visible rows (clamped at the head
 * and the tail). */
// Provisional name: run (f6-vcm / f6-vrq): 3 calls with row 0 when a compendium / request list opens, returns 0; the scroll for rows other than 0 was not seen
// FUN_003C5D40
void nmCmdListSelectNodeAtRow(NmContext* ctx, NmNode* node, s32 offset)
{
    NmManager* mgr;
    NmNode* walker;
    s32 visible;
    s32 index;
    s32 remaining;

    mgr = ctx->work;
    visible = nmCmdListGetVisibleCount(ctx);
    walker = node;
    if (walker != NULL) {
        index = 0;
        while (index < (visible - offset) - 1) {
            if (walker->next == NULL) {
                break;
            }
            walker = walker->next;
            index++;
        }
        remaining = visible - 1;
        while (!nmNodeIsEnd(walker) && remaining != 0) {
            remaining--;
            walker = walker->prev;
        }
        if (walker == NULL) {
            walker = ctx->list.head;
        }
        mgr->topNode = walker;
        nmListSetCursor(ctx, &ctx->list, node);
    }
}
#pragma pop

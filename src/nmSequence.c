#include "temporary.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "nmCmdList.h"

// FUN_003C5240
NmNode* FUN_003c5240(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 argA, u16 argB)
{
    NmSeqWork* work;
    NmNode* node;
    NmObject* obj;

    K_ASSERT(ctx != NULL, 0x86);
    K_ASSERT(desc != NULL, 0x87);
    K_ASSERT(desc->key != NULL, 0x88);
    work = ctx->work;
    K_ASSERT(id != 0, 0x8c);
    node = FUN_003c4650(ctx, id, desc->workSize + 0x30);
    obj = node->obj;
    obj->hash = FUN_003c4f80((const char*)desc->key);
    memcpy(obj->key, desc->key, 0x10);
    obj->flags |= 4;
    obj->params[0] = desc->params[0];
    obj->params[1] = desc->params[1];
    obj->params[2] = desc->params[2];
    obj->params[3] = desc->params[3];
    obj->argA = argA;
    obj->argB = argB;
    if (desc->workSize != 0) {
        obj->work = obj + 1;
    }
    FUN_003c53e0(&work->delayed, node->id, node);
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
void FUN_003c53e0(NmList* list, u32 id, NmNode* node)
{
    nmListInsertSorted(list, id, node);
}

// FUN_003C5460
void* FUN_003c5460(NmContext* ctx)
{
    {
        NmSeqWork* work = ctx->work;
        return work->extra;
    }
}
// FUN_003C5470
void* FUN_003c5470(NmNode* node)
{
    return nmNodeObject(node)->work;
}
// FUN_003C5480
void** FUN_003c5480(NmNode* node)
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
u32 FUN_003c5490(NmContext* ctx)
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
        if (obj->argB == 0 || obj->argB-- == 0) {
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
        if (obj->argA == 0 || obj->argA-- == 0) {
            next = nmListUnlinkNode(&delayedWork->delayed, delayedNode);
            id = delayedNode->id;
            FUN_003c53e0(&ctx->list, id, delayedNode);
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
        step = FUN_003c5840(ctx, listNode);
        if (step != NULL || (obj->flags & 1) != 0) {
            do {
                if (step == NULL) {
                    break;
                }
                step = ((NmStepFunc)step)(ctx, listNode);
            } while (step != NULL);
            obj->flags &= ~4;
            obj->flags |= 8;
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
u32 FUN_003c5760(NmContext* ctx)
{
    NmNode* node;

    K_ASSERT(ctx != NULL, 0x1ce);
    for (node = ctx->list.head; node != NULL; node = node->next) {
        FUN_003c5870(ctx, node);
    }
    return 0;
}
// FUN_003C57E0
u32 FUN_003c57e0(void* context, void* nodeArg)
{
    NmNode* node = nodeArg;
    ((NmCallback)nmNodeObject(node)->params[0])();
    return 0;
}
// FUN_003C5810
u32 FUN_003c5810(void* context, void* nodeArg)
{
    NmNode* node = nodeArg;
    ((NmCallback)nmNodeObject(node)->params[1])();
    return 0;
}
// FUN_003C5840
void* FUN_003c5840(NmContext* ctx, NmNode* node)
{
    return ((NmStepFunc)nmNodeObject(node)->params[2])();
}
// FUN_003C5870
u32 FUN_003c5870(NmContext* ctx, NmNode* node)
{
    ((NmCallback)nmNodeObject(node)->params[3])();
    return 0;
}
// FUN_003C58A0
void FUN_003c58a0(void* context)
{
  return;
}
// FUN_003C58B0
void FUN_003c58b0(void* context)
{
  return;
}
// FUN_003C58C0
void FUN_003c58c0(s32 x, s32 y, u32 alpha, void* context, void* node)
{
  return;
}
// FUN_003C58D0
void FUN_003c58d0(s32 drawX, s32 drawY, u32 alpha, void* context)
{
  return;
}
// FUN_003C58E0
void FUN_003c58e0(void)
{
  return;
}
// FUN_003C58F0
NmContext* FUN_003c58f0(u32 flags, u32 extraSize, s32 itemCount, s32 itemSpacing)
{
    NmContext* ctx;
    NmManager* mgr;

    ctx = nmListAllocContext(extraSize + 0x48, FUN_003c60c0, FUN_003c60f0, FUN_003c6120);
    mgr = ctx->work;
    if (extraSize != 0) {
        mgr->work = mgr + 1;
    }
    mgr->itemSpacing = itemSpacing;
    mgr->fadeInFrames = 5;
    mgr->fadeOutFrames = 5;
    mgr->itemCount = itemCount;
    mgr->itemCallback = FUN_003c58c0;
    mgr->drawCallback = FUN_003c58d0;
    mgr->updateCallback = FUN_003c58a0;
    mgr->inputCallback = FUN_003c58b0;
    mgr->exitCallback = (NmCallback)FUN_003c58e0;
    mgr->state = 0;
    mgr->flags |= 8;
    mgr->flags |= 0x1000;
    if ((flags & 1) != 0) {
        FUN_003c6ee0(ctx);
        mgr->flags |= 0x200;
    }
    return ctx;
}
// FUN_003C5A20
void FUN_003c5a20(NmContext* ctx)
{
    nmListDestroyContext(ctx);
}
// FUN_003C5A40
NmNode* FUN_003c5a40(NmContext* ctx, u32 id, u32 workSize, const char* text)
{
    NmNode* node;
    NmItem* item;
    s32 size;

    size = workSize + 0x20;
    if (text != NULL) {
        size += 0x20;
    }
    node = nmListAppendNewNode(ctx, id, size);
    item = node->obj;
    if (workSize != 0) {
        item->work = item + 1;
    }
    if (text != NULL) {
        item->text = (char*)(item + 1) + workSize;
        strcpy(item->text, text);
    }
    nmContextManager(ctx)->topNode = ctx->list.head;
    return node;
}
/* measured: FUN_003c5af0 nd 3 -> 0 with opt_propagation off. */
#pragma push
#pragma opt_propagation off
// FUN_003C5AF0
NmNode* FUN_003c5af0(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* node;
    NmNode* prev;
    s32 remaining;
    s32 topIndex;
    s32 selectedIndex;

    mgr = ctx->work;
    node = FUN_003c4d20(ctx, &ctx->list);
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
                remaining = mgr->itemCount - 1;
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
NmNode* FUN_003c5bb0(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* node;
    u32 limit;

    mgr = ctx->work;
    node = FUN_003c4c80(ctx, &ctx->list);
    if (node != NULL) {
        limit = mgr->itemCount + (s32)nmNodeObject(mgr->topNode)->key[2] - 1;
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
// FUN_003C5C50
NmNode* FUN_003c5c50(NmContext* ctx)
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
    itemCount = mgr->itemCount;
    walker = mgr->topNode;
    visible = FUN_003c6f80(ctx);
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
        result = FUN_003c4c80(ctx, &ctx->list);
        steps++;
    }
    return result;
}
/* measured: opt_loop_invariants on hoists (visible - offset) - 1 out of the forward walk (retail computes it once before the loop): 31 -> 8 edits. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003C5D40
void FUN_003c5d40(NmContext* ctx, NmNode* node, s32 offset)
{
    NmManager* mgr;
    NmNode* walker;
    s32 visible;
    s32 index;
    s32 remaining;

    mgr = ctx->work;
    visible = FUN_003c6f80(ctx);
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
        FUN_003c4de0(ctx, &ctx->list, node);
    }
}
#pragma pop

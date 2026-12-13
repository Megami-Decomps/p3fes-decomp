#include "rw/rwcore.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "nmList.h"

// nm list library: retail unit nmlist.c (0x3c4400-0x3c5220), the code between comuData.c and nmSequence.c.
// The "nmlist.c" literal is used from nmListAllocNode (0x3c4430) to nmListFindNodeById/nmListFindNodeByKey (0x3c4bf0);
// the three no-op callbacks before it are the defaults nmListAllocContext installs, the functions after it are the list
// operations of the same NmContext up to nmSequence.c's first function (0x3c5240).

// FUN_003C4400
u32 nmListNoopCreateCallback(void* context, void* node)
{
    return 0;
}

// FUN_003C4410
u32 nmListNoopDestroyCallback(void* context, void* node)
{
    return 0;
}

// FUN_003C4420
u32 nmListNoopCheckCallback(void* context, void* node)
{
    return 0;
}





/* Region 0x390000-0x3CFFFF recovered prototypes */

/* Region call-cast macros */

// FUN_003C4430
NmNode* nmListAllocNode(u32 workSize)
{
    u32 size;
    NmNode* node;

    size = workSize + 0x18;
    node = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    if (node == NULL) {
        K_Assert("nmlist.c", 0x60);
    }
    memset(node, 0, size);
    if (workSize != 0) {
        node->obj = node + 1;
    }
    node->allocSize = size;
    return node;
}
/* Allocates an NmContext (list + three node callbacks + a workSize-byte work area). */
// FUN_003C44D0
NmContext* nmListAllocContext(u32 workSize, NmNodeCallback onCreate, NmNodeCallback onDestroy, NmNodeCallback onCheck)
{
    u32 size;
    NmContext* ctx;

    size = workSize + 0x28;
    ctx = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    if (ctx == NULL) {
        K_Assert("nmlist.c", 0x37);
    }
    memset(ctx, 0, size);
    if (workSize != 0) {
        ctx->work = ctx + 1;
    }
    ctx->workSize = workSize;
    if (onCreate != NULL) {
        ctx->onCreate = onCreate;
    } else {
        ctx->onCreate = nmListNoopCreateCallback;
    }
    if (onDestroy != NULL) {
        ctx->onDestroy = onDestroy;
    } else {
        ctx->onDestroy = nmListNoopDestroyCallback;
    }
    if (onCheck != NULL) {
        ctx->onCheck = onCheck;
    } else {
        ctx->onCheck = nmListNoopCheckCallback;
    }
    return ctx;
}
// FUN_003C45F0
void nmListDestroyContext(NmContext* ctx)
{
    nmListClear(ctx, &ctx->list);
    if (ctx == NULL) {
        return;
    }
    memset(ctx, 0, ctx->workSize);
    RwFree(ctx);
}
// FUN_003C4650
NmNode* nmListAllocNodeWithId(NmContext* ctx, u32 id, u32 workSize)
{
    u32 size;
    NmNode* node;

    size = workSize + 0x18;
    node = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    if (node == NULL) {
        K_Assert("nmlist.c", 0x60);
    }
    memset(node, 0, size);
    if (workSize != 0) {
        node->obj = node + 1;
    }
    node->allocSize = size;
    if (id == 0) {
        node->id = (u32)node;
    } else {
        node->id = id;
    }
    return node;
}
/* Links a node into an NmList after the given node (at the head when after is NULL). */
// FUN_003C4710
void nmListInsertAfter(NmList* list, NmNode* after, NmNode* node)
{
    if (list == NULL) {
        K_Assert("nmlist.c", 0x115);
    }
    list->count++;
    if (node != NULL) {
        node->next = NULL;
        node->prev = NULL;
        if (after == NULL) {
            if (list->head != NULL) {
                node->prev = NULL;
                node->next = list->head;
                list->head->prev = node;
            }
            list->head = node;
            if (list->tail == NULL) {
                list->tail = node;
            }
        } else if (after->next != NULL) {
            node->prev = after;
            node->next = after->next;
            after->next = node;
            node->next->prev = node;
        } else {
            node->prev = after;
            node->next = NULL;
            after->next = node;
            list->tail = node;
        }
        if (list->cursor == NULL) {
            list->cursor = node;
        }
    }
}
/* Unlinks a node from an NmList and returns the node that took its place in the walk. */
// FUN_003C4820
NmNode* nmListUnlinkNode(NmList* list, NmNode* node)
{
    NmNode* result;
    NmNode* next;

    if (list == NULL) {
        K_Assert("nmlist.c", 0x149);
    }
    if (node == NULL) {
        K_Assert("nmlist.c", 0x14a);
    }
    list->count--;
    result = node->prev;
    if (result == NULL) {
        result = node->next;
        if (result == NULL) {
            if (list->head == node) {
                list->tail = NULL;
                list->head = NULL;
            }
            result = NULL;
        } else {
            result->prev = NULL;
            list->head = result;
        }
    } else {
        next = node->next;
        if (next == NULL) {
            result->next = NULL;
            list->tail = result;
        } else {
            result->next = next;
            next->prev = result;
            result = result->next;
        }
    }
    node->prev = NULL;
    node->next = NULL;
    return result;
}
// FUN_003C4910
NmNode* nmListAppendNewNode(NmContext* ctx, u32 id, u32 workSize)
{
    NmNode* node;

    if (ctx == NULL) {
        K_Assert("nmlist.c", 0x17d);
    }
    node = nmListAllocNode(workSize);
    if (id == 0) {
        node->id = (u32)node;
    } else {
        node->id = id;
    }
    if (node == NULL) {
        K_Assert("nmlist.c", 0x180);
    }
    nmListInsertAfter(&ctx->list, ctx->list.tail, node);
    ctx->onCreate(ctx, node);
    return node;
}
// FUN_003C49E0
NmNode* nmListRemoveAndFreeNode(NmContext* ctx, NmList* list, NmNode* node)
{
    NmNode* next;

    next = nmListUnlinkNode(list, node);
    if (node == list->cursor) {
        list->cursor = next;
    }
    ctx->onDestroy(ctx, node);
    if (node != NULL) {
        memset(node, 0, node->allocSize);
        RwFree(node);
    }
    return next;
}

// FUN_003C4A90
void nmListClear(NmContext* ctx, NmList* list)
{
    NmNode* node;
    NmNode* next;

    if (ctx != NULL && list != NULL) {
        node = list->head;
        while (node != NULL) {
            next = node->next;
            ctx->onDestroy(ctx, node);
            if (node != NULL) {
                memset(node, 0, node->allocSize);
                RwFree(node);
            }
            node = next;
        }
        list->count = 0;
        list->cursor = NULL;
        list->tail = NULL;
        list->head = NULL;
    }
}
// FUN_003C4B50
NmNode* nmListFindNodeById(NmContext* ctx, NmList* list, u32 id)
{
    NmNode* node;

    if (ctx == NULL) {
        K_Assert("nmlist.c", 0x1c7);
    }
    if (list == NULL) {
        K_Assert("nmlist.c", 0x1c8);
    }
    for (node = list->head; node != NULL; node = node->next) {
        if (node->id == id) {
            return node;
        }
    }
    return NULL;
}
// FUN_003C4BF0
NmNode* nmListFindNodeByKey(NmContext* ctx, NmList* list, s32 key)
{
    NmNode* node;

    if (ctx == NULL || list == NULL) {
        K_Assert("nmlist.c", 0x1f7);
    }
    for (node = list->head; node != NULL; node = node->next) {
        if (node->key == key) {
            return node;
        }
    }
    return NULL;
}
/* Moves the list's cursor one node forward and returns it, or NULL. At the tail it wraps to the head only while NM_LIST_WALKING is clear; every successful
 * step (not only a wrap) sets WALKING, so a held direction cannot wrap until nmListResetCursorWalk clears it. */
// FUN_003C4C80
NmNode* nmListStepCursorForward(NmContext* ctx, NmList* list)
{
    NmNode* next;
    NmNode* result;

    if (ctx == NULL) {
        result = NULL;
    } else if (list == NULL) {
        result = NULL;
    } else if (list->cursor == NULL) {
        result = NULL;
    } else {
        next = list->cursor->next;
        if (next != NULL) {
            list->cursor = next;
        } else {
            if ((list->flags & NM_LIST_WALKING) == 0) {
                list->cursor = list->head;
            } else {
                return NULL;
            }
        }
        list->flags |= NM_LIST_WALKING;
        result = list->cursor;
    }
    return result;
}
/* Moves the list's cursor one node back and returns it, or NULL. At the head it wraps to the tail only while NM_LIST_WALKING is clear; every successful step sets WALKING. */
// FUN_003C4D20
NmNode* nmListStepCursorBackward(NmContext* ctx, NmList* list)
{
    NmNode* prev;
    NmNode* result;

    if (ctx == NULL) {
        result = NULL;
    } else if (list == NULL) {
        result = NULL;
    } else if (list->cursor == NULL) {
        result = NULL;
    } else {
        prev = list->cursor->prev;
        if (prev != NULL) {
            list->cursor = prev;
        } else {
            if ((list->flags & NM_LIST_WALKING) == 0) {
                list->cursor = list->tail;
            } else {
                return NULL;
            }
        }
        list->flags |= NM_LIST_WALKING;
        result = list->cursor;
    }
    return result;
}
// FUN_003C4DC0
void nmListResetCursorWalk(NmContext* ctx, NmList* list)
{
    if (list != NULL) {
        list->flags &= ~2;
    }
}
// FUN_003C4DE0
u32 nmListSetCursor(NmContext* ctx, NmList* list, NmNode* cursor)
{
    list->cursor = cursor;
    return 0;
}
// FUN_003C4DF0
NmNode* nmListSelectNodeByIndex(NmContext* ctx, NmList* list, s32 index)
{
    NmNode* node;
    s32 position;

    position = 0;
    if (index == -1) {
        return list->tail;
    }
    node = list->head;
    while (node != NULL) {
        if (position == index) {
            list->cursor = node;
            return node;
        }
        node = node->next;
        position++;
    }
    return NULL;
}
// FUN_003C4E50
NmNode* nmListCursorToHead(NmContext* ctx, NmList* list)
{
    return list->cursor = list->head;
}
// FUN_003C4E60
NmNode* nmListCursorToTail(NmContext* ctx, NmList* list)
{
    return list->cursor = list->tail;
}
// FUN_003C4E70
u32 nmListRemoveCheckedNodes(NmContext* ctx)
{
    NmNode* node;
    NmNode* next;

    node = ctx->list.head;
    while (node != NULL) {
        if (ctx->onCheck(ctx, node) != 0) {
            next = nmListUnlinkNode(&ctx->list, node);
            if (node == ctx->list.cursor) {
                ctx->list.cursor = next;
            }
            ctx->onDestroy(ctx, node);
            nmListFreeNode(node);
            node = next;
        } else {
            node = node->next;
        }
    }
    return 0;
}
// FUN_003C4F30
void nmListFreeNode(NmNode* node)
{
    if (node != NULL) {
        memset(node, 0, node->allocSize);
        RwFree(node);
    }
}
// FUN_003C4F80
s32 nmCalcKeyHash(const char* name)
{
    s32 sum;
    s32 i;

    sum = 0;
    for (i = 0; name[i] != '\0'; i++) {
        sum += name[i];
    }
    return sum;
}
// FUN_003C4FC0
void nmListSort(NmContext* ctx, NmCompareFunc compare, s32 reserved)
{
    NmNode* node;
    NmNode** nodes;
    s32 count;

    count = 0;
    node = ctx->list.head;
    if (node != NULL) {
        nodes = RwMalloc(ctx->list.count << 2, rwMEMHINTDUR_GLOBAL);
        for (; node != NULL; node = node->next) {
            nodes[count] = node;
            count++;
        }
        qsort(nodes, count, 4, compare);
        nmListRebuildFromArray(ctx, nodes, count);
        ctx->list.cursor = ctx->list.head;
        RwFree(nodes);
    }
}

// FUN_003C50B0
s32 nmListRebuildFromArray(NmContext* ctx, NmNode** nodes, s32 count)
{
    s32 index;

    if (nodes == NULL || count == 0) {
        return 0;
    }
    if (&ctx->list != NULL) {
        memset(&ctx->list, 0, 0x10);
    }
    for (index = 0; index < count; index++) {
        nmListInsertAfter(&ctx->list, ctx->list.tail, nodes[index]);
    }
    return index;
}
// FUN_003C5170
int nmStepDone(void)
{
    return 0;
}
// FUN_003C5180
NmContext* nmSeqAllocContext(NmHandlerCallback handler, s32 extraSize)
{
    NmContext* ctx;
    NmSeqWork* work;

    ctx = nmListAllocContext(extraSize + 0x30, nmSeqNodeOnCreate, nmSeqNodeOnDestroy, (NmNodeCallback)nmSeqNodeRunUpdate);
    work = ctx->work;
    if (handler == NULL) {
        work->handler = nmSeqDefaultHandler;
    } else {
        work->handler = handler;
    }
    if (extraSize != 0) {
        work->extra = work + 1;
    }
    return ctx;
}
// FUN_003C5210
u32 nmSeqDefaultHandler(void* context)
{
    return 0;
}
// FUN_003C5220


void nmSeqDestroyContext(NmContext* ctx)
{
  nmListDestroyContext(ctx);
}

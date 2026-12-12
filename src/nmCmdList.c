#include "temporary.h"
#include "include_asm.h"
#include "nmCmdList.h"
#include "libm.h"
#include "rw/rtquat.h"
#include "nmCmdListTwinTypes.h"
#include "h_pad.h"
#include "h_dbprt.h"
#include "itfMesRecords.h"
#include "Main/g_data.h"
#include "Kosaka/k_assert.h"
#include "fr_font_internal.h"
#include "itfMesCallees.h"
#include "pcId.h"
#include "nmCmdListIds.h"
#include "nmMesWindow.h"
#include "frFontIds.h"
#include "itfMesIds.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void nmMesWindowReleaseHandle(int index);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern s32 sNmItemMessageHandles[13];
#include "Event/Fcl/fclTrace.h"

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

/* Region call-cast macros */

// FUN_003C5E20
void nmCmdListSetDrawCallback(NmContext* ctx, NmDrawCallback callback)
{
    if (callback == NULL) {
        K_Assert("nmCmdList.c", 0x144);
    }
    nmContextManager(ctx)->drawCallback = callback;
}
// FUN_003C5E80
void nmCmdListSetUpdateCallback(NmContext* ctx, NmUpdateCallback callback)
{
    if (callback == NULL) {
        K_Assert("nmCmdList.c", 0x153);
    }
    nmContextManager(ctx)->updateCallback = callback;
}
// FUN_003C5EE0
void nmCmdListSetItemCallback(NmContext* ctx, NmItemCallback callback)
{
    if (callback == NULL) {
        K_Assert("nmCmdList.c", 0x172);
    }
    nmContextManager(ctx)->itemCallback = callback;
}
// FUN_003C5F40
void nmCmdListSetExitCallback(NmContext* ctx, NmCallback callback)
{
    if (callback == NULL) {
        K_Assert("nmCmdList.c", 0x181);
    }
    nmContextManager(ctx)->exitCallback = callback;
}
/* Removes NODE from the command list, renumbers the nodes behind it and keeps the manager's top node within the visible window.
 * Returns the node that followed NODE: retail leaves nmListRemoveAndFreeNode's result in $v0 from the call to the `jr` (no later write), stores
 * it to mgr->topNode from $v0 (0x003C5FF8) and walks the rest of the list through a copy in $a1 (0x003C5FE8). */
// FUN_003C5FA0
NmNode* nmCmdListRemoveItem(NmContext* ctx, NmNode* node)
{
    s32 remaining;
    NmNode* next;
    NmNode* top;
    NmNode* cursor;
    s32 moved;
    NmManager* mgr;
    NmNode* walker;

    mgr = ctx->work;
    moved = 1;
    if (ctx->list.tail == node) {
        moved = 0;
    }
    next = nmListRemoveAndFreeNode(ctx, &ctx->list, node);
    if (moved != 0) {
        cursor = next;
        if (node == mgr->topNode) {
            mgr->topNode = next;
        }
        for (; cursor != NULL; cursor = cursor->next) {
            nmNodeObject(cursor)->key[2] = nmNodeObject(cursor)->key[2] - 1;
        }
    }
    top = mgr->topNode;
    walker = top;
    remaining = mgr->visibleRows;
    while (!nmNodeIsEnd(walker) && remaining != 0) {
        walker = walker->next;
        remaining--;
    }
    if (walker == NULL && remaining != 0) {
        while (!(remaining ? 0 : 1) && top != NULL) {
            top = top->prev;
            if (top != NULL) {
                mgr->topNode = top;
            }
            remaining--;
        }
    }
    return next;
}
// FUN_003C60C0
u32 nmCmdListOnCreateItem(void* context, void* nodeArg)
{
    NmContext* ctx = context;
    NmNode* node = nodeArg;
    NmManager* mgr;
    NmObject* obj;
    u32 seq;

    mgr = ctx->work;
    obj = node->obj;
    seq = mgr->nodeSeq + 1;
    mgr->nodeSeq = seq;
    obj->key[2] = seq;
    return 0;
}
// FUN_003C60F0
u32 nmCmdListOnDestroyItem(void* context, void* node)
{
    NmContext* ctx = context;
    nmContextManager(ctx)->exitCallback();
    return 0;
}
// W419 staged call-argument locals for nmCmdListDrawItem; nd28/object324 was unchanged.
// W420 reversed mixed-argument static inline helper measured nd29/object324/window336; commutative OR helper measured nd32/object324/window336; reverted.
// FUN_003C6120
u32 nmCmdListDrawItem(void* context, void* nodeArg)
{
    NmContext* ctx = context;
    NmNode* node = nodeArg;
    NmManager* mgr;
    NmItem* item;
    s32 first;
    s32 index;
    s32 offset;
    s32 x;
    s32 y;
    u32 color;

    mgr = ctx->work;
    item = node->obj;
    first = nmNodeObject(mgr->topNode)->key[2];
    index = item->index;
    if (index < first) {
        return 0;
    }
    if (!(index < mgr->visibleRows + first)) {
        return 0;
    }
    x = mgr->drawX;
    y = mgr->drawY;
    offset = mgr->itemSpacing * (index - first);
    item->alpha = mgr->alpha;
    if ((mgr->flags & NMCMD_FLAG_HORIZONTAL) != 0) {
        item->x = x + offset;
        item->y = y;
    } else {
        item->x = x;
        item->y = y + offset;
    }
    if (item->text != 0) {
        color = item->alpha | 0xffffff00;
        frFontDrawText(item->x, item->y, 0.0f, color, (u32)(node == ctx->list.cursor), 4, item->text, FRFONT_ALIGN_MIDDLE, 0);
    }
    mgr->itemCallback(item->x, item->y, item->alpha, ctx, node);
    return 0;
}
/* Per-frame command list update: input, open / close requests, fade, scroll bar, the update callback and (unless
 * the owner draws) the draw; returns 0 shown, 2 / 3 closed, or the confirmed id / 1 for a modal list. */
// FUN_003C6270
u32 nmCmdListUpdate(NmContext* ctx)
{
    NmManager* mgr;
    u32 result;
    u32 value;
    NmNode* node;

    mgr = ctx->work;
    nmCmdListUpdateInput(ctx);
    nmCmdListApplyRequests(ctx);
    nmCmdListUpdateFade(ctx);
    nmCmdListUpdateScroll(ctx);
    mgr->updateCallback(ctx);
    if ((mgr->flags & NMCMD_FLAG_OWNER_DRAWS) == 0) {
        nmCmdListDraw(ctx);
    }
    if ((mgr->flags & NMCMD_FLAG_MODAL) != 0) {
        node = nmCmdListGetConfirmed(ctx);
        if (node != NULL) {
            return node->id;
        }
        value = nmCmdListIsCancelled(ctx);
        if (value != 0) {
            return NMCMD_UPDATE_CANCELLED;
        }
    }
    if ((mgr->flags & NMCMD_FLAG_SHOWN) == 0) {
        result = ((mgr->flags & NMCMD_FLAG_FINISHED) != 0) ? NMCMD_UPDATE_CLOSED_FINISHED : NMCMD_UPDATE_CLOSED;
    } else {
        result = NMCMD_UPDATE_SHOWN;
    }
    return result;
}
/* Panel callback first. With DRAW_ITEMS set, nmListRemoveCheckedNodes calls ctx->onCheck for each node.
 * Here that is nmCmdListDrawItem, which always returns 0, so no nodes are removed. A command-list node's
 * obj is an NmItem: +0xc is the one-based index (NmObject.key[2]), +0x1c the user work
 * (NmObject.params[1]). The visible row is the index minus the top node's index. */
// FUN_003C6380
u32 nmCmdListDraw(NmContext* ctx)
{
    NmManager* mgr;

    mgr = ctx->work;
    mgr->drawCallback(mgr->drawX, mgr->drawY, mgr->alpha, ctx);
    if ((mgr->flags & NMCMD_FLAG_DRAW_ITEMS) != 0) {
        nmListRemoveCheckedNodes(ctx);
    }
    return 0;
}
/* Check the emulated stick direction only if the d-pad is not holding it. */
static inline s32 nmCursorInputHeld(u16 directionMask)
{
    return (gPads[HPAD_PORT_1].btn.pressed & directionMask) != 0 ||
           (gPads[HPAD_PORT_1].virtualBtn.pressed & directionMask) != 0;
}

/* As in nmCmdListCursorDown, keep the advanced selection visible. This caller uses
 * the selected node to report a movement event. */
static inline NmNode* nmAdvanceCursorAndScroll(NmContext* ctx)
{
    NmManager* mgr = ctx->work;
    NmNode* node = nmListStepCursorForward(ctx, &ctx->list);

    if (node != NULL) {
        u32 limit = mgr->visibleRows + (s32)nmNodeObject(mgr->topNode)->key[2] - 1;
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

/* Reads pad 1 for the list: Up / Down (Left / Right when horizontal) move the cursor with scrolling, L2 / R2 page,
 * Cross confirms, Circle cancels; results go into the manager flags for the getters; re-arms the cursor wrap on
 * release. */
// FUN_003C63F0
u32 nmCmdListUpdateInput(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* node;
    u32 flags;
    s32 steps;
    s32 count;
    s32 held;

    mgr = ctx->work;
    mgr->flags &= ~NMCMD_FLAG_CONFIRMED;
    mgr->flags &= ~NMCMD_FLAG_CANCELLED;
    mgr->flags &= ~NMCMD_FLAG_MOVED_UP;
    mgr->flags &= ~NMCMD_FLAG_MOVED_DOWN;
    mgr->flags &= ~NMCMD_FLAG_PAGED_UP;
    mgr->flags &= ~NMCMD_FLAG_PAGED_DOWN;
    flags = mgr->flags;
    if ((flags & NMCMD_FLAG_ACCEPTS_INPUT) != 0 && (flags & NMCMD_FLAG_INPUT_LOCKED) == 0) {
        if ((flags & NMCMD_FLAG_HORIZONTAL) != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT)) {
                if (nmCmdListCursorUp(ctx) != NULL) {
                    mgr->flags |= NMCMD_FLAG_MOVED_UP;
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
                       (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT)) {
                node = nmAdvanceCursorAndScroll(ctx);
                if (node != NULL) {
                    mgr->flags |= NMCMD_FLAG_MOVED_DOWN;
                }
            }
        } else {
            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP)) {
                if (nmCmdListCursorUp(ctx) != NULL) {
                    mgr->flags |= NMCMD_FLAG_MOVED_UP;
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) ||
                       (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN)) {
                node = nmAdvanceCursorAndScroll(ctx);
                if (node != NULL) {
                    mgr->flags |= NMCMD_FLAG_MOVED_DOWN;
                }
            }
        }

        flags = mgr->flags;
        if ((flags & NMCMD_FLAG_MOVED_UP) == 0 && (flags & NMCMD_FLAG_MOVED_DOWN) == 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_L2)) {
                NmManager* pageMgr;

                node = NULL;
                pageMgr = ctx->work;
                count = pageMgr->visibleRows;
                for (steps = 0; steps < count; steps++) {
                    NmNode* top = pageMgr->topNode;
                    if (top == ctx->list.head) {
                        break;
                    }
                    pageMgr->topNode = top->prev;
                    node = nmListStepCursorBackward(ctx, &ctx->list);
                }
                if (node != NULL) {
                    mgr->flags |= NMCMD_FLAG_PAGED_UP;
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) ||
                       (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_R2)) {
                if (nmCmdListPageDown(ctx) != NULL) {
                    mgr->flags |= NMCMD_FLAG_PAGED_DOWN;
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) ||
                       (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS)) {
                mgr->flags |= NMCMD_FLAG_CONFIRMED;
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) ||
                       (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE)) {
                mgr->flags |= NMCMD_FLAG_CANCELLED;
            } else if (flags & NMCMD_FLAG_HORIZONTAL) {
                held = 1;
                if (!(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) &&
                    !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_LEFT)) {
                    held = 0;
                }
                if (!held && !nmCursorInputHeld(HPAD_BTN_RIGHT)) {
                    nmListResetCursorWalk(ctx, &ctx->list);
                }
            } else {
                held = 1;
                if (!(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) &&
                    !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_UP)) {
                    held = 0;
                }
                if (!held && !nmCursorInputHeld(HPAD_BTN_DOWN)) {
                    nmListResetCursorWalk(ctx, &ctx->list);
                }
            }
        }
    }
    mgr->inputCallback(ctx);
    return 0;
}
// FUN_003C6900
void nmCmdListApplyRequests(NmContext* ctx)
{
    NmManager* mgr;

    mgr = ctx->work;
    if ((mgr->flags & NMCMD_FLAG_IDLE) != 0) {
        if ((mgr->flags & NMCMD_REQUEST_OPEN) != 0) {
            mgr->flags &= ~NMCMD_FLAG_ACCEPTS_INPUT;
            mgr->flags &= ~NMCMD_REQUEST_OPEN;
            mgr->flags &= ~NMCMD_FLAG_FINISHED;
            mgr->state = NMCMD_STATE_OPEN_START;
        } else if ((mgr->flags & NMCMD_REQUEST_CLOSE) != 0) {
            mgr->flags &= ~NMCMD_FLAG_ACCEPTS_INPUT;
            mgr->flags &= ~NMCMD_REQUEST_CLOSE;
            mgr->state = NMCMD_STATE_CLOSE_START;
        }
        if ((mgr->flags & NMCMD_REQUEST_FINISH) != 0) {
            mgr->flags &= ~NMCMD_FLAG_ACCEPTS_INPUT;
            mgr->flags &= ~NMCMD_REQUEST_FINISH;
            mgr->flags |= NMCMD_FLAG_FINISHED;
        }
    }
}


typedef struct {
  u32 flags;
  short counter;
  short duration1;
  short duration2;
  short state;
  u8 pad[0x10];
  u32 value;
} NmCmdState;

/* Open / close fade state machine of a command list: alpha 0 -> 255 over fadeInFrames, 255 -> 0 over
 * fadeOutFrames, with the shown / input / idle flags set at the matching moments. */
// FUN_003C69D0
void nmCmdListUpdateFade(NmContext* ctx)
{
    NmManager* mgr;

    mgr = ctx->work;
    switch (mgr->state) {
    case NMCMD_STATE_HIDDEN:
        break;
    case NMCMD_STATE_OPEN_START:
        mgr->flags &= ~NMCMD_FLAG_IDLE;
        mgr->flags |= NMCMD_FLAG_SHOWN;
        mgr->flags |= NMCMD_FLAG_DRAW_ITEMS;
        mgr->flags |= NMCMD_FLAG_FADING_IN;
        mgr->state = NMCMD_STATE_FADING_IN;
        mgr->fadeFrame = 0;
    case NMCMD_STATE_FADING_IN:
        mgr->alpha = (++mgr->fadeFrame * 0xff) / mgr->fadeInFrames;
        if (mgr->fadeFrame < mgr->fadeInFrames) {
            break;
        }
        mgr->alpha = 0xff;
        mgr->fadeFrame = 0;
        mgr->flags |= NMCMD_FLAG_IDLE;
        mgr->flags |= NMCMD_FLAG_ACCEPTS_INPUT;
        mgr->flags &= ~NMCMD_FLAG_FADING_IN;
        mgr->state = NMCMD_STATE_SHOWN;
        break;
    case NMCMD_STATE_CLOSE_START:
        mgr->flags &= ~NMCMD_FLAG_IDLE;
        mgr->flags &= ~NMCMD_FLAG_ACCEPTS_INPUT;
        mgr->flags |= NMCMD_FLAG_FADING_OUT;
        mgr->state = NMCMD_STATE_FADING_OUT;
        mgr->fadeFrame = 0;
    case NMCMD_STATE_FADING_OUT:
        mgr->alpha = 0xff - (++mgr->fadeFrame * 0xff) / mgr->fadeOutFrames;
        if (mgr->fadeFrame < mgr->fadeOutFrames) {
            break;
        }
        mgr->alpha = 0;
        mgr->fadeFrame = 0;
        mgr->flags |= NMCMD_FLAG_IDLE;
        mgr->flags &= ~NMCMD_FLAG_SHOWN;
        mgr->flags |= NMCMD_FLAG_DRAW_ITEMS;
        mgr->flags &= ~NMCMD_FLAG_FADING_OUT;
        mgr->state = NMCMD_STATE_HIDDEN;
        break;
    case NMCMD_STATE_SHOWN:
        break;
    default:
        break;
    }
}
/* Recomputes the list's scroll bar positions (cursor and window top, scaled to 0..0xffff). */
// FUN_003C6B70
u32 nmCmdListUpdateScroll(NmContext* ctx)
{
    NmManager* mgr;
    NmScroll* scroll;
    s32 selected;
    s32 top;
    s32 span;
    u32 total;

    mgr = ctx->work;
    scroll = &mgr->scroll;
    if (ctx->list.count == 0) {
        scroll->cursorPos = 0;
        scroll->topPos = 0;
        return 0;
    } else {
        selected = nmNodeObject(ctx->list.cursor)->key[2] - 1;
        top = nmNodeObject(mgr->topNode)->key[2] - 1;
        span = ctx->list.count - 1;
        if (span >= 1) {
            scroll->cursorPos = (selected * 0xffff) / span;
        } else {
            scroll->cursorPos = 0;
        }
        total = ctx->list.count;
        span = nmCmdListGetVisibleCount(ctx);
        span = total - span;
        if (span >= 1) {
            scroll->topPos = (top * 0xffff) / span;
        } else {
            scroll->topPos = 0;
        }
    }
    return 0;
}
// FUN_003C6C50
NmNode* nmCmdListGetConfirmed(NmContext* ctx)
{
    if ((nmContextManager(ctx)->flags & NMCMD_FLAG_CONFIRMED) != 0) {
        return ctx->list.cursor;
    }
    return NULL;
}
// FUN_003C6C80
u32 nmCmdListIsCancelled(NmContext* ctx)
{
    return nmContextManager(ctx)->flags & NMCMD_FLAG_CANCELLED;
}
// FUN_003C6CA0
u32 nmCmdListWasPagedDown(NmContext* ctx)
{
    return nmContextManager(ctx)->flags & NMCMD_FLAG_PAGED_DOWN;
}
// FUN_003C6CC0
u32 nmCmdListWasPagedUp(NmContext* ctx)
{
    return nmContextManager(ctx)->flags & NMCMD_FLAG_PAGED_UP;
}
// FUN_003C6CE0
u32 nmCmdListGetMovedDown(NmContext* ctx)
{
    if ((nmContextManager(ctx)->flags & NMCMD_FLAG_MOVED_DOWN) != 0) {
        return (u32)ctx->list.cursor;
    }
    return 0;
}
// FUN_003C6D10
u32 nmCmdListGetMovedUp(NmContext* ctx)
{
    if ((nmContextManager(ctx)->flags & NMCMD_FLAG_MOVED_UP) != 0) {
        return (u32)ctx->list.cursor;
    }
    return 0;
}
// FUN_003C6D40
void nmCmdListSetPosition(NmContext* ctx, s32 x, s32 y)
{
    NmManager* mgr;

    mgr = ctx->work;
    mgr->drawX = x;
    mgr->drawY = y;
}
// FUN_003C6D60
u32 nmCmdListAddFlags(NmContext* ctx, u32 flags)
{
    nmContextManager(ctx)->flags |= flags;
    return 0;
}
// FUN_003C6D80
u32 nmCmdListGetStatus(NmContext* ctx)
{
    u32 flags;
    u32 result;

    result = 0;
    flags = nmContextManager(ctx)->flags;
    if ((flags & NMCMD_FLAG_INPUT_LOCKED) != 0) {
        result |= NMCMD_STATUS_INPUT_LOCKED;
    }
    if ((flags & NMCMD_FLAG_ACCEPTS_INPUT) != 0) {
        result |= NMCMD_STATUS_ACCEPTS_INPUT;
    }
    if ((flags & NMCMD_FLAG_SHOWN) != 0) {
        if ((flags & NMCMD_FLAG_FADING_OUT) != 0) {
            return result | NMCMD_DISPLAY_FADING_OUT;
        }
        if ((flags & NMCMD_FLAG_FADING_IN) != 0) {
            return result | NMCMD_DISPLAY_FADING_IN;
        }
        return result | NMCMD_DISPLAY_SHOWN;
    }
    return result | NMCMD_DISPLAY_HIDDEN;
}
// FUN_003C6E10
u32 nmCmdListGetDisplayState(NmContext* ctx)
{
    return nmCmdListGetStatus(ctx) & NMCMD_STATUS_DISPLAY_MASK;
}
// FUN_003C6EA0
void nmCmdListLockInput(NmContext* ctx)
{
    nmContextManager(ctx)->flags |= NMCMD_FLAG_INPUT_LOCKED;
}
// FUN_003C6EC0
void nmCmdListUnlockInput(NmContext* ctx)
{
    nmContextManager(ctx)->flags &= ~NMCMD_FLAG_INPUT_LOCKED;
}
// FUN_003C6EE0
void nmCmdListRequestOpen(NmContext* ctx)
{
    u32 flags;

    flags = nmContextManager(ctx)->flags;
    if ((flags & NMCMD_FLAG_SHOWN) == 0) {
        nmContextManager(ctx)->flags = flags | NMCMD_REQUEST_OPEN;
    }
}
// FUN_003C6F10
void nmCmdListRequestClose(NmContext* ctx)
{
    u32 flags;

    flags = nmContextManager(ctx)->flags;
    if (((flags & NMCMD_FLAG_SHOWN) != 0) && ((flags & NMCMD_FLAG_FADING_OUT) == 0)) {
        nmContextManager(ctx)->flags = flags | NMCMD_REQUEST_CLOSE;
    }
}
// Provisional name: run: called at list closes (9 calls: the Velvet Room lists and the police shop list at Circle), at flip 1257 in the same flip as fclCombineRootListClose; the function is void (the logged 'returns' are leftover eax); that the FINISH flag makes the update report 3 instead of 2 was not read
// FUN_003C6F50
void nmCmdListRequestCloseAndFinish(NmContext* ctx)
{
    NmManager* mgr;

    mgr = ctx->work;
    mgr->flags = mgr->flags | NMCMD_REQUEST_FINISH;
    mgr->flags |= NMCMD_REQUEST_CLOSE;
}
// FUN_003C6F80
u32 nmCmdListGetVisibleCount(NmContext* ctx)
{
    u32 count;
    u32 visible;

    count = ctx->list.count;
    visible = nmContextManager(ctx)->visibleRows;
    if ((s32)visible < (s32)count) {
        return visible;
    }
    return count;
}
/* measured: nmCmdListGetCursorRow nd 21 -> 0 with loop invariants enabled and propagation disabled;
 * loop invariants alone leave the cursor load in the loop preheader (nd 4). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
// FUN_003C6FB0
s32 nmCmdListGetCursorRow(NmContext* ctx)
{
    NmManager* mgr;
    NmNode* node;
    NmNode* top;
    s32 index;

    index = 0;
    mgr = ctx->work;
    node = ctx->list.cursor;
    top = mgr->topNode;
    if (top == NULL) {
        return index;
    }
    while (node && top != node) {
        node = node->prev;
        index++;
    }
    return index;
}
#pragma pop

// FUN_003C7000
void nmCmdListSortItems(NmContext* ctx, NmCompareFunc compare, s32 reserved)
{
    NmNode* node;
    s32 index;

    nmListSort(ctx, compare, reserved);
    index = 1;
    node = ctx->list.head;
    while (node != NULL) {
        nmNodeObject(node)->key[2] = index;
        node = node->next;
        index++;
    }
    nmContextManager(ctx)->topNode = ctx->list.head;
    nmCmdListUpdateScroll(ctx);
}
/* measured: nmQuatSlerp nd 132 -> 0 with scoped CSE disabled; keep the
 * retail dot products and the four component reloads separate. */
#pragma push
#pragma opt_common_subs off
// FUN_003C7070
void nmQuatSlerp(RtQuat* out, const RtQuat* first, const RtQuat* second, f32 weight)
{
    f32 inheritedComponent;
    f32 firstX = first->imag.x;
    f32 secondZ = second->imag.z;
    f32 zProduct = first->imag.z * secondZ;
    f32 vectorDot = zProduct + (firstX * second->imag.x + first->imag.y * second->imag.y);

    // Retail includes the Z contribution again at 003c70c8.
    f32 dot = zProduct + vectorDot;
    if (!(dot <= -0.95f) && dot < 0.95f) {
        f32 angle = acosf(dot);
        f32 firstScale = sinf(angle * (1.0f - weight));
        f32 secondScale = sinf(angle * weight);
        f32 divisor = sinf(angle);
        out->imag.x = (first->imag.x * firstScale + second->imag.x * secondScale) / divisor;
        out->imag.y = (first->imag.y * firstScale + second->imag.y * secondScale) / divisor;
        out->imag.z = (first->imag.z * firstScale + second->imag.z * secondScale) / divisor;
        out->real = (first->real * firstScale + second->real * secondScale) / divisor;
    } else {
        f32 firstScale = 1.0f - weight;
        f32 length;
        f32 y;
        f32 x;
        f32 z;
        f32 w;

        // The linear path at 003c71b4..003c71e4 consumes inherited f5 for
        // all four right-hand terms; neither predecessor writes it.
        out->imag.x = firstX * firstScale + inheritedComponent * weight;
        out->imag.y = first->imag.y * firstScale + inheritedComponent * weight;
        out->imag.z = first->imag.z * firstScale + inheritedComponent * weight;
        out->real = first->real * firstScale + inheritedComponent * weight;
        y = out->imag.y;
        x = out->imag.x;
        z = out->imag.z;
        w = out->real;
        length = __sqrt(w * w + (z * z + (x * x + y * y)), 0.0f);
        out->imag.x = x / length;
        out->imag.y /= length;
        out->imag.z /= length;
        out->real /= length;
    }
}
#pragma pop
// FUN_003C7270


void nmMesWindowInitCurrent(void)



{

  nmMesWindowInitRecord(&gFclMiscHandles[1]);

  return;

}
// FUN_003C72A0
void nmMesWindowInitRecord(NmMesWindow* record)

{

  if (record != 0) {

    record->handle = 0xffffffff;

    record->openState = NMMESWIN_CLOSED;

    record->paused = 0;

    record->pendingChoiceRecord = 0xffffffff;

    record->defaultChoice = 1;

    record->choice = 1;

  }

  return;

}
// FUN_003C72D0
u8 nmMesWindowOpenCurrent(BmdHeader* message)
{
    s32* command;

    // Retail tests the window object's address before poking its fields.
    if (&gFclMiscHandles[1] != NULL)
    {
        gFclMiscHandles[1].handle = -1;
        gFclMiscHandles[1].openState = NMMESWIN_CLOSED;
        gFclMiscHandles[1].paused = 0;
        gFclMiscHandles[1].pendingChoiceRecord = -1;
        gFclMiscHandles[1].defaultChoice = 1;
        gFclMiscHandles[1].choice = 1;
    }
    command = (s32*)nmMesWindowGetCurrent();
    if (*command < 0)
    {
        *command = itfMesMngInitialize(message);
        nmMesWindowSetTypeByMode(command, 0);
        return 1;
    }
    return 0;
}
// FUN_003C7390
void nmMesWindowSetCurrentMesFlags(u32 flags)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL)
        return;
    if (win->handle < 0)
        return;
    itfMesMngSetFlagBits(win->handle, flags);
}
// FUN_003C73E0
void nmMesWindowClearCurrentMesFlags(u32 flags)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL)
        return;
    if (win->handle < 0)
        return;
    itfMesMngClearFlagBits(win->handle, flags);
}
extern u32 itfMesMngRequestMessage(s32 handleIndex, s32 recordIndex, u16 textIndex);

// FUN_003C7430
u32 nmMesWindowRequestCurrentMessage(s32 recordIndex)
{
    u32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        result = 0;
    } else {
        if (win->handle < 0) {
            result = 0;
        } else {
            itfMesMngApplyWindowPreset(win->handle, ITF_MES_WINDOW_DIALOG);
            itfMesMngSetFlagBits(win->handle, ITF_MES_OPEN_WITH_MESSAGE);
            itfMesMngRequestMessage(win->handle, recordIndex, 0);
            itfMesMngSetChoiceState(win->handle, -1);
            result = 1;
            win->openState = NMMESWIN_PRINTING;
        }
    }
    return result;
}
// FUN_003C74E0
u32 nmMesWindowQueueCurrentChoice(s32 string)
{
    u8 anim;
    u32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        result = 0;
    } else {
        if (win->handle < 0) {
            result = 0;
        } else {
            win->pendingChoiceRecord = string;
            anim = nmMesWindowGetCurrentCursor();
            win->choice = anim;
            result = 1;
        }
    }
    return result;
}
// FUN_003C7560
void nmMesWindowSetCurrentDefaultChoice(u8 flag)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL)
        return;
    if (win->handle < 0)
        return;
    win->defaultChoice = flag;
}
// FUN_003C75B0
u32 nmMesWindowGetCurrentCursor(void)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        return -1;
    }
    if (win->handle < 0) {
        return -1;
    }
    return itfMesMngGetChoiceCursor(win->handle);
}
// FUN_003C7610
s32 nmMesWindowGetCurrentChoice(void)
{
    s32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        result = 1;
    } else {
        result = win->choice;
    }
    return result;
}
// FUN_003C7650
u32 nmMesWindowCloseCurrent(s32 release)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        return 0;
    }
    if (win->handle < 0) {
        return 0;
    }
    itfMesMngSetRowState(win->handle, 0);
    if (release != 0) {
        itfMesMngCloseWindow(win->handle);
    }
    itfMesMngReleaseRowText(win->handle, 0);
    nmMesWindowSetCurrentRunning(1);
    win->openState = NMMESWIN_CLOSED;
    return 1;
}
// FUN_003C7700
u32 nmMesWindowReleaseCurrent(void)
{
    u32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        result = 0;
    } else {
        if (win->handle < 0) {
            result = 0;
        } else {
            itfMesMngSetRowState(win->handle, 0);
            itfMesMngCloseWindow(win->handle);
            itfMesMngReleaseRowText(win->handle, 0);
            nmMesWindowSetCurrentRunning(1);
            win->openState = NMMESWIN_CLOSED;
            result = 1;
        }
    }
    return result;
}
// FUN_003C77A0
u32 fclDestroyMessage(void)
{
    u32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    printf("[%s:%d]", gFclMiscSourceFile, 0x158);
    printf("fclDestroyMessage\n");
    H_Dbprt_FmtLog("fclDestroyMessage\n");
    if (win == NULL) {
        result = 0;
    } else {
        if (win->handle >= 0) {
            FUN_003a3060(win->handle);
            win->handle = -1;
            win->openState = NMMESWIN_CLOSED;
            win->paused = 0;
        }
        fclBankManagerCloseAllAndFlush();
        result = 1;
    }
    return result;
}
// FUN_003C7850
s32 nmMesWindowCurrentOpenState(void)
{
    s32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        result = 0;
    } else {
        if (win->handle < 0) {
            result = 0;
        } else {
            if (win->paused != 0 && win->openState == NMMESWIN_PRINTED) {
                result = 0;
            } else {
                result = win->openState;
            }
        }
    }
    return result;
}
// FUN_003C78D0
u32 nmMesWindowLatchChoice(void)
{
    u32 result;
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win == NULL) {
        result = 0;
    } else if (win->handle < 0) {
        result = 0;
    } else {
        if (itfMesMngGetChoiceState(win->handle) < 0) {
            result = 0;
        } else {
            win->choice = nmMesWindowGetCurrentCursor();
            result = 1;
        }
    }
    return result;
}
/* Per-frame state machine of the current message window: waits for the message, opens the queued choice and waits
 * for its answer, then closes it (freeing the window when `release` is set). */
// FUN_003C7990
void nmMesWindowUpdateCurrent(s32 release)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win != NULL && win->handle >= 0) {
        switch (win->openState) {
        case NMMESWIN_CLOSED:
            return;
        case NMMESWIN_PRINTING:
            if (itfMesMngGetRowState(win->handle) < 0) {
                win->openState = NMMESWIN_PRINTED;
            }
            break;
        case NMMESWIN_PRINTED:
            if (win->pendingChoiceRecord >= 0) {
                itfMesMngSetChoiceCursor(win->handle, win->defaultChoice);
                itfMesMngOpenChoice(win->handle, win->pendingChoiceRecord);
                win->pendingChoiceRecord = -1;
            }
            if (win->paused == 0) {
                if (nmMesWindowLatchChoice() == 0) {
                    win->openState = NMMESWIN_CLOSING;
                }
            }
            break;
        case NMMESWIN_CLOSING:
            nmMesWindowCloseCurrent(release);
            break;
        default:
            break;
        }
    }
}
// FUN_003C7B90


void nmMesWindowUpdateCurrentAndRelease(void)



{

  nmMesWindowUpdateCurrent(1);

  return;

}
// FUN_003C7BC0
void nmMesWindowSetCurrentString(s32 slot, const void* text)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win != NULL) {
        itfMesMngSetVariableText(win->handle, slot, text);
    }
}
// FUN_003C7C20
void nmMesWindowSetCurrentValue(s32 slot, s32 value, s32 format)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win != NULL) {
        itfMesMngSetVariable(win->handle, slot, value, format);
    }
}
// FUN_003C7C90
void nmMesWindowSetCurrentRunning(s32 running)
{
    NmMesWindow* win;

    win = nmMesWindowGetCurrent();
    if (win != NULL) {
        if (running != 0) {
            itfMesMngClearFlagBits(win->handle, ITF_MES_AUTO_END);
            itfMesMngClearFlagBits(win->handle, ITF_MES_NO_MARKER);
            win->paused = 0;
            itfMesMngSetRowState(win->handle, 1);
            win->openState = NMMESWIN_PRINTING;
        } else {
            itfMesMngSetFlagBits(win->handle, ITF_MES_AUTO_END);
            itfMesMngSetFlagBits(win->handle, ITF_MES_NO_MARKER);
            win->paused = 1;
        }
    }
}
// FUN_003C7D50
NmMesWindow* nmMesWindowGetCurrent(void)
{
    return &gFclMiscHandles[1];
}
// FUN_003C7D60


u32 nmMesWindowGetHandle(s32 index)
{
  return sNmItemMessageHandles[index];
}
// FUN_003C7D80


void nmMesWindowInstallHandle(s32 index, struct BmdHeader *message)
{
  u32 value;

  value = itfMesMngInitialize(message);

  sNmItemMessageHandles[index] = value;
}

// FUN_003C7DD0
void nmMesWindowReleaseHandle(int index)
{
  s32 handle;

  handle = sNmItemMessageHandles[index];
  if (handle >= 0) {
    FUN_003a3060(handle);
    sNmItemMessageHandles[index] = -1;
  }
}
// FUN_003C7E20


void nmHelpMessageDraw(s32 x, s32 y, f32 scale, u32 color, u32 style, u32 effect, u32 category, u32 item)
{
  nmHelpMessageDrawWithFlags(x, y, scale, color, style, effect, 1, category, item);
}
/* measured: nmHelpMessageDrawWithFlags nd 64 -> 0 with scoped propagation/lifetimes; retain
 * item-ID materialization before both format lookups and arm-local records. */
#pragma push
#pragma opt_propagation off
#pragma opt_lifetimes on
/* Help category 0 (NM_HELP_ITEM): ids >= 5000 use itemTables[5], otherwise datGetItemCategory selects the
 * entry. Item category 4 maps to sNmItemMessageHandles[5], the datItemHelp.bmd bank loaded by
 * datLoadHelpAndItemTables, not necessarily handle 5. Item 4001 selects record 1. The check rejects only
 * count < index, so index == count passes. style/effect are font slot/palette (shop callers pass 1/5;
 * itfMesMngDrawRecordText maps effect 10 to palette 5 at 85% alpha). itfMesRecordFixup relocates a BMD
 * once in place, relative to its entries at +0x20. */
// FUN_003C7E50
u32 nmHelpMessageDrawWithFlags(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 category, s32 item)
{
    s32 itemTables[6] = {0, 1, 2, 3, 5, 6};
    s32 categoryTables[9] = {0, 0, 0, 7, 9, 10, 8, 11, 12};
    s32 tableIndex;
    s32 handle;
    s32 record;
    u32 effectCount;

    /* Packed item/effect IDs and equipment slots both draw a second
     * message for the effect. The other categories draw only one. */
    switch (category) {
    case 0:
        if (item >= 5000) {
            tableIndex = 5;
        } else {
            tableIndex = datGetItemCategory(item);
        }
        tableIndex = itemTables[tableIndex];
        item = datGetItemIndexInCategory(item);
        break;
    case 1: {
        s32 itemId = (u16)item;
        /* The upper half holds the effect index in this format. */
        s32 itemClass = datGetItemCategory(itemId);
        s32 index = itemTables[itemClass];
        handle = sNmItemMessageHandles[index];
        record = datGetItemIndexInCategory(itemId);
        if (itfMesMngGetRecordCount(handle) < (u32)record) {
            return 0;
        }
        item >>= 16;
        if (itfMesMngGetRecordCount(sNmItemMessageHandles[4]) < (u32)item) {
            return 0;
        }
        itfMesMngDrawRecordTextPair(x, y, scale, color, style, effect, 1, handle, record, sNmItemMessageHandles[4], item);
        return 0;
    }
    case 2: {
        s32 itemId = (u16)datGetEquipmentId(PC_HERO, item);
        s32 itemClass = datGetItemCategory(itemId);
        s32 index = itemTables[itemClass];
        handle = sNmItemMessageHandles[index];
        record = datGetItemIndexInCategory(itemId);
        if (itfMesMngGetRecordCount(handle) < (u32)record) {
            return 0;
        }
        effectCount = itfMesMngGetRecordCount(sNmItemMessageHandles[4]);
        if (effectCount < datGetEquipmentEffect(PC_HERO, item)) {
            return 0;
        }
        itfMesMngDrawRecordTextPair(x, y, scale, color, style, effect, 1, handle, record, sNmItemMessageHandles[4], datGetEquipmentEffect(PC_HERO, item));
        return 0;
    }
    default:
        tableIndex = categoryTables[category];
        break;
    }
    handle = sNmItemMessageHandles[tableIndex];
    if (itfMesMngGetRecordCount(handle) < (u32)item) {
        return 0;
    }
    itfMesMngDrawRecordText(x, y, scale, color, style, effect, flags, handle, item);
    return 0;
}
#pragma pop
// FUN_003C8230
u32 nmMesWindowSetTypeByMode(s32* handle, s32 mode)
{
    switch (mode) {
    case 0:
        itfMesMngApplyWindowPreset(*handle, ITF_MES_WINDOW_DIALOG);
        break;
    case 1:
        itfMesMngApplyWindowPreset(*handle, ITF_MES_WINDOW_ASSIST);
        break;
    case 2:
        itfMesMngApplyWindowPreset(*handle, ITF_MES_WINDOW_POPUP);
        break;
    case 3:
        itfMesMngApplyWindowPreset(*handle, ITF_MES_WINDOW_FRAMELESS);
        break;
    }
    return 0;
}
// Provisional name: role read from the body and callers (Applies the current message window's preset from a mode 0..3 (4 ...), never ran in the traced routes
// FUN_003C82E0
u32 nmMesWindowSetCurrentTypeByMode(s32 mode)
{
    NmMesWindow* win;

    win = &gFclMiscHandles[1];
    if (win == NULL) {
        return 0;
    }
    switch (mode) {
    case 0:
        itfMesMngApplyWindowPreset(win->handle, ITF_MES_WINDOW_DIALOG);
        break;
    case 1:
        itfMesMngApplyWindowPreset(win->handle, ITF_MES_WINDOW_ASSIST);
        break;
    case 2:
        itfMesMngApplyWindowPreset(win->handle, ITF_MES_WINDOW_POPUP);
        break;
    case 3:
        itfMesMngApplyWindowPreset(win->handle, ITF_MES_WINDOW_FRAMELESS);
        break;
    }
    return 0;
}
// Provisional name: role read from the body and callers (Returns non-zero when the current message window's flags 0x3300 are ...), never ran in the traced routes
// FUN_003C83B0
u32 nmMesWindowCurrentHasOpenFrame(void)
{
    NmMesWindow* win;
    u32 status;

    win = &gFclMiscHandles[1];
    if (win == NULL) {
        return 0;
    }
    status = itfMesMngGetFlags(win->handle);
    return (status & (ITF_MES_LABEL_PHASE_MASK | ITF_MES_FRAME_PHASE_MASK)) != 0;
}

#include "libc.h"
#include "h_dbprt.h"
#include "g_flags.h"
#include "Event/Fcl/fclCombineIds.h"
#include "Event/Fcl/fclRound2Ids.h"












#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))


#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */


s32 fclBankManagerCloseSameSide(FclBankSlot* slot);
void H_Chrdsp_Release(s16 index);


/* Region call-cast macros */

/* Removing this loses fclBankManagerUpdateTask (MATCH nd0 -> MISMATCH nd56) - measured W161. */


/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

extern const NmNodeDesc sFclCombineLoadNodeDesc;
extern f32 cosf(f32);
extern f32 sinf(f32);











void* nmSeqNodeGetWork(NmNode* node);
void* nmSeqGetExtra();

void nmCmdListRequestCloseAndFinish(NmContext* ctx);


u32 nmSeqUpdate(NmContext* ctx);

void fclDestroyMessage(void);
NmNode* nmSeqCreateNode(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 delayFrames, u16 lingerFrames);
void** nmSeqNodeGetWorkSlot(NmNode* node);
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
NmNode* nmListCursorToTail(NmContext* ctx, NmList* list);
u32 nmListSetCursor(NmContext* ctx, NmList* list, NmNode* cursor);
void nmCmdListRequestCloseAndFinish(NmContext* ctx);




void nmMesWindowUpdateCurrentWithFrameClose(void);







                                                  /* size = 0x2E70 */

// FUN_003cf120
FclBankTable* fclBankManagerCreate(void)
{
    gFclBankManager = nmListAllocContext(0x40, 0, 0, 0);
    return fclBankTable(gFclBankManager);
}

/* measured: 003cf160 nd 26 -> 0 with peephole off */
#pragma push
#pragma peephole off
// FUN_003CF160
s16 fclBankManagerRequestBust(s32 id, s32 mask)
{
    u32 lo;
    u32 mid;
    u32 hi;

    printf(gFclBankAssertFormat, "fclBankManager.c", 0x66);
    lo = (u32)id & 0xff;
    mid = ((u32)id & 0xff00) >> 8;
    hi = ((u32)id & 0xffff0000) >> 0x10;
    printf((char*)"%x:%d:%d:%d\n", id, hi, mid, lo);
    H_Dbprt_FmtLog("%x:%d:%d:%d\n", id, hi, mid, lo);
    return fclBankManagerRequest(id, mask) != NULL;
}
#pragma pop
#pragma peephole reset

#pragma push
#pragma opt_propagation off
/* Sets state bits (mask & 0xff00) on the bank slot that holds a packed bust id.
 * Debug-prints the id split as owner / bustFileGroup / variant, finds the slot with fclBankManagerFindBank and ORs the bits
 * into its flags; returns 1 on a hit (prints 'Bank Hit[index]'), 0 when no slot holds the id. */
// FUN_003cf240
s32 fclBankManagerSetState(s32 id, s32 mask)
{
    FclBankTable* table;
    s16 index;
    s16 flagMask;
    u32 lo;
    u32 mid;
    u32 hi;

    printf(gFclBankAssertFormat, "fclBankManager.c", 0x7e);
    lo = (u32)id & 0xff;
    mid = ((u32)id & 0xff00) >> 8;
    hi = ((u32)id & 0xffff0000) >> 0x10;
    printf((char*)"%d:%d:%d:%d\n", id, hi, mid, lo);
    H_Dbprt_FmtLog("%d:%d:%d:%d\n", id, hi, mid, lo);
    index = fclBankManagerFindBank(id);
    if (index != -1) {
        table = fclBankTable(gFclBankManager);
        flagMask = mask & 0xff00;
        table->slots[index].flags |= flagMask;
        printf(gFclBankAssertFormat, "fclBankManager.c", 0x83);
        printf((char*)"fclBankManagerSetState:Bank Hit[%d]!!!\n", index);
        H_Dbprt_FmtLog("fclBankManagerSetState:Bank Hit[%d]!!!\n", index);
        return 1;
    }
    return 0;
}
#pragma pop

// FUN_003cf3a0
s32 fclBankManagerGetShownInfo(s32 wantAlt)
{
    FclBankSlot* slot;
    s32 i;
    s16 flags;

    slot = fclBankTable(gFclBankManager)->slots;
    i = 0;
    while (i < 3) {
        flags = slot->flags;
        if ((flags & FCL_BANK_USED) != 0 && (flags & FCL_BANK_SHOWN) != 0) {
            if (wantAlt != 0 && (flags & FCL_BANK_CHANNEL1) != 0) {
                return slot->info;
            }
            if (wantAlt == 0 && (flags & FCL_BANK_CHANNEL1) == 0) {
                return slot->info;
            }
        }
        slot++;
        i++;
    }
    return 0;
}

/* Ask all busts to close and drop the queued requests.
 * For every used slot sets 0x400 (CLOSE) when the slot is shown (0x008) or load-pending (0x002) (SLUS 3cf478-494 tests 8 or 2; not 'opening'), and 0x800 (END) when story flag 0x1419 (FLG_EVENT_PLAYING) is clear, i.e. outside event playback; then immediately flushes every queued
 * request node. The close and end bits are only requests: the update task acts on them later ('CLOSE' / 'END' debug strings), so displayed busts are
 * not destroyed synchronously here. */
// FUN_003cf440
void fclBankManagerCloseAllAndFlush(void)
{
    s16 flags;
    s32 i;
    NmNode* next;
    NmNode* node;
    FclBankSlot* slot;

    slot = fclBankTable(gFclBankManager)->slots;
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & FCL_BANK_USED) != 0) {
            if ((flags & FCL_BANK_SHOWN) != 0 || (flags & FCL_BANK_PENDING) != 0) {
                slot->flags |= FCL_BANK_CLOSE;
            }
            if (datGetFlag(FLG_EVENT_PLAYING) == 0) {
                slot->flags |= FCL_BANK_END;
            }
        }
        slot++;
    }
    node = gFclBankManager->list.head;
    while (node != 0) {
        next = node->next;
        nmListRemoveAndFreeNode(gFclBankManager, &gFclBankManager->list, node);
        node = next;
    }
}

// FUN_003cf520
void fclBankManagerRequestCloseAll(void)
{
    s32 i;
    FclBankSlot* slot;
    s16 flags;

    slot = fclBankTable(gFclBankManager)->slots;
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & FCL_BANK_USED) != 0) {
            if ((flags & FCL_BANK_SHOWN) != 0 || (flags & FCL_BANK_PENDING) != 0) {
                slot->flags |= FCL_BANK_CLOSE;
            }
            if (datGetFlag(FLG_EVENT_PLAYING) == 0) {
                slot->flags |= FCL_BANK_END;
            }
        }
        slot++;
    }
}

// FUN_003cf5d0
void fclBankManagerEndHidden(void)
{
    s32 i;
    FclBankSlot* slot;
    s16 flags;

    slot = fclBankTable(gFclBankManager)->slots;
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & FCL_BANK_USED) != 0 && (flags & FCL_BANK_SHOWN) == 0) {
            slot->flags = flags | FCL_BANK_END;
        }
        slot++;
    }
}

/* True while the bank manager still has busts loading or fading.
 * 1 when the request queue is non-empty or any used slot is waiting (flag 2) or fading (0x10); else 0. */
// FUN_003cf630
s32 fclBankManagerIsBusy(void)
{
    s32 i;
    FclBankSlot* slot;
    s16 flags;

    slot = fclBankTable(gFclBankManager)->slots;
    if (gFclBankManager->list.head != 0) {
        return 1;
    }
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & FCL_BANK_USED) != 0 && ((flags & FCL_BANK_PENDING) != 0 || (flags & 0x10) != 0)) {
            return 1;
        }
        slot++;
    }
    return 0;
}
static inline s16 fclBankFindUnusedSlot(FclBankTable *table)
{
    s32 i;
    FclBankSlot *slot = table->slots;
    for (i = 0; i < 3; i++) {
        if ((slot->flags & FCL_BANK_USED) == 0) {
            return i;
        }
        slot++;
    }
    return -1;
}

static inline s16 fclBankFindEvictableSlot(FclBankTable *table)
{
    s32 i;
    FclBankSlot *slot = table->slots;
    for (i = 0; i < 3; i++) {
        s16 flags = slot->flags;
        if ((flags & FCL_BANK_USED) != 0 && (flags & FCL_BANK_PENDING) == 0 && (flags & FCL_BANK_SHOWN) == 0) {
            return i;
        }
        slot++;
    }
    return -1;
}

/* measured: 003CF6C0 nd 87 -> 0; keep the packed portrait fields staged before the index. */
#pragma push
#pragma opt_propagation off
/* Assign a queued bust request to a bank slot and start its load; -1 when no slot is free.
 * Picks an unused slot (fclBankFindUnusedSlot) or an evictable one, copies the request node's info/flags into it and
 * calls H_Chrdsp_RequestBust(slot, owner = info>>16, bustFileGroup, variant), then marks the slot used and pending (flags 1
 * and 2) and releases the request node. */
// FUN_003CF6C0
s16 fclBankManagerAllocBank(NmNode *node)
{
    FclBankTable *table = fclBankTable(gFclBankManager);
    FclBankSlot *slot;
    FclBankSlot *request;
    s16 index;

    index = fclBankFindUnusedSlot(table);
    if (index == -1) {
        index = fclBankFindEvictableSlot(table);
    }
    printf(gFclBankAssertFormat, "fclBankManager.c", 0x167);
    printf(sBankNoFmt, index);
    H_Dbprt_FmtLog(sBankNoFmt, index);
    if (index == -1) {
        return -1;
    }
    table = fclBankTable(gFclBankManager);
    request = node->obj;
    slot = &table->slots[index];
    slot->info = request->info;
    slot->flags = request->flags;
    slot->id = index;
    {
        u32 info = slot->info;
        s16 owner = (info & 0xffff0000) >> 16;
        s16 bustFileGroup = (info & 0xff00) >> 8;
        s16 variant = info & 0xff;
        s16 portraitIndex = slot->id;
        H_Chrdsp_RequestBust(portraitIndex, owner, bustFileGroup, variant);
    }
    H_Chrdsp_SetDrawMiddleLayer(slot->id, 1);
    H_Chrdsp_SetDrawTopLayer(slot->id, 0);
    slot->flags |= FCL_BANK_USED;
    slot->flags |= FCL_BANK_PENDING;
    nmListRemoveAndFreeNode(gFclBankManager, &gFclBankManager->list, node);
    return index;
}
#pragma opt_propagation reset
#pragma pop

static inline s16 fclBankFindSlot(FclBankTable* table, s32 id)
{
    s32 i;
    FclBankSlot* entry = table->slots;

    for (i = 0; i < 3; i++) {
        if ((entry->flags & FCL_BANK_USED) != 0 && entry->info == id) {
            return (s16)i;
        }
        entry++;
    }
    return -1;
}

// FUN_003cf8f0
s16 fclBankManagerFindBank(s32 id)
{
    return fclBankFindSlot(fclBankTable(gFclBankManager), id);
}
// FUN_003CF960
NmNode* fclBankManagerRequest(s32 id, s32 mask)
{
    FclBankTable* table = fclBankTable(gFclBankManager);
    s16 index = fclBankFindSlot(table, id);

    if (index != -1) {
        s16 flags;
        flags = (u8)table->slots[index].flags;
        table->slots[index].flags = flags;
        table->slots[index].flags |= (s16)(mask & 0xff00);
        printf(gFclBankAssertFormat, "fclBankManager.c", 0x1b6);
        printf((char*)"fclBankManagerRequest:Bank Hit[%d]!!!\n", index);
        H_Dbprt_FmtLog("fclBankManagerRequest:Bank Hit[%d]!!!\n", index);
        return NULL;
    } else {
        NmNode* node = nmListAppendNewNode(gFclBankManager, 0, sizeof(FclBankSlot));
        FclBankSlot* slot = node->obj;
        s16 incoming = mask;
        slot->info = id;
        slot->flags = (incoming & 0xff00) | FCL_BANK_USED | FCL_BANK_PENDING;
        return node;
    }
}
// FUN_003cfac0
s32 fclBankManagerCloseSameSide(FclBankSlot* target)
{
    FclBankSlot* slot;
    s32 result;
    s32 i;
    s16 flags;

    result = 1;
    slot = fclBankTable(gFclBankManager)->slots;
    for (i = 0; i < 3; i++) {
        if (slot != target) {
            flags = slot->flags;
            if ((flags & FCL_BANK_USED) != 0 && (flags & FCL_BANK_SHOWN) != 0 && (flags & FCL_BANK_CHANNEL1) == (target->flags & FCL_BANK_CHANNEL1)) {
                slot->flags = flags | FCL_BANK_CLOSE;
                if ((slot->flags & FCL_BANK_READY) == 0) {
                    result = 0;
                }
            }
        }
        slot++;
    }
    return result;
}
// FUN_003CFB50
void fclBankManagerUpdateSlots(void)
{
    FclBankSlot *slot = fclBankTable(gFclBankManager)->slots;
    s32 i;

    for (i = 0; i < 3; i++) {
        if ((slot->flags & FCL_BANK_USED) != 0) {
            u16 state = slot->state;
            switch (state) {
            case 0:
                break;
            case 1:
                slot->state = 2;
                slot->flags |= FCL_BANK_SHOWN;
                slot->flags |= FCL_BANK_FADING;
                slot->flags &= ~FCL_BANK_READY;
                slot->fadeFrame = 0;
                /* fall through */
            case FCL_BANK_STATE_FADE_IN: {
                s16 flags;
                s32 x;

                ++slot->fadeFrame;
                flags = slot->flags;
                if ((flags & FCL_BANK_SHARED_OWNER) != 0) {
                    if ((flags & FCL_BANK_CHANNEL1) != 0) {
                        x = -126;
                    } else {
                        x = 256;
                    }
                } else if ((flags & FCL_BANK_CHANNEL1) != 0) {
                    x = slot->fadeFrame * 32 / 5 - 158;
                } else {
                    x = 288 - slot->fadeFrame * 32 / 5;
                }
                {
                    RwV2d position = {(f32)x};
                    H_Chrdsp_SetPosition(slot->id, position);
                }
                H_Chrdsp_SetAlpha(slot->id, slot->fadeFrame * 255 / 5);
                H_Chrdsp_StartDraw(slot->id, 0);
                if (slot->fadeFrame >= 5) {
                    slot->fadeFrame = 0;
                    slot->flags |= FCL_BANK_READY;
                    slot->flags &= ~0x10;
                    slot->state = 3;
                }
                break;
            }
            case FCL_BANK_STATE_SHOWN:
                H_Chrdsp_StartDraw(slot->id, 0);
                break;
            case FCL_BANK_STATE_START_FADE_OUT:
                slot->state = 5;
                slot->flags |= FCL_BANK_FADING;
                slot->flags &= ~FCL_BANK_READY;
                slot->fadeFrame = 0;
                /* fall through */
            case FCL_BANK_STATE_FADE_OUT: {
                s16 frame = ++slot->fadeFrame;
                H_Chrdsp_SetAlpha(slot->id, 255 - frame * 255 / 5);
                H_Chrdsp_StartDraw(slot->id, 0);
                if (slot->fadeFrame >= 5) {
                    slot->fadeFrame = 0;
                    slot->flags &= ~FCL_BANK_SHOWN;
                    slot->flags |= FCL_BANK_READY;
                    slot->flags &= ~0x10;
                    slot->state = 0;
                }
                break;
            }
            }
        }
        slot++;
    }
}

// Another finished slot of the same kind with the same owner. Retail inlines this loop into fclBankManagerUpdateTask.
static inline s32 FclBankSlotSharesOwner(FclBankSlot* slot)
{
    FclBankSlot* other;
    s32 j;

    other = fclBankTable(gFclBankManager)->slots;
    for (j = 0; j < 3; j++) {
        if (other != slot && (other->flags & FCL_BANK_USED) != 0 && (other->flags & FCL_BANK_SHOWN) != 0
            && (other->flags & FCL_BANK_CHANNEL1) == (slot->flags & FCL_BANK_CHANNEL1)
            && (other->info & 0xffff0000) >> 16 == (slot->info & 0xffff0000) >> 16) {
            return 1;
        }
        other++;
    }
    return 0;
}

/* Per-flip update of the character-display bank manager: walks the bank request list ('No Bank!!!' when one has no
 * slot), then steps each of the 3 bank slots through request -> OPEN -> CLOSE -> END / KILL, releasing the H_Chrdsp
 * bank at the end. */
// FUN_003CFE50
#pragma opt_loop_invariants on /* measured W161: without it nd 0 -> 56 */
void* fclBankManagerUpdateTask(KwlnTask* task)
{
    FclBankSlot* slot;
    FclBankTable* table;
    NmNode* node;
    NmNode* next;
    s32 i;

    K_ASSERT(gFclBankManager != 0, 0x270);
    table = fclBankTable(gFclBankManager);
    for (node = gFclBankManager->list.head; node != 0; node = next) {
        next = node->next;
        if (fclBankManagerAllocBank(node) == -1) {
            printf(gFclBankAssertFormat, "fclBankManager.c", 0x279);
            printf("No Bank!!!\n");
            H_Dbprt_FmtLog("No Bank!!!\n");
            break;
        }
    }
    slot = table->slots;
    for (i = 0; i < 3; i++) {
        if ((slot->flags & FCL_BANK_USED) != 0) {
            if ((slot->flags & FCL_BANK_PENDING) != 0 && H_Chrdsp_IsLoaded(i) != 0) {
                slot->flags &= ~FCL_BANK_PENDING;
                slot->flags |= FCL_BANK_READY;
                if ((slot->flags & FCL_BANK_CLOSE) != 0) {
                    slot->flags &= ~0x200;
                    slot->flags &= ~FCL_BANK_CLOSE;
                }
            }
            if ((slot->flags & FCL_BANK_PENDING) == 0 && (slot->flags & FCL_BANK_READY) != 0) {
                if ((slot->flags & FCL_BANK_OPEN) != 0) {
                    if ((slot->flags & FCL_BANK_SHOWN) != 0) {
                        slot->flags &= ~0x200;
                    } else if (fclBankManagerCloseSameSide(slot) != 0) {
                        printf(gFclBankAssertFormat, "fclBankManager.c", 0x298);
                        printf("OPEN\n");
                        H_Dbprt_FmtLog("OPEN\n");
                        slot->flags &= ~0x200;
                        slot->flags &= ~FCL_BANK_READY;
                        slot->state = 1;
                        if (FclBankSlotSharesOwner(slot)) {
                            slot->flags |= FCL_BANK_SHARED_OWNER;
                        }
                    }
                } else if ((slot->flags & FCL_BANK_CLOSE) != 0) {
                    printf(gFclBankAssertFormat, "fclBankManager.c", 0x2a3);
                    printf("CLOSE\n");
                    H_Dbprt_FmtLog("CLOSE\n");
                    slot->flags &= ~FCL_BANK_CLOSE;
                    if ((slot->flags & FCL_BANK_SHOWN) != 0) {
                        slot->flags &= ~FCL_BANK_READY;
                        slot->state = 4;
                    }
                } else if ((slot->flags & FCL_BANK_END) != 0) {
                    if ((slot->flags & FCL_BANK_SHOWN) != 0) {
                        slot->flags |= FCL_BANK_CLOSE;
                    } else {
                        printf(gFclBankAssertFormat, "fclBankManager.c", 0x2b2);
                        printf("END\n");
                        H_Dbprt_FmtLog("END\n");
                        slot->flags &= ~FCL_BANK_END;
                        slot->flags &= ~FCL_BANK_READY;
                        slot->flags &= ~FCL_BANK_USED;
                        H_Chrdsp_Release(slot->id);
                    }
                } else if ((slot->flags & FCL_BANK_KILL) != 0) {
                    printf(gFclBankAssertFormat, "fclBankManager.c", 0x2bb);
                    printf("KILL\n");
                    H_Dbprt_FmtLog("KILL\n");
                    slot->flags &= ~0x1000;
                    slot->flags &= ~FCL_BANK_READY;
                    slot->flags &= ~FCL_BANK_USED;
                    H_Chrdsp_Release(slot->id);
                }
            }
        }
        slot++;
    }
    fclBankManagerUpdateSlots();
    return NULL;
}
#pragma opt_loop_invariants off

// FUN_003d02e0
NmContext* fclCombineGetContext(void)
{
    return gFclCombineContext;
}

// FUN_003d02f0
void fclCombineStart(void)
{
    fclCombineCreateTasks();
}

// FUN_003D0310
void fclCombineCreateTasks(void)
{
    FclCombineMain* work;
    KwlnTask *child;

    work = fclCombineCreateContext();
    child = kwlnTaskCreate(0, "fclCombine", KWLN_PRIO_GAME_ROOT_BASE, fclCombineUpdateTask, 0, 0);
    work->mainTask = child;
    child = kwlnTaskCreate(child, "fclCombineDraw", KWLN_PRIO_ETC_DRAW_MINUS_9, fclCombineUpdateDrawTask, 0, 0);
    kwlnTaskCreate(child, "fclCombineDraw2", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, fclCombineUpdateDraw2Task, 0, 0);
}

/* Removing this loses fclCombineUpdateTask (MATCH nd0 -> MISMATCH nd19) - measured W161.
 * The scheduler's task argument is unused and stays unprototyped: a named formal grows the -O0 frame from 0x10 to 0x20 (measured nd2). */
#pragma optimization_level 0
// FUN_003d03c0
void* fclCombineUpdateTask()
{
    if (fclCombineUpdateContext() != 0) {
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma optimization_level 2

// FUN_003d0400
void* fclCombineUpdateDrawTask(KwlnTask* task)
{
    FclCombineMain *work;

    work = nmSeqGetExtra(gFclCombineContext);
    fclCombineDrawContext();
    work->flags |= FCL_COMBINE_MAIN_DRAW_FRONT;
    fclPanelStreamForEach(work->panelStream, fclCombineDrawScreenPanel, 0);
    work->flags &= ~FCL_COMBINE_MAIN_DRAW_FRONT;
    return KWLNTASK_CONTINUE;
}

// FUN_003D0470
void* fclCombineUpdateDraw2Task(KwlnTask* task)
{
    FclCombineMain* work;

    work = nmSeqGetExtra(gFclCombineContext);
    fclPanelStreamForEach(work->panelStream, fclCombineDrawScreenPanel, 0);
    return KWLNTASK_CONTINUE;
}

// FUN_003d04b0
s32 fclCombineScriptWaitCheck(void)
{
    return fclCombineIsActive();
}

// FUN_003D04D0
FclCombineMain* fclCombineCreateContext(void)
{
    FclCombineMain* work;

    if (gFclCombineContext != 0) {
        return NULL;
    }
    gFclCombineContext = nmSeqAllocContext(fclCombineUpdateSequence, sizeof(FclCombineMain));
    work = nmSeqGetExtra(gFclCombineContext);
    work->state = FCL_COMBINE_STATE_INIT;
    work->panelStream = fclPanelStreamCreate(work);
    fclCombineFillStockSlots(work->slots);
    return work;
}

// FUN_003D0560
void fclCombineDestroy(void)
{
    FclCombineMain* work;

    if (gFclCombineContext != 0) {
        work = nmSeqGetExtra(gFclCombineContext);
        fclSpritePackDestroy();
        fclDestroyMessage();
        if (work->packageRequest != 0) {
            H_Cdvd_Destroy(work->packageRequest);
            work->packageRequest = 0;
        } else {
            H_Cdvd_Destroy(work->messageRequest);
            H_Cdvd_Destroy(work->brpBaseRequest);
        }
        fclPanelStreamDestroy(work->panelStream);
        nmSeqDestroyContext(gFclCombineContext);
    }
    gFclCombineContext = 0;
}

// FUN_003d0600
s32 fclCombineIsActive(void)
{
    return gFclCombineContext != 0;
}

// FUN_003D0610
s32 fclCombineUpdateContext(void)
{
    FclCombineMain* work;

    if (nmSeqUpdate(gFclCombineContext) != 0) {
        work = nmSeqGetExtra(gFclCombineContext);
        fclSpritePackDestroy();
        fclDestroyMessage();
        if (work->packageRequest != 0) {
            H_Cdvd_Destroy(work->packageRequest);
            work->packageRequest = 0;
        } else {
            H_Cdvd_Destroy(work->messageRequest);
            H_Cdvd_Destroy(work->brpBaseRequest);
        }
        fclPanelStreamDestroy(work->panelStream);
        nmSeqDestroyContext(gFclCombineContext);
        gFclCombineContext = 0;
        return 1;
    }
    return 0;
}

/* 006A43E0: paired entry/exit poses for the ten fusion bank panels. The
 * initializer supplies the node ID and start delay for each command. */
#define FCL_BANK_SLIDE_PAIR \
    {{value, 0, 200, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
     {value, 0, 0, 0, -30, 0, 0, 0, -32768, 0, delay, 4}}

#define FCL_BANK_MOTION_TABLE \
    { \
        {{value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10}}, \
        {{value, 0, 32, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 5}}, \
        {{value, 0, -200, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 5}}, \
        {{value, 0, 100, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 100, 0, 0, 0, -32768, 0, delay, 5}}, \
        FCL_BANK_SLIDE_PAIR, \
        FCL_BANK_SLIDE_PAIR, \
        FCL_BANK_SLIDE_PAIR, \
        FCL_BANK_SLIDE_PAIR, \
        FCL_BANK_SLIDE_PAIR, \
        FCL_BANK_SLIDE_PAIR, \
    }

#define FCL_BANK_APPLY_MOTION(ID, SIDE, MOTION) \
    do { \
        FclPanelStream *stream = bank->panelStream; \
        s16 delay = 0; \
        s32 value = (ID); \
        FclPanelMotion presets[10][2] = FCL_BANK_MOTION_TABLE; \
        memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION)); \
        fclPanelStreamApplyRecord(fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize), &(MOTION)); \
    } while (0)

/* Starts the enter (phase 0) or exit (phase 1) motion of one group of the fusion screen's own panels (backdrop, header,
 * button hints). */
// FUN_003D06D0
void fclCombinePlayScreenPanel(FclCombineMain *bank, s32 preset, s32 phase)
{
    /* The paired command keeps separate motions for both nodes in each phase. */
    FclPanelMotion motion0Start, motion0End;
    FclPanelMotion motion1Start, motion1End;
    FclPanelMotion motion2Start, motion3Start;
    FclPanelMotion motion2End, motion3End;
    FclPanelMotion motion4Start, motion4End;
    FclPanelMotion motion5Start, motion5End;
    FclPanelMotion motion6Start, motion6End;
    FclPanelMotion motion7Start, motion7End;
    FclPanelMotion motion8Start, motion8End;
    FclPanelMotion motion9Start, motion9End;

    switch (preset) {
    case 0:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(0, FCL_PANEL_ENTER, motion0Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(0, FCL_PANEL_EXIT, motion0End);
        }
        break;
    case 1:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(1, FCL_PANEL_ENTER, motion1Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(1, FCL_PANEL_EXIT, motion1End);
        }
        break;
    case FCL_FUSION_PRESET_ROOT_PAIR:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(2, FCL_PANEL_ENTER, motion2Start);
            FCL_BANK_APPLY_MOTION(3, FCL_PANEL_ENTER, motion3Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(2, FCL_PANEL_EXIT, motion2End);
            FCL_BANK_APPLY_MOTION(3, FCL_PANEL_EXIT, motion3End);
        }
        break;
    case FCL_FUSION_PRESET_ROOT:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(4, FCL_PANEL_ENTER, motion4Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(4, FCL_PANEL_EXIT, motion4End);
        }
        break;
    case FCL_FUSION_PRESET_INGREDIENTS:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(5, FCL_PANEL_ENTER, motion5Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(5, FCL_PANEL_EXIT, motion5End);
        }
        break;
    case FCL_FUSION_PRESET_RECIPES:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(6, FCL_PANEL_ENTER, motion6Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(6, FCL_PANEL_EXIT, motion6End);
        }
        break;
    case FCL_FUSION_PRESET_HELP:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(7, FCL_PANEL_ENTER, motion7Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(7, FCL_PANEL_EXIT, motion7End);
        }
        break;
    case FCL_FUSION_PRESET_DETAIL:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(8, FCL_PANEL_ENTER, motion8Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(8, FCL_PANEL_EXIT, motion8End);
        }
        break;
    case FCL_FUSION_PRESET_CONFIRM:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(9, FCL_PANEL_ENTER, motion9Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(9, FCL_PANEL_EXIT, motion9End);
        }
        break;
    }
}
#undef FCL_BANK_APPLY_MOTION
#undef FCL_BANK_MOTION_TABLE
#undef FCL_BANK_SLIDE_PAIR


/* Draws one panel of the fusion screen's own panel stream (backdrop, header or button-hint icons). */
// FUN_003D1DF0
void fclCombineDrawScreenPanel(FclPanelStream* stream, void* payload, void* context)
{
    FclDrawResult * panel = payload;
    FclCombineMain *work = nmSeqGetExtra(gFclCombineContext);
    s32 sprites[3] = {9, 10, 8}; /* Retail table at 006A4610. */
    s32 x = panel->x_offset;
    s32 y = panel->y_offset;
    s32 alpha = panel->alpha_scale;

    switch (panel->mode) {
    case 0:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) == 0) {
            s16 baseAlpha = alpha;
            fclDrawPackSpriteEx(x, y, 100.0f, baseAlpha, 95, 0, 0, 0, 0.0f, 2.5f, 2.5f);
            fclDrawPackSprite(x, y, 100.0f, baseAlpha, 25, 0);
        }
        break;
    case 1:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) == 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 96, 0);
        }
        break;
    case FCL_FUSION_PANEL_TITLE:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0, 0);
        }
        break;
    case FCL_FUSION_PANEL_COMMAND_HELP:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 1, 0);
        }
        break;
    case FCL_FUSION_PRESET_ROOT:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case FCL_FUSION_PRESET_INGREDIENTS:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 357, y + 415, 0.0f, alpha, sprites[2], 0);
            fclDrawPackSprite(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case FCL_FUSION_PRESET_RECIPES:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case FCL_FUSION_PRESET_HELP:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 495, y + 409, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case FCL_FUSION_PRESET_DETAIL:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case FCL_FUSION_PRESET_CONFIRM:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 495, y + 409, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    }
}

// FUN_003d21d0
s32 fclCombineDrawContext(void)
{
    nmSeqDraw(gFclCombineContext);
    return 0;
}

/* Main state machine of the Velvet Room fusion screen: load node, greeting, then the ROOT menu loop; each chosen entry
 * runs the SPREAD node (NORMAL/TRIPLE directly, CROSS/PENTAGON/HEXAGON after the 'following will result' message) or
 * the HELP node (TALK); EXIT ends the screen. */
// FUN_003D2200
u32 fclCombineUpdateSequence(void* contextArg)
{
    NmContext * context = contextArg;
    FclCombineMain *work = nmSeqGetExtra(context);
    FclCombineSlot slots[12];
    s32 option;
    s32 notice;
    s32 spread;

    if ((work->flags & FCL_COMBINE_MAIN_LEVELUP_ACTIVE) == 0) {
        nmMesWindowUpdateCurrentWithFrameClose();
    }
    fclPanelStreamUpdate(work->panelStream);
    switch (work->state) {
    case FCL_COMBINE_STATE_INIT:
        work->state = FCL_COMBINE_STATE_LOAD_START;
        break;
    case FCL_COMBINE_STATE_FINISH:
        return 1;
    case FCL_COMBINE_STATE_LOAD_START:
        work->state = FCL_COMBINE_STATE_LOAD_WAIT;
        fclCombineLoadNodeStart(work);
        /* fall through */
    case FCL_COMBINE_STATE_LOAD_WAIT:
        if (fclCombineLoadNodeTakeResult(work) != -1) {
            work->state = FCL_COMBINE_STATE_OPEN_MESSAGES;
        }
        break;
    case FCL_COMBINE_STATE_OPEN_MESSAGES:
        work->state = FCL_COMBINE_STATE_GREETING;
        nmMesWindowOpenCurrent(work->message);
        break;
    case FCL_COMBINE_STATE_GREETING:
        work->state = FCL_COMBINE_STATE_GREETING_WAIT;
        notice = 0;
        if (datGetFlag(FLG_FUSION_MULTI_UNLOCKED) != 0) {
            fclCombineFillStockSlots(slots);
            for (spread = FCL_SPREAD_CROSS; spread < FCL_SPREAD_COUNT; spread++) {
                if (fclCombineHasCompleteRecipe(slots, spread) != 0) {
                    notice = FCL_COMBINE_MSG_INTERESTING_COMBINATION;
                    break;
                }
            }
        }
        if (notice != 0) {
            nmMesWindowRequestCurrentMessage(notice);
        } else {
            option = fclShopPickGreetingMessage(FCL_SHOP_VELVET_ROOM);
            if (option != -1) {
                nmMesWindowRequestCurrentMessage(option);
            } else {
                work->state = FCL_COMBINE_STATE_ROOT_START;
                break;
            }
        }
        /* fall through */
    case FCL_COMBINE_STATE_GREETING_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->state = FCL_COMBINE_STATE_ROOT_START;
        }
        break;
    case FCL_COMBINE_STATE_ROOT_START:
        work->state = FCL_COMBINE_STATE_ROOT_WAIT;
        fclCombineRootNodeStart(work);
        /* fall through */
    case FCL_COMBINE_STATE_ROOT_WAIT:
        option = fclCombineRootNodeTakeResult(work);
        switch (option) {
        case -1:
            break;
        case FCL_MENU_EXIT:
            work->state = FCL_COMBINE_STATE_FINISH;
            break;
        case FCL_MENU_TALK:
            work->state = FCL_COMBINE_STATE_HELP_START;
            break;
        case FCL_MENU_NORMAL:
        case FCL_MENU_TRIPLE:
            work->state = FCL_COMBINE_STATE_SPREAD_START;
            work->spread = option;
            break;
        case FCL_MENU_CROSS:
        case FCL_MENU_PENTAGON:
        case FCL_MENU_HEXAGON:
            work->state = FCL_COMBINE_STATE_SPREAD_PREVIEW_MESSAGE;
            work->spread = option;
            break;
        }
        break;
    case FCL_COMBINE_STATE_SPREAD_PREVIEW_MESSAGE:
        work->state = FCL_COMBINE_STATE_SPREAD_PREVIEW_WAIT;
        nmMesWindowSetCurrentString(0, fclCombineGetSpreadPreviewNameOrNull(work->spread));
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_SPREAD_PREVIEW);
        /* fall through */
    case FCL_COMBINE_STATE_SPREAD_PREVIEW_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            work->state = FCL_COMBINE_STATE_SPREAD_START;
        }
        break;
    case FCL_COMBINE_STATE_SPREAD_START:
        work->state = FCL_COMBINE_STATE_SPREAD_WAIT;
        fclCombineSpreadNodeStart(work, work->spread);
        /* fall through */
    case FCL_COMBINE_STATE_SPREAD_WAIT:
        if (fclCombineSpreadNodeTakeResult(work) != -1) {
            work->state = FCL_COMBINE_STATE_ROOT_START;
            fclCombineFillStockSlots(work->slots);
        }
        break;
    case FCL_COMBINE_STATE_UNUSED_14:
        work->state = FCL_COMBINE_STATE_UNUSED_15;
        option = fclShopPickTalkMessage(7);
        if (option != -1) {
            nmMesWindowRequestCurrentMessage(option);
        } else {
            work->state = FCL_COMBINE_STATE_ROOT_START;
            break;
        }
        /* fall through */
    case FCL_COMBINE_STATE_UNUSED_15:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->state = FCL_COMBINE_STATE_ROOT_START;
        }
        break;
    case FCL_COMBINE_STATE_HELP_START:
        work->state = FCL_COMBINE_STATE_HELP_WAIT;
        fclCombineHelpNodeStart(work);
        /* fall through */
    case FCL_COMBINE_STATE_HELP_WAIT:
        if (fclCombineHelpNodeTakeResult(work) != -1) {
            work->state = FCL_COMBINE_STATE_ROOT_START;
        }
        break;
    }
    return 0;
}
























// HARVESTED 3D-42FF



// FUN_003D25C0
void fclCombineLoadNodeStart(FclCombineMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclCombineLoadNodeDesc;
    node = nmSeqCreateNode(gFclCombineContext, FCL_NODE_LOAD, &desc, 0, 2);
    if (owner != 0) {
        owner->nodes[FCL_NODE_LOAD - 1] = node;
    }
}

// FUN_003D2640
s32 fclCombineLoadNodeTakeResult(FclCombineMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclCombineWork* work;

    node = owner->nodes[FCL_NODE_LOAD - 1];
    if (node == 0 || (obj = node->obj) == 0) {
        return -1;
    }
    if ((obj->flags & NM_OBJECT_FINISHED) != 0) {
        work = nmSeqNodeGetWork(node);
        owner->nodes[FCL_NODE_LOAD - 1] = 0;
        return work->result;
    }
    return -1;
}

// FUN_003D26C0
s32 fclCombineLoadNodeInit(NmContext* ctx, NmNode* node)
{
    FclCombineLoadWork* work;

    nmSeqGetExtra(ctx);
    work = nmSeqNodeGetWork(node);
    work->step = 0;
    work->unused08 = 0;
    work->phase = 0;
    return 0;
}

// FUN_003D2710
s32 fclCombineLoadNodeDestroy(s32 context, NmNode* node, s32 unused) {
    nmSeqNodeGetWork(node);
    return 0;
}

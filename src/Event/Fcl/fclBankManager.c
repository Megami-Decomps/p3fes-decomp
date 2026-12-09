#include "libc.h"
#include "h_dbprt.h"
#include "g_flags.h"
#include "Event/Fcl/fclCombineIds.h"












#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))


#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */


s32 fclBankManagerCloseSameSide(FclBankSlot* slot);
void H_Chrdsp_Release(s16 id);


/* Region call-cast macros */

/* Removing this loses fclBankManagerUpdateTask (MATCH nd0 -> MISMATCH nd56) - measured W161. */


/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

extern void (*PTR_LAB_007bb510[])();
extern const NmNodeDesc sFclCombineLoadNodeDesc;
extern f32 cosf(f32);
extern f32 sinf(f32);











void* FUN_003c5470(NmNode* node);
void* FUN_003c5460();

void FUN_003c6f50(NmContext* ctx);


u32 FUN_003c5490(NmContext* ctx);

void FUN_003c77a0(void);
NmNode* FUN_003c5240(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 argA, u16 argB);
void** FUN_003c5480(NmNode* node);
NmNode* FUN_003c6c50(NmContext* ctx);
NmNode* FUN_003c4e60(NmContext* ctx, NmList* list);
u32 FUN_003c4de0(NmContext* ctx, NmList* list, NmNode* cursor);
void FUN_003c6f50(NmContext* ctx);




void FUN_003c7b90(void);







void fclCombine003d3760(s32 param_1, s32 param_2, s32 param_3);
                                                  /* size = 0x2E70 */

// Another finished slot of the same kind with the same owner. Retail inlines this loop into fclBankManagerUpdateTask.
static inline s32 FclBankSlotSharesOwner(FclBankSlot* slot)
{
    FclBankSlot* other;
    s32 j;

    other = fclBankTable(gFclBankManager)->slots;
    for (j = 0; j < 3; j++) {
        if (other != slot && (other->flags & 1) != 0 && (other->flags & 8) != 0
            && (other->flags & 0x100) == (slot->flags & 0x100)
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
        if ((slot->flags & 1) != 0) {
            if ((slot->flags & 2) != 0 && func_00106ff0(i) != 0) {
                slot->flags &= ~2;
                slot->flags |= 4;
                if ((slot->flags & 0x400) != 0) {
                    slot->flags &= ~0x200;
                    slot->flags &= ~0x400;
                }
            }
            if ((slot->flags & 2) == 0 && (slot->flags & 4) != 0) {
                if ((slot->flags & 0x200) != 0) {
                    if ((slot->flags & 8) != 0) {
                        slot->flags &= ~0x200;
                    } else if (fclBankManagerCloseSameSide(slot) != 0) {
                        printf(gFclBankAssertFormat, "fclBankManager.c", 0x298);
                        printf("OPEN\n");
                        H_Dbprt_FmtLog("OPEN\n");
                        slot->flags &= ~0x200;
                        slot->flags &= ~4;
                        slot->state = 1;
                        if (FclBankSlotSharesOwner(slot)) {
                            slot->flags |= 0x20;
                        }
                    }
                } else if ((slot->flags & 0x400) != 0) {
                    printf(gFclBankAssertFormat, "fclBankManager.c", 0x2a3);
                    printf("CLOSE\n");
                    H_Dbprt_FmtLog("CLOSE\n");
                    slot->flags &= ~0x400;
                    if ((slot->flags & 8) != 0) {
                        slot->flags &= ~4;
                        slot->state = 4;
                    }
                } else if ((slot->flags & 0x800) != 0) {
                    if ((slot->flags & 8) != 0) {
                        slot->flags |= 0x400;
                    } else {
                        printf(gFclBankAssertFormat, "fclBankManager.c", 0x2b2);
                        printf("END\n");
                        H_Dbprt_FmtLog("END\n");
                        slot->flags &= ~0x800;
                        slot->flags &= ~4;
                        slot->flags &= ~1;
                        H_Chrdsp_Release(slot->id);
                    }
                } else if ((slot->flags & 0x1000) != 0) {
                    printf(gFclBankAssertFormat, "fclBankManager.c", 0x2bb);
                    printf("KILL\n");
                    H_Dbprt_FmtLog("KILL\n");
                    slot->flags &= ~0x1000;
                    slot->flags &= ~4;
                    slot->flags &= ~1;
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
    child = FUN_00194b20(0, "fclCombine", 10, fclCombineUpdateTask, 0, 0);
    work->mainTask = child;
    child = FUN_00194b20(child, "fclCombineDraw", 0x18b6, fclCombineUpdateDrawTask, 0, 0);
    FUN_00194b20(child, "fclCombineDraw2", 0x106f, fclCombineUpdateDraw2Task, 0, 0);
}

/* Removing this loses fclCombineUpdateTask (MATCH nd0 -> MISMATCH nd19) - measured W161. */
#pragma optimization_level 0
// FUN_003d03c0
s32 fclCombineUpdateTask(void)
{
    if (fclCombineUpdateContext() != 0) {
        return -1;
    }
    return 0;
}
#pragma optimization_level 2

// FUN_003d0400
s32 fclCombineUpdateDrawTask(void)
{
    FclCombineMain *work;

    work = FUN_003c5460(gFclCombineContext);
    fclCombineDrawContext();
    work->flags |= FCL_COMBINE_MAIN_DRAW_FRONT;
    fclPanelStreamForEach(work->panelStream, fclCombineDrawScreenPanel, 0);
    work->flags &= ~FCL_COMBINE_MAIN_DRAW_FRONT;
    return 0;
}

// FUN_003D0470
s32 fclCombineUpdateDraw2Task(void)
{
    FclCombineMain* work;

    work = FUN_003c5460(gFclCombineContext);
    fclPanelStreamForEach(work->panelStream, fclCombineDrawScreenPanel, 0);
    return 0;
}

// FUN_003d04b0
s32 fclCombine003d04b0(void)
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
    gFclCombineContext = FUN_003c5180(fclCombineUpdateSequence, 0xe0);
    work = FUN_003c5460(gFclCombineContext);
    work->state = 1;
    work->panelStream = fclPanelStreamCreate(work);
    fclCombineFillStockSlots(work->slots);
    return work;
}

// FUN_003D0560
void fclCombineDestroy(void)
{
    FclCombineMain* work;

    if (gFclCombineContext != 0) {
        work = FUN_003c5460(gFclCombineContext);
        fclSpritePackDestroy();
        FUN_003c77a0();
        if (work->packageRequest != 0) {
            H_Cdvd_Destroy(work->packageRequest);
            work->packageRequest = 0;
        } else {
            H_Cdvd_Destroy(work->messageRequest);
            H_Cdvd_Destroy(work->brpBaseRequest);
        }
        fclPanelStreamDestroy(work->panelStream);
        FUN_003c5220(gFclCombineContext);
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

    if (FUN_003c5490(gFclCombineContext) != 0) {
        work = FUN_003c5460(gFclCombineContext);
        fclSpritePackDestroy();
        FUN_003c77a0();
        if (work->packageRequest != 0) {
            H_Cdvd_Destroy(work->packageRequest);
            work->packageRequest = 0;
        } else {
            H_Cdvd_Destroy(work->messageRequest);
            H_Cdvd_Destroy(work->brpBaseRequest);
        }
        fclPanelStreamDestroy(work->panelStream);
        FUN_003c5220(gFclCombineContext);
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
    case 10:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(2, FCL_PANEL_ENTER, motion2Start);
            FCL_BANK_APPLY_MOTION(3, FCL_PANEL_ENTER, motion3Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(2, FCL_PANEL_EXIT, motion2End);
            FCL_BANK_APPLY_MOTION(3, FCL_PANEL_EXIT, motion3End);
        }
        break;
    case 4:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(4, FCL_PANEL_ENTER, motion4Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(4, FCL_PANEL_EXIT, motion4End);
        }
        break;
    case 5:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(5, FCL_PANEL_ENTER, motion5Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(5, FCL_PANEL_EXIT, motion5End);
        }
        break;
    case 6:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(6, FCL_PANEL_ENTER, motion6Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(6, FCL_PANEL_EXIT, motion6End);
        }
        break;
    case 7:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(7, FCL_PANEL_ENTER, motion7Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(7, FCL_PANEL_EXIT, motion7End);
        }
        break;
    case 8:
        if (phase == FCL_PANEL_ENTER) {
            FCL_BANK_APPLY_MOTION(8, FCL_PANEL_ENTER, motion8Start);
        } else if (phase == FCL_PANEL_EXIT) {
            FCL_BANK_APPLY_MOTION(8, FCL_PANEL_EXIT, motion8End);
        }
        break;
    case 9:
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
    FclCombineMain *work = FUN_003c5460(gFclCombineContext);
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
    case 2:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0, 0);
        }
        break;
    case 3:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 1, 0);
        }
        break;
    case 4:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 5:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 357, y + 415, 0.0f, alpha, sprites[2], 0);
            fclDrawPackSprite(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 6:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 7:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 495, y + 409, 0.0f, alpha, sprites[0], 0);
            fclDrawPackSprite(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 8:
        if ((work->flags & FCL_COMBINE_MAIN_DRAW_FRONT) != 0) {
            fclDrawPackSprite(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 9:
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
    FUN_003c5760(gFclCombineContext);
    return 0;
}

/* Main state machine of the Velvet Room fusion screen: load node, greeting, then the ROOT menu loop; each chosen entry
 * runs the SPREAD node (NORMAL/TRIPLE directly, CROSS/PENTAGON/HEXAGON after the 'following will result' message) or
 * the HELP node (TALK); EXIT ends the screen. */
// FUN_003D2200
u32 fclCombineUpdateSequence(void* contextArg)
{
    NmContext * context = contextArg;
    FclCombineMain *work = FUN_003c5460(context);
    FclCombineSlot slots[12];
    s32 option;
    s32 notice;
    s32 spread;

    if ((work->flags & FCL_COMBINE_MAIN_LEVELUP_ACTIVE) == 0) {
        FUN_003c7b90();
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
            FUN_003c7430(notice);
        } else {
            option = FUN_003f0830(7);
            if (option != -1) {
                FUN_003c7430(option);
            } else {
                work->state = FCL_COMBINE_STATE_ROOT_START;
                break;
            }
        }
        /* fall through */
    case FCL_COMBINE_STATE_GREETING_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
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
        nmMesWindowSetCurrentString(0, fclCombineGetSpreadName(work->spread));
        FUN_003c7430(FCL_COMBINE_MSG_SPREAD_PREVIEW);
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
        option = FUN_003f0ac0(7);
        if (option != -1) {
            FUN_003c7430(option);
        } else {
            work->state = FCL_COMBINE_STATE_ROOT_START;
            break;
        }
        /* fall through */
    case FCL_COMBINE_STATE_UNUSED_15:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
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
    node = FUN_003c5240(gFclCombineContext, FCL_NODE_LOAD, &desc, 0, 2);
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
    if ((obj->flags & 8) != 0) {
        work = FUN_003c5470(node);
        owner->nodes[FCL_NODE_LOAD - 1] = 0;
        return work->result;
    }
    return -1;
}

// FUN_003D26C0
s32 fclCombineLoadNodeInit(NmContext* ctx, NmNode* node)
{
    FclCombineWork* work;

    FUN_003c5460(ctx);
    work = FUN_003c5470(node);
    work->unk_0c = 0;
    work->unk_08 = 0;
    work->flags = 0;
    return 0;
}

// FUN_003D2710
s32 fclCombineLoadNodeDestroy(s32 context, NmNode* node, s32 unused) {
    FUN_003c5470(node);
    return 0;
}

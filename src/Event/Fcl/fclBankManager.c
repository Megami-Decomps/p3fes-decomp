#include "libc.h"












#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))


#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */


s32 FUN_003cfac0(FclBankSlot* slot);
s32 func_00106ff0(s16 slotIndex);
void func_00106730(s16 id);


/* Region call-cast macros */

/* Removing this loses FUN_003cfe50 (MATCH nd0 -> MISMATCH nd56) - measured W161. */


/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

extern void (*PTR_LAB_007bb510[])();
extern const NmNodeDesc sFclBankManagerLoadNodeDesc;
extern f32 cosf(f32);
extern f32 sinf(f32);


extern void H_Dbprt_FmtLog(const char* fmt, ...);









void* FUN_003c5470(NmNode* node);
void* FUN_003c5460();

void FUN_003c6f50(NmContext* ctx);

u32 LAB_003c5170[];
s32 FUN_00195540(void);
s32 mdlStreamRead(s32 param_1);
void mdlDestroy(u32 param_1);

s32 datGetFlag(s32 param_1);
s32 FUN_003c5180(s32 param_1, s32 param_2);
u32 FUN_003c5490(NmContext* ctx);

void FUN_003c77a0(void);
NmNode* FUN_003c5240(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 argA, u16 argB);
void** FUN_003c5480(NmNode* node);
u32 FUN_003c6c50(NmContext* ctx);
NmNode* FUN_003c4e60(NmContext* ctx, NmList* list);
u32 FUN_003c4de0(NmContext* ctx, NmList* list, NmNode* cursor);
void FUN_003c6f50(NmContext* ctx);




void FUN_003c7b90(void);







void fclCombine003d3760(s32 param_1, s32 param_2, s32 param_3);
                                                  /* size = 0x2E70 */

// Another finished slot of the same kind with the same owner. Retail inlines this loop into FUN_003cfe50.
static inline s32 FclBankSlotSharesOwner(FclBankSlot* slot)
{
    FclBankSlot* other;
    s32 j;

    other = gFclBankManager->table->slots;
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

// FUN_003CFE50
#pragma opt_loop_invariants on /* measured W161: without it nd 0 -> 56 */
s32 FUN_003cfe50(void)
{
    FclBankSlot* slot;
    FclBankTable* table;
    FclBankNode* node;
    FclBankNode* next;
    s32 i;

    K_ASSERT(gFclBankManager != 0, 0x270);
    table = gFclBankManager->table;
    for (node = gFclBankManager->nodes; node != 0; node = next) {
        next = node->next;
        if (FUN_003cf6c0(node) == -1) {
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
                    } else if (FUN_003cfac0(slot) != 0) {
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
                        func_00106730(slot->id);
                    }
                } else if ((slot->flags & 0x1000) != 0) {
                    printf(gFclBankAssertFormat, "fclBankManager.c", 0x2bb);
                    printf("KILL\n");
                    H_Dbprt_FmtLog("KILL\n");
                    slot->flags &= ~0x1000;
                    slot->flags &= ~4;
                    slot->flags &= ~1;
                    func_00106730(slot->id);
                }
            }
        }
        slot++;
    }
    FUN_003cfb50();
    return 0;
}
#pragma opt_loop_invariants off

// FUN_003d02e0
s32 fclCombine003d02e0(void)
{
    return (u32)gFclBankContext;
}

// FUN_003d02f0
void fclCombine003d02f0(void)
{
    fclCombine003d0310();
}

// FUN_003D0310
void fclCombine003d0310(void)
{
    FclBankWork* work;
    KwlnTask *child;

    work = fclCombine003d04d0();
    child = FUN_00194b20(0, "fclCombine", 10, fclCombine003d03c0, 0, 0);
    work->listTask = child;
    child = FUN_00194b20(child, "fclCombineDraw", 0x18b6, fclCombine003d0400, 0, 0);
    FUN_00194b20(child, "fclCombineDraw2", 0x106f, fclCombine003d0470, 0, 0);
}

/* Removing this loses fclCombine003d03c0 (MATCH nd0 -> MISMATCH nd19) - measured W161. */
#pragma optimization_level 0
// FUN_003d03c0
s32 fclCombine003d03c0(void)
{
    if (fclCombine003d0610() != 0) {
        return -1;
    }
    return 0;
}
#pragma optimization_level 2

// FUN_003d0400
s32 fclCombine003d0400(void)
{
    FclBankWork *work;

    work = FUN_003c5460(gFclBankContext);
    fclCombine003d21d0();
    work->flags |= 2;
    FUN_003e0680(work->list, (FclResultCallback)FUN_003d1df0, 0);
    work->flags &= ~2;
    return 0;
}

// FUN_003D0470
s32 fclCombine003d0470(void)
{
    FclBankWork* work;

    work = FUN_003c5460(gFclBankContext);
    FUN_003e0680(work->list, (FclResultCallback)FUN_003d1df0, 0);
    return 0;
}

// FUN_003d04b0
s32 fclCombine003d04b0(void)
{
    return fclCombine003d0600();
}

// FUN_003D04D0
FclBankWork* fclCombine003d04d0(void)
{
    FclBankWork* work;

    if (gFclBankContext != 0) {
        return NULL;
    }
    gFclBankContext = (NmContext *)FUN_003c5180((s32)FUN_003d2200, 0xe0);
    work = FUN_003c5460(gFclBankContext);
    work->state = 1;
    work->list = FUN_003dfeb0(work);
    FUN_003d5cd0(work->slots);
    return work;
}

// FUN_003D0560
void fclCombine003d0560(void)
{
    FclBankWork* work;

    if (gFclBankContext != 0) {
        work = FUN_003c5460(gFclBankContext);
        FUN_0040e360();
        FUN_003c77a0();
        if (work->packageRequest != 0) {
            H_Cdvd_Destroy(work->packageRequest);
            work->packageRequest = 0;
        } else {
            H_Cdvd_Destroy(work->messageRequest);
            H_Cdvd_Destroy(work->resultRequest);
        }
        FUN_003dff00(work->list);
        FUN_003c5220((NmContext*)gFclBankContext);
    }
    gFclBankContext = 0;
}

// FUN_003d0600
s32 fclCombine003d0600(void)
{
    return gFclBankContext != 0;
}

// FUN_003D0610
s32 fclCombine003d0610(void)
{
    FclBankWork* work;

    if (FUN_003c5490((NmContext*)gFclBankContext) != 0) {
        work = FUN_003c5460(gFclBankContext);
        FUN_0040e360();
        FUN_003c77a0();
        if (work->packageRequest != 0) {
            H_Cdvd_Destroy(work->packageRequest);
            work->packageRequest = 0;
        } else {
            H_Cdvd_Destroy(work->messageRequest);
            H_Cdvd_Destroy(work->resultRequest);
        }
        FUN_003dff00(work->list);
        FUN_003c5220((NmContext*)gFclBankContext);
        gFclBankContext = 0;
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
        FclResultStream *stream = bank->list; \
        s16 delay = 0; \
        s32 value = (ID); \
        FclAnimationResultRecord presets[10][2] = FCL_BANK_MOTION_TABLE; \
        memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION)); \
        fclCombineList003df100(FUN_003dffc0(stream, (ID), (MOTION).extraSize), &(MOTION)); \
    } while (0)

// FUN_003D06D0
void FUN_003d06d0(FclBankWork *bank, s32 preset, s32 phase)
{
    /* The paired command keeps separate motions for both nodes in each phase. */
    FclAnimationResultRecord motion0Start, motion0End;
    FclAnimationResultRecord motion1Start, motion1End;
    FclAnimationResultRecord motion2Start, motion3Start;
    FclAnimationResultRecord motion2End, motion3End;
    FclAnimationResultRecord motion4Start, motion4End;
    FclAnimationResultRecord motion5Start, motion5End;
    FclAnimationResultRecord motion6Start, motion6End;
    FclAnimationResultRecord motion7Start, motion7End;
    FclAnimationResultRecord motion8Start, motion8End;
    FclAnimationResultRecord motion9Start, motion9End;

    switch (preset) {
    case 0:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(0, 0, motion0Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(0, 1, motion0End);
        }
        break;
    case 1:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(1, 0, motion1Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(1, 1, motion1End);
        }
        break;
    case 10:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(2, 0, motion2Start);
            FCL_BANK_APPLY_MOTION(3, 0, motion3Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(2, 1, motion2End);
            FCL_BANK_APPLY_MOTION(3, 1, motion3End);
        }
        break;
    case 4:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(4, 0, motion4Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(4, 1, motion4End);
        }
        break;
    case 5:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(5, 0, motion5Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(5, 1, motion5End);
        }
        break;
    case 6:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(6, 0, motion6Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(6, 1, motion6End);
        }
        break;
    case 7:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(7, 0, motion7Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(7, 1, motion7End);
        }
        break;
    case 8:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(8, 0, motion8Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(8, 1, motion8End);
        }
        break;
    case 9:
        if (phase == 0) {
            FCL_BANK_APPLY_MOTION(9, 0, motion9Start);
        } else if (phase == 1) {
            FCL_BANK_APPLY_MOTION(9, 1, motion9End);
        }
        break;
    }
}
#undef FCL_BANK_APPLY_MOTION
#undef FCL_BANK_MOTION_TABLE
#undef FCL_BANK_SLIDE_PAIR


// FUN_003D1DF0
void FUN_003d1df0(FclResultStream *stream, FclDrawResult *draw, void *context)
{
    FclBankWork *work = FUN_003c5460(gFclBankContext);
    s32 sprites[3] = {9, 10, 8}; /* Retail table at 006A4610. */
    s32 x = draw->x_offset;
    s32 y = draw->y_offset;
    s32 alpha = draw->alpha_scale;

    switch (draw->mode) {
    case 0:
        if ((work->flags & 2) == 0) {
            s16 baseAlpha = alpha;
            FUN_0040e3f0(x, y, 100.0f, baseAlpha, 95, 0, 0, 0, 0.0f, 2.5f, 2.5f);
            FUN_0040e3c0(x, y, 100.0f, baseAlpha, 25, 0);
        }
        break;
    case 1:
        if ((work->flags & 2) == 0) {
            FUN_0040e3c0(x, y, 0.0f, alpha, 96, 0);
        }
        break;
    case 2:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x, y, 0.0f, alpha, 0, 0);
        }
        break;
    case 3:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x, y, 0.0f, alpha, 1, 0);
        }
        break;
    case 4:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            FUN_0040e3c0(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 5:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x + 357, y + 415, 0.0f, alpha, sprites[2], 0);
            FUN_0040e3c0(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            FUN_0040e3c0(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 6:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x + 498, y + 412, 0.0f, alpha, sprites[0], 0);
            FUN_0040e3c0(x + 567, y + 412, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 7:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x + 495, y + 409, 0.0f, alpha, sprites[0], 0);
            FUN_0040e3c0(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 8:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    case 9:
        if ((work->flags & 2) != 0) {
            FUN_0040e3c0(x + 495, y + 409, 0.0f, alpha, sprites[0], 0);
            FUN_0040e3c0(x + 563, y + 409, 0.0f, alpha, sprites[1], 0);
        }
        break;
    }
}

// FUN_003d21d0
s32 fclCombine003d21d0(void)
{
    FUN_003c5760(gFclBankContext);
    return 0;
}

// FUN_003D2200
u32 FUN_003d2200(NmContext *context)
{
    FclBankWork *work = FUN_003c5460(context);
    FclCombineSlot slots[12];
    s32 option;
    s32 notice;
    s32 spread;

    if ((work->flags & 1) == 0) {
        FUN_003c7b90();
    }
    FUN_003e0650(work->list);
    switch (work->state) {
    case 1:
        work->state = 3;
        break;
    case 2:
        return 1;
    case 3:
        work->state = 4;
        FUN_003d25c0(work);
        /* fall through */
    case 4:
        if (fclCombine003d2640(work) != -1) {
            work->state = 5;
        }
        break;
    case 5:
        work->state = 6;
        nmMesWindowOpenCurrent(work->message);
        break;
    case 6:
        work->state = 7;
        notice = 0;
        if (datGetFlag(0x1209) != 0) {
            FUN_003d5cd0(slots);
            for (spread = 2; spread < 5; spread++) {
                if (FUN_003d8630(slots, spread) != 0) {
                    notice = 12;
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
                work->state = 8;
                break;
            }
        }
        /* fall through */
    case 7:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 8;
        }
        break;
    case 8:
        work->state = 9;
        FUN_003d2c10(work);
        /* fall through */
    case 9:
        option = fclCombine003d2ce0(work);
        switch (option) {
        case -1:
            break;
        case 6:
            work->state = 2;
            break;
        case 5:
            work->state = 16;
            break;
        case 0:
        case 1:
            work->state = 12;
            work->spread = option;
            break;
        case 2:
        case 3:
        case 4:
            work->state = 10;
            work->spread = option;
            break;
        }
        break;
    case 10:
        work->state = 11;
        nmMesWindowSetCurrentString(0, fclCombineMisc003d5850(work->spread));
        FUN_003c7430(13);
        /* fall through */
    case 11:
        if (nmMesWindowCurrentOpenState() == 0) {
            work->state = 12;
        }
        break;
    case 12:
        work->state = 13;
        FUN_003d3b70(work, work->spread);
        /* fall through */
    case 13:
        if (fclCombine003d3c20(work) != -1) {
            work->state = 8;
            FUN_003d5cd0(work->slots);
        }
        break;
    case 14:
        work->state = 15;
        option = FUN_003f0ac0(7);
        if (option != -1) {
            FUN_003c7430(option);
        } else {
            work->state = 8;
            break;
        }
        /* fall through */
    case 15:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 8;
        }
        break;
    case 16:
        work->state = 17;
        FUN_003d4de0(work);
        /* fall through */
    case 17:
        if (fclCombine003d4e90(work) != -1) {
            work->state = 8;
        }
        break;
    }
    return 0;
}
























// HARVESTED 3D-42FF



// FUN_003D25C0
void FUN_003d25c0(FclBankWork* owner)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclBankManagerLoadNodeDesc;
    node = FUN_003c5240(gFclBankContext, 6, &desc, 0, 2);
    if (owner != 0) {
        owner->nodes[5] = node;
    }
}

// FUN_003D2640
s32 fclCombine003d2640(FclBankWork* owner)
{
    NmNode* node;
    NmObject* obj;
    FclCombineWork* work;

    node = owner->nodes[5];
    if (node == 0 || (obj = node->obj) == 0) {
        return -1;
    }
    if ((obj->flags & 8) != 0) {
        work = FUN_003c5470(node);
        owner->nodes[5] = 0;
        return work->result;
    }
    return -1;
}

// FUN_003D26C0
s32 fclCombine003d26c0(s32 unused, NmNode* node)
{
    FclCombineWork* work;

    FUN_003c5460();
    work = FUN_003c5470(node);
    work->unk_0c = 0;
    work->unk_08 = 0;
    work->flags = 0;
    return 0;
}

// FUN_003D2710
s32 fclCombine003d2710(s32 unused, NmNode* trackId, s32 unusedChannel) {
    FUN_003c5470(trackId);
    return 0;
}

#include "rw/rwcore.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Result/brp_param.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/br_item.h"
#include "libc.h"
typedef int (*code)(...);

#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)

/* Retail helpers used by the opening/ending result state. */

extern void *FUN_001749a0(u16 id);
extern u32 fclMisc003c9ab0(struct KwlnTask *task);
extern void func_003c9ba0(struct KwlnTask *task, void *paramA);
extern void fclMesWindowSetUserData(struct KwlnTask *window, u32 userData);
extern void FUN_003c9d00(struct KwlnTask *task, u32 flags);
extern void func_003c9d80(struct KwlnTask *task, u32 flags);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
#define opTexW(resource, frame) \
    ((s32)sflPsel00260900((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)sflPsel00260920((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (sflPsel00260940((u32 *)(uintptr_t)(resource), (frame)))

#define OP_WORD(base, index) (((u32 *)(base))[index])
#define OP_ALLOC(size, flags) RwMalloc((size), (flags))
























// FUN_00276930
void func_00276930(void)
{
    BrpPersonaWork *work;
    s32 flags;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    flags = work->flags;
    if ((~flags & 1) == 0 && (flags & 8) != 0 && fclMisc003c9ab0(work->handle) != 0)
        work->flags &= ~8u;
}

// FUN_002769c0
void func_002769c0(struct KwlnTask *arg0, u16 arg1)
{
    BrpPersonaWork *work;

    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    func_003c9ba0(arg0, FUN_001749a0(arg1));
    FUN_003c9d00(arg0, 8);
    fclMesWindowSetUserData(arg0, -1);
    work->personaId = (s16)arg1;
    work->handle = arg0;
    work->flags |= 8;
    work->flags |= 1;
}

// FUN_00276a80
void func_00276a80(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x59);
    FUN_003c9d00(work->handle, 0x10);
    work->flags |= 4;
}

// FUN_00276b10
void func_00276b10(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x62);
    FUN_003c9d00(work->handle, 8);
    work->flags &= ~4u;
}

// FUN_00276ba0
void func_00276ba0(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x6b);
    FUN_003c9d00(work->handle, 2);
    work->flags |= 2;
}

// FUN_00276c30
void func_00276c30(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x74);
    func_003c9d80(work->handle, 2);
    work->flags &= ~2u;
}


// FUN_00276cc0
u32 func_00276cc0(void)
{
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    return gBrpPersonaWork->flags & 8;
}

// FUN_00276D10
void func_00276d10(BrpParamWork *work)
{
    work->flags = 0;
    work->unlockedSkillIndex = 0;
    work->unlockedSkillLevel = 0;
    work->fontCount = 0;
    gBrpParamWork = work;
}



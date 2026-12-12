#include "rw/rwcore.h"
#include "Event/Fcl/fclStatusIds.h"
#include "Main/OpEd/brp_ids.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Result/brp_param.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/br_item.h"
#include "libc.h"
#include "Event/Fcl/fclMiscTypes.h"

#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)

/* Retail helpers used by the opening/ending result state. */

extern void *datPersonaGetHeroPersonaById(u16 personaId);
extern void psStatusSetPreviewPersona(struct KwlnTask *task, void *persona);
extern void psStatusSetStateOFF(struct KwlnTask *task, u32 flags);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
#define opTexW(resource, frame) \
    ((s32)maestroBlobGetEntryWidth((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)maestroBlobGetEntryHeight((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (maestroBlobGetEntryRaster((u32 *)(uintptr_t)(resource), (frame)))

#define OP_WORD(base, index) (((u32 *)(base))[index])
#define OP_ALLOC(size, flags) RwMalloc((size), (flags))
























// FUN_00276910
void brpPersonaInit(BrpPersonaWork *work)
{
    work->flags = 0;
    gBrpPersonaWork = work;
}
// FUN_00276920
void brpPersonaShutdown(void)
{
    gBrpPersonaWork = NULL;
}

// FUN_00276930
void brpPersonaUpdate(void)
{
    BrpPersonaWork *work;
    s32 flags;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    flags = work->flags;
    if ((~flags & 1) == 0 && (flags & 8) != 0 && psStatusIsLoaded(work->handle) != 0)
        work->flags &= ~8u;
}

// FUN_002769c0
void brpPersonaOpen(struct KwlnTask *statusTask, u16 personaId)
{
    BrpPersonaWork *work;

    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    psStatusSetPreviewPersona(statusTask, datPersonaGetHeroPersonaById(personaId));
    psStatusSetStateON(statusTask, PS_STATUS_FADE_IN);
    psStatusSetPersonaTint(statusTask, -1);
    work->personaId = (s16)personaId;
    work->handle = statusTask;
    work->flags |= BRP_PERSONA_LOADING;
    work->flags |= BRP_PERSONA_OPEN;
}

// Provisional name: the birth / evolution step is read from the body and its callers (Sets the persona status window's state bit 0x10 while the birth scene ...), the function never ran in the traced routes
// FUN_00276a80
void brpPersonaSetStateBit10(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x59);
    psStatusSetStateON(work->handle, PS_STATUS_FADE_OUT);
    work->flags |= BRP_PERSONA_FADE_OUT_REQUESTED;
}

// Provisional name: the birth / evolution step is read from the body and its callers (Sets the persona status window's state bit 8 (the normal preview ...), the function never ran in the traced routes
// FUN_00276b10
void brpPersonaSetStateBit8(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x62);
    psStatusSetStateON(work->handle, PS_STATUS_FADE_IN);
    work->flags &= ~4u;
}

// FUN_00276ba0
void brpPersonaSetStateBit2(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x6b);
    psStatusSetStateON(work->handle, PS_STATUS_HIDE_VALUES);
    work->flags |= BRP_PERSONA_HIDE_VALUES_REQUESTED;
}

// FUN_00276c30
void brpPersonaClearStateBit2(void)
{
    BrpPersonaWork *work;
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    work = gBrpPersonaWork;
    OP_MATCH_ASSERT(work->flags & 1, 0x74);
    psStatusSetStateOFF(work->handle, 2);
    work->flags &= ~2u;
}


// FUN_00276cc0
u32 brpPersonaIsLoading(void)
{
    OP_MATCH_ASSERT(gBrpPersonaWork != NULL, 0x25);
    return gBrpPersonaWork->flags & BRP_PERSONA_LOADING;
}




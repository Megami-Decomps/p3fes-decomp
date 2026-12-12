#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Result/brp_birth.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Kosaka/k_assert.h"
#include "Graphics/Model/mdlEffect.h"
#include "Main/Social/gc_res.h"
#include "Main/Battle/Panel/bp_root.h"





 // bp_root.c



// FUN_0024a6c0
void basInit(BasWork* work)
{
    work->flags = 0;
    gBasMainWork = work;
}
// FUN_0024a6d0
void basShutdown(void)
{
    gBasMainWork = NULL;
}

// FUN_0024a6e0
void basRequestAnalyze(u32 unitId)
{
    BasWork* work;

    K_ASSERT(gBasMainWork != NULL, 0x1d);
    work = gBasMainWork;
    bpRootRequestAnalyze(unitId);
    work->unitId = unitId;
    work->flags |= BAS_PENDING;
}

// FUN_0024a750
u32 basIsAnalyzePending(void)
{
    K_ASSERT(gBasMainWork != NULL, 0x1d);
    return gBasMainWork->flags & BAS_PENDING;
}

// FUN_0024a7a0
void basClearAnalyzePending(void)
{
    K_ASSERT(gBasMainWork != NULL, 0x1d);
    gBasMainWork->flags &= ~BAS_PENDING;
}


#include "Main/Social/sfl_res.h"
#include "Main/Battle/Result/brp_res.h"
#include "rw/rwplcore.h"
#include "Main/Social/sfl_ground.h"




#define BRP_BIRTH_ALLOC(size, flags) \
    RwMalloc((size), (flags))

// Provisional name: it ran but only in a FORCED state (gdb forces brpSeqHasBirthReward = 1 at the 5/9 battle result; brpSeqUpdate then takes the birth-reward branch, brp_seq.c:475/486): call order brpBirthCreate -> brpResInit -> brpBirthStartPersona(14, 14) -> brpBirthUpdate -> brpResUpdate in flip 11220 follows the code; the forcing produces the call but not the body's behaviour; the word 'Birth' (versus persona shift / evolution: brDataChooseShiftPersona, messages SHIFT0 / SHIFT1) and the picture of the scene were not witnessed
// FUN_0024A7F0
void brpBirthCreate(void)
{
    BrpBirthWork* work;

    work = (BrpBirthWork*)BRP_BIRTH_ALLOC(0xC570, 0x40000);
    gcResInit(work->cameraWork);
    sflResInit(&work->sflResources);
    brpResInit(&work->resourceWork);
    sflGroundInit(&work->renderWork);
    work->flags = 0;
    work->state = 0;
    gBrpBirthWork = work;
}










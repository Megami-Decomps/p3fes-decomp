#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Result/br_persona.h"
#include "Event/Fcl/fclMiscTypes.h"


static BrPersonaWork* sBrPersona; // 007ce380

DatPersonaWork* FUN_001749a0(u32 personaId);

// FUN_00264d80
void brPersonaInit(BrPersonaWork* work)
{
    K_ASSERT(sBrPersona == NULL, 0x2d);
    work->flags = 0;
    sBrPersona = work;
}

// FUN_00264dd0
void brPersonaShutdown(void)
{
    K_ASSERT(sBrPersona != NULL, 0x27);
    if (sBrPersona->flags & 1) {
        brPersonaDestroy();
    }
    sBrPersona = NULL;
}

// FUN_00264e30
void brPersonaLoad(u32 personaId)
{
    BrPersonaWork* work;
    DatPersonaWork* resource;
    KwlnTask* task;

    K_ASSERT(sBrPersona != NULL, 0x27);
    work = sBrPersona;
    work->personaId = (u16)personaId;
    resource = FUN_001749a0(personaId);
    task = FUN_003c9850(0, 0, 0, 0);
    work->task = task;
    fclMisc003c9b00(task, resource, NULL);
    fclMesWindowSetUserData(work->task, -1);
    FUN_003c9d00(work->task, 8);
    work->flags |= 1;
}

// FUN_00264ef0
void brPersonaSetPersona(u32 personaId)
{
    BrPersonaWork* work;
    DatPersonaWork* resource;

    K_ASSERT(sBrPersona != NULL, 0x27);
    work = sBrPersona;
    K_ASSERT(work->personaId != (u16)personaId, 0x59);
    resource = FUN_001749a0(personaId);
    fclMisc003c9b00(work->task, resource, NULL);
}

// FUN_00264f90
void brPersonaDestroy(void)
{
    BrPersonaWork* work;

    K_ASSERT(sBrPersona != NULL, 0x27);
    work = sBrPersona;
    kwlnTaskDestroyWithHierarchy(work->task);
    work->flags &= 0xfffffffe;
}

// FUN_00264ff0
KwlnTask* brPersonaGetResource(void)
{
    K_ASSERT(sBrPersona != NULL, 0x27);
    return sBrPersona->task;
}

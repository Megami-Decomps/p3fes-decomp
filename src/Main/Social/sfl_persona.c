#include "rw/rwcore.h"
#include "Event/Fcl/fclStatusIds.h"
#include "Main/Social/sfl_ids.h"
#include "Utils.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Social/sfl_persona.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "libc.h"


static SflPersonaWork* sSflPersona; // 007ce3e8


extern void* datPersonaGetHeroPersonaById(u32 personaId);
extern void datPersonaInit(void* dst, u32 id);

// FUN_0027BB50
void sflPersonaInit(SflPersonaWork* work)
{
    K_ASSERT(sSflPersona == NULL, 0x30);
    work->flags = 0;
    sSflPersona = work;
}

// FUN_0027BBA0
void sflPersonaShutdown(void)
{
    K_ASSERT(sSflPersona != NULL, 0x29);
    if ((sSflPersona->flags & (u32)SFL_PERSONA_ACTIVE) != 0) {
        sflPersonaDestroy();
    }
    sSflPersona = NULL;
}

// FUN_0027BC00
void sflPersonaLoad(u32 id)
{
    SflPersonaWork* work;
    void* data;
    u8 fallback[0x40];

    K_ASSERT(sSflPersona != NULL, 0x29);
    work = sSflPersona;
    work->personaId = (u16)id;
    data = datPersonaGetHeroPersonaById((u32)id);
    if (data == NULL) {
        memset(fallback, 0, 0x34);
        datPersonaInit(fallback, (u32)id);
        data = fallback;
    }
    work->resource = psStatusStart(NULL, 0, 5, 5);
    psStatusSetPreview(work->resource, data, NULL);
    psStatusSetPersonaTint(work->resource, (u32)-1);
    psStatusSetStateON(work->resource, PS_STATUS_FADE_IN);
    psStatusSetLabelMode(work->resource, 1);
    work->flags |= SFL_PERSONA_LOADING;
    work->flags |= SFL_PERSONA_ACTIVE;
}

// FUN_0027BD10
void sflPersonaSetPersona(u32 id)
{
    SflPersonaWork* work;
    void* data;
    u8 fallback[0x34];

    K_ASSERT(sSflPersona != NULL, 0x29);
    work = sSflPersona;
    if (work->personaId == (u16)id) {
        K_ASSERT(false, 0x6b);
    }
    work->personaId = (u16)id;
    data = datPersonaGetHeroPersonaById(id);
    if (data == NULL) {
        memset(fallback, 0, 0x34);
        datPersonaInit(fallback, id);
        data = fallback;
    }
    psStatusSetPreview(work->resource, data, NULL);
    work->flags |= SFL_PERSONA_LOADING;
}

// FUN_0027BDF0
void sflPersonaDestroy(void)
{
    SflPersonaWork* work;

    K_ASSERT(sSflPersona != NULL, 0x29);
    work = sSflPersona;
    kwlnTaskDestroyWithHierarchy(work->resource);
    work->flags &= ~1u;
}

/* Per-frame update of the persona details page: when the psStatus resource has loaded (flag 2) starts a 5-frame entry
 * transition (flag 4), and counts the 5-frame entry / exit transitions (flags 4 and 8) down. */
// FUN_0027BE50
void sflPersonaUpdate(void)
{
    SflPersonaWork* work;

    K_ASSERT(sSflPersona != NULL, 0x29);
    work = sSflPersona;
    if (((~work->flags) & 1) == 0) {
        if ((work->flags & SFL_PERSONA_LOADING) != 0 && psStatusIsLoaded(work->resource) != 0) {
            work->flags &= ~2u;
            work->timer = 0;
            work->flags |= SFL_PERSONA_ENTERING;
        }
        if ((work->flags & SFL_PERSONA_ENTERING) != 0) {
            if ((s32)work->timer < 5) {
                work->timer++;
            } else {
                work->flags &= ~4u;
            }
        }
        if ((work->flags & SFL_PERSONA_EXITING) != 0) {
            if ((s32)work->timer < 5) {
                work->timer++;
            } else {
                work->flags &= ~8u;
            }
        }
    }
}

// FUN_0027BF60
u32 sflPersonaIsLoading(void)
{
    K_ASSERT(sSflPersona != NULL, 0x29);
    return sSflPersona->flags & SFL_PERSONA_LOADING;
}

// FUN_0027BFB0
void sflPersonaStartExitTransition(void)
{
    SflPersonaWork* work;

    K_ASSERT(sSflPersona != NULL, 0x29);
    work = sSflPersona;
    psStatusSetStateON(work->resource, PS_STATUS_FADE_OUT);
    work->timer = 0;
    work->flags |= SFL_PERSONA_EXITING;
}

// FUN_0027C020
u32 sflPersonaIsTransitioning(void)
{
    u32 flags;

    K_ASSERT(sSflPersona != NULL, 0x29);
    flags = sSflPersona->flags;
    return (flags & 4u) != 0 || (flags & 8u) != 0;
}

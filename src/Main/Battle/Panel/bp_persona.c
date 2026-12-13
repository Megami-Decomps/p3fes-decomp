#include "Main/Battle/Panel/bs_root.h"
#include "Event/Fcl/fclStatusIds.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "rw/rwplcore.h"

#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Panel/bp_persona.h"
#include "libm.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Main/Battle/Panel/bp_rootIds.h"
typedef struct OpTitleSlot
{
    u32 flag;           /* 0x000 */
    u8 pad_004[0x0c];
    u8 quad[0x100];     /* 0x010 */
    u32 flag2;          /* 0x110 */
    u8 pad_114[0x0c];
} OpTitleSlot;

typedef struct OpTitleStar
{
    u32 value;          /* 0x00 */
    u32 delay;          /* 0x04 */
} OpTitleStar;

typedef struct OpTitleWork
{
    u32 flags;                  /* 0x0000 */
    s32 timer;                  /* 0x0004 */
    s32 mode;                   /* 0x0008 */
    u8 pad_00c[4];
    u8 quads[6][0x100];         /* 0x0010 */
    OpTitleSlot slots[9];       /* 0x0610 */
    u8 pad_1030[4];
    OpTitleStar stars[3];       /* 0x1034 */
} OpTitleWork;

static BpPersonaWork* sBpPersona; // DAT_007ce398
DatPersonaWork* datPersonaGetHeroPersonaById(u32 personaId);





#define BSROOT_INIT_TMXCOUNT 2

// `bpTexCreateFromSpr` returns an opaque rush-panel sprite resource.
static void* sRushTexture;                        // 007ce3a8
static RwRaster* sRasters[BSROOT_INIT_TMXCOUNT]; // 007ce3a0

// FUN_00266EB0
void bpPersonaInit(BpPersonaWork* work)
{
    K_ASSERT(sBpPersona == NULL, 0x2b);
    work->flags = 0;
    sBpPersona = work;
}

// FUN_00266f00
void bpPersonaShutdown(void)
{
    K_ASSERT(sBpPersona != NULL, 0x24);
    if (sBpPersona->flags & BP_PERSONA_FLAG_HAS_STATUS_TASK) {
        bpPersonaDestroy();
    }
    sBpPersona = NULL;
}

// FUN_00266F60
void bpPersonaLoad(u32 persona)
{
    BpPersonaWork* work;
    DatPersonaWork* message;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    work->persona = (u16)persona;
    message = datPersonaGetHeroPersonaById(persona);
    work->window = psStatusStart(0, 0, 5, 0);
    psStatusSetPreview(work->window, message, 0);
    psStatusSetPersonaTint(work->window, -1);
    psStatusSetStateON(work->window, PS_STATUS_FADE_IN);
    if ((u16)datPersonaCountHeroPersonas() > 1)
    {
        psStatusSetLabelMode(work->window, 1);
    }
    else
    {
        psStatusSetLabelMode(work->window, 0);
    }
    work->flags |= BP_PERSONA_FLAG_STATUS_CHECK_PENDING;
    work->flags |= BP_PERSONA_FLAG_HAS_STATUS_TASK;
}










// FUN_00267070
void bpPersonaSetPersona(u32 persona)
{
    BpPersonaWork* work;
    DatPersonaWork* message;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    K_ASSERT(sBpPersona->persona != (u16)persona, 0x5c);
    work->persona = persona;
    message = datPersonaGetHeroPersonaById(persona);
    psStatusSetPreview(work->window, message, 0);
    work->flags |= BP_PERSONA_FLAG_STATUS_CHECK_PENDING;
}

// FUN_00267120
void bpPersonaDestroy(void)
{
    BpPersonaWork* work;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    kwlnTaskDestroyWithHierarchy(work->window);
    work->flags &= ~(u32)BP_PERSONA_FLAG_HAS_STATUS_TASK;
}

// FUN_00267180
void bpPersonaUpdate(void)
{
    BpPersonaWork* work;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    if ((~work->flags & 1) == 0 && (work->flags & BP_PERSONA_FLAG_STATUS_CHECK_PENDING) != 0 && psStatusIsLoaded(work->window) != 0) {
        work->flags &= ~(u32)BP_PERSONA_FLAG_STATUS_CHECK_PENDING;
    }
}


// FUN_00267210
u32 bpPersonaIsLoading(void)
{
    K_ASSERT(sBpPersona != NULL, 0x24);
    return sBpPersona->flags & BP_PERSONA_FLAG_STATUS_CHECK_PENDING;
}
// FUN_00267260
void bsRootInit(void)
{
    HCdvd* cdvd;
    s32 contentId;
    void* file;
    u32 fileSize;

    cdvd = H_Cdvd_Request("battle/panel/bs_init.bin", HCDVD_FILENORMAL); // BUG: should be 'HCDVD_FILEARCHIVE'
    H_Cdvd_ReadSync(cdvd);

    for (contentId = 0; contentId < BSROOT_INIT_MAX; contentId++)
    {
        file = H_Cdvd_ArchiveGetFile(cdvd, contentId, &fileSize);

        switch (contentId)
        {
            case BSROOT_INIT_PCADVANTAGE:
                sRasters[contentId] = bpTexCreateTmxRaster(file);
                break;
            case BSROOT_INIT_ECADVANTAGE:
                sRasters[contentId] = bpTexCreateTmxRaster(file);
                break;

            case BSROOT_INIT_RUSH:
                sRushTexture = bpTexCreateFromSpr(file);
                break;
        }
    }

    H_Cdvd_Destroy(cdvd);
}

// FUN_00267370
RwRaster* bsRootGetRaster(u32 id)
{
    return sRasters[id];
}

// FUN_00267390
void* bsRootGetRushTexture(void)
{
    return sRushTexture;
}

// W419 negative probe: gFloat0p787 float-array .sdata alias left opTitleUpdate at nd3280/6340B, window6640B, rate51.74%; reverted.
/* W455 retail state-1 dispatch keeps the polygon transform path out of line;
 * the explicit switch preserves that decoded branch skeleton. */
/* W420 verified: scoped mesh temporaries and declaration order reduced opTitleCreateMesh nd361/772B to nd353/772B, window784B; rate46.76% to45.73%. */

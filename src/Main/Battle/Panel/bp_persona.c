#include "Main/Battle/Panel/bs_root.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "rw/rwplcore.h"

#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Panel/bp_persona.h"
#include "libm.h"
typedef int (*code)(...);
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

typedef struct BpPersonaWork
{
    u32 flags;      /* 0x00. 1 window created, 2 window loading */
    u32 window;     /* 0x04. message window task */
    u16 persona;    /* 0x08 */
    u16 pad_0a;
} BpPersonaWork;

static BpPersonaWork* sBpPersona; // DAT_007ce398
long fclMisc003c9ab0();
u32 FUN_001749a0(u32 param_1);
u32 FUN_003c9850(u32 param_1, u32 param_2, u32 param_3, u32 param_4);
void fclMisc003c9b00(u32 param_1, u32 param_2, u32 param_3);
void fclMesWindowSetUserData(u32 param_1, s64 param_2);
void FUN_003c9d00(u32 param_1, u32 param_2);
void FUN_003c9e00(u32 param_1, u32 param_2);
u32 FUN_001749a0();
void fclMisc003c9b00();





#define BSROOT_INIT_TMXCOUNT 2

// `bpTex0021c9f0` returns an opaque rush-panel sprite resource.
static void* sRushRaster;                        // 007ce3a8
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
    if (sBpPersona->flags & 1) {
        bpPersonaDestroy();
    }
    sBpPersona = NULL;
}

// FUN_00266F60
void bpPersonaLoad(u32 persona)
{
    BpPersonaWork* work;
    u32 message;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    work->persona = (u16)persona;
    message = FUN_001749a0(persona);
    work->window = FUN_003c9850(0, 0, 5, 0);
    fclMisc003c9b00(work->window, message, 0);
    fclMesWindowSetUserData(work->window, (s64)-1);
    FUN_003c9d00(work->window, 8);
    if ((u16)FUN_001756f0() > 1)
    {
        FUN_003c9e00(work->window, 1);
    }
    else
    {
        FUN_003c9e00(work->window, 0);
    }
    work->flags |= 2;
    work->flags |= 1;
}










// FUN_00267070
void bpPersonaSetPersona(u32 persona)
{
    BpPersonaWork* work;
    u32 message;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    K_ASSERT(sBpPersona->persona != (u16)persona, 0x5c);
    work->persona = persona;
    message = FUN_001749a0(persona);
    fclMisc003c9b00(work->window, message, 0);
    work->flags |= 2;
}

// FUN_00267120
void bpPersonaDestroy(void)
{
    BpPersonaWork* work;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    kwlnTaskDestroyWithHierarchy((KwlnTask*)work->window);
    work->flags &= 0xfffffffe;
}

// FUN_00267180
void bpPersonaUpdate(void)
{
    BpPersonaWork* work;

    K_ASSERT(sBpPersona != NULL, 0x24);
    work = sBpPersona;
    if ((~work->flags & 1) == 0 && (work->flags & 2) != 0 && fclMisc003c9ab0(work->window) != 0) {
        work->flags &= 0xfffffffd;
    }
}


// FUN_00267210
u32 bpPersonaIsLoading(void)
{
    K_ASSERT(sBpPersona != NULL, 0x24);
    return sBpPersona->flags & 2;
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
                sRushRaster = bpTex0021c9f0(file);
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
void* bsRootGetRushRaster(void)
{
    return sRushRaster;
}

// W419 negative probe: gFloat0p787 float-array .sdata alias left opTitle00267430 at nd3280/6340B, window6640B, rate51.74%; reverted.
/* W455 retail state-1 dispatch keeps the polygon transform path out of line;
 * the explicit switch preserves that decoded branch skeleton. */
/* W420 verified: scoped mesh temporaries and declaration order reduced opTitle00269690 nd361/772B to nd353/772B, window784B; rate46.76% to45.73%. */

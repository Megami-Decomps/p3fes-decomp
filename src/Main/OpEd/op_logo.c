#include "rw/rwcore.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_fade.h"
#include "Main/OpEd/op_res.h"
#include "Main/OpEd/op_root.h"
#include "h_pad.h"
#include "Main/Battle/Panel/bp_tex.h"

extern void opFadeStartOut(void);

extern void opFadeStartIn(void);

/* OpLogoWork::phase: the logo fades in, is held and fades out (opLogoUpdate switches on it). */
typedef enum OpLogoPhase
{
    OPLOGO_PHASE_FADE_IN  = 0, /* waits for opFadeIsRunning() == 0 */
    OPLOGO_PHASE_HOLD     = 1, /* 75 frames or a button */
    OPLOGO_PHASE_FADE_OUT = 2 /* waits for the fade to the cover colour */
} OpLogoPhase;

typedef struct OpLogoWork
{
    u32 flags;                 /* 0x0000 */
    u32 state;                 /* 0x0004 */
    u32 pad_08;                /* 0x0008 */
    u32 pad_0c;                /* 0x000c */
    RwIm2DVertex render[4];    /* 0x0010 */
    u32 holdFrames;            /* 0x0110. Frames the current logo has been held (phase 1 ends at 0x4b or on a press) */
    u32 phase;                 /* 0x0114 */
} OpLogoWork;

static OpLogoWork* sOpLogo; // puGpffffb6c0

// FUN_00269cc0
void opLogoInit(OpLogoWork* work)
{
    K_ASSERT(sOpLogo == NULL, 0x33);
    work->flags = 0;
    sOpLogo = work;
}

// FUN_00269d10
void opLogoShutdown(void)
{
    K_ASSERT(sOpLogo != NULL, 0x2c);
    sOpLogo = NULL;
}

/* Per-frame opening logo sequence: two logo screens one after the other (opResGetLogoRaster 0 = OPRES_LOGO_ATLUS,
 * then 1 = OPRES_LOGO_CRI), each fading in, held for 75 frames or until a button, and faded out; clears the
 * running flag after the second. */
// FUN_00269D50
void opLogoUpdate(void)
{
    OpLogoWork* work;
    s32 phase;
    u32 input;

    K_ASSERT(sOpLogo != NULL, 0x2c);
    work = sOpLogo;
    if ((~work->flags & 1) != 0)
    {
        return;
    }

    switch (work->state)
    {
        case 0:
            phase = work->phase;
            switch (phase)
            {
                case OPLOGO_PHASE_FADE_IN:
                    if (opFadeIsRunning() == 0)
                    {
                        work->holdFrames = 0;
                        work->phase = OPLOGO_PHASE_HOLD;
                        return;
                    }
                    break;
                case OPLOGO_PHASE_HOLD:
                    work->holdFrames++;
                    input = !gPads[HPAD_PORT_1].btn.justPressed;
                    if (input != 0 && (s32)work->holdFrames < 0x4b)
                    {
                        break;
                    }
                    opFadeStartIn();
                    work->phase = OPLOGO_PHASE_FADE_OUT;
                    return;
                case OPLOGO_PHASE_FADE_OUT:
                    if (opFadeIsRunning() == 0)
                    {
                        opFadeStartOut();
                        work->phase = OPLOGO_PHASE_FADE_IN;
                        work->state = 1;
                        return;
                    }
                    break;
            }
            break;
        case 1:
            phase = work->phase;
            switch (phase)
            {
                case OPLOGO_PHASE_FADE_IN:
                    if (opFadeIsRunning() == 0)
                    {
                        work->holdFrames = 0;
                        work->phase = OPLOGO_PHASE_HOLD;
                        return;
                    }
                    break;
                case OPLOGO_PHASE_HOLD:
                    work->holdFrames++;
                    input = !gPads[HPAD_PORT_1].btn.justPressed;
                    if (input != 0 && (s32)work->holdFrames < 0x4b)
                    {
                        break;
                    }
                    opFadeStartIn();
                    work->phase = OPLOGO_PHASE_FADE_OUT;
                    return;
                case OPLOGO_PHASE_FADE_OUT:
                    if (opFadeIsRunning() == 0)
                    {
                        work->flags &= ~1;
                    }
                    break;
            }
            break;
    }
}

/* Draws the current opening logo quad (raster 0 or 1) with the 2D render states. */
// FUN_00269F50
void opLogoDraw(void)
{
    OpLogoWork* work;
    RwRaster* raster;

    K_ASSERT(sOpLogo != NULL, 0x2c);
    work = sOpLogo;
    if ((~work->flags & 1) != 0)
    {
        return;
    }

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    switch (work->state)
    {
        case 0:
            raster = opResGetLogoRaster(0);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            RwIm2DRenderTriangle(work->render, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->render, 4, 0, 2, 3);
            break;
        case 1:
            raster = opResGetLogoRaster(1);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            RwIm2DRenderTriangle(work->render, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->render, 4, 0, 2, 3);
            break;
    }
}

/* Prepares the logo quad (640 x 448, white), starts the cover fade-out and the first logo (state 0, phase 0) and
 * marks the part active. */
// FUN_0026A0F0
void opLogoStartRaster(void)
{
    OpLogoWork* work;
    f32 layout[4];
    u8 color[4];

    K_ASSERT(sOpLogo != NULL, 0x2c);
    work = sOpLogo;
    (void)opResGetLogoRaster(0);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 0.625f;
    layout[3] = 0.875f;
    bpTexSetQuadUvCorners(work->render, layout);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 640.0f;
    layout[3] = 448.0f;
    bpTexSetQuadRect(work->render, layout);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadColor(work->render, color);
    opFadeSetStartStateAndDuration(0x14);
    opFadeStartOut();
    work->phase = OPLOGO_PHASE_FADE_IN;
    work->state = 0;
    work->flags |= 1;
}

// FUN_0026a1e0
u32 opLogoIsRunning(void)
{
    K_ASSERT(sOpLogo != NULL, 0x2c);
    return sOpLogo->flags & 1;
}

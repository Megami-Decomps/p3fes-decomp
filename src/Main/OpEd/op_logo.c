#include "rw/rwcore.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_fade.h"
#include "Main/OpEd/op_res.h"
#include "h_pad.h"
#include "Main/Battle/Panel/bp_tex.h"

extern void func_00271e10(void);

extern void func_00271db0(void);

typedef struct OpLogoWork
{
    u32 flags;                 /* 0x0000 */
    u32 state;                 /* 0x0004 */
    u32 unk_08;                /* 0x0008 */
    u32 unk_0c;                /* 0x000c */
    RwIm2DVertex render[4];    /* 0x0010 */
    u32 unk_110;               /* 0x0110 */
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
void opLogo00269d10(void)
{
    K_ASSERT(sOpLogo != NULL, 0x2c);
    sOpLogo = NULL;
}

// FUN_00269D50
void opLogo00269d50(void)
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
                case 0:
                    if (func_00271e70() == 0)
                    {
                        work->unk_110 = 0;
                        work->phase = 1;
                        return;
                    }
                    break;
                case 1:
                    work->unk_110++;
                    input = !gPads[HPAD_PORT_1].btn[0].justPressed;
                    if (input != 0 && (s32)work->unk_110 < 0x4b)
                    {
                        break;
                    }
                    func_00271db0();
                    work->phase = 2;
                    return;
                case 2:
                    if (func_00271e70() == 0)
                    {
                        func_00271e10();
                        work->phase = 0;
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
                case 0:
                    if (func_00271e70() == 0)
                    {
                        work->unk_110 = 0;
                        work->phase = 1;
                        return;
                    }
                    break;
                case 1:
                    work->unk_110++;
                    input = !gPads[HPAD_PORT_1].btn[0].justPressed;
                    if (input != 0 && (s32)work->unk_110 < 0x4b)
                    {
                        break;
                    }
                    func_00271db0();
                    work->phase = 2;
                    return;
                case 2:
                    if (func_00271e70() == 0)
                    {
                        work->flags &= ~1;
                    }
                    break;
            }
            break;
    }
}

// FUN_00269F50
void opLogo00269f50(void)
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
    func_0021eae0(work->render, layout);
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
    opFadeStart(0x14);
    func_00271e10();
    work->phase = 0;
    work->state = 0;
    work->flags |= 1;
}

// FUN_0026a1e0
u32 opLogo0026a1e0(void)
{
    K_ASSERT(sOpLogo != NULL, 0x2c);
    return sOpLogo->flags & 1;
}

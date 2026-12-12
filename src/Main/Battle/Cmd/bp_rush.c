#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Cmd/bp_rush.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bs_root.h"
#include "rw/rwcore.h"
#include "Main/Battle/Panel/bp_rootIds.h"







/* Recovered battle-misc support prelude */
extern f32 FUN_0052e6d8(f32 angle);
extern f32 FUN_0052e878(f32 angle);





// FUN_0025cf00
void bpRushInit(BpRushWork* work)
{
    work->flags = 0;
    gBpRushWork = work;
}
// FUN_0025cf10
void bpRushShutdown(void)
{
    gBpRushWork = 0;
}

/* Set up the rush prompt quads and spinner.
 * Asserts gBpRushWork (retail assert file bp_rush.c), sets the main quad and the 7 spinner quads to rush raster
 * frames 0/1 (bsRootGetRushRaster), visibilities and spinFrame to 0, bpRushUpdateGeometry. */
// FUN_0025CF20
void bpRushSetup(void)
{
    u32 flags;
    BpRushWork* dialog;
    int i;
    void* resource;
    void* image;

    if (gBpRushWork == NULL)
    {
        K_Assert("bp_rush.c", 0x32);
    }
    dialog = gBpRushWork;
    resource = bsRootGetRushRaster();
    image = bpTexGetFrame(resource, 0);
    bpTexSetQuadFrame(&dialog->mainQuad, image);
    resource = bpTexGetFrame(resource, 1);
    for (i = 0; i < 7; i++)
    {
        bpTexSetQuadFrame(&dialog->spinnerQuads[i], resource);
    }
    dialog->mainVisibility = 0;
    dialog->spinnerVisibility = 0;
    dialog->spinFrame = 0;
    flags = dialog->flags;
    dialog->flags = flags & 0xfffffffd;
    dialog->flags = flags & 0xfffffffd | 4;
    FUN_0025d130();
    dialog->flags |= BP_RUSH_FLAG_ACTIVE;
}

/* Per-flip update of the All-Out Attack ('rush') prompt: spinFrame cycles 0..9, mainVisibility fades 0..16 (down
 * while flags 0x10 or 0x20 is set) and spinnerVisibility 0..10 (up while flag 0x40), then bpRushUpdateGeometry. */
// FUN_0025d020
void bpRushUpdate(void)
{
    BpRushWork* work;
    u32 v;

    K_ASSERT(gBpRushWork != NULL, 0x32);
    work = gBpRushWork;
    if ((~gBpRushWork->flags & 1) == 0) {
        v = work->spinFrame;
        work->spinFrame = v + 1;
        work->spinFrame = (int)(v + 1) % 10;
        if ((work->flags & BP_RUSH_FLAG_HIDE) != 0 || (work->flags & BP_RUSH_FLAG_SECONDARY_HIDE) != 0) {
            if (0 < work->mainVisibility) {
                work->mainVisibility =
                    work->mainVisibility - 1;
            }
        } else if (work->mainVisibility < 0x10) {
            work->mainVisibility =
                work->mainVisibility + 1;
        }
        if ((work->flags & BP_RUSH_FLAG_SHOW_SPINNER) != 0) {
            if (work->spinnerVisibility < 10) {
                work->spinnerVisibility =
                    work->spinnerVisibility + 1;
            }
        } else if (0 < work->spinnerVisibility) {
            work->spinnerVisibility =
                work->spinnerVisibility - 1;
        }
        bpRushUpdateGeometry();
    }
}

/* Place the rush prompt's quads: the main quad at (41, 379) with alpha from mainVisibility, and seven spinner quads
 * on a circle (radius 20 * the two visibilities) that rotates with spinFrame / 10 turns; sine/cosine through
 * FUN_0052e878 / FUN_0052e6d8. */
// FUN_0025D130
void bpRushUpdateGeometry(void)
{
    BpRushWork* work;
    void* texture;
    BpTexFrameData* frame;
    s32 i;
    RwIm2DVertex* quad;
    f32 scaleX;
    f32 scaleY;
    f32 angleBase;
    f32 spin;
    f32 alpha;
    f32 width;
    f32 cosine;
    f32 angle;
    f32 sine;
    f32 colorValue;
    BpTexGeometry rect;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } color;
    if (gBpRushWork == (BpRushWork*)0x0) {
        K_Assert("bp_rush.c", 0x32);
    }
    work = gBpRushWork;
    texture = bsRootGetRushRaster();
    scaleX = (f32)work->mainVisibility / 16.0f;
    scaleY = (f32)work->spinnerVisibility / 10.0f;

    frame = bpTexGetFrame(texture, 0);
    rect[0] = 41.0f;
    rect[1] = 379.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->mainQuad.vertices, rect);

    color.r = 0xff;
    color.g = 0xff;
    color.b = 0xff;
    colorValue = scaleX * 255.0f;
    color.a = (u8)colorValue;
    bpTexSetQuadColor(work->mainQuad.vertices, &color.r);
    spin = (f32)work->spinFrame / 10.0f;
    frame = bpTexGetFrame(texture, 1);
    i = 0;
    angleBase = 6.2831855f * spin;
    width = scaleX * scaleY * 20.0f;
    alpha = colorValue * scaleY;
    while (i < 7) {
        quad = work->spinnerQuads[i].vertices;
        angle = angleBase + (6.2831855f * (f32)i) / 7.0f;
        cosine = width * FUN_0052e6d8(angle);
        sine = width * FUN_0052e878(angle);
        rect[0] = ((35.0f + cosine) + 6.0f) + 4.0f;
        rect[1] = ((366.0f + sine) + 13.0f) + 4.0f;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(quad, rect);

        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = (u8)alpha;
        bpTexSetQuadColor(quad, &color.r);
        i = i + 1;
    }
}

/* measured: bpRushDraw nd 377 -> 0 with opt_propagation off (the callback table addresses stay in saved registers). */
#pragma push
#pragma opt_propagation off
/* Draw the rush prompt while its flag 1 is set: the seven spinner quads (rush raster frame 1) with a different
 * alpha-test state, then the main quad (frame 0). */
// FUN_0025D470
void bpRushDraw(void)
{
    BpRushWork* rush;
    void* context;
    RwRaster* raster;
    s32 i;
    RwIm2DVertex* quadVertices;

    if (gBpRushWork == (BpRushWork*)0x0) {
        K_Assert("bp_rush.c", 0x32);
    }
    rush = gBpRushWork;
    context = bsRootGetRushRaster();
    if ((~rush->flags & 1) == 0) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        raster = bpTexGetFrameRaster(bpTexGetFrame(context, 1));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RpSkyRenderStateSet(3, (void*)0x71801);
        RpSkyRenderStateSet(2, (void*)0x48);
        for (i = 0; i < 7; i = i + 1) {
            quadVertices = rush->spinnerQuads[i].vertices;
            RwIm2DRenderTriangle(quadVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quadVertices, 4, 0, 2, 3);
        }
        raster = bpTexGetFrameRaster(bpTexGetFrame(context, 0));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        RwIm2DRenderTriangle(rush->mainQuad.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(rush->mainQuad.vertices, 4, 0, 2, 3);
    }
}
#pragma pop

// FUN_0025d6c0
void bpRushRequestHide(void)
{
    K_ASSERT(gBpRushWork != NULL, 0x32);
    gBpRushWork->flags |= BP_RUSH_FLAG_HIDE;
}

// FUN_0025d710
void bpRushClearHideRequest(void)
{
    K_ASSERT(gBpRushWork != NULL, 0x32);
    gBpRushWork->flags &= ~(u32)BP_RUSH_FLAG_HIDE;
}

// FUN_0025d760
void bpRushRequestSecondaryHide(void)
{
    K_ASSERT(gBpRushWork != NULL, 0x32);
    gBpRushWork->flags |= BP_RUSH_FLAG_SECONDARY_HIDE;
}

/* Recovered battle-misc harvest: 0x0025D470-0x0025D470 */
// FUN_0025d7b0
void bpRushClearSecondaryHideRequest(void)
{
    K_ASSERT(gBpRushWork != NULL, 0x32);
    gBpRushWork->flags &= ~(u32)BP_RUSH_FLAG_SECONDARY_HIDE;
}

/* Recovered battle-misc harvest: 0x0025D130-0x0025D130 */
// FUN_0025d800
void bpRushShowSpinner(void)
{
    K_ASSERT(gBpRushWork != NULL, 0x32);
    gBpRushWork->flags |= BP_RUSH_FLAG_SHOW_SPINNER;
}




/* Recovered battle-misc support prelude */








/* Recovered from the battle-misc range 0x0025BE60-0x0025CF20.
 *
 * The remaining difference is the operand order of a commutative multiply:
 * this emits `mul.s $f20, $f20, $f0` where retail has
 * `mul.s $f20, $f0, $f20`. MWCCPS2 b210 canonicalizes the source form, so no
 * arrangement of the C expression reproduces retail's order.
 */








// FUN_0025d850
void bpRushHideSpinner(void)
{
    K_ASSERT(gBpRushWork != NULL, 0x32);
    gBpRushWork->flags &= ~(u32)BP_RUSH_FLAG_SHOW_SPINNER;
}

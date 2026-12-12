#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Social/sfl_psel2.h"
#include "Kernel/Kwln/kwln.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"

#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Result/br_item.h"
#include "Main/Social/sfl_psel.h"
#include "Main/Social/sfl_res.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "libc.h"
void* brItemUpdateStockOverBgTask(KwlnTask* task);
void brItemDestroyStockOverBgTask(KwlnTask* task);
typedef void (*SflPselStateCallback)(u32 state, u32 value);
typedef void (*SflPselDrawCallback)(void* quad, u32 layer, u32 group, u32 pass, u32 blend);





/* Recovered battle-misc support prelude */
void brItemUpdateStockOverBg(void);
void brItemDrawStockOverBg(void);
void maestroBlobGetEntryUvRect(MaestroBlobNode* sprite, s32 entryIndex, f32* uv);

static BrItemWork* sBrItem; // DAT_007ce370
static u32 sBrItem374; // DAT_007ce374
void brItemStartStockOverBgIntro();


/* Set up the quads of the item stock overflow overlay from its sprite blob.
 * Stores the sprite blob, sets the item, text, number and icon quads from blob frames 0x34, 0x35, 0x36, 0x3a
 * (maestroBlobSetQuad) with draw depths, the triangle depth, starts the intro (brItemStartStockOverBgIntro) and flags |= 1. */
// Provisional name: never ran; 'stock overflow overlay' reading of the br_item unit (callers: the camp trade discard task and the item stock code)
// FUN_0025d8a0
void brItemSetupQuads(MaestroBlobNode* sprite)
{
    BrItemWork* work;
    f32 depth;
    f32 triDepth;

    K_ASSERT(sBrItem != NULL, 0x75);
    work = sBrItem;
    work->sprite = sprite;
    maestroBlobSetQuad(work->itemQuad, sprite, 0x34);
    depth = bpTexGetDepth(0x1e);
    bpTexSetQuadDepth(work->itemQuad, depth);
    maestroBlobSetQuad(work->textQuad, work->sprite, 0x35);
    depth = bpTexGetDepth(0x1e);
    bpTexSetQuadDepth(work->textQuad, depth);
    maestroBlobSetQuad(work->numQuad, work->sprite, 0x36);
    depth = bpTexGetDepth(0x1e);
    bpTexSetQuadDepth(work->numQuad, depth);
    maestroBlobSetQuad(work->iconQuad, work->sprite, 0x3a);
    depth = bpTexGetDepth(0x32);
    bpTexSetQuadDepth(work->iconQuad, depth);
    triDepth = bpTexGetDepth(0x32);
    work->tri[0].u.els.scrVertex.z = triDepth;
    work->tri[1].u.els.scrVertex.z = triDepth;
    work->tri[2].u.els.scrVertex.z = triDepth;
    brItemStartStockOverBgIntro();
    work->flags |= 1;
}

// Provisional name: The visual entrance is unwitnessed
// FUN_0025d9e0
void brItemStartStockOverBgIntro(void)
{
    BrItemWork* work;

    K_ASSERT(sBrItem != NULL, 0x75);
    work = sBrItem;
    work->timer = 0;
    work->state = 0;
    work->flags |= 2;
}

/* W422 sqrtf(2.0f) replacement at quad[7]: nd3352/4856B -> nd3363/4868B
 * (window4880B), rate worsened from 0.690699 to 0.690748; reverted. */
/* measured: opt_lifetimes on splits `sqrtTwo` (assigned in the then arms and read, never assigned, in the two else arms of the wedge: retail reads an inherited
 * $f22, M.6) and `t` into separate webs; `slide` holds 150.0f ahead of `t` so t * slide issues t first (a literal puts the constant first); `refHeight` makes the
 * re-read text height a variable, which loads 109.0f before the conversion. The square roots are the RenderWare asm macro (rwSqrt, include/rw/rwplcore.h): the sqrt.s result
 * is a named asm operand, which colours after the quotient `t` as retail does (the libm sqrtf gives the reverse, 5 edits). */
#pragma push
#pragma opt_lifetimes on
// Provisional name: The wedge/quad composition has not been seen
// FUN_0025DA30
void brItemUpdateStockOverBg(void)
{
    BrItemWork* work;
    f32 slide;
    f32 sqrtTwo; /* uninitialised in retail: the two else arms of the wedge read $f22 (0x0025E2A4-0x0025E2E8, 0x0025E3F8-0x0025E448) before any write in this function */
    f32 alpha;
    f32 t;
    f32 rect[8];
    u8 color[4];
    s32 width;
    s32 height;
    s32 refHeight;
    f32 fromX;
    f32 fromY;
    f32 shift;
    f32 offset;
    f32 edge;

    K_ASSERT(sBrItem != NULL, 0x75);
    work = sBrItem;
    slide = 150.0f;
    switch (work->state) {
    case 0:
        if (work->timer < 10) {
            work->timer++;
        } else {
            work->flags &= ~2;
        }
        break;
    case 1:
        if (work->timer < 10) {
            work->timer++;
        } else {
            work->flags &= ~2;
            work->flags &= ~1;
        }
        break;
    }

    /* item quad */
    width = maestroBlobGetEntryWidth(work->sprite, 0x34);
    height = maestroBlobGetEntryHeight(work->sprite, 0x34);
    switch (work->state) {
    case 0:
        alpha = 1.0f;
        if (work->timer < 5) {
            t = (f32)work->timer / 5.0f;
            offset = 6.0f + (f32)height;
            fromX = 6.0f + offset;
            fromY = 6.0f - offset;
            rect[0] = fromX + t * (6.0f - fromX);
            rect[1] = fromY + t * (6.0f - fromY);
        } else {
            rect[0] = 6.0f;
            rect[1] = 6.0f;
        }
        break;
    case 1:
        if (work->timer < 3) {
            t = (f32)work->timer / 3.0f;
            rect[0] = 6.0f + t * slide;
            rect[1] = 6.0f + t * slide;
            alpha = 1.0f - t;
        } else {
            rect[0] = 156.0f;
            rect[1] = 156.0f;
            alpha = 0.0f;
        }
        break;
    }
    rect[2] = (f32)width;
    rect[3] = (f32)height;
    bpTexSetQuadRect(&work->itemQuad, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(&work->itemQuad, color);

    /* text quad */
    width = maestroBlobGetEntryWidth(work->sprite, 0x35);
    height = maestroBlobGetEntryHeight(work->sprite, 0x35);
    switch (work->state) {
    case 0:
        alpha = 1.0f;
        if (work->timer < 6) {
            t = (f32)work->timer / 6.0f;
            refHeight = maestroBlobGetEntryHeight(work->sprite, 0x35);
            offset = 109.0f + (f32)refHeight;
            fromX = 23.0f + offset;
            fromY = 109.0f - offset;
            rect[0] = fromX + t * (23.0f - fromX);
            rect[1] = fromY + t * (109.0f - fromY);
        } else {
            rect[0] = 23.0f;
            rect[1] = 109.0f;
        }
        break;
    case 1:
        if (work->timer < 3) {
            t = (f32)work->timer / 3.0f;
            rect[0] = 23.0f + t * slide;
            rect[1] = 109.0f + t * slide;
            alpha = 1.0f - t;
        } else {
            rect[0] = 173.0f;
            rect[1] = 259.0f;
            alpha = 0.0f;
        }
        break;
    }
    rect[2] = (f32)width;
    rect[3] = (f32)height;
    bpTexSetQuadRect(&work->textQuad, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(&work->textQuad, color);

    /* number quad */
    width = maestroBlobGetEntryWidth(work->sprite, 0x36);
    height = maestroBlobGetEntryHeight(work->sprite, 0x36);
    switch (work->state) {
    case 0:
        alpha = 1.0f;
        if (work->timer < 6) {
            t = (f32)work->timer / 6.0f;
            refHeight = maestroBlobGetEntryHeight(work->sprite, 0x35);
            offset = 109.0f + (f32)refHeight;
            fromX = 116.0f + offset;
            fromY = 22.0f - offset;
            rect[0] = fromX + t * (116.0f - fromX);
            rect[1] = fromY + t * (22.0f - fromY);
        } else {
            rect[0] = 116.0f;
            rect[1] = 22.0f;
        }
        break;
    case 1:
        if (work->timer < 3) {
            t = (f32)work->timer / 3.0f;
            rect[0] = 116.0f + t * slide;
            rect[1] = 22.0f + t * slide;
            alpha = 1.0f - t;
        } else {
            rect[0] = 266.0f;
            rect[1] = 172.0f;
            alpha = 0.0f;
        }
        break;
    }
    rect[2] = (f32)width;
    rect[3] = (f32)height;
    bpTexSetQuadRect(&work->numQuad, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(&work->numQuad, color);

    /* dark wedge behind the panel */
    switch (work->state) {
    case 0:
        if (work->timer < 8) {
            rwSqrt(&sqrtTwo, 2.0f);
            rect[0] = 320.0f;
            rect[1] = -(640.0f / sqrtTwo) / sqrtTwo;
            rect[2] = -(448.0f / sqrtTwo) / sqrtTwo;
            rect[3] = 224.0f;
            edge = (1088.0f * ((f32)work->timer / 8.0f)) / sqrtTwo;
            rect[4] = rect[2] + edge;
            rect[5] = rect[3] + edge;
            rect[6] = rect[0] + edge;
            rect[7] = rect[1] + edge;
        } else {
            rect[0] = 320.0f;
            rect[1] = -(640.0f / sqrtTwo) / sqrtTwo;
            rect[2] = -(448.0f / sqrtTwo) / sqrtTwo;
            rect[3] = 224.0f;
            edge = 1088.0f / sqrtTwo;
            rect[4] = rect[2] + edge;
            rect[5] = rect[3] + edge;
            rect[6] = rect[0] + edge;
            rect[7] = rect[1] + edge;
        }
        break;
    case 1:
        if (work->timer < 10) {
            t = (f32)work->timer / 10.0f;
            rwSqrt(&sqrtTwo, 2.0f);
            rect[4] = 864.0f;
            rect[5] = 224.0f;
            rect[6] = 320.0f;
            rect[7] = 768.0f;
            shift = (1.0f - t) * (544.0f - (256.0f - 172.5f * sqrtTwo) / sqrtTwo);
            rect[0] = 320.0f - shift;
            rect[1] = 768.0f - shift;
            rect[2] = 864.0f - shift;
            rect[3] = 224.0f - shift;
        } else {
            edge = (1088.0f / sqrtTwo) / sqrtTwo;
            rect[4] = 320.0f + edge;
            rect[5] = edge + -(640.0f / sqrtTwo) / sqrtTwo;
            rect[6] = edge + -(448.0f / sqrtTwo) / sqrtTwo;
            rect[7] = 224.0f + edge;
            rect[0] = rect[6];
            rect[1] = rect[7];
            rect[2] = rect[4];
            rect[3] = rect[5];
        }
        break;
    }
    bpTexSetQuadCorners(&work->bg0, rect);
    bpTexSetQuadDepth(&work->bg0, bpTexGetDepth(0x32));
    color[0] = 0;
    color[1] = 0;
    color[2] = 0;
    color[3] = 0;
    bpTexSetQuadColor(&work->bg0, color);

    /* two bands */
    switch (work->state) {
    case 0:
        rwSqrt(&sqrtTwo, 2.0f);
        rect[0] = 320.0f;
        rect[1] = -(640.0f / sqrtTwo) / sqrtTwo;
        rect[2] = -(448.0f / sqrtTwo) / sqrtTwo;
        rect[3] = 224.0f;
        edge = (216.0f / sqrtTwo) / sqrtTwo;
        rect[4] = rect[2] + edge;
        rect[5] = rect[3] + edge;
        rect[6] = rect[0] + edge;
        rect[7] = rect[1] + edge;
        alpha = 1.0f;
        break;
    case 1:
        rwSqrt(&sqrtTwo, 2.0f);
        if (work->timer < 10) {
            t = (f32)work->timer / 10.0f;
            alpha = 1.0f - t;
            shift = t * (544.0f - ((256.0f / sqrtTwo) - 172.5f) / sqrtTwo);
            offset = 40.0f / sqrtTwo;
            rect[0] = (320.0f - offset) + shift;
            rect[1] = (-320.0f - offset) + shift;
            rect[2] = (-224.0f - offset) + shift;
            rect[3] = (224.0f - offset) + shift;
            edge = (40.0f + 216.0f / sqrtTwo) / sqrtTwo;
            rect[4] = rect[2] + edge;
            rect[5] = rect[3] + edge;
            rect[6] = rect[0] + edge;
            rect[7] = rect[1] + edge;
        } else {
            alpha = 0.0f;
            rect[0] = 0.0f;
            rect[1] = 0.0f;
            rect[2] = 0.0f;
            rect[3] = 0.0f;
            rect[4] = 0.0f;
            rect[5] = 0.0f;
            rect[6] = 0.0f;
            rect[7] = 0.0f;
        }
        break;
    }
    bpTexSetQuadCorners(&work->bg1, rect);
    bpTexSetQuadDepth(&work->bg1, bpTexGetDepth(0x23));
    color[0] = 4;
    color[1] = 0x29;
    color[2] = 0x46;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(&work->bg1, color);

    switch (work->state) {
    case 0:
        rwSqrt(&sqrtTwo, 2.0f);
        rect[0] = 320.0f;
        rect[1] = -320.0f;
        rect[2] = -224.0f;
        rect[3] = 224.0f;
        edge = (256.0f / sqrtTwo) / sqrtTwo;
        rect[4] = rect[2] + edge;
        rect[5] = rect[3] + edge;
        rect[6] = rect[0] + edge;
        rect[7] = rect[1] + edge;
        break;
    case 1:
        t = (f32)work->timer / 10.0f;
        rwSqrt(&sqrtTwo, 2.0f);
        offset = ((256.0f / sqrtTwo) - 172.5f) / sqrtTwo;
        shift = t * (544.0f - offset);
        rect[0] = 320.0f + offset + shift;
        rect[1] = -320.0f + offset + shift;
        rect[2] = -224.0f + offset + shift;
        rect[3] = 224.0f + offset + shift;
        edge = (256.0f / sqrtTwo) / sqrtTwo;
        rect[4] = -224.0f + edge + shift;
        rect[5] = 224.0f + edge + shift;
        rect[6] = 320.0f + edge + shift;
        rect[7] = -320.0f + edge + shift;
        break;
    }
    bpTexSetQuadCorners(&work->bg2, rect);
    bpTexSetQuadDepth(&work->bg2, bpTexGetDepth(0x23));
    color[0] = 0x4F;
    color[1] = 0xA4;
    color[2] = 0xFF;
    color[3] = 0xFF;
    bpTexSetQuadColor(&work->bg2, color);

    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    bpTexSetQuadRect(&work->iconQuad, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = 0xFF;
    bpTexSetQuadColor(&work->iconQuad, color);

    work->tri[0].u.els.scrVertex.x = 517.0f;
    work->tri[0].u.els.scrVertex.y = 448.0f;
    work->tri[1].u.els.scrVertex.x = 640.0f;
    work->tri[1].u.els.scrVertex.y = 325.0f;
    work->tri[2].u.els.scrVertex.x = 640.0f;
    work->tri[2].u.els.scrVertex.y = 448.0f;
    color[0] = 0x4F;
    color[1] = 0xA4;
    color[2] = 0xFF;
    color[3] = 0xFF;
    work->tri[0].u.els.color.r = (f32)color[0];
    work->tri[0].u.els.color.g = (f32)color[1];
    work->tri[0].u.els.color.b = (f32)color[2];
    work->tri[0].u.els.color.a = (f32)color[3];
    work->tri[1].u.els.color.r = (f32)color[0];
    work->tri[1].u.els.color.g = (f32)color[1];
    work->tri[1].u.els.color.b = (f32)color[2];
    work->tri[1].u.els.color.a = (f32)color[3];
    work->tri[2].u.els.color.r = (f32)color[0];
    work->tri[2].u.els.color.g = (f32)color[1];
    work->tri[2].u.els.color.b = (f32)color[2];
    work->tri[2].u.els.color.a = (f32)color[3];
}
#pragma pop

// Provisional name: The exact visible composition is unwitnessed
// FUN_0025ED40
void brItemDrawStockOverBg(void)
{
    BrItemWork* work;
    RwRaster* raster;

    K_ASSERT(sBrItem != NULL, 0x75);
    work = sBrItem;
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, FALSE);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    RwIm2DRenderTriangle(work->fadeQuad, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->fadeQuad, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, FALSE);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->bg0, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->bg0, 4, 0, 2, 3);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
    raster = maestroBlobGetEntryRaster(work->sprite, 0x3a);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->iconQuad, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->iconQuad, 4, 0, 2, 3);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    /* The same submission count is used for this single indexed triangle. */
    RwIm2DRenderTriangle(work->tri, 4, 0, 1, 2);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->bg2, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->bg2, 4, 0, 2, 3);

    switch (work->state) {
    case 0: {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwIm2DRenderTriangle(work->bg1, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->bg1, 4, 0, 2, 3);
        break;
    }
    case 1: {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwIm2DRenderTriangle(work->bg1, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->bg1, 4, 0, 2, 3);
        break;
    }
    }
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);
        raster = maestroBlobGetEntryRaster(work->sprite, 0x34);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->itemQuad, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->itemQuad, 4, 0, 2, 3);
        raster = maestroBlobGetEntryRaster(work->sprite, 0x35);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->textQuad, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->textQuad, 4, 0, 2, 3);
        raster = maestroBlobGetEntryRaster(work->sprite, 0x36);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->numQuad, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->numQuad, 4, 0, 2, 3);
    }
}

/* Create and return the item-discard background task under parent. Initialize a transparent 640-by-448 fade quad
 * and start the overlay, retaining the battle_data sprite pack. The destroy callback clears the shared work and
 * task slots sBrItem and sBrItem374. */
// FUN_0025F370
KwlnTask* brItemCreateStockOverBgTask(KwlnTask* parent, void* battle_data)
{
    BrItemWork* work;
    KwlnTask* task;
    float rect[4];
    u8 color[4];

    work = RwMalloc(sizeof(*work), rwMEMHINTDUR_GLOBAL);
    task = kwlnTaskInitEx("stock over bg", KWLN_PRIO_ETC_DRAW_MINUS_10, 1, 2,
                          brItemUpdateStockOverBgTask,
                          brItemDestroyStockOverBgTask, work);
    kwlnTaskAddChild(parent, task);
    work->flags = 0;

    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    bpTexSetQuadRect(work->fadeQuad, rect);
    bpTexSetQuadDepth(work->fadeQuad, bpTexGetDepth(10));

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0;
    bpTexSetQuadColor(work->fadeQuad, color);

    sBrItem = work;
    brItemSetupQuads(battle_data);
    sBrItem374 = (u32)task;
    return task;
}

/* Recovered battle-misc harvest: 0x0025F370-0x0025FC50 */
// FUN_0025f4a0
void* brItemUpdateStockOverBgTask(KwlnTask* task)
{
    brItemUpdateStockOverBg();
    brItemDrawStockOverBg();
    K_ASSERT(sBrItem != NULL, 0x75);
    if ((sBrItem->flags & 1) == 0) {
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

/* Destroy callback of the 'stock over bg' task.
 * Asserts sBrItem, sBrItem = NULL, RwFree(workData). */
// FUN_0025f510
void brItemDestroyStockOverBgTask(KwlnTask* task)
{
    void* workData;

    workData = task->workData;
    K_ASSERT(sBrItem != NULL, 0x75);
    sBrItem = NULL;
    RwFree(workData);
    sBrItem374 = 0;
}





































/* Start the overlay's outro state (1).
 * Timer = 0, state = 1, flags |= 2. */
// Provisional name: The visual exit endpoint is unwitnessed
// FUN_0025f570
void brItemStartStockOverBgOutro(void)
{
    BrItemWork* work;

    K_ASSERT(sBrItem != NULL, 0x75);
    work = sBrItem;
    work->timer = 0;
    work->state = 1;
    work->flags |= 2;
}




























/* Retail converts the final color bytes into float vertex fields.
 * Keep these stores typed; raw u32 bit patterns drop those conversion paths.
 * The two geometry coordinates at the tail are integer-to-float conversions.
 * Ascending case labels preserve retail's case-0 body layout and dispatch order.
 * The expanded switch/tail reconstruction is intentional despite residual codegen differences.
*/
/* W331: opt_propagation off shrinks brItemUpdateStockOverBg 4912 -> 4856 (window 4880); retained for window. */
// Provisional name: 'Maestro blob' is the tree's own type name (MaestroBlobNode / MaestroOutputRecord): the record format is the tree's reading; ran 152 calls in the persona status screens
// FUN_0025F5D0
void maestroBlobSetQuad(RwIm2DVertex* vertices, MaestroBlobNode* sprite, s32 frameIndex)
{
    MaestroOutputRecord* record;
    RwCamera* camera;
    f32 recipZ;
    f32 uv[4];
    u8 colors[4][4];
    s32 i;

    record = &((MaestroOutputRecord*)sprite->output)[frameIndex];
    camera = (RwCamera*)kwlnGetMainCamera();
    recipZ = 1.0f / camera->nearPlane;
    maestroBlobGetEntryUvRect(sprite, frameIndex, uv);
    for (i = 0; i < 4; i++) {
        /* E.5: element pointers keep retail's base-first addu for record->colors[i] and colors[i]. */
        u32* colorSrc = &record->colors[i];
        u32 color = *colorSrc;
        u8* dst = colors[i];

        dst[0] = (u8)((color >> 24) * 0xff >> 7);
        dst[1] = (u8)(((color >> 16) & 0xff) * 0xff >> 7);
        dst[2] = (u8)(((color >> 8) & 0xff) * 0xff >> 7);
        dst[3] = (u8)((color & 0xff) * 0xff >> 7);
    }
    vertices[0].u.els.u = uv[0];
    vertices[0].u.els.v = uv[1];
    vertices[0].u.els.recipZ = recipZ;
    vertices[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[0].u.els.color.r = (f32)colors[0][0];
    vertices[0].u.els.color.g = (f32)colors[0][1];
    vertices[0].u.els.color.b = (f32)colors[0][2];
    vertices[0].u.els.color.a = (f32)colors[0][3];

    vertices[1].u.els.u = uv[2];
    vertices[1].u.els.v = uv[1];
    vertices[1].u.els.recipZ = recipZ;
    vertices[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[1].u.els.color.r = (f32)colors[1][0];
    vertices[1].u.els.color.g = (f32)colors[1][1];
    vertices[1].u.els.color.b = (f32)colors[1][2];
    vertices[1].u.els.color.a = (f32)colors[1][3];

    vertices[2].u.els.u = uv[2];
    vertices[2].u.els.v = uv[3];
    vertices[2].u.els.recipZ = recipZ;
    vertices[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[2].u.els.color.r = (f32)colors[2][0];
    vertices[2].u.els.color.g = (f32)colors[2][1];
    vertices[2].u.els.color.b = (f32)colors[2][2];
    vertices[2].u.els.color.a = (f32)colors[2][3];

    vertices[3].u.els.u = uv[0];
    vertices[3].u.els.v = uv[3];
    vertices[3].u.els.recipZ = recipZ;
    vertices[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[3].u.els.color.r = (f32)colors[3][0];
    vertices[3].u.els.color.g = (f32)colors[3][1];
    vertices[3].u.els.color.b = (f32)colors[3][2];
    vertices[3].u.els.color.a = (f32)colors[3][3];
}

/* UV rectangle of one output record of a Maestro sprite blob: (left, right) over the raster width and (top, bottom)
 * over the raster height of resources[entry->resourceIndex]. */
// Provisional name: never ran in the hook runs (the caller's branch using it is not taken); 'blob' as above
// FUN_0025FB60
void maestroBlobGetEntryUvRect(MaestroBlobNode* sprite, s32 entryIndex, f32* uv)
{
    MaestroOutputRecord* entry;
    RwRaster* raster;

    entry = &((MaestroOutputRecord*)sprite->output)[entryIndex];
    raster = sprite->resources[entry->resourceIndex];

    {
        f32 x[2] = { 0.0f, 0.0f };

        x[0] = (f32)entry->left;
        x[1] = (f32)entry->right;

        {
            f32 y[2] = { 0.0f, 0.0f };
            s32* dimensions;
            f32 width;
            f32 height;
            s32 rawWidth;
            s32 rawHeight;

            y[0] = (f32)entry->top;
            y[1] = (f32)entry->bottom;

            dimensions = &raster->width;
            rawWidth = *dimensions++;
            rawHeight = *dimensions;
            width = (f32)rawWidth;
            uv[0] = x[0] / width;
            uv[2] = x[1] / width;
            height = (f32)rawHeight;
            uv[1] = y[0] / height;
            uv[3] = y[1] / height;
        }
    }
}





































void maestroBlobGetEntryEdgeUv(MaestroBlobNode* sprite, s32 index, f32* uv, u32 axis);

/* Atlas channels use fixed-point modulation and an eight-bit result. */
static inline f32 sflPselScaleAtlasChannel(u32 channel)
{
    return (f32)(u32)(u8)((u32)channel * 0xffu >> 7);
}

// Provisional name: runev2p-bab (FORCED reachability only: the forced birth reward brings the growth scene up): patched to ret the stat bars lose their fill length and the NEXT (Lv n) tab shrinks (12,863 px), so those quads take their edge from this function; the eight edge selectors (mode 0..7) are not separated: the growth scene calls it with mode 1 only (brp_param.c:99 / 109)
// FUN_0025FC50
void maestroBlobSetQuadEdge(RwIm2DVertex* vertices, MaestroBlobNode* sprite, s32 frameIndex, u32 mode)
{
    MaestroOutputRecord* entry;
    f32 recipZ;
    f32 uv[4];
    u32 topLeft, topRight, bottomRight, bottomLeft;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    entry = &((MaestroOutputRecord*)sprite->output)[frameIndex];

    /* Mode is a 0..7 atlas edge selector. For an out-of-range mode, retail
     * jumps to 0025fe54 without initializing UVs or the four color regs. */
    switch (mode) {
    case 0:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 0);
        topLeft = entry->colors[0];
        topRight = entry->colors[1];
        bottomRight = topRight;
        bottomLeft = topLeft;
        break;
    case 1:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 1);
        topLeft = entry->colors[1];
        topRight = topLeft;
        bottomRight = entry->colors[2];
        bottomLeft = bottomRight;
        break;
    case 2:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 2);
        topLeft = entry->colors[3];
        topRight = entry->colors[2];
        bottomRight = topRight;
        bottomLeft = topLeft;
        break;
    case 3:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 3);
        topLeft = entry->colors[0];
        topRight = topLeft;
        bottomRight = entry->colors[3];
        bottomLeft = bottomRight;
        break;
    case 4:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 4);
        topLeft = entry->colors[1];
        topRight = topLeft;
        bottomRight = topLeft;
        bottomLeft = topLeft;
        break;
    case 5:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 5);
        topLeft = entry->colors[2];
        topRight = topLeft;
        bottomRight = topLeft;
        bottomLeft = topLeft;
        break;
    case 6:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 6);
        topLeft = entry->colors[3];
        topRight = topLeft;
        bottomRight = topLeft;
        bottomLeft = topLeft;
        break;
    case 7:
        maestroBlobGetEntryEdgeUv(sprite, frameIndex, uv, 7);
        topLeft = entry->colors[0];
        topRight = topLeft;
        bottomRight = topLeft;
        bottomLeft = topLeft;
    }

    vertices[0].u.els.u = uv[0];
    vertices[0].u.els.v = uv[1];
    vertices[0].u.els.recipZ = recipZ;
    vertices[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[0].u.els.color.r = sflPselScaleAtlasChannel(topLeft >> 24);
    vertices[0].u.els.color.g = sflPselScaleAtlasChannel(topLeft >> 16 & 0xffu);
    vertices[0].u.els.color.b = sflPselScaleAtlasChannel(topLeft >> 8 & 0xffu);
    vertices[0].u.els.color.a = sflPselScaleAtlasChannel(topLeft & 0xffu);

    vertices[1].u.els.u = uv[2];
    vertices[1].u.els.v = uv[1];
    vertices[1].u.els.recipZ = recipZ;
    vertices[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[1].u.els.color.r = sflPselScaleAtlasChannel(topRight >> 24);
    vertices[1].u.els.color.g = sflPselScaleAtlasChannel(topRight >> 16 & 0xffu);
    vertices[1].u.els.color.b = sflPselScaleAtlasChannel(topRight >> 8 & 0xffu);
    vertices[1].u.els.color.a = sflPselScaleAtlasChannel(topRight & 0xffu);

    vertices[2].u.els.u = uv[2];
    vertices[2].u.els.v = uv[3];
    vertices[2].u.els.recipZ = recipZ;
    vertices[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[2].u.els.color.r = sflPselScaleAtlasChannel(bottomRight >> 24);
    vertices[2].u.els.color.g = sflPselScaleAtlasChannel(bottomRight >> 16 & 0xffu);
    vertices[2].u.els.color.b = sflPselScaleAtlasChannel(bottomRight >> 8 & 0xffu);
    vertices[2].u.els.color.a = sflPselScaleAtlasChannel(bottomRight & 0xffu);

    vertices[3].u.els.u = uv[0];
    vertices[3].u.els.v = uv[3];
    vertices[3].u.els.recipZ = recipZ;
    vertices[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertices[3].u.els.color.r = sflPselScaleAtlasChannel(bottomLeft >> 24);
    vertices[3].u.els.color.g = sflPselScaleAtlasChannel(bottomLeft >> 16 & 0xffu);
    vertices[3].u.els.color.b = sflPselScaleAtlasChannel(bottomLeft >> 8 & 0xffu);
    vertices[3].u.els.color.a = sflPselScaleAtlasChannel(bottomLeft & 0xffu);
}






/* UV rectangle of one output record of a Maestro sprite blob.
 * UVs of an output record from its raster size and the entry rectangle, with an axis mode. */
// Provisional name: the one-pixel strip reading of the modes and the word blob (the trees type name MaestroBlobNode); the mode argument is unnamed
// FUN_00260430
void maestroBlobGetEntryEdgeUv(MaestroBlobNode* sprite, s32 index, f32* uv, u32 axis)
{
    MaestroOutputRecord* entry;
    RwRaster* raster;
    u32 xMode;
    s32 width;
    s32 height;

    entry = &((MaestroOutputRecord*)sprite->output)[index];
    raster = sprite->resources[entry->resourceIndex];
    {
        f32 x[2] = {0.0f, 0.0f};
        x[0] = (f32)entry->left;
        x[1] = (f32)entry->right;
        {
            f32 y[2] = {0.0f, 0.0f};
            y[0] = (f32)entry->top;
            y[1] = (f32)entry->bottom;
            width = raster->width;
            height = raster->height;

            switch (axis) {
            case 0: xMode = 0; axis = 1; break;
            case 1: xMode = 2; axis = 0; break;
            case 2: xMode = 0; axis = 2; break;
            case 3: xMode = 1; axis = 0; break;
            case 4: xMode = 2; axis = 1; break;
            case 5: xMode = 2; axis = 2; break;
            case 6: xMode = 2; axis = 1; break;
            case 7: xMode = 1; axis = 1; break;
            }

            switch (xMode) {
            case 0:
                if ((~entry->flags & 1) != 0) {
                    uv[0] = x[0] / (f32)width;
                    uv[2] = x[1] / (f32)width;
                } else {
                    uv[0] = x[1] / (f32)width;
                    uv[2] = x[0] / (f32)width;
                }
                break;
            case 1:
                if ((~entry->flags & 1) != 0) {
                    uv[0] = x[0] / (f32)width;
                    uv[2] = (x[0] + 1.0f) / (f32)width;
                } else {
                    uv[0] = x[1] / (f32)width;
                    uv[2] = (x[1] - 1.0f) / (f32)width;
                }
                break;
            case 2:
                if ((~entry->flags & 1) != 0) {
                    uv[0] = (x[1] - 1.0f) / (f32)width;
                    uv[2] = x[1] / (f32)width;
                } else {
                    uv[0] = (x[0] + 1.0f) / (f32)width;
                    uv[2] = x[0] / (f32)width;
                }
                break;
            }

            switch (axis) {
            case 0:
                if ((~entry->flags & 2) != 0) {
                    uv[1] = y[0] / (f32)height;
                    uv[3] = y[1] / (f32)height;
                } else {
                    uv[1] = y[1] / (f32)height;
                    uv[3] = y[0] / (f32)height;
                }
                break;
            case 1:
                if ((~entry->flags & 2) != 0) {
                    uv[1] = y[0] / (f32)height;
                    uv[3] = (y[0] + 1.0f) / (f32)height;
                } else {
                    uv[1] = y[1] / (f32)height;
                    uv[3] = (y[1] - 1.0f) / (f32)height;
                }
                break;
            case 2:
                if ((~entry->flags & 2) != 0) {
                    uv[1] = (y[1] - 1.0f) / (f32)height;
                    uv[3] = y[1] / (f32)height;
                } else {
                    uv[1] = (y[0] + 1.0f) / (f32)height;
                    uv[3] = y[0] / (f32)height;
                }
                break;
            }
        }
    }
}

// Provisional name: Maestro blob is the trees type name
// FUN_00260900
s32 maestroBlobGetEntryWidth(MaestroBlobNode* sprite, s32 index)
{
    MaestroOutputRecord* entry;

    entry = &((MaestroOutputRecord*)sprite->output)[index];
    return entry->right - entry->left;
}

// Provisional name: Maestro blob is the trees type name
// FUN_00260920
s32 maestroBlobGetEntryHeight(MaestroBlobNode* sprite, s32 index)
{
    MaestroOutputRecord* entry;

    entry = &((MaestroOutputRecord*)sprite->output)[index];
    return entry->bottom - entry->top;
}

// Provisional name: Maestro blob is the trees type name
// FUN_00260940
RwRaster* maestroBlobGetEntryRaster(MaestroBlobNode* sprite, s32 index)
{
    MaestroOutputRecord* entry;

    entry = &((MaestroOutputRecord*)sprite->output)[index];
    return sprite->resources[entry->resourceIndex];
}













/* opt_lifetimes on: sflPselOpen nd765 -> nd748, object 1216 -> 1212/1216; measured W328. */



/* opt_lifetimes on: sflPselDraw nd777 -> nd716, object 1992 -> 1992/2000; measured W328. */

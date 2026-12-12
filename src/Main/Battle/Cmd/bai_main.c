#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"

#include "Utils.h"
#include "rw/rwcore.h"
#include "Main/Battle/Cmd/bai_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "h_snd.h"






#define BAI_MAIN_ACTIVE 1


typedef struct
{
    u32 pad_0000;  // 0x00
    u32 flags; // 0x04. See BAI_MAIN_*
} BaiMainWork;

static BaiMainWork* sBaiMain; // DAT_007ce338

// Provisional name: the module word 'bai' (the unit's effect is read as the battle intro effect; the header calls BaiEffectWork a result-effect panel)
// FUN_0024C100
void baiMainInit(BaiEffectWork* work)
{
    work->flags = 0;
    gBaiEffectWork = work;
}

/* measured: opt_loop_invariants on hoists the quad centre (x + w / 2, y + h / 2), written inline in the three corner loops, into one pair of registers
 * before the first loop (nd 108 without it: the loop counter is set before the hoisted code, as retail). The centre must not be a named local (with
 * one the counter is set after it) and the corners are plain subscripts. */
#pragma push
#pragma opt_loop_invariants on
/* Per-flip animation of the battle intro effect (60 flips).
 * Asserts gBaiEffectWork, 60-flip timer, animates the effect quads (offsets, scale, band alpha) and plays a stream
 * sound. */
// FUN_0024C110
void baiMainUpdate(void)
{
    BaiEffectWork* work;
    f32 rect[4];
    RwV2d corners[4];
    u8 color[4];
    f32 alpha;
    f32 offsetX;
    f32 offsetY;
    f32 moveX;
    f32 moveY;
    f32 t;
    f32 scale;
    f32 fade;
    f32 bandAlpha;
    s32 i;

    K_ASSERT(gBaiEffectWork != NULL, 0x37);
    work = gBaiEffectWork;
    if (~(work->flags) & 1) {
        return;
    }
    if (work->timer < 0x3C) {
        work->timer = work->timer + 1;
    } else {
        work->flags &= ~1;
        return;
    }
    if (work->timer == 0xE) {
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, 7, HSND_BSE_BAI_PANEL_ENTRANCE);
    }

    switch (work->mode) {
    case 0:
        offsetX = 60.0f;
        offsetY = -40.0f;
        break;
    case 1:
        offsetX = -60.0f;
        offsetY = 40.0f;
        break;
    }

    if (work->timer < 10) {
        alpha = 0.0f;
        moveX = 0.0f;
        moveY = 0.0f;
    } else if (work->timer < 15) {
        alpha = (f32)(work->timer - 10) / 5.0f;
        moveX = offsetX * (1.0f - alpha);
        moveY = offsetY * (1.0f - alpha);
    } else if (work->timer < 0x2A) {
        alpha = 1.0f;
        moveX = 0.0f;
        moveY = 0.0f;
    } else if (work->timer < 0x32) {
        t = (f32)(work->timer - 0x2A) / 8.0f;
        alpha = 1.0f - t;
        moveX = 1.2f * (3.5f * -offsetX);
        moveX *= t;
        moveY = 1.2f * (3.0f * -offsetY);
        moveY *= t;
    } else {
        alpha = 0.0f;
        moveX = 0.0f;
        moveY = 0.0f;
    }
    rect[0] = 210.0f + moveX;
    rect[1] = 178.0f + moveY;
    switch (work->mode) {
    case 0:
        rect[2] = 417.0f;
        rect[3] = 250.0f;
        break;
    case 1:
        rect[2] = 428.0f;
        rect[3] = 256.0f;
        break;
    }
    bpTexSetQuadRect(work->slot1.vertices, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slot1.vertices, color);

    if (work->timer < 10) {
        bandAlpha = 0.0f;
        fade = 1.0f;
        scale = 1.0f;
    } else if (work->timer < 15) {
        bandAlpha = (f32)(work->timer - 10) / 5.0f;
        fade = 1.0f;
        scale = 1.0f + 0.2f * (1.0f - bandAlpha);
    } else if (work->timer < 0x2D) {
        fade = 1.0f;
        bandAlpha = 1.0f;
        scale = 1.0f;
    } else if (work->timer < 0x37) {
        t = (f32)(work->timer - 0x2D) / 10.0f;
        bandAlpha = 1.0f - t;
        fade = 1.0f;
        scale = 1.0f;
    } else {
        bandAlpha = 0.0f;
        fade = 1.0f;
        scale = 1.0f;
    }
    rect[0] = 210.0f;
    rect[1] = 178.0f;
    switch (work->mode) {
    case 0:
        rect[2] = 417.0f;
        rect[3] = 250.0f;
        break;
    case 1:
        rect[2] = 428.0f;
        rect[3] = 256.0f;
        break;
    }
    corners[0].x = rect[0];
    corners[0].y = rect[1];
    corners[1].x = rect[0] + rect[2];
    corners[1].y = rect[1];
    corners[2].x = rect[0] + rect[2];
    corners[2].y = rect[1] + rect[3];
    corners[3].x = rect[0];
    corners[3].y = rect[1] + rect[3];
    for (i = 0; i < 4; i++) {
        corners[i].x -= rect[0] + rect[2] / 2.0f;
        corners[i].y -= rect[1] + rect[3] / 2.0f;
    }
    for (i = 0; i < 4; i++) {
        corners[i].x *= scale;
        corners[i].y *= scale;
    }
    for (i = 0; i < 4; i++) {
        corners[i].x += rect[0] + rect[2] / 2.0f;
        corners[i].y += rect[1] + rect[3] / 2.0f;
    }
    bpTexSetQuadCorners(work->slot2.vertices, (const f32*)corners);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * bandAlpha);
    bpTexSetQuadColor(work->slot2.vertices, color);

    if (work->timer < 0xC) {
        fade = (f32)work->timer / 12.0f;
    } else if (work->timer < 0x30) {
        fade = 1.0f;
    } else {
        fade = 1.0f - (f32)(work->timer - 0x30) / 12.0f;
    }
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    bpTexSetQuadRect(work->slot0.vertices, rect);
    switch (work->mode) {
    case 0:
        color[0] = 0;
        color[1] = 0x11;
        color[2] = 0x48;
        break;
    case 1:
        color[0] = 0x37;
        color[1] = 0;
        color[2] = 3;
        break;
    }
    color[3] = (u8)(153.0f * fade);
    bpTexSetQuadColor(work->slot0.vertices, color);

    work->slot3[0].u.els.scrVertex.x = -360.0f;
    work->slot3[0].u.els.scrVertex.y = 448.0f;
    work->slot3[1].u.els.scrVertex.x = 640.0f;
    work->slot3[1].u.els.scrVertex.y = 148.0f;
    work->slot3[2].u.els.scrVertex.x = 640.0f;
    work->slot3[2].u.els.scrVertex.y = 448.0f;
    switch (work->mode) {
    case 0:
        color[0] = 0;
        color[1] = 0x44;
        color[2] = 0xC8;
        break;
    case 1:
        color[0] = 0x2D;
        color[1] = 2;
        color[2] = 8;
        break;
    }
    color[3] = 0;
    work->slot3[0].u.els.color.r = (f32)color[0];
    work->slot3[0].u.els.color.g = (f32)color[1];
    work->slot3[0].u.els.color.b = (f32)color[2];
    work->slot3[0].u.els.color.a = (f32)color[3];
    work->slot3[1].u.els.color.r = (f32)color[0];
    work->slot3[1].u.els.color.g = (f32)color[1];
    work->slot3[1].u.els.color.b = (f32)color[2];
    work->slot3[1].u.els.color.a = (f32)color[3];
    color[3] = (u8)(255.0f * fade);
    work->slot3[2].u.els.color.r = (f32)color[0];
    work->slot3[2].u.els.color.g = (f32)color[1];
    work->slot3[2].u.els.color.b = (f32)color[2];
    work->slot3[2].u.els.color.a = (f32)color[3];
}
#pragma pop



/* gBaiEffectWork: panel effect work installed by baiMainInit. */




/* Draw the battle intro effect.
 * Draws slot0..slot3 quads with untextured and bpResGetIntroRaster(mode) rasters when flags & 1. */
// FUN_0024CCA0
void baiMainDraw(void)
{
    BaiEffectWork* work;

    K_ASSERT(gBaiEffectWork != NULL, 0x37);
    work = gBaiEffectWork;
    if (~(work->flags) & 1)
    {
        return;
    }

    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->slot0.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot0.vertices, 4, 0, 2, 3);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->slot3, 3, 0, 1, 2);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpResGetIntroRaster(work->mode));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwIm2DRenderTriangle(work->slot1.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot1.vertices, 4, 0, 2, 3);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpResGetIntroRaster(work->mode));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
    RwIm2DRenderTriangle(work->slot2.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot2.vertices, 4, 0, 2, 3);
}

/* Begin the battle intro effect for a mode.
 * Sets up the effect quads for mode 0 (417x250 raster layout) or 1 (428x256) from bpResGetIntroRaster(mode). */
// Provisional name: whether it draws (the effect may only appear in other battle starts - ambush / first-strike - or inside the unit-load fade that the shots miss)
// FUN_0024CF00
void baiMainBegin(s32 mode)
{
    BaiEffectWork* work;
    RwRaster* metrics;
    f32 layout[4];
    s32 width;
    s32 height;

    K_ASSERT(gBaiEffectWork != NULL, 0x37);
    work = gBaiEffectWork;
    metrics = bpResGetIntroRaster(mode);
    width = metrics->width;
    height = metrics->height;

    switch (mode)
    {
    case 0:
        layout[0] = 1.0f / width;
        layout[1] = 1.0f / height;
        layout[2] = 417.0f / width;
        layout[3] = 250.0f / height;
        break;
    case 1:
        layout[0] = 0.0f / width;
        layout[1] = 0.0f / height;
        layout[2] = 428.0f / width;
        layout[3] = 256.0f / height;
        break;
    }
    bpTexSetQuadUvRect(work->slot1.vertices, layout);
    bpTexSetQuadDepth(work->slot1.vertices, 0.0f);
    bpTexSetQuadUvRect(work->slot2.vertices, layout);
    bpTexSetQuadDepth(work->slot2.vertices, 0.0f);
    bpTexSetQuadDepth(work->slot0.vertices, 0.0f);
    work->slot3[0].u.els.scrVertex.z = 0.0f;
    work->slot3[0].u.els.scrVertex.z = 0.0f;
    work->slot3[0].u.els.scrVertex.z = 0.0f;
    work->mode = mode;
    work->unused0008 = 0;
    work->timer = 0;
    work->flags |= 1;
}

// FUN_0024d0c0
u32 baiMainIsActive(void)
{
    K_ASSERT(sBaiMain != NULL, 0x37);
    return sBaiMain->flags & BAI_MAIN_ACTIVE;
}

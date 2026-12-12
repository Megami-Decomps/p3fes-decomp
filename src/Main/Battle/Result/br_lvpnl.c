#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Kosaka/k_assert.h"

#include "Main/OpEd/op_fade_mid.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "rw/rwcore.h"
#include "Main/Battle/Result/br_lvpnl.h"
#include "Main/Battle/Result/br_item.h"
#include "libc.h"
#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)
#define opTexW(resource, frame) \
    ((s32)maestroBlobGetEntryWidth((u32 *)(uintptr_t)(resource), (frame)))
enum
{
    BR_LVPNL_FLAG_ACTIVE = 1 << 0,
    BR_LVPNL_FLAG_ANIMATING = 1 << 1,
    BR_LVPNL_FLAG_VISIBLE = 1 << 2,
    BR_LVPNL_FLAG_DRAW_DISABLED = 1 << 3,
};

/* Retail helpers used by the opening/ending result state. */

#define opTexH(resource, frame) \
    ((s32)maestroBlobGetEntryHeight((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (maestroBlobGetEntryRaster((u32 *)(uintptr_t)(resource), (frame)))

#define OP_U8(base, offset) (*(u8 *)((u8 *)(base) + (offset)))
#define OP_S8(base, offset) (*(s8 *)((u8 *)(base) + (offset)))
#define OP_U16(base, offset) (*(u16 *)((u8 *)(base) + (offset)))
#define OP_S16(base, offset) (*(s16 *)((u8 *)(base) + (offset)))
#define OP_PTR(base, offset) (*(void **)((u8 *)(base) + (offset)))
#define OP_WORD(base, index) (((u32 *)(base))[index])
#define OP_ALLOC(size, flags) RwMalloc((size), (flags))



// FUN_00275A70
void brLvpnlInit(BrLvpnlWork *work)
{
    work->flags = 0;
    gBrLvpnlWork = work;
}
// Provisional name: never ran; gBrLvpnlWork = NULL only; 'Lvpnl' = the br_lvpnl module word (level panel)
// FUN_00275A80
void brLvpnlShutdown(void)
{
    gBrLvpnlWork = NULL;
}

// Provisional name: sets the six quads from brResGetIcon(0) frames and lays them out; 'Create' vs 'Setup' (the work area already exists); 'Lvpnl' = level panel word of br_lvpnl.c
// FUN_00275a90
void brLvpnlCreate(void)
{
    BrLvpnlWork *work;
    void *resource;
    OP_MATCH_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    work = gBrLvpnlWork;
    resource = brResGetIcon(0);
    bpTexSetQuadFrame(work->vertices[0], bpTexGetFrame(resource, 0));
    bpTexSetQuadFrame(work->vertices[1], bpTexGetFrame(resource, 2));
    bpTexSetQuadFrame(work->vertices[2], bpTexGetFrame(resource, 1));
    bpTexSetQuadFrame(work->vertices[3], bpTexGetFrame(resource, 3));
    resource = bpTexGetFrame(resource, 0xb);
    bpTexSetQuadFrame(work->vertices[4], resource);
    bpTexSetQuadFrameMode(work->vertices[5], resource, 1);
    brLvpnlLayout();
    work->flags |= 1;
}

/* Per-flip update of the level panel.
 * When flags & 1 advances the entrance animation and brLvpnlLayout. */
// FUN_00275bc0
void brLvpnlUpdate(void)
{
    BrLvpnlWork *work;
    u32 flags;
    OP_MATCH_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    work = gBrLvpnlWork;
    flags = work->flags;
    if ((~flags & 1) != 0)
        return;
    if ((flags & 2) != 0)
    {
        switch (work->animationMode)
        {
        case 0:
            if (work->animationFrame < 0x24)
                work->animationFrame++;
            else
                work->flags &= ~2u;
            break;
        case 1:
            if (work->animationFrame < 0x21)
                work->animationFrame++;
            else
                work->flags &= ~2u;
            break;
        }
    }
    brLvpnlLayout();
}

/* Draw the level panel.
 * Draws the level panel quads with brResGetIcon(0) rasters. */
// FUN_00275cb0
void brLvpnlDraw(void)
{
    BrLvpnlWork *work;
    void *resource;
    OP_MATCH_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    work = gBrLvpnlWork;
    resource = brResGetIcon(0);
    if ((~work->flags & 1) != 0)
        return;
    if ((work->flags & 8) != 0)
        return;
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    RpSkyRenderStateSet(2, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(resource, 0xb)));
    RwIm2DRenderTriangle(work->vertices[4], 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->vertices[4], 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->vertices[5], 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->vertices[5], 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    RpSkyRenderStateSet(2, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(resource, 0)));
    RwIm2DRenderTriangle(work->vertices[0], 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->vertices[0], 4, 0, 2, 3);
    RpSkyRenderStateSet(3, (void*)0x71801);
    RpSkyRenderStateSet(2, (void*)0x48);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(resource, 2)));
    RwIm2DRenderTriangle(work->vertices[1], 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->vertices[1], 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    RpSkyRenderStateSet(2, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(resource, 1)));
    RwIm2DRenderTriangle(work->vertices[2], 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->vertices[2], 4, 0, 2, 3);
    RpSkyRenderStateSet(3, (void*)0x71801);
    RpSkyRenderStateSet(2, (void*)0x48);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(resource, 3)));
    RwIm2DRenderTriangle(work->vertices[3], 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->vertices[3], 4, 0, 2, 3);
}




















/* The level-up panel layout: the four sliding frames, the title strip and its mirrored half, with the fade ladders of the two animation modes. */
// Provisional name: lays out the sliding frames and title strip with the two animation-mode fade ladders (note: one ladder has a dead timer < 6 test)
// FUN_002760F0
void brLvpnlLayout(void)
{
    BrLvpnlWork* work;
    void* resource;
    BpTexFrameData* frame;
    BpTexGeometry rect;
    u8 color[4];
    f32 alpha;
    f32 slide;
    s32 timer;

    /* Retail reads the caller's $f21 for `slide` where no arm assigns it (the second animation mode, the visible and idle states). */
    OP_MATCH_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    work = gBrLvpnlWork;
    resource = brResGetIcon(0);
    if ((work->flags & BR_LVPNL_FLAG_ANIMATING) != 0) {
        switch (work->animationMode) {
        case 0:
            timer = work->animationFrame;
            if (timer < 0) {
                alpha = 0.0f;
                slide = 0.0f;
            } else if (timer < 6) {
                alpha = (f32)timer / 6.0f;
                slide = 100.0f * (1.0f - alpha);
            } else {
                alpha = 1.0f;
                slide = 0.0f;
            }
            break;
        case 1:
            alpha = 1.0f;
            break;
        }
    } else if ((work->flags & BR_LVPNL_FLAG_VISIBLE) != 0) {
        alpha = 1.0f;
    } else {
        alpha = 0.0f;
    }
    frame = bpTexGetFrame(resource, 0);
    rect[0] = 128.0f + slide;
    rect[1] = 0.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->vertices[0], rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->vertices[0], color);

    frame = bpTexGetFrame(resource, 1);
    rect[0] = (f32)0x167 + slide;
    rect[1] = 0.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->vertices[2], rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->vertices[2], color);

    if ((work->flags & BR_LVPNL_FLAG_ANIMATING) != 0) {
        switch (work->animationMode) {
        case 0:
            timer = work->animationFrame;
            if (timer < 3) {
                alpha = 0.0f;
            } else if (timer < 6) {
                alpha = (f32)(timer - 3) / 3.0f;
            } else if (timer < 6) {
                alpha = 1.0f;
            } else if (timer < 0x24) {
                alpha = 1.0f - (f32)(timer - 6) / 30.0f;
            } else {
                alpha = 0.0f;
            }
            break;
        case 1:
            timer = work->animationFrame;
            if (timer < 0) {
                alpha = 0.0f;
            } else if (timer < 3) {
                alpha = (f32)timer / 3.0f;
            } else if (timer < 3) {
                alpha = 1.0f;
            } else if (timer < 0x21) {
                alpha = 1.0f - (f32)(timer - 3) / 30.0f;
            } else {
                alpha = 0.0f;
            }
            break;
        }
    } else {
        alpha = 0.0f;
    }
    frame = bpTexGetFrame(resource, 2);
    rect[0] = 128.0f;
    rect[1] = 0.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->vertices[1], rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->vertices[1], color);

    frame = bpTexGetFrame(resource, 3);
    rect[0] = (f32)0x167;
    rect[1] = 0.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->vertices[3], rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->vertices[3], color);

    frame = bpTexGetFrame(resource, 0xb);
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->vertices[4], rect);
    rect[0] = (f32)frame->width;
    rect[1] = 0.0f;
    rect[2] = (f32)0x28a;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->vertices[5], rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadColor(work->vertices[4], color);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadColor(work->vertices[5], color);
}

// FUN_002767e0
void brLvpnlStartEntranceAnimation(void)
{
    BrLvpnlWork* work;

    K_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    work = gBrLvpnlWork;
    if (work->flags & BR_LVPNL_FLAG_VISIBLE) {
        work->animationMode = 1;
        work->animationFrame = 0;
        work->flags |= BR_LVPNL_FLAG_ANIMATING;
    } else {
        work->animationMode = 0;
        work->animationFrame = 0;
        work->flags |= BR_LVPNL_FLAG_ANIMATING;
        work->flags |= BR_LVPNL_FLAG_VISIBLE;
    }
}

// FUN_00276870
void brLvpnlDisableDrawing(void)
{
    K_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    gBrLvpnlWork->flags |= BR_LVPNL_FLAG_DRAW_DISABLED;
}

// FUN_002768c0
void brLvpnlEnableDrawing(void)
{
    K_ASSERT(gBrLvpnlWork != NULL, 0x3b);
    gBrLvpnlWork->flags &= ~BR_LVPNL_FLAG_DRAW_DISABLED;
}
















#include "Main/Battle/Panel/bs_root.h"
#include "include_asm.h"
#include "Main/Battle/Panel/op_title.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "rw/rwplcore.h"

#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rprandom.h"
extern void* opResGetTitleSprite(u32 id);
#include "libm.h"
#include "Main/Battle/Panel/bp_rootIds.h"
void opTitleStartIntro(void);
typedef struct OpTitleSlot
{
    u32 flag;           /* 0x000 */
    u8 pad_004[0x0c];
    RwSky2DVertex quad[4]; /* 0x010 */
    s32 age;            /* 0x110 */
    u32 kind;           /* 0x114 */
    u8 pad_118[0x08];
} OpTitleSlot;

typedef struct OpTitleStar
{
    s32 value;          /* 0x00 */
    s32 delay;          /* 0x04 */
} OpTitleStar;

typedef struct OpTitleWork
{
    u32 flags;                  /* 0x0000 */
    s32 timer;                  /* 0x0004 */
    s32 mode;                   /* 0x0008 */
    u8 pad_00c[4];
    RwSky2DVertex quads[6][4];   /* 0x0010 */
    OpTitleSlot slots[9];       /* 0x0610 */
    u8 pad_1030[4];
    OpTitleStar stars[3];       /* 0x1034 */
} OpTitleWork;

static OpTitleWork* sOpTitle; // DAT_007ce3ac / puGpffffb6bc
/* The title mesh: this header, then its vertices, then its triangle indices (one allocation). */
typedef struct BpPersonaWork
{
    u32 flags;      /* 0x00. 1 window created, 2 window loading */
    u32 window;     /* 0x04. message window task */
    u16 persona;    /* 0x08 */
    u16 pad_0a;
} BpPersonaWork;






#define BSROOT_INIT_TMXCOUNT 2

// `bpTexCreateFromSpr` returns an opaque rush-panel sprite resource.

static inline void opTitleSetPoly(void* destination, f32* layout, f32 scaleX, f32 scaleY)
{
    s32 i;

    for (i = 0; i < 4; i++)
    {
        layout[i * 2] -= 320.0f;
        layout[i * 2 + 1] -= 224.0f;
    }
    for (i = 0; i < 4; i++)
    {
        layout[i * 2] *= scaleX;
        layout[i * 2 + 1] *= scaleY;
    }
    for (i = 0; i < 4; i++)
    {
        layout[i * 2] += 320.0f;
        layout[i * 2 + 1] += 224.0f;
    }
    bpTexSetQuadCorners(destination, layout);
}

static inline f32 opTitleRamp(s32 timer, s32 start, s32 end)
{
    if (timer < start)
    {
        return 0.0f;
    }
    if (timer < end)
    {
        return (f32)(timer - start) / (f32)(end - start);
    }
    return 1.0f;
}

static inline f32 opTitleFadeInOut(s32 timer, s32 inStart, s32 inEnd, s32 outStart, s32 outEnd)
{
    if (timer < inStart)
    {
        return 0.0f;
    }
    if (timer < inEnd)
    {
        return (f32)(timer - inStart) / (f32)(inEnd - inStart);
    }
    if (timer < outStart)
    {
        return 1.0f;
    }
    if (timer < outEnd)
    {
        return 1.0f - (f32)(timer - outStart) / (f32)(outEnd - outStart);
    }
    return 0.0f;
}

// FUN_002673A0
void opTitleInit(OpTitleWork* work)
{
    K_ASSERT(sOpTitle == NULL, 0x95);
    work->flags = 0;
    sOpTitle = work;
}

// FUN_002673f0
void opTitleShutdown(void)
{
    K_ASSERT(sOpTitle != NULL, 0x8e);
    sOpTitle = NULL;
}

/* The title screen's per-frame update and draw. Mode 0 fades the layers in; mode 1 (the outro) pops them out and zooms
 * the full-screen layer and the star strips through opTitleSetPoly.
 * measured: opTitleUpdate 189 -> 57 edit instructions with opt_loop_invariants on: retail hoists the 320.0f/224.0f constants of
 * opTitleSetPoly's first and third loops above them. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00267430
void opTitleUpdate(void)
{
    OpTitleWork* work;
    void* resource;
    BpTexFrameData* frame;
    OpTitleSlot* slot;
    OpTitleStar* star;
    BpTexGeometry rect;
    u8 color[4];
    f32 offsetX;
    f32 offsetY;
    f32 alpha;
    f32 zoomX;
    f32 zoomY;
    f32 scale;
    f32 ratio;
    f32 endX;
    f32 endY;
    s32 timer;
    s32 i;
    s32 j;
    f32 width;
    f32 height;

    K_ASSERT(sOpTitle != NULL, 0x8e);
    work = sOpTitle;
    resource = opResGetTitleSprite(0);
    scale = 1.0f;
    if ((~work->flags & 1) == 0)
    {
        if ((work->flags & OP_TITLE_FLAG_TRANSITION_ACTIVE) != 0)
        {
            switch (work->mode)
            {
            case 0:
                if (work->timer < 200)
                {
                    work->timer++;
                }
                else
                {
                    work->flags &= ~4;
                }
                break;
            case 1:
                if (work->timer < 0x200)
                {
                    work->timer++;
                }
                else
                {
                    work->flags &= ~4;
                }
                break;
            }
        }

        /* Layer 0 */
        switch (work->mode)
        {
        case 0:
            alpha = opTitleRamp(work->timer, 0x46, 0x64);
            offsetX = 0.0f;
            offsetY = 0.0f;
            break;
        case 1:
            timer = work->timer;
            if (timer < 0)
            {
                alpha = 1.0f;
            }
            else if (timer < 10)
            {
                alpha = 1.0f - (f32)timer / 10.0f;
            }
            else if (timer < 12)
            {
                scale = 0.787f;
                alpha = 0.0f;
            }
            else if (timer < 32)
            {
                scale = 0.787f;
                alpha = (f32)(timer - 12) / 20.0f;
            }
            else
            {
                scale = 0.787f;
                alpha = 1.0f;
            }
            if (timer < 0)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 10)
            {
                ratio = (f32)timer / 10.0f;
                offsetX = 108.5f * ratio;
                offsetY = -60.5f * ratio;
            }
            else if (timer < 12)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 32)
            {
                ratio = (f32)(timer - 12) / 20.0f;
                offsetX = 108.5f * ratio + 108.5f;
                offsetY = -60.5f * ratio + -60.5f;
            }
            else
            {
                offsetX = 217.0f;
                offsetY = -121.0f;
            }
            break;
        }
        frame = bpTexGetFrame(resource, 0xe);
        rect[0] = 188.0f + offsetX;
        rect[1] = 144.0f + offsetY;
        rect[2] = (f32)frame->width * scale;
        rect[3] = (f32)frame->height * scale;
        bpTexSetQuadRect(work->quads[0], rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->quads[0], color);

        /* Layer 1 */
        switch (work->mode)
        {
        case 0:
            alpha = opTitleRamp(work->timer, 0x46, 0x64);
            break;
        case 1:
            timer = work->timer;
            if (timer < 0)
            {
                alpha = 1.0f;
            }
            else if (timer < 10)
            {
                alpha = 1.0f - (f32)timer / 10.0f;
            }
            else if (timer < 12)
            {
                alpha = 0.0f;
                scale = 0.787f;
            }
            else if (timer < 32)
            {
                scale = 0.787f;
                alpha = (f32)(timer - 12) / 20.0f;
            }
            else
            {
                scale = 0.787f;
                alpha = 1.0f;
            }
            endX = ((f32)0x195 - 8.0f * scale) - (188.0f + -8.0f * scale);
            endY = (23.0f + 84.0f * scale) - (144.0f + 84.0f * scale);
            if (timer < 0)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 10)
            {
                offsetX = endX / 2.0f * ((f32)timer / 10.0f);
                offsetY = endY / 2.0f * ((f32)timer / 10.0f);
            }
            else if (timer < 12)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 32)
            {
                offsetX = endX / 2.0f * ((f32)(timer - 12) / 20.0f) + endX / 2.0f;
                offsetY = endY / 2.0f * ((f32)(timer - 12) / 20.0f) + endY / 2.0f;
            }
            else
            {
                offsetX = endX;
                offsetY = endY;
            }
            break;
        }
        frame = bpTexGetFrame(resource, 0xd);
        rect[0] = 188.0f + -8.0f * scale + offsetX;
        rect[1] = 144.0f + 84.0f * scale + offsetY;
        rect[2] = (f32)frame->width * scale;
        rect[3] = (f32)frame->height * scale;
        bpTexSetQuadRect(work->quads[1], rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->quads[1], color);

        /* Layer 2 */
        switch (work->mode)
        {
        case 0:
            alpha = opTitleRamp(work->timer, 0x78, 0xa5);
            break;
        case 1:
            timer = work->timer;
            if (timer < 0)
            {
                alpha = 1.0f;
            }
            else if (timer < 10)
            {
                alpha = 1.0f - (f32)timer / 10.0f;
            }
            else if (timer < 12)
            {
                alpha = 0.0f;
                scale = 0.787f;
            }
            else if (timer < 32)
            {
                alpha = (f32)(timer - 12) / 20.0f;
                scale = 0.787f;
            }
            else
            {
                scale = 0.787f;
                alpha = 1.0f;
            }
            endX = ((f32)0x195 + 182.0f * scale) - (188.0f + 182.0f * scale);
            endY = (23.0f - 6.0f * scale) - (144.0f + -6.0f * scale);
            if (timer < 0)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 10)
            {
                offsetX = endX / 2.0f * ((f32)timer / 10.0f);
                offsetY = endY / 2.0f * ((f32)timer / 10.0f);
            }
            else if (timer < 12)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 32)
            {
                offsetX = endX / 2.0f * ((f32)(timer - 12) / 20.0f) + endX / 2.0f;
                offsetY = endY / 2.0f * ((f32)(timer - 12) / 20.0f) + endY / 2.0f;
            }
            else
            {
                offsetX = endX;
                offsetY = endY;
            }
            break;
        }
        frame = bpTexGetFrame(resource, 0x24);
        rect[0] = 188.0f + 182.0f * scale + offsetX;
        rect[1] = 144.0f + -6.0f * scale + offsetY;
        rect[2] = (f32)frame->width * scale;
        rect[3] = (f32)frame->height * scale;
        bpTexSetQuadRect(work->quads[4], rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->quads[4], color);

        /* Layer 3 */
        switch (work->mode)
        {
        case 0:
            alpha = opTitleFadeInOut(work->timer, 0x5f, 0x82, 0xa0, 0xb4);
            break;
        case 1:
            timer = work->timer;
            if (timer < 0)
            {
                alpha = 0.0f;
            }
            else if (timer < 10)
            {
                alpha = 0.0f;
            }
            else if (timer < 12)
            {
                alpha = 0.0f;
            }
            else if (timer < 32)
            {
                alpha = 0.0f;
            }
            else
            {
                alpha = 0.0f;
            }
            if (timer < 0)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 10)
            {
                ratio = (f32)timer / 10.0f;
                offsetX = 98.5f * ratio;
                offsetY = -62.5f * ratio;
            }
            else if (timer < 12)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 32)
            {
                ratio = (f32)(timer - 12) / 20.0f;
                offsetX = 98.5f * ratio + 98.5f;
                offsetY = -62.5f * ratio + -62.5f;
            }
            else
            {
                offsetX = 197.0f;
                offsetY = -125.0f;
            }
            break;
        }
        frame = bpTexGetFrame(resource, 0x25);
        rect[0] = 368.0f + offsetX;
        rect[1] = 137.0f + offsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->quads[3], rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->quads[3], color);

        /* Layer 4 */
        switch (work->mode)
        {
        case 0:
            {
                f32 fade;
                if (work->timer < 0x90)
                {
                    fade = 0.0f;
                }
                else if (work->timer < 0x91)
                {
                    fade = (f32)(work->timer - 0x90);
                }
                else if (work->timer < 0xb4)
                {
                    fade = 1.0f - (f32)(work->timer - 0x91) / 35.0f;
                }
                else
                {
                    fade = 0.0f;
                }
                fade *= 0.4f;
                alpha = fade;
            }
            break;
        case 1:
            timer = work->timer;
            if (timer < 0)
            {
                alpha = 0.0f;
            }
            else if (timer < 10)
            {
                alpha = 0.0f;
            }
            else if (timer < 12)
            {
                alpha = 0.0f;
            }
            else if (timer < 32)
            {
                alpha = 0.0f;
            }
            else
            {
                alpha = 0.0f;
            }
            if (timer < 0)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 10)
            {
                ratio = (f32)timer / 10.0f;
                offsetX = 98.5f * ratio;
                offsetY = -62.5f * ratio;
            }
            else if (timer < 12)
            {
                offsetX = 0.0f;
                offsetY = 0.0f;
            }
            else if (timer < 32)
            {
                ratio = (f32)(timer - 12) / 20.0f;
                offsetX = 98.5f * ratio + 98.5f;
                offsetY = -62.5f * ratio + -62.5f;
            }
            else
            {
                offsetX = 197.0f;
                offsetY = -125.0f;
            }
            break;
        }
        frame = bpTexGetFrame(resource, 0x25);
        rect[0] = 368.0f + offsetX;
        rect[1] = 137.0f + offsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->quads[5], rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->quads[5], color);

        /* Layer 5 */
        switch (work->mode)
        {
        case 0:
            alpha = opTitleRamp(work->timer, 0x78, 0xdc);
            bpTexGetFrame(resource, 0x11);
            rect[0] = 0.0f;
            rect[1] = 0.0f;
            rect[2] = 640.0f;
            rect[3] = 448.0f;
            bpTexSetQuadRect(work->quads[2], rect);
            break;
        case 1:
            timer = work->timer;
            alpha = 1.0f - opTitleRamp(timer, 0, 25);
            ratio = opTitleRamp(timer, 0, 25);
            zoomX = 1.0f + 1.5f * ratio;
            zoomY = 1.0f - 0.8f * ratio;
            rect[0] = 0.0f;
            rect[1] = 0.0f;
            rect[2] = 640.0f;
            rect[3] = 0.0f;
            rect[4] = 640.0f;
            rect[5] = 448.0f;
            rect[6] = 0.0f;
            rect[7] = 448.0f;
            opTitleSetPoly(work->quads[2], rect, zoomX, zoomY);
            break;
        }
        bpTexGetFrame(resource, 0x11);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->quads[2], color);

        /* Stars */
        for (i = 0; i < 3; i++)
        {
            star = &work->stars[i];
            if (star->delay < star->value)
            {
                star->delay++;
            }
            else
            {
                star->delay = 0;
                star->value = (RpRandom() & 3) + 4;
                for (j = 0; j < 9; j++)
                {
                    slot = &work->slots[j];
                    if ((~slot->flag & 1) != 0)
                    {
                        break;
                    }
                }
                K_ASSERT(j < 9, 0x36f);
                slot->flag |= 1;
                slot->age = 0;
                slot->kind = i;
            }
        }
        switch (work->mode)
        {
        case 1:
            ratio = opTitleRamp(work->timer, 0, 25);
            zoomX = 1.0f + 1.5f * ratio;
            zoomY = 1.0f - 0.8f * ratio;
            break;
        }

        /* Slots */
        bpTexGetFrame(resource, 0xf);
        width = 1000.0f;
        height = 40.0f;
        for (i = 0; i < 9; i++)
        {
            slot = &work->slots[i];
            if ((~slot->flag & 1) == 0)
            {
                if (slot->age < 12)
                {
                    slot->age++;
                }
                else
                {
                    slot->flag &= ~1;
                    continue;
                }
                switch (slot->kind)
                {
                case 0:
                    offsetY = 127.0f;
                    break;
                case 1:
                    offsetY = 187.0f;
                    break;
                case 2:
                    offsetY = 236.0f;
                    break;
                }
                ratio = (f32)slot->age / 12.0f;
                switch (slot->kind)
                {
                case 0:
                case 2:
                    offsetX = 1840.0f * ratio - 1200.0f;
                    break;
                case 1:
                    offsetX = -1840.0f * ratio + 640.0f;
                    break;
                }
                switch (work->mode)
                {
                case 0:
                    rect[0] = offsetX;
                    rect[1] = offsetY;
                    rect[2] = width;
                    rect[3] = height;
                    bpTexSetQuadRect(slot->quad, rect);
                    break;
                case 1:
                    rect[0] = offsetX;
                    rect[1] = offsetY;
                    rect[2] = offsetX + width;
                    rect[3] = offsetY;
                    rect[4] = offsetX + width;
                    rect[5] = offsetY + height;
                    rect[6] = offsetX;
                    rect[7] = offsetY + height;
                    opTitleSetPoly(slot->quad, rect, zoomX, zoomY);
                    break;
                }
                color[0] = 0xff;
                color[1] = 0xff;
                color[2] = 0xff;
                color[3] = 0x14;
                bpTexSetQuadColor(slot->quad, color);
            }
        }
    }
}

#pragma pop

/* Draw the title screen layers.
 * Draws the title slots (rasters from opResGetTitleSprite). */
// FUN_00268E20
void opTitleDraw(void)
{
    RwRaster* raster;
    s32 i;
    OpTitleSlot* slot;
    void* resource;
    OpTitleWork* work;

    K_ASSERT(sOpTitle != NULL, 0x8e);
    work = sOpTitle;
    resource = opResGetTitleSprite(0);
    if ((~work->flags & 1) == 0)
    {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);

        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        raster = bpTexGetFrameRaster(bpTexGetFrame(resource, 0xe));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->quads[0], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[0], 4, 0, 2, 3);

        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        raster = bpTexGetFrameRaster(bpTexGetFrame(resource, 0xd));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->quads[1], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[1], 4, 0, 2, 3);

        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        raster = bpTexGetFrameRaster(bpTexGetFrame(resource, 0x25));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->quads[3], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[3], 4, 0, 2, 3);

        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        raster = bpTexGetFrameRaster(bpTexGetFrame(resource, 0x24));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->quads[4], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[4], 4, 0, 2, 3);

        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        for (i = 0; i < 9; i++)
        {
            slot = &work->slots[i];
            if ((~slot->flag & 1) == 0)
            {
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x6a);
                raster = bpTexGetFrameRaster(bpTexGetFrame(resource, 0x11));
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
                RwIm2DRenderTriangle(work->quads[2], 4, 0, 1, 2);
                RwIm2DRenderTriangle(work->quads[2], 4, 0, 2, 3);

                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x58);
                raster = bpTexGetFrameRaster(bpTexGetFrame(resource, 0xf));
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
                RwIm2DRenderTriangle(slot->quad, 4, 0, 1, 2);
                RwIm2DRenderTriangle(slot->quad, 4, 0, 2, 3);
            }
        }
    }
}

/* Set up the title screen when its resources arrived: six main quads (atlas frames 0xe, 0xd, 0x25, 0x24, 0x25, 0x11),
 * nine sparkle slots (frame 0xf) cleared, three stars with delay 0 and a random start value (RpRandom & 7), then
 * start the intro mode (opTitleStartIntro). */
// FUN_002692D0
void opTitleSetup(void)
{
    OpTitleWork* work;
    void* resource;
    void* frame;
    OpTitleSlot* slot;
    OpTitleStar* star;
    u32 random;
    s32 i;
    K_ASSERT(sOpTitle != NULL, 0x8e);
    work = sOpTitle;
    resource = opResGetTitleSprite(0);
    frame = bpTexGetFrame(resource, 0xe);
    bpTexSetQuadFrame(work->quads[0], frame);
    frame = bpTexGetFrame(resource, 0xd);
    bpTexSetQuadFrame(work->quads[1], frame);
    frame = bpTexGetFrame(resource, 0x25);
    bpTexSetQuadFrame(work->quads[3], frame);
    frame = bpTexGetFrame(resource, 0x24);
    bpTexSetQuadFrame(work->quads[4], frame);
    frame = bpTexGetFrame(resource, 0x25);
    bpTexSetQuadFrame(work->quads[5], frame);
    frame = bpTexGetFrame(resource, 0x11);
    bpTexSetQuadFrame(work->quads[2], frame);
    for (i = 0; i < 9; i++)
    {
        slot = &work->slots[i];
        slot->flag = 0;
        slot->age = 0;
        frame = bpTexGetFrame(resource, 0xf);
        bpTexSetQuadFrame(slot->quad, frame);
    }
    for (i = 0; i < 3; i++)
    {
        star = &work->stars[i];
        star->delay = 0;
        random = RpRandom();
        star->value = random & 7;
    }
    opTitleStartIntro();
    work->flags |= OP_TITLE_FLAG_ACTIVE;
}

// FUN_002694B0
void opTitleStop(void)
{
    K_ASSERT(sOpTitle != NULL, 0x8e);
    sOpTitle->flags &= ~(u32)OP_TITLE_FLAG_ACTIVE;
}


// FUN_00269500
void opTitleStartIntro(void)
{
    OpTitleWork* work;

    K_ASSERT(sOpTitle != NULL, 0x8e);
    work = sOpTitle;
    work->timer = 0;
    work->mode = 0;
    work->flags |= OP_TITLE_FLAG_TRANSITION_ACTIVE;
}

// FUN_00269550
void opTitleStartOutro(void)
{
    OpTitleWork* work;

    K_ASSERT(sOpTitle != NULL, 0x8e);
    work = sOpTitle;
    work->timer = 0;
    work->mode = 1;
    work->flags |= OP_TITLE_FLAG_TRANSITION_ACTIVE;
}

// FUN_002695B0
void opTitleSkipIntro(void)
{
    OpTitleWork* work;

    K_ASSERT(sOpTitle != NULL, 0x8e);
    work = sOpTitle;
    K_ASSERT((sOpTitle->flags & 4) != 0, 0x4bc);
    K_ASSERT(work->mode == 0, 0x4bd);
    work->timer = 200;
}







// FUN_00269640
u32 opTitleIsReady(void)
{
    K_ASSERT(sOpTitle != NULL, 0x8e);
    return sOpTitle->flags & OP_TITLE_FLAG_TRANSITION_ACTIVE;
}

/* Builds the index list of a COLUMNS x ROWS mesh: mode 0 is a plain quad grid, mode 1 a grid whose even rows are shifted by half a quad
 * (one extra triangle closes each row).
 * measured: opTitleCreateMesh edits 79 -> 0 with opt_loop_invariants on. `columns + 1`, `columns + 2` and `columns + 3` are written at their
 * uses and hoisted by the compiler: retail colours them between the body's own temporaries ($a3 value + 1, $a2 columns + 1, $a1 their sum,
 * $a0 columns + 2, $v1), i.e. they are numbered where the body evaluates them; as named locals set before the loops they are coloured
 * first (59 edits). The two `value + columns + 2` of the shifted quad are not hoisted in retail either (addu, addiu 2 at 0x002698A8). */
#pragma push
#pragma opt_loop_invariants on
/* Allocate a columns x rows quad mesh (plain or half-shifted rows). */
// FUN_00269690
OpTitleMesh* opTitleCreateMesh(s32 mode, s32 columns, s32 rows)
{
    OpTitleMesh* mesh;
    s32 vertexCount;
    s32 indexCount;
    s32 size;

    switch (mode) {
    case 0:
        vertexCount = (rows + 1) * (columns + 1);
        indexCount = columns * rows * 6;
        break;
    case 1:
        if ((rows & 1) != 0) {
            vertexCount = (rows / 2 + 1) * (columns * 2 + 3);
        } else {
            vertexCount = (columns + 2) * (rows / 2 + 1) + (columns + 1) * rows / 2;
        }
        indexCount = rows * (columns * 6 + 3);
        break;
    }
    size = 0;
    size += 0x20;
    size += vertexCount * 0x40;
    size += indexCount * 2;
    mesh = RwMalloc(size, 0x40000);
    mesh->vertices = (RwIm2DVertex*)(mesh + 1);
    mesh->indices = (u16*)(mesh->vertices + vertexCount);
    switch (mode) {
    case 0: {
        s32 gridColumn;
        s32 gridRow;
        s32 gridValue = 0;
        u16* gridIndices = mesh->indices;

        for (gridRow = 0; gridRow < rows; gridRow++) {
            for (gridColumn = 0; gridColumn < columns; gridColumn++) {
                gridIndices[0] = gridValue;
                gridIndices[1] = gridValue + 1;
                gridIndices[2] = gridValue + (columns + 1);
                gridIndices[3] = gridValue + 1;
                gridIndices[4] = gridValue + (columns + 2);
                gridIndices[5] = gridValue + (columns + 1);
                gridIndices += 6;
                gridValue++;
            }
            gridValue++;
        }
        break;
    }
    case 1: {
        s32 column;
        s32 shifted;
        s32 value;
        u16* indices;
        s32 row;

        value = 0;
        indices = mesh->indices;
        for (row = 0; row < rows; row++) {
            column = 0;
            shifted = ~row & 1;
            for (; column < columns; column++) {
                if (shifted) {
                    indices[0] = value;
                    indices[1] = value + 1;
                    indices[2] = value + columns + 2;
                    indices[3] = value + 1;
                    indices[4] = value + (columns + 3);
                    indices[5] = value + columns + 2;
                    indices += 6;
                    value++;
                } else {
                    indices[0] = value;
                    indices[1] = value + (columns + 2);
                    indices[2] = value + (columns + 1);
                    indices[3] = value;
                    indices[4] = value + 1;
                    indices[5] = value + (columns + 2);
                    indices += 6;
                    value++;
                }
            }
            if (shifted) {
                indices[0] = value;
                indices[1] = value + 1;
                indices[2] = value + (columns + 2);
                indices += 3;
                value += 2;
            } else {
                indices[0] = value;
                indices[1] = value + (columns + 2);
                indices[2] = value + (columns + 1);
                indices += 3;
                value++;
            }
        }
        break;
    }
    }
    mesh->mode = mode;
    mesh->width = columns;
    mesh->height = rows;
    mesh->vertexCount = vertexCount;
    mesh->indexCount = indexCount;
    return mesh;
}
#pragma opt_loop_invariants reset
#pragma pop
// FUN_002699A0
void opTitleFreeMesh(void* memory)
{
    RwFree(memory);
}

// FUN_002699D0
void opTitleDrawMesh(OpTitleMesh* mesh)
{
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, mesh->vertices, mesh->vertexCount, mesh->indices, mesh->indexCount);
}

/* Update the vertices of a mesh through a per-vertex callback.
 * Applies the callback to each vertex (position/colour from the mesh grid). */
// FUN_00269A10
void opTitle00269a10(OpTitleMesh* mesh, OpTitleMeshCallback* callback)
{
    f32 var_f0;
    s32 temp_22;
    s32 temp_4;
    s32 temp_4_2;
    u32 index;
    s32 column;
    s32 var_16_2;
    s32 row;
    s32 var_17_2;
    s32 stripColumn;
    s32 vertexIndex;
    OpTitleMeshArgs args;

    args.mesh = mesh;
    args.user = callback->user;
    temp_4 = mesh->mode;
    switch (temp_4)
    {
    case 0:
        for (row = 0; row < mesh->height + 1; row++)
        {
            for (column = 0; column < mesh->width + 1; column++)
            {
                temp_4_2 = mesh->width + 1;
                index = (u32)(column + temp_4_2 * row);
                args.u = (f32)column / (f32)mesh->width;
                args.v = (f32)row / (f32)mesh->height;
                args.index = index;
                callback->function(&args);
            }
        }
        return;
    case 1:
        vertexIndex = 0;
        for (var_17_2 = 0; var_17_2 < mesh->height + 1; var_17_2++)
        {
            temp_22 = ~var_17_2 & 1;
            if (temp_22 != 0)
            {
                var_16_2 = mesh->width + 2;
            }
            else
            {
                var_16_2 = mesh->width + 1;
            }
            for (stripColumn = 0; stripColumn < var_16_2; stripColumn++, vertexIndex++)
            {
                if (temp_22 != 0)
                {
                    if (stripColumn == 0)
                    {
                        var_f0 = 0.0f;
                    }
                    else if (stripColumn == var_16_2 - 1)
                    {
                        var_f0 = 1.0f;
                    }
                    else
                    {
                        var_f0 = 1.0f / (f32)mesh->width * (f32)(stripColumn - 1) +
                            1.0f / (f32)mesh->width / 2.0f;
                    }
                }
                else
                {
                    var_f0 = (f32)stripColumn / (f32)mesh->width;
                }
                args.u = var_f0;
                args.v = (f32)var_17_2 / (f32)mesh->height;
                args.index = (u32)vertexIndex;
                callback->function(&args);
            }
        }
        return;
    }
}

// Provisional name: a 4-line sinf wrapper whose callers are shuffle/persona code too: the 'opTitle' prefix is only the unit's address family, not a title-screen role
// FUN_00269C80
f32 opTitleSinf(f32 angle)
{
    return sinf(angle);
}


// Provisional name: a 4-line cosf wrapper whose callers are shuffle/persona code too: the opTitle prefix is only the unit's address family
// FUN_00269CA0
f32 opTitleCosf(f32 value)
{
    return cosf(value);
}

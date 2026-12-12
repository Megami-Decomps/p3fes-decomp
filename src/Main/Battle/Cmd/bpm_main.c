#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "frFont.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"

#include "Utils.h"
#include "rw/rwcore.h"
#include "Main/Battle/Cmd/bpm_main.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "itfMesRecords.h"
#include "frFontIds.h"
extern void* bpResGetFusionSpellMessage(s32 index);
void* bpmCreateLabel(const char* text);
void bpmReleaseLabel(void);
void bpmSetLabel(FrFontLineLayout* label);




// FUN_00248490
void bpmInit(BpcPanelWork *work)
{
    work->flags = 0;
    sBpc324 = work;
}

// FUN_002484A0
void bpmShutdown(void)
{
    K_ASSERT(sBpc324 != NULL, 0x3d);
    if ((sBpc324->flags & BPM_FLAG_ACTIVE) != 0) {
        bpmReleaseLabel();
    }
    sBpc324 = NULL;
}





/* BPC panel subtask state at sBpc324 / GP -0x49CC. */
/* BPC command subtask state at DAT_007CE328 / GP -0x49C8. */




// FUN_00248500
void bpmShowMessage(const char* text)
{
    K_ASSERT(sBpc324 != NULL, 0x3d);
    if ((sBpc324->flags & BPM_FLAG_ACTIVE) != 0) {
        bpmReleaseLabel();
    }
    bpmSetLabel(bpmCreateLabel(text));
}

// FUN_00248580
void bpmShowArchiveMessage(s32 handle, s32 recordIndex)
{
    K_ASSERT(sBpc324 != NULL, 0x3d);
    if ((sBpc324->flags & BPM_FLAG_ACTIVE) != 0) {
        bpmReleaseLabel();
    }
    bpmSetLabel(itfMesMngBuildRecordTextWithSlots(100, 100, 0.0f, -1, 2, 6, handle, recordIndex));
}

void bpmUpdateLayout(void);
#pragma push
#pragma opt_dead_assignments off
#pragma opt_lifetimes on
/* measured: nd 0 with both options (15 without lifetimes, 16 without dead-assignment control).
 * The staged cap edges and baseline all feed draw calls. BpTexGeometry is the shared
 * eight-float geometry type; f32 rect[4] instead gives nd 40 at the stack addresses. */
// FUN_00248620
void bpmUpdateLayout(void)
{
    u8 color[4];
    BpTexGeometry rect;
    BpcPanelWork* work;
    void* atlas;
    const BpTexFrameData* leftFrame;
    const BpTexFrameData* frame;
    FrFontLineLayout* line;
    f32 width;
    f32 halfWidth;
    f32 labelLeft;
    f32 labelRight;
    f32 cornerHalfWidth;
    f32 cornerLeft;
    f32 leftEdge;
    f32 rightEdge;
    f32 middleLeft;
    f32 middleWidth;
    f32 remaining;
    s32 labelY;
    s32 timer;

    K_ASSERT(sBpc324 != NULL, 0x3d);
    work = sBpc324;
    atlas = bpResGetTexture(1);
    if (work->flags & BPM_FLAG_ACTIVE) {
        timer = work->state;
        if (timer < 45) {
            work->state = timer + 1;
        } else {
            bpmReleaseLabel();
            work->flags &= ~1u;
        }
    }
    if ((~work->flags & 1u) != 0) {
        return;
    }
    work->flags |= BPM_FLAG_LAYOUT_UPDATED;

    width = 0.0f;
    for (line = work->font; line != NULL; line = line->prev) {
        width += (f32)frFontNodeWidth(line);
    }
    halfWidth = width / 2.0f;
    labelLeft = (f32)309 - halfWidth;
    leftEdge = labelLeft - 57.0f;

    leftFrame = bpTexGetFrame(atlas, 0x43);
    rect[0] = leftEdge;
    rect[1] = 100.0f;
    rect[2] = (f32)leftFrame->width;
    rect[3] = (f32)leftFrame->height;
    bpTexSetQuadRect(work->glyphs[0].vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = 255;
    bpTexSetQuadColor(work->glyphs[0].vertices, color);

    middleLeft = (f32)leftFrame->width + leftEdge;
    labelRight = (f32)309 + halfWidth;
    rightEdge = 57.0f + labelRight;
    rightEdge -= 16.0f;
    middleWidth = rightEdge - middleLeft;
    rect[0] = middleLeft;
    rect[1] = 100.0f;
    rect[2] = middleWidth;
    rect[3] = (f32)leftFrame->height;
    bpTexSetQuadRect(work->glyphs[1].vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = 255;
    bpTexSetQuadColor(work->glyphs[1].vertices, color);

    frame = bpTexGetFrame(atlas, 0x44);
    rect[0] = rightEdge;
    rect[1] = 100.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->glyphs[2].vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = 255;
    bpTexSetQuadColor(work->glyphs[2].vertices, color);

    frame = bpTexGetFrame(atlas, 0);
    middleLeft = labelLeft - 86.0f;
    rect[0] = middleLeft;
    rect[1] = 54.0f;
    rect[2] = (86.0f + labelRight) - middleLeft;
    rect[3] = (f32)((frame->height * 390) / 100);
    bpTexSetQuadRect(work->glyphs[3].vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = 255;
    bpTexSetQuadColor(work->glyphs[3].vertices, color);

    remaining = 0.0f;
    for (line = work->font; line != NULL; line = line->prev) {
        remaining += (f32)frFontNodeWidth(line);
    }
    line = work->font;
    {
        f32 fontY = 664.0f;
        labelY = fontY;
    }
    while (line != NULL) {
        s32 x;

        remaining -= (f32)frFontNodeWidth(line);
        x = 16.0f * (labelLeft + remaining);
        frFontSetLinePosition(line, x, labelY);
        line = line->prev;
    }
    color[0] = 200;
    color[1] = 230;
    color[2] = 255;
    color[3] = 255;
    frFontSetListColor(work->font,
                     ((u32)color[0] << 24) | ((u32)color[1] << 16) |
                     ((u32)color[2] << 8) | color[3]);

    frame = bpTexGetFrame(atlas, 0x42);
    cornerHalfWidth = width;
    cornerHalfWidth /= 2.0f;
    cornerLeft = (f32)309 - cornerHalfWidth;
    rect[0] = cornerLeft - 28.0f;
    rect[1] = 91.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->glyphs[4].vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = 255;
    bpTexSetQuadColor(work->glyphs[4].vertices, color);

    rect[0] = (28.0f + ((f32)309 + cornerHalfWidth)) - 16.0f;
    rect[1] = 91.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->glyphs[5].vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = 255;
    bpTexSetQuadColor(work->glyphs[5].vertices, color);
}
#pragma pop

/* Draw the action name banner.
 * Draws the banner quads and its text (frFontDrawListEx) when flags & 1. */
// FUN_00248BB0
void bpmDraw(void)
{
    BpcPanelWork* work;
    void*texture;
    RwRaster* frame;
    s32 flags;

    K_ASSERT(sBpc324 != NULL, 0x3d);
    work = sBpc324;
    texture = bpResGetTexture(1);
    flags = ~work->flags;
    if ((flags & 1u) == 0) {
        if ((flags & 2u) != 0) {
            bpmUpdateLayout();
        }
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        frame = bpTexGetFrameRaster(bpTexGetFrame(texture, 0));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->glyphs[3].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glyphs[3].vertices, 4, 0, 2, 3);
        frame = bpTexGetFrameRaster(bpTexGetFrame(texture, 0x43));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->glyphs[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glyphs[0].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->glyphs[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glyphs[1].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->glyphs[2].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glyphs[2].vertices, 4, 0, 2, 3);
        frFontDrawListEx(work->font, 1, 0);
        frame = bpTexGetFrameRaster(bpTexGetFrame(texture, 0x42));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->glyphs[4].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glyphs[4].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->glyphs[5].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glyphs[5].vertices, 4, 0, 2, 3);
    }
}

// FUN_00248F40
void* bpmCreateLabel(const char* text)
{
    void* resource;

    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    resource = frFontCreateTextList(text, 2, 6, 0, NULL);
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    return resource;
}

/* Install a text line as the banner and start its 45-flip display.
 * Positions the label (0x640, 0x320), scale 0, colour -1, stores it in BpcPanelWork.font, sets the six banner quads
 * (atlas 1 frames 0x43, 0x44, 0, 0x42), state = 0, flags |= 1 and clears 2. */
// FUN_00248FC0
void bpmSetLabel(FrFontLineLayout* label)
{
    BpcPanelWork* work;
    void*texture;
    void*frame;
    u32 flags;

    K_ASSERT(sBpc324 != NULL, 0x3d);
    work = sBpc324;
    texture = bpResGetTexture(1);
    frFontSetLinePosition(label, 0x640, 0x320);
    frFontSetListDepth(label, 0.0f);
    frFontSetListColor(label, (u32)-1);
    work->font = label;
    frame = bpTexGetFrame(texture, 0x43);
    bpTexSetQuadFrame(work->glyphs[0].vertices, frame);
    bpTexSetQuadFrameMode(work->glyphs[1].vertices, frame, 1);
    bpTexSetQuadFrame(work->glyphs[2].vertices, bpTexGetFrame(texture, 0x44));
    bpTexSetQuadFrame(work->glyphs[3].vertices, bpTexGetFrame(texture, 0));
    frame = bpTexGetFrame(texture, 0x42);
    bpTexSetQuadFrame(work->glyphs[4].vertices, frame);
    bpTexSetQuadFrame(work->glyphs[5].vertices, frame);
    work->state = 0;
    flags = work->flags | BPM_FLAG_ACTIVE;
    work->flags = flags;
    work->flags = flags & ~2u;
}

// FUN_00249130
u32 bpmIsActive(void)
{
    K_ASSERT(sBpc324 != NULL, 0x3d);
    return sBpc324->flags & BPM_FLAG_ACTIVE;
}

// FUN_00249180
void bpmHide(void)
{
    BpcPanelWork* work;

    K_ASSERT(sBpc324 != NULL, 0x3d);
    work = sBpc324;
    if (work->flags & BPM_FLAG_ACTIVE)
    {
        bpmReleaseLabel();
        work->flags &= ~1;
    }
}

// FUN_002491F0
void bpmReleaseLabel(void)
{
    K_ASSERT(sBpc324 != NULL, 0x3d);
    frFontListReleaseWhenFaded(sBpc324->font);
}






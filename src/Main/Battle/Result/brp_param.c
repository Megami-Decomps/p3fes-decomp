#include "rw/rwcore.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/bp_ifont.h"
#include "Main/Battle/Result/brp_param.h"
#include "Kernel/Kwln/kwln.h"
#include "g_flags.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "libm.h"
#include "frFontIds.h"
#include "nmCmdListIds.h"
#include "h_cdvdFiles.h"
#include "Main/Battle/Result/br_cardIds.h"

static BrpParamWork* sBrpParam; // gBrpParamWork


#include "Utils.h"
#include "Main/OpEd/op_fade_mid.h"
#define sOpTailG (*(u32 **)(uintptr_t)0x007ce3e8)
#define OP_F80BC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cadac)
#define OP_F80D8 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cadc8)
#define OP_F81F8 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007caee8)
#define OP_F82BC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafac)
#define OP_F82C0 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafb0)
#define OP_F82C4 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafb4)
#define OP_F82FC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafec)
#define OP_F839C (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cb08c)
#include "frFont.h"
#include "nmMesWindow.h"
#include "Main/Battle/Result/br_panel.h"
#include "h_cdvd.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Result/br_item.h"
#include "Main/Battle/Data/datCalc.h"
#include "libc.h"
#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)
extern void* h_perefect2GetCampResource(s32 index);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);



#define OP_U8(base, offset) (*(u8 *)((u8 *)(base) + (offset)))
#define OP_S8(base, offset) (*(s8 *)((u8 *)(base) + (offset)))
#define OP_U16(base, offset) (*(u16 *)((u8 *)(base) + (offset)))
#define OP_S16(base, offset) (*(s16 *)((u8 *)(base) + (offset)))
#define OP_PTR(base, offset) (*(void **)((u8 *)(base) + (offset)))
#define OP_WORD(base, index) (((u32 *)(base))[index])
#define OP_ALLOC(size, flags) RwMalloc((size), (flags))



// FUN_00276D10
void brpParamInit(BrpParamWork *work)
{
    work->flags = 0;
    work->unlockedSkillIndex = 0;
    work->unlockedSkillLevel = 0;
    work->fontCount = 0;
    gBrpParamWork = work;
}

// FUN_00276d30
void brpParamShutdown(void)
{
    OP_MATCH_ASSERT(gBrpParamWork != NULL, 0x61);
    if ((gBrpParamWork->flags & BRP_PARAM_FLAG_ACTIVE) != 0)
        brpParamReleaseTexts();
    gBrpParamWork = NULL;
}

/* Create the parameter panel (quads, numbers) and lay it out.
 * Builds the panel from the maestro blob resources (res 1, 8, 10), the entries' number sprites (bpIFontSetNumber) and
 * runs brpParamLayout. */
// FUN_00276d90
void brpParamCreate(void)
{
    BrpParamWork* work;
    MaestroBlobNode* res8;
    MaestroBlobNode* res10;
    void* res1;
    s32 i;

    OP_MATCH_ASSERT(gBrpParamWork != NULL, 0x61);
    work = gBrpParamWork;
    res8 = h_perefect2GetCampResource(CAMP_RES_MAIN05);
    res10 = h_perefect2GetCampResource(CAMP_RES_STATUS02);
    res1 = brResGetIcon(1);
    OP_MATCH_ASSERT((~work->flags & 1) != 0, 0x84);

    maestroBlobSetQuad(work->panel15, res8, 0x15);
    maestroBlobSetQuadEdge(work->panel15Alt, res8, 0x15, 1);
    maestroBlobSetQuad(work->panel17, res8, 0x17);
    bpTexSetQuadFrame(work->texture1, bpTexGetFrame(res1, 1));
    bpTexSetQuadFrame(work->texture0, bpTexGetFrame(res1, 0));
    bpTexSetQuadFrame(work->texture0Alt, bpTexGetFrame(res1, 0));

    for (i = 0; i < 5; i++)
    {
        BrpParamEntry* entry = &work->entries[i];
        maestroBlobSetQuad(entry->panel14, res10, 0x14);
        maestroBlobSetQuadEdge(entry->panel14Alt, res10, 0x14, 1);
        maestroBlobSetQuad(entry->panel15, res10, 0x15);
        bpIFontSetNumber(entry->draw, 2, entry->statNumber, 2);
        maestroBlobSetQuad(entry->panel18, res10, 0x18);
        maestroBlobSetQuad(entry->panel1b, res10, 0x1b);
    }

    for (i = 0; i < 8; i++)
        maestroBlobSetQuad(work->list12[i].quad, res8, 0x12);
    maestroBlobSetQuad(work->panel13, res8, 0x13);
    for (i = 0; i < 7; i++)
        maestroBlobSetQuad(work->list14[i], res8, 0x14);

    bpIFontSetNumber(work->draw, 2, work->unlockedSkillLevel, 2);
    work->state = 0;
    work->frame = 0;
    brpParamLayout();
    work->flags &= ~0x40u;
    work->flags |= BRP_PARAM_FLAG_ACTIVE;
}


/* GP-owned work records are shared with the adjacent opening/ending TU. */



// Provisional name: same 'Param' reading; releases the skill texts and the label
// FUN_00277070
void brpParamReleaseTexts(void)
{
    BrpParamWork* work;
    OP_MATCH_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    if (work->fontCount != 0)
        brpParamReleaseSkillTexts();
    if ((work->flags & BRP_PARAM_FLAG_HAS_LABEL) != 0)
        brpParamReleaseLabel();
    work->flags &= ~1u;
}

/* Per-flip update of the parameter (stat bars) panel.
 * When flags & 1 advances the panel animation and runs the layout brpParamLayout. */
// FUN_002770f0
void brpParamUpdate(void)
{
    BrpParamWork* work;
    u32 flags;
    OP_MATCH_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    flags = work->flags;
    if ((~flags & 1) != 0)
        return;
    if ((flags & 4) != 0)
    {
        if (work->state < 0x14)
            work->state++;
        else
        {
            work->flags &= ~8u;
            work->flags &= ~4u;
        }
    }
    work->frame++;
    work->frame %= 10;
    if ((work->flags & BRP_PARAM_FLAG_SKILL_TIMER) != 0)
    {
        if (work->timer < 0x1e)
            work->timer++;
        else
            work->flags &= ~0x10u;
    }
    brpParamLayout();
}

/* Blend of one colour channel between its two end values. Retail inlines it four times in brpParamLayout: the label colour fades from
 * (199, 185, 255, 255) to (254, 255, 160, 255), and the alpha channel keeps its unfolded `t * 0.0f` delta, which only an inline parameter leaves. */
static inline u8 brpParamLerpByte(f32 from, f32 to, f32 t)
{
    return (u8)(from + (to - from) * t);
}

/* measured: brpParamLayout fnalign edit instructions 82 -> 0 with opt_lifetimes (the loop counters and the fade variables share registers). */
#pragma push
#pragma opt_lifetimes on
/* Draws the result parameter panel: the stat list, the label fade, the entry bars and the cursor. */
// Provisional name: runev2p-bab (FORCED reachability only): patched to ret the same 73,048 px vanish as with brpParamCreate patched (first hit flip 2220, together with Create), so the layout part is not separated from Create; it runs per flip (628 flips in the older run) but placement versus per-stat-gain animation is not told apart
// FUN_002771F0
void brpParamLayout(void)
{
    BrpParamWork* work;
    MaestroBlobNode* res8;
    MaestroBlobNode* res10;
    void* res1;
    BpTexFrameData* frame;
    BrpParamListItem* item;
    BrpParamEntry* entry;
    RwIm2DVertex* quad;
    BpTexGeometry rect;
    u8 color[4];
    f32 blend;
    f32 alpha;
    f32 x;
    f32 y;
    f32 rowOffset;
    f32 rowY;
    f32 wobble;
    f32 barWidth;
    f32 tipWidth;
    s32 i;
    s32 j;

    K_ASSERT(sBrpParam != NULL, 0x61);
    work = sBrpParam;
    res8 = h_perefect2GetCampResource(CAMP_RES_MAIN05);
    res10 = h_perefect2GetCampResource(CAMP_RES_STATUS02);
    res1 = brResGetIcon(1);
    rect[0] = (f32)411;
    rect[1] = 326.0f;
    rect[2] = (f32)maestroBlobGetEntryWidth(res8, 0x15);
    rect[3] = (f32)maestroBlobGetEntryHeight(res8, 0x15);
    bpTexSetQuadRect(work->panel15, rect);
    rect[0] = (f32)411 + (f32)maestroBlobGetEntryWidth(res8, 0x15);
    rect[1] = 326.0f;
    rect[2] = 31.0f;
    rect[3] = (f32)maestroBlobGetEntryHeight(res8, 0x15);
    bpTexSetQuadRect(work->panel15Alt, rect);
    rect[0] = (f32)557;
    rect[1] = 326.0f;
    rect[2] = (f32)maestroBlobGetEntryWidth(res8, 0x17);
    rect[3] = (f32)maestroBlobGetEntryHeight(res8, 0x17);
    bpTexSetQuadRect(work->panel17, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadColor(work->panel15, color);
    bpTexSetQuadColor(work->panel15Alt, color);
    bpTexSetQuadColor(work->panel17, color);
    for (i = 0; i < 8; i++) {
        item = &work->list12[i];
        x = 34.0f + 190.0f * (f32)(i / 4);
        y = 316.0f + 24.0f * (f32)(i % 4);
        rect[0] = x;
        rect[1] = y;
        rect[2] = (f32)maestroBlobGetEntryWidth(res8, 0x12);
        rect[3] = (f32)maestroBlobGetEntryHeight(res8, 0x12);
        bpTexSetQuadRect(item->quad, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(item->quad, color);
    }
    color[0] = 0xc7;
    color[1] = 0xb9;
    color[2] = 0xff;
    color[3] = 0xff;
    for (i = 0; i < work->fontCount; i++) {
        item = &work->list12[i];
        x = 34.0f + 190.0f * (f32)(i / 4);
        y = (f32)315 + 24.0f * (f32)(i % 4);
        frFontSetLinePosition(item->fontHandle, (s32)(16.0f * (10.0f + x)), (s32)(8.0f * (y - 0.8f)));
        frFontSetListColor(item->fontHandle, (color[0] << 24) | (color[1] << 16) | (color[2] << 8) | color[3]);
    }
    if ((work->flags & BRP_PARAM_FLAG_HAS_LABEL) != 0) {
        if ((work->flags & BRP_PARAM_FLAG_SKILL_TIMER) != 0) {
            if (work->timer < 5) {
                blend = 0.0f;
            } else if (work->timer < 10) {
                blend = (f32)(work->timer - 5) / 5.0f;
            } else if (work->timer < 20) {
                blend = 1.0f;
            } else if (work->timer < 30) {
                blend = 1.0f - ((f32)(work->timer - 20) / 10.0f);
            } else {
                blend = 0.0f;
            }
        } else {
            blend = 0.0f;
        }
        x = 16.0f * 424.0f;
        y = 8.0f * 338.0f;
        frFontSetLinePosition(work->labelFontHandle, (s32)x, (s32)y);
        color[0] = brpParamLerpByte(199.0f, 254.0f, blend);
        color[1] = brpParamLerpByte(185.0f, 255.0f, blend);
        color[2] = brpParamLerpByte(255.0f, 160.0f, blend);
        color[3] = brpParamLerpByte(255.0f, 255.0f, blend);
        frFontSetListColor(work->labelFontHandle, (color[0] << 24) | (color[1] << 16) | (color[2] << 8) | color[3]);
        rect[0] = 414.0f;
        rect[1] = (f32)343;
        rect[2] = (f32)maestroBlobGetEntryWidth(res8, 0x13);
        rect[3] = (f32)maestroBlobGetEntryHeight(res8, 0x13);
        bpTexSetQuadRect(work->panel13, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(work->panel13, color);
        if ((work->flags & BRP_PARAM_FLAG_SKILL_TIMER) != 0) {
            if (work->timer < 5) {
                alpha = 0.0f;
            } else if (work->timer < 10) {
                alpha = (f32)(work->timer - 5) / 5.0f;
            } else if (work->timer < 20) {
                alpha = 1.0f;
            } else if (work->timer < 30) {
                alpha = 1.0f - ((f32)(work->timer - 20) / 10.0f);
            } else {
                alpha = 0.0f;
            }
        } else {
            alpha = 0.0f;
        }
        frame = bpTexGetFrame(res1, 1);
        rect[0] = (f32)407;
        rect[1] = (f32)319;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->texture1, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->texture1, color);
        frame = bpTexGetFrame(res1, 0);
        rect[0] = (f32)405;
        rect[1] = (f32)333;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->texture0, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->texture0, color);
    }
    for (i = 0; i < work->unlockedSkillIndex; i++) {
        x = 414.0f + 62.0f * (f32)(i / 2);
        y = 366.0f + 24.0f * (f32)(i % 2);
        rect[0] = x;
        rect[1] = y;
        rect[2] = (f32)maestroBlobGetEntryWidth(res8, 0x14);
        rect[3] = (f32)maestroBlobGetEntryHeight(res8, 0x14);
        quad = work->list14[i];
        bpTexSetQuadRect(quad, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(quad, color);
    }
    rect[0] = (f32)526;
    rect[1] = 328.0f;
    bpIFontLayoutNumberCentered(work->draw, 2, work->unlockedSkillLevel, 2, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    for (i = 0; i < 2; i++) {
        bpTexSetQuadColor(work->draw[i], color);
    }
    for (i = 0; i < 5; i++) {
        entry = &work->entries[i];
        rect[0] = 104.0f;
        rowOffset = 19.0f * (f32)i;
        rowY = (129.0f + rowOffset) - 25.0f;
        rect[1] = rowY;
        rect[2] = (f32)maestroBlobGetEntryWidth(res10, 0x14);
        rect[3] = 0.9f + (f32)maestroBlobGetEntryHeight(res10, 0x14);
        bpTexSetQuadRect(entry->panel14, rect);
        rect[0] = 104.0f + (f32)maestroBlobGetEntryWidth(res10, 0x14);
        rect[1] = rowY;
        rect[2] = 220.0f;
        rect[3] = 0.9f + (f32)maestroBlobGetEntryHeight(res10, 0x14);
        bpTexSetQuadRect(entry->panel14Alt, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(entry->panel14, color);
        bpTexSetQuadColor(entry->panel14Alt, color);
        rect[0] = 333.5f;
        rect[1] = rowY;
        rect[2] = (f32)maestroBlobGetEntryWidth(res10, 0x15);
        rect[3] = 0.9f + (f32)maestroBlobGetEntryHeight(res10, 0x15);
        bpTexSetQuadRect(entry->panel15, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(entry->panel15, color);
        rect[0] = 69.0f;
        rect[1] = (131.0f + rowOffset) - 25.0f;
        bpIFontLayoutNumberCentered(entry->draw, 2, entry->statNumber, 2, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        for (j = 0; j < 2; j++) {
            bpTexSetQuadColor(entry->draw[j], color);
        }
        switch (entry->statValue) {
        case 0:
            barWidth = 0.0f;
            break;
        case 99:
            barWidth = 229.0f;
            break;
        default:
            barWidth = 2.0f + ((225.0f * (f32)entry->statValue) / 98.0f);
            break;
        }
        rect[0] = 108.0f;
        rowY = 105.0f + rowOffset;
        rect[1] = rowY;
        rect[2] = barWidth;
        rect[3] = (f32)maestroBlobGetEntryHeight(res10, 0x18);
        bpTexSetQuadRect(entry->panel18, rect);
        bpTexSetQuadDepth(entry->panel18, (f32)0xffff);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(entry->panel18, color);
        if ((work->flags & BRP_PARAM_FLAG_STAT_GAIN_FADE) != 0) {
            if (work->state < 10) {
                alpha = 1.0f;
            } else if (work->state < 20) {
                alpha = 1.0f - ((f32)(work->state - 10) / 10.0f);
            }
        } else {
            alpha = 1.0f;
        }
        wobble = 0.8f + 0.2f * sinf(3.1415927f * (2.0f * ((f32)work->frame / 10.0f)));
        switch (entry->statValue) {
        case 0:
            barWidth = 0.0f;
            break;
        case 99:
            barWidth = 229.0f;
            break;
        default:
            barWidth = 2.0f + ((225.0f * (f32)entry->statValue) / 98.0f);
            break;
        }
        switch (entry->statGain) {
        case 0:
            tipWidth = 0.0f;
            break;
        case 1:
            tipWidth = 4.0f;
            break;
        default:
            tipWidth = 3.0f + ((224.0f * (f32)entry->statGain) / 98.0f);
            break;
        }
        rect[0] = (108.0f + barWidth) - tipWidth;
        rect[1] = rowY;
        rect[2] = tipWidth;
        rect[3] = (f32)maestroBlobGetEntryHeight(res10, 0x1b);
        bpTexSetQuadRect(entry->panel1b, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha * wobble);
        bpTexSetQuadColor(entry->panel1b, color);
    }
    x = 25.0f + 190.0f * (f32)work->cursorCol;
    y = (f32)309 + 24.0f * (f32)work->cursorRow;
    frame = bpTexGetFrame(res1, 0);
    rect[0] = x;
    rect[1] = y;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->texture0Alt, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadColor(work->texture0Alt, color);
}
#pragma pop

/* Draws the parameter panel: the skill list, the level-up entries and the cursor's skill window.
 * measured: brpParamDraw edits 166 -> 0 with opt_lifetimes on (the loop counters share $s2 and the device slot addresses are
 * re-formed per block). The render state and triangle calls are the SDK macros: with pointer locals to the rwGlobals slots the
 * slot addresses were coloured as locals (99 edits). The entry loop runs on `i` and its digit loop on `j`; the font loop reads
 * through an element pointer (retail's base-first addu at 0x0027885C, matching-levers E.5); the plain digit loop passes
 * `work->draw[i]` directly (a named item there is coloured ahead of the counter). */
#pragma push
#pragma opt_lifetimes on
/* Draw the parameter (stat bars) panel.
 * Draws the panel quads (stat bar entries, list, backdrop) and texts (frFontDrawListEx). */
// FUN_00278550
void brpParamDraw(void)
{
    BrpParamWork* work;
    MaestroBlobNode* res8;
    MaestroBlobNode* res10;
    void* res1;
    BpTexFrameData* frame;
    RwRaster* raster;
    RwIm2DVertex quad[4];
    BpTexGeometry rect;
    s32 i;
    RwIm2DVertex* item;
    BrpParamEntry* entry;
    s32 j;
    s32 skill;

    K_ASSERT(sBrpParam != NULL, 0x61);
    work = sBrpParam;
    res8 = h_perefect2GetCampResource(CAMP_RES_MAIN05);
    res10 = h_perefect2GetCampResource(CAMP_RES_STATUS02);
    res1 = brResGetIcon(1);
    if ((~work->flags & 1) == 0 && (work->flags & BRP_PARAM_FLAG_HIDDEN) == 0) {
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);
        if ((work->flags & BRP_PARAM_FLAG_SKILL_CURSOR) != 0) {
            frame = bpTexGetFrame(res1, 2);
            bpTexSetQuadFrame(quad, frame);
            rect[0] = 302.0f;
            rect[1] = 225.0f;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(quad, rect);
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RwIm2DRenderTriangle(quad, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad, 4, 0, 2, 3);
        }
        for (i = 0; i < 8; i++) {
            item = work->list12[7 - i].quad;
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res8, 0x12));
            RwIm2DRenderTriangle(item, 4, 0, 1, 2);
            RwIm2DRenderTriangle(item, 4, 0, 2, 3);
        }
        for (i = 0; i < work->fontCount; i++) {
            BrpParamListItem* listItem = &work->list12[i];

            frFontDrawListEx(listItem->fontHandle, 1, 0);
        }
        if ((work->flags & BRP_PARAM_FLAG_HAS_LABEL) != 0) {
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            raster = maestroBlobGetEntryRaster(res8, 0x15);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            RwIm2DRenderTriangle(work->panel15, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->panel15, 4, 0, 2, 3);
            RwIm2DRenderTriangle(work->panel15Alt, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->panel15Alt, 4, 0, 2, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res8, 0x17));
            RwIm2DRenderTriangle(work->panel17, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->panel17, 4, 0, 2, 3);
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res8, 0x13));
            RwIm2DRenderTriangle(work->panel13, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->panel13, 4, 0, 2, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(res1, 1)));
            RwIm2DRenderTriangle(work->texture1, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->texture1, 4, 0, 2, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(res1, 0)));
            RwIm2DRenderTriangle(work->texture0, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->texture0, 4, 0, 2, 3);
            frFontDrawListEx(work->labelFontHandle, 1, 0);
            for (i = 0; i < work->unlockedSkillIndex; i++) {
                RpSkyRenderStateSet(3, (void*)0x717fb);
                RpSkyRenderStateSet(2, (void*)0x44);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res8, 0x14));
                item = work->list14[i];
                RwIm2DRenderTriangle(item, 4, 0, 1, 2);
                RwIm2DRenderTriangle(item, 4, 0, 2, 3);
            }
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetTexture(2));
            for (i = 0; i < 2; i++) {
                RwIm2DRenderTriangle(work->draw[i], 4, 0, 1, 2);
                RwIm2DRenderTriangle(work->draw[i], 4, 0, 2, 3);
            }
        }
        for (i = 0; i < 5; i++) {
            entry = &work->entries[i];
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            raster = maestroBlobGetEntryRaster(res10, 0x14);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            RwIm2DRenderTriangle(entry->panel14, 4, 0, 1, 2);
            RwIm2DRenderTriangle(entry->panel14, 4, 0, 2, 3);
            RwIm2DRenderTriangle(entry->panel14Alt, 4, 0, 1, 2);
            RwIm2DRenderTriangle(entry->panel14Alt, 4, 0, 2, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res10, 0x15));
            RwIm2DRenderTriangle(entry->panel15, 4, 0, 1, 2);
            RwIm2DRenderTriangle(entry->panel15, 4, 0, 2, 3);
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetTexture(2));
            for (j = 0; j < 2; j++) {
                item = entry->draw[j];
                RwIm2DRenderTriangle(item, 4, 0, 1, 2);
                RwIm2DRenderTriangle(item, 4, 0, 2, 3);
            }
            RpSkyRenderStateSet(3, (void*)0x717fb);
            RpSkyRenderStateSet(2, (void*)0x44);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res10, 0x18));
            RwIm2DRenderTriangle(entry->panel18, 4, 0, 1, 2);
            RwIm2DRenderTriangle(entry->panel18, 4, 0, 2, 3);
            if ((work->flags & BRP_PARAM_FLAG_SHOW_STAT_GAINS) != 0) {
                RpSkyRenderStateSet(3, (void*)0x717fb);
                RpSkyRenderStateSet(2, (void*)0x44);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, maestroBlobGetEntryRaster(res10, 0x1b));
                RwIm2DRenderTriangle(entry->panel1b, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->panel1b, 4, 0, 2, 3);
            }
        }
        if ((work->flags & BRP_PARAM_FLAG_SKILL_CURSOR) != 0) {
            skill = gBrpCursorSkillId;
            if (skill != -1) {
                nmHelpMessageDraw(0x13c, 0x100, 0.0f, -1, 1, 6, NM_HELP_SKILL, skill);
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(res1, 0)));
            RpSkyRenderStateSet(3, (void*)0x71801);
            RpSkyRenderStateSet(2, (void*)0x48);
            RwIm2DRenderTriangle(work->texture0Alt, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->texture0Alt, 4, 0, 2, 3);
        }
    }
}
#pragma opt_lifetimes reset
#pragma pop

// Provisional name: 'SkillText' = the font lists of list12 (the skill rows)
// FUN_00279120
void brpParamReleaseSkillTexts(void)
{
    s32 i;
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    for (i = 0; i < work->fontCount; i++) {
        BrpParamListItem* item = &work->list12[i];
        frFontListReleaseWhenFaded(item->fontHandle);
    }
    work->fontCount = 0;
}

// FUN_002791b0
void brpParamAddSkillText(u32 id)
{
    BrpParamWork* root;
    BrpParamListItem* item;
    FrFontLineLayout* handle;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    root = (BrpParamWork*)gBrpParamWork;
    item = &root->list12[root->fontCount];
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    handle = frFontCreateTextList(
        gSkillNameTable[id & 0xffff], 1, 6, 0, NULL);
    frFontSetLinePosition(handle, 0x640, 0x320);
    frFontSetListDepth(handle, 0.0f);
    item->fontHandle = handle;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    root->fontCount++;
}

// Provisional name: 'Label' = labelFontHandle (flag 2): a skill-name text line created by brpParamSetLabel
// FUN_002792c0
void brpParamReleaseLabel(void)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    if ((work->flags & BRP_PARAM_FLAG_HAS_LABEL) != 0) {
        frFontListReleaseWhenFaded(work->labelFontHandle);
    }
    work->flags &= ~2u;
}

// Provisional name: runev2p-bab (FORCED reachability only): patched to ret the right-hand label column (the NEXT (Lv n) tab and the upcoming skill name, 12,960 px, bbox 411,327,615,437) disappears; which labels exactly it creates is open because the message window covers half of the region
// FUN_00279330
void brpParamSetLabel(u32 id)
{
    BrpParamWork* work;
    FrFontLineLayout* handle;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    if ((~work->flags & 2) == 0) {
        K_Assert("brp_param.c", 0x3e0);
    }
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    handle = frFontCreateTextList(
        gSkillNameTable[id & 0xffff], 1, 6, 0, NULL);
    frFontSetLinePosition(handle, 0x640, 0x320);
    frFontSetListDepth(handle, 0.0f);
    work->labelFontHandle = handle;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->flags |= BRP_PARAM_FLAG_HAS_LABEL;
}

// FUN_00279450
void brpParamSetUnlockedSkillLevel(u32 level)
{
    BrpParamWork* work;

    K_ASSERT(sBrpParam != NULL, 0x61);
    work = sBrpParam;
    work->unlockedSkillLevel = level;
    bpIFontSetNumber(work->draw, 2, level, 2);
}

// FUN_002794c0
void brpParamSetUnlockedSkillIndex(u32 index)
{
    K_ASSERT(sBrpParam != NULL, 0x61);
    sBrpParam->unlockedSkillIndex = index;
}

// FUN_00279510
void brpParamSetStatNumber(s32 index, u32 value)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    work->entries[index].statNumber = value;
}

// FUN_00279580
void brpParamSetStatValue(s32 index, u32 value)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    work->entries[index].statValue = value;
}

// FUN_002795f0
void brpParamSetStatGain(s32 index, u32 value)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    work->entries[index].statGain = value;
}

// FUN_00279660
void brpParamShowStatGains(void)
{
    K_ASSERT(gBrpParamWork != NULL, 0x61);
    gBrpParamWork->flags |= BRP_PARAM_FLAG_SHOW_STAT_GAINS;
}

// FUN_002796b0
void brpParamStartStatGainFade(void)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = gBrpParamWork;
    work->state = 0;
    work->flags |= BRP_PARAM_FLAG_STAT_GAIN_FADE;
}

// FUN_00279700
u32 brpParamIsStatGainFadeActive(void)
{
    K_ASSERT(gBrpParamWork != NULL, 0x61);
    return gBrpParamWork->flags & BRP_PARAM_FLAG_STAT_GAIN_FADE;
}
// Provisional name: the 30-flip timer of flag 0x10 blends the entries (timer < 5 / < 10 ramps); 'skill timer' reading from its two callers (skill-learn start/finish)
// FUN_00279750
void brpParamStartSkillTimer(void)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = gBrpParamWork;
    work->timer = 0;
    work->flags |= BRP_PARAM_FLAG_SKILL_TIMER;
}

// Provisional name: polls flag 0x10 of the 30-flip timer from brpSeqUpdate
// FUN_002797a0
u32 brpParamIsSkillTimerRunning(void)
{
    K_ASSERT(gBrpParamWork != NULL, 0x61);
    return gBrpParamWork->flags & BRP_PARAM_FLAG_SKILL_TIMER;
}

// Provisional name: flag 0x20 makes the draw show the skill cursor quad and the skill help text; seen in vfuse/vspec only
// FUN_002797f0
void brpParamEnableSkillCursor(void)
{
    K_ASSERT(gBrpParamWork != NULL, 0x61);
    gBrpParamWork->flags |= BRP_PARAM_FLAG_SKILL_CURSOR;
}

// Provisional name: inverse of the Enable row
// FUN_00279840
void brpParamDisableSkillCursor(void)
{
    K_ASSERT(gBrpParamWork != NULL, 0x61);
    gBrpParamWork->flags &= ~0x20u;
}

// FUN_00279890
void brpParamSetCursor(u32 column, u32 row)
{
    BrpParamWork* work;

    K_ASSERT(gBrpParamWork != NULL, 0x61);
    work = (BrpParamWork*)gBrpParamWork;
    work->cursorCol = column;
    work->cursorRow = row;
}

// FUN_002798f0
void brpParamHide(void)
{
    K_ASSERT(gBrpParamWork != NULL, 0x61);
    gBrpParamWork->flags |= BRP_PARAM_FLAG_HIDDEN;
}




/* Retail helpers used by the opening/ending result state. */




























// FUN_00279940
EdCreditsData* edCreditsBuildData(const EdCreditsHeader* header)
{
    u32 size;
    u32 remainder;
    EdCreditsData* out;
    u32 cursor;
    u32 string;
    u32 index;
    const u8* blob;
    const u8* lengths;

    size = sizeof(EdCreditsData);
    size += header->lineCount * sizeof(u32);
    remainder = size & 3;
    if (remainder != 0) {
        size += 4 - remainder;
    }
    size += header->tableSize;
    remainder = size & 3;
    if (remainder != 0) {
        size += 4 - remainder;
    }
    size += header->textSize;
    cursor = (u32)RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    out = (EdCreditsData*)cursor;
    cursor += sizeof(EdCreditsData);
    out->lineOffsets = (u32*)cursor;
    cursor += header->lineCount * sizeof(u32);
    remainder = cursor & 3;
    if (remainder != 0) {
        cursor += 4 - remainder;
    }
    out->table = (void*)cursor;
    cursor += header->tableSize;
    remainder = cursor & 3;
    if (remainder != 0) {
        cursor += 4 - remainder;
    }
    out->text = (void*)cursor;
    out->lineCount = header->lineCount;
    out->flags = header->flags;
    blob = (const u8*)header; /* runtime-sized blobs: offsets from the credits header */
    memcpy(out->table, blob + header->tableOffset, header->tableSize);
    memcpy(out->text, blob + header->textOffset, header->textSize);
    lengths = blob + header->lengthsOffset;
    string = (u32)out->table;
    index = 0;
    while (index < header->lineCount) {
        out->lineOffsets[index] = string;
        string += *lengths;
        index += 1;
        lengths += 1;
    }
    return out;
}



// FUN_00279ac0
void edCreditsFreeData(void* data)
{
    RwFree(data);
}

// FUN_00279AF0
u32 brpParamGetEntry(const u32* work, u32 index)
{
    return *(const u32 *)(index * sizeof(u32) + work[2]);
}

// FUN_00279b10
u32 brpParamReadWord4(const u32* work)
{
    return work[4];
}

// FUN_00279b20
u32 brpParamReadWord1(const u32* work)
{
    return work[1];
}

// FUN_00279b30
void edSrInitScrollWork(EdScrollWork* work)
{
    s32 i;
    u32 dark;

    work->flags = 0;
    work->color.r = 0xff;
    work->color.g = 0xff;
    work->color.b = 0xff;
    work->color.a = 0xff;
    dark = datGetFlag(FLG_STAFF_ROLL_A);
    if (dark != 0) {
        kwlnSetClearColor(0xff, 0xff, 0xff, 0xff);
    } else {
        kwlnSetClearColor(0xf, 0x1f, 0x28, 0xff);
    }
    for (i = 0; i < 0x20; i++) {
        EdScrollRecord* record = &work->records[i];
        record->flags = 0;
    }
    gEdScrollWork = (u32*)work;
}

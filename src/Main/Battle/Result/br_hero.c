#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "Main/g_data.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "frFont.h"
#include "Main/Battle/Result/bp_ifont.h"
#include "Main/Battle/Result/br_hero.h"
#include "Main/Battle/Result/br_res.h"
#include "rw/rwcore.h"
#include "pcId.h"
#include "frFontIds.h"
#include "Main/Battle/Result/br_cardIds.h"




static BrHeroWork* sBrHero; // puGpffffb68c


extern void* brHeroGetPortraitFrame(u32 condition);


// FUN_002626e0
void brHeroInit(BrHeroWork* work)
{
    K_ASSERT(sBrHero == NULL, 0x59);
    work->flags = 0;
    sBrHero = work;
}

// FUN_00262730
void brHeroShutdown(void)
{
    K_ASSERT(sBrHero != NULL, 0x53);
    if (sBrHero->flags & BR_HERO_FLAG_ACTIVE) {
        brHeroRelease();
    }
    sBrHero = NULL;
}

/* measured: brHeroCreate nd 48 -> 0 with opt_dead_assignments off.
 * Every staged value is a live formatter input. The pragma preserves
 * the retail order: glyph base and array capacity, then the health load. */
#pragma push
#pragma opt_dead_assignments off
// FUN_00262790
void brHeroCreate(void)
{
    BrHeroWork* work;
    void* value;
    void* text0;
    void* text1;
    FrFontLineLayout* task;
    u8 color[4];
    float rect[4];
    float sourceRect[4];
    s32 i;
    void* valueLoop;
    void* tailValue;
    u32 status;
    u32 level;

    K_ASSERT(sBrHero != NULL, 0x53);
    work = sBrHero;
    text0 = brResGetPanelTexture(0);
    text1 = brResGetPanelTexture(1);
    level = datGetLevel(PC_HERO) & 0xff;
    datGetExp(PC_HERO);
    status = datGetBadStatusNoDown(PC_HERO);
    work->level = level;
    work->displayExpToNextLevel = datGetExpUntilNextLevel(PC_HERO);
    work->hp = datGetHp(PC_HERO) & 0xffff;
    work->sp = datGetSp(PC_HERO) & 0xffff;
    work->maxHp = datGetMaxHp(PC_HERO) & 0xffff;
    work->maxSp = datGetMaxSp(PC_HERO) & 0xffff;
    work->rank[0] = (s16)datGetAcademicLevel(datGetAcademicPoint(PC_HERO)) - 1;
    work->rank[1] = (s16)datGetCharmLevel(datGetCharmPoint(PC_HERO)) - 1;
    work->rank[2] = (s16)datGetCourageLevel(datGetCouragePoint(PC_HERO)) - 1;
    work->condition = datGetPhysicalCondition(PC_HERO) & 0xffff;
    K_ASSERT((s32)work->rank[0] >= 0, 0x89);
    K_ASSERT((s32)work->rank[1] >= 0, 0x8a);
    K_ASSERT((s32)work->rank[2] >= 0, 0x8b);
    work->flags &= ~2u;
    if (status & 0x80)
        work->flags |= BR_HERO_FLAG_POISONED;
    if ((s32)work->displayExpToNextLevel > 99999)
        work->displayExpToNextLevel = 99999;
    bpTexSetQuadFrame(work->socialIcons[0].vertices, bpTexGetFrame(text0, 0x16));
    bpTexSetQuadFrame(work->socialIcons[1].vertices, bpTexGetFrame(text0, 0x17));
    bpTexSetQuadFrame(work->socialIcons[2].vertices, bpTexGetFrame(text0, 0x18));
    bpTexSetQuadFrame(work->socialIcons[3].vertices, bpTexGetFrame(text0, 0x19));
    bpTexSetQuadFrame(work->socialIcons[4].vertices, bpTexGetFrame(text0, 0x1a));
    bpTexSetQuadFrame(work->socialIcons[5].vertices, bpTexGetFrame(text0, 0x1b));
    {
        s32 k;
        for (k = 0; k < 3; k++)
            bpTexSetQuadDepth(work->backdrop[k].vertices, 0);
        valueLoop = bpTexGetFrame(text0, 0x1c);
        for (k = 0; k < 3; k++)
            bpTexSetQuadFrame(work->rankBars[k].vertices, valueLoop);
        valueLoop = bpTexGetFrame(text0, 0x1d);
        for (k = 0; k < 3; k++)
            bpTexSetQuadFrame(work->rankProgress[k].vertices, valueLoop);
    }
    bpTexSetQuadFrame(work->rankBadges[0].vertices, bpTexGetFrame(text0, work->rank[0]));
    bpTexSetQuadFrame(work->rankBadges[1].vertices, bpTexGetFrame(text0, work->rank[1] + 7));
    bpTexSetQuadFrame(work->rankBadges[2].vertices, bpTexGetFrame(text0, work->rank[2] + 0xe));
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 1.0f;
    rect[3] = 1.0f;
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    for (i = 0; i < 2; i++)
    {
        bpTexSetQuadUvRect(work->scrollPanels[i].vertices, rect);
        bpTexSetQuadDepth(work->scrollPanels[i].vertices, 0);
        bpTexSetQuadColor(work->scrollPanels[i].vertices, color);
    }
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 1.0f;
    rect[3] = 1.0f;
    bpTexSetQuadUvRect(work->detailBackdrop.vertices, rect);
    bpTexSetQuadDepth(work->detailBackdrop.vertices, 0);
    bpTexSetQuadColor(work->detailBackdrop.vertices, color);

    bpTexSetQuadFrame(work->statistics.vertices, bpTexGetFrame(text1, 0));
    bpIFontSetNumber(&work->levelDigits[0].vertices, 2, work->level, 2);
    {
        BrHeroQuad* hpGlyphs = work->hpDigits;
        s32 hpCount = ARRAY_SIZE(work->hpDigits);
        bpIFontSetNumber(&hpGlyphs->vertices, hpCount, work->hp, 2);
    }
    {
        BrHeroQuad* maxHpGlyphs = work->maxHpDigits;
        s32 maxHpCount = ARRAY_SIZE(work->maxHpDigits);
        bpIFontSetNumber(&maxHpGlyphs->vertices, maxHpCount, work->maxHp, 2);
    }
    bpTexGetFrameUv(bpTexGetFrame(text1, 4), sourceRect);
    rect[0] = sourceRect[0];
    rect[1] = sourceRect[1];
    rect[2] = rect[0] + (float)(s32)work->hp * (sourceRect[2] - rect[0]) / (float)(s32)work->maxHp;
    rect[3] = sourceRect[3];
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadDepth(work->hpBar.vertices, 0);
    bpTexSetQuadUvCorners(work->hpBar.vertices, rect);
    bpTexSetQuadColor(work->hpBar.vertices, color);
    {
        BrHeroQuad* spGlyphs = work->spDigits;
        s32 spCount = ARRAY_SIZE(work->spDigits);
        bpIFontSetNumber(&spGlyphs->vertices, spCount, work->sp, 2);
    }
    {
        BrHeroQuad* maxSpGlyphs = work->maxSpDigits;
        s32 maxSpCount = ARRAY_SIZE(work->maxSpDigits);
        bpIFontSetNumber(&maxSpGlyphs->vertices, maxSpCount, work->maxSp, 2);
    }

    bpTexGetFrameUv(bpTexGetFrame(text1, 5), sourceRect);
    rect[0] = sourceRect[0];
    rect[1] = sourceRect[1];
    rect[2] = rect[0] + (float)(s32)work->sp * (sourceRect[2] - rect[0]) / (float)(s32)work->maxSp;
    rect[3] = sourceRect[3];
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadDepth(work->spBar.vertices, 0);
    bpTexSetQuadUvCorners(work->spBar.vertices, rect);
    bpTexSetQuadColor(work->spBar.vertices, color);

    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 1.0f;
    rect[3] = 1.0f;
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadUvRect(work->portraitBackdrop.vertices, rect);
    bpTexSetQuadDepth(work->portraitBackdrop.vertices, 0);
    bpTexSetQuadColor(work->portraitBackdrop.vertices, color);
    value = brHeroGetPortraitFrame(work->condition);
    bpTexSetQuadFrame(work->portrait.vertices, value);

    if (work->flags & BR_HERO_FLAG_POISONED)
    {
        for (i = 0; i < 6; i++)
        {
            switch (i)
            {
            case 0:
                value = bpTexGetFrame(text1, 6);
                break;
            case 1:
                value = bpTexGetFrame(text1, 7);
                break;
            case 2:
                value = bpTexGetFrame(text1, 8);
                break;
            case 3:
                value = bpTexGetFrame(text1, 10);
                break;
            case 4:
                value = bpTexGetFrame(text1, 9);
                break;
            case 5:
                value = bpTexGetFrame(text1, 9);
                break;
            }
            bpTexSetQuadFrame(work->statusIcons[i].vertices, value);
        }
    }
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    gFrFontWidthScale = 0x78;
    /* The character-name table stores encoded bytes. */
    task = frFontCreateTextList(datPersonaGetGivenName(PC_HERO), 1, 5, 0, 0);
    gFrFontWidthScale = 0;
    work->name = task;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    tailValue = bpTexGetFrame(text1, 0x11);
    bpTexSetQuadFrame(work->expLabel.vertices, tailValue);
    bpTexSetQuadFrameMode(work->expBar.vertices, tailValue, 1);
    bpTexSetQuadFrame(work->expIcon.vertices, bpTexGetFrame(text1, 0x22));
    bpIFontSetNumber(&work->expDigits[0].vertices, 5, work->displayExpToNextLevel, 2);

    work->scrollFrame = 0;
    work->flags |= BR_HERO_FLAG_ACTIVE;
}
#pragma pop

// FUN_002630e0
void brHeroRelease(void)
{
    BrHeroWork* work;

    K_ASSERT(sBrHero != NULL, 0x53);
    work = sBrHero;
    K_ASSERT(work->flags & 1, 0x19a);
    frFontListReleaseWhenFaded(work->name);
    work->flags &= ~(u32)BR_HERO_FLAG_ACTIVE;
}

/* Per-flip update of the hero panel.
 * per-flip scroll/fade of the hero panel and number layout (bpIFontLayoutNumberCentered/Right). */
// FUN_00263170
void brHeroUpdate(void)
{
    f32 scroll;
    const BpTexFrameData* frame;
    s32 width4;
    f32 nameX;
    u8 color[4];
    s32 width2;
    f32 offset;
    RwRaster* scrollRaster;
    BrHeroWork* work;
    BpTexGeometry rect;
    s32 i;
    void* statAtlas;
    void* commandAtlas;
    f32 nameY;

    K_ASSERT(sBrHero != NULL, 0x53);
    work = sBrHero;
    if ((~work->flags & 1) != 0) {
        return;
    }

    if (work->scrollFrame < 1050) {
        work->scrollFrame++;
    } else {
        work->scrollFrame = 0;
    }

    commandAtlas = brResGetPanelTexture(0);
    statAtlas = brResGetPanelTexture(1);

    frame = bpTexGetFrame(commandAtlas, 0x16);
    rect[0] = 21.0f;
    rect[1] = 49.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->socialIcons[0].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x17);
    rect[0] = 21.0f;
    rect[1] = 97.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->socialIcons[1].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x18);
    rect[0] = 21.0f;
    rect[1] = 147.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->socialIcons[2].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x19);
    rect[0] = 127.0f;
    rect[1] = 49.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->socialIcons[3].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x1a);
    rect[0] = 127.0f;
    rect[1] = 97.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->socialIcons[4].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x1b);
    rect[0] = 127.0f;
    rect[1] = 147.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->socialIcons[5].vertices, rect);

    frame = bpTexGetFrame(commandAtlas, 0x1c);
    rect[0] = 127.0f;
    rect[1] = 63.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankBars[0].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x1c);
    rect[0] = 127.0f;
    rect[1] = 111.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankBars[1].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x1c);
    rect[0] = 127.0f;
    rect[1] = 161.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankBars[2].vertices, rect);

    frame = bpTexGetFrame(commandAtlas, 0x1d);
    rect[0] = 127.0f + 20.0f * (f32)work->rank[0];
    rect[1] = 63.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankProgress[0].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x1d);
    rect[0] = 127.0f + 20.0f * (f32)work->rank[1];
    rect[1] = 111.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankProgress[1].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, 0x1d);
    rect[0] = 127.0f + 20.0f * (f32)work->rank[2];
    rect[1] = 161.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankProgress[2].vertices, rect);

    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 37.0f;
    bpTexSetQuadRect(work->backdrop[0].vertices, rect);
    color[0] = 0xfe;
    color[1] = 0xbd;
    color[2] = 0x5e;
    color[3] = 0xff;
    bpTexSetQuadColor(work->backdrop[0].vertices, color);
    rect[0] = 0.0f;
    rect[1] = 37.0f;
    rect[2] = 640.0f;
    rect[3] = 161.0f;
    bpTexSetQuadRect(work->backdrop[1].vertices, rect);
    color[0] = 0;
    color[1] = 0x28;
    color[2] = 0x3f;
    color[3] = 0xff;
    bpTexSetQuadColor(work->backdrop[1].vertices, color);
    rect[0] = 0.0f;
    rect[1] = 198.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    bpTexSetQuadRect(work->backdrop[2].vertices, rect);
    color[0] = 0x0d;
    color[1] = 0x8a;
    color[2] = 0xeb;
    color[3] = 0xff;
    bpTexSetQuadColor(work->backdrop[2].vertices, color);

    frame = bpTexGetFrame(commandAtlas, work->rank[0]);
    rect[0] = 129.0f;
    rect[1] = 72.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankBadges[0].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, work->rank[1] + 7);
    rect[0] = 129.0f;
    rect[1] = 120.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankBadges[1].vertices, rect);
    frame = bpTexGetFrame(commandAtlas, work->rank[2] + 0xe);
    rect[0] = 129.0f;
    rect[1] = 170.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->rankBadges[2].vertices, rect);

    scrollRaster = brResGetPanelRaster(1);
    width4 = scrollRaster->width * 4;
    offset = (f32)width4 + 30.0f;
    scroll = ((f32)work->scrollFrame / 1050.0f) * -offset;
    rect[0] = 190.0f;
    rect[1] = scroll;
    width2 = scrollRaster->width * 2;
    rect[2] = (f32)width2;
    rect[3] = (f32)width4;
    bpTexSetQuadRect(work->scrollPanels[0].vertices, rect);
    rect[0] = 190.0f;
    rect[1] = scroll + offset;
    rect[2] = (f32)width2;
    rect[3] = (f32)width4;
    bpTexSetQuadRect(work->scrollPanels[1].vertices, rect);

    rect[0] = 449.0f;
    rect[1] = 29.0f;
    rect[2] = 241.82f;
    rect[3] = 483.64f;
    bpTexSetQuadRect(work->detailBackdrop.vertices, rect);

    frame = bpTexGetFrame(statAtlas, 0);
    rect[0] = 52.0f;
    rect[1] = 206.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->statistics.vertices, rect);
    rect[0] = 118.0f;
    rect[1] = 218.0f;
    bpIFontLayoutNumberCentered(&work->levelDigits[0].vertices, 2, work->level, 2, rect);
    rect[0] = 109.0f;
    rect[1] = 236.0f;
    bpIFontLayoutNumberRight(&work->hpDigits[0].vertices, 3, work->hp, 2, rect);
    rect[0] = 168.0f;
    rect[1] = 236.0f;
    bpIFontLayoutNumberRight(&work->maxHpDigits[0].vertices, 3, work->maxHp, 2, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0x99;
    for (i = 0; i < 3; i++) {
        bpTexSetQuadColor(work->maxHpDigits[i].vertices, color);
    }

    frame = bpTexGetFrame(statAtlas, 4);
    rect[0] = 224.0f;
    rect[1] = 238.0f;
    rect[2] = (1.0f + (f32)frame->width) * (f32)work->hp / (f32)work->maxHp;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->hpBar.vertices, rect);
    rect[0] = 109.0f;
    rect[1] = 252.0f;
    bpIFontLayoutNumberRight(&work->spDigits[0].vertices, 3, work->sp, 2, rect);
    rect[0] = 168.0f;
    rect[1] = 252.0f;
    bpIFontLayoutNumberRight(&work->maxSpDigits[0].vertices, 3, work->maxSp, 2, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0x99;
    for (i = 0; i < 3; i++) {
        bpTexSetQuadColor(work->maxSpDigits[i].vertices, color);
    }

    frame = bpTexGetFrame(statAtlas, 5);
    rect[0] = 224.0f;
    rect[1] = 254.0f;
    rect[2] = (1.0f + (f32)frame->width) * (f32)work->sp / (f32)work->maxSp;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->spBar.vertices, rect);

    brResGetPanelRaster(0);
    rect[0] = 50.0f;
    rect[1] = 0.0f;
    rect[2] = 353.0f;
    rect[3] = 42.0f;
    bpTexSetQuadRect(work->portraitBackdrop.vertices, rect);
    frame = brHeroGetPortraitFrame(work->condition);
    rect[0] = 216.0f;
    rect[1] = 255.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->portrait.vertices, rect);
    nameX = 155.0f;
    nameY = 206.0f;
    frFontSetLinePosition(work->name, (s32)nameX * 0x10,
                 (s32)nameY * 8);
    frFontSetListColor(work->name, -0x33);

    frame = bpTexGetFrame(statAtlas, 0x11);
    rect[0] = 51.0f;
    rect[1] = 299.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->expLabel.vertices, rect);
    rect[0] = 51.0f + (f32)frame->width;
    rect[1] = 299.0f;
    rect[2] = 106.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->expBar.vertices, rect);
    frame = bpTexGetFrame(statAtlas, 0x22);
    rect[0] = 305.0f;
    rect[1] = 299.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->expIcon.vertices, rect);
    rect[0] = 217.0f;
    rect[1] = 301.0f;
    bpIFontLayoutNumberCentered(&work->expDigits[0].vertices, 5, work->displayExpToNextLevel, 2, rect);
}

/* measured: brHeroDraw opt_lifetimes on, nd 36 -> 0.
 * Keep each pass's quad address and state-dispatch slot in their retail lifetimes. */
#pragma push
#pragma opt_lifetimes on
/* Draw the hero panel.
 * Draws the hero panel quads (command/stat/backdrop atlases) and text. */
// FUN_00263DB0
void brHeroDraw(void)
{
    BrHeroWork* work;
    void* commandAtlas;
    void* statAtlas;
    void* backdropAtlas;
    s32 i;
    RwRenderStateSetFunc* setAtlasState;
    RwRaster* raster;
    void* frame;
    K_ASSERT(sBrHero != NULL, 0x53);
    work = sBrHero;
    if ((~work->flags & 1) != 0)
        return;
    commandAtlas = brResGetPanelTexture(0);
    statAtlas = brResGetPanelTexture(1);
    backdropAtlas = brResGetPanelTexture(3);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->backdrop[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = bpTexGetFrame(commandAtlas, 0x16);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[0].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x17));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[1].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x18));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[2].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x19));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[3].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x1a));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[4].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[4].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x1b));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[5].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[5].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x1c));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->rankBars[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, 0x1d));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->rankProgress[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = bpTexGetFrame(commandAtlas, work->rank[0]);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->rankBadges[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->rankBadges[0].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, work->rank[1] + 7));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->rankBadges[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->rankBadges[1].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(commandAtlas, work->rank[2] + 0xe));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->rankBadges[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->rankBadges[2].vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, brResGetPanelRaster(0));
    RwIm2DRenderTriangle(work->portraitBackdrop.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->portraitBackdrop.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, brResGetPanelRaster(1));
    for (i = 0; i < 2; i++)
    {
        RwIm2DVertex* vertices = work->scrollPanels[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = bpTexGetFrame(backdropAtlas, 0);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->detailBackdrop.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->detailBackdrop.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statAtlas, 0)));
    RwIm2DRenderTriangle(work->statistics.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->statistics.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpIFontGetAtlasRaster(2));
    for (i = 0; i < 2; i++)
    {
        RwIm2DVertex* vertices = work->levelDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetAtlasRaster(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->hpDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetAtlasRaster(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->maxHpDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = bpTexGetFrame(statAtlas, 4);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->hpBar.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->hpBar.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpIFontGetAtlasRaster(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->spDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetAtlasRaster(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->maxSpDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = bpTexGetFrame(statAtlas, 5);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->spBar.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->spBar.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(brHeroGetPortraitFrame(work->condition)));
    RwIm2DRenderTriangle(work->portrait.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->portrait.vertices, 4, 0, 2, 3);
    frFontDrawListEx(work->name, 1, 0);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statAtlas, 0x11)));
    RwIm2DRenderTriangle(work->expLabel.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->expLabel.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->expBar.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->expBar.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statAtlas, 0x22)));
    RwIm2DRenderTriangle(work->expIcon.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->expIcon.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, bpIFontGetAtlasRaster(2));
    for (i = 0; i < 5; i++)
    {
        RwIm2DVertex* vertices = work->expDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
}
#pragma pop











// FUN_00264ca0
void* brHeroGetPortraitFrame(u32 condition)
{
    void* texture;
    s32 resource;

    texture = brResGetPanelTexture(1);
    switch (condition)
    {
        case PHYSICAL_CONDITION_NORMAL: resource = 0x0b; break;
        case PHYSICAL_CONDITION_GOOD: resource = 0x0d; break;
        case PHYSICAL_CONDITION_GREAT: resource = 0x0c; break;
        case PHYSICAL_CONDITION_TIRED: resource = 0x10; break;
        case PHYSICAL_CONDITION_SLIGHTLY_SICK: resource = 0x0e; break;
        case PHYSICAL_CONDITION_SICK: resource = 0x0f; break;
        default:
            K_ASSERT(false, 0x4a4);
    }
    return bpTexGetFrame(texture, resource);
}

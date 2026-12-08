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




static BrHeroWork* sBrHero; // puGpffffb68c


extern void* brPersonaGetPortraitFrame(u32 personaId);


// FUN_002626e0
void brHero002626e0(BrHeroWork* work)
{
    K_ASSERT(sBrHero == NULL, 0x59);
    work->flags = 0;
    sBrHero = work;
}

// FUN_00262730
void brHero00262730(void)
{
    K_ASSERT(sBrHero != NULL, 0x53);
    if (sBrHero->flags & 1) {
        brHero002630e0();
    }
    sBrHero = NULL;
}

/* measured: brHero00262790 nd 48 -> 0 with opt_dead_assignments off.
 * Every staged value is a live formatter input. The pragma preserves
 * the retail order: glyph base and array capacity, then the health load. */
#pragma push
#pragma opt_dead_assignments off
// FUN_00262790
void brHero00262790(void)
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
    text0 = brRes00233d70(0);
    text1 = brRes00233d70(1);
    level = datGetLevel(PC_HERO) & 0xff;
    datGetNextExp(PC_HERO);
    status = datGetBadStatusNoDown(PC_HERO);
    work->level = level;
    work->experience = datGetExpUntilNextLevel(PC_HERO);
    work->hp = datGetHp(PC_HERO) & 0xffff;
    work->sp = datGetSp(PC_HERO) & 0xffff;
    work->maxHp = datGetMaxHp(PC_HERO) & 0xffff;
    work->maxSp = func_0016c670(PC_HERO) & 0xffff;
    work->rank[0] = (s16)datGetAcademicLevel(datGetAcademicPoint(PC_HERO)) - 1;
    work->rank[1] = (s16)datGetCharmLevel(datGetCharmPoint(PC_HERO)) - 1;
    work->rank[2] = (s16)datGetCourageLevel(datGetCouragePoint(PC_HERO)) - 1;
    work->condition = datGetPhysicalCondition(PC_HERO) & 0xffff;
    K_ASSERT((s32)work->rank[0] >= 0, 0x89);
    K_ASSERT((s32)work->rank[1] >= 0, 0x8a);
    K_ASSERT((s32)work->rank[2] >= 0, 0x8b);
    work->flags &= ~2u;
    if (status & 0x80)
        work->flags |= 2;
    if ((s32)work->experience > 99999)
        work->experience = 99999;
    func_0021d3b0(&work->socialIcons[0], func_0021cca0(text0, 0x16));
    func_0021d3b0(&work->socialIcons[1], func_0021cca0(text0, 0x17));
    func_0021d3b0(&work->socialIcons[2], func_0021cca0(text0, 0x18));
    func_0021d3b0(&work->socialIcons[3], func_0021cca0(text0, 0x19));
    func_0021d3b0(&work->socialIcons[4], func_0021cca0(text0, 0x1a));
    func_0021d3b0(&work->socialIcons[5], func_0021cca0(text0, 0x1b));
    {
        s32 k;
        for (k = 0; k < 3; k++)
            func_0021eac0(&work->backdrop[k], 0);
        valueLoop = func_0021cca0(text0, 0x1c);
        for (k = 0; k < 3; k++)
            func_0021d3b0(&work->rankBars[k], valueLoop);
        valueLoop = func_0021cca0(text0, 0x1d);
        for (k = 0; k < 3; k++)
            func_0021d3b0(&work->rankProgress[k], valueLoop);
    }
    func_0021d3b0(&work->rankBadges[0], func_0021cca0(text0, work->rank[0]));
    func_0021d3b0(&work->rankBadges[1], func_0021cca0(text0, work->rank[1] + 7));
    func_0021d3b0(&work->rankBadges[2], func_0021cca0(text0, work->rank[2] + 0xe));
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
        func_0021eb80(&work->scrollPanels[i], rect);
        func_0021eac0(&work->scrollPanels[i], 0);
        func_0021d950(&work->scrollPanels[i], color);
    }
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 1.0f;
    rect[3] = 1.0f;
    func_0021eb80(&work->detailBackdrop, rect);
    func_0021eac0(&work->detailBackdrop, 0);
    func_0021d950(&work->detailBackdrop, color);

    func_0021d3b0(&work->statistics, func_0021cca0(text1, 0));
    bpIFont00238980(&work->levelDigits[0], 2, work->level, 2);
    {
        BrHeroQuad* hpGlyphs = work->hpDigits;
        s32 hpCount = ARRAY_SIZE(work->hpDigits);
        bpIFont00238980(hpGlyphs, hpCount, work->hp, 2);
    }
    {
        BrHeroQuad* maxHpGlyphs = work->maxHpDigits;
        s32 maxHpCount = ARRAY_SIZE(work->maxHpDigits);
        bpIFont00238980(maxHpGlyphs, maxHpCount, work->maxHp, 2);
    }
    func_0021cd00(func_0021cca0(text1, 4), sourceRect);
    rect[0] = sourceRect[0];
    rect[1] = sourceRect[1];
    rect[2] = rect[0] + (float)(s32)work->hp * (sourceRect[2] - rect[0]) / (float)(s32)work->maxHp;
    rect[3] = sourceRect[3];
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    func_0021eac0(&work->hpBar, 0);
    func_0021eae0(&work->hpBar, rect);
    func_0021d950(&work->hpBar, color);
    {
        BrHeroQuad* spGlyphs = work->spDigits;
        s32 spCount = ARRAY_SIZE(work->spDigits);
        bpIFont00238980(spGlyphs, spCount, work->sp, 2);
    }
    {
        BrHeroQuad* maxSpGlyphs = work->maxSpDigits;
        s32 maxSpCount = ARRAY_SIZE(work->maxSpDigits);
        bpIFont00238980(maxSpGlyphs, maxSpCount, work->maxSp, 2);
    }

    func_0021cd00(func_0021cca0(text1, 5), sourceRect);
    rect[0] = sourceRect[0];
    rect[1] = sourceRect[1];
    rect[2] = rect[0] + (float)(s32)work->sp * (sourceRect[2] - rect[0]) / (float)(s32)work->maxSp;
    rect[3] = sourceRect[3];
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    func_0021eac0(&work->spBar, 0);
    func_0021eae0(&work->spBar, rect);
    func_0021d950(&work->spBar, color);

    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 1.0f;
    rect[3] = 1.0f;
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0xff;
    func_0021eb80(&work->portraitBackdrop, rect);
    func_0021eac0(&work->portraitBackdrop, 0);
    func_0021d950(&work->portraitBackdrop, color);
    value = brPersonaGetPortraitFrame(work->condition);
    func_0021d3b0(&work->portrait, value);

    if (work->flags & 2)
    {
        for (i = 0; i < 6; i++)
        {
            switch (i)
            {
            case 0:
                value = func_0021cca0(text1, 6);
                break;
            case 1:
                value = func_0021cca0(text1, 7);
                break;
            case 2:
                value = func_0021cca0(text1, 8);
                break;
            case 3:
                value = func_0021cca0(text1, 10);
                break;
            case 4:
                value = func_0021cca0(text1, 9);
                break;
            case 5:
                value = func_0021cca0(text1, 9);
                break;
            }
            func_0021d3b0(&work->statusIcons[i], value);
        }
    }
    frFontSetFlagBits(1);
    frFontClearFlagBits(2);
    gFrFontWidthScale = 0x78;
    /* The character-name table stores encoded bytes. */
    task = FUN_003b0970(func_00177790(PC_HERO), 1, 5, 0, 0);
    gFrFontWidthScale = 0;
    work->name = task;
    frFontClearFlagBits(1);
    frFontSetFlagBits(2);
    tailValue = func_0021cca0(text1, 0x11);
    func_0021d3b0(&work->expLabel, tailValue);
    func_0021e380(&work->expBar, tailValue, 1);
    func_0021d3b0(&work->expIcon, func_0021cca0(text1, 0x22));
    bpIFont00238980(&work->expDigits[0], 5, work->experience, 2);

    work->scrollFrame = 0;
    work->flags |= 1;
}
#pragma pop

// FUN_002630e0
void brHero002630e0(void)
{
    BrHeroWork* work;

    K_ASSERT(sBrHero != NULL, 0x53);
    work = sBrHero;
    K_ASSERT(work->flags & 1, 0x19a);
    frFontListReleaseWhenFaded(work->name);
    work->flags &= 0xfffffffe;
}

// FUN_00263170
void brHero00263170(void)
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

    commandAtlas = brRes00233d70(0);
    statAtlas = brRes00233d70(1);

    frame = func_0021cca0(commandAtlas, 0x16);
    rect[0] = 21.0f;
    rect[1] = 49.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->socialIcons[0], rect);
    frame = func_0021cca0(commandAtlas, 0x17);
    rect[0] = 21.0f;
    rect[1] = 97.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->socialIcons[1], rect);
    frame = func_0021cca0(commandAtlas, 0x18);
    rect[0] = 21.0f;
    rect[1] = 147.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->socialIcons[2], rect);
    frame = func_0021cca0(commandAtlas, 0x19);
    rect[0] = 127.0f;
    rect[1] = 49.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->socialIcons[3], rect);
    frame = func_0021cca0(commandAtlas, 0x1a);
    rect[0] = 127.0f;
    rect[1] = 97.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->socialIcons[4], rect);
    frame = func_0021cca0(commandAtlas, 0x1b);
    rect[0] = 127.0f;
    rect[1] = 147.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->socialIcons[5], rect);

    frame = func_0021cca0(commandAtlas, 0x1c);
    rect[0] = 127.0f;
    rect[1] = 63.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankBars[0], rect);
    frame = func_0021cca0(commandAtlas, 0x1c);
    rect[0] = 127.0f;
    rect[1] = 111.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankBars[1], rect);
    frame = func_0021cca0(commandAtlas, 0x1c);
    rect[0] = 127.0f;
    rect[1] = 161.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankBars[2], rect);

    frame = func_0021cca0(commandAtlas, 0x1d);
    rect[0] = 127.0f + 20.0f * (f32)work->rank[0];
    rect[1] = 63.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankProgress[0], rect);
    frame = func_0021cca0(commandAtlas, 0x1d);
    rect[0] = 127.0f + 20.0f * (f32)work->rank[1];
    rect[1] = 111.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankProgress[1], rect);
    frame = func_0021cca0(commandAtlas, 0x1d);
    rect[0] = 127.0f + 20.0f * (f32)work->rank[2];
    rect[1] = 161.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankProgress[2], rect);

    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 37.0f;
    func_0021d8e0(&work->backdrop[0], rect);
    color[0] = 0xfe;
    color[1] = 0xbd;
    color[2] = 0x5e;
    color[3] = 0xff;
    func_0021d950(&work->backdrop[0], color);
    rect[0] = 0.0f;
    rect[1] = 37.0f;
    rect[2] = 640.0f;
    rect[3] = 161.0f;
    func_0021d8e0(&work->backdrop[1], rect);
    color[0] = 0;
    color[1] = 0x28;
    color[2] = 0x3f;
    color[3] = 0xff;
    func_0021d950(&work->backdrop[1], color);
    rect[0] = 0.0f;
    rect[1] = 198.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    func_0021d8e0(&work->backdrop[2], rect);
    color[0] = 0x0d;
    color[1] = 0x8a;
    color[2] = 0xeb;
    color[3] = 0xff;
    func_0021d950(&work->backdrop[2], color);

    frame = func_0021cca0(commandAtlas, work->rank[0]);
    rect[0] = 129.0f;
    rect[1] = 72.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankBadges[0], rect);
    frame = func_0021cca0(commandAtlas, work->rank[1] + 7);
    rect[0] = 129.0f;
    rect[1] = 120.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankBadges[1], rect);
    frame = func_0021cca0(commandAtlas, work->rank[2] + 0xe);
    rect[0] = 129.0f;
    rect[1] = 170.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->rankBadges[2], rect);

    scrollRaster = brRes00233df0(1);
    width4 = scrollRaster->width * 4;
    offset = (f32)width4 + 30.0f;
    scroll = ((f32)work->scrollFrame / 1050.0f) * -offset;
    rect[0] = 190.0f;
    rect[1] = scroll;
    width2 = scrollRaster->width * 2;
    rect[2] = (f32)width2;
    rect[3] = (f32)width4;
    func_0021d8e0(&work->scrollPanels[0], rect);
    rect[0] = 190.0f;
    rect[1] = scroll + offset;
    rect[2] = (f32)width2;
    rect[3] = (f32)width4;
    func_0021d8e0(&work->scrollPanels[1], rect);

    rect[0] = 449.0f;
    rect[1] = 29.0f;
    rect[2] = 241.82f;
    rect[3] = 483.64f;
    func_0021d8e0(&work->detailBackdrop, rect);

    frame = func_0021cca0(statAtlas, 0);
    rect[0] = 52.0f;
    rect[1] = 206.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->statistics, rect);
    rect[0] = 118.0f;
    rect[1] = 218.0f;
    bpIFont00238dc0(&work->levelDigits[0], 2, work->level, 2, rect);
    rect[0] = 109.0f;
    rect[1] = 236.0f;
    bpIFont00238bf0(&work->hpDigits[0], 3, work->hp, 2, rect);
    rect[0] = 168.0f;
    rect[1] = 236.0f;
    bpIFont00238bf0(&work->maxHpDigits[0], 3, work->maxHp, 2, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0x99;
    for (i = 0; i < 3; i++) {
        func_0021d950(&work->maxHpDigits[i], color);
    }

    frame = func_0021cca0(statAtlas, 4);
    rect[0] = 224.0f;
    rect[1] = 238.0f;
    rect[2] = (1.0f + (f32)frame->width) * (f32)work->hp / (f32)work->maxHp;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->hpBar, rect);
    rect[0] = 109.0f;
    rect[1] = 252.0f;
    bpIFont00238bf0(&work->spDigits[0], 3, work->sp, 2, rect);
    rect[0] = 168.0f;
    rect[1] = 252.0f;
    bpIFont00238bf0(&work->maxSpDigits[0], 3, work->maxSp, 2, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0x99;
    for (i = 0; i < 3; i++) {
        func_0021d950(&work->maxSpDigits[i], color);
    }

    frame = func_0021cca0(statAtlas, 5);
    rect[0] = 224.0f;
    rect[1] = 254.0f;
    rect[2] = (1.0f + (f32)frame->width) * (f32)work->sp / (f32)work->maxSp;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->spBar, rect);

    brRes00233df0(0);
    rect[0] = 50.0f;
    rect[1] = 0.0f;
    rect[2] = 353.0f;
    rect[3] = 42.0f;
    func_0021d8e0(&work->portraitBackdrop, rect);
    frame = brPersonaGetPortraitFrame(work->condition);
    rect[0] = 216.0f;
    rect[1] = 255.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->portrait, rect);
    nameX = 155.0f;
    nameY = 206.0f;
    frFontSetLinePosition(work->name, (s32)nameX * 0x10,
                 (s32)nameY * 8);
    thunk_FUN_003b0e54(work->name, -0x33);

    frame = func_0021cca0(statAtlas, 0x11);
    rect[0] = 51.0f;
    rect[1] = 299.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->expLabel, rect);
    rect[0] = 51.0f + (f32)frame->width;
    rect[1] = 299.0f;
    rect[2] = 106.0f;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->expBar, rect);
    frame = func_0021cca0(statAtlas, 0x22);
    rect[0] = 305.0f;
    rect[1] = 299.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    func_0021d8e0(&work->expIcon, rect);
    rect[0] = 217.0f;
    rect[1] = 301.0f;
    bpIFont00238dc0(&work->expDigits[0], 5, work->experience, 2, rect);
}

/* measured: brHero00263db0 opt_lifetimes on, nd 36 -> 0.
 * Keep each pass's quad address and state-dispatch slot in their retail lifetimes. */
#pragma push
#pragma opt_lifetimes on
// FUN_00263DB0
void brHero00263db0(void)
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
    commandAtlas = brRes00233d70(0);
    statAtlas = brRes00233d70(1);
    backdropAtlas = brRes00233d70(3);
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
    frame = func_0021cca0(commandAtlas, 0x16);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = func_0021cce0(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[0].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x17));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[1].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x18));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[2].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x19));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[3].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x1a));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[4].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[4].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x1b));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->socialIcons[5].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->socialIcons[5].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x1c));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->rankBars[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    raster = func_0021cce0(func_0021cca0(commandAtlas, 0x1d));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->rankProgress[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = func_0021cca0(commandAtlas, work->rank[0]);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = func_0021cce0(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->rankBadges[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->rankBadges[0].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, work->rank[1] + 7));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->rankBadges[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->rankBadges[1].vertices, 4, 0, 2, 3);
    raster = func_0021cce0(func_0021cca0(commandAtlas, work->rank[2] + 0xe));
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->rankBadges[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->rankBadges[2].vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, brRes00233df0(0));
    RwIm2DRenderTriangle(work->portraitBackdrop.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->portraitBackdrop.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, brRes00233df0(1));
    for (i = 0; i < 2; i++)
    {
        RwIm2DVertex* vertices = work->scrollPanels[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = func_0021cca0(backdropAtlas, 0);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = func_0021cce0(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->detailBackdrop.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->detailBackdrop.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_0021cce0(func_0021cca0(statAtlas, 0)));
    RwIm2DRenderTriangle(work->statistics.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->statistics.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_00239140(2));
    for (i = 0; i < 2; i++)
    {
        RwIm2DVertex* vertices = work->levelDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_00239140(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->hpDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_00239140(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->maxHpDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = func_0021cca0(statAtlas, 4);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = func_0021cce0(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->hpBar.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->hpBar.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_00239140(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->spDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_00239140(2));
    for (i = 0; i < 3; i++)
    {
        RwIm2DVertex* vertices = work->maxSpDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
    frame = func_0021cca0(statAtlas, 5);
    setAtlasState = &rwGlobals.device.setRenderState;
    raster = func_0021cce0(frame);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->spBar.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->spBar.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_0021cce0(brPersonaGetPortraitFrame(work->condition)));
    RwIm2DRenderTriangle(work->portrait.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->portrait.vertices, 4, 0, 2, 3);
    FUN_003b1360(work->name, 1, 0);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_0021cce0(func_0021cca0(statAtlas, 0x11)));
    RwIm2DRenderTriangle(work->expLabel.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->expLabel.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->expBar.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->expBar.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_0021cce0(func_0021cca0(statAtlas, 0x22)));
    RwIm2DRenderTriangle(work->expIcon.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->expIcon.vertices, 4, 0, 2, 3);
    (*setAtlasState)(rwRENDERSTATETEXTURERASTER, func_00239140(2));
    for (i = 0; i < 5; i++)
    {
        RwIm2DVertex* vertices = work->expDigits[i].vertices;

        RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
    }
}
#pragma pop











// FUN_00264ca0
void* brPersonaGetPortraitFrame(u32 personaId)
{
    void* texture;
    s32 resource;

    texture = brRes00233d70(1);
    switch (personaId)
    {
        case 0: resource = 0x0b; break;
        case 1: resource = 0x0d; break;
        case 2: resource = 0x0c; break;
        case 3: resource = 0x10; break;
        case 4: resource = 0x0e; break;
        case 5: resource = 0x0f; break;
        default:
            K_ASSERT(false, 0x4a4);
    }
    return func_0021cca0(texture, resource);
}

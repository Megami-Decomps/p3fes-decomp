#include "rw/rwplcore.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "rw/rwcore.h"
#include "Utils.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/bp_ifont.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/g_data.h"
#include "Main/Battle/Cmd/bsa_main.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "frFont.h"
#include "Battle/btlUnit.h"
#include "Main/Battle/Panel/bp_misc.h"
#include "Main/Battle/Data/datCalcAffinity.h"
#include "h_snd.h"
#include "GameIds/elementIds.h"
#include "frFontIds.h"
#include "hsndIds.h"
#include "GameIds/arcanaIds.h"


void datSetCharIdBit(u32 id);

BpTexFrameData* bsaMainGetArcanaIconFrame(u32 arcana);

/* Panel flags (local). The HIDE_* bits are translated from the enemy table's hide bits 0x40/8/0x10/0x20/2 (retail 0x210004-0x2100e8) to panel bits 2/4/8/0x10/0x20; a set bit builds a locked label and a clear bit draws the section (bpc_main gates the affinities independently on its own table bit 0x20). */
#define BSA_FLAG_ACTIVE         0x00000001u
#define BSA_FLAG_HIDE_SKILLS    0x00000002u
#define BSA_FLAG_HIDE_HP        0x00000004u
#define BSA_FLAG_HIDE_SP        0x00000008u
#define BSA_FLAG_HIDE_AFFINITIES 0x00000010u
#define BSA_FLAG_HIDE_LEVEL     0x00000020u
#define BSA_FLAG_TRANSITION     0x00000040u
#define BSA_FLAG_ELIZABETH      0x00000080u /* enemy id 0x126: icon override only (not a boss test); the Almighty element is an independent alternative */





// FUN_0020FE20
void bsaMainInit(BsaWork* work)
{
    work->analyze.flags = 0;
}

#pragma optimization_level 2
#pragma push
/* measured: without lifetimes, nd 328; without dead-assignment optimization off, nd 33;
 * without dead-code optimization off, nd 8 (the first name-colour argument pair is swapped).
 * The digit addresses and capacities feed each formatter; the texture frames and output slot
 * pointers feed their draw and font setup. The flags, skill frames, and layout outputs all
 * belong to the live panel. The zeroed flags are the input to the following flag update;
 * the affinity range assertion is retail's own default case. */
#pragma opt_lifetimes on
#pragma opt_dead_assignments off
#pragma opt_dead_code off
// FUN_0020FE30
void bsaMainBeginAnalyze(BsaWork* work, s32 mode, u32 unitId)
{
    s32 shadeIndex;
    BtlUnit* unit;
    void* image;
    u16* skills;
    u16 skillId;
    void* skillAtlas;
    void* labelAtlas;
    void* analyzeAtlas;
    FrFontLineLayout* skillName;
    FrFontLineLayout** nameEntry;
    s16* skillFrame;
    s32 affinityIndex;
    s32* affinityEntry;
    s32 skillIndex;
    s32 count;

    s32 skillTextIndex;
    s32 lockedIndex;
    u32 flags;
    s32 slotId;

    skillAtlas = bpResGetTexture(6);
    labelAtlas = bpResGetTexture(1);
    analyzeAtlas = bpResGetTexture(2);
    if ((~work->analyze.flags & BSA_FLAG_ACTIVE) == 0)
        K_ASSERT(0, 0x91);
    work->analyze.flags = 0;
    work->analyze.flags |= BSA_FLAG_ACTIVE;
    work->analyze.state = mode;
    work->transitionFrame = 0;
    work->transitionMode = 0;
    work->analyze.flags |= BSA_FLAG_TRANSITION;
    work->analyze.unitId = unitId;

    unit = bpMiscFindUnitById(unitId);
    work->analyze.enemyId = unit->datUnit->id;
    work->analyze.flags &= ~BSA_FLAG_ELIZABETH;
    if (work->analyze.enemyId == 0x126)
        work->analyze.flags |= BSA_FLAG_ELIZABETH;

    /* Refresh the selected enemy ID for the analyze tracker. */
    datSetCharIdBit(unit->datUnit->id);
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    {
        FrFontLineLayout* resource;

        resource = frFontCreateTextList(
            gDatCharNames[work->analyze.enemyId].text,
            2, 6, 0, NULL);
        frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
        frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
        frFontSetListColor(resource, 0xffffffffu);
        frFontSetLinePosition(resource, 0xa10, 0x268);
        frFontSetListDepth(resource, 0.0f);
        work->analyze.resource = resource;
    }

    if (gBtlEnemyDataTable[work->analyze.enemyId].analyzeFlags & 2)
        work->analyze.flags |= BSA_FLAG_HIDE_LEVEL;
    if (gBtlEnemyDataTable[work->analyze.enemyId].analyzeFlags & 0x40)
        work->analyze.flags |= BSA_FLAG_HIDE_SKILLS;
    if (gBtlEnemyDataTable[work->analyze.enemyId].analyzeFlags & 8)
        work->analyze.flags |= BSA_FLAG_HIDE_HP;
    if (gBtlEnemyDataTable[work->analyze.enemyId].analyzeFlags & 0x10)
        work->analyze.flags |= BSA_FLAG_HIDE_SP;
    if (gBtlEnemyDataTable[work->analyze.enemyId].analyzeFlags & 0x20)
        work->analyze.flags |= BSA_FLAG_HIDE_AFFINITIES;
    work->level.value = gBtlEnemyDataTable[work->analyze.enemyId].level;
    work->hp.value = gBtlEnemyDataTable[work->analyze.enemyId].hp;
    work->sp.value = gBtlEnemyDataTable[work->analyze.enemyId].sp;
    for (affinityIndex = 0; affinityIndex < 9; affinityIndex++) {
        switch (affinityIndex) {
        case 0: slotId = 0; break;
        case 1: slotId = 1; break;
        case 2: slotId = 2; break;
        case 3: slotId = 3; break;
        case 4: slotId = 4; break;
        case 5: slotId = 5; break;
        case 6: slotId = 6; break;
        case 7: slotId = 8; break;
        case 8: slotId = 9; break;
        default: K_ASSERT(0, 0xd9); break;
        }
        /* Retail 0x03dc-0x0478: reload calc flags and classify high-bit masks. */
        flags = datCalcGetUnitAffinity(unit->datUnit, (s16)slotId);
        if ((flags & AFFINITY_NULL) != 0)
            slotId = 1;
        else if ((flags & AFFINITY_REPEL) != 0)
            slotId = 4;
        else if ((flags & AFFINITY_ABSORB) != 0)
            slotId = 3;
        else if ((flags & AFFINITY_WEAK) != 0)
            slotId = 0;
        else if ((flags & AFFINITY_RESIST) != 0)
            slotId = 2;
        else
            slotId = 5;
        affinityEntry = &work->affinities[affinityIndex];
        *affinityEntry = slotId;
    }
    /* Retail 0x0498-0x04b8: reload calc for the result and slot list. */
    work->attackElement = datCalcGetSkillAttribute(
        unit->datUnit, 0);
    skills = datCalcGetUnitSkills(unit->datUnit);
    /* Retail 0x04c0-0x04f4: keep an index separate from the nonzero count. */
    count = 0;
    skillIndex = 0;
    while (skillIndex < 8) {
        if (skills[skillIndex] == 0) break;
        skillIndex++;
        count++;
    }
    work->analyze.count = count;

    /* Retail 0x0504-0x0918: pass each image directly to its draw setup. */
    bpTexSetQuadFrame(work->pane[0].vertices, bpTexGetFrame(analyzeAtlas, 0x1f));
    bpTexSetQuadFrame(work->header[0].vertices, bpTexGetFrame(analyzeAtlas, 0x28));
    bpTexSetQuadFrame(work->header[1].vertices, bpTexGetFrame(analyzeAtlas, 0x27));
    bpTexSetQuadFrame(work->enemyBadges[2].vertices, bpTexGetFrame(analyzeAtlas, 0x20));
    bpTexSetQuadFrame(work->enemyBadges[0].vertices, bpTexGetFrame(analyzeAtlas, 0x31));
    {
        void* bossImage;

        if ((work->analyze.flags & BSA_FLAG_ELIZABETH) != 0 || work->attackElement == ELEMENT_ALMIGHTY)
            bossImage = bpTexGetFrame(analyzeAtlas, 0x3c);
        else
            bossImage = bpTexGetFrame(analyzeAtlas, work->attackElement + 0x16);
        bpTexSetQuadFrame(work->attackElementIcon.vertices, bossImage);
    }
    bpTexSetQuadFrame(work->pane[1].vertices, bpTexGetFrame(labelAtlas, 0x47));
    bpTexSetQuadFrame(work->pane[2].vertices, bpTexGetFrame(analyzeAtlas, 0x30));
    bpTexSetQuadFrame(work->pane[3].vertices, bpTexGetFrame(labelAtlas, 0x48));
    bpTexSetQuadFrame(work->pane[4].vertices, bpTexGetFrame(analyzeAtlas, 0x30));
    image = bpTexGetFrame(analyzeAtlas, 0x21);
    bpTexSetQuadFrame(work->pane[5].vertices, image);
    bpTexSetQuadFrameMode(work->pane[6].vertices, image, 0);
    image = bpTexGetFrame(analyzeAtlas, 0x24);
    bpTexSetQuadFrame(work->pane[7].vertices, image);
    bpTexSetQuadFrameMode(work->pane[8].vertices, image, 1);
    image = bpTexGetFrame(analyzeAtlas, 0x22);
    bpTexSetQuadFrame(work->pane[9].vertices, image);
    bpTexSetQuadFrameMode(work->pane[10].vertices, image, 0);
    for (affinityIndex = 0; affinityIndex < 9; affinityIndex++) {
        bpTexSetQuadFrame(work->affinityCells[affinityIndex].vertices,
                      bpTexGetFrame(analyzeAtlas, 0x26));
    }
    for (affinityIndex = 0; affinityIndex < 9; affinityIndex++) {
        bpTexSetQuadFrame(work->attackIcons[affinityIndex].vertices,
                      bpTexGetFrame(analyzeAtlas, affinityIndex + 0x16));
    }
    {
        s32 j;
        void* loopImage;

        for (j = 0; j < 8; j++) {
            loopImage = bpTexGetFrame(analyzeAtlas, 0x23);
            bpTexSetQuadFrame(work->skillLeft[j].top.vertices, loopImage);
            bpTexSetQuadFrameMode(work->skillLeft[j].bottom.vertices, loopImage, 0);
        }
        for (j = 0; j < 8; j++) {
            loopImage = bpTexGetFrame(analyzeAtlas, 0x25);
            bpTexSetQuadFrame(work->skillRight[j].top.vertices, loopImage);
            bpTexSetQuadFrameMode(work->skillRight[j].bottom.vertices, loopImage, 1);
        }
    }
    for (skillIndex = 0; skillIndex < 8; skillIndex++) {
        skillId = skills[skillIndex];
        if (skillId == 0) {
            skillFrame = &work->skillFrame[skillIndex];
            *skillFrame = 0x2b;
        } else {
            skillFrame = &work->skillFrame[skillIndex];
            *skillFrame = datGetSkillIconIndex(skillId) + 0x20;
        }
        bpTexSetQuadFrame(
            work->skillIcons[skillIndex].vertices,
            bpTexGetFrame(skillAtlas,
                          *skillFrame));
    }
    bpTexSetQuadFrame(
        work->header[2].vertices,
        bsaMainGetArcanaIconFrame(gBtlEnemyDataTable[work->analyze.enemyId].arcana));
    bpTexSetQuadFrame(work->header[3].vertices, bpTexGetFrame(analyzeAtlas, 0x2f));

    /* Retail 0x096c-0x0c30: image handles feed draw setup directly. */
    if ((~work->analyze.flags & BSA_FLAG_HIDE_LEVEL) != 0) {
        BsaQuad* levelDigits;
        s32 levelCapacity;
        levelDigits = work->level.digits;
        levelCapacity = ARRAY_SIZE(work->level.digits);
        bpIFontSetNumber(&levelDigits->vertices, levelCapacity, work->level.value, 1);
    } else {
        bpTexSetQuadFrame(work->levelHidden.start.vertices, bpTexGetFrame(analyzeAtlas, 0x32));
        image = bpTexGetFrame(analyzeAtlas, 0x33);
        bpTexSetQuadFrame(work->levelHidden.text.vertices, image);
        bpTexSetQuadFrameMode(work->levelHidden.fill.vertices, image, 1);
        bpTexSetQuadFrame(work->levelHidden.end.vertices, bpTexGetFrame(analyzeAtlas, 0x36));
    }
    if ((~work->analyze.flags & BSA_FLAG_HIDE_HP) != 0) {
        BsaQuad* hpDigits;
        s32 hpCapacity;
        hpDigits = work->hp.digits;
        hpCapacity = ARRAY_SIZE(work->hp.digits);
        bpIFontSetNumber(&hpDigits->vertices, hpCapacity, work->hp.value, 1);
    } else {
        bpTexSetQuadFrame(work->hpHidden.start.vertices, bpTexGetFrame(analyzeAtlas, 0x32));
        image = bpTexGetFrame(analyzeAtlas, 0x34);
        bpTexSetQuadFrame(work->hpHidden.text.vertices, image);
        bpTexSetQuadFrameMode(work->hpHidden.fill.vertices, image, 1);
        bpTexSetQuadFrame(work->hpHidden.end.vertices, bpTexGetFrame(analyzeAtlas, 0x36));
    }
    if ((~work->analyze.flags & BSA_FLAG_HIDE_SP) != 0) {
        BsaQuad* spDigits;
        s32 spCapacity;
        spDigits = work->sp.digits;
        spCapacity = ARRAY_SIZE(work->sp.digits);
        bpIFontSetNumber(&spDigits->vertices, spCapacity, work->sp.value, 1);
    } else {
        bpTexSetQuadFrame(work->spHidden.start.vertices, bpTexGetFrame(analyzeAtlas, 0x32));
        image = bpTexGetFrame(analyzeAtlas, 0x34);
        bpTexSetQuadFrame(work->spHidden.text.vertices, image);
        bpTexSetQuadFrameMode(work->spHidden.fill.vertices, image, 1);
        bpTexSetQuadFrame(work->spHidden.end.vertices, bpTexGetFrame(analyzeAtlas, 0x36));
    }
    if ((~work->analyze.flags & BSA_FLAG_HIDE_AFFINITIES) != 0) {
        for (affinityIndex = 0; affinityIndex < 9; affinityIndex++) {
            affinityEntry = &work->affinities[affinityIndex];
            if (*affinityEntry < 5) {
                bpTexSetQuadFrame(
                    work->affinityMarkers[affinityIndex].vertices,
                    bpTexGetFrame(analyzeAtlas, *affinityEntry + 0x29));
            }
        }
    } else {
        bpTexSetQuadFrame(work->affinityHidden.start.vertices, bpTexGetFrame(analyzeAtlas, 0x32));
        image = bpTexGetFrame(analyzeAtlas, 0x35);
        bpTexSetQuadFrame(work->affinityHidden.text.vertices, image);
        bpTexSetQuadFrameMode(work->affinityHidden.fill.vertices, image, 1);
        bpTexSetQuadFrame(work->affinityHidden.end.vertices, bpTexGetFrame(analyzeAtlas, 0x36));
    }
    switch (work->analyze.state) {
    case 0:
        break;
    case 1:
        if ((~work->analyze.flags & BSA_FLAG_HIDE_SKILLS) != 0) {
            frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
            frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
            for (skillTextIndex = 0; skillTextIndex < work->analyze.count; skillTextIndex++) {
                skillName = frFontCreateTextList(
                    datCalcGetSkillName(skills[skillTextIndex]), 2, 6, 0, NULL);
                frFontSetListColor(skillName, 0xffffffff);
                frFontSetLinePosition(skillName, ((skillTextIndex / 4) * 0x96 + 0x82) * 0x10,
                              ((skillTextIndex % 4) * 0x19 + 100) * 8);
                frFontSetListDepth(skillName, 0.0f);
                nameEntry = &work->analyze.entries[skillTextIndex];
                *nameEntry = skillName;
            }
            frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
            frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
        } else {
            for (lockedIndex = 0; lockedIndex < 8; lockedIndex++) {
                image = bpTexGetFrame(analyzeAtlas, 0x32);
                bpTexSetQuadFrame(work->skillsHidden[lockedIndex].start.vertices, image);
                image = bpTexGetFrame(analyzeAtlas, 0x35);
                bpTexSetQuadFrame(work->skillsHidden[lockedIndex].text.vertices, image);
                bpTexSetQuadFrameMode(work->skillsHidden[lockedIndex].fill.vertices, image, 1);
                bpTexSetQuadFrame(work->skillsHidden[lockedIndex].end.vertices, bpTexGetFrame(analyzeAtlas, 0x36));
            }
        }
        break;
    }
    bpTexSetQuadDepth(work->banners[0].vertices, 0.0f);
    bpTexSetQuadDepth(work->banners[1].vertices, 0.0f);
    bpTexSetQuadDepth(work->banners[2].vertices, 0.0f);
    bpTexSetQuadDepth(work->banners[3].vertices, 0.0f);
    bpTexSetQuadDepth(work->banners[4].vertices, 0.0f);
    bpTexSetQuadDepth(work->banners[5].vertices, 0.0f);
    for (shadeIndex = 0; shadeIndex < 8; shadeIndex++) {
        bpTexSetQuadDepth(work->darkSkillRows[shadeIndex].top.vertices, 0.0f);
        bpTexSetQuadDepth(work->darkSkillRows[shadeIndex].bottom.vertices, 0.0f);
    }
    H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 0, 2, HSND_BSE_ANALYZE_PANEL);
}
#pragma pop

// FUN_00210D60
void bsaMainBeginClose(BsaWork* work)
{
    work->transitionFrame = 0;
    work->transitionMode = 1;
    work->analyze.flags |= BSA_FLAG_TRANSITION;
}
 
#pragma push
/* measured: loop invariants hoist the common affinity-row terms (nd 161 -> 0 with dead code off).
 * Dead-code optimization off (nd 9445 -> 0 with invariants) retains the separately computed
 * banner row origins. Each origin feeds both quad placements in its row; each opacity feeds
 * its color or text setup. All rectangle, color, and origin stores are consumed by setters. */
#pragma opt_loop_invariants on
#pragma opt_dead_code off
// FUN_00210D90
void bsaMainUpdate(BsaWork* work)
{
    const BpTexFrameData *frame;
    const BpTexFrameData *bodyFrame;
    f32 nameAndPanelAlpha;
    f32 panelRowY;
    f32 shadeY;
    f32 portraitY;
    f32 panelOffsetY;
    f32 panelOpacity;
    f32 portraitOpacity;
    f32 skillColumnX;
    f32 panelAlpha;
    BpTexGeometry rect;
    f32 origin[2];
    u8 rgba[4];
    u8 shade[4];
    BpTexColor corners[4];

    void *analyzeAtlas;
    void *labelAtlas;
    void *skillAtlas;
    BsaLockedLabel *lockedSkill;
    BsaQuad *lockedFill;
    BsaQuad *lockedEnd;
    BsaQuad *affinityBackground;
    BsaQuad *attackGlyph;
    BsaQuad *affinityGlyph;
    BsaQuad *skillStrip;
    BsaQuad *skillBanner;
    BsaQuad *skillTypeIcon;
    BsaQuad *lockedText;
    BsaSpritePair *skillLeft;
    BsaSpritePair *skillRight;
    FrFontLineLayout *enemyName;
    FrFontLineLayout *skillName;
    f32 paneY;
    f32 skillPanelAlpha;
    f32 portraitAlpha;
    f32 shadeColumnX;
    s32 fadeFrame;
    s32 fadeOutFrame;
    s32 currentPage;
    s32 skillTransition;
    s32 skillFadeFrame;
    s32 portraitFrame;
    s32 transition;
    s32 page;
    s32 portraitTransition;
    s32 affinity;
    s32 bannerPage;
    s32 bannerRightPage;
    s32 levelDigit;
    s32 hpDigit;
    s32 spDigit;
    s32 affinitySlot;
    s32 attackIcon;
    s32 affinityIcon;
    s32 skillIndex;
    s32 shadeRowIndex;
    s32 shadeIndex;
    s32 skillColumn;
    s32 shadeColumn;
    s32 nameAlpha;
    u32 nameColor;
    u32 panelFlags;

    skillAtlas = bpResGetTexture(6);
    labelAtlas = bpResGetTexture(1);
    analyzeAtlas = bpResGetTexture(2);
    panelFlags = work->analyze.flags;
    if ((~panelFlags & BSA_FLAG_ACTIVE) == 0) {
        /* Fade the panel and portrait independently. */
        if (panelFlags & BSA_FLAG_TRANSITION) {
            transition = work->transitionMode;
            switch (transition) {
            case 0:
                fadeFrame = work->transitionFrame;
                if (fadeFrame < 0xA) {
                    work->transitionFrame = fadeFrame + 1;
                } else {
                    work->analyze.flags = panelFlags & ~BSA_FLAG_TRANSITION;
                }
                panelOpacity = (f32)work->transitionFrame / 10.0f;
                break;
            case 1:
                fadeOutFrame = work->transitionFrame;
                if (fadeOutFrame < 0xA) {
                    work->transitionFrame = fadeOutFrame + 1;
                } else {
                    work->analyze.flags = panelFlags & ~BSA_FLAG_TRANSITION;
                    bsaMainReleaseAnalyzeText(work);
                    work->analyze.flags &= ~BSA_FLAG_ACTIVE;
                }
                panelOpacity = 1.0f - ((f32)work->transitionFrame / 10.0f);
                break;
            }
        } else {
            panelOpacity = 1.0f;
        }
        panelOffsetY = 0.0f;
        page = work->analyze.state;
        switch (page) {
        case 0:
            panelOffsetY = 180.0f;
            break;
        case 1:
            break;
        }
        frame = bpTexGetFrame(analyzeAtlas, 0x1F);
        rect[0] = 59.0f;
        rect[1] = 60.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[0].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        panelAlpha = 255.0f * panelOpacity;
        rgba[3] = (u8)panelAlpha;
        bpTexSetQuadColor(work->pane[0].vertices, rgba);
        if (~work->analyze.flags & BSA_FLAG_TRANSITION) {
            portraitY = 0.0f;
            portraitOpacity = 1.0f;
        } else {
            portraitTransition = work->transitionMode;
            switch (portraitTransition) {
            case 0:
                portraitFrame = work->transitionFrame;
                if (portraitFrame < 4) {
                    portraitOpacity = 0.0f;
                    portraitY = 0.0f;
                } else if (portraitFrame < 8) {
                    portraitOpacity = (f32)(portraitFrame - 4) / 4.0f;
                    portraitY = -20.0f * (1.0f - portraitOpacity);
                } else {
                    portraitOpacity = 1.0f;
                    portraitY = 0.0f;
                }
                break;
            case 1:
                portraitOpacity = 1.0f - ((f32)work->transitionFrame / 10.0f);
                portraitY = 0.0f;
                break;
            }
        }
        frame = bpTexGetFrame(analyzeAtlas, 0x28);
        rect[0] = 18.0f;
        rect[1] = 54.0f + panelOffsetY + portraitY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->header[0].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        portraitAlpha = 255.0f * portraitOpacity;
        rgba[3] = (u8)portraitAlpha;
        bpTexSetQuadColor(work->header[0].vertices, rgba);
        if (~work->analyze.flags & 0x20) {
            if (work->level.value >= 0xA) {
                origin[0] = 106.0f;
            } else {
                origin[0] = 113.0f;
            }
            origin[1] = 62.0f + panelOffsetY;
            bpIFontLayoutNumber(&work->level.digits[0].vertices, 2, work->level.value, 1, origin);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)panelAlpha;
            levelDigit = 0;
            while (levelDigit < 2) {
                bpTexSetQuadColor(work->level.digits[levelDigit].vertices, rgba);
                levelDigit += 1;
            }
        } else {
            f32 hiddenY;
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            frame = bpTexGetFrame(analyzeAtlas, 0x32);
            rect[0] = 110.0f;
            hiddenY = 58.0f + panelOffsetY;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->levelHidden.start.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->levelHidden.start.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x33);
            bodyFrame = frame;
            rect[0] = 106.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->levelHidden.text.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->levelHidden.text.vertices, rgba);
            rect[0] = 106.0f + (f32)bodyFrame->width;
            rect[1] = hiddenY;
            rect[2] = 30.0f;
            rect[3] = (f32)bodyFrame->height;
            bpTexSetQuadRect(work->levelHidden.fill.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->levelHidden.fill.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x36);
            rect[0] = 140.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->levelHidden.end.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->levelHidden.end.vertices, rgba);
        }
        if (~work->analyze.flags & 4) {
            origin[0] = 162.0f;
            origin[1] = 113.0f + panelOffsetY;
            bpIFontLayoutNumber(&work->hp.digits[0].vertices, 4, work->hp.value, 1, origin);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)panelAlpha;
            hpDigit = 0;
            while (hpDigit < 4) {
                bpTexSetQuadColor(work->hp.digits[hpDigit].vertices, rgba);
                hpDigit += 1;
            }
        } else {
            f32 hiddenY;
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            frame = bpTexGetFrame(analyzeAtlas, 0x32);
            rect[0] = 178.0f;
            hiddenY = 109.0f + panelOffsetY;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->hpHidden.start.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->hpHidden.start.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x34);
            bodyFrame = frame;
            rect[0] = 167.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->hpHidden.text.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->hpHidden.text.vertices, rgba);
            rect[0] = 167.0f + (f32)bodyFrame->width;
            rect[1] = hiddenY;
            rect[2] = 43.0f;
            rect[3] = (f32)bodyFrame->height;
            bpTexSetQuadRect(work->hpHidden.fill.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->hpHidden.fill.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x36);
            rect[0] = 214.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->hpHidden.end.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->hpHidden.end.vertices, rgba);
        }
        if (~work->analyze.flags & 8) {
            origin[0] = 162.0f;
            origin[1] = 130.0f + panelOffsetY;
            bpIFontLayoutNumber(&work->sp.digits[0].vertices, 4, work->sp.value, 1, origin);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)panelAlpha;
            spDigit = 0;
            while (spDigit < 4) {
                bpTexSetQuadColor(work->sp.digits[spDigit].vertices, rgba);
                spDigit += 1;
            }
        } else {
            f32 hiddenY;
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            frame = bpTexGetFrame(analyzeAtlas, 0x32);
            rect[0] = 178.0f;
            hiddenY = 126.0f + panelOffsetY;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->spHidden.start.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->spHidden.start.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x34);
            bodyFrame = frame;
            rect[0] = 167.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->spHidden.text.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->spHidden.text.vertices, rgba);
            rect[0] = 167.0f + (f32)bodyFrame->width;
            rect[1] = hiddenY;
            rect[2] = 43.0f;
            rect[3] = (f32)bodyFrame->height;
            bpTexSetQuadRect(work->spHidden.fill.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->spHidden.fill.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x36);
            rect[0] = 214.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->spHidden.end.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->spHidden.end.vertices, rgba);
        }
        /* The same packed alpha shades the name and its panel. */
        enemyName = work->analyze.resource;
        nameAndPanelAlpha = 255.0f;
        nameAndPanelAlpha = nameAndPanelAlpha * panelOpacity;
        nameAlpha = (u8)nameAndPanelAlpha;
        nameColor = 0xffffff00u | (u8)nameAlpha;
        frFontSetListColor(enemyName, nameColor);
        frFontSetLinePosition(enemyName, 0xA10, (s32)(77.0f + panelOffsetY) * 8);
        frame = bsaMainGetArcanaIconFrame(gBtlEnemyDataTable[work->analyze.enemyId].arcana);
        rect[0] = 59.0f;
        rect[1] = 78.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->header[2].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->header[2].vertices, rgba);
        frame = bpTexGetFrame(analyzeAtlas, 0x2F);
        rect[0] = 148.0f;
        rect[1] = 88.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->header[3].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->header[3].vertices, rgba);
        frame = bpTexGetFrame(labelAtlas, 0x47);
        rect[0] = 59.0f;
        rect[1] = 111.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[1].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[1].vertices, rgba);
        frame = bpTexGetFrame(analyzeAtlas, 0x30);
        rect[0] = 146.0f;
        rect[1] = 112.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[2].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[2].vertices, rgba);
        frame = bpTexGetFrame(labelAtlas, 0x48);
        rect[0] = 59.0f;
        rect[1] = 128.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[3].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[3].vertices, rgba);
        frame = bpTexGetFrame(analyzeAtlas, 0x30);
        rect[0] = 146.0f;
        rect[1] = 129.0f + panelOffsetY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[4].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[4].vertices, rgba);
        frame = bpTexGetFrame(analyzeAtlas, 0x21);
        bodyFrame = frame;
        rect[0] = 46.0f;
        paneY = 141.0f + panelOffsetY;
        rect[1] = paneY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[5].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[5].vertices, rgba);
        rect[0] = 46.0f;
        rect[1] = 53.0f + panelOffsetY;
        rect[2] = (f32)bodyFrame->width;
        rect[3] = 88.0f;
        bpTexSetQuadRect(work->pane[6].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[6].vertices, rgba);
        frame = bpTexGetFrame(analyzeAtlas, 0x24);
        bodyFrame = frame;
        rect[0] = 58.0f;
        rect[1] = paneY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[7].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[7].vertices, rgba);
        rect[0] = 58.0f + (f32)bodyFrame->width;
        rect[1] = paneY;
        rect[2] = 318.0f;
        rect[3] = (f32)bodyFrame->height;
        bpTexSetQuadRect(work->pane[8].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[8].vertices, rgba);
        frame = bpTexGetFrame(analyzeAtlas, 0x22);
        bodyFrame = frame;
        rect[0] = 46.0f;
        paneY = 203.0f + panelOffsetY;
        rect[1] = paneY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->pane[9].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[9].vertices, rgba);
        rect[0] = 46.0f;
        rect[1] = 158.0f + panelOffsetY;
        rect[2] = (f32)bodyFrame->width;
        rect[3] = 45.0f;
        bpTexSetQuadRect(work->pane[0xA].vertices, rect);
        rgba[0] = 0xFF;
        rgba[1] = 0xFF;
        rgba[2] = 0xFF;
        rgba[3] = (u8)nameAndPanelAlpha;
        bpTexSetQuadColor(work->pane[0xA].vertices, rgba);
        affinitySlot = 0;
        while (affinitySlot < 9) {
            frame = bpTexGetFrame(analyzeAtlas, 0x26);
            rect[0] = 53.0f + 37.0f * (f32)affinitySlot;
            rect[1] = paneY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            affinityBackground = &work->affinityCells[affinitySlot];
            bpTexSetQuadRect(affinityBackground->vertices, rect);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)nameAndPanelAlpha;
            bpTexSetQuadColor(affinityBackground->vertices, rgba);
            affinitySlot += 1;
        }
        attackIcon = 0;
        while (attackIcon < 9) {
            frame = bpTexGetFrame(analyzeAtlas, attackIcon + 0x16);
            rect[0] = 53.0f + 37.0f * (f32)attackIcon;
            rect[1] = 166.0f + panelOffsetY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            attackGlyph = &work->attackIcons[attackIcon];
            bpTexSetQuadRect(attackGlyph->vertices, rect);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)panelAlpha;
            bpTexSetQuadColor(attackGlyph->vertices, rgba);
            attackIcon += 1;
        }
        if (~work->analyze.flags & 0x10) {
            affinityIcon = 0;
            while (affinityIcon < 9) {
                affinity = work->affinities[affinityIcon];
                if (affinity != 5) {
                    frame = bpTexGetFrame(analyzeAtlas, affinity + 0x29);
                    rect[0] = 53.0f + 37.0f * (f32)affinityIcon;
                    rect[1] = 190.0f + panelOffsetY;
                    rect[2] = (f32)frame->width;
                    rect[3] = (f32)frame->height;
                    affinityGlyph = &work->affinityMarkers[affinityIcon];
                    bpTexSetQuadRect(affinityGlyph->vertices, rect);
                    rgba[0] = 0xFF;
                    rgba[1] = 0xFF;
                    rgba[2] = 0xFF;
                    rgba[3] = (u8)panelAlpha;
                    bpTexSetQuadColor(affinityGlyph->vertices, rgba);
                }
                affinityIcon += 1;
            }
        } else {
            f32 hiddenY;
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            frame = bpTexGetFrame(analyzeAtlas, 0x32);
            rect[0] = 178.0f;
            hiddenY = 171.0f + panelOffsetY;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->affinityHidden.start.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->affinityHidden.start.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x35);
            bodyFrame = frame;
            rect[0] = 137.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->affinityHidden.text.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->affinityHidden.text.vertices, rgba);
            rect[0] = 137.0f + (f32)bodyFrame->width;
            rect[1] = hiddenY;
            rect[2] = 103.0f;
            rect[3] = (f32)bodyFrame->height;
            bpTexSetQuadRect(work->affinityHidden.fill.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->affinityHidden.fill.vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x36);
            rect[0] = 244.0f;
            rect[1] = hiddenY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->affinityHidden.end.vertices, rect);
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->affinityHidden.end.vertices, rgba);
        }
        currentPage = work->analyze.state;
        switch (currentPage) {
        case 0:
            break;
        case 1:
            if (~work->analyze.flags & BSA_FLAG_TRANSITION) {
                portraitY = 0.0f;
                portraitOpacity = 1.0f;
            } else {
                skillTransition = work->transitionMode;
                switch (skillTransition) {
                case 0:
                    skillFadeFrame = work->transitionFrame;
                    if (skillFadeFrame < 2) {
                        portraitOpacity = 0.0f;
                        portraitY = 0.0f;
                    } else if (skillFadeFrame < 6) {
                        portraitOpacity = (f32)(skillFadeFrame - 2) / 4.0f;
                        portraitY = -20.0f * (1.0f - portraitOpacity);
                    } else {
                        portraitOpacity = 1.0f;
                        portraitY = 0.0f;
                    }
                    break;
                case 1:
                    portraitOpacity = 1.0f - ((f32)work->transitionFrame / 10.0f);
                    portraitY = 0.0f;
                    break;
                }
            }
            frame = bpTexGetFrame(analyzeAtlas, 0x27);
            rect[0] = 18.0f;
            rect[1] = 274.0f + portraitY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->header[1].vertices, rect);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)(255.0f * portraitOpacity);
            bpTexSetQuadColor(work->header[1].vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x20);
            rect[0] = 46.0f;
            rect[1] = 227.0f;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->enemyBadges[2].vertices, rect);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->enemyBadges[2].vertices, rgba);
            frame = bpTexGetFrame(analyzeAtlas, 0x31);
            rect[0] = 82.0f;
            rect[1] = 227.0f;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->enemyBadges[0].vertices, rect);
            rgba[0] = 0xFF;
            rgba[1] = 0xFF;
            rgba[2] = 0xFF;
            rgba[3] = (u8)(255.0f * panelOpacity);
            bpTexSetQuadColor(work->enemyBadges[0].vertices, rgba);
            if ((work->analyze.flags & 0x80) || work->attackElement == ELEMENT_ALMIGHTY) {
                frame = bpTexGetFrame(analyzeAtlas, 0x3C);
            } else {
                frame = bpTexGetFrame(analyzeAtlas, work->attackElement + 0x16);
            }
            rect[0] = 50.0f;
            rect[1] = 233.0f;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->attackElementIcon.vertices, rect);
            rgba[0] = 0;
            rgba[1] = 0;
            rgba[2] = 0;
            skillPanelAlpha = 255.0f;
            skillPanelAlpha = skillPanelAlpha * panelOpacity;
            rgba[3] = (u8)skillPanelAlpha;
            bpTexSetQuadColor(work->attackElementIcon.vertices, rgba);
            skillIndex = 0;
            while (skillIndex < 8) {
                f32 skillY;
                f32 rowOffset;
                f32 skillX;
                skillColumn = skillIndex / 4;
                if (skillColumn == 0) {
                    skillColumnX = 0.0f;
                } else {
                    skillColumnX = 270.0f;
                }
                rowOffset = 30.0f * (f32)(skillIndex & 3);
                frame = bpTexGetFrame(analyzeAtlas, 0x23);
                bodyFrame = frame;
                skillX = 46.0f + skillColumnX;
                rect[0] = skillX;
                skillY = 292.0f + rowOffset;
                rect[1] = skillY;
                rect[2] = (f32)frame->width;
                rect[3] = (f32)frame->height;
                skillLeft = &work->skillLeft[skillIndex];
                bpTexSetQuadRect(skillLeft->top.vertices, rect);
                rgba[0] = 0xFF;
                rgba[1] = 0xFF;
                rgba[2] = 0xFF;
                rgba[3] = (u8)skillPanelAlpha;
                bpTexSetQuadColor(skillLeft->top.vertices, rgba);
                rect[0] = skillX;
                rect[1] = skillY - 17.0f;
                rect[2] = (f32)bodyFrame->width;
                rect[3] = 17.0f;
                skillStrip = &work->skillLeft[skillIndex].bottom;
                bpTexSetQuadRect(skillStrip->vertices, rect);
                rgba[0] = 0xFF;
                rgba[1] = 0xFF;
                rgba[2] = 0xFF;
                rgba[3] = (u8)skillPanelAlpha;
                bpTexSetQuadColor(skillStrip->vertices, rgba);
                frame = bpTexGetFrame(analyzeAtlas, 0x25);
                bodyFrame = frame;
                skillX = 58.0f + skillColumnX;
                rect[0] = skillX;
                rect[1] = skillY;
                rect[2] = (f32)frame->width;
                rect[3] = (f32)frame->height;
                skillRight = &work->skillRight[skillIndex];
                bpTexSetQuadRect(skillRight->top.vertices, rect);
                rgba[0] = 0xFF;
                rgba[1] = 0xFF;
                rgba[2] = 0xFF;
                rgba[3] = (u8)skillPanelAlpha;
                bpTexSetQuadColor(skillRight->top.vertices, rgba);
                rect[0] = skillX + (f32)bodyFrame->width;
                rect[1] = skillY;
                rect[2] = 236.0f;
                rect[3] = (f32)bodyFrame->height;
                skillBanner = &work->skillRight[skillIndex].bottom;
                bpTexSetQuadRect(skillBanner->vertices, rect);
                rgba[0] = 0xFF;
                rgba[1] = 0xFF;
                rgba[2] = 0xFF;
                rgba[3] = (u8)skillPanelAlpha;
                bpTexSetQuadColor(skillBanner->vertices, rgba);
                if (skillIndex < work->analyze.count) {
                    frame = bpTexGetFrame(skillAtlas, work->skillFrame[skillIndex]);
                    rect[0] = 54.0f + skillColumnX;
                    rect[1] = (f32)0x10F + rowOffset;
                    rect[2] = (f32)frame->width;
                    rect[3] = (f32)frame->height;
                    skillTypeIcon = &work->skillIcons[skillIndex];
                    bpTexSetQuadRect(skillTypeIcon->vertices, rect);
                    rgba[0] = 0xA9;
                    rgba[1] = 0xB5;
                    rgba[2] = 0xC5;
                    rgba[3] = (u8)skillPanelAlpha;
                    bpTexSetQuadColor(skillTypeIcon->vertices, rgba);
                }
                if (~work->analyze.flags & 2) {
                    if (skillIndex < work->analyze.count) {
                        skillName = work->analyze.entries[skillIndex];
                        frFontSetLinePosition(skillName, (s32)(16.0f * (89.0f + skillColumnX)), (s32)(8.0f * (274.0f + rowOffset)));
                        frFontSetListColor(skillName, nameColor);
                    }
                } else {
                    f32 lockedY;
                    rgba[0] = 0xFF;
                    rgba[1] = 0xFF;
                    rgba[2] = 0xFF;
                    frame = bpTexGetFrame(analyzeAtlas, 0x32);
                    rect[0] = 142.0f + skillColumnX;
                    lockedY = 278.0f + rowOffset;
                    rect[1] = lockedY;
                    rect[2] = (f32)frame->width;
                    rect[3] = (f32)frame->height;
                    lockedSkill = &work->skillsHidden[skillIndex];
                    bpTexSetQuadRect(lockedSkill->start.vertices, rect);
                    rgba[3] = (u8)skillPanelAlpha;
                    bpTexSetQuadColor(lockedSkill->start.vertices, rgba);
                    frame = bpTexGetFrame(analyzeAtlas, 0x35);
                    bodyFrame = frame;
                    rect[0] = 101.0f + skillColumnX;
                    rect[1] = lockedY;
                    rect[2] = (f32)frame->width;
                    rect[3] = (f32)frame->height;
                    lockedText = &work->skillsHidden[skillIndex].text;
                    bpTexSetQuadRect(lockedText->vertices, rect);
                    rgba[3] = (u8)skillPanelAlpha;
                    bpTexSetQuadColor(lockedText->vertices, rgba);
                    rect[0] = 101.0f + (f32)bodyFrame->width + skillColumnX;
                    rect[1] = lockedY;
                    rect[2] = 103.0f;
                    rect[3] = (f32)bodyFrame->height;
                    lockedFill = &work->skillsHidden[skillIndex].fill;
                    bpTexSetQuadRect(lockedFill->vertices, rect);
                    rgba[3] = (u8)skillPanelAlpha;
                    bpTexSetQuadColor(lockedFill->vertices, rgba);
                    frame = bpTexGetFrame(analyzeAtlas, 0x36);
                    rect[0] = 208.0f + skillColumnX;
                    rect[1] = lockedY;
                    rect[2] = (f32)frame->width;
                    rect[3] = (f32)frame->height;
                    lockedEnd = &work->skillsHidden[skillIndex].end;
                    bpTexSetQuadRect(lockedEnd->vertices, rect);
                    rgba[3] = (u8)skillPanelAlpha;
                    bpTexSetQuadColor(lockedEnd->vertices, rgba);
                }
                skillIndex += 1;
            }
            break;
        }
        /* Place the backing panels and skill-row shadows. */
        bannerPage = work->analyze.state;
        switch (bannerPage) {
        case 0:
            rect[0] = -1.0f;
            rect[1] = 219.0f;
            rect[2] = 51.0f;
            rect[3] = 190.0f;
            break;
        case 1:
            rect[0] = -1.0f;
            rect[1] = 39.0f;
            rect[2] = 51.0f;
            rect[3] = 370.0f;
            break;
        }
        bpTexSetQuadRect(work->banners[0].vertices, rect);
        bannerRightPage = work->analyze.state;
        switch (bannerRightPage) {
        case 0:
            rect[0] = 50.0f;
            rect[1] = 219.0f;
            rect[2] = 500.0f;
            rect[3] = 190.0f;
            break;
        case 1:
            rect[0] = 50.0f;
            rect[1] = 39.0f;
            rect[2] = 500.0f;
            rect[3] = 370.0f;
            break;
        }
        bpTexSetQuadRect(work->banners[1].vertices, rect);
        rect[0] = 53.0f;
        panelRowY = 54.0f + panelOffsetY;
        rect[1] = panelRowY;
        rect[2] = 220.0f;
        rect[3] = 97.0f;
        bpTexSetQuadRect(work->banners[2].vertices, rect);
        rect[0] = (f32)0x111;
        rect[1] = panelRowY;
        rect[2] = 120.0f;
        rect[3] = 97.0f;
        bpTexSetQuadRect(work->banners[3].vertices, rect);
        rect[0] = 53.0f;
        panelRowY = 158.0f + panelOffsetY;
        rect[1] = panelRowY;
        rect[2] = 220.0f;
        rect[3] = 54.0f;
        bpTexSetQuadRect(work->banners[4].vertices, rect);
        rect[0] = (f32)0x111;
        rect[1] = panelRowY;
        rect[2] = 130.0f;
        rect[3] = 54.0f;
        bpTexSetQuadRect(work->banners[5].vertices, rect);
        shadeRowIndex = 0;
        while (shadeRowIndex < 8) {
            shadeColumn = shadeRowIndex / 4;
            if (shadeColumn == 0) {
                shadeColumnX = 0.0f;
            } else {
                shadeColumnX = 270.0f;
            }
            panelRowY = 30.0f * (f32)(shadeRowIndex & 3);
            rect[0] = 53.0f + shadeColumnX;
            shadeY = (f32)275 + panelRowY;
            rect[1] = shadeY;
            rect[2] = 118.0f;
            rect[3] = 26.0f;
            bpTexSetQuadRect(work->darkSkillRows[shadeRowIndex].top.vertices, rect);
            rect[0] = 171.0f + shadeColumnX;
            rect[1] = shadeY;
            rect[2] = 200.0f;
            rect[3] = 26.0f;
            bpTexSetQuadRect(work->darkSkillRows[shadeRowIndex].bottom.vertices, rect);
            shadeRowIndex += 1;
        }
        shade[0] = 0x1E;
        shade[1] = 0x1E;
        shade[2] = 0x1E;
        shade[3] = (u8)panelAlpha;
        corners[0].red = shade[0];
        corners[0].green = shade[1];
        corners[0].blue = shade[2];
        corners[0].alpha = shade[3];
        corners[1].red = shade[0];
        corners[1].green = shade[1];
        corners[1].blue = shade[2];
        corners[1].alpha = 0;
        corners[2].red = shade[0];
        corners[2].green = shade[1];
        corners[2].blue = shade[2];
        corners[2].alpha = 0;
        corners[3].red = shade[0];
        corners[3].green = shade[1];
        corners[3].blue = shade[2];
        corners[3].alpha = shade[3];
        bpTexSetQuadColor(work->banners[0].vertices, shade);
        bpTexSetQuadCornerColors(work->banners[1].vertices, corners);
        shade[0] = 0x22;
        shade[1] = 0x21;
        shade[2] = 0x1F;
        panelAlpha = 204.0f * panelOpacity;
        shade[3] = (u8)panelAlpha;
        corners[0].red = shade[0];
        corners[0].green = shade[1];
        corners[0].blue = shade[2];
        corners[0].alpha = shade[3];
        corners[1].red = shade[0];
        corners[1].green = shade[1];
        corners[1].blue = shade[2];
        corners[1].alpha = 0;
        corners[2].red = shade[0];
        corners[2].green = shade[1];
        corners[2].blue = shade[2];
        corners[2].alpha = 0;
        corners[3].red = shade[0];
        corners[3].green = shade[1];
        corners[3].blue = shade[2];
        corners[3].alpha = shade[3];
        bpTexSetQuadColor(work->banners[2].vertices, shade);
        bpTexSetQuadCornerColors(work->banners[3].vertices, corners);
        bpTexSetQuadColor(work->banners[4].vertices, shade);
        bpTexSetQuadCornerColors(work->banners[5].vertices, corners);
        shadeIndex = 0;
        while (shadeIndex < 8) {
            bpTexSetQuadColor(work->darkSkillRows[shadeIndex].top.vertices, shade);
            bpTexSetQuadCornerColors(work->darkSkillRows[shadeIndex].bottom.vertices, corners);
            shadeIndex += 1;
        }
    }
}
#pragma pop

#pragma push
/* measured: opt_lifetimes on takes nd 214 to 0, preserving the separate per-pass
 * RenderWare callback-slot and vertex lifetimes. */
#pragma opt_lifetimes on
// FUN_00213E80
void bsaMainDraw(BsaWork* work)
{
    void* skillAtlas;
    void* labelAtlas;
    void* analyzeAtlas;
    RwRenderStateSetFunc* setFrame;
    RwRenderStateSetFunc* setBadges;
    RwIm2DRenderTriangleFunction* drawBadges;
    RwRenderStateSetFunc* setSkills;
    RwIm2DVertex* vertices;
    s32 i;
    RwRaster* raster;
    void* frame;

    skillAtlas = bpResGetTexture(6);
    labelAtlas = bpResGetTexture(1);
    analyzeAtlas = bpResGetTexture(2);
    if ((~work->analyze.flags & BSA_FLAG_ACTIVE) != 0)
        return;
    /* Untextured backing panels use the setup-state callback again later. */
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void* )0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void* )0x44);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
    RwIm2DRenderTriangle(work->banners[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->banners[0].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->banners[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->banners[1].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->banners[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->banners[2].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->banners[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->banners[3].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->banners[4].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->banners[4].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->banners[5].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->banners[5].vertices, 4, 0, 2, 3);

    switch (work->analyze.state) {
    case 0:
        break;
    case 1:
        for (i = 0; i < 8; i++) {
            vertices = work->darkSkillRows[i].top.vertices;
            RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
            vertices = work->darkSkillRows[i].bottom.vertices;
            RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
        }
        break;
    }

    /* Texture binding for the panel border and fixed atlas quads. */
    frame = bpTexGetFrame(analyzeAtlas, 0x1f);
    setFrame = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[0].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x28));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->header[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->header[0].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(labelAtlas, 0x47));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[1].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x30));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[2].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(labelAtlas, 0x48));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[3].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x30));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[4].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[4].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x21));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[5].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[5].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->pane[6].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[6].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x24));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[7].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[7].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->pane[8].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[8].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x22));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->pane[9].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[9].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->pane[10].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->pane[10].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x26));
    (*setFrame)(rwRENDERSTATETEXTURERASTER, raster);
    for (i = 0; i < 9; i++) {
        RwIm2DVertex* cellVertices;
        cellVertices = work->affinityCells[i].vertices;
        RwIm2DRenderTriangle(cellVertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(cellVertices, 4, 0, 2, 3);
    }

    /* Either draw the affinity rows or cover them with the locked label. */
    if ((~work->analyze.flags & BSA_FLAG_HIDE_AFFINITIES) != 0) {
        for (i = 0; i < 9; i++) {
            RwIm2DVertex* attackVertices;
            s32 icon = i + 0x16;
            raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, icon));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            attackVertices = work->attackIcons[i].vertices;
            RwIm2DRenderTriangle(attackVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(attackVertices, 4, 0, 2, 3);
        }
        for (i = 0; i < 9; i++) {
            RwIm2DVertex* markerVertices;
            s32 affinity;
            s32 *found;
            found = &work->affinities[i];
            affinity = *found;
            if (affinity != 5) {
                s32 icon = affinity + 0x29;
                raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, icon));
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
                markerVertices = work->affinityMarkers[i].vertices;
                RwIm2DRenderTriangle(markerVertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(markerVertices, 4, 0, 2, 3);
            }
        }
    } else {
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x32));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->affinityHidden.start.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->affinityHidden.start.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->affinityHidden.text.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->affinityHidden.text.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->affinityHidden.fill.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->affinityHidden.fill.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->affinityHidden.end.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->affinityHidden.end.vertices, 4, 0, 2, 3);
    }
    if ((~work->analyze.flags & BSA_FLAG_HIDE_LEVEL) != 0) {
        raster = bpIFontGetAtlasRaster(1);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        for (i = 0; i < 2; i++) {
        RwIm2DVertex* levelVertices;
            levelVertices = work->level.digits[i].vertices;
            RwIm2DRenderTriangle(levelVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(levelVertices, 4, 0, 2, 3);
        }
    } else {
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x32));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->levelHidden.start.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->levelHidden.start.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->levelHidden.text.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->levelHidden.text.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->levelHidden.fill.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->levelHidden.fill.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->levelHidden.end.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->levelHidden.end.vertices, 4, 0, 2, 3);
    }
    if ((~work->analyze.flags & BSA_FLAG_HIDE_HP) != 0) {
        raster = bpIFontGetAtlasRaster(1);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        for (i = 0; i < 4; i++) {
        RwIm2DVertex* hpVertices;
            hpVertices = work->hp.digits[i].vertices;
            RwIm2DRenderTriangle(hpVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(hpVertices, 4, 0, 2, 3);
        }
    } else {
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x32));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->hpHidden.start.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->hpHidden.start.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->hpHidden.text.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->hpHidden.text.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->hpHidden.fill.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->hpHidden.fill.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->hpHidden.end.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->hpHidden.end.vertices, 4, 0, 2, 3);
    }
    if ((~work->analyze.flags & BSA_FLAG_HIDE_SP) != 0) {
        raster = bpIFontGetAtlasRaster(1);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        for (i = 0; i < 4; i++) {
        RwIm2DVertex* spVertices;
            spVertices = work->sp.digits[i].vertices;
            RwIm2DRenderTriangle(spVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(spVertices, 4, 0, 2, 3);
        }
    } else {
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x32));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->spHidden.start.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->spHidden.start.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->spHidden.text.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->spHidden.text.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->spHidden.fill.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->spHidden.fill.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->spHidden.end.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->spHidden.end.vertices, 4, 0, 2, 3);
    }
    frame = bsaMainGetArcanaIconFrame(
        gBtlEnemyDataTable[work->analyze.enemyId].arcana);
    setBadges = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setBadges)(rwRENDERSTATETEXTURERASTER, raster);
    drawBadges = &rwGlobals.device.fpIm2DRenderTriangle;
    (*drawBadges)(work->header[2].vertices, 4, 0, 1, 2);
    (*drawBadges)(work->header[2].vertices, 4, 0, 2, 3);
    raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x2f));
    (*setBadges)(rwRENDERSTATETEXTURERASTER, raster);
    (*drawBadges)(work->header[3].vertices, 4, 0, 1, 2);
    (*drawBadges)(work->header[3].vertices, 4, 0, 2, 3);
    frFontDrawListEx(work->analyze.resource, 1, 0);
    switch (work->analyze.state) {
    case 0:
        break;
    case 1:
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x27));
        (*setBadges)(rwRENDERSTATETEXTURERASTER, raster);
        (*drawBadges)(work->header[1].vertices, 4, 0, 1, 2);
        (*drawBadges)(work->header[1].vertices, 4, 0, 2, 3);
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x20));
        (*setBadges)(rwRENDERSTATETEXTURERASTER, raster);
        (*drawBadges)(work->enemyBadges[2].vertices, 4, 0, 1, 2);
        (*drawBadges)(work->enemyBadges[2].vertices, 4, 0, 2, 3);
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x31));
        (*setBadges)(rwRENDERSTATETEXTURERASTER, raster);
        (*drawBadges)(work->enemyBadges[0].vertices, 4, 0, 1, 2);
        (*drawBadges)(work->enemyBadges[0].vertices, 4, 0, 2, 3);
        if ((work->analyze.flags & BSA_FLAG_ELIZABETH) || work->attackElement == ELEMENT_ALMIGHTY) {
            frame = bpTexGetFrame(analyzeAtlas, 0x3c);
        } else {
            frame = bpTexGetFrame(analyzeAtlas, work->attackElement + 0x16);
        }
        setSkills = &rwGlobals.device.setRenderState;
        raster = bpTexGetFrameRaster(frame);
        (*setSkills)(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderTriangle(work->attackElementIcon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->attackElementIcon.vertices, 4, 0, 2, 3);
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x23));
        (*setSkills)(rwRENDERSTATETEXTURERASTER, raster);
        for (i = 0; i < 8; i++) {
            RwIm2DVertex* leftVertices;
            leftVertices = work->skillLeft[i].top.vertices;
            RwIm2DRenderTriangle(leftVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(leftVertices, 4, 0, 2, 3);
            leftVertices = work->skillLeft[i].bottom.vertices;
            RwIm2DRenderTriangle(leftVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(leftVertices, 4, 0, 2, 3);
        }
        raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x25));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        for (i = 0; i < 8; i++) {
            RwIm2DVertex* rightVertices;
            rightVertices = work->skillRight[i].top.vertices;
            RwIm2DRenderTriangle(rightVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(rightVertices, 4, 0, 2, 3);
            rightVertices = work->skillRight[i].bottom.vertices;
            RwIm2DRenderTriangle(rightVertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(rightVertices, 4, 0, 2, 3);
        }
        if ((~work->analyze.flags & BSA_FLAG_HIDE_SKILLS) != 0) {
            for (i = 0; i < work->analyze.count; i++) {
                RwIm2DVertex* iconVertices;
                s16* iconFrame;
                iconFrame = &work->skillFrame[i];
                frame = bpTexGetFrame(
                    skillAtlas, *iconFrame);
                raster = bpTexGetFrameRaster(frame);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
                iconVertices = work->skillIcons[i].vertices;
                RwIm2DRenderTriangle(iconVertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(iconVertices, 4, 0, 2, 3);
            }
            for (i = 0; i < work->analyze.count; i++) {
                FrFontLineLayout **nameEntry;
                nameEntry = &work->analyze.entries[i];
                frFontDrawListEx(*nameEntry, 1, 0);
            }
        } else {
            for (i = 0; i < 8; i++) {
                raster = bpTexGetFrameRaster(bpTexGetFrame(analyzeAtlas, 0x32));
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
                vertices = work->skillsHidden[i].start.vertices;
                RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
                vertices = work->skillsHidden[i].text.vertices;
                RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
                vertices = work->skillsHidden[i].fill.vertices;
                RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
                vertices = work->skillsHidden[i].end.vertices;
                RwIm2DRenderTriangle(vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(vertices, 4, 0, 2, 3);
            }
        }
        break;
    }
}
#pragma pop

// FUN_00215770
void bsaMainReleaseAnalyzeText(BsaWork* work)
{
    FrFontLineLayout** entry;
    s32 i;

    if ((~work->analyze.flags & BSA_FLAG_ACTIVE) != 0)
        return;

    frFontListReleaseWhenFaded(work->analyze.resource);
    switch (work->analyze.state) {
    case 0:
        break;
    case 1:
        if ((~work->analyze.flags & BSA_FLAG_HIDE_SKILLS) != 0) {
            for (i = 0; i < work->analyze.count; i++) {
                entry = &work->analyze.entries[i];
                frFontListReleaseWhenFaded(*entry);
            }
        }
        break;
    }
}

/* Analyze atlas frame for the enemy Arcana.
 * Texture 2 wraps from frame 0x15 (Strength) to 0 (Hanged Man); 0x17 uses its own frame. */
// FUN_00215830
BpTexFrameData* bsaMainGetArcanaIconFrame(u32 arcana)
{
    void* table;
    u32 frame;

    table = bpResGetTexture(2);
    switch (arcana) {
    case 1: case ARCANA_MAGICIAN: case ARCANA_PRIESTESS: case ARCANA_EMPRESS: case ARCANA_EMPEROR: case ARCANA_HIEROPHANT: case ARCANA_LOVERS:
    case ARCANA_CHARIOT: case ARCANA_JUSTICE: case ARCANA_HERMIT: case ARCANA_FORTUNE: case ARCANA_STRENGTH: case ARCANA_HANGED_MAN: case ARCANA_DEATH:
    case ARCANA_TEMPERANCE: case ARCANA_DEVIL: case ARCANA_TOWER: case ARCANA_STAR: case ARCANA_MOON: case ARCANA_SUN:
    case ARCANA_JUDGMENT: case ARCANA_AEON:
        switch (arcana) {
        case 1:
            frame = 0xa;
            break;
        case ARCANA_MAGICIAN:
            frame = 0xb;
            break;
        case ARCANA_PRIESTESS:
            frame = 0xc;
            break;
        case ARCANA_EMPRESS:
            frame = 0xd;
            break;
        case ARCANA_EMPEROR:
            frame = 0xe;
            break;
        case ARCANA_HIEROPHANT:
            frame = 0xf;
            break;
        case ARCANA_LOVERS:
            frame = 0x10;
            break;
        case ARCANA_CHARIOT:
            frame = 0x11;
            break;
        case ARCANA_JUSTICE:
            frame = 0x12;
            break;
        case ARCANA_HERMIT:
            frame = 0x13;
            break;
        case ARCANA_FORTUNE:
            frame = 0x14;
            break;
        case ARCANA_STRENGTH:
            frame = 0x15;
            break;
        case ARCANA_HANGED_MAN:
            frame = 0;
            break;
        case ARCANA_DEATH:
            frame = 1;
            break;
        case ARCANA_TEMPERANCE:
            frame = 2;
            break;
        case ARCANA_DEVIL:
            frame = 3;
            break;
        case ARCANA_TOWER:
            frame = 4;
            break;
        case ARCANA_STAR:
            frame = 5;
            break;
        case ARCANA_MOON:
            frame = 6;
            break;
        case ARCANA_SUN:
            frame = 7;
            break;
        case ARCANA_JUDGMENT:
            frame = 8;
            break;
        case ARCANA_AEON:
            frame = 9;
            break;
        default:
            K_ASSERT(0, 0x76d);
            break;
        }
        return bpTexGetFrame(table, frame);
    case 0x17:
        return bpTexGetFrame(table, 0x3b);
    default:
        K_ASSERT(0, 0x778);
        return 0;
    }
}

// FUN_00215A30
u32 bsaMainIsActive(BsaWork* work)
{
    return work->analyze.flags & BSA_FLAG_ACTIVE;
}

// FUN_00215A40
u32 bsaMainIsTransitioning(BsaWork* work)
{
    return work->analyze.flags & BSA_FLAG_TRANSITION;
}

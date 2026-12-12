#include "rw/rwcore.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/br_panel.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/g_data.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "frFont.h"
#include "frFontIds.h"
#include "Main/Battle/Result/br_cardIds.h"



extern u8 datGetLevel(s16 pcId);
extern const char* datGetItemName(s16 id, s16 rank);
/* Keep the result panel's signed level declaration; bpIFontSetNumber formats it with %d. */
extern void bpIFontSetNumber(RwIm2DVertex (*quads)[4], s32 capacity, s32 value, s32 style);
extern void bpIFontLayoutNumber(RwIm2DVertex (*quads)[4], s32 capacity, s32 value, s32 font, const float* origin);
extern void* bpIFontGetTexture(s32 font);
extern int sprintf(char* buffer, const char* format, ...);
extern u32 strlen(const char* string);
extern f32 sqrtf(f32 value);
/* Retail +0x84/+0x114 materialize the state/quad callback-table addresses. */
extern void (*brPanelSetStateRaw)(u32 state, u32 value);
extern void (*brPanelSetQuadRaw)(u32* quad, u32 primitive, u32 offset, u32 first, u32 second);

static void brPanelSetDigitFrame(void* glyph, s32 digit, s32 style);




/* Initialise the reward panel work (gBrPanelWork).
 * BrPanelResultWork.flags = 0, entryCount = 0, creates the hero-name text handle (datPersonaGetGivenName(PC_HERO)),
 * initialises the panel quads and sets gBrPanelWork. */
// FUN_00234820
void brPanelInit(BrPanelResultWork* work)
{
    float rect[4];
    u8 color[4];

    work->flags = 0;
    work->entryCount = 0;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->panelHandle = frFontCreateTextList(datPersonaGetGivenName(PC_HERO), 1, 6, 0, NULL);
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    frFontSetListColor(work->panelHandle, 0xffffff);
    frFontSetListDepth(work->panelHandle, RwIm2DGetNearScreenZ() - bpTexGetDepth(0x28));
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    bpTexSetQuadRect(work->wipeSlots[3].vertices, rect);
    bpTexSetQuadDepth(work->wipeSlots[3].vertices, bpTexGetDepth(10));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0;
    bpTexSetQuadColor(work->wipeSlots[3].vertices, color);
    work->level = datGetLevel(PC_HERO) & 0xff;
    gBrPanelWork = work;
}

// FUN_00234960
void brPanelShutdown(void)
{
    BrPanelResultWork* work;
    s32 i;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    frFontListReleaseWhenFaded(work->panelHandle);
    for (i = 0; i < work->entryCount; i++) {
        BrPanelResultEntry* entry = &work->entries[i];
        frFontListReleaseWhenFaded(entry->fontHandle);
    }
    gBrPanelWork = NULL;
}

/* Fill the reward panel entries from the reward packet.
 * Takes the reward packet (flags, {type, id, value} triples, count, experience), creates per entry a quad and name
 * text and the number sprites (bpIFontSetNumber / brPanelSetNumber). */
// Provisional name: 'Rewards' = the result entries (EXP, money, items) of the reward panel from the {type,id,value} triples | runev1 run, still open: which element it draws (the ablation breaks the sequence)
// FUN_00234A00
void brPanelSetRewards(u32* params)
{
    s32 copyIndex;
    s32 animIndex;
    void* texture;
    s32 glyphIndex;
    s32 entryIndex;
    BrPanelResultEntry* entry;
    u32* source;
    BrPanelResultWork* work;
    void* digitTexture;
    FrFontLineLayout* handle;
    void* frame;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    work->flags &= ~4;
    work->flags &= ~8;
    if (params[0] & 1) {
        work->flags |= BR_PANEL_FLAG_EXP_BONUS;
    }
    work->value = params[0xb];
    work->slideMode = 0;
    work->entryCount = params[10];
    for (copyIndex = 0; copyIndex < (s32)params[10]; copyIndex++) {
        source = params + copyIndex * 3;
        entry = &work->entries[copyIndex];
        entry->type = source[1];
        entry->id = source[2];
        entry->value = (s32)source[3];
    }
    if (work->entryCount != 0) {
        work->flags |= BR_PANEL_FLAG_HAS_ITEMS;
    }
    K_ASSERT((~work->flags & 1) != 0, 0xf8);

    texture = brResGetTexture(0);
    digitTexture = brResGetTexture(1);
    bpTexSetQuadFrame(work->slots[0].vertices, bpTexGetFrame(texture, 0));
    bpTexSetQuadFrame(work->slots[1].vertices, bpTexGetFrame(texture, 5));
    bpTexSetQuadFrame(work->slots[2].vertices, bpTexGetFrame(texture, 3));
    bpIFontSetNumber(&work->levelGlyphs[0].vertices, 2, work->level, 1);
    for (animIndex = 0; animIndex < 2; animIndex++) {
        bpTexSetQuadDepth(work->levelGlyphs[animIndex].vertices,
                      bpTexGetDepth(0x28));
    }
    brPanelSetNumber(&work->valueGlyphs[0], 7, work->value, 0);
    for (animIndex = 0; animIndex < 7; animIndex++) {
        bpTexSetQuadDepth(work->valueGlyphs[animIndex].vertices,
                      bpTexGetDepth(0x28));
    }
    bpTexSetQuadFrame(work->labelSlot.vertices, bpTexGetFrame(texture, 2));
    bpTexSetQuadFrameMode(work->iconSlot.vertices, bpTexGetFrame(texture, 4), 1);

    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (entryIndex = 0;
         entryIndex < work->entryCount;
         entryIndex++) {
        entry = &work->entries[entryIndex];
        handle = frFontCreateTextList(
            datGetItemName((s16)entry->id, 0),
            1, 6, 0, 0);
        frFontSetListDepth(handle,
                      RwIm2DGetNearScreenZ() - bpTexGetDepth(0x28));
        entry->fontHandle = handle;
        bpTexSetQuadFrameMode(entry->slots[0].vertices, bpTexGetFrame(texture, 4), 1);
        frame = bpTexGetFrame(texture, 1);
        bpTexSetQuadFrame(entry->slots[1].vertices, frame);
        brPanelSetNumber(&entry->slots[2], 2, entry->value, 1);
        for (glyphIndex = 0; glyphIndex < 2; glyphIndex++) {
            bpTexSetQuadDepth((&entry->slots[2] + glyphIndex)->vertices,
                          bpTexGetDepth(0x28));
        }
        switch (entry->type) {
        case 0:
            frame = bpTexGetFrame(digitTexture, 0xa);
            break;
        case 1:
            frame = bpTexGetFrame(digitTexture, 0xb);
            break;
        }
        bpTexSetQuadFrame(entry->slots[4].vertices, frame);
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);

    bpTexSetQuadFrame(work->counterSlot.vertices, bpTexGetFrame(texture, 6));
    bpTexSetQuadDepth(work->counterSlot.vertices, bpTexGetDepth(0x1e));
    if (work->flags & BR_PANEL_FLAG_EXP_BONUS) {
        frame = bpTexGetFrame(texture, 0xa);
    } else {
        frame = bpTexGetFrame(texture, 8);
    }
    bpTexSetQuadFrame(work->slot1f60.vertices, frame);
    bpTexSetQuadDepth(work->slot1f60.vertices, bpTexGetDepth(0x1e));
    bpTexSetQuadFrame(work->slot1e60.vertices, bpTexGetFrame(texture, 9));
    bpTexSetQuadDepth(work->slot1e60.vertices, bpTexGetDepth(0x1e));
    bpTexSetQuadFrame(work->slot2160.vertices, bpTexGetFrame(texture, 7));
    bpTexSetQuadDepth(work->slot2160.vertices, bpTexGetDepth(0x1e));
    bpTexSetQuadFrame(work->slot2060.vertices, bpTexGetFrame(texture, 9));
    bpTexSetQuadDepth(work->slot2060.vertices, bpTexGetDepth(0x1e));
    brPanelUpdateLayout();
    work->flags |= BR_PANEL_FLAG_ACTIVE;
}

/* Per-flip update of the reward panel (slide and entries).
 * When flags & 1 advances the slide animation by slideMode and calls brPanelUpdateLayout. */
// FUN_00235010
void brPanelUpdate(void)
{
    BrPanelResultWork* work;
    u32 flags;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    flags = work->flags;
    if ((~flags & 1) != 0) {
        return;
    }
    switch (work->slideMode) {
    case 1:
        if ((s32)work->slideFrame < 10) {
            work->slideFrame++;
        } else {
            work->flags = flags & ~2;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if ((s32)work->slideFrame < 10) {
            work->slideFrame++;
        } else {
            work->flags = flags & ~2;
        }
        break;
    }
    brPanelUpdateLayout();
}

/* Draws the result panel: the wipe quads, the icon and value glyphs, one row per entry, the header slots and the slide-in or slide-out wipe.
 * The render state and triangle calls are the SDK macros: retail re-forms the device slot addresses per section (a lui/addiu pair
 * each time), which the compiler does by itself; twelve pointer locals to the rwGlobals slots left 22 edits (their colours). */
// FUN_002350f0
void brPanelDraw(void)
{
    void* flagFrame;
    void* entryFrame;
    s32 i;
    BrPanelResultWork* work;
    void* texture;
    BrPanelResultEntry* entry;
    BrPanelSlot* slot;
    BrPanelSlot* digitSlot;
    s32 k;
    void* digitTexture;
    s32 j;
    void* frame;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    if ((~work->flags & 1) != 0) {
        return;
    }
    texture = brResGetTexture(0);
    digitTexture = brResGetTexture(1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->wipeSlots[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->wipeSlots[3].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->wipeSlots[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->wipeSlots[0].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 4)));
    RwIm2DRenderTriangle(work->iconSlot.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->iconSlot.vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(digitTexture, 0xd)));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    for (i = 0; i < 7; i++) {
        slot = &work->valueGlyphs[i];
        RwIm2DRenderTriangle(slot->vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(slot->vertices, 4, 0, 2, 3);
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 2)));
    RwIm2DRenderTriangle(work->labelSlot.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->labelSlot.vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    for (j = 0; j < work->entryCount; j++) {
        entry = &work->entries[j];
        entryFrame = bpTexGetFrame(texture, 4);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(entryFrame));
        RwIm2DRenderTriangle(entry->slots[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(entry->slots[0].vertices, 4, 0, 2, 3);
        frFontSetFlagBits(FRFONT_GLYPH_KEEP_RENDER_STATE);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frFontDrawListEx(entry->fontHandle, 1, 0);
        frFontClearFlagBits(FRFONT_GLYPH_KEEP_RENDER_STATE);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 1)));
        RwIm2DRenderTriangle(entry->slots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(entry->slots[1].vertices, 4, 0, 2, 3);
        frame = bpTexGetFrame(digitTexture, 0);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        for (k = 0; k < 2; k++) {
            digitSlot = &entry->slots[2] + k;
            RwIm2DRenderTriangle(digitSlot->vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(digitSlot->vertices, 4, 0, 2, 3);
        }
        switch (entry->type) {
        case 0:
            frame = bpTexGetFrame(digitTexture, 0xa);
            break;
        case 1:
            frame = bpTexGetFrame(digitTexture, 0xb);
            break;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(entry->slots[4].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(entry->slots[4].vertices, 4, 0, 2, 3);
    }
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 0)));
    RwIm2DRenderTriangle(work->slots[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slots[0].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 5)));
    RwIm2DRenderTriangle(work->slots[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slots[1].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 3)));
    RwIm2DRenderTriangle(work->slots[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slots[2].vertices, 4, 0, 2, 3);
    frFontSetFlagBits(FRFONT_GLYPH_KEEP_RENDER_STATE);
    frFontDrawListEx(work->panelHandle, 1, 0);
    frFontClearFlagBits(FRFONT_GLYPH_KEEP_RENDER_STATE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetTexture(1));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwIm2DRenderTriangle(work->levelGlyphs[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->levelGlyphs[0].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->levelGlyphs[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->levelGlyphs[1].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->wipeSlots[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->wipeSlots[2].vertices, 4, 0, 2, 3);
    switch (work->slideMode) {
    case 1:
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwIm2DRenderTriangle(work->wipeSlots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->wipeSlots[1].vertices, 4, 0, 2, 3);
        break;
    case BR_PANEL_SLIDE_OUT:
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwIm2DRenderTriangle(work->wipeSlots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->wipeSlots[1].vertices, 4, 0, 2, 3);
        break;
    }
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 6)));
    RwIm2DRenderTriangle(work->counterSlot.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->counterSlot.vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 9)));
    RwIm2DRenderTriangle(work->slot1e60.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot1e60.vertices, 4, 0, 2, 3);
    if ((work->flags & BR_PANEL_FLAG_EXP_BONUS) != 0) {
        frame = bpTexGetFrame(texture, 0xa);
    } else {
        frame = bpTexGetFrame(texture, 8);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(work->slot1f60.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot1f60.vertices, 4, 0, 2, 3);
    if ((work->flags & BR_PANEL_FLAG_HAS_ITEMS) != 0) {
        flagFrame = bpTexGetFrame(texture, 7);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(flagFrame));
        RwIm2DRenderTriangle(work->slot2160.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot2160.vertices, 4, 0, 2, 3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(texture, 9)));
        RwIm2DRenderTriangle(work->slot2060.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot2060.vertices, 4, 0, 2, 3);
    }
}

// FUN_00235f30
void brPanelSetNumber(BrPanelSlot* glyphs, s32 capacity, s32 value, s32 style)
{
    BrPanelSlot* slots;
    char digits[0x100];
    s32 i;
    s32 length;

    slots = glyphs;
    sprintf(digits, "%d", value);
    length = (s32)strlen(digits);
    K_ASSERT(capacity >= length, 0x26d);
    for (i = 0; i < length; i++) {
        brPanelSetDigitFrame(&slots[i], digits[i] - '0', style);
    }
}

/* Lay out the digit quads of a reward number.
 * sprintf('%d'), lays the digit quads from origin with a 15 px advance. */
// FUN_00235ff0
void brPanelLayoutNumber(BrPanelSlot* glyphs, s32 capacity, s32 value, s32 style, const float* origin)
{
    float rect[4];
    char digits[0x100];
    void* texture;
    BpTexFrameData* frame;
    s32 i;
    s32 length;

    sprintf(digits, "%d", value);
    length = (s32)strlen(digits);
    K_ASSERT(capacity >= length, 0x281);
    texture = brResGetTexture(1);
    for (i = 0; i < length; i++) {
        s32 digit = digits[length - 1 - i] - '0';

        s32 advance;

        switch (style) {
        case 0:
            frame = bpTexGetFrame(texture, digit + 0xd);
            advance = 0x17;
            break;
        case 1:
            frame = bpTexGetFrame(texture, digit);
            advance = 0x10;
            break;
        }
        rect[0] = origin[0] + (float)(advance * i);
        rect[1] = origin[1];
        rect[2] = (float)frame->width;
        rect[3] = (float)frame->height;
        bpTexSetQuadRect(glyphs[i].vertices, rect);
    }
    for (; length < capacity; length++) {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(glyphs[length].vertices, rect);
    }
}

// Provisional name: static helper of brPanelSetNumber (frame digit + 0xd or digit by style) | runev1 run, still open: both digit styles were not in the shots
// FUN_002361d0
static void brPanelSetDigitFrame(void* glyph, s32 digit, s32 style)
{
    void* texture;
    void* frame;

    texture = brResGetTexture(1);
    switch (style) {
    case 0:
        frame = bpTexGetFrame(texture, digit + 0xd);
        break;
    case 1:
        frame = bpTexGetFrame(texture, digit);
        break;
    }
    bpTexSetQuadFrame(glyph, frame);
}

// FUN_00236280
void brPanelStartSlideIn(void)
{
    BrPanelResultWork* work;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    work->slideFrame = 0;
    work->slideMode = 1;
    work->flags |= BR_PANEL_FLAG_SLIDING;
}

// FUN_002362e0
void brPanelStartSlideOut(void)
{
    BrPanelResultWork* work;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    work->slideFrame = 0;
    work->slideMode = 2;
    work->flags |= BR_PANEL_FLAG_SLIDING;
}

// Provisional name: returns flags & 2, set by both slide starters and cleared when the 10-frame slide ends
// FUN_00236340
u32 brPanelIsSliding(void)
{
    K_ASSERT(gBrPanelWork != NULL, 0x99);
    return gBrPanelWork->flags & BR_PANEL_FLAG_SLIDING;
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* measured: brPanelUpdateLayout nd 7548 -> 7: opt_loop_invariants hoists the 255.0f * alpha product ahead of the digit loop, opt_lifetimes renames the loop-variable webs so the saved registers come out s0 texture, s1 row/glyph, s2 entry, s3 work, s4 index, s5 frame, s6 digit texture; retained */
// FUN_00236390
void brPanelUpdateLayout(void)
{
    // The wedge square roots are the RenderWare rwSqrt macro (rwplcore.h): the asm result is coloured after the step fraction, as in retail (libm sqrtf exchanges the two,
    // 4 words); the function-level sqrtTwo, read uninitialised in the else arms, stays the libm call (retail $f24 / c1 0x604, measured).
    // The `alpha = 1.0f;` in the slideFrame < 2 arm of the first switch is the arm retail's stub block at 0x002364a4 implies; see the note at the arm.

    BrPanelResultEntry* entry;
    void* digitTexture;
    s32 j;
    BpTexFrameData* frame;
    s32 elapsed;
    BrPanelResultWork* work;
    u8 color[4];
    f32 rect[8];
    char digitsLeft[0x100];
    char digitsRight[0x100];
    f32 offset;
    f32 alpha;
    f32 rowFade;
    f32 sqrtTwo;
    f32 counterX;
    f32 counterY;
    f32 left;
    f32 width;
    f32 step;
    s32 row;
    void* texture;
    s32 k;
    s32 i;

    K_ASSERT(gBrPanelWork != NULL, 0x99);
    work = gBrPanelWork;
    sqrtTwo = sqrtf(2.0f);
    texture = brResGetTexture(0);
    digitTexture = brResGetTexture(1);
    frame = bpTexGetFrame(texture, 0);
    switch (work->slideMode) {
    case 0:
        offset = 0.0f;
        alpha = 0.0f;
        break;
    case 1:
        offset = (f32)frame->width;
        alpha = 1.0f;
        /* Retail keeps this arm as its own block: 0x0023649c `beqz $at, 0x002364ac` skips a stub whose only instruction is `b 0x00236568` (0x002364a4).
         * An empty arm folds to one inverted slti/bnez (measured: an empty arm, a `break`, a nested if and a ternary chain, nd 16-34), so the arm held the store of 1.0f that alpha
         * already has (set above); the compiler drops it after building the blocks. */
        if (work->slideFrame < 2) {
            alpha = 1.0f;
        } else if (work->slideFrame < 8) {
            offset = (1.0f - ((f32)(work->slideFrame - 2) / 6.0f)) * (f32)frame->width;
        } else {
            offset = 0.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        offset = (f32)(frame->width / 2);
        if (work->slideFrame < 10) {
            step = (f32)work->slideFrame / 10.0f;
            offset = step * (f32)(frame->width / 2);
            alpha = 1.0f - step;
        } else {
            alpha = 0.0f;
        }
        break;
    }
    frame = bpTexGetFrame(texture, 0);
    rect[0] = 381 + offset;
    rect[1] = 55.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slots[0].vertices, rect);
    bpTexSetQuadDepth(work->slots[0].vertices, bpTexGetDepth(0x28));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slots[0].vertices, color);

    switch (work->slideMode) {
    case 0:
        offset = 0.0f;
        alpha = 0.0f;
        break;
    case 1:
        if (work->slideFrame < 3) {
            offset = 100.0f;
            alpha = 0.0f;
        } else if (work->slideFrame < 9) {
            alpha = (f32)(work->slideFrame - 3) / 6.0f;
            offset = 1.0f - alpha;
            offset *= 100.0f;
        } else {
            offset = 0.0f;
            alpha = 1.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if (work->slideFrame < 0) {
            offset = 0.0f;
            alpha = 1.0f;
        } else if (work->slideFrame < 10) {
            step = (f32)work->slideFrame / 10.0f;
            offset = step;
            offset *= 100.0f;
            alpha = 1.0f - step;
        } else {
            offset = 100.0f;
            alpha = 0.0f;
        }
        break;
    }
    frame = bpTexGetFrame(texture, 5);
    rect[0] = 397 + offset;
    rect[1] = 342.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slots[1].vertices, rect);
    bpTexSetQuadDepth(work->slots[1].vertices, bpTexGetDepth(0x28));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slots[1].vertices, color);

    switch (work->slideMode) {
    case 0:
        offset = 0.0f;
        alpha = 0.0f;
        break;
    case 1:
        if (work->slideFrame < 4) {
            offset = 50.0f;
            alpha = 0.0f;
        } else if (work->slideFrame < 10) {
            alpha = (f32)(work->slideFrame - 4) / 6.0f;
            offset = 1.0f - alpha;
            offset *= 50.0f;
        } else {
            offset = 0.0f;
            alpha = 1.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if (work->slideFrame < 0) {
            offset = 0.0f;
            alpha = 1.0f;
        } else if (work->slideFrame < 10) {
            step = (f32)work->slideFrame / 10.0f;
            offset = step;
            offset *= 40.0f;
            alpha = 1.0f - step;
        } else {
            offset = 40.0f;
            alpha = 0.0f;
        }
        break;
    }
    frame = bpTexGetFrame(texture, 3);
    rect[0] = 413 + offset;
    rect[1] = 372.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slots[2].vertices, rect);
    bpTexSetQuadDepth(work->slots[2].vertices, bpTexGetDepth(0x28));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slots[2].vertices, color);

    K_ASSERT(work->level >= 1 && work->level <= 99, 0x3bd);
    if (work->level >= 10) {
        rect[0] = 465 + offset;
        rect[1] = 372.0f;
    } else {
        rect[0] = 473 + offset;
        rect[1] = 372.0f;
    }
    bpIFontLayoutNumber(&work->levelGlyphs[0].vertices, 2, work->level, 1, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    for (j = 0; j < 2; j++) {
        bpTexSetQuadColor(work->levelGlyphs[j].vertices, color);
    }

    switch (work->slideMode) {
    case 0:
        offset = 0.0f;
        alpha = 0.0f;
        break;
    case 1:
        if (work->slideFrame < 5) {
            offset = 40.0f;
            alpha = 0.0f;
        } else if (work->slideFrame < 11) {
            alpha = (f32)(work->slideFrame - 5) / 6.0f;
            offset = 1.0f - alpha;
            offset *= 40.0f;
        } else {
            offset = 0.0f;
            alpha = 1.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if (work->slideFrame < 0) {
            offset = 0.0f;
            alpha = 1.0f;
        } else if (work->slideFrame < 10) {
            step = (f32)work->slideFrame / 10.0f;
            offset = step;
            offset *= 40.0f;
            alpha = 1.0f - step;
        } else {
            offset = 40.0f;
            alpha = 0.0f;
        }
        break;
    }
    if (datGetScenarioMode() != 0) {
        frFontSetLinePosition(work->panelHandle, (s32)(477 + offset) * 0x10, 0xc28);
    } else {
        frFontSetLinePosition(work->panelHandle, (s32)(427 + offset) * 0x10, 0xc28);
    }
    frFontSetListColor(work->panelHandle, (u8)(255.0f * alpha) | ~0xff);

    switch (work->slideMode) {
    case 0:
        offset = 0.0f;
        alpha = 0.0f;
        break;
    case 1:
        if (work->slideFrame < 2) {
            offset = -40.0f;
            alpha = 0.0f;
        } else if (work->slideFrame < 7) {
            alpha = (f32)(work->slideFrame - 2) / 5.0f;
            offset = 1.0f - alpha;
            offset *= -40.0f;
        } else {
            offset = 0.0f;
            alpha = 1.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        offset = 0.0f;
        if (work->slideFrame < 10) {
            alpha = 1.0f - ((f32)work->slideFrame / 10.0f);
        } else {
            alpha = 0.0f;
        }
        break;
    }
    frame = bpTexGetFrame(texture, 2);
    sprintf(digitsLeft, "%d", work->value);
    left = (f32)((s32)strlen(digitsLeft) * 0x17);
    left += 5.0f;
    left += (f32)frame->width;
    left = 304.0f - left / 2.0f;
    rect[0] = left + offset;
    rect[1] = 154.0f;
    brPanelLayoutNumber(&work->valueGlyphs[0], 7, work->value, 0, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    for (j = 0; j < 7; j++) {
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(work->valueGlyphs[j].vertices, color);
    }
    sprintf(digitsRight, "%d", work->value);
    width = (f32)((s32)strlen(digitsRight) * 0x17);
    frame = bpTexGetFrame(texture, 2);
    rect[0] = offset + (5.0f + (left + width));
    rect[1] = 158.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->labelSlot.vertices, rect);
    bpTexSetQuadDepth(work->labelSlot.vertices, bpTexGetDepth(0x28));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->labelSlot.vertices, color);

    switch (work->slideMode) {
    case 0:
        offset = 0.0f;
        alpha = 0.0f;
        break;
    case 1:
        alpha = 1.0f;
        if (work->slideFrame < 0) {
            offset = 0.0f;
        } else if (work->slideFrame < 2) {
            offset = (f32)work->slideFrame / 2.0f;
        } else {
            offset = 1.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        alpha = 1.0f - ((f32)work->slideFrame / 10.0f);
        offset = 1.0f;
        break;
    }
    frame = bpTexGetFrame(texture, 4);
    rect[0] = 0.0f;
    rect[1] = 169.0f;
    rect[2] = 640.0f * offset;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->iconSlot.vertices, rect);
    bpTexSetQuadDepth(work->iconSlot.vertices, bpTexGetDepth(0x28));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->iconSlot.vertices, color);

    for (i = 0; i < work->entryCount; i++) {
        entry = &work->entries[i];
        switch (work->slideMode) {
        case 0:
            offset = 0.0f;
            alpha = 0.0f;
            rowFade = 1.0f;
            break;
        case 1:
            elapsed = work->slideFrame - (i + 4);
            if (elapsed <= 0) {
                offset = -40.0f;
                alpha = 0.0f;
            } else if (elapsed < 4) {
                alpha = (f32)(elapsed - 1) / 3.0f;
                offset = 1.0f - alpha;
                offset *= -40.0f;
            } else {
                offset = 0.0f;
                alpha = 1.0f;
            }
            if (elapsed < 0) {
                rowFade = 0.0f;
            } else if (elapsed < 2) {
                rowFade = (f32)elapsed / 2.0f;
            } else {
                rowFade = 1.0f;
            }
            break;
        case BR_PANEL_SLIDE_OUT:
            rowFade = 1.0f;
            offset = 0.0f;
            if (work->slideFrame < 10) {
                alpha = 1.0f - ((f32)work->slideFrame / 10.0f);
            } else {
                alpha = 0.0f;
            }
            break;
        }
        row = i * 0x1e;
        frFontSetLinePosition(entry->fontHandle, (s32)(offset + (f32)(0xae - row)) * 0x10, (row + 0xd2) * 8);
        frFontSetListColor(entry->fontHandle, (u8)(255.0f * alpha) | ~0xff);
        frame = bpTexGetFrame(texture, 4);
        rect[0] = 0.0f;
        rect[1] = 0.0f + 233.0f + 30.0f * (f32)i;
        rect[2] = 640.0f * rowFade;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(entry->slots[0].vertices, rect);
        bpTexSetQuadDepth(entry->slots[0].vertices, bpTexGetDepth(0x28));
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(entry->slots[0].vertices, color);
        frame = bpTexGetFrame(texture, 1);
        rect[0] = offset + (373 - (f32)row);
        rect[1] = 221.0f + (f32)row;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(entry->slots[1].vertices, rect);
        bpTexSetQuadDepth(entry->slots[1].vertices, bpTexGetDepth(0x28));
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(entry->slots[1].vertices, color);
        if (entry->value >= 10) {
            rect[0] = offset + (393 - (f32)row);
        } else {
            rect[0] = offset + (401 - (f32)row);
        }
        rect[1] = 221.0f + (f32)row;
        brPanelLayoutNumber(&entry->slots[2], 2, entry->value, 1, rect);
        for (k = 0; k < 2; k++) {
            bpTexSetQuadColor((&entry->slots[2])[k].vertices, color);
        }
        switch (entry->type) {
        case 0:
            frame = bpTexGetFrame(digitTexture, 0xa);
            break;
        case 1:
            frame = bpTexGetFrame(digitTexture, 0xb);
            break;
        }
        rect[0] = offset + (142.0f - (f32)(i * 0x1e));
        rect[1] = 205.0f + (f32)(i * 0x1e);
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(entry->slots[4].vertices, rect);
        bpTexSetQuadDepth(entry->slots[4].vertices, bpTexGetDepth(0x28));
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(entry->slots[4].vertices, color);
    }

    frame = bpTexGetFrame(texture, 6);
    switch (work->slideMode) {
    case 0:
        alpha = 0.0f;
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        break;
    case 1:
        alpha = 1.0f;
        if (work->slideFrame < 5) {
            step = (f32)work->slideFrame / 5.0f;
            left = -12.0f + (f32)frame->height;
            width = 21.0f + left;
            offset = -12.0f - left;
            rect[0] = 0.0f + width + step * (21.0f - width);
            rect[1] = 0.0f + offset + step * (-12.0f - offset);
        } else {
            rect[0] = 21.0f;
            rect[1] = -12.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if (work->slideFrame < 3) {
            step = (f32)work->slideFrame / 3.0f;
            offset = step;
            offset *= 100.0f;
            rect[0] = 21.0f + offset;
            rect[1] = -12.0f + offset;
            alpha = 1.0f - step;
        } else {
            rect[0] = 121.0f;
            rect[1] = 88.0f;
            alpha = 0.0f;
        }
        break;
    }
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->counterSlot.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->counterSlot.vertices, color);

    frame = bpTexGetFrame(texture, 7);
    switch (work->slideMode) {
    case 0:
        alpha = 0.0f;
        counterX = 0.0f;
        counterY = 0.0f;
        break;
    case 1:
        step = 260.0f + (f32)frame->height;
        alpha = 1.0f;
        if (work->slideFrame < 3) {
            counterX = step;
            counterY = -step;
        } else if (work->slideFrame < 6) {
            offset = 1.0f - ((f32)(work->slideFrame - 3) / 3.0f);
            counterX = offset * step;
            counterY = offset * -step;
        } else {
            counterX = 0.0f;
            counterY = 0.0f;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if (work->slideFrame < 3) {
            offset = (f32)work->slideFrame / 3.0f;
            counterX = 100.0f * offset;
            counterY = counterX;
            alpha = 1.0f - offset;
        } else {
            counterX = 100.0f;
            counterY = 100.0f;
            alpha = 0.0f;
        }
        break;
    }
    if (work->flags & BR_PANEL_FLAG_EXP_BONUS) {
        frame = bpTexGetFrame(texture, 0xa);
        rect[0] = 141.0f + counterX;
        rect[1] = 1.0f + counterY;
    } else {
        frame = bpTexGetFrame(texture, 8);
        rect[0] = 158.0f + counterX;
        rect[1] = 44.0f + counterY;
    }
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot1f60.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slot1f60.vertices, color);
    frame = bpTexGetFrame(texture, 9);
    rect[0] = 132.0f + counterX;
    rect[1] = 136.0f + counterY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot1e60.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slot1e60.vertices, color);
    frame = bpTexGetFrame(texture, 7);
    rect[0] = 34.0f + counterX;
    rect[1] = 180.0f + counterY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot2160.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slot2160.vertices, color);
    frame = bpTexGetFrame(texture, 9);
    rect[0] = 8.0f + counterX;
    rect[1] = 260.0f + counterY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot2060.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->slot2060.vertices, color);

    switch (work->slideMode) {
    case 0:
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        rect[4] = 0.0f;
        rect[5] = 0.0f;
        rect[6] = 0.0f;
        rect[7] = 0.0f;
        break;
    case 1:
        if (work->slideFrame < 8) {
            f32 root;

            rwSqrt(&root, 2.0f);

            rect[0] = 320.0f;
            rect[1] = -(640.0f / root) / root;
            rect[2] = -(448.0f / root) / root;
            rect[3] = 224.0f;
            step = (1088.0f * ((f32)work->slideFrame / 8.0f)) / root;
            rect[4] = rect[2] + step;
            rect[5] = 224.0f + step;
            rect[6] = 320.0f + step;
            rect[7] = rect[1] + step;
        } else {
            rect[0] = 320.0f;
            rect[1] = -(640.0f / sqrtTwo) / sqrtTwo;
            rect[2] = -(448.0f / sqrtTwo) / sqrtTwo;
            rect[3] = 224.0f;
            step = 1088.0f / sqrtTwo;
            rect[4] = rect[2] + step;
            rect[5] = 224.0f + step;
            rect[6] = 320.0f + step;
            rect[7] = rect[1] + step;
        }
        break;
    case BR_PANEL_SLIDE_OUT:
        if (work->slideFrame < 10) {
            f32 root;

            step = (f32)work->slideFrame / 10.0f;
            rwSqrt(&root, 2.0f);
            rect[4] = 864.0f;
            rect[5] = 224.0f;
            rect[6] = 320.0f;
            rect[7] = 768.0f;
            offset = (1.0f - step) * (544.0f - (350.0f - 172.5f * root) / root);
            rect[0] = 320.0f - offset;
            rect[1] = 768.0f - offset;
            rect[2] = 864.0f - offset;
            rect[3] = 224.0f - offset;
        } else {
            step = (1088.0f / sqrtTwo) / sqrtTwo;
            rect[4] = 320.0f + step;
            rect[5] = step + (-(640.0f / sqrtTwo) / sqrtTwo);
            rect[6] = step + (-(448.0f / sqrtTwo) / sqrtTwo);
            rect[7] = 224.0f + step;
            rect[0] = rect[6];
            rect[1] = rect[7];
            rect[2] = rect[4];
            rect[3] = rect[5];
        }
        break;
    }
    bpTexSetQuadCorners(work->wipeSlots[0].vertices, rect);
    bpTexSetQuadDepth(work->wipeSlots[0].vertices, bpTexGetDepth(0x32));
    color[0] = 0x0e;
    color[1] = 0x8b;
    color[2] = 0xec;
    color[3] = 0xff;
    bpTexSetQuadColor(work->wipeSlots[0].vertices, color);

    switch (work->slideMode) {
    case 0:
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        rect[4] = 0.0f;
        rect[5] = 0.0f;
        rect[6] = 0.0f;
        rect[7] = 0.0f;
        break;
    case 1: {
        f32 root;

        rwSqrt(&root, 2.0f);

        rect[0] = 320.0f;
        rect[1] = -(640.0f / root) / root;
        rect[2] = -(448.0f / root) / root;
        rect[3] = 224.0f;
        step = ((f32)283 / root) / root;
        rect[4] = rect[2] + step;
        rect[5] = 224.0f + step;
        rect[6] = 320.0f + step;
        rect[7] = rect[1] + step;
        alpha = 1.0f;
        break;
    }
    case BR_PANEL_SLIDE_OUT: {
        f32 root;

        rwSqrt(&root, 2.0f);

        if (work->slideFrame < 10) {
            offset = (f32)work->slideFrame / 10.0f;
            alpha = 1.0f - offset;
            offset = offset * (544.0f - ((350.0f / root - 172.5f) / root));
            step = 40.0f / root;
            rect[0] = (320.0f - step) + offset;
            rect[1] = (-320.0f - step) + offset;
            rect[2] = (-224.0f - step) + offset;
            rect[3] = (224.0f - step) + offset;
            step = (40.0f + ((f32)283 / root)) / root;
            rect[4] = rect[2] + step;
            rect[5] = rect[3] + step;
            rect[6] = rect[0] + step;
            rect[7] = rect[1] + step;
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
    }
    bpTexSetQuadCorners(work->wipeSlots[1].vertices, rect);
    bpTexSetQuadDepth(work->wipeSlots[1].vertices, bpTexGetDepth(0x23));
    color[0] = 0x04;
    color[1] = 0x29;
    color[2] = 0x46;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->wipeSlots[1].vertices, color);

    switch (work->slideMode) {
    case 0:
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        rect[4] = 0.0f;
        rect[5] = 0.0f;
        rect[6] = 0.0f;
        rect[7] = 0.0f;
        break;
    case 1: {
        f32 root;

        rwSqrt(&root, 2.0f);

        rect[0] = 320.0f;
        rect[1] = -320.0f;
        rect[2] = -224.0f;
        rect[3] = 224.0f;
        step = (350.0f / root) / root;
        rect[4] = -224.0f + step;
        rect[5] = 224.0f + step;
        rect[6] = 320.0f + step;
        rect[7] = -320.0f + step;
        break;
    }
    case BR_PANEL_SLIDE_OUT: {
        f32 root;

        offset = (f32)work->slideFrame / 10.0f;
        rwSqrt(&root, 2.0f);
        step = 350.0f / root;
        left = (step - 172.5f) / root;
        offset = offset * (544.0f - left);
        rect[0] = 320.0f + left + offset;
        rect[1] = -320.0f + left + offset;
        rect[2] = -224.0f + left + offset;
        rect[3] = 224.0f + left + offset;
        width = step / root;
        rect[4] = -224.0f + width + offset;
        rect[5] = 224.0f + width + offset;
        rect[6] = 320.0f + width + offset;
        rect[7] = -320.0f + width + offset;
        break;
    }
    }
    bpTexSetQuadCorners(work->wipeSlots[2].vertices, rect);
    bpTexSetQuadDepth(work->wipeSlots[2].vertices, bpTexGetDepth(0x23));
    color[0] = 0x4f;
    color[1] = 0xa4;
    color[2] = 0xff;
    color[3] = 0xff;
    bpTexSetQuadColor(work->wipeSlots[2].vertices, color);
}
#pragma pop

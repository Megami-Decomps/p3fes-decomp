#include "Kernel/Kwln/kwlnTask.h"
#include "nmMesWindowRecord.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Social/sfl_psel.h"
#include "frFont.h"
#include "Main/Social/sfl_res.h"
#include "h_pad.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "rw/rwcore.h"
#include "Main/Battle/Result/bp_ifont.h"
#include "h_snd.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/Social/sfl_psel2.h"
#include "Main/Social/sfl_persona.h"
#include "nmCmdList.h"
#include "libc.h"
#include "pcId.h"
#include "frFontIds.h"
#include "GameIds/arcanaIds.h"
#include "Main/Social/sfl_ids.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Main/Battle/Cmd/bp_list.h"

static SflPselWork* sSflPsel; // 007ce2f8
extern char sSflPselNumberFormat[4]; /* "%d"; sized so it is gp-relative small data, as in retail */
extern void frFontSetListColor(FrFontLineLayout* line, u32 color);




static inline void sflPselSetColor(u8* color, u8 red, u8 green, u8 blue, f32 alpha)
{
    color[0] = red;
    color[1] = green;
    color[2] = blue;
    color[3] = (u8)(alpha * 255.0f);
}
















// FUN_00215A50
void sflPselInit(SflPselWork* work)
{
    if (sSflPsel != NULL)
    {
        K_ASSERT(0, 0xd1);
    }
    work->flags = 0;
    work->entryCount = 0;
    sSflPsel = work;
}

// FUN_00215AA0
void sflPselShutdown(void)
{
    K_ASSERT(sSflPsel != NULL, 0xcb);
    if ((sSflPsel->flags & SFL_PSEL_OPEN) != 0)
    {
        sflPselClose();
    }
    sSflPsel = NULL;
}

extern DatPersonaWork* datPersonaGetHeroPersonaById(u16 personaId);

/* Opens the persona selection list: collects the hero's personas except the one equipped, fills each entry's level and arcana,
 * sets up the header/footer/count/scroll-bar sprites and the cursor, and builds the panels. */
/* measured: opt_lifetimes off 13 edits -> on 0 (the four loops keep their own counter registers). */
#pragma push
#pragma opt_lifetimes on
/* Opens the persona selection list used when the persona stock is full. */
// FUN_00215B00
void sflPselOpen(void)
{
    SflPselWork* work;
    DatPersonaWork* equipped;
    s32 heroPersonaCount;
    s32 i;
    s32 count;
    void* sprite;
    void* frame;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    sprite = sflResGetPersonaChangeSprite();
    equipped = datPersonaGetByPcId(PC_HERO);
    heroPersonaCount = datPersonaCountHeroPersonas();
    work->totalPersonaCount = datPersonaGetHeroStockCapacity();
    count = work->entryCount;
    for (i = 0; i < heroPersonaCount; i++) {
        SflPselEntry* entry = &work->entries[count];
        DatPersonaWork* persona;

        persona = datPersonaGetHeroPersona(i);
        entry->flags = 0;
        entry->id = persona->id;
        if (persona->id != equipped->id) {
            count++;
        }
    }
    work->entryCount = count;
    work->listAlpha = 1.0f;
    if (work->entryCount > 8) {
        work->visibleCount = 8;
    } else {
        work->visibleCount = work->entryCount;
    }
    for (i = 0; i < work->entryCount; i++) {
        u32* slot = &work->orderIndices[i];
        *slot = i;
    }
    work->activeCount = work->entryCount;
    for (i = 0; i < work->entryCount; i++) {
        SflPselEntry* entry = &work->entries[i];

        if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0) {
            const DatPersonaTableEntry* row = &gPersonaTable[entry->id];
            entry->level = row->baseLevel;
        } else {
            entry->level = datPersonaGetHeroPersonaById(entry->id)->level;
        }
        entry->arcana = datPersonaGetArcana(entry->id);
    }
    bpTexSetQuadFrame(work->header[0].vertices, bpTexGetFrame(sprite, 0x31));
    bpTexSetQuadDepth(work->header[0].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(work->header[1].vertices, bpTexGetFrame(sprite, 0x32));
    bpTexSetQuadDepth(work->header[1].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(work->footer[0].vertices, bpTexGetFrame(sprite, 0x38));
    bpTexSetQuadDepth(work->footer[0].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(work->footer[1].vertices, bpTexGetFrame(sprite, 0x39));
    bpTexSetQuadDepth(work->footer[1].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(work->countFrame.vertices, bpTexGetFrame(sprite, 0x33));
    bpTexSetQuadDepth(work->countFrame.vertices, bpTexGetDepth(0x28));
    work->cursor.flags = 0;
    work->cursor.selected = 0;
    work->cursor.scroll = 0;
    work->cursor.shown = work->visibleCount;
    work->cursor.total = work->entryCount;
    work->cursor.flags |= BPLIST_FLAG_SOUND;
    for (i = 0; i < 8; i++) {
        BpListSound* sound = &work->cursor.sounds[i];
        sound->bank = 0;
        sound->cue = 0;
        sound->variant = 0;
    }
    work->cursor.sounds[0].pan = 0;
    work->cursor.sounds[1].pan = 0;
    work->cursor.sounds[2].pan = 0;
    work->cursor.sounds[3].pan = 0;
    work->cursor.sounds[5].pan = 0;
    work->cursor.sounds[4].pan = 0;
    work->cursor.sounds[7].pan = 0;
    work->cursor.sounds[6].pan = 0;
    sflPselCreateRowTexts();
    sflPselRefreshRows();
    sflPselOverlayOpen();
    sflPselStartListFadeIn();
    bpTexSetQuadFrame(work->scrollBarThumb.vertices, bpTexGetFrame(sprite, 0x1d));
    bpTexSetQuadDepth(work->scrollBarThumb.vertices, bpTexGetDepth(0x28));
    frame = bpTexGetFrame(sprite, 0x1e);
    bpTexSetQuadFrame(work->scrollBarTop.vertices, frame);
    bpTexSetQuadDepth(work->scrollBarTop.vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrameMode(work->scrollBarMid.vertices, frame, 2);
    bpTexSetQuadDepth(work->scrollBarMid.vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(work->scrollBarBottom.vertices, bpTexGetFrame(sprite, 0x1f));
    bpTexSetQuadDepth(work->scrollBarBottom.vertices, bpTexGetDepth(0x28));
    work->state = 0;
    work->subState = 0;
    work->flags |= SFL_PSEL_RUNNING;
    work->flags |= SFL_PSEL_OPEN;
}
#pragma pop

/* Persona list update: the list and preview fades, then the selection, confirmation and message-window states. */
// FUN_00215FC0
void sflPselUpdate(void)
{
    SflPselWork* work;
    SflPselEntry* entry;
    s32 refreshMask;
    s32 i;
    s32 previous;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    sflPselAdvanceOpenFrames();
    if ((~work->flags & 1) == 0) {
        if ((work->flags & SFL_PSEL_LIST_FADING) != 0) {
            switch (work->fadeDir) {
            case 0:
                work->fadeFrame++;
                if (work->fadeFrame == 6) {
                    work->flags &= ~4;
                }
                work->listAlpha = 1.0f - (f32)work->fadeFrame / 6.0f;
                break;
            case 1:
                work->fadeFrame++;
                if (work->fadeFrame == 6) {
                    work->flags &= ~4;
                }
                work->listAlpha = (f32)work->fadeFrame / 6.0f;
                break;
            }
        }
        if ((work->flags & SFL_PSEL_PREVIEW_FADING) != 0) {
            switch (work->previewFadeDir) {
            case 0:
                work->previewFadeFrame++;
                if (work->previewFadeFrame == 3) {
                    sflPselReleasePreview();
                    work->flags &= ~0x10;
                }
                work->previewAlpha = 1.0f - (f32)work->previewFadeFrame / 3.0f;
                break;
            case 1:
                work->previewFadeFrame++;
                if (work->previewFadeFrame == 3) {
                    work->flags &= ~0x10;
                }
                work->previewAlpha = (f32)work->previewFadeFrame / 3.0f;
                break;
            }
        }
        refreshMask = 0;
        switch (work->state) {
        case 0:
            switch (work->subState) {
            case SFL_PSEL_SUB_RETURN_DELAY:
                work->subState++;
                break;
            case SFL_PSEL_SUB_RETURN_RESET:
                work->subState = 0;
                break;
            case 0:
                if ((work->flags & SFL_PSEL_PREVIEW_FADING) == 0) {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) != 0) {
                        sflPselConfirmEntry();
                        break;
                    }
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_SQUARE) != 0) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                        entry = &work->entries[work->orderIndices[work->cursor.selected]];
                        sflPersonaLoad(entry->id);
                        work->subState = 1;
                        break;
                    }
                }
                work->cursor.flags &= ~1;
                bpListUpdate(&work->cursor);
                if ((work->cursor.flags & BPLIST_FLAG_SELECTION_CHANGED) != 0) {
                    refreshMask |= SFL_PSEL_REFRESH_TEXT_AND_ROWS;
                }
                break;
            case 1:
                if (sflPersonaIsLoading() == 0 && sflPersonaIsTransitioning() == 0) {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) != 0) {
                        work->confirmChoice = 0;
                        sflPersonaStartExitTransition();
                        work->subState = 2;
                    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CIRCLE) != 0) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                        work->confirmChoice = 1;
                        sflPersonaStartExitTransition();
                        work->subState = 2;
                    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
                        if (work->cursor.selected < work->cursor.total - 1) {
                            work->cursor.selected++;
                            if (work->cursor.selected >= work->cursor.scroll + work->cursor.shown - 1 &&
                                work->cursor.scroll < work->cursor.total - work->cursor.shown) {
                                work->cursor.scroll++;
                            }
                        } else {
                            work->cursor.selected = 0;
                            work->cursor.scroll = 0;
                        }
                        refreshMask |= SFL_PSEL_REFRESH_TEXT_AND_ROWS;
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        entry = &work->entries[work->orderIndices[work->cursor.selected]];
                        sflPersonaSetPersona(entry->id);
                    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
                        if (work->cursor.selected > 0) {
                            previous = work->cursor.selected - 1;
                            work->cursor.selected = previous;
                            if (previous <= work->cursor.scroll && work->cursor.scroll > 0) {
                                work->cursor.scroll--;
                            }
                        } else {
                            work->cursor.selected = work->cursor.total - 1;
                            work->cursor.scroll = work->cursor.total - work->cursor.shown;
                        }
                        refreshMask |= SFL_PSEL_REFRESH_TEXT_AND_ROWS;
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        entry = &work->entries[work->orderIndices[work->cursor.selected]];
                        sflPersonaSetPersona(entry->id);
                    }
                }
                break;
            case SFL_PSEL_SUB_WAIT_PERSONA_EXIT:
                if (sflPersonaIsTransitioning() == 0) {
                    sflPersonaDestroy();
                    switch (work->confirmChoice) {
                    case 0:
                        sflPselConfirmEntry();
                        break;
                    case 1:
                        work->subState = 3;
                        break;
                    }
                }
                break;
            }
            break;
        case 1:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() == 0) {
                work->state = 2;
            }
            break;
        case SFL_PSEL_STATE_REMOVE_CHOICE:
            if (nmMesWindowLatchChoice() == 0) {
                switch (nmMesWindowGetCurrentChoice()) {
                case 0:
                    nmMesWindowCloseCurrent(0);
                    entry = &work->entries[work->orderIndices[work->cursor.selected]];
                    sflPselReleaseRowTexts();
                    for (i = work->cursor.selected; i < work->activeCount - 1; i++) {
                        u32* slot = &work->orderIndices[i];

                        slot[0] = slot[1];
                    }
                    work->activeCount--;
                    if (work->activeCount > 8) {
                        work->visibleCount = 8;
                    } else {
                        work->visibleCount = work->activeCount;
                    }
                    work->cursor.selected = 0;
                    work->cursor.scroll = 0;
                    work->cursor.shown = work->visibleCount;
                    work->cursor.total = work->activeCount;
                    refreshMask |= SFL_PSEL_REFRESH_ROWS;
                    entry->flags |= SFL_PSEL_ENTRY_REMOVED;
                    sflPselCreateRowTexts();
                    nmMesWindowSetCurrentString(0, datPersonaGetRow(entry->id));
                    nmMesWindowRequestCurrentMessage(SFL_MSG_PERSONRM);
                    work->state = 3;
                    break;
                case 1:
                    nmMesWindowCloseCurrent(1);
                    sflPselStartListFadeIn();
                    sflPselStartPreviewFadeOut();
                    work->state = 0;
                    work->subState = 0;
                    break;
                }
            }
            break;
        case SFL_PSEL_STATE_REMOVED_MESSAGE:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                if (work->activeCount == work->totalPersonaCount - 1) {
                    sflPselOverlayStartCloseAnim();
                    work->state = 6;
                } else {
                    sflPselStartListFadeIn();
                    sflPselStartPreviewFadeOut();
                    work->state = 0;
                    work->subState = 0;
                }
            }
            break;
        case SFL_PSEL_STATE_EQUIPPED_MESSAGE:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                sflPselStartListFadeIn();
                sflPselStartPreviewFadeOut();
                work->state = 0;
            }
            break;
        case SFL_PSEL_STATE_WAIT_OVERLAY_CLOSE:
            if (sflPselOverlayIsAnimating() == 0) {
                work->state = 5;
                work->flags &= ~0x20;
            }
            break;
        }
        if ((refreshMask & SFL_PSEL_REFRESH_TEXT) != 0) {
            sflPselRebuildRowTexts();
        }
        if ((refreshMask & SFL_PSEL_REFRESH_ROWS) != 0) {
            sflPselRefreshRows();
        }
        sflPselLayoutScreen();
    }
}
// FUN_00216800
void sflPselClose(void)
{
    SflPselWork* work;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    K_ASSERT((work->flags & 1) != 0, 0x2af);
    sflPselOverlayClose();
    sflPselReleaseRowTexts();
    if ((work->flags & SFL_PSEL_PREVIEW_OPEN) != 0)
    {
        sflPselReleasePreview();
    }
    work->flags &= ~1u;
}

// FUN_002168A0
u32 sflPselIsRunning(void)
{
    K_ASSERT(sSflPsel != NULL, 0xcb);
    return sSflPsel->flags & SFL_PSEL_RUNNING;
}

/* opt_lifetimes on: sflPselDraw nd777 -> nd716, object 1992 -> 1992/2000; measured W328. */
/* Draws the persona selection list (overlay, rows, counts, scroll bar). */
// FUN_002168F0
void sflPselDraw(void)
{
    SflPselWork* work;
    void* frame;
    s32 i;
    s32 j;
    SflPselSprite* totalDigit;
    s32 k;
    void* sprite;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    sflPselDrawScreen();
    if ((~work->flags & 1) == 0) {
        sprite = sflResGetPersonaChangeSprite();
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        for (i = 0; i < work->visibleCount; i++) {
            u32 listIndex = i + work->cursor.scroll;
            u32* orderSlot = &work->orderIndices[listIndex];
            u32 entryIndex = *orderSlot;

            sflPselDrawPanel(&work->panels[i], &work->entries[entryIndex], (u32)work->cursor.selected == listIndex);
        }
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        frame = bpTexGetFrame(sprite, 0x31);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->header[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->header[0].vertices, 4, 0, 2, 3);
        frame = bpTexGetFrame(sprite, 0x32);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->header[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->header[1].vertices, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frame = bpTexGetFrame(sprite, 0x38);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->footer[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->footer[0].vertices, 4, 0, 2, 3);
        frame = bpTexGetFrame(sprite, 0x39);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->footer[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->footer[1].vertices, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frame = bpTexGetFrame(sprite, 0x33);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->countFrame.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->countFrame.vertices, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frame = bpTexGetFrame(sprite, 0x27);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        for (j = 0; j < 2; j++) {
            SflPselSprite* digit = &work->activeCountDigits[j];

            RwIm2DRenderTriangle(digit->vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(digit->vertices, 4, 0, 2, 3);
        }
        frame = bpTexGetFrame(sprite, 0x27);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        for (k = 0; k < 2; k++) {
            totalDigit = &work->totalCountDigits[k];
            RwIm2DRenderTriangle(totalDigit->vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(totalDigit->vertices, 4, 0, 2, 3);
        }
        if ((work->flags & SFL_PSEL_PREVIEW_OPEN) != 0) {
            sflPselDrawPanel(&work->previewPanel, &work->entries[work->previewEntryIndex], 0);
        }
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        frame = bpTexGetFrame(sprite, 0x1e);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->scrollBarTop.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->scrollBarTop.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->scrollBarMid.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->scrollBarMid.vertices, 4, 0, 2, 3);
        frame = bpTexGetFrame(sprite, 0x1f);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(work->scrollBarBottom.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->scrollBarBottom.vertices, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        if (work->activeCount > 8) {
            frame = bpTexGetFrame(sprite, 0x1d);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RwIm2DRenderTriangle(work->scrollBarThumb.vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->scrollBarThumb.vertices, 4, 0, 2, 3);
        }
    }
}

/* Creates the font text of the visible rows (persona names). */
// FUN_002170C0
void sflPselCreateRowTexts(void)
{
    SflPselWork* work;
    s32 i;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (i = 0; i < work->visibleCount; i++)
    {
        u32 listIndex = i + work->cursor.scroll;
        /* Lever E.5: materialize element pointer first for base-first addu. */
        u32* orderSlot = &work->orderIndices[listIndex];
        u32 entryIndex = *orderSlot;
        SflPselEntry* entry = &work->entries[entryIndex];
        SflPselPanel* panel = &work->panels[i];
        s32 group;
        FrFontLineLayout* handle;

        if ((u32)work->cursor.selected == listIndex)
            group = 6;
        else
            group = 0;
        gFrFontWidthScale = 0x78;
        handle = frFontCreateTextList(datPersonaGetRow(entry->id), 1,
                               (s8)group, 0, NULL);
        gFrFontWidthScale = 0;
        frFontSetListDepth(handle, RwIm2DGetNearScreenZ() - bpTexGetDepth(0x28));
        panel->fontHandle = handle;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (i = 0; i < work->visibleCount; i++)
    {
        SflPselPanel* panel = &work->panels[i];
        frFontSetLinePosition(panel->fontHandle, 0x1220,
                      (s32)(i * 0x21 + 0x5d) * 8);
        frFontSetListColor(
            panel->fontHandle,
            (u32)work->cursor.selected == (u32)(i + work->cursor.scroll) ?
                0xffffffffu : 0x64648cffu);
    }
}

// FUN_002172C0
void sflPselReleaseRowTexts(void)
{
    SflPselWork* work;
    s32 i;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    for (i = 0; i < work->visibleCount; i++)
    {
        /* Lever E.5: materialize panel pointer first for base-first addu. */
        SflPselPanel* panel = &work->panels[i];
        frFontListReleaseWhenFaded(panel->fontHandle);
    }
}

// FUN_00217350
void sflPselRebuildRowTexts(void)
{
    SflPselWork* work;
    s32 i;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    for (i = 0; i < work->visibleCount; i++)
    {
        /* Lever E.5: materialize panel pointer first for base-first addu. */
        SflPselPanel* panel = &work->panels[i];
        frFontListReleaseWhenFaded(panel->fontHandle);
    }
    sflPselCreateRowTexts();
}

// FUN_00217410
void sflPselGetKeptNewPersonas(u16* ids, s32* count)
{
    SflPselWork* work;
    s32 i;
    s32 output;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    output = 0;
    for (i = 0; i < (s32)work->entryCount; i++)
    {
        SflPselEntry* entry = &work->entries[i];
        u32 flags = entry->flags;
        if (!(~flags & 2) && !(flags & 1))
        {
            ids[output++] = entry->id;
        }
    }
    *count = output;
}

// FUN_002174D0
void sflPselGetDismissedPersonas(u16* ids, s32* count)
{
    SflPselWork* work;
    s32 i;
    s32 output;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    output = 0;
    for (i = 0; i < (s32)work->entryCount; i++)
    {
        SflPselEntry* entry = &work->entries[i];
        u32 flags = entry->flags;
        if (!(flags & 2) && !(~flags & 1))
        {
            ids[output++] = entry->id;
        }
    }
    *count = output;
}

// FUN_00217590
void sflPselAddIncomingPersona(u16 personaId)
{
    SflPselWork* work;
    SflPselEntry* entry;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    entry = &work->entries[work->entryCount];
    entry->flags = 0;
    entry->id = personaId;
    entry->flags |= SFL_PSEL_ENTRY_INCOMING;
    work->entryCount++;
}

/* Rebuilds the visible rows' panels and the count digits. */
// FUN_00217610
void sflPselRefreshRows(void)
{
    SflPselWork* work;
    s32 i;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    (void)sflResGetPersonaChangeSprite();
    for (i = 0; i < work->visibleCount; i++)
    {
        u32 listIndex = i + work->cursor.scroll;
        /* Lever E.5: materialize element pointer first for base-first addu. */
        u32* orderSlot = &work->orderIndices[listIndex];
        u32 entryIndex = *orderSlot;
        sflPselBuildPanel(&work->panels[i],
                      &work->entries[entryIndex],
                      (u32)work->cursor.selected == listIndex);
    }
    sflPselSetDigitFrames(work->activeCountDigits, 2, work->activeCount + 1);
    for (i = 0; i < 2; i++)
    {
        bpTexSetQuadDepth(work->activeCountDigits[i].vertices, bpTexGetDepth(0x28));
    }
    sflPselSetDigitFrames(work->totalCountDigits, 2, work->totalPersonaCount);
    for (i = 0; i < 2; i++)
    {
        bpTexSetQuadDepth(work->totalCountDigits[i].vertices, bpTexGetDepth(0x28));
    }
}
/* Draws the persona list: the visible panels, the header and footer frames, the page counts, the preview panel and the scroll bar. */
// FUN_00217780
void sflPselLayoutScreen(void)
{
    SflPselWork* work;
    void* sprite;
    BpTexFrameData* frame;
    BpTexGeometry rect;
    f32 origin[2];
    u8 color[4];
    f32 thumbY;
    s32 i;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    sprite = sflResGetPersonaChangeSprite();
    for (i = 0; i < work->visibleCount; i++) {
        u32 listIndex = i + work->cursor.scroll;
        u32* orderSlot = &work->orderIndices[listIndex];
        u32 entryIndex = *orderSlot;
        SflPselEntry* entry = &work->entries[entryIndex];

        origin[0] = 198.0f;
        origin[1] = 90.0f + (f32)(i * 0x21);
        sflPselPlacePanel(&work->panels[i], entry,
                      (u32)work->cursor.selected == listIndex, origin, work->listAlpha);
    }
    frame = bpTexGetFrame(sprite, 0x31);
    rect[0] = 240.0f;
    rect[1] = 18.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->header[0].vertices, rect);
    frame = bpTexGetFrame(sprite, 0x32);
    rect[0] = 448.0f;
    rect[1] = 18.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->header[1].vertices, rect);
    sflPselSetColor(color, 0xff, 0xff, 0xff, work->listAlpha);
    for (i = 0; i < 2; i++) {
        bpTexSetQuadColor(work->header[i].vertices, color);
    }
    frame = bpTexGetFrame(sprite, 0x38);
    rect[0] = 13.0f;
    rect[1] = 408.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->footer[0].vertices, rect);
    frame = bpTexGetFrame(sprite, 0x39);
    rect[0] = 82.0f;
    rect[1] = 408.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->footer[1].vertices, rect);
    sflPselSetColor(color, 0xff, 0xff, 0xff, work->listAlpha);
    for (i = 0; i < 2; i++) {
        bpTexSetQuadColor(work->footer[i].vertices, color);
    }
    frame = bpTexGetFrame(sprite, 0x33);
    rect[0] = (f32)0x1a5;
    rect[1] = (f32)0x17b;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->countFrame.vertices, rect);
    sflPselSetColor(color, 0xff, 0xff, 0xff, work->listAlpha);
    bpTexSetQuadColor(work->countFrame.vertices, color);
    rect[0] = (f32)0x1f7;
    rect[1] = 384.0f;
    sflPselLayoutActiveCount(work->activeCountDigits, 2, work->activeCount + 1, rect);
    sflPselSetColor(color, 0x71, 0xbf, 0xff, work->listAlpha);
    for (i = 0; i < 2; i++) {
        bpTexSetQuadColor(work->activeCountDigits[i].vertices, color);
    }
    rect[0] = (f32)0x22f;
    rect[1] = 404.0f;
    sflPselLayoutTotalCount(work->totalCountDigits, 2, work->totalPersonaCount, rect);
    sflPselSetColor(color, 4, 0x29, 0x46, work->listAlpha);
    for (i = 0; i < 2; i++) {
        bpTexSetQuadColor(work->totalCountDigits[i].vertices, color);
    }
    if ((work->flags & SFL_PSEL_PREVIEW_OPEN) != 0) {
        origin[0] = 198.0f;
        origin[1] = 123.0f;
        sflPselPlacePanel(&work->previewPanel, &work->entries[work->previewEntryIndex], 0, origin, work->previewAlpha);
    }
    if (work->activeCount < 9) {
        thumbY = 0.0f;
    } else {
        f32 travel = (f32)work->cursor.scroll;

        travel *= 214.0f;
        thumbY = 89.0f + travel / (f32)(work->activeCount - 8);
    }
    frame = bpTexGetFrame(sprite, 0x1d);
    rect[0] = (f32)0x23d;
    rect[1] = thumbY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->scrollBarThumb.vertices, rect);
    sflPselSetColor(color, 0xff, 0xff, 0xff, work->listAlpha);
    bpTexSetQuadColor(work->scrollBarThumb.vertices, color);
    frame = bpTexGetFrame(sprite, 0x1e);
    rect[0] = (f32)0x23d;
    rect[1] = 85.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->scrollBarTop.vertices, rect);
    rect[0] = (f32)0x23d;
    rect[1] = 85.0f + (f32)frame->height;
    rect[2] = (f32)frame->width;
    rect[3] = 244.0f;
    bpTexSetQuadRect(work->scrollBarMid.vertices, rect);
    frame = bpTexGetFrame(sprite, 0x1f);
    rect[0] = (f32)0x23d;
    rect[1] = 344.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->scrollBarBottom.vertices, rect);
    sflPselSetColor(color, 0xff, 0xff, 0xff, work->listAlpha);
    bpTexSetQuadColor(work->scrollBarTop.vertices, color);
    bpTexSetQuadColor(work->scrollBarMid.vertices, color);
    bpTexSetQuadColor(work->scrollBarBottom.vertices, color);
}

/* Sprite frame of an arcana's icon in the persona change sprite. */
// FUN_002180B0
void* sflPselGetArcanaFrame(u32 arcana)
{
    void* texture;
    u32 frame;

    texture = sflResGetPersonaChangeSprite();
    switch (arcana)
    {
    case ARCANA_FOOL: frame = 10; break;
    case ARCANA_MAGICIAN: frame = 0xb; break;
    case ARCANA_PRIESTESS: frame = 0xc; break;
    case ARCANA_EMPRESS: frame = 0xd; break;
    case ARCANA_EMPEROR: frame = 0xe; break;
    case ARCANA_HIEROPHANT: frame = 0xf; break;
    case ARCANA_LOVERS: frame = 0x10; break;
    case ARCANA_CHARIOT: frame = 0x11; break;
    case ARCANA_JUSTICE: frame = 0x12; break;
    case ARCANA_HERMIT: frame = 0x13; break;
    case ARCANA_FORTUNE: frame = 0x14; break;
    case ARCANA_STRENGTH: frame = 0x15; break;
    case ARCANA_HANGED_MAN: frame = 0; break;
    case ARCANA_DEATH: frame = 1; break;
    case ARCANA_TEMPERANCE: frame = 2; break;
    case ARCANA_DEVIL: frame = 3; break;
    case ARCANA_TOWER: frame = 4; break;
    case ARCANA_STAR: frame = 5; break;
    case ARCANA_MOON: frame = 6; break;
    case ARCANA_SUN: frame = 7; break;
    case ARCANA_JUDGMENT: frame = 8; break;
    case ARCANA_AEON: frame = 9; break;
    default:
        K_Assert("sfl_psel.c", 0x604);
        break;
    }
    return bpTexGetFrame(texture, frame);
}

// FUN_00218250
void sflPselSetDigitFrames(SflPselSprite* sprites, s32 capacity, u32 value)
{
    char text[256];
    s32 length;
    s32 i;

    sprintf(text, sSflPselNumberFormat);
    length = strlen(text);
    if (capacity < length)
    {
        K_ASSERT(0, 0x612);
    }
    for (i = 0; i < length; i++)
    {
        sflPselSetDigitFrame(&sprites[i], (s8)text[length - 1 - i] - 0x30);
    }
}

// FUN_00218310
void sflPselSetDigitFrame(void* glyph, s32 digit)
{
    bpTexSetQuadFrame(glyph, bpTexGetFrame(sflResGetPersonaChangeSprite(), digit + 0x27));
}

/* Positions the glyphs of the 'active persona' count. */
// FUN_00218370
void sflPselLayoutActiveCount(SflPselSprite* sprites, s32 capacity, u32 value, const f32* origin)
{
    s32 i;
    s32 length;
    s32 halfCapacity;
    s32 halfLength;
    f32 rect[4];
    char text[256];
    void* texture;

    texture = sflResGetPersonaChangeSprite();
    sprintf(text, sSflPselNumberFormat, value);
    length = strlen(text);
    if (capacity < length)
    {
        K_ASSERT(0, 0x62c);
    }
    i = 0;
    halfCapacity = (capacity * 0x1b) / 2;
    halfLength = (length * 0x1b) / 2;
    for (; i < length; i++)
    {
        BpTexFrameData* frame = bpTexGetFrame(texture, 0x27);
        rect[0] = origin[0] + (f32)((length - 1 - i) * 0x1b) +
                  (f32)halfCapacity - (f32)halfLength;
        rect[1] = origin[1];
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(sprites[i].vertices, rect);
    }
    for (; length < capacity; length++)
    {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(sprites[length].vertices, rect);
    }
}

/* Positions the glyphs of the stock-capacity count. */
// FUN_00218570
void sflPselLayoutTotalCount(SflPselSprite* sprites, s32 capacity, u32 value, const f32* origin)
{
    s32 i;
    s32 length;
    s32 halfCapacity;
    s32 halfLength;
    f32 rect[4];
    char text[256];
    BpTexFrameData* frame;
    void* texture;

    texture = sflResGetPersonaChangeSprite();
    sprintf(text, sSflPselNumberFormat, value);
    length = strlen(text);
    if (capacity < length)
    {
        K_ASSERT(0, 0x64d);
    }
    i = 0;
    halfCapacity = (capacity * 0x13) / 2;
    halfLength = (length * 0x13) / 2;
    for (; i < length; i++)
    {
        frame = bpTexGetFrame(texture, 0x27);
        rect[0] = origin[0] + (f32)((length - 1 - i) * 0x13) +
                  (f32)halfCapacity - (f32)halfLength;
        rect[1] = origin[1];
        rect[2] = (f32)((frame->width * 0x49) / 100);
        rect[3] = (f32)((frame->height * 0x49) / 100);
        bpTexSetQuadRect(sprites[i].vertices, rect);
    }
    for (; length < capacity; length++)
    {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(sprites[length].vertices, rect);
    }
}

// FUN_002187B0
void sflPselStartListFadeIn(void)
{
    SflPselWork* work;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    work->fadeFrame = 0;
    work->fadeDir = 1;
    work->flags |= SFL_PSEL_LIST_FADING;
}

/* Builds the sprites of one persona row (frame by selected / incoming / normal). */
// FUN_00218810
void sflPselBuildPanel(SflPselPanel* panel, const SflPselEntry* entry, s32 selected)
{
    void* texture;
    u32 frameIndex;
    BpTexFrameData* frame;
    u32 value;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    texture = sflResGetPersonaChangeSprite();
    if (selected != 0)
    {
        frameIndex = 0x1b;
        value = 0x1c;
    }
    else if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0)
    {
        frameIndex = 0x23;
        value = 0x24;
    }
    else
    {
        frameIndex = 0x21;
        value = 0x22;
    }
    frame = bpTexGetFrame(texture, frameIndex);
    bpTexSetQuadFrame(panel->bg[0].vertices, frame);
    bpTexSetQuadDepth(panel->bg[0].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrameMode(panel->bg[1].vertices, frame, 1);
    bpTexSetQuadDepth(panel->bg[1].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(panel->bg[2].vertices, bpTexGetFrame(texture, value));
    bpTexSetQuadDepth(panel->bg[2].vertices, bpTexGetDepth(0x28));
    if (selected != 0)
    {
        if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0)
            frameIndex = 0x3b;
        else
            frameIndex = 0x18;
    }
    else
    {
        frameIndex = 0x17;
    }
    bpTexSetQuadFrame(panel->arcanaBg.vertices, bpTexGetFrame(texture, frameIndex));
    bpTexSetQuadDepth(panel->arcanaBg.vertices, bpTexGetDepth(0x28));
    bpTexSetQuadFrame(panel->arcanaIcon.vertices, sflPselGetArcanaFrame(entry->arcana));
    bpTexSetQuadDepth(panel->arcanaIcon.vertices, bpTexGetDepth(0x28));
    if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0)
    {
        bpTexSetQuadFrame(panel->equipIcon.vertices, bpTexGetFrame(texture, 0x25));
        bpTexSetQuadDepth(panel->equipIcon.vertices, bpTexGetDepth(0x28));
    }
    frameIndex = selected != 0 ? 0x1a : 0x19;
    bpTexSetQuadFrame(panel->lvLabel.vertices, bpTexGetFrame(texture, frameIndex));
    bpTexSetQuadDepth(panel->lvLabel.vertices, bpTexGetDepth(0x28));
    bpIFontSetNumber(&panel->levelDigits[0].vertices, 2, entry->level, selected != 0 ? 1 : 2);
    bpTexSetQuadDepth(panel->levelDigits[0].vertices, bpTexGetDepth(0x28));
    bpTexSetQuadDepth(panel->levelDigits[1].vertices, bpTexGetDepth(0x28));
}

#pragma optimization_level 2
/* Places and tints the sprites of one persona row at a screen origin with an alpha. */
// FUN_00218B20
void sflPselPlacePanel(SflPselPanel* panel, const SflPselEntry* entry, s32 selected,
                   const f32* origin, f32 alpha)
{
    SflPselPanel* destination;
    const SflPselEntry* item;
    void* texture;
    BpTexGeometry rect;
    u8 color[4];
    f32 x;
    f32 y;
    u8 alphaByte;
    BpTexFrameData* frame;
    u32 colorValue;
    s32 i;
    s32 j;
    u32 alphaValueSelected;
    u32 alphaValueUnselected;
    s32 frameId;
    s32 mode;
    K_ASSERT(sSflPsel != NULL, 0xcb);
    destination = panel;
    item = entry;
    texture = sflResGetPersonaChangeSprite();
    x = origin[0] - 198.0f;
    y = origin[1] - 90.0f;
    frame = bpTexGetFrame(texture, 0x21);
    rect[0] = x + 198.0f;
    rect[1] = y + 90.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(destination->bg[0].vertices, rect);
    rect[0] = x + 198.0f + (f32)frame->width;
    rect[1] = y + 90.0f;
    rect[2] = 349.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(destination->bg[1].vertices, rect);
    frame = bpTexGetFrame(texture, 0x22);
    rect[0] = x + 557.0f;
    rect[1] = y + 90.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(destination->bg[2].vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    alphaByte = (u8)(alpha * 255.0f);
    color[3] = alphaByte;
    for (i = 0; i < 3; i++) {
        bpTexSetQuadColor(destination->bg[i].vertices, color);
    }
    frame = bpTexGetFrame(texture, 0x17);
    rect[0] = x + 202.0f;
    rect[1] = y + 93.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(destination->arcanaBg.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(alpha * 255.0f);
    bpTexSetQuadColor(destination->arcanaBg.vertices, color);
    frame = sflPselGetArcanaFrame(item->arcana);
    rect[0] = x + 202.0f;
    rect[1] = y + 93.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(destination->arcanaIcon.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(alpha * 255.0f);
    bpTexSetQuadColor(destination->arcanaIcon.vertices, color);
    if (selected != 0)
    {
        color[0] = 4;
        color[1] = 0x29;
        color[2] = 0x46;
    }
    else if ((item->flags & SFL_PSEL_ENTRY_INCOMING) != 0)
    {
        color[0] = 0xff;
        color[1] = 0xfe;
        color[2] = 0xbb;
    }
    else
    {
        color[0] = 0x71;
        color[1] = 0xbf;
        color[2] = 0xff;
    }
    color[3] = (u8)(alpha * 255.0f);
    bpTexSetQuadColor(destination->arcanaIcon.vertices, color);
    if ((item->flags & SFL_PSEL_ENTRY_INCOMING) != 0)
    {
        frame = bpTexGetFrame(texture, 0x25);
        rect[0] = x + 148.0f;
        rect[1] = y + 108.0f;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(destination->equipIcon.vertices, rect);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(alpha * 255.0f);
        bpTexSetQuadColor(destination->equipIcon.vertices, color);
    }
    if (selected != 0)
    {
        frameId = 0x1a;
    }
    else
    {
        frameId = 0x19;
    }
    frame = bpTexGetFrame(texture, frameId);
    rect[0] = x + 482.0f;
    rect[1] = y + 105.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(destination->lvLabel.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(alpha * 255.0f);
    bpTexSetQuadColor(destination->lvLabel.vertices, color);
    if (selected != 0)
    {
        mode = 1;
    }
    else
    {
        mode = 2;
    }
    rect[0] = x + 514.0f;
    rect[1] = y + 105.0f;
    bpIFontLayoutNumberCentered(&destination->levelDigits[0].vertices, 2, item->level, mode, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(alpha * 255.0f);
    for (j = 0; j < 2; j++) {
        bpTexSetQuadColor(destination->levelDigits[j].vertices, color);
    }
    rect[0] = x + 290.0f;
    rect[1] = y + 93.0f;
    frFontSetLinePosition(destination->fontHandle,
                  (s32)rect[0] << 4, (s32)rect[1] << 3);
    if (selected != 0)
    {
        alphaValueSelected = (u32)(alpha * 255.0f);
        colorValue = alphaValueSelected | 0xffffff00u;
    }
    else
    {
        alphaValueUnselected = (u32)(alpha * 255.0f);
        colorValue = alphaValueUnselected | 0x64648c00u;
    }
    frFontSetListColor(destination->fontHandle, colorValue);
}
/* SocialA W417 negatives: callback declaration permutations were byte-identical (nd 688, object 1520/1536); direct callback-global forms failed MWCC type checking. */
/* Draws one list panel: its background strips, arcana icons, level label and digits. */
// FUN_00219370
void sflPselDrawPanel(SflPselPanel* panel, const SflPselEntry* entry, s32 selected)
{
    void* sprite;
    void* frame;
    s32 frameId;
    s32 labelFrame;
    s32 i;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    sprite = sflResGetPersonaChangeSprite();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    if (selected != 0) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frameId = 0x1b;
        labelFrame = 0x1c;
    } else if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        frameId = 0x23;
        labelFrame = 0x24;
    } else {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        frameId = 0x21;
        labelFrame = 0x22;
    }
    frame = bpTexGetFrame(sprite, frameId);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(panel->bg[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(panel->bg[0].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(panel->bg[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(panel->bg[1].vertices, 4, 0, 2, 3);
    frame = bpTexGetFrame(sprite, labelFrame);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(panel->bg[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(panel->bg[2].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    if (selected != 0) {
        if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0) {
            frameId = 0x3b;
        } else {
            frameId = 0x18;
        }
    } else {
        frameId = 0x17;
    }
    frame = bpTexGetFrame(sprite, frameId);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(panel->arcanaBg.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(panel->arcanaBg.vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(sflPselGetArcanaFrame(entry->arcana)));
    RwIm2DRenderTriangle(panel->arcanaIcon.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(panel->arcanaIcon.vertices, 4, 0, 2, 3);
    if (selected != 0) {
        frameId = 0x1a;
    } else {
        frameId = 0x19;
    }
    frame = bpTexGetFrame(sprite, frameId);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(panel->lvLabel.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(panel->lvLabel.vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetTexture(selected != 0 ? 1 : 2));
    for (i = 0; i < 2; i++) {
        SflPselSprite* digit = &panel->levelDigits[i];

        RwIm2DRenderTriangle(digit->vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(digit->vertices, 4, 0, 2, 3);
    }
    if ((entry->flags & SFL_PSEL_ENTRY_INCOMING) != 0) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        frame = bpTexGetFrame(sprite, 0x25);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(panel->equipIcon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(panel->equipIcon.vertices, 4, 0, 2, 3);
    }
    frFontDrawListEx(panel->fontHandle, 1, 0);
}

/* Builds the preview panel of the selected persona. */
// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_00219970
void sflPselOpenPreview(void)
{
    SflPselWork* work;
    u32 listIndex;
    SflPselEntry* entry;
    FrFontLineLayout* handle;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    listIndex = work->cursor.selected;
    work->previewEntryIndex = work->orderIndices[listIndex];
    entry = &work->entries[work->previewEntryIndex];
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    gFrFontWidthScale = 0x78;
    handle = frFontCreateTextList(
        datPersonaGetRow(entry->id),
        1, 0, 0, 0);
    gFrFontWidthScale = 0;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    frFontSetListDepth(handle, RwIm2DGetNearScreenZ() - bpTexGetDepth(0x28));
    work->previewPanel.fontHandle = handle;
    sflPselBuildPanel(&work->previewPanel,
                  &work->entries[work->previewEntryIndex], 0);
    work->previewFadeFrame = 0;
    work->previewFadeDir = 1;
    work->flags |= SFL_PSEL_PREVIEW_FADING;
    work->flags |= SFL_PSEL_PREVIEW_OPEN;
}

// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_00219AB0
void sflPselStartPreviewFadeOut(void)
{
    SflPselWork* work;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    work->previewFadeFrame = 0;
    work->previewFadeDir = 0;
    work->flags |= SFL_PSEL_PREVIEW_FADING;
}

// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_00219B00
void sflPselReleasePreview(void)
{
    SflPselWork* work;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    K_ASSERT((work->flags & 8) != 0, 0x81b);
    frFontListReleaseWhenFaded(work->previewPanel.fontHandle);
    work->flags &= ~8u;
}

/* Handles the confirm press on a persona row: refuses with message 0x31 when the entry has bit 4, otherwise asks the
 * dismiss question (message 0x2e), fades the list out and opens the preview panel. */
// FUN_00219B90
void sflPselConfirmEntry(void)
{
    SflPselWork* work;
    u32 listIndex;
    SflPselEntry* entry;
    SflPselWork* resetWork;

    K_ASSERT(sSflPsel != NULL, 0xcb);
    work = sSflPsel;
    listIndex = work->cursor.selected;
    entry = &work->entries[work->orderIndices[listIndex]];
    if ((entry->flags & SFL_PSEL_ENTRY_EQUIPPED_NOTICE) != 0)
    {
        nmMesWindowRequestCurrentMessage(SFL_MSG_PERSONEQUIP);
        work->state = 4;
    }
    else
    {
        nmMesWindowRequestCurrentMessage(SFL_MSG_PERSONRMCHK);
        nmMesWindowQueueCurrentChoice(SFL_MSG_PERSONRM_YN);
        K_ASSERT(sSflPsel != NULL, 0xcb);
        resetWork = sSflPsel;
        resetWork->fadeFrame = 0;
        resetWork->fadeDir = 0;
        resetWork->flags |= SFL_PSEL_LIST_FADING;
        sflPselOpenPreview();
        work->state = 1;
    }
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
}

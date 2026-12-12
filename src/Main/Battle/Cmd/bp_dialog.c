#include "Main/Battle/Cmd/bp_dialog.h"
#include "Main/Battle/Cmd/bp_rush.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Battle/battle.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "h_pad.h"
#include "rw/rwcore.h"
#include "frFont.h"
#include "itfMesRecords.h"
#include "h_snd.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Main/Battle/Panel/bp_rootIds.h"

typedef struct BpDialogLayout
{
    f32 rect[4];
    u8 pad_0010[0x1c];
    u8 color[4];
} BpDialogLayout;


// FUN_0025bdf0
void bpDialogInit(BpDialogWork* work)
{
    work->flags = 0;
    gBpDialogWork = work;
}

// FUN_0025be00
void bpDialogShutdown(void)
{
    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    if (gBpDialogWork->flags & BP_DIALOG_FLAG_OPEN) {
        frFontListReleaseWhenFaded(gBpDialogWork->titleNode);
    }
    gBpDialogWork = NULL;
}

/* Open the yes/no dialog with a title and two option message ids.
 * Creates the title, yes and no text lines from the battle message archive (itfMesMngBuildRecordTextWithSlots with gBtl->mesHandleIdx and
 * the three ids), picks layoutMode from the title's node type and starts the fade-in. */
// FUN_0025be60
void bpDialogOpen(u32 titleId, u32 yesId, u32 noId)
{
    BpDialogWork* dialog;
    Battle* btl;
    void* tex0;
    void* frame;
    s32 nodeType;

    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    dialog = gBpDialogWork;
    btl = gBtl;
    tex0 = bpResGetTexture(0);
    if ((dialog->flags & BP_DIALOG_FLAG_HAS_TEXTS) != 0)
    {
        bpDialogReleaseTexts();
    }

    dialog->titleNode = itfMesMngBuildRecordTextWithSlots(100, 100, 0.0f, -1, 0, 6, btl->mesHandleIdx, titleId);
    dialog->yesNode = itfMesMngBuildRecordTextWithSlots(100, 100, 0.0f, -1, 0, 0, btl->mesHandleIdx, yesId);
    dialog->noNode = itfMesMngBuildRecordTextWithSlots(100, 100, 0.0f, -1, 0, 0, btl->mesHandleIdx, noId);

    nodeType = bpDialogCountTitleRows(dialog->titleNode);
    switch (nodeType)
    {
    case 1:
        dialog->layoutMode = 0;
        break;
    case 2:
        dialog->layoutMode = 1;
        break;
    default:
        K_ASSERT(0, 0x7b);
        break;
    }

    switch (dialog->layoutMode)
    {
    case 0:
        dialog->bgLeftFrameId = 0x55;
        dialog->bgRightFrameId = 0x56;
        break;
    case 1:
        dialog->bgLeftFrameId = 0x57;
        dialog->bgRightFrameId = 0x58;
        break;
    }

    frame = bpTexGetFrame(tex0, dialog->bgLeftFrameId);
    bpTexSetQuadFrame(dialog->bgSlots[0].vertices, frame);
    frame = bpTexGetFrame(tex0, dialog->bgLeftFrameId);
    bpTexSetQuadFrameMode(dialog->bgSlots[1].vertices, frame, 1);
    frame = bpTexGetFrame(tex0, dialog->bgRightFrameId);
    bpTexSetQuadFrame(dialog->bgSlots[2].vertices, frame);
    frame = bpTexGetFrame(tex0, 0x59);
    bpTexSetQuadFrame(dialog->btnSlots[0].vertices, frame);
    frame = bpTexGetFrame(tex0, 0x5a);
    bpTexSetQuadFrame(dialog->btnSlots[1].vertices, frame);

    dialog->fadeInTimer = 0;
    dialog->fadeOutTimer = 0;
    dialog->flags &= ~2u;
    dialog->flags &= ~8u;
    dialog->flags |= BP_DIALOG_FLAG_HAS_TEXTS;
    dialog->flags |= BP_DIALOG_FLAG_OPEN;
}

// FUN_0025c110
void bpDialogClose(void)
{
    BpDialogWork* dialog;

    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    dialog = gBpDialogWork;
    K_ASSERT((dialog->flags & 1) != 0, 0xa7);
    dialog->flags |= BP_DIALOG_FLAG_CLOSING;
}

// FUN_0025c190
u32 bpDialogIsAnswered(void)
{
    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    return gBpDialogWork->flags & BP_DIALOG_FLAG_ANSWERED;
}

// FUN_0025c1e0
u32 bpDialogGetSelection(void)
{
    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    return gBpDialogWork->selection;
}

/* Per-flip update and layout of the yes/no dialog.
 * fade-in (8 flips), reads Cross/Circle after the fade, fade-out (4 flips) and lays out the 3 background slots, the
 * title (centred at x 252) and the two option buttons. */
// FUN_0025c220
void bpDialogUpdate(void)
{
    BpDialogWork* dialog;
    s32 yesWidth;
    s32 noWidth;
    s32 yesColor;
    s32 noColor;
    void* tex0;
    u32 inverseFlags;
    s32 fadeInTimer;
    f32 fadeOutAlpha;
    f32 cursorX;
    f32 cursorY;
    f32 textStartX;
    f32 titleAlpha;
    f32 optionAlpha;
    f32 optionFade;
    f32 optionsWidth;
    BpTexFrameData* frame;
    BpDialogLayout layout;
    s32 i;

    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    dialog = gBpDialogWork;
    tex0 = bpResGetTexture(0);
    inverseFlags = ~dialog->flags;
    if ((inverseFlags & 1) == 0)
    {
        if (dialog->fadeInTimer >= 8)
        {
            if (((inverseFlags & 2) != 0) && ((dialog->flags & BP_DIALOG_FLAG_INPUT_READY) != 0))
            {
                if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0)
                {
                    dialog->selection = 0;
                    dialog->flags |= BP_DIALOG_FLAG_ANSWERED;
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                }
                else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0)
                {
                    dialog->selection = 1;
                    dialog->flags |= BP_DIALOG_FLAG_ANSWERED;
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                }
            }
        }
        if (dialog->fadeInTimer < 8)
        {
            dialog->fadeInTimer = dialog->fadeInTimer + 1;
        }
        else if ((~dialog->flags & 0x10) != 0)
        {
            dialog->flags |= BP_DIALOG_FLAG_INPUT_READY;
        }
        if ((dialog->flags & BP_DIALOG_FLAG_CLOSING) != 0)
        {
            s32 fadeOut = dialog->fadeOutTimer + 1;
            dialog->fadeOutTimer = fadeOut;
            if (fadeOut == 4)
            {
                bpDialogReleaseTexts();
                dialog->flags &= ~1u;
            }
        }

        optionsWidth = 0.0f;
        yesWidth = frFontNodeWidth(dialog->yesNode);
        optionsWidth += (f32)yesWidth;
        noWidth = frFontNodeWidth(dialog->noNode);
        optionsWidth += (f32)noWidth;
        optionsWidth += 25.0f;
        optionsWidth += 30.0f;
        optionsWidth += 30.0f;
        cursorX = 252.0f - optionsWidth / 2.0f;

        switch (dialog->layoutMode)
        {
        case 0:
            cursorY = 339.0f;
            break;
        case 1:
            cursorY = 367.0f;
            break;
        }

        fadeOutAlpha = 1.0f - (f32)dialog->fadeOutTimer / 4.0f;
        fadeInTimer = dialog->fadeInTimer;
        if (fadeInTimer < 4)
        {
            titleAlpha = (f32)fadeInTimer / 4.0f;
        }
        else
        {
            titleAlpha = 1.0f;
        }
        if (fadeInTimer < 0)
        {
            optionFade = 0.0f;
        }
        else if (fadeInTimer < 8)
        {
            optionFade = (f32)fadeInTimer / 8.0f;
        }
        else
        {
            optionFade = 1.0f;
        }

        bpDialogSetLineCenter(252.0f, 302.0f, dialog->titleNode);
        textStartX = cursorX + 30.0f;
        bpDialogSetLinePosition(dialog->yesNode, textStartX, cursorY - 5.0f);
        yesWidth = frFontNodeWidth(dialog->yesNode);
        bpDialogSetLinePosition(dialog->noNode, 30.0f + (25.0f + (textStartX + (f32)yesWidth)),
                     cursorY - 5.0f);
        titleAlpha = 255.0f * titleAlpha * fadeOutAlpha;
        yesColor = (u8)titleAlpha;
        yesColor |= 0xffffff00u;
        frFontSetListColor(dialog->titleNode, yesColor);

        optionAlpha = (255.0f * fadeOutAlpha) * optionFade;
        noColor = (u8)optionAlpha;
        noColor |= 0xffffff00u;
        frFontSetListColor(dialog->yesNode, noColor);
        frFontSetListColor(dialog->noNode, noColor);

        frame = bpTexGetFrame(tex0, dialog->bgLeftFrameId);
        layout.rect[0] = 32.0f;
        layout.rect[1] = 282.0f;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        bpTexSetQuadRect(dialog->bgSlots[0].vertices, layout.rect);
        layout.rect[0] = (f32)frame->width + 32.0f;
        layout.rect[1] = 282.0f;
        layout.rect[2] = 419.0f;
        layout.rect[3] = (f32)frame->height;
        bpTexSetQuadRect(dialog->bgSlots[1].vertices, layout.rect);

        frame = bpTexGetFrame(tex0, dialog->bgRightFrameId);
        layout.rect[0] = 462.0f;
        layout.rect[1] = 282.0f;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        bpTexSetQuadRect(dialog->bgSlots[2].vertices, layout.rect);

        layout.color[0] = 0xff;
        layout.color[1] = 0xff;
        layout.color[2] = 0xff;
        layout.color[3] = (u8)titleAlpha;
        for (i = 0; i < 3; i++)
        {
            bpTexSetQuadColor(dialog->bgSlots[i].vertices, layout.color);
        }

        frame = bpTexGetFrame(tex0, 0x59);
        layout.rect[0] = cursorX;
        layout.rect[1] = cursorY;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        bpTexSetQuadRect(dialog->btnSlots[0].vertices, layout.rect);

        frame = bpTexGetFrame(tex0, 0x5a);
        noWidth = frFontNodeWidth(dialog->yesNode);
        layout.rect[0] = textStartX + (f32)noWidth + 25.0f;
        layout.rect[1] = cursorY;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        bpTexSetQuadRect(dialog->btnSlots[1].vertices, layout.rect);

        layout.color[0] = 0xff;
        layout.color[1] = 0xff;
        layout.color[2] = 0xff;
        layout.color[3] = (u8)optionAlpha;
        for (i = 0; i < 2; i++)
        {
            bpTexSetQuadColor(dialog->btnSlots[i].vertices, layout.color);
        }
    }
}

/* Draw the yes/no dialog.
 * Draws the background slots and button slots with atlas 0 frames and the title/option texts (frFontDrawListEx) when
 * flags & 1. */
// FUN_0025c9c0
void bpDialogDraw(void)
{
    BpDialogWork* dialog;
    void* tex0;
    void* frame;

    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    dialog = gBpDialogWork;
    tex0 = bpResGetTexture(0);
    if ((~dialog->flags & 1) == 0)
    {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);

        frame = bpTexGetFrame(tex0, dialog->bgLeftFrameId);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));

        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

        RwIm2DRenderTriangle(dialog->bgSlots[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->bgSlots[0].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(dialog->bgSlots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->bgSlots[1].vertices, 4, 0, 2, 3);

        frame = bpTexGetFrame(tex0, dialog->bgRightFrameId);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(dialog->bgSlots[2].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->bgSlots[2].vertices, 4, 0, 2, 3);

        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

        frame = bpTexGetFrame(tex0, 0x59);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(dialog->btnSlots[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->btnSlots[0].vertices, 4, 0, 2, 3);

        frame = bpTexGetFrame(tex0, 0x5a);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RwIm2DRenderTriangle(dialog->btnSlots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->btnSlots[1].vertices, 4, 0, 2, 3);

        frFontDrawListEx(dialog->titleNode, 1, 0);
        frFontDrawListEx(dialog->yesNode, 1, 0);
        frFontDrawListEx(dialog->noNode, 1, 0);
    }
}

// FUN_0025cd30
void bpDialogReleaseTexts(void)
{
    BpDialogWork* dialog;

    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    dialog = gBpDialogWork;
    frFontListReleaseWhenFaded(dialog->titleNode);
    frFontListReleaseWhenFaded(dialog->yesNode);
    frFontListReleaseWhenFaded(dialog->noNode);
    dialog->flags &= ~4u;
}

// FUN_0025cdb0
void bpDialogSetLinePosition(FrFontLineLayout* node, f32 x, f32 y)
{
    FrFontLineLayout* lastNode;

    lastNode = NULL;
    for (; node != NULL; node = node->prev)
    {
        if (node != NULL)
        {
            lastNode = node;
        }
    }
    frFontMoveListTo((s32)(x * 16.0f), (s32)(y * 8.0f), lastNode);
}

// FUN_0025ce30
void bpDialogSetLineCenter(f32 x, f32 y, FrFontLineLayout* node)
{
    FrFontLineLayout* lastNode;

    lastNode = NULL;
    for (; node != NULL; node = node->prev)
    {
        if (node != NULL)
        {
            lastNode = node;
        }
    }
    frFontListCenterRows((s32)(x * 16.0f), (s32)(y * 8.0f), lastNode);
}

// FUN_0025ceb0
s32 bpDialogCountTitleRows(FrFontLineLayout* node)
{
    FrFontLineLayout* lastNode;

    lastNode = NULL;
    for (; node != NULL; node = node->prev)
    {
        if (node != NULL)
        {
            lastNode = node;
        }
    }
    return frFontCountRuns(lastNode);
}




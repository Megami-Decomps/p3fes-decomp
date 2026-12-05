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

typedef struct BpDialogLayout
{
    f32 rect[4];
    u8 reserved[0x1c];
    u8 color[4];
} BpDialogLayout;


// FUN_0025be00
void bpDialog0025be00(void)
{
    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    if (gBpDialogWork->flags & 1) {
        frFontListReleaseWhenFaded(gBpDialogWork->titleNode);
    }
    gBpDialogWork = NULL;
}

// FUN_0025be60
void FUN_0025be60(u32 titleId, u32 yesId, u32 noId)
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
    if ((dialog->flags & 4) != 0)
    {
        FUN_0025cd30();
    }

    dialog->titleNode = FUN_003a52c0(100, 100, 0.0f, -1, 0, 6, btl->mesHandleIdx, titleId);
    dialog->yesNode = FUN_003a52c0(100, 100, 0.0f, -1, 0, 0, btl->mesHandleIdx, yesId);
    dialog->noNode = FUN_003a52c0(100, 100, 0.0f, -1, 0, 0, btl->mesHandleIdx, noId);

    nodeType = FUN_0025ceb0(dialog->titleNode);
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

    frame = func_0021cca0(tex0, dialog->bgLeftFrameId);
    func_0021d3b0(&dialog->bgSlots[0], frame);
    frame = func_0021cca0(tex0, dialog->bgLeftFrameId);
    func_0021e380(&dialog->bgSlots[1], frame, 1);
    frame = func_0021cca0(tex0, dialog->bgRightFrameId);
    func_0021d3b0(&dialog->bgSlots[2], frame);
    frame = func_0021cca0(tex0, 0x59);
    func_0021d3b0(&dialog->btnSlots[0], frame);
    frame = func_0021cca0(tex0, 0x5a);
    func_0021d3b0(&dialog->btnSlots[1], frame);

    dialog->fadeInTimer = 0;
    dialog->fadeOutTimer = 0;
    dialog->flags &= ~2u;
    dialog->flags &= ~8u;
    dialog->flags |= 4;
    dialog->flags |= 1;
}

// FUN_0025c110
void bpDialog0025c110(void)
{
    BpDialogWork* dialog;

    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    dialog = gBpDialogWork;
    K_ASSERT((dialog->flags & 1) != 0, 0xa7);
    dialog->flags |= 8;
}

// FUN_0025c190
u32 bpDialog0025c190(void)
{
    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    return gBpDialogWork->flags & 2;
}

// FUN_0025c1e0
u32 bpDialog0025c1e0(void)
{
    K_ASSERT(gBpDialogWork != NULL, 0x3c);
    return gBpDialogWork->selection;
}

// FUN_0025c220
void func_0025c220(void)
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
            if (((inverseFlags & 2) != 0) && ((dialog->flags & 0x10) != 0))
            {
                if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0)
                {
                    dialog->selection = 0;
                    dialog->flags |= 2;
                    sdkSndStartStream(0, 0, 0, 1);
                }
                else if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0)
                {
                    dialog->selection = 1;
                    dialog->flags |= 2;
                    sdkSndStartStream(0, 0, 0, 2);
                }
            }
        }
        if (dialog->fadeInTimer < 8)
        {
            dialog->fadeInTimer = dialog->fadeInTimer + 1;
        }
        else if ((~dialog->flags & 0x10) != 0)
        {
            dialog->flags |= 0x10;
        }
        if ((dialog->flags & 8) != 0)
        {
            s32 fadeOut = dialog->fadeOutTimer + 1;
            dialog->fadeOutTimer = fadeOut;
            if (fadeOut == 4)
            {
                FUN_0025cd30();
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

        FUN_0025ce30(252.0f, 302.0f, dialog->titleNode);
        textStartX = cursorX + 30.0f;
        FUN_0025cdb0(dialog->yesNode, textStartX, cursorY - 5.0f);
        yesWidth = frFontNodeWidth(dialog->yesNode);
        FUN_0025cdb0(dialog->noNode, 30.0f + (25.0f + (textStartX + (f32)yesWidth)),
                     cursorY - 5.0f);
        titleAlpha = 255.0f * titleAlpha * fadeOutAlpha;
        yesColor = (u8)titleAlpha;
        yesColor |= 0xffffff00u;
        thunk_FUN_003b0e54(dialog->titleNode, yesColor);

        optionAlpha = (255.0f * fadeOutAlpha) * optionFade;
        noColor = (u8)optionAlpha;
        noColor |= 0xffffff00u;
        thunk_FUN_003b0e54(dialog->yesNode, noColor);
        thunk_FUN_003b0e54(dialog->noNode, noColor);

        frame = (BpTexFrameData*)func_0021cca0(tex0, dialog->bgLeftFrameId);
        layout.rect[0] = 32.0f;
        layout.rect[1] = 282.0f;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        func_0021d8e0(&dialog->bgSlots[0], layout.rect);
        layout.rect[0] = (f32)frame->width + 32.0f;
        layout.rect[1] = 282.0f;
        layout.rect[2] = 419.0f;
        layout.rect[3] = (f32)frame->height;
        func_0021d8e0(&dialog->bgSlots[1], layout.rect);

        frame = (BpTexFrameData*)func_0021cca0(tex0, dialog->bgRightFrameId);
        layout.rect[0] = 462.0f;
        layout.rect[1] = 282.0f;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        func_0021d8e0(&dialog->bgSlots[2], layout.rect);

        layout.color[0] = 0xff;
        layout.color[1] = 0xff;
        layout.color[2] = 0xff;
        layout.color[3] = (u8)titleAlpha;
        for (i = 0; i < 3; i++)
        {
            func_0021d950(&dialog->bgSlots[i], layout.color);
        }

        frame = (BpTexFrameData*)func_0021cca0(tex0, 0x59);
        layout.rect[0] = cursorX;
        layout.rect[1] = cursorY;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        func_0021d8e0(&dialog->btnSlots[0], layout.rect);

        frame = (BpTexFrameData*)func_0021cca0(tex0, 0x5a);
        noWidth = frFontNodeWidth(dialog->yesNode);
        layout.rect[0] = textStartX + (f32)noWidth + 25.0f;
        layout.rect[1] = cursorY;
        layout.rect[2] = (f32)frame->width;
        layout.rect[3] = (f32)frame->height;
        func_0021d8e0(&dialog->btnSlots[1], layout.rect);

        layout.color[0] = 0xff;
        layout.color[1] = 0xff;
        layout.color[2] = 0xff;
        layout.color[3] = (u8)optionAlpha;
        for (i = 0; i < 2; i++)
        {
            func_0021d950(&dialog->btnSlots[i], layout.color);
        }
    }
}

// FUN_0025c9c0
void FUN_0025c9c0(void)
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

        frame = func_0021cca0(tex0, dialog->bgLeftFrameId);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_0021cce0(frame));

        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);

        RwIm2DRenderTriangle(dialog->bgSlots[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->bgSlots[0].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(dialog->bgSlots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->bgSlots[1].vertices, 4, 0, 2, 3);

        frame = func_0021cca0(tex0, dialog->bgRightFrameId);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_0021cce0(frame));
        RwIm2DRenderTriangle(dialog->bgSlots[2].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->bgSlots[2].vertices, 4, 0, 2, 3);

        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);

        frame = func_0021cca0(tex0, 0x59);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_0021cce0(frame));
        RwIm2DRenderTriangle(dialog->btnSlots[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->btnSlots[0].vertices, 4, 0, 2, 3);

        frame = func_0021cca0(tex0, 0x5a);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, func_0021cce0(frame));
        RwIm2DRenderTriangle(dialog->btnSlots[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(dialog->btnSlots[1].vertices, 4, 0, 2, 3);

        FUN_003b1360(dialog->titleNode, 1, 0);
        FUN_003b1360(dialog->yesNode, 1, 0);
        FUN_003b1360(dialog->noNode, 1, 0);
    }
}

// FUN_0025cd30
void FUN_0025cd30(void)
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
void FUN_0025cdb0(FrFontLineLayout* node, f32 x, f32 y)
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
    FUN_003b1c40((s32)(x * 16.0f), (s32)(y * 8.0f), lastNode);
}

// FUN_0025ce30
void FUN_0025ce30(f32 x, f32 y, FrFontLineLayout* node)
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
    FUN_003b1c90((s32)(x * 16.0f), (s32)(y * 8.0f), lastNode);
}

// FUN_0025ceb0
s32 FUN_0025ceb0(FrFontLineLayout* node)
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
    return FUN_003b1a90(lastNode);
}

// FUN_0025cf00
void FUN_0025cf00(BpRushWork* work)
{
    work->flags = 0;
    gBpRushWork = work;
}

// FUN_0025cf10
void FUN_0025cf10(void)
{
    gBpRushWork = 0;
}


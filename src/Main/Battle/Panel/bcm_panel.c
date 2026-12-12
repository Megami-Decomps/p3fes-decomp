#include "Main/Battle/Cmd/bp_res.h"
#include "rw/std/stdlib.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "include_asm.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "Main/Battle/Panel/bpp_panel.h"
#include "Kosaka/k_assert.h"
#include "tmx.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "Main/Battle/Result/bp_ifont.h"
#include "Main/Battle/Panel/bcm_panel.h"
#include "frFont.h"
#include "libm.h"
#include "Battle/btlTarget.h"
#include "libc.h"
#include "Main/Battle/Panel/bp_rootIds.h"
#include "Main/Battle/Cmd/bcm_ids.h"

static BcmPanel* sBcmPanel;





extern f32 sqrtf(f32 value);


// Header of the sprite file the panel textures are built from

// 8 bytes. Table entry pointing at a raster or frame inside the sprite file

// Frame record inside the sprite file




/* W357 measured bpTexCreateFromSpr: optimization_level 3 nd121/556B -> nd0/556B. */

#pragma optimization_level 3
#pragma push
/*
 * Retail orders the raster/frame pointer arithmetic differently from MWCCPS2.
 * The reconstructed allocation, raster loop, frame fields, and color loop are complete.
 */
/* Residual: retail keeps the entry jump of the four-colour loop (nd 146); a plain loop folds it because the trip count is constant, only a jump into the loop test reproduces it. */
#pragma pop
#pragma optimization_level 2
#pragma opt_common_subs on


/* Retail 0x0021ec40-0x0021f080: TMX format selection, palette upload, and
 * format-specific row-major pixel copies. */
// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_0021F0C0
void bcmPanelInit(BcmPanel* work)
{
    BcmPanel* panel;
    s32 i;
    u32* itemFlag;

    K_ASSERT(sBcmPanel == NULL, 0xee);
    panel = work;
    panel->flags = 0;
    panel->flags2 = 0;
    for (i = 0; i < 7; i++)
    {
        itemFlag = &panel->itemFlags[i];
        *itemFlag = 0;
    }
    sBcmPanel = panel;
}

// FUN_0021F140
void bcmPanelDestroy(void)
{
    sBcmPanel = NULL;
}



// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_0021F150
void bcmPanelOpen(u32 selection)
{
    BcmPanel* panel;
    void* texture;
    void* frame;
    s32 i;
    u32* itemFlag;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = (BcmPanel*)sBcmPanel;
    texture = bpResGetTexture(0);
    K_ASSERT((~panel->flags) & 1, 0x103);
    panel->flags &= ~0x10;
    if (btlTargetCanToggleRush() == 0)
    {
        panel->flags |= BCM_PANEL_FLAG_HIDE_RUSH_HINT;
    }
    frame = bpTexGetFrame(texture, 0x10);
    bpTexSetQuadFrame(panel->slot0010.vertices, frame);
    frame = bpTexGetFrame(texture, 0x1b);
    bpTexSetQuadFrame(panel->slot0110.vertices, frame);
    frame = bpTexGetFrame(texture, 0x1c);
    bpTexSetQuadFrame(panel->slot0210.vertices, frame);
    frame = bpTexGetFrame(texture, 0x22);
    bpTexSetQuadFrame(panel->slot1430.vertices, frame);
    frame = bpTexGetFrame(texture, 0x0e);
    bpTexSetQuadFrame(panel->slot0310.vertices, frame);
    frame = bpTexGetFrame(texture, (s32)selection);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    for (i = 0; i < 7; i++)
    {
        itemFlag = &panel->itemFlags[i];
        if (*itemFlag & 1)
        {
            frame = bpTexGetFrame(texture, 0x11);
        }
        else
        {
            frame = bpTexGetFrame(texture, 0x41);
        }
        bpTexSetQuadFrame(panel->slotsF[i].vertices, frame);
    }
    for (i = 0; i < 7; i++)
    {
        frame = bpTexGetFrame(texture, i + 0x14);
        bpTexSetQuadFrame(panel->slotsG[i].vertices, frame);
    }
    bcmPanelInitHintIconQuads();
    panel->curSel = selection;
    panel->prevSel = 0xffffffff;
    panel->curTab = 0;
    panel->prevTab = 0xffffffff;
    panel->mode = 0;
    panel->flags |= BCM_PANEL_FLAG_BUILT;
}

// FUN_0021f3c0
void bcmPanelClose(void)
{
    u32* words;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    words = (u32*)sBcmPanel;
    words[0] &= ~1;
}

extern void bcmPanelDrawListFrame(void);
extern void bcmPanelDrawOverlayFrame(void);
extern void bcmPanelDrawConfirmedPanelLayout(void);

/* measured: opt_loop_invariants on, nd 4439 -> 0, retains the shared slot
 * base per orbit entry. opt_lifetimes on, nd 4 -> 0, gives the rotation
 * coordinates and the backdrop position their retail lifetimes. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0021f410
void bcmPanelDraw(void)
{
    BcmPanel *panel;
    void *atlas;
    const BpTexFrameData *frame;
    f32 quad[4][2];
    f32 rect[4];
    u8 color[4];
    f32 backgroundX;
    f32 backgroundY;
    f32 angle;
    f32 fade;
    f32 opacity;
    f32 centerX;
    f32 centerY;
    f32 commandX;
    f32 arcCenterX;
    f32 arcCenterY;
    f32 arcRadius;
    f32 invisible;
    f32 left;
    f32 top;
    f32 right;
    f32 bottom;
    f32 phase;
    f32 orbitAngle;
    f32 arcX;
    f32 arcY;
    f32 motion;
    f32 commandY;
    f32 selectShade;
    f32 brightness;
    s32 i, timer, iconIndex;
    u32 tab;
    f32 x, y;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    atlas = bpResGetTexture(0);
    K_ASSERT((panel->flags & 1) != 0, 0x151);
    opacity = panel->weight;
    bcmPanelDrawHints();
    switch (panel->mode) {
    case 1:
    case BCM_PANEL_MODE_CURSOR_UP:
    case BCM_PANEL_MODE_CURSOR_RESET:
        timer = panel->cursorFrame;
        if ((s32) timer < 4) {
            panel->cursorFrame = timer + 1;
        }
        break;
    case BCM_PANEL_MODE_TAB_TRANSITION:
        timer = panel->transitionFrame;
        if ((s32) timer < 3) {
            panel->transitionFrame = timer + 1;
        }
        if (panel->transitionFrame == 3) {
            panel->flags &= ~2;
        }
        break;
    case BCM_PANEL_MODE_OVERLAY_OPEN:
    case BCM_PANEL_MODE_OVERLAY_CLOSE:
        timer = panel->overlayFrame;
        if ((s32) timer < 6) {
            panel->overlayFrame = timer + 1;
        }
        if (panel->overlayFrame == 6) {
            panel->flags &= ~8;
        }
        break;
    }
    /* Menu entry and transitions keep curTab in 0..4; retail has no fallback position. */
    switch (panel->mode) {
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            timer = panel->transitionFrame;
            centerX = 61.5f + ((41.5f * (f32)timer) / 3.0f);
            centerY = 388.5f + ((-27.5f * (f32)timer) / 3.0f);
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            timer = panel->transitionFrame;
            centerX = 103.0f + ((-41.5f * (f32)timer) / 3.0f);
            centerY = 361.0f + ((27.5f * (f32)timer) / 3.0f);
            break;
        default:
            K_ASSERT(0, 0x185);
            break;
        }
        break;
    default:
        switch (panel->curTab) {
        case 0:
            centerX = 103.0f;
            centerY = 361.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            centerX = 61.5f;
            centerY = 388.5f;
            break;
        }
        break;
    }
    /* Place the backdrop and the two selected command quads. */
    arcCenterX = (160.0f + centerX) - 103.0f;
    arcCenterY = (361.0f + centerY) - 361.0f;
    backgroundX = centerX;
    backgroundX -= 62.5f;
    backgroundY = centerY - 62.5f;
    frame = bpTexGetFrame(atlas, 0x10);
    rect[0] = backgroundX;
    rect[1] = backgroundY;
    rect[2] = (f32) frame->width;
    rect[3] = (f32) frame->height;
    bpTexSetQuadRect(panel->slot0010.vertices, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    backgroundY = 255.0f * opacity;
    color[3] = (u8)backgroundY;
    bpTexSetQuadColor(panel->slot0010.vertices, color);
    switch (panel->mode) {
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            timer = panel->transitionFrame;
            commandX = 82.0f + ((-68.0f * (f32)timer) / 3.0f);
            commandY = 369.0f + ((-23.0f * (f32)timer) / 3.0f);
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            timer = panel->transitionFrame;
            commandX = 14.0f + ((68.0f * (f32)timer) / 3.0f);
            commandY = 346.0f + ((23.0f * (f32)timer) / 3.0f);
            break;
        }
        break;
    default:
        switch (panel->curTab) {
        case 0:
            commandX = 14.0f;
            commandY = 346.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            commandX = 82.0f;
            commandY = 369.0f;
            break;
        }
        break;
    }
    frame = bpTexGetFrame(atlas, panel->curSel);
    rect[0] = commandX;
    rect[1] = commandY;
    rect[2] = (f32) frame->width;
    rect[3] = (f32) frame->height;
    bpTexSetQuadRect(panel->slotA.vertices, rect);
    switch (panel->mode) {
    case 1:
    case BCM_PANEL_MODE_CURSOR_UP:
    case BCM_PANEL_MODE_CURSOR_RESET:
        if (panel->cursorFrame != 4) {
            frame = bpTexGetFrame(atlas, panel->prevSel);
            rect[0] = commandX;
            rect[1] = commandY;
            rect[2] = (f32) frame->width;
            rect[3] = (f32) frame->height;
            bpTexSetQuadRect(panel->slotB.vertices, rect);
        }
        break;
    default:
        frame = bpTexGetFrame(atlas, panel->curSel);
        rect[0] = commandX;
        rect[1] = commandY;
        rect[2] = (f32) frame->width;
        rect[3] = (f32) frame->height;
        bpTexSetQuadRect(panel->slotB.vertices, rect);
        break;
    }
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    switch (panel->mode) {
    case 1:
    case BCM_PANEL_MODE_CURSOR_UP:
    case BCM_PANEL_MODE_CURSOR_RESET:
        commandY = 4.0f;
        if (panel->itemFlags[panel->curSel] & BCM_WHEEL_ITEM_ENABLED) {
            fade = (f32)(s32)panel->cursorFrame / commandY;
        } else {
            fade = (0.5f * (f32)(s32)panel->cursorFrame) / commandY;
        }
        color[3] = (u8)(255.0f * fade * opacity);
        bpTexSetQuadColor(panel->slotA.vertices, color);
        fade = (f32)(4 - (s32)panel->cursorFrame) / commandY;
        color[3] = (u8)(255.0f * fade * opacity);
        bpTexSetQuadColor(panel->slotB.vertices, color);
        break;
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            color[3] = (u8)(255.0f * ((f32)(s32)panel->transitionFrame / 3.0f) * opacity);
            bpTexSetQuadColor(panel->slotA.vertices, color);
            fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
            color[3] = (u8)(255.0f * fade * opacity);
            bpTexSetQuadColor(panel->slotB.vertices, color);
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            color[3] = (u8)(255.0f * ((f32)(3 - (s32)panel->transitionFrame) / 3.0f) * opacity);
            bpTexSetQuadColor(panel->slotA.vertices, color);
            fade = (f32)(s32)panel->transitionFrame / 3.0f;
            color[3] = (u8)(255.0f * fade * opacity);
            bpTexSetQuadColor(panel->slotB.vertices, color);
            break;
        }
        break;
    default:
        switch (panel->curTab) {
        case 0:
            color[3] = (u8)backgroundY;
            bpTexSetQuadColor(panel->slotA.vertices, color);
            fade = 0.0f;
            color[3] = (u8)(fade * opacity);
            bpTexSetQuadColor(panel->slotB.vertices, color);
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            invisible = 0.0f;
            color[3] = (u8)(invisible * opacity);
            bpTexSetQuadColor(panel->slotA.vertices, color);
            fade = 1.0f;
            color[3] = (u8)(255.0f * fade * opacity);
            bpTexSetQuadColor(panel->slotB.vertices, color);
            break;
        }
        break;
    }
    /* Update the three independently rotated overlays. */
    frame = bpTexGetFrame(atlas, 0x1B);
    switch (panel->mode) {
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            angle = (0.7853982f * (f32)(3 - (s32)panel->transitionFrame)) / 3.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            angle = (0.7853982f * (f32)(s32)panel->transitionFrame) / 3.0f;
            break;
        }
        break;
    default:
        switch (panel->curTab) {
        case 0:
            angle = 0.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            angle = 0.7853982f;
            break;
        }
        break;
    }
    left = (centerX - 91.0f) - 0.5f;
    top = (centerY - 90.0f) - 0.5f;
    quad[0][0] = left;
    quad[0][1] = top;
    right = left + (f32) frame->width;
    quad[1][0] = right;
    quad[1][1] = top;
    quad[2][0] = right;
    bottom = top + (f32) frame->height;
    quad[2][1] = bottom;
    quad[3][0] = left;
    quad[3][1] = bottom;
    {
        s32 translateIn;
        for (translateIn = 0; translateIn < 4; translateIn++) {
            quad[translateIn][0] -= centerX;
            quad[translateIn][1] -= centerY;
        }
    }
    {
        s32 rotateCorner;
        for (rotateCorner = 0; rotateCorner < 4; rotateCorner++) {
            f32 sine;
            f32 cosine;
            f32 rotatedX;
            f32 rotatedY;

            x = quad[rotateCorner][0];
            y = quad[rotateCorner][1];
            sine = sinf(angle);
            cosine = cosf(angle);
            rotatedX = x * cosine - y * sine;
            sine = sinf(angle);
            rotatedY = y * cosf(angle) + x * sine;
            quad[rotateCorner][0] = rotatedX;
            quad[rotateCorner][1] = rotatedY;
        }
    }
    {
        s32 translateOut;
        for (translateOut = 0; translateOut < 4; translateOut++) {
            quad[translateOut][0] += centerX;
            quad[translateOut][1] += centerY;
        }
    }
    bpTexSetQuadCorners(panel->slot0110.vertices, &quad[0][0]);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)backgroundY;
    bpTexSetQuadColor(panel->slot0110.vertices, color);
    frame = bpTexGetFrame(atlas, 0x1C);
    left = (centerX - 79.0f) - 0.5f;
    top = (centerY - 85.0f) - 0.5f;
    quad[0][0] = left;
    quad[0][1] = top;
    right = left + (f32) frame->width;
    quad[1][0] = right;
    quad[1][1] = top;
    quad[2][0] = right;
    bottom = top + (f32) frame->height;
    quad[2][1] = bottom;
    quad[3][0] = left;
    quad[3][1] = bottom;
    {
        s32 translateIn;
        for (translateIn = 0; translateIn < 4; translateIn++) {
            quad[translateIn][0] -= centerX;
            quad[translateIn][1] -= centerY;
        }
    }
    {
        s32 rotateCorner;
        for (rotateCorner = 0; rotateCorner < 4; rotateCorner++) {
            f32 sine;
            f32 cosine;
            f32 rotatedX;
            f32 rotatedY;

            x = quad[rotateCorner][0];
            y = quad[rotateCorner][1];
            sine = sinf(angle);
            cosine = cosf(angle);
            rotatedX = x * cosine - y * sine;
            sine = sinf(angle);
            rotatedY = y * cosf(angle) + x * sine;
            quad[rotateCorner][0] = rotatedX;
            quad[rotateCorner][1] = rotatedY;
        }
    }
    {
        s32 translateOut;
        for (translateOut = 0; translateOut < 4; translateOut++) {
            quad[translateOut][0] += centerX;
            quad[translateOut][1] += centerY;
        }
    }
    bpTexSetQuadCorners(panel->slot0210.vertices, &quad[0][0]);
    switch (panel->mode) {
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            fade = (f32)(s32)panel->transitionFrame / 3.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
            break;
        }
        break;
    default:
        switch (panel->curTab) {
        case 0:
            fade = 1.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            fade = 0.0f;
            break;
        }
        break;
    }
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * fade * opacity);
    bpTexSetQuadColor(panel->slot0210.vertices, color);
    frame = bpTexGetFrame(atlas, 0x22);
    switch (panel->mode) {
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            angle = (-0.12566371f) + (((-1.5707964f) * (f32)(s32)panel->transitionFrame) / 3.0f);
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            angle = (-0.12566371f) + (((-1.5707964f) * (f32)(3 - (s32)panel->transitionFrame)) / 3.0f);
            break;
        }
        break;
    default:
        angle = (-0.12566371f);
        break;
    }
    left = (centerX - 50.0f) - 0.5f;
    top = (centerY - 30.0f) - 0.5f;
    quad[0][0] = left;
    quad[0][1] = top;
    right = left + (f32) frame->width;
    quad[1][0] = right;
    quad[1][1] = top;
    quad[2][0] = right;
    bottom = top + (f32) frame->height;
    quad[2][1] = bottom;
    quad[3][0] = left;
    quad[3][1] = bottom;
    {
        s32 translateIn;
        for (translateIn = 0; translateIn < 4; translateIn++) {
            quad[translateIn][0] -= centerX;
            quad[translateIn][1] -= centerY;
        }
    }
    {
        s32 rotateCorner;
        for (rotateCorner = 0; rotateCorner < 4; rotateCorner++) {
            f32 sine;
            f32 cosine;
            f32 rotatedX;
            f32 rotatedY;

            x = quad[rotateCorner][0];
            y = quad[rotateCorner][1];
            sine = sinf(angle);
            cosine = cosf(angle);
            rotatedX = x * cosine - y * sine;
            sine = sinf(angle);
            rotatedY = y * cosf(angle) + x * sine;
            quad[rotateCorner][0] = rotatedX;
            quad[rotateCorner][1] = rotatedY;
        }
    }
    {
        s32 translateOut;
        for (translateOut = 0; translateOut < 4; translateOut++) {
            quad[translateOut][0] += centerX;
            quad[translateOut][1] += centerY;
        }
    }
    bpTexSetQuadCorners(panel->slot1430.vertices, &quad[0][0]);
    switch (panel->mode) {
    case BCM_PANEL_MODE_TAB_TRANSITION:
        switch (panel->curTab) {
        case 0:
            fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            fade = (f32)(s32)panel->transitionFrame / 3.0f;
            break;
        }
        break;
    default:
        switch (panel->curTab) {
        case 0:
            fade = 0.0f;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            fade = 1.0f;
            break;
        }
        break;
    }
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * fade * opacity);
    bpTexSetQuadColor(panel->slot1430.vertices, color);
    /* Position the icon and label against the same orbit center. */
    iconIndex = 0;
    arcRadius = 57.0f;
    arcRadius = -arcRadius;
    for (; iconIndex < 7; iconIndex++) {
        f32 spriteX, spriteY;
        BpTexFrameData *icon;
        BpTexFrameData *label;
        switch (panel->mode) {
        case 1:
            motion = (f32)(s32)panel->cursorFrame / 4.0f;
            phase = ((1.0f + ((f32) iconIndex - (f32)(s32)panel->curSel)) - motion) / 7.0f;
            break;
        case BCM_PANEL_MODE_CURSOR_UP:
            motion = (f32)(s32)panel->cursorFrame / 4.0f;
            phase = (motion + (((f32) iconIndex - (f32)(s32)panel->curSel) - 1.0f)) / 7.0f;
            break;
        default:
            phase = ((f32) iconIndex - (f32)(s32)panel->curSel) / 7.0f;
            break;
        }
        orbitAngle = 3.1415927f * (2.0f * phase);
        arcX = arcRadius * cosf(orbitAngle);
        arcY = arcRadius * sinf(orbitAngle);
        if (panel->itemFlags[iconIndex] & BCM_WHEEL_ITEM_ENABLED) {
            icon = bpTexGetFrame(atlas, 0x11);
        } else {
            icon = bpTexGetFrame(atlas, 0x41);
        }
        spriteX = arcX - (f32)(icon->width / 2);
        spriteY = arcY - (f32)(icon->height / 2);
        spriteX += arcCenterX;
        spriteY += arcCenterY;
        rect[0] = spriteX;
        rect[1] = spriteY;
        rect[2] = (f32) icon->width;
        rect[3] = (f32) icon->height;
        bpTexSetQuadRect(panel->slotsF[iconIndex].vertices, rect);
        label = bpTexGetFrame(atlas, iconIndex + 0x14);
        spriteX = arcX - (f32)(label->width / 2);
        spriteY = arcY - (f32)(label->height / 2);
        spriteX += arcCenterX;
        spriteY += arcCenterY;
        rect[0] = spriteX;
        rect[1] = spriteY;
        rect[2] = (f32) label->width;
        rect[3] = (f32) label->height;
        bpTexSetQuadRect(panel->slotsG[iconIndex].vertices, rect);
    }
    switch (panel->curTab) {
    case 0:
        tab = panel->prevTab;
        if (tab == 2) {
            goto leavingTab; /* shared exit: switch adds branch/delay at 00220E60 (nd 3247); OR folds to a range; separate bodies diverge. */
        }
        if (tab == 1) {
            goto leavingTab; /* shared exit: switch adds branch/delay at 00220E60 (nd 3247); OR folds to a range; separate bodies diverge. */
        }
        if (tab == BCM_TAB_PERSONA) {
            goto leavingTab; /* shared exit: switch adds branch/delay at 00220E60 (nd 3247); OR folds to a range; separate bodies diverge. */
        }
        if (tab == BCM_TAB_OPERATION) {
        leavingTab:
            {
                timer = panel->transitionFrame;
                if (timer != 3) {
                    fade = (f32)timer / 3.0f;
                    break;
                }
            }
        }
        fade = 1.0f;
        break;
    case 1:
    case BCM_TAB_SKILL:
    case BCM_TAB_OPERATION:
    case BCM_TAB_PERSONA:
        fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
        break;
    }
    frame = bpTexGetFrame(atlas, 0xE);
    rect[0] = (126.0f + centerX) - 103.0f;
    rect[1] = (352.0f + centerY) - 361.0f;
    rect[2] = (f32) frame->width;
    rect[3] = (f32) frame->height;
    bpTexSetQuadRect(panel->slot0310.vertices, rect);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    /* Reuse the now-dead orbit coordinates for the color pass. */
    arcCenterY = 255.0f * fade;
    color[3] = (u8)(arcCenterY * opacity);
    bpTexSetQuadColor(panel->slot0310.vertices, color);
    for (i = 0; i < 7; i++) {
        f32 coefficient;
        switch (panel->mode) {
        case 1:
            centerY = (f32)(s32)panel->cursorFrame / 4.0f;
            phase = ((1.0f + ((f32) i - (f32) panel->curSel)) - centerY) / 7.0f;
            break;
        case BCM_PANEL_MODE_CURSOR_UP:
            centerY = (f32)(s32)panel->cursorFrame / 4.0f;
            phase = (centerY + (((f32) i - (f32) panel->curSel) - 1.0f)) / 7.0f;
            break;
        default:
            phase = ((f32) i - (f32) panel->curSel) / 7.0f;
            centerY = 1.0f;
            break;
        }
        orbitAngle = 3.1415927f * (2.0f * phase);
        arcX = arcRadius * cosf(orbitAngle);
        brightness = 57.0f;
        brightness = (65.0f + ((25.0f * (114.0f - (arcX + brightness))) / 114.0f)) / 100.0f;
        if (i == panel->curSel) {
            f32 labelAlpha;
            if (panel->itemFlags[i] & BCM_WHEEL_ITEM_ENABLED) {
                selectShade = 1.0f - centerY;
                coefficient = -204.0f;
                color[0] = (u8)(selectShade * coefficient + 255.0f);
                coefficient = -37.0f;
                color[1] = (u8)(selectShade * coefficient + 120.0f);
                coefficient = -85.0f;
                color[2] = (u8)(selectShade * coefficient + 175.0f);
                labelAlpha = 1.0f;
            } else {
                color[0] = 0x73;
                color[1] = 0x74;
                color[2] = 0x74;
                labelAlpha = 1.0f;
            }
            arcY = 255.0f * brightness;
            color[3] = (u8)(opacity * (arcY * labelAlpha));
            bpTexSetQuadColor(panel->slotsG[i].vertices, color);
            color[0] = 0xFF;
            color[1] = 0xFF;
            color[2] = 0xFF;
            color[3] = (u8)(opacity * (arcY * (1.0f - centerY)));
            bpTexSetQuadColor(panel->slotsF[i].vertices, color);
        } else if (i == panel->prevSel) {
            f32 labelAlpha;
            if (panel->itemFlags[i] & BCM_WHEEL_ITEM_ENABLED) {
                coefficient = -204.0f;
                color[0] = (u8)(centerY * coefficient + 255.0f);
                coefficient = -37.0f;
                color[1] = (u8)(centerY * coefficient + 120.0f);
                coefficient = -85.0f;
                color[2] = (u8)(centerY * coefficient + 175.0f);
                labelAlpha = 1.0f;
            } else {
                color[0] = 0x73;
                color[1] = 0x74;
                color[2] = 0x74;
                labelAlpha = 1.0f;
            }
            color[3] = (u8)(opacity * (labelAlpha * (255.0f * brightness * fade)));
            bpTexSetQuadColor(panel->slotsG[i].vertices, color);
            color[0] = 0xFF;
            color[1] = 0xFF;
            color[2] = 0xFF;
            color[3] = (u8)(opacity * (centerY * (arcCenterY * brightness)));
            bpTexSetQuadColor(panel->slotsF[i].vertices, color);
        } else {
            f32 labelAlpha;
            if (panel->itemFlags[i] & BCM_WHEEL_ITEM_ENABLED) {
                color[0] = 0x3C;
                color[1] = 0x5E;
                color[2] = 0x64;
                labelAlpha = 1.0f;
            } else {
                color[0] = 0x73;
                color[1] = 0x74;
                color[2] = 0x74;
                labelAlpha = 1.0f;
            }
            color[3] = (u8)(opacity * (arcCenterY * labelAlpha));
            bpTexSetQuadColor(panel->slotsG[i].vertices, color);
            color[0] = 0xFF;
            color[1] = 0xFF;
            color[2] = 0xFF;
            color[3] = (u8)(opacity * (arcCenterY * brightness));
            bpTexSetQuadColor(panel->slotsF[i].vertices, color);
        }
    }
    /* Dispatch the tab-specific panels after the common command ring. */
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
    case BCM_TAB_OPERATION:
    case BCM_TAB_PERSONA:
        bcmPanelDrawListFrame();
        break;
    case 0:
        tab = panel->prevTab;
        switch (tab) {
        default:
            if (tab != BCM_TAB_OPERATION) {
                break;
            }
        case BCM_TAB_PERSONA:
        case 1:
        case 2:
            if (panel->transitionFrame != 3) {
                bcmPanelDrawListFrame();
            }
            break;
        }
        break;
    }
    switch (panel->curTab) {
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 1:
            bcmPanelDrawOverlayFrame();
            break;
        case 0:
            if ((panel->overlayCloseState == 1) && (panel->overlayFrame != 6)) {
                bcmPanelDrawOverlayFrame();
            }
            break;
        }
        break;
    }
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
        switch (panel->overlayKind) {
        case 0:
        case BCM_OVERLAY_CONFIRMED_SKILL:
        case BCM_OVERLAY_CONFIRMED_ITEM:
            bcmPanelDrawConfirmedPanelLayout();
            break;
        }
        break;
    }
    tab = panel->curTab;
    if ((tab == 2) || ((tab == 0) && (panel->prevTab == BCM_TAB_SKILL) && ((s32) panel->transitionFrame < 3))) {
        bcmPanelDrawSkillList();
    } else if ((tab == 1) || ((tab == 0) && (panel->prevTab == 1) && ((s32) panel->transitionFrame < 3))) {
        bcmPanelDrawItemList();
    } else if ((tab == BCM_TAB_PERSONA) || ((tab == 0) && (panel->prevTab == BCM_TAB_PERSONA) && ((s32) panel->transitionFrame < 3))) {
        bcmPanelDrawPersonaList();
    } else if ((tab == BCM_TAB_OPERATION) || ((tab == 0) && (panel->prevTab == BCM_TAB_OPERATION) && ((s32) panel->transitionFrame < 3))) {
        bcmPanelDrawOperationList();
    }
    switch (panel->curTab) {
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 0:
            tab = panel->overlayCloseState;
            switch (tab) {
            default:
                if (tab != 2) {
                    break;
                }
            case 1:
                if ((s32)panel->overlayFrame < 6) {
                    bcmPanelDrawOverlayList();
                }
                break;
            }
            break;
        case 1:
        case 2:
            bcmPanelDrawOverlayList();
            break;
        }
        break;
    }
}
#pragma pop

/* Draw the texts of the command panel (the pass after bcmPanelDraw's quads).
 * Text pass of the panel: per flags2 layout calls the label/number drawing helpers (bcmPanelDrawListFrameQuads, bcmPanelDrawHintTexts,
 * bcmPanelDrawSkillTexts, bcmPanelDrawItemTexts, bcmPanelDrawPersonaTexts, bcmPanelDrawOperationTexts). */
// Provisional name: the pass also draws quads (name says Texts only; it is the render pass after bcmPanelDraw's layout pass)
// FUN_00221B60
void bcmPanelDrawTexts(void)
{
    BcmPanel* work;
    void* texture;
    s32 mask;
    void* currentFrame;
    void* previousFrame;
    void* frame;
    u32 mode;
    u32 sub;
    u32 timer;
    u32 i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = (BcmPanel*)sBcmPanel;
    texture = bpResGetTexture(0);
    K_ASSERT((work->flags & 1) != 0, 0x47b);

    mask = 0;
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (2));
    RwRenderStateSet(rwRENDERSTATECULLMODE, (2));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (0));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (1));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (0));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (1));
    bcmPanelDrawHintTexts();

    {
        frame = bpTexGetFrame(texture, 0x10);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slot0010.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot0010.vertices, 4, 0, 2, 3);

        frame = bpTexGetFrame(texture, 0x1b);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slot0110.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot0110.vertices, 4, 0, 2, 3);

        frame = bpTexGetFrame(texture, 0x1c);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slot0210.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot0210.vertices, 4, 0, 2, 3);

        frame = bpTexGetFrame(texture, 0x22);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slot1430.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot1430.vertices, 4, 0, 2, 3);
    }

    mode = work->mode;
    switch (mode)
    {
    case 1:
    case 2:
        frame = texture;
        currentFrame = bpTexGetFrame(frame, work->curSel);
        previousFrame = bpTexGetFrame(texture, work->prevSel);
        mask |= BCM_WHEEL_DRAW_SLOT_A;
        if (work->cursorFrame != 4)
        {
            mask |= BCM_WHEEL_DRAW_SLOT_B;
        }
        break;
    case 3:
        currentFrame = bpTexGetFrame(texture, work->curSel);
        previousFrame = bpTexGetFrame(texture, work->curSel + 7);
        sub = work->curTab;
        switch (sub)
        {
        case 0:
            mask |= BCM_WHEEL_DRAW_SLOT_A;
            if (work->transitionFrame != 3)
            {
                mask |= BCM_WHEEL_DRAW_SLOT_B;
            }
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            mask |= BCM_WHEEL_DRAW_SLOT_B;
            if (work->transitionFrame != 3)
            {
                mask |= BCM_WHEEL_DRAW_SLOT_A;
            }
            break;
        }
        break;
    default:
        sub = work->curTab;
        switch (sub)
        {
        case 0:
            currentFrame = bpTexGetFrame(texture, work->curSel);
            mask |= BCM_WHEEL_DRAW_SLOT_A;
            break;
        case 1:
        case BCM_TAB_SKILL:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            previousFrame = bpTexGetFrame(texture, work->curSel + 7);
            mask |= BCM_WHEEL_DRAW_SLOT_B;
            break;
        }
        break;
    }

    if ((mask & BCM_WHEEL_DRAW_SLOT_A) != 0)
    {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(currentFrame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slotA.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slotA.vertices, 4, 0, 2, 3);
    }
    if ((mask & BCM_WHEEL_DRAW_SLOT_B) != 0)
    {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(previousFrame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slotB.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slotB.vertices, 4, 0, 2, 3);
    }
    if ((~work->flags & 0x10) != 0)
    {
        frame = bpTexGetFrame(texture, 0x0e);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->slot0310.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot0310.vertices, 4, 0, 2, 3);
    }

    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    {
        u32* destination;
        u32* itemFlag;

        for (mask = 0; mask < 7; mask++)
        {
            itemFlag = &work->itemFlags[mask];
            if ((*itemFlag & 1) != 0)
            {
                frame = bpTexGetFrame(texture, 0x11);
            }
            else
            {
                frame = bpTexGetFrame(texture, 0x41);
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            destination = (u32*)(work->slotsF + mask);
            RwIm2DRenderTriangle((RwIm2DVertex *)(destination), 4, 0, 1, 2);
            RwIm2DRenderTriangle((RwIm2DVertex *)(destination), 4, 0, 2, 3);
        }
    }
    {
        u32* destination;
        s32 j;

        for (j = 0; j < 7; j++)
        {
            frame = bpTexGetFrame(texture, (s32)(j + 0x14));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            destination = (u32*)(work->slotsG + j);
            RwIm2DRenderTriangle((RwIm2DVertex *)(destination), 4, 0, 1, 2);
            RwIm2DRenderTriangle((RwIm2DVertex *)(destination), 4, 0, 2, 3);
        }
    }

    sub = work->curTab;
    switch (sub)
    {
    case BCM_TAB_OPERATION:
    case BCM_TAB_PERSONA:
        bcmPanelDrawListFrameQuads();
        break;
    case 0:
        if ((work->prevTab == BCM_TAB_PERSONA || work->prevTab == BCM_TAB_OPERATION) && work->transitionFrame != 3)
        {
            bcmPanelDrawListFrameQuads();
        }
        break;
    }
    sub = work->curTab;
    if (sub == BCM_TAB_SKILL ||
        (sub == 0 && work->prevTab == BCM_TAB_SKILL &&
         (s32)work->transitionFrame < 3))
    {
        switch (work->overlayKind)
        {
        case 0:
            bcmPanelDrawListFrameQuads();
            break;
        case BCM_OVERLAY_CONFIRMED_SKILL:
            bcmPanelDrawConfirmedPanel();
            break;
        }
        bcmPanelDrawSkillTexts();
    }
    else if (sub == 1 ||
             (sub == 0 && work->prevTab == 1 &&
              (s32)work->transitionFrame < 3))
    {
        switch (work->overlayKind)
        {
        case 0:
            bcmPanelDrawListFrameQuads();
            break;
        case BCM_OVERLAY_CONFIRMED_ITEM:
            bcmPanelDrawConfirmedPanel();
            break;
        }
        bcmPanelDrawItemTexts();
    }
    else if (sub == BCM_TAB_PERSONA ||
             (sub == 0 && work->prevTab == BCM_TAB_PERSONA &&
              (s32)work->transitionFrame < 3))
    {
        bcmPanelDrawPersonaTexts();
    }
    sub = work->curTab;
    if (sub == BCM_TAB_OPERATION ||
        (sub == 0 && work->prevTab == BCM_TAB_OPERATION && (s32)work->transitionFrame < 3))
    {
        bcmPanelDrawOperationTexts();
    }
    switch (work->curTab)
    {
    case BCM_TAB_OPERATION:
        switch (work->overlayKind)
        {
        case 1:
            bcmPanelDrawOverlayFrameQuads();
            break;
        case 0:
            if (work->overlayCloseState == 1 &&
                work->overlayFrame != 6)
            {
                bcmPanelDrawOverlayFrameQuads();
            }
            break;
        }
        break;
    }
    switch (work->curTab)
    {
    case BCM_TAB_OPERATION:
        switch (work->overlayKind)
        {
        case 0:
            if ((work->overlayCloseState == 1 || work->overlayCloseState == 2) &&
                (s32)work->overlayFrame < 6)
            {
                bcmPanelDrawOverlayTexts();
            }
            break;
        case 1:
        case 2:
            bcmPanelDrawOverlayTexts();
            break;
        }
        break;
    }
}

/* Wheel cursor moved by the Down button: start the move animation (mode 1).
 * Mode = 1, prevSel = curSel, curSel = sel, cursorFrame = 0 (bcmPanelDraw then counts cursorFrame to 4 for the wheel
 * motion). */
// FUN_002226F0
void bcmPanelMoveCursorDown(u32 sel)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->mode = 1;
    panel->prevSel = panel->curSel;
    panel->curSel = sel;
    panel->cursorFrame = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->prevSel);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
}
/*
 * The command panel stores all of its render records in one work area.  The
 * retail code uses the records as packed byte arrays; keeping the addressing
 * in these small helpers makes the state-machine routines below considerably
 * easier to audit than a collection of magic pointer casts.
 */









/* Removing this loses bcmPanelRefreshOperationRows (MATCH nd0 -> MISMATCH nd19) - measured W302. */



// FUN_002227B0
void bcmPanelMoveCursorUp(u32 sel)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->mode = 2;
    panel->prevSel = panel->curSel;
    panel->curSel = sel;
    panel->cursorFrame = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->prevSel);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
}

// FUN_00222870
void bcmPanelResetCursor(void)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->mode = 8;
    panel->prevSel = panel->curSel;
    panel->curSel = 0;
    panel->cursorFrame = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->prevSel);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
}

/* Start the tab transition that opens the Item list (flags2 = 1).
 * Flags |= 2, flags2 = 1 (record layout b = item rows per bp_panelWork.h), mode = 3 (tab transition), prevTab =
 * curTab, transitionFrame = 0, then bcmPanelRefreshItemRows. */
// FUN_00222930
void bcmPanelOpenItemList(void)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->flags |= BCM_PANEL_FLAG_TAB_TRANSITION;
    panel->flags2 = 0;
    panel->flags2 |= BCM_PANEL_LIST_ITEM;
    panel->mode = 3;
    panel->prevTab = panel->curTab;
    panel->curTab = 1;
    panel->transitionFrame = 0;
    panel->overlayKind = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->curSel + 7);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
    bcmPanelInitListFrameQuads();
    frame = bpTexGetFrame(table, 0x23);
    bpTexSetQuadFrame(panel->slotC.vertices, frame);
    frame = bpTexGetFrame(table, 0x23);
    bpTexSetQuadFrameMode(panel->slotD.vertices, frame, 1);
    bcmPanelRefreshItemRows();
}
/* Start the tab transition that opens the Skill list (flags2 = 2).
 * flags2 = 2 (record layout a = skill rows), mode = 3, transition start, then bcmPanelRefreshSkillRows. */
// FUN_00222A60
void bcmPanelOpenSkillList(void)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->flags |= BCM_PANEL_FLAG_TAB_TRANSITION;
    panel->flags2 = 0;
    panel->flags2 |= BCM_PANEL_LIST_SKILL;
    panel->mode = 3;
    panel->prevTab = panel->curTab;
    panel->curTab = 2;
    panel->transitionFrame = 0;
    panel->overlayKind = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->curSel + 7);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
    bcmPanelInitListFrameQuads();
    frame = bpTexGetFrame(table, 0x23);
    bpTexSetQuadFrame(panel->slotC.vertices, frame);
    frame = bpTexGetFrame(table, 0x23);
    bpTexSetQuadFrameMode(panel->slotD.vertices, frame, 1);
    bcmPanelRefreshSkillRows();
}

// Previous body was a wrong-helper stub unrelated to retail (1296B window).
// Rewritten from disasm: retail dispatches per-record state via a switch
// (case 0/2 shared, case 1 loops 4 quad slots), using the same
// rwGlobals.device.setRenderState/fpIm2DRenderTriangle vtable style as this file's other draw
// functions. Key finding: fpIm2DRenderTriangle must be re-cast to a fresh local
// inside both the state==1 loop and the case 0/2 body, matching retail's
// W389 measured first-use swap (slot0 before records): nd11/1292B -> nd16/1292B
// (window 1296B), reverted. Residual is the 2-variable register-bank swap
// (slot0/setQuad), unfixable per the declaration/statement-order floor.
/* measured: after typing the cost field, stage the cost-glyph array
 * and capacity before the unsigned formatter call (nd 11 -> 0). */
#pragma push
#pragma opt_dead_assignments off
/* Refresh the quads and digits of the Skill list rows.
 * For each record of layout a sets the icon quads (frames of atlas 0/6) and the cost digits with bpIFontSetNumber. */
// FUN_00222B90
void bcmPanelRefreshSkillRows(void)
{
    void*table0;
    void*resource;
    s32 i;
    void*table6;
    u32 state;
    BcmPanelRecordA* record;
    BcmPanelRecordA* records;
    BcmPanel* work;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    records = work->records.a;
    table6 = bpResGetTexture(6);
    K_ASSERT((work->flags2 & BCM_PANEL_LIST_SKILL) != 0, 0x60d);
    i = 0;
    while (i < work->recordCount) {
        record = records + i;
        state = record->state;
        switch (state) {
        case 0:
            resource = bpTexGetFrame(table0, 0x30);
            break;
        case 1:
            resource = bpTexGetFrame(table0, 0x31);
            break;
        }
        bpTexSetQuadFrame(record->icon.vertices, resource);
        {
            BcmPanelSlot* glyphs = record->cost;
            s32 capacity = ARRAY_SIZE(record->cost);
            bpIFontSetNumber(&glyphs->vertices, capacity, record->costValue, 1);
        }
        resource = bpTexGetFrame(table6, 0x2b);
        bpTexSetQuadFrame(record->badge.vertices, resource);
        i++;
    }
    if (work->skillIconVisible != 0) {
        resource = bpTexGetFrame(table6, work->skillIconIndex + 0x20);
        bpTexSetQuadFrame(work->slot6900.vertices, resource);
    }
}
#pragma pop

/* measured: after typing the item count, stage the two real cost glyphs
 * and their capacity before the unsigned formatter call (nd 11 -> 0). */
#pragma push
#pragma opt_dead_assignments off
/* Refresh the quads and digits of the Item list rows.
 * Same for layout b (item count digits through bpIFontSetNumber). */
// FUN_00222D60
void bcmPanelRefreshItemRows(void)
{
    void*table0;
    void*table6;
    s32 i;
    BcmPanel* work;
    BcmPanelRecordB* records;
    BcmPanelRecordB* record;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    table6 = bpResGetTexture(6);
    records = work->records.b;
    K_ASSERT((work->flags2 & BCM_PANEL_LIST_ITEM) != 0, 0x63c);
    i = 0;
    while (i < work->recordCount) {
        record = records + i;
        bpTexSetQuadFrame(record->icon.vertices, bpTexGetFrame(table0, 0x28));
        {
            BcmPanelSlot* digits = &record->text;
            s32 capacity = 2;
            bpIFontSetNumber(&digits->vertices, capacity, record->itemCount, 1);
        }
        bpTexSetQuadFrame(record->badge.vertices, bpTexGetFrame(table6, 0x1a));
        i++;
    }
    if (work->skillIconVisible != 0) {
        bpTexSetQuadFrame(work->slot6900.vertices,
                     bpTexGetFrame(table6, work->skillIconIndex + 0x20));
    }
}
#pragma pop

// FUN_00222ED0
void bcmPanelCloseList(void)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->flags |= BCM_PANEL_FLAG_TAB_TRANSITION;
    panel->mode = 3;
    panel->prevTab = panel->curTab;
    panel->curTab = 0;
    panel->transitionFrame = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->curSel + 7);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
}

/* W389 measured opt_dead_assignments off: nd1212/1760B -> nd1211/1748B (window 1792B). */
// FUN_00222FA0
void bcmPanelOpenOperationList(void)
{
    BcmPanel* panel;
    void*table;
    void*frame;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->flags |= BCM_PANEL_FLAG_TAB_TRANSITION;
    panel->flags2 = 0;
    panel->flags2 |= BCM_PANEL_LIST_OPERATION;
    panel->mode = 3;
    panel->prevTab = panel->curTab;
    panel->curTab = 3;
    panel->overlayKind = 0;
    panel->overlayCloseState = 0xffffffff;
    panel->transitionFrame = 0;
    panel->overlayFrame = 0;
    frame = bpTexGetFrame(table, panel->curSel);
    bpTexSetQuadFrame(panel->slotA.vertices, frame);
    frame = bpTexGetFrame(table, panel->curSel + 7);
    bpTexSetQuadFrame(panel->slotB.vertices, frame);
    bcmPanelInitListFrameQuads();
    frame = bpTexGetFrame(table, 0x24);
    bpTexSetQuadFrame(panel->slotC.vertices, frame);
    frame = bpTexGetFrame(table, 0x24);
    bpTexSetQuadFrameMode(panel->slotD.vertices, frame, 1);
    bcmPanelRefreshOperationRows();
}

// Previous body was a wrong-helper stub unrelated to retail (1120B window).
// Rewritten from disasm: retail draws each record's icon then 2 status
// quads (state==1 draws 4), then a table3 and table1 resource pair,
// using the same rwGlobals.device.setRenderState/fpIm2DRenderTriangle vtable style as this
// file's other draw functions; table3 is stack-spilled (not register-
// resident) since it's needed after many intervening calls.
// nd 153->705 raw obj-growth artifact (obj 1104B/1120B, was 248B wrong
// stub); content-diff (register-agnostic) confirms 100% correct call
// sequence/offsets/constants. Residual is that MWCC does not allocate a
// persistent register to the rwGlobals.device.setRenderState/fpIm2DRenderTriangle casts at any
// of the 4 sites here (recomputes transiently in $v0 instead), unlike
// the otherwise-identical pattern in bcmPanelDrawOperationTexts above - 6 declaration/
// statement-reorder attempts confirmed this is unfixable from C source.
/* measured: bcmPanelRefreshOperationRows nd 19 -> 0 */
#pragma optimization_level 1
/* Requires BCM_PANEL_LIST_OPERATION. Refresh the visible rows from atlas 0 without changing selection: member and
 * support rows use frame 0x2f in slot 0; All Members uses 0x29 in slots 0-1 and 0x2a in slots 2-3. */
// FUN_002230E0
void bcmPanelRefreshOperationRows(void)
{
    s32 j;
    BcmPanel* work;
    BcmPanelRecordC* records;
    BcmPanelRecordC* record;
    void*table0;
    s32 i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    records = work->records.c;
    K_ASSERT((work->flags2 & BCM_PANEL_LIST_OPERATION) != 0, 0x699);
    i = 0;
    while (i < work->recordCount) {
        record = records + i;
        switch (record->type) {
        case 0:
        case BCM_OPERATION_DISPLAY_SUPPORT:
            bpTexSetQuadFrame(record->slots[0].vertices,
                         bpTexGetFrame(table0, 0x2f));
            break;
        case 1:
            j = 0;
            while (j < 2) {
                bpTexSetQuadFrame(record->slots[j].vertices,
                             bpTexGetFrame(table0, 0x29));
                j++;
            }
            j = 2;
            while (j < 4) {
                bpTexSetQuadFrame(record->slots[j].vertices,
                             bpTexGetFrame(table0, 0x2a));
                j++;
            }
            break;
        }
        i++;
    }
}

/* measured: 00223290 nd 3033 without level 2, nd 2481 with constant
 * pullout, nd 1232 with propagation, and nd 1220 when rowY is initialized
 * with rowIndex * 26 instead of scaling the row index in a separate step; all
 * three settings with the staged displacement give nd 0. */
#pragma push
#pragma optimization_level 2
#pragma opt_pulloutconstants off
#pragma opt_propagation off
// FUN_00223290
void bcmPanelDrawOperationList(void)
{
    BcmPanel* work;
    BcmPanelRecords* records;
    void* atlas;
    BpTexFrameData* frame;
    RwV2d* origin;
    f32 rect[4];
    u8 color[4];
    f32 fade;
    f32 weight;
    u8 alpha;
    u32 white;
    u32 highlighted;
    u32 unselected;
    u32 dimmed;
    s32 reducedAlpha;
    s32 rowIndex;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    atlas = bpResGetTexture(0);
    records = &work->records;
    weight = work->weight;
    switch (work->curTab) {
    case BCM_TAB_OPERATION:
        switch (work->overlayKind) {
        case 0:
            if ((work->overlayCloseState == 1 || work->overlayCloseState == 2) && (s32)work->overlayFrame < 6) {
                fade = (f32)(s32)work->overlayFrame / 6.0f;
            } else {
                fade = (f32)(s32)work->transitionFrame / 3.0f;
            }
            break;
        case 1:
        case 2:
            fade = (f32)((6 - (s32)work->overlayFrame) / 6);
            break;
        }
        break;
    case 0:
        fade = (f32)((3 - (s32)work->transitionFrame) / 3);
        break;
    default:
        K_ASSERT(0, 0x6e5);
        break;
    }
    /* Invalid tab or phase paths leave the fade register unset in retail
     * (00223344 and 0022342C lead to the multiply at 0022343C). */
    alpha = (u8)(s32)(255.0f * fade * weight);
    origin = &work->detailOrigin;

    frame = bpTexGetFrame(atlas, 0x24);
    rect[0] = 47.0f + origin->x;
    rect[1] = 19.0f + origin->y + (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotC.vertices, rect);

    frame = bpTexGetFrame(atlas, 0x24);
    rect[0] = 47.0f + origin->x + (f32)frame->width;
    rect[1] = 19.0f + origin->y + (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = 312.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotD.vertices, rect);

    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = alpha;
    bpTexSetQuadColor(work->slotC.vertices, color);
    bpTexSetQuadColor(work->slotD.vertices, color);

    work->flags &= ~4u;
    switch (work->curTab) {
    case BCM_TAB_OPERATION:
        switch (work->overlayKind) {
        case 0:
            if ((work->overlayCloseState == 1 || work->overlayCloseState == 2) && (s32)work->overlayFrame < 6) {
                K_ASSERT((work->flags2 & BCM_PANEL_LIST_OPERATION) != 0, 0x711);
                {
                    BcmPanelRecordC* selected;
                    records->tail.labelColor = 0xffffff00u | alpha;
                    records->tail.descriptionColor = 0xff9d9d00u | (255 - alpha);
                    records->tail.iconColor = 0xffffff00u | (255 - alpha);
                    selected = &records->c[records->tail.current];
                    switch (selected->type) {
                    case 0:
                    case BCM_OPERATION_DISPLAY_SUPPORT:
                        records->tail.labelOrigin.x = 51.0f + origin->x;
                        {
                            f32 labelY = 19.0f + origin->y;
                            records->tail.labelOrigin.y = labelY + (f32)((s32)records->tail.current * 26);
                        }
                        break;
                    case 1:
                        records->tail.labelOrigin.x = (70.5f + (112.0f + origin->x)) - (f32)(frFontNodeWidth(selected->label) / 2);
                        {
                            f32 labelY = 19.0f + origin->y;
                            records->tail.labelOrigin.y = labelY + (f32)((s32)records->tail.current * 26);
                        }
                        break;
                    }
                    records->tail.descriptionOrigin.x = 171.0f + origin->x;
                    records->tail.descriptionOrigin.y = 19.0f + origin->y;
                    work->flags |= BCM_PANEL_FLAG_DRAW_OPERATION_TAIL;
                }
            }
            break;
        case 1:
        case 2:
            {
                BcmPanelRecordC* selected;
                records->tail.labelColor = 0xffffff00u | alpha;
                records->tail.descriptionColor = 0xff9d9d00u | (255 - alpha);
                records->tail.iconColor = 0xffffff00u | (255 - alpha);
                selected = &records->c[records->tail.current];
                switch (selected->type) {
                case 0:
                case BCM_OPERATION_DISPLAY_SUPPORT:
                    records->tail.labelOrigin.x = 51.0f + origin->x;
                    {
                        f32 labelY = 19.0f + origin->y;
                        records->tail.labelOrigin.y = labelY + (f32)((s32)records->tail.current * 26);
                    }
                    break;
                case 1:
                    records->tail.labelOrigin.x = (70.5f + (112.0f + origin->x)) - (f32)(frFontNodeWidth(selected->label) / 2);
                    {
                        f32 labelY = 19.0f + origin->y;
                        records->tail.labelOrigin.y = labelY + (f32)((s32)records->tail.current * 26);
                    }
                    break;
                }
                records->tail.descriptionOrigin.x = 171.0f + origin->x;
                records->tail.descriptionOrigin.y = 19.0f + origin->y;
                work->flags |= BCM_PANEL_FLAG_DRAW_OPERATION_TAIL;
            }
            break;
        }
        break;
    }
    if (work->flags & BCM_PANEL_FLAG_DRAW_OPERATION_TAIL) {
        frame = bpTexGetFrame(atlas, 0x2f);
        bpTexSetQuadFrame(records->tail.slot.vertices, frame);
        rect[0] = 178.0f + origin->x;
        rect[1] = 55.0f + origin->y;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(records->tail.slot.vertices, rect);
        color[0] = 255;
        color[1] = 255;
        color[2] = 255;
        color[3] = 255 - alpha;
        bpTexSetQuadColor(records->tail.slot.vertices, color);
    }

    rowIndex = 0;
    white = 0xffffff00u | alpha;
    highlighted = 0xbeffd200u | alpha;
    reducedAlpha = (alpha * 128) / 255;
    unselected = 0xcccccc00u | alpha;
    dimmed = 0x64cc6400u | alpha;
    for (; rowIndex < work->recordCount; rowIndex++) {
        BcmPanelRecordC* row = &records->c[rowIndex];
        FrFontLineLayout* label;
        FrFontLineLayout* description;
        u32 textColor;
        s32 rowY;
        s32 textY;
        switch (row->type) {
        case 0:
        case BCM_OPERATION_DISPLAY_SUPPORT:
            label = row->label;
            rect[0] = 51.0f + origin->x;
            textY = rowIndex * 26;
            rect[1] = 19.0f + origin->y + (f32)textY;
            if (rowIndex == work->listSelected - work->listScroll) {
                if (!row->selected) {
                    switch (row->type) {
                    case 0:
                        textColor = white;
                        break;
                    case BCM_OPERATION_DISPLAY_SUPPORT:
                        textColor = highlighted;
                        break;
                    }
                } else {
                    color[0] = 255;
                    color[1] = 255;
                    color[2] = 255;
                    color[3] = reducedAlpha;
                    textColor = ((u32)color[0] << 24) | ((u32)color[1] << 16) | ((u32)color[2] << 8) | color[3];
                }
            } else if (!row->selected) {
                switch (row->type) {
                case 0:
                    textColor = unselected;
                    break;
                case BCM_OPERATION_DISPLAY_SUPPORT:
                    textColor = dimmed;
                    break;
                }
            } else {
                color[0] = 255;
                color[1] = 255;
                color[2] = 255;
                color[3] = reducedAlpha;
                textColor = ((u32)color[0] << 24) | ((u32)color[1] << 16) | ((u32)color[2] << 8) | color[3];
            }
            frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);
            frFontSetListColor(label, textColor);

            description = row->description;
            rect[0] = 182.0f + origin->x;
            rowY = rowIndex;
            rowY *= 26;
            rect[1] = 19.0f + origin->y + (f32)rowY;
            frFontSetLinePosition(description, (s32)rect[0] * 16, (s32)rect[1] * 8);
            frFontSetListColor(description, textColor);
            frame = bpTexGetFrame(atlas, 0x2f);
            rect[0] = 171.0f + origin->x;
            rect[1] = 28.0f + origin->y + (f32)rowY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(row->slots[0].vertices, rect);
            color[0] = 255;
            color[1] = 255;
            color[2] = 255;
            color[3] = alpha;
            bpTexSetQuadColor(row->slots[0].vertices, color);
            break;
        case 1:
            label = row->label;
            rect[0] = (70.5f + (112.0f + origin->x)) - (f32)(frFontNodeWidth(label) / 2);
            textY = rowIndex * 26;
            rect[1] = 19.0f + origin->y + (f32)textY;
            if (rowIndex == work->listSelected - work->listScroll) {
                textColor = white;
            } else {
                textColor = unselected;
            }
            frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);
            frFontSetListColor(label, textColor);
            frame = bpTexGetFrame(atlas, 0x29);
            rect[0] = 79.0f + origin->x;
            rowY = rowIndex;
            rowY *= 26;
            rect[1] = 29.0f + origin->y + (f32)rowY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(row->slots[0].vertices, rect);
            rect[0] = 99.0f + origin->x;
            rect[1] = 29.0f + origin->y + (f32)rowY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(row->slots[1].vertices, rect);
            frame = bpTexGetFrame(atlas, 0x2a);
            rect[0] = 253.0f + origin->x;
            rect[1] = 29.0f + origin->y + (f32)rowY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(row->slots[2].vertices, rect);
            rect[0] = (f32)273 + origin->x;
            rect[1] = 29.0f + origin->y + (f32)rowY;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(row->slots[3].vertices, rect);
            {
                s32 part;
                for (part = 0; part < 4; part++) {
                    color[0] = 255;
                    color[1] = 255;
                    color[2] = 255;
                    color[3] = alpha;
                    bpTexSetQuadColor(row->slots[part].vertices, color);
                }
            }
            break;
        }
    }
}
#pragma pop

/* Draw the command backdrop, selected record detail, and visible command rows. */
#pragma optimization_level 2
// FUN_00224150
void bcmPanelDrawOperationTexts(void)
{
    BcmPanel *work;
    BcmPanelRecords *records;
    BcmPanelOverlay *overlay;
    BcmPanelRecordC *record;
    RwIm2DVertex *quadTarget;
    void *commandTextures;
    void *frame;
    RwRaster *texture;
    u32 selected;
    u32 state;
    s32 current;
    s32 i;
    s32 j;
    RwRenderStateSetFunc *setState;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    commandTextures = bpResGetTexture(0);
    records = &work->records;
    overlay = &work->overlay;

    frame = bpTexGetFrame(commandTextures, 0x23);
    setState = &rwGlobals.device.setRenderState;
    texture = bpTexGetFrameRaster(frame);
    (*setState)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 2, 3);

    /* RenderWare passes the packed GS TEST and ALPHA bitfields as state values. */
    if ((work->flags & BCM_PANEL_FLAG_DRAW_OPERATION_TAIL) != 0) {
        selected = records->tail.current;
        record = &records->c[selected];
        state = record->type;
        switch (state) {
        case 0:
            frame = bpTexGetFrame(commandTextures, 0x2f);
            texture = bpTexGetFrameRaster(frame);
            (*setState)(rwRENDERSTATETEXTURERASTER, texture);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(records->tail.slot.vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(records->tail.slot.vertices, 4, 0, 2, 3);
            break;
        case 1:
            break;
        }
        frFontDrawListEx(overlay->detailLabel, 1, 0);
        if (overlay->detailDescription != NULL) {
            frFontDrawListEx(overlay->detailDescription, 1, 0);
        }
    }

    for (i = 0; i < work->recordCount; ++i) {
        record = &records->c[i];
        state = record->type;
        switch (state) {
        case 0:
        case 2:
            current = work->listSelected - work->listScroll;
            if (i == current) {
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            } else {
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x42);
            }
            frFontDrawListEx(record->label, 1, 0);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            frFontDrawListEx(record->description, 1, 0);

            frame = bpTexGetFrame(commandTextures, 0x2f);
            texture = bpTexGetFrameRaster(frame);
            (*setState)(rwRENDERSTATETEXTURERASTER, texture);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(record->slots[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(record->slots[0].vertices, 4, 0, 2, 3);
            break;
        case 1:
            frFontDrawListEx(record->label, 1, 0);
            for (j = 0; j < 4; ++j) {
                if (j < 2) {
                    frame = bpTexGetFrame(commandTextures, 0x29);
                } else {
                    frame = bpTexGetFrame(commandTextures, 0x2a);
                }
                texture = bpTexGetFrameRaster(frame);
                (*setState)(rwRENDERSTATETEXTURERASTER, texture);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                quadTarget = record->slots[j].vertices;
                RwIm2DRenderTriangle(quadTarget, 4, 0, 1, 2);
                RwIm2DRenderTriangle(quadTarget, 4, 0, 2, 3);
            }
            break;
        }
    }
}

// Previous body used bcm_panel_read/write's wrong work-relative base for
// the 0x55c/0x550 count/progress fields (should be overlay0-relative,
// same bug class as bcmPanelDrawOperationTexts/bcmPanelDrawPersonaTexts) and fabricated the
// interpolated y-offset via raw integer bit-pattern arithmetic instead
// of retail's genuine float divide. The enlarged local rectangle preserves
// retail's 0x70-byte frame, while explicit temporaries preserve mul ordering.
// FUN_00224660
void bcmPanelOpenPersonaList(void)
{
    BcmPanel* work;
    BcmPanelRecordD* records;
    void*table0;
    void*table1;
    void*table3;
    s32 i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    table1 = bpResGetTexture(1);
    table3 = bpResGetTexture(3);
    records = work->records.d;
    work->flags |= BCM_PANEL_FLAG_TAB_TRANSITION;
    work->flags2 = 0;
    work->flags2 |= BCM_PANEL_LIST_PERSONA;
    work->mode = 3;
    work->prevTab = work->curTab;
    work->curTab = 4;
    work->transitionFrame = 0;
    bcmPanelInitListFrameQuads();
    bpTexSetQuadFrame(work->slotA.vertices,
                 bpTexGetFrame(table0, work->curSel));
    bpTexSetQuadFrame(work->slotB.vertices,
                 bpTexGetFrame(table0, work->curSel + 7));
    bpTexSetQuadFrame(work->slotC.vertices, bpTexGetFrame(table0, 0x24));
    bpTexSetQuadFrameMode(work->slotD.vertices, bpTexGetFrame(table0, 0x24), 1);
    bpTexSetQuadFrame(records[5].icon.vertices, bpTexGetFrame(table3, 0x13));
    bpTexSetQuadFrame(records[5].text.vertices, bpTexGetFrame(table1, 0x4b));
    i = 0;
    while (i < work->recordCount) {
        bpTexSetQuadFrame(records[i].icon.vertices,
                     bpTexGetFrame(table0, 0x44));
        i++;
    }
    bcmPanelRefreshPersonaRows();
}

// Previous body was a wrong-helper stub unrelated to retail (2128B window).
// Rewritten from disasm: retail computes a safe float-to-byte alpha via
// a magic-2^31 overflow-guarded cast, draws two frame quads, an N-slot
// overlay strip with a per-record colour switch, then (mode==3 only) a
// pair of icon draws whose x/y scale differs between the mode-0 (shift)
// and mode-1/2 (float multiply) paths despite sharing constants. obj
// 356B->2096B/2128B (98.5%); register-agnostic content-diff confirms
// correct call sequence/offsets/constants throughout. Residual is a
// handful of register-bank/scheduling floors, the largest being that
// the alpha byte does not keep a persistent register as far into the
// function as retail's build does at the two mode==3 tail call sites.
// FUN_00224860
void bcmPanelRefreshPersonaRows(void)
{
    BcmPanel* base;
    BcmPanelRecordD* records;
    s32 i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = sBcmPanel;
    bpResGetTexture(0);
    records = base->records.d;
    K_ASSERT((base->flags2 & BCM_PANEL_LIST_PERSONA) != 0, 0x88e);
    for (i = 0; i < base->recordCount; ++i) {
        BcmPanelRecordD* record = records + i;
        bpIFontSetNumber(&record->text.vertices, 2, record->level, 1);
    }
}

// FUN_00224940
void bcmPanelDrawPersonaList(void)
{
    BcmPanel* work;
    BcmPanelRecordD* records;
    void* atlas;
    void* numberAtlas;
    void* badgeAtlas;
    BpTexFrameData* frame;
    RwV2d* origin;
    f32 weight;
    f32 fade;
    u8 alpha;
    u32 textAlpha;
    u32 white;
    f32 rect[4];
    u8 color[4];
    BcmPanelRecordD* row;
    s32 rowIndex;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    atlas = bpResGetTexture(0);
    numberAtlas = bpResGetTexture(1);
    badgeAtlas = bpResGetTexture(3);
    records = work->records.d;
    weight = work->weight;
    switch (work->curTab) {
    case BCM_TAB_PERSONA:
        fade = (f32)(s32)work->transitionFrame / 3.0f;
        break;
    case 0:
        fade = (f32)(3 - (s32)work->transitionFrame) / 3.0f;
        break;
    default:
        K_ASSERT(0, 0x8b3);
        break;
    }
    /* If the invalid-tab assertion returns, the product at 00224A78
     * uses the incoming fade register. */
    alpha = (u8)(255.0f * fade * weight);

    origin = &work->detailOrigin;
    frame = bpTexGetFrame(atlas, 0x24);
    rect[0] = 47.0f + origin->x;
    rect[1] = 19.0f + origin->y + (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotC.vertices, rect);

    frame = bpTexGetFrame(atlas, 0x24);
    rect[0] = 47.0f + origin->x + (f32)frame->width;
    rect[1] = 19.0f + origin->y + (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = 312.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotD.vertices, rect);

    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = alpha;
    bpTexSetQuadColor(work->slotC.vertices, color);
    bpTexSetQuadColor(work->slotD.vertices, color);

    rowIndex = 0;
    textAlpha = alpha;
    white = 0xffffff00u | textAlpha;
    for (; rowIndex < work->recordCount; rowIndex++) {
        FrFontLineLayout* label;
        FrFontGlyphData* glyph;
        s32 rowY;
        u32 textColor;
        s32 digit;

        row = &records[rowIndex];
        label = row->label;
        rect[0] = 143.0f + origin->x;
        rowY = rowIndex * 26;
        rect[1] = 19.0f + origin->y + (f32)rowY;
        glyph = label->glyphs;
        if (glyph != NULL) {
            textColor = (glyph->color & 0xffffff00u) | textAlpha;
        } else {
            textColor = white;
        }
        frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);
        frFontSetListColor(label, textColor);

        frame = bpTexGetFrame(atlas, 0x44);
        rect[0] = 59.0f + origin->x;
        rect[1] = 30.0f + origin->y + (f32)rowY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(row->icon.vertices, rect);
        if (rowIndex == work->listSelected - work->listScroll) {
            color[0] = 245;
            color[1] = 245;
            color[2] = 255;
        } else {
            color[0] = 90;
            color[1] = 90;
            color[2] = 90;
        }
        color[3] = alpha;
        bpTexSetQuadColor(row->icon.vertices, color);

        rect[0] = 95.0f + origin->x;
        rect[1] = 30.0f + origin->y + (f32)rowY;
        bpIFontLayoutNumberCentered(&row->text.vertices, 2, row->level, 1, rect);
        if (rowIndex == work->listSelected - work->listScroll) {
            color[0] = 255;
            color[1] = 255;
            color[2] = 255;
        } else {
            color[0] = 90;
            color[1] = 90;
            color[2] = 90;
        }
        color[3] = alpha;
        for (digit = 0; digit < 2; digit++) {
            bpTexSetQuadColor((&row->slots[1] + digit)->vertices, color);
        }
    }

    origin = &work->detailOrigin;
    frame = bpTexGetFrame(badgeAtlas, 0x13);
    rect[0] = 264.0f + origin->x;
    rect[1] = 126.0f + origin->y;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(records[5].icon.vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = alpha;
    bpTexSetQuadColor(records[5].icon.vertices, color);

    frame = bpTexGetFrame(numberAtlas, 0x4b);
    rect[0] = (f32)287 + origin->x;
    rect[1] = 126.0f + origin->y;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(records[5].text.vertices, rect);
    color[0] = 255;
    color[1] = 255;
    color[2] = 255;
    color[3] = alpha;
    bpTexSetQuadColor(records[5].text.vertices, color);
}

/* measured: retail takes `&rwGlobals.device.setRenderState` / `.fpIm2DRenderTriangle` into a saved register for each draw group
 * (lui/addiu per group, `lw 0($s)` per call). The plain RwRenderStateSet / RwIm2DRenderTriangle macro form reloads through
 * rwGlobals with a displacement at every call (bcmPanelDrawPersonaTexts nd 578), so the slot addresses are held in locals: one pair for the
 * top and tail groups (both in the function block), one pair per record in the loop body, one per slot in the inner loop. */
// FUN_00225040
void bcmPanelDrawPersonaTexts(void)
{
    BcmPanel* work;
    BcmPanelRecordD* records;
    BcmPanelRecordD* record;
    void*table0;
    void*table1;
    void*table3;
    void*resource;
    RwRaster* texture;
    s32 i;
    s32 j;
    RwRenderStateSetFunc *setState;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    table1 = bpResGetTexture(1);
    table3 = bpResGetTexture(3);
    records = work->records.d;

    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    resource = bpTexGetFrame(table0, 0x23);
    setState = &rwGlobals.device.setRenderState;
    texture = bpTexGetFrameRaster(resource);
    (*setState)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 2, 3);

    for (i = 0; i < work->recordCount; ++i) {
        RwRenderStateSetFunc *setRecordState;

        record = records + i;
        frFontDrawListEx(record->label, 1, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

        resource = bpTexGetFrame(table0, 0x44);
        setRecordState = &rwGlobals.device.setRenderState;
        texture = bpTexGetFrameRaster(resource);
        (*setRecordState)(rwRENDERSTATETEXTURERASTER, texture);

        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 2, 3);

        texture = bpIFontGetTexture(1);
        (*setRecordState)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

        for (j = 0; j < 2; ++j) {
            BcmPanelSlot *slot = &record->text + j;

            RwIm2DRenderTriangle(slot->vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(slot->vertices, 4, 0, 2, 3);
        }
    }

    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    resource = bpTexGetFrame(table3, 0x13);
    setState = &rwGlobals.device.setRenderState;
    texture = bpTexGetFrameRaster(resource);
    (*setState)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle(records[5].icon.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(records[5].icon.vertices, 4, 0, 2, 3);

    resource = bpTexGetFrame(table1, 0x4b);
    texture = bpTexGetFrameRaster(resource);
    (*setState)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle(records[5].text.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(records[5].text.vertices, 4, 0, 2, 3);
}

/* Open the overlay list (tactics or support) above the Operation rows.
 * Asserts flags2 & 4, builds the overlay entries (atlas 0 frames) and bcmPanelRefreshOverlay. */
// FUN_002254A0
void bcmPanelOpenOverlay(void)
{
    BcmPanel* work;
    BcmPanelRecords* records;
    void*table0;
    u32 current;
    void*resource;
    BcmPanelRecordC* row;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    records = &work->records;
    table0 = bpResGetTexture(0);
    K_ASSERT((work->flags2 & BCM_PANEL_LIST_OPERATION) != 0, 0x973);
    current = work->listSelected - work->listScroll;
    records->tail.current = current;
    row = records->c + current;
    records->tail.description = row->description;
    work->mode = 4;
    work->overlayFrame = 0;
    work->flags |= BCM_PANEL_FLAG_OVERLAY_ANIMATING;
    work->overlayKind = 1;
    bcmPanelInitOverlayFrameQuads();
    resource = bpTexGetFrame(table0, 0x25);
    bpTexSetQuadFrame(work->slot4430.vertices, resource);
    resource = bpTexGetFrame(table0, 0x25);
    bpTexSetQuadFrameMode(work->slot4530.vertices, resource, 1);
    resource = bpTexGetFrame(table0, 0x2f);
    bpTexSetQuadFrame(records->tail.slot.vertices, resource);
    bcmPanelRefreshOverlay();
}

// Previous body was a wrong-helper stub (232B) unrelated to retail (1296B
// window). Rewritten from disasm: retail does a 9-entry jump-table
// resource dispatch + per-slot rwGlobals.device.setRenderState/fpIm2DRenderTriangle indirect-vtable
// quad-draw calls (matching bcmPanelDrawSkillTexts's style), not the guessed
// bcm_panel_* helpers. obj now 1292B/1296B; residual is a single
// register-bank choice (retail s3/mine s4 for `work`) cascading through
// the whole body - 2 declaration-order attempts had no effect (floor).
/* W389 measured opt_lifetimes on: nd562/1296B -> nd217/1280B (window 1296B). */
// FUN_002255F0
void bcmPanelCloseOverlay(void)
{
    BcmPanel* panel;
    void*table;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    panel->mode = 5;
    panel->overlayFrame = 0;
    panel->flags |= BCM_PANEL_FLAG_OVERLAY_ANIMATING;
    panel->overlayKind = 0;
    panel->overlayCloseState = 1;
}

/* Refresh the quads of the overlay list.
 * Places each overlay entry's quad (rect, scale) from overlay.selected/offset/count. */
// FUN_00225670 MATCHING
void bcmPanelRefreshOverlay(void)
{
    BcmPanel* work;
    BcmPanelOverlay* overlay0;
    BcmPanelOverlayEntry* overlayI;
    void*table0;
    void*resource;
    BpTexFrameData* frame;
    BpTexGeometry rect;
    f32 scale;
    f32 value;
    f32 offsetY;
    s32 i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    overlay0 = &work->overlay;
    for (i = 0; i < overlay0->count; ++i) {
        resource = bpTexGetFrame(table0, 0x29);
        overlayI = overlay0->entries + i;
        bpTexSetQuadFrame(overlayI->slot.vertices, resource);
    }
    frame = bpTexGetFrame(table0, 0x1d);
    {
        s32 count = overlay0->count;
        s32 progress = overlay0->progress;
        if (count < progress) {
            value = (f32)overlay0->offset;
            scale = 55.0f;
            offsetY = 36.0f + (value * scale) / (f32)(progress - count);
        } else {
            offsetY = 36.0f;
        }
    }
    rect[0] = 60.0f;
    rect[1] = 237.0f + offsetY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot3730.vertices, rect);
}

/* measured: bcmPanelDrawOverlayList opt_loop_invariants on, nd 1036 -> 0.
 * Row colour packing is invariant; detail labels pack their own colours. */
#pragma push
#pragma opt_loop_invariants on
// FUN_002257F0
void bcmPanelDrawOverlayList(void)
{
    BcmPanel* work;
    BcmPanelOverlay* overlay;
    BcmPanelOverlayEntry* entry;
    const RwV2d* rowOrigin;
    const RwV2d* detailOrigin;
    f32 weight;
    void* atlas;
    u32 mode;
    f32 fade;
    f32 scaledAlpha;
    u8 panelAlpha;
    u32 rowAlpha;
    u8 color[4];
    const BpTexFrameData* frame;
    f32 rect[4];
    f32 rightX;
    FrFontLineLayout* rowLabel;
    FrFontLineLayout* detailLabel;
    FrFontLineLayout* description;
    s32 i;
    u32 kind;
    u32 textColor;
    s32 rowOffset;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    atlas = bpResGetTexture(0);
    overlay = &work->overlay;
    weight = work->weight;
    rowOrigin = &work->rowOrigin;
    detailOrigin = &work->detailOrigin;

    mode = work->overlayKind;
    switch (mode) {
    case 1:
    case 2:
        fade = (f32)(s32)work->overlayFrame / 6.0f;
        break;
    case 0:
        fade = (f32)(6 - (s32)work->overlayFrame) / 6.0f;
        break;
    default:
        K_ASSERT(0, 0x9e0);
        /* If the assertion returns, retail uses the incoming $f20 for the product at 00225924. */
        break;
    }

    scaledAlpha = 255.0f * fade * weight;
    panelAlpha = (u8)scaledAlpha;

    frame = bpTexGetFrame(atlas, 0x24);
    rect[0] = 47.0f + rowOrigin->x;
    rect[1] = 19.0f + rowOrigin->y +
              (f32)((overlay->selected - overlay->offset) * 26);
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot4430.vertices, rect);

    frame = bpTexGetFrame(atlas, 0x24);
    rightX = 47.0f + rowOrigin->x;
    rightX += (f32)frame->width;
    rect[0] = rightX;
    rect[1] = 19.0f + rowOrigin->y +
              (f32)((overlay->selected - overlay->offset) * 26);
    rect[2] = 276.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot4530.vertices, rect);

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = panelAlpha;
    bpTexSetQuadColor(work->slot4430.vertices, color);
    bpTexSetQuadColor(work->slot4530.vertices, color);

    i = 0;
    rowAlpha = panelAlpha;
    for (; i < overlay->count; ++i) {
        entry = &overlay->entries[i];
        rowLabel = entry->label;

        rect[0] = 103.0f + rowOrigin->x;
        rowOffset = i * 26;
        rect[1] = 19.0f + rowOrigin->y + (f32)rowOffset;
        frFontSetLinePosition(rowLabel, (s32)rect[0] * 16, (s32)rect[1] * 8);

        kind = entry->kind;
        switch (kind) {
        case 0:
            if (i == overlay->selected - overlay->offset) {
                textColor = rowAlpha | 0xffffff00u;
            } else {
                textColor = rowAlpha | 0xcccccc00u;
            }
            break;
        case 2:
            if (i == overlay->selected - overlay->offset) {
                textColor = rowAlpha | 0xbeffd200u;
            } else {
                textColor = rowAlpha | 0x64cc6400u;
            }
            break;
        case 1:
            textColor = ((s32)(rowAlpha * 50) / 100) | 0xffffff00u;
            break;
        }
        /* The producers supply only kinds 0, 1 and 2. The retail default
         * retains the current $s6 at 00225C80 for an invalid kind. */
        frFontSetListColor(rowLabel, textColor);

        frame = bpTexGetFrame(atlas, 0x29);
        rect[0] = 86.0f + rowOrigin->x;
        rect[1] = 29.0f + rowOrigin->y + (f32)rowOffset;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(entry->slot.vertices, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = panelAlpha;
        bpTexSetQuadColor(entry->slot.vertices, color);
    }

    switch (work->curTab) {
    case BCM_TAB_OPERATION:
        mode = work->overlayKind;
        switch (mode) {
        case 0:
            if (work->overlayCloseState == 1 || work->overlayCloseState == 2) {
                if ((s32)work->overlayFrame < 6) {
                    K_ASSERT((work->flags2 & BCM_PANEL_LIST_OPERATION) != 0, 0xa38);

                    detailLabel = overlay->detailLabel;
                    textColor = (u32)panelAlpha | 0xff9d9d00u;
                    frFontSetListColor(detailLabel, textColor);

                    rect[0] = 171.0f + detailOrigin->x;
                    rect[1] = 19.0f + detailOrigin->y;
                    frFontSetLinePosition(detailLabel, (s32)rect[0] * 16, (s32)rect[1] * 8);

                    description = overlay->detailDescription;
                    if (description != NULL) {
                        textColor = (u32)panelAlpha | 0xffffff00u;
                        frFontSetListColor(description, textColor);

                        rect[0] = 171.0f + detailOrigin->x + 27.0f;
                        rect[1] = 19.0f + detailOrigin->y + 26.0f;
                        frFontSetLinePosition(description, (s32)rect[0] * 16, (s32)rect[1] * 8);
                    }
                }
            }
            break;
        case 1:
        case 2:
            detailLabel = overlay->detailLabel;
            textColor = (u32)panelAlpha | 0xff9d9d00u;
            frFontSetListColor(detailLabel, textColor);

            rect[0] = 171.0f + detailOrigin->x;
            rect[1] = 19.0f + detailOrigin->y;
            frFontSetLinePosition(detailLabel, (s32)(rect[0] * 16.0f), (s32)(rect[1] * 8.0f));

            description = overlay->detailDescription;
            if (description != NULL) {
                textColor = (u32)panelAlpha | 0xffffff00u;
                frFontSetListColor(description, textColor);

                rect[0] = 171.0f + detailOrigin->x + 27.0f;
                rect[1] = 19.0f + detailOrigin->y + 26.0f;
                frFontSetLinePosition(description, (s32)rect[0] * 16, (s32)rect[1] * 8);
            }
            break;
        }
        break;
    }
}
#pragma pop

/* measured: retail takes `&rwGlobals.device.setRenderState` / `.fpIm2DRenderTriangle` into a saved register per draw group; the plain
 * RwRenderStateSet / RwIm2DRenderTriangle macro form reloads through rwGlobals with a displacement at every call (nd 366 here)
 * and does not match, so the slot addresses are held in locals: `setState` and `setQuad` for the function block (strip, quads, final pair),
 * one `setRecordQuad` per overlay entry in the loop body. */
// FUN_00226040
void bcmPanelDrawOverlayTexts(void)
{
    BcmPanel* work;
    BcmPanelOverlay* overlay0;
    BcmPanelOverlayEntry* overlayI;
    void*table0;
    void*resource;
    RwRaster* texture;
    s32 i;
    RwRenderStateSetFunc *setState;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    overlay0 = &work->overlay;

    resource = bpTexGetFrame(table0, 0x23);
    setState = &rwGlobals.device.setRenderState;
    texture = bpTexGetFrameRaster(resource);
    (*setState)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle(work->slot4430.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot4430.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->slot4530.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slot4530.vertices, 4, 0, 2, 3);

    for (i = 0; i < overlay0->count; ++i) {
        overlayI = overlay0->entries + i;
        frFontDrawListEx(overlayI->label, 1, 0);

        resource = bpTexGetFrame(table0, 0x29);
        texture = bpTexGetFrameRaster(resource);
        (*setState)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

        RwIm2DRenderTriangle(overlayI->slot.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(overlayI->slot.vertices, 4, 0, 2, 3);
    }

    if (overlay0->count < overlay0->progress) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

        resource = bpTexGetFrame(table0, 0x1d);
        texture = bpTexGetFrameRaster(resource);
        (*setState)(rwRENDERSTATETEXTURERASTER, texture);

        RwIm2DRenderTriangle(work->slot3730.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot3730.vertices, 4, 0, 2, 3);
    }
}

/* Set the atlas frames of the open list's chrome quads when a list opens: slots1530[0..8] frames 0x1e, 0x1f, 0x20,
 * 0x21, 0x1e, 0x1f, 0x1f, 0x21, 0x1f (the last five through bpTexSetQuadFrameMode with draw modes 1, 1, 0, 0, 4),
 * slot2130 frame 0x1d (scroll arrow), slots1e30 frames 0x26, 0x27, 0x26 (the last with mode 2), and the six row pairs
 * (frame 0x2c, the second quad with mode 1). */
// FUN_00226320
void bcmPanelInitListFrameQuads(void)
{
    void*table;
    BcmPanel* base;
    u32 state;
    s32 i;
    void*resource;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = sBcmPanel;
    table = bpResGetTexture(0);
    state = base->extraRowCount;
    switch (state) {
    case 0:
    case 1:
    case 2:
        bpTexSetQuadFrame(base->slots1530[0].vertices, bpTexGetFrame(table, 0x1e));
        bpTexSetQuadFrame(base->slots1530[1].vertices, bpTexGetFrame(table, 0x1f));
        bpTexSetQuadFrame(base->slots1530[2].vertices, bpTexGetFrame(table, 0x20));
        bpTexSetQuadFrame(base->slots1530[3].vertices, bpTexGetFrame(table, 0x21));
        bpTexSetQuadFrameMode(base->slots1530[4].vertices, bpTexGetFrame(table, 0x1e), 1);
        bpTexSetQuadFrameMode(base->slots1530[5].vertices, bpTexGetFrame(table, 0x1f), 1);
        bpTexSetQuadFrameMode(base->slots1530[6].vertices, bpTexGetFrame(table, 0x1f), 0);
        bpTexSetQuadFrameMode(base->slots1530[7].vertices, bpTexGetFrame(table, 0x21), 0);
        bpTexSetQuadFrameMode(base->slots1530[8].vertices, bpTexGetFrame(table, 0x1f), BP_QUAD_EDGE_TOP_RIGHT);
        break;
    }
    bpTexSetQuadFrame(base->slot2130.vertices, bpTexGetFrame(table, 0x1d));
    bpTexSetQuadFrame(base->slots1e30[0].vertices, bpTexGetFrame(table, 0x26));
    bpTexSetQuadFrame(base->slots1e30[1].vertices, bpTexGetFrame(table, 0x27));
    bpTexSetQuadFrameMode(base->slots1e30[2].vertices, bpTexGetFrame(table, 0x26), 2);
    resource = bpTexGetFrame(table, 0x2c);
    for (i = 0; i < 6; ++i) {
        bpTexSetQuadFrame(base->pairs[i].a.vertices, resource);
        bpTexSetQuadFrameMode(base->pairs[i].b.vertices, resource, 1);
    }
}


/* measured: bcmPanelDrawListFrame fnalign edit instructions 300 -> 0: the frame block's y is the row loop's y (a second web numbered after the reloaded origin.y), opt_lifetimes + opt_foldconstants off (retail keeps `75.0f + shiftDown` and the
 * `237.0f`-style sums as runtime adds) + opt_loop_invariants on (retail's `i = 0` / `j = 0` come before the hoisted `75.0f + shiftDown`, `47.0f + origin.x` and
 * `43.0f + baseY`; these stay inside the loops, with `y += rowOffset` so the `baseY +` add is not hoisted with them), the declaration order of the float locals
 * (slide, fade, shiftUp, shiftDown, weight: found by permutation search), `y = baseY; y += 4.0f` (a constant-first `baseY + 4.0f` flips the add.s operands), one
 * function-level `bright` (a block-local one is propagated into its use and the 0xff stores move above the conversion). */
/* Lays out the tab bar: the nine corner slots, the frame, the scroll thumb and the six two-part rows, with the tab's slide and fade. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_foldconstants off
#pragma opt_loop_invariants on
// FUN_002265D0
void bcmPanelDrawListFrame(void)
{
    BcmPanel* panel;
    void* atlas;
    BpTexFrameData* frame;
    BpTexFrameData* rowFrame;
    RwV2d origin;
    f32 rect[4];
    u8 color[4];
    f32 slide;
    f32 fade;
    f32 shiftUp;
    f32 shiftDown;
    f32 weight;
    f32 baseY;
    f32 rowOffset;
    f32 frameX;
    f32 thumbTop;
    f32 thumbBottom;
    f32 rowX;
    f32 rowY;
    f32 x;
    f32 y;
    u8 bright;
    s32 i;
    s32 j;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    atlas = bpResGetTexture(0);
    weight = panel->weight;
    shiftUp = -26.0f * (f32)(s32)panel->extraRowCount;
    shiftDown = 26.0f * (f32)(s32)panel->extraRowCount;
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
    case BCM_TAB_PERSONA:
        origin.x = (38.0f * (f32)(s32)panel->transitionFrame) / 3.0f;
        origin.y = (f32)277 + ((-40.0f * (f32)(s32)panel->transitionFrame) / 3.0f);
        break;
    case 0:
        origin.x = 38.0f + ((-38.0f * (f32)(s32)panel->transitionFrame) / 3.0f);
        origin.y = 237.0f + ((40.0f * (f32)(s32)panel->transitionFrame) / 3.0f);
        break;
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 1:
        case 2:
            slide = (f32)(s32)panel->overlayFrame / 6.0f;
            origin.x = 38.0f + (-191.0f * slide);
            origin.y = 237.0f + (-66.0f * slide);
            break;
        case 0:
            if (((panel->overlayCloseState == 1) || (panel->overlayCloseState == 2)) && ((s32)panel->overlayFrame < 6)) {
                slide = (f32)(s32)panel->overlayFrame / 6.0f;
                origin.x = -153.0f + (191.0f * slide);
                origin.y = 171.0f + (66.0f * slide);
            } else {
                origin.x = (38.0f * (f32)(s32)panel->transitionFrame) / 3.0f;
                origin.y = (f32)277 + ((-40.0f * (f32)(s32)panel->transitionFrame) / 3.0f);
            }
            break;
        }
        break;
    }
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
    case BCM_TAB_PERSONA:
        fade = (f32)(s32)panel->transitionFrame / 3.0f;
        break;
    case 0:
        fade = (f32)((3 - (s32)panel->transitionFrame) / 3);
        break;
    case BCM_TAB_OPERATION:
        fade = (f32)(s32)panel->transitionFrame / 3.0f;
        /* Retail keeps this state test at 002269A4 (`beqz; beq 2; addiu 1` falling into the next statement). b210 deletes the store
         * because fade already holds the value, and the compares stay. */
        if (panel->overlayKind == 0 || panel->overlayKind == 2 || panel->overlayKind == 1) {
            fade = (f32)(s32)panel->transitionFrame / 3.0f;
        }
        break;
    }
    switch (panel->curTab) {
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 1:
        case 2:
            slide = (f32)(6 - (s32)panel->overlayFrame) / 6.0f;
            break;
        case 0:
            if (((panel->overlayCloseState == 1) || (panel->overlayCloseState == 2)) && ((s32)panel->overlayFrame < 6)) {
                slide = (f32)(s32)panel->overlayFrame / 6.0f;
            } else {
                slide = 1.0f;
            }
            break;
        }
        break;
    default:
        slide = 1.0f;
        break;
    }
    origin.y += (1.0f - slide) * -shiftUp;
    origin.y += shiftUp;
    baseY = origin.y;
    panel->detailOrigin = origin;
    for (i = 0; i < 9; i++) {
        rowOffset = 75.0f + shiftDown;
        switch (i) {
        case 0:
        case 1:
        case 2:
        case 3:
            frame = bpTexGetFrame(atlas, i + 0x1e);
            break;
        case 4:
        case 5:
            frame = bpTexGetFrame(atlas, i + 0x1a);
            break;
        }
        x = origin.x;
        y = baseY;
        switch (i) {
        case 0:
            x += 11.0f;
            y += 4.0f;
            break;
        case 1:
            x += 11.0f;
            y += rowOffset;
            break;
        case 2:
            x += 241.0f;
            y += 4.0f;
            break;
        case 3:
            x += 241.0f;
            y += rowOffset;
            break;
        case 4:
            x += 159.0f;
            y += 4.0f;
            break;
        case 5:
            x += 159.0f;
            y += rowOffset;
            break;
        case 6:
            x += 11.0f;
            y += 75.0f;
            break;
        case 7:
            x += 241.0f;
            y += 75.0f;
            break;
        case 8:
            x += 159.0f;
            y += 75.0f;
            break;
        }
        switch (i) {
        case 0:
        case 1:
        case 2:
        case 3:
            rect[0] = x;
            rect[1] = y;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            break;
        case 4:
        case 5:
            rect[0] = x;
            rect[1] = y;
            rect[2] = 82.0f;
            rect[3] = (f32)frame->height;
            break;
        case 6:
        case 7:
            rect[0] = x;
            rect[1] = y;
            rect[2] = (f32)frame->width;
            rect[3] = shiftDown;
            break;
        case 8:
            rect[0] = x;
            rect[1] = y;
            rect[2] = 82.0f;
            rect[3] = shiftDown;
            break;
        }
        bpTexSetQuadRect(panel->slots1530[i].vertices, rect);
    }
    switch (panel->curTab) {
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 1:
        case 2:
            slide = (f32)(6 - (s32)panel->overlayFrame) / 6.0f;
            break;
        case 0:
            if (((panel->overlayCloseState == 1) || (panel->overlayCloseState == 2)) && ((s32)panel->overlayFrame < 6)) {
                slide = (f32)(s32)panel->overlayFrame / 6.0f;
            } else {
                slide = 1.0f;
            }
            break;
        }
        break;
    default:
        slide = 1.0f;
        break;
    }
    color[0] = (u8)(40.0f + 215.0f * slide);
    color[1] = (u8)(40.0f + 215.0f * slide);
    color[2] = (u8)(30.0f + 225.0f * slide);
    color[3] = (u8)(weight * (255.0f * (80.0f + 20.0f * slide) / 100.0f * fade));
    for (i = 0; i < 9; i++) {
        bpTexSetQuadColor(panel->slots1530[i].vertices, color);
    }
    frame = bpTexGetFrame(atlas, 0x26);
    frameX = 20.0f + origin.x;
    rect[0] = frameX;
    y = 32.0f + origin.y;
    rect[1] = y - 3.0f;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(panel->slots1e30[0].vertices, rect);
    frame = bpTexGetFrame(atlas, 0x27);
    rect[0] = frameX;
    rect[1] = 102.0f + origin.y + shiftDown;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(panel->slots1e30[1].vertices, rect);
    frame = bpTexGetFrame(atlas, 0x26);
    rect[0] = frameX;
    rect[1] = (16.0f + y) - 3.0f;
    rect[2] = (f32)frame->width;
    rect[3] = 57.0f + shiftDown;
    bpTexSetQuadRect(panel->slots1e30[2].vertices, rect);
    frame = bpTexGetFrame(atlas, 0x1d);
    thumbTop = (36.0f + origin.y + shiftUp) - 3.0f;
    thumbBottom = 91.0f + origin.y + shiftUp;
    rect[0] = 22.0f + origin.x;
    if (panel->listTotal > 4) {
        rect[1] = thumbTop + ((f32)panel->listScroll * (thumbBottom - thumbTop)) / (f32)(panel->listTotal - 4);
    } else {
        rect[1] = thumbTop;
    }
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(panel->slot2130.vertices, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * fade * weight);
    for (i = 0; i < 3; i++) {
        bpTexSetQuadColor(panel->slots1e30[i].vertices, color);
    }
    bpTexSetQuadColor(panel->slot2130.vertices, color);
    rowFrame = bpTexGetFrame(atlas, 0x2c);
    for (j = 0; j < 6; j++) {
        rowX = 47.0f + origin.x;
        rowY = 43.0f + baseY;
        rect[0] = rowX;
        y = rowY + (f32)(j * 0x1a);
        rect[1] = y;
        rect[2] = (f32)rowFrame->width;
        rect[3] = (f32)rowFrame->height;
        bpTexSetQuadRect(panel->pairs[j].a.vertices, rect);
        rect[0] = rowX + (f32)rowFrame->width;
        rect[1] = y;
        rect[2] = (f32)311;
        rect[3] = (f32)rowFrame->height;
        bpTexSetQuadRect(panel->pairs[j].b.vertices, rect);
    }
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
    case 0:
        break;
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 1:
        case 2:
            slide = (f32)(6 - (s32)panel->overlayFrame) / 6.0f;
            break;
        case 0:
            if (((panel->overlayCloseState == 1) || (panel->overlayCloseState == 2)) && ((s32)panel->overlayFrame < 6)) {
                slide = (f32)(s32)panel->overlayFrame / 6.0f;
            } else {
                slide = 1.0f;
            }
            break;
        }
        break;
    }
    bright = (u8)(30.0f + 225.0f * slide);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(weight * (fade * (f32)(u32)bright));
    for (j = 0; j < 2; j++) {
        bpTexSetQuadColor(panel->pairs[j].a.vertices, color);
        bpTexSetQuadColor(panel->pairs[j].b.vertices, color);
    }
    bright = (u8)(255.0f * slide);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(weight * (fade * (f32)(u32)bright));
    for (j = 2; j < 6; j++) {
        bpTexSetQuadColor(panel->pairs[j].a.vertices, color);
        bpTexSetQuadColor(panel->pairs[j].b.vertices, color);
    }
}
#pragma pop

/* W389 measured opt_loop_invariants on: nd1997/2852B -> nd1941/2732B (window 3024B). */
#pragma push
#pragma opt_lifetimes on
/* Render the open list's chrome quads: slots1530[0..8] (frames 0x1e, 0x1f, 0x20, 0x21, 0x1e, 0x1f, 0x1f, 0x21, 0x1f),
 * slots1e30[0..2] (frames 0x26, 0x27, 0x26), slot2130 (frame 0x1d) when the list has more than 4 rows (and is not tab
 * 3), then 4, 5 or 6 row pairs by extraRowCount. */
// FUN_00227800
void bcmPanelDrawListFrameQuads(void)
{
    void*table0;
    BcmPanel* work;
    RwRaster* texture;
    void*resource;
    RwIm2DVertex* quad;
    s32 i;
    s32 j;
    s32 loopCount;
    BcmPanelSlot* record;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    for (i = 0; i < 9; i++) {
        switch (i) {
        case 0: case 1: case 2: case 3:
            resource = bpTexGetFrame(table0, i + 0x1e);
            break;
        case 4: case 5:
            resource = bpTexGetFrame(table0, i + 0x1a);
            break;
        case 6:
            resource = bpTexGetFrame(table0, 0x1f);
            break;
        case 7:
            resource = bpTexGetFrame(table0, 0x21);
            break;
        case 8:
            resource = bpTexGetFrame(table0, 0x1f);
            break;
        }
        texture = bpTexGetFrameRaster(resource);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
        record = work->slots1530 + i;
        RwIm2DRenderTriangle((RwIm2DVertex *)record, 4, 0, 1, 2);
        RwIm2DRenderTriangle((RwIm2DVertex *)record, 4, 0, 2, 3);
    }

    resource = bpTexGetFrame(table0, 0x26);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(resource));
    RwIm2DRenderTriangle(work->slots1e30[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slots1e30[0].vertices, 4, 0, 2, 3);

    resource = bpTexGetFrame(table0, 0x27);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(resource));
    RwIm2DRenderTriangle(work->slots1e30[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slots1e30[1].vertices, 4, 0, 2, 3);

    resource = bpTexGetFrame(table0, 0x26);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(resource));
    RwIm2DRenderTriangle(work->slots1e30[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slots1e30[2].vertices, 4, 0, 2, 3);

    if (work->curTab != BCM_TAB_OPERATION && work->listTotal > 4) {
        resource = bpTexGetFrame(table0, 0x1d);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(resource));
        RwIm2DRenderTriangle(work->slot2130.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->slot2130.vertices, 4, 0, 2, 3);
    }

    resource = bpTexGetFrame(table0, 0x2c);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(resource));

    switch (work->extraRowCount) {
    case 0:
        loopCount = 4;
        break;
    case 1:
        loopCount = 5;
        break;
    case 2:
        loopCount = 6;
        break;
    }

    for (j = 0; j < loopCount; j++) {
        quad = (RwIm2DVertex*)&work->pairs[j].a;
        RwIm2DRenderTriangle(quad, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quad, 4, 0, 2, 3);
        quad = (RwIm2DVertex*)&work->pairs[j].b;
        RwIm2DRenderTriangle(quad, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quad, 4, 0, 2, 3);
    }
}
#pragma pop
#pragma opt_lifetimes reset


/* Set the frames of the overlay list's chrome quads when the overlay opens (the +0x2e30.. slots with atlas frames
 * 0x1e, 0x1f, 0x20, 0x21 and mirrored copies of 0x1e/0x1f, the scroll pieces 0x26, 0x27, 0x26 at +0x3430.., the arrow
 * 0x1d at +0x3730 and five row pairs of frame 0x2c at +0x3830). */
// FUN_00227D10
void bcmPanelInitOverlayFrameQuads(void)
{
    s32 i;
    BcmPanel* base;
    void* table;
    BpTexFrameData* resource;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = sBcmPanel;
    table = bpResGetTexture(0);
    bpTexSetQuadFrame(base->slots2e30[0].vertices, bpTexGetFrame(table, 0x1e));
    bpTexSetQuadFrame(base->slots2e30[1].vertices, bpTexGetFrame(table, 0x1f));
    bpTexSetQuadFrame(base->slots2e30[2].vertices, bpTexGetFrame(table, 0x20));
    bpTexSetQuadFrame(base->slots2e30[3].vertices, bpTexGetFrame(table, 0x21));
    bpTexSetQuadFrameMode(base->slots2e30[4].vertices, bpTexGetFrame(table, 0x1e), 1);
    bpTexSetQuadFrameMode(base->slots2e30[5].vertices, bpTexGetFrame(table, 0x1f), 1);
    bpTexSetQuadFrame(base->slot3730.vertices, bpTexGetFrame(table, 0x1d));
    bpTexSetQuadFrame(base->slots3430[0].vertices, bpTexGetFrame(table, 0x26));
    bpTexSetQuadFrame(base->slots3430[1].vertices, bpTexGetFrame(table, 0x27));
    bpTexSetQuadFrameMode(base->slots3430[2].vertices, bpTexGetFrame(table, 0x26), 2);
    resource = bpTexGetFrame(table, 0x2c);
    for (i = 0; i < 5; ++i) {
        bpTexSetQuadFrame(base->pairs3830[i].a.vertices, resource);
        bpTexSetQuadFrameMode(base->pairs3830[i].b.vertices, resource, 1);
    }
}




























/* measured: bcmPanelDrawOverlayFrame fnalign edit instructions 163 -> 66 -> 0: opt_lifetimes keeps the loop counters and the fade in their own registers, opt_foldconstants off
 * keeps `237.0f + 4.0f` as the runtime add retail has, opt_loop_invariants on hoists the list rows' `47.0f + origin.x` and `43.0f + rowY` after `j = 0`.
 * rowY is read back from the origin it was stored into (`origin.y = 237.0f; rowY = origin.y`): b210 forwards the stored word as `mtc1`, so the value is
 * not a rematerialisable constant and lives in $f23 across the calls. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_foldconstants off
#pragma opt_loop_invariants on
/* Lays out the list panel: the six corner slots, the frame, the scroll bar and the four two-part rows, with the state's fade. */
// FUN_00227F30
void bcmPanelDrawOverlayFrame(void)
{
    BcmPanel* panel;
    void* atlas;
    BpTexFrameData* frame;
    BpTexFrameData* rowFrame;
    RwV2d origin;
    f32 rect[4];
    u8 color[4];
    u8 alpha;
    f32 weight;
    f32 y;
    f32 fade;
    f32 rowY;
    f32 rowX;
    f32 frameX;
    f32 thumbTop;
    f32 thumbBottom;
    f32 x;
    f32 listY;
    s32 i;
    s32 j;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    atlas = bpResGetTexture(0);
    weight = panel->weight;
    origin.x = 38.0f;
    origin.y = 237.0f;
    rowY = origin.y;
    panel->rowOrigin = origin;
    for (i = 0; i < 6; i++) {
        switch (i) {
        case 0:
        case 1:
        case 2:
        case 3:
            frame = bpTexGetFrame(atlas, i + 0x1e);
            break;
        case 4:
        case 5:
            frame = bpTexGetFrame(atlas, i + 0x1a);
            break;
        }
        x = origin.x;
        y = rowY;
        switch (i) {
        case 0:
            x += 11.0f;
            y += 4.0f;
            break;
        case 1:
            x += 11.0f;
            y += 75.0f;
            break;
        case 2:
            x += 201.0f;
            y += 4.0f;
            break;
        case 3:
            x += 201.0f;
            y += 75.0f;
            break;
        case 4:
            x += 11.0f + (f32)frame->width;
            y += 4.0f;
            break;
        case 5:
            x += 11.0f + (f32)frame->width;
            y += 75.0f;
            break;
        }
        switch (i) {
        case 0:
        case 1:
        case 2:
        case 3:
            rect[0] = x;
            rect[1] = y;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            break;
        case 4:
        case 5:
            rect[0] = x;
            rect[1] = y;
            rect[2] = 42.0f;
            rect[3] = (f32)frame->height;
            break;
        }
        bpTexSetQuadRect(panel->slots2e30[i].vertices, rect);
    }
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
        fade = (f32)(s32)panel->transitionFrame / 3.0f;
        break;
    case 0:
        fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
        break;
    case BCM_TAB_OPERATION:
        switch (panel->overlayKind) {
        case 1:
        case 2:
            fade = (f32)(s32)panel->overlayFrame / 6.0f;
            break;
        case 0:
            if (panel->overlayFrame == 6) {
                fade = 1.0f;
            } else {
                fade = (f32)(6 - (s32)panel->overlayFrame) / 6.0f;
            }
            break;
        }
        break;
    }
    alpha = (u8)(255.0f * fade * weight);
    switch (panel->overlayKind) {
    case 1:
    case 2:
        color[0] = (6 - (s32)panel->overlayFrame) * 255 / 6;
        color[1] = (6 - (s32)panel->overlayFrame) * 255 / 6;
        color[2] = (6 - (s32)panel->overlayFrame) * 255 / 6;
        break;
    case 0:
        color[0] = (s32)panel->overlayFrame * 255 / 6;
        color[1] = (s32)panel->overlayFrame * 255 / 6;
        color[2] = (s32)panel->overlayFrame * 255 / 6;
        break;
    }
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = alpha;
    for (i = 0; i < 6; i++) {
        bpTexSetQuadColor(panel->slots2e30[i].vertices, color);
    }
    frame = bpTexGetFrame(atlas, 0x26);
    frameX = 20.0f + origin.x;
    rect[0] = frameX;
    y = 32.0f + origin.y;
    rect[1] = y;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(panel->slots3430[0].vertices, rect);
    frame = bpTexGetFrame(atlas, 0x27);
    rect[0] = frameX;
    rect[1] = 102.0f + origin.y;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(panel->slots3430[1].vertices, rect);
    frame = bpTexGetFrame(atlas, 0x26);
    rect[0] = frameX;
    rect[1] = 16.0f + y;
    rect[2] = (f32)frame->width;
    rect[3] = 54.0f;
    bpTexSetQuadRect(panel->slots3430[2].vertices, rect);
    frame = bpTexGetFrame(atlas, 0x1d);
    thumbTop = (36.0f + origin.y) - 3.0f;
    thumbBottom = (91.0f + origin.y) - 3.0f;
    rect[0] = 22.0f + origin.x;
    if (panel->listTotal > 4) {
        rect[1] = thumbTop + ((f32)panel->listScroll * (thumbBottom - thumbTop)) / (f32)(panel->listTotal - 4);
    } else {
        rect[1] = thumbTop;
    }
    rect[2] = (f32)(frame->width * 5);
    rect[3] = (f32)frame->height;
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    switch (panel->curTab) {
    case BCM_TAB_SKILL:
    case 1:
    case BCM_TAB_OPERATION:
        fade = (f32)(s32)panel->transitionFrame / 3.0f;
        break;
    case 0:
        fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
        break;
    }
    color[3] = (u8)(255.0f * fade * weight);
    for (i = 0; i < 3; i++) {
        bpTexSetQuadColor(panel->slots3430[i].vertices, color);
    }
    bpTexSetQuadColor(panel->slot3730.vertices, color);
    rowFrame = bpTexGetFrame(atlas, 0x2c);
    for (j = 0; j < 4; j++) {
        rowX = 47.0f + origin.x;
        listY = 43.0f + rowY;
        rect[0] = rowX;
        y = listY + (f32)(j * 0x1a);
        rect[1] = y;
        rect[2] = (f32)rowFrame->width;
        rect[3] = (f32)rowFrame->height;
        bpTexSetQuadRect(panel->pairs3830[j].a.vertices, rect);
        rect[0] = rowX + (f32)rowFrame->width;
        rect[1] = y;
        rect[2] = 276.0f;
        rect[3] = (f32)rowFrame->height;
        bpTexSetQuadRect(panel->pairs3830[j].b.vertices, rect);
    }
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    for (j = 0; j < 4; j++) {
        switch (panel->curTab) {
        case BCM_TAB_SKILL:
        case 1:
        case BCM_TAB_OPERATION:
            fade = (f32)(s32)panel->transitionFrame / 3.0f;
            break;
        case 0:
            fade = (f32)(3 - (s32)panel->transitionFrame) / 3.0f;
            break;
        }
        color[3] = (u8)(255.0f * fade * weight);
        bpTexSetQuadColor(panel->pairs3830[j].a.vertices, color);
        bpTexSetQuadColor(panel->pairs3830[j].b.vertices, color);
    }
}
#pragma pop

/* Render the overlay list's chrome quads: six frame pieces (+0x2e30.., atlas frames 0x1e, 0x1f, 0x20, 0x21, 0x1e,
 * 0x1f), the three scroll quads (frames 0x26, 0x27, 0x26), four row pairs (frame 0x2c) and the two frame-0x23 quads,
 * with the texture filter set to 2 and the sky render states. */
// FUN_002289B0
void bcmPanelDrawOverlayFrameQuads(void)
{
    u8* work;
    u8* base;
    void*table0;
    s32 i;
    u8* target;
    u8* target2;
    void*resource;
    RwRaster* texture;
    s32 j;
    RwRenderStateSetFunc *setState2;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = (u8*)sBcmPanel;
    table0 = bpResGetTexture(0);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (2));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    for (i = 0; i < 6; ++i) {
        if (i < 4) {
            resource = bpTexGetFrame(table0, i + 0x1e);
        } else {
            resource = bpTexGetFrame(table0, i + 0x1a);
        }
        texture = bpTexGetFrameRaster(resource);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);

        target = work + i * 0x100 + 0x2e30;
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)target), 4, 0, 1, 2);
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)target), 4, 0, 2, 3);
    }

    resource = bpTexGetFrame(table0, 0x26);
    setState2 = &rwGlobals.device.setRenderState;
    texture = bpTexGetFrameRaster(resource);
    (*setState2)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x3430)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x3430)), 4, 0, 2, 3);

    resource = bpTexGetFrame(table0, 0x27);
    texture = bpTexGetFrameRaster(resource);
    (*setState2)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x3530)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x3530)), 4, 0, 2, 3);

    resource = bpTexGetFrame(table0, 0x26);
    texture = bpTexGetFrameRaster(resource);
    (*setState2)(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x3630)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x3630)), 4, 0, 2, 3);

    resource = bpTexGetFrame(table0, 0x2c);
    texture = bpTexGetFrameRaster(resource);
    (*setState2)(rwRENDERSTATETEXTURERASTER, texture);

    for (j = 0; j < 4; ++j) {
        base = work + j * 0x200;
        target2 = base + 0x3830;
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)target2), 4, 0, 1, 2);
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)target2), 4, 0, 2, 3);

        target2 = base + 0x3930;
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)target2), 4, 0, 1, 2);
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)target2), 4, 0, 2, 3);
    }

    resource = bpTexGetFrame(table0, 0x23);
    texture = bpTexGetFrameRaster(resource);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);

    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x4230)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x4230)), 4, 0, 2, 3);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x4330)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(work + 0x4330)), 4, 0, 2, 3);
}

/* measured: 00228E40 nd 1336 without loop invariants and nd 39
 * without lifetime splitting; both preserve the retail placement of
 * the row colors, frame pointers and detail-lifetime calculations. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00228E40
void bcmPanelDrawSkillList(void)
{
    BcmPanel* work;
    BcmPanelRecordA* records;
    BcmPanelRecordA* record;
    BcmPanelRecordA* detail;
    void* panelAtlas;
    void* badgeAtlas;
    BpTexFrameData* frame;
    RwV2d* origin;
    f32 tabFade;
    f32 rowVisibility;
    f32 detailFade;
    f32 weight;
    f32 rowFade;
    f32 scaledAlpha;
    f32 detailAlpha;
    s32 iconY;
    s32 labelY;
    u32 dimmedColor;
    u32 selectedColor;
    u32 unselectedColor;
    FrFontLineLayout* label;
    u32 textColor;
    f32 rect[4];
    u8 color[4];
    s32 rowIndex;
    s32 current;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    panelAtlas = bpResGetTexture(0);
    badgeAtlas = bpResGetTexture(6);
    records = work->records.a;
    origin = &work->detailOrigin;
    weight = work->weight;

    switch (work->curTab) {
    case BCM_TAB_SKILL:
        tabFade = (f32)(s32)work->transitionFrame / 3.0f;
        break;
    case 0:
        tabFade = (f32)(3 - (s32)work->transitionFrame) / 3.0f;
        break;
    default:
        K_ASSERT(0, 0xe59);
        break;
    }

    switch (work->overlayKind) {
    case 0:
        rowVisibility = 1.0f;
        break;
    case BCM_OVERLAY_CONFIRMED_SKILL:
        rowVisibility = 0.0f;
        break;
    default:
        break;
    }
    /* Invalid tab/phase paths leave the inputs to 00228F9C unchanged
     * in retail (the assertion at 00228F60 and the branch at 00228F80). */
    rowFade = tabFade * rowVisibility;
    detailFade = 1.0f - rowFade;

    frame = bpTexGetFrame(panelAtlas, 0x23);
    rect[0] = 47.0f + origin->x;
    rect[1] = 19.0f + origin->y +
              (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotC.vertices, rect);

    frame = bpTexGetFrame(panelAtlas, 0x23);
    rect[0] = 47.0f + origin->x + (f32)frame->width;
    rect[1] = 19.0f + origin->y +
              (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = 312.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotD.vertices, rect);

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    scaledAlpha = 255.0f * rowFade * weight;
    color[3] = (u8)scaledAlpha;
    bpTexSetQuadColor(work->slotC.vertices, color);
    bpTexSetQuadColor(work->slotD.vertices, color);

    rowIndex = 0;
    dimmedColor = ((u8)scaledAlpha * 50 / 100) | 0xffffff00u;
    selectedColor = (u32)scaledAlpha | 0xffffff00u;
    unselectedColor = (u32)scaledAlpha | 0xcccccc00u;
    for (; rowIndex < work->recordCount; ++rowIndex) {
        record = &records[rowIndex];

        frame = bpTexGetFrame(badgeAtlas, 0x2b);
        label = record->label;
        rect[0] = 65.0f + origin->x + (f32)frame->width;
        labelY = rowIndex * 26;
        rect[1] = 19.0f + origin->y + (f32)labelY;
        frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);

        if (record->flags & BCM_SKILL_ROW_UNUSABLE) {
            textColor = dimmedColor;
        } else if (rowIndex == work->listSelected - work->listScroll) {
            textColor = selectedColor;
        } else {
            textColor = unselectedColor;
        }
        frFontSetListColor(label, textColor);

        switch (record->state) {
        case 0:
            frame = bpTexGetFrame(panelAtlas, 0x30);
            break;
        case 1:
            frame = bpTexGetFrame(panelAtlas, 0x31);
            break;
        }
        rect[0] = (f32)327 + origin->x;
        iconY = rowIndex;
        iconY *= 26;
        rect[1] = 32.0f + origin->y + (f32)iconY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(record->icon.vertices, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)scaledAlpha;
        bpTexSetQuadColor(record->icon.vertices, color);

        rect[0] = (f32)281 + origin->x;
        rect[1] = 30.0f + origin->y + (f32)iconY;
        bpIFontLayoutNumberRight(&record->cost[0].vertices, 3, record->costValue, 1, rect);

        current = work->listSelected - work->listScroll;
        if (rowIndex == current) {
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
        } else {
            color[0] = 0x5a;
            color[1] = 0x5a;
            color[2] = 0x5a;
        }
        color[3] = (u8)scaledAlpha;
        bpTexSetQuadColor(record->cost[0].vertices, color);
        bpTexSetQuadColor(record->cost[1].vertices, color);
        bpTexSetQuadColor(record->cost[2].vertices, color);

        frame = bpTexGetFrame(badgeAtlas, 0x2b);
        rect[0] = 56.0f + origin->x;
        rect[1] = 16.0f + origin->y + (f32)labelY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(record->badge.vertices, rect);

        current = work->listSelected - work->listScroll;
        if (rowIndex == current) {
            color[0] = 0xc7;
            color[1] = 0xd3;
            color[2] = 0xe3;
        } else {
            color[0] = 0x44;
            color[1] = 0x4e;
            color[2] = 0x50;
        }
        color[3] = (u8)scaledAlpha;
        bpTexSetQuadColor(record->badge.vertices, color);
    }

    switch (work->overlayKind) {
    case BCM_OVERLAY_CONFIRMED_SKILL: {
        f32 baseY;

        detail = &work->single.a;

        frame = bpTexGetFrame(badgeAtlas, 0x2b);
        label = detail->label;
        rect[0] = 65.0f + origin->x + (f32)frame->width;
        baseY = 19.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);

        detailAlpha = 255.0f * detailFade * weight;
        textColor = (u32)detailAlpha | 0xffffff00u;
        frFontSetListColor(label, textColor);

        switch (detail->state) {
        case 0:
            frame = bpTexGetFrame(panelAtlas, 0x30);
            break;
        case 1:
            frame = bpTexGetFrame(panelAtlas, 0x31);
            break;
        }
        rect[0] = (f32)327 + origin->x;
        baseY = 33.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(detail->icon.vertices, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        detailAlpha = 255.0f;
        detailAlpha *= detailFade;
        detailAlpha *= weight;
        color[3] = (u8)detailAlpha;
        bpTexSetQuadColor(detail->icon.vertices, color);

        rect[0] = (f32)281 + origin->x;
        baseY = 31.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        bpIFontLayoutNumberRight(&detail->cost[0].vertices, 3, detail->costValue, 1, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)detailAlpha;
        bpTexSetQuadColor(detail->cost[0].vertices, color);
        bpTexSetQuadColor(detail->cost[1].vertices, color);
        bpTexSetQuadColor(detail->cost[2].vertices, color);

        frame = bpTexGetFrame(badgeAtlas, 0x2b);
        rect[0] = 56.0f + origin->x;
        baseY = 16.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(detail->badge.vertices, rect);

        color[0] = frame->corners[0].red;
        color[1] = frame->corners[0].green;
        color[2] = frame->corners[0].blue;
        color[3] = (u8)detailAlpha;
        bpTexSetQuadColor(detail->badge.vertices, color);
        break;
    }
    }
}
#pragma pop

// FUN_00229B40
void bcmPanelDrawSkillTexts(void)
{
    BcmPanel* work;
    BcmPanelRecordA* records;
    void* commandAtlas;
    void* skillAtlas;
    BcmPanelRecordA* record;
    void* frame;
    RwRaster* raster;
    s32 rowIndex;
    u32 costKind;
    RwRenderStateSetFunc* setBackdrop;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    commandAtlas = bpResGetTexture(0);
    skillAtlas = bpResGetTexture(6);
    records = work->records.a;
    frame = bpTexGetFrame(commandAtlas, 0x23);
    setBackdrop = &rwGlobals.device.setRenderState;
    raster = bpTexGetFrameRaster(frame);
    (*setBackdrop)(rwRENDERSTATETEXTURERASTER, raster);
    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 2, 3);
    for (rowIndex = 0; rowIndex < work->recordCount; rowIndex++) {
        record = &records[rowIndex];
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frFontDrawListEx(record->label, 1, 0);
        costKind = record->state;
        switch (costKind) {
        case 0:
            frame = bpTexGetFrame(commandAtlas, 0x30);
            break;
        case 1:
            frame = bpTexGetFrame(commandAtlas, 0x31);
            break;
        }
        (*setBackdrop)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        if (rowIndex == work->listSelected - work->listScroll) {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        } else {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        }
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 2, 3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetTexture(1));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->cost[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->cost[0].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(record->cost[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->cost[1].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(record->cost[2].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->cost[2].vertices, 4, 0, 2, 3);
        frame = bpTexGetFrame(skillAtlas, 0x2b);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 2, 3);
    }

    /* The separate selected entry is only visible in detail mode. */
    switch (work->overlayKind) {
    case BCM_OVERLAY_CONFIRMED_SKILL:
        record = &work->single.a;
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        frFontDrawListEx(record->label, 1, 0);
        costKind = record->state;
        switch (costKind) {
        case 0:
            frame = bpTexGetFrame(commandAtlas, 0x30);
            break;
        case 1:
            frame = bpTexGetFrame(commandAtlas, 0x31);
            break;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 2, 3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpIFontGetTexture(1));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->cost[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->cost[0].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(record->cost[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->cost[1].vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(record->cost[2].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->cost[2].vertices, 4, 0, 2, 3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(skillAtlas, 0x2b)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 2, 3);
        break;
    }
}
 

// Previous body was a wrong-helper stub unrelated to retail (624B window).
// Rewritten from disasm: retail loops 3 quad-setter calls, then computes a
// flag from state fields 0x463c/0x4644, gating frFontDrawListEx + a resource
// draw, matching bcmPanelDrawConfirmedPanel's rwGlobals.device.setRenderState/fpIm2DRenderTriangle style.
// nd 89->7 (obj 612B/624B); residual is the state-1 loop's register-bank
// Fixed: swapping i and record declaration order resolved the s3/s4 register coloring.
/* measured: 0022A2B0 nd 1232 without loop invariants, nd 14 without
 * lifetimes; together the prepacked row colors and separate detail
 * values retain retail's 36 call sites and match at nd 0. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0022A2B0
void bcmPanelDrawItemList(void)
{
    BcmPanel* work;
    BcmPanelRecordB* records;
    BcmPanelRecordB* record;
    void* panelAtlas;
    void* badgeAtlas;
    BpTexFrameData* frame;
    RwV2d* origin;
    f32 tabFade;
    f32 rowVisibility;
    f32 detailFade;
    f32 weight;
    f32 rowFade;
    f32 scaledAlpha;
    f32 detailAlpha;
    s32 iconY;
    s32 labelY;
    u32 selectedColor;
    u32 unselectedColor;
    FrFontLineLayout* label;
    u32 textColor;
    f32 rect[4];
    u8 color[4];
    s32 rowIndex;
    s32 current;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    panelAtlas = bpResGetTexture(0);
    badgeAtlas = bpResGetTexture(6);
    records = work->records.b;
    origin = &work->detailOrigin;
    weight = work->weight;

    switch (work->curTab) {
    case 1:
        tabFade = (f32)(s32)work->transitionFrame / 3.0f;
        break;
    case 0:
        tabFade = (f32)(3 - (s32)work->transitionFrame) / 3.0f;
        break;
    default:
        K_ASSERT(0, 0xfb4);
        break;
    }

    switch (work->overlayKind) {
    case 0:
        rowVisibility = 1.0f;
        break;
    case BCM_OVERLAY_CONFIRMED_ITEM:
        rowVisibility = 0.0f;
        break;
    default:
        break;
    }
    /* Invalid tab/phase paths leave the inputs to the retail product
     * unchanged (0022A3D0 and 0022A3F0). */
    rowFade = tabFade * rowVisibility;
    detailFade = 1.0f - rowFade;

    frame = bpTexGetFrame(panelAtlas, 0x23);
    rect[0] = 47.0f + origin->x;
    rect[1] = 19.0f + origin->y +
              (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotC.vertices, rect);

    frame = bpTexGetFrame(panelAtlas, 0x23);
    rect[0] = 47.0f + origin->x + (f32)frame->width;
    rect[1] = 19.0f + origin->y +
              (f32)((work->listSelected - work->listScroll) * 26);
    rect[2] = 312.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slotD.vertices, rect);

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    scaledAlpha = 255.0f * rowFade * weight;
    color[3] = (u8)scaledAlpha;
    bpTexSetQuadColor(work->slotC.vertices, color);
    bpTexSetQuadColor(work->slotD.vertices, color);

    rowIndex = 0;
    selectedColor = (u32)scaledAlpha | 0xffffff00u;
    unselectedColor = (u32)scaledAlpha | 0xcccccc00u;
    for (; rowIndex < work->recordCount; ++rowIndex) {
        record = &records[rowIndex];
        frame = bpTexGetFrame(badgeAtlas, 0x1a);
        label = record->label;
        rect[0] = 65.0f + origin->x + (f32)frame->width;
        labelY = rowIndex * 26;
        rect[1] = 19.0f + origin->y + (f32)labelY;
        if (rowIndex == work->listSelected - work->listScroll) {
            textColor = selectedColor;
        } else {
            textColor = unselectedColor;
        }
        frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);
        frFontSetListColor(label, textColor);

        frame = bpTexGetFrame(panelAtlas, 0x28);
        rect[0] = 294.0f + origin->x;
        iconY = rowIndex;
        iconY *= 26;
        rect[1] = 31.0f + origin->y + (f32)iconY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(record->icon.vertices, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)scaledAlpha;
        bpTexSetQuadColor(record->icon.vertices, color);

        rect[0] = (f32)315 + origin->x;
        rect[1] = 29.0f + origin->y + (f32)iconY;
        bpIFontLayoutNumberRight(&record->text.vertices, 2, record->itemCount, 1, rect);

        current = work->listSelected - work->listScroll;
        if (rowIndex == current) {
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
        } else {
            color[0] = 0x5a;
            color[1] = 0x5a;
            color[2] = 0x5a;
        }
        color[3] = (u8)scaledAlpha;
        bpTexSetQuadColor(record->text.vertices, color);
        bpTexSetQuadColor(record->value.vertices, color);
        bpTexSetQuadColor(record->badge.vertices, color);

        frame = bpTexGetFrame(badgeAtlas, 0x1a);
        rect[0] = 56.0f + origin->x;
        rect[1] = 16.0f + origin->y + (f32)labelY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(record->badge.vertices, rect);

        current = work->listSelected - work->listScroll;
        if (rowIndex == current) {
            color[0] = 0xc7;
            color[1] = 0xd3;
            color[2] = 0xe3;
        } else {
            color[0] = 0x44;
            color[1] = 0x4e;
            color[2] = 0x50;
        }
        color[3] = (u8)scaledAlpha;
        bpTexSetQuadColor(record->badge.vertices, color);
    }

    switch (work->overlayKind) {
    case BCM_OVERLAY_CONFIRMED_ITEM: {
        BcmPanelRecordB* detail;
        f32 baseY;

        detail = &work->single.b;

        frame = bpTexGetFrame(badgeAtlas, 0x1a);
        label = detail->label;
        rect[0] = 65.0f + origin->x + (f32)frame->width;
        baseY = 19.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        detailAlpha = 255.0f * detailFade * weight;
        textColor = (u32)detailAlpha | 0xffffff00u;
        frFontSetLinePosition(label, (s32)rect[0] * 16, (s32)rect[1] * 8);
        frFontSetListColor(label, textColor);

        frame = bpTexGetFrame(panelAtlas, 0x28);
        rect[0] = 294.0f + origin->x;
        baseY = 33.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(detail->icon.vertices, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)detailAlpha;
        bpTexSetQuadColor(detail->icon.vertices, color);

        rect[0] = (f32)315 + origin->x;
        baseY = 31.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        bpIFontLayoutNumberRight(&detail->text.vertices, 2, detail->itemCount, 1, rect);

        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)detailAlpha;
        bpTexSetQuadColor(detail->text.vertices, color);
        bpTexSetQuadColor(detail->value.vertices, color);
        bpTexSetQuadColor(detail->badge.vertices, color);

        frame = bpTexGetFrame(badgeAtlas, 0x1a);
        rect[0] = 56.0f + origin->x;
        baseY = 16.0f + origin->y;
        baseY += 77.0f;
        rect[1] = baseY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(detail->badge.vertices, rect);

        color[0] = frame->corners[0].red;
        color[1] = frame->corners[0].green;
        color[2] = frame->corners[0].blue;
        color[3] = (u8)detailAlpha;
        bpTexSetQuadColor(detail->badge.vertices, color);
        break;
    }
    }
}
#pragma pop

/* measured: opt_propagation off takes nd 8 -> 0. Retain the real numeric- and
 * backdrop-pass slot lifetimes; the row and backdrop setters then take the
 * retail colours ($s6 and $s7 at 0022AFF4 and 0022AF04). */
#pragma push
#pragma opt_propagation off
// FUN_0022AE80
void bcmPanelDrawItemTexts(void)
{
    BcmPanel *work;
    BcmPanelRecordB *records;
    BcmPanelRecordB *record;
    BcmPanelRecordB *detail;
    void *commandTextures;
    void *badgeTextures;
    RwRaster *texture;
    RwRenderStateSetFunc *setRowTexture;
    RwRenderStateSetFunc *setNumberTexture;
    RwRenderStateSetFunc *setBackdropTexture;
    RwRenderStateSetFunc *setDetailTexture;
    void *frame;
    s32 i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    commandTextures = bpResGetTexture(0);
    badgeTextures = bpResGetTexture(6);
    records = work->records.b;
    frame = bpTexGetFrame(commandTextures, 0x23);
    setBackdropTexture = &rwGlobals.device.setRenderState;
    texture = bpTexGetFrameRaster(frame);
    (*setBackdropTexture)(rwRENDERSTATETEXTURERASTER, texture);
    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotC.vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->slotD.vertices, 4, 0, 2, 3);

    for (i = 0; i < work->recordCount; ++i) {
        record = &records[i];
        frFontDrawListEx(record->label, 1, 0);

        frame = bpTexGetFrame(commandTextures, 0x28);
        setRowTexture = &rwGlobals.device.setRenderState;
        texture = bpTexGetFrameRaster(frame);
        (*setRowTexture)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->icon.vertices, 4, 0, 2, 3);

        /* The numeric atlas reuses the slot acquired for this row's icon. */
        setNumberTexture = setRowTexture;
        texture = bpIFontGetTexture(1);
        (*setNumberTexture)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->text.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->text.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(record->value.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->value.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 2, 3);

        /* Use the backdrop binding for the row's badge texture. */
        frame = bpTexGetFrame(badgeTextures, 0x1a);
        texture = bpTexGetFrameRaster(frame);
        (*setBackdropTexture)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(record->badge.vertices, 4, 0, 2, 3);
    }

    switch (work->overlayKind) {
    case BCM_OVERLAY_CONFIRMED_ITEM:
        detail = &work->single.b;
        frFontDrawListEx(work->single.b.label, 1, 0);

        frame = bpTexGetFrame(commandTextures, 0x28);
        setDetailTexture = &rwGlobals.device.setRenderState;
        texture = bpTexGetFrameRaster(frame);
        (*setDetailTexture)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(detail->icon.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(detail->icon.vertices, 4, 0, 2, 3);

        texture = bpIFontGetTexture(1);
        (*setDetailTexture)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(detail->text.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(detail->text.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(detail->value.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(detail->value.vertices, 4, 0, 2, 3);
        RwIm2DRenderTriangle(detail->badge.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(detail->badge.vertices, 4, 0, 2, 3);

        frame = bpTexGetFrame(badgeTextures, 0x1a);
        texture = bpTexGetFrameRaster(frame);
        (*setDetailTexture)(rwRENDERSTATETEXTURERASTER, texture);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(detail->badge.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(detail->badge.vertices, 4, 0, 2, 3);
        break;
    }
}
#pragma pop

// FUN_0022b4e0
u32 bcmPanelIsTransitioning(void)
{
    K_ASSERT(sBcmPanel != NULL, 0xe6);
    return sBcmPanel->flags & BCM_PANEL_FLAG_TAB_TRANSITION;
}

// FUN_0022b530
u32 bcmPanelIsOverlayAnimating(void)
{
    K_ASSERT(sBcmPanel != NULL, 0xe6);
    return sBcmPanel->flags & BCM_PANEL_FLAG_OVERLAY_ANIMATING;
}

// Provisional name: 'hint icon' reading of atlas frames 0x3e..0x40 (button hints) is from pictures only
// FUN_0022B580
void bcmPanelInitHintIconQuads(void)
{
    BcmPanel* panel;
    void*table;
    void*frame;
    int i;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    panel = sBcmPanel;
    table = bpResGetTexture(0);
    for (i = 0; i < 3; i++) {
        frame = bpTexGetFrame(table, i + 0x3e);
        bpTexSetQuadFrame(panel->slotsE[i].vertices, frame);
    }
}

#pragma push
#pragma opt_loop_invariants on
// Provisional name: 'Hints' = the three bottom icons are button hints (also lays out the description label)
// FUN_0022B630
void bcmPanelDrawHints(void)
{
    BcmPanel* work;
    void* commandAtlas;
    void* skillAtlas;
    f32 weight;
    s32 iconIndex;
    const BpTexFrameData* icon;
    BcmPanelSlot* iconSlot;
    f32 rect[4];
    BpTexColor corners[4];
    s32 cornerIndex;
    u32 frameAlpha;
    u8 labelColor[4];
    u32 packedColor;
    u32 tab;
    u32 overlayMode;
    FrFontLineLayout* label;
    FrFontLineLayout* previousLine;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    commandAtlas = bpResGetTexture(0);
    skillAtlas = bpResGetTexture(6);
    weight = work->weight;
    for (iconIndex = 0; iconIndex < 3; iconIndex++) {
        icon = bpTexGetFrame(commandAtlas, iconIndex + 0x3e);
        tab = work->curTab;
        switch (tab) {
        case 0:
            switch (iconIndex) {
            case 0:
                rect[0] = 233.0f;
                rect[1] = (f32)379;
                break;
            case 1:
                rect[0] = 98.0f;
                rect[1] = (f32)379;
                break;
            case 2:
                rect[0] = (f32)485;
                rect[1] = (f32)379;
                break;
            }
            break;
        case BCM_TAB_SKILL:
        case 1:
        case BCM_TAB_OPERATION:
        case BCM_TAB_PERSONA:
            switch (iconIndex) {
            case 0:
                rect[0] = 193.0f;
                rect[1] = (f32)379;
                break;
            case 1:
                rect[0] = 58.0f;
                rect[1] = (f32)379;
                break;
            case 2:
                rect[0] = (f32)445;
                rect[1] = (f32)379;
                break;
            }
            break;
        }
        /* The five panel tab states each supply an origin. */
        rect[2] = (f32)icon->width;
        rect[3] = (f32)icon->height;
        iconSlot = &work->slotsE[iconIndex];
        bpTexSetQuadRect(iconSlot->vertices, rect);
        for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
            BpTexColor* dest;
            const BpTexColor* source;

            source = &icon->corners[cornerIndex];
            dest = &corners[cornerIndex];
            *dest = *source;
            /* Retail reloads atlas alpha after copying the corner (0022B8AC). */
            frameAlpha = source->alpha;
            dest->alpha = (u8)((f32)frameAlpha * weight);
        }
        bpTexSetQuadCornerColors(iconSlot->vertices, corners);
    }
    labelColor[0] = 0xc6;
    labelColor[1] = 0xca;
    labelColor[2] = 0xdb;
    labelColor[3] = (u8)(229.5f * weight);
    packedColor = ((u32)labelColor[0] << 24) | ((u32)labelColor[1] << 16);
    packedColor = ((u32)labelColor[2] << 8) | packedColor | labelColor[3];
    tab = work->curTab;
    switch (tab) {
    case 0:
        label = work->ownedLayout;
        previousLine = label->prev;
        if (previousLine != NULL) {
            frFontSetLinePosition(previousLine, 0x1020, 0xbe8);
            frFontSetLinePosition(work->ownedLayout, 0x1020, 0xc98);
            label = work->ownedLayout;
            frFontSetListColor(label->prev, packedColor);
            frFontSetListColor(work->ownedLayout, packedColor);
        } else {
            frFontSetLinePosition(label, 0x1020, 0xbe8);
            frFontSetListColor(work->ownedLayout, packedColor);
        }
        break;
    case BCM_TAB_SKILL:
    case 1:
        label = work->ownedLayout;
        previousLine = label->prev;
        if (previousLine != NULL) {
            frFontSetLinePosition(previousLine, 0xc60, 0xbe8);
            frFontSetLinePosition(work->ownedLayout, 0xc60, 0xc98);
            label = work->ownedLayout;
            frFontSetListColor(label->prev, packedColor);
            frFontSetListColor(work->ownedLayout, packedColor);
        } else {
            frFontSetLinePosition(label, 0xc60, 0xbe8);
            frFontSetListColor(work->ownedLayout, packedColor);
        }
        if (work->skillIconVisible != 0) {
            u32 frameId;
            const BpTexFrameData* frame;
            frameId = work->skillIconIndex + 0x20;
            frame = bpTexGetFrame(skillAtlas, frameId);
            rect[0] = 161.0f;
            rect[1] = 380.0f;
            rect[2] = (f32)frame->width;
            rect[3] = (f32)frame->height;
            bpTexSetQuadRect(work->slot6900.vertices, rect);
            labelColor[0] = 0x8c;
            labelColor[1] = 0x96;
            labelColor[2] = 0xb4;
            labelColor[3] = (u8)(255.0f * weight);
            bpTexSetQuadColor(work->slot6900.vertices, labelColor);
        }
        break;
    case BCM_TAB_OPERATION:
        overlayMode = work->overlayKind;
        switch (overlayMode) {
        case 1:
        case 2:
            label = work->ownedLayout;
            previousLine = label->prev;
            if (previousLine != NULL) {
                frFontSetLinePosition(previousLine, 0xc60, 0xbe8);
                frFontSetLinePosition(work->ownedLayout, 0xc60, 0xc98);
                label = work->ownedLayout;
                frFontSetListColor(label->prev, packedColor);
                frFontSetListColor(work->ownedLayout, packedColor);
            } else {
                frFontSetLinePosition(label, 0xc60, 0xbe8);
                frFontSetListColor(work->ownedLayout, packedColor);
            }
            break;
        }
        break;
    }
}
#pragma pop
#pragma opt_loop_invariants reset

// Previous body was a wrong-helper stub unrelated to retail (720B window).
// Rewritten from disasm: retail draws 3 rects (2 sharing a resource fetch)
// with a shared alpha255=255*weight computed once and reused, matching
// Provisional name: 'HintTexts': one pass that renders the hint icons, the description label and the skill icon
// FUN_0022BCF0
void bcmPanelDrawHintTexts(void)
{
    BcmPanel* work;
    void*table6;
    void*resource;
    RwRaster* texture;
    s32 i;
    u32 state1;
    u32 state2;
    u32 flag;
    BcmPanelSlot* record;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    bpResGetTexture(0);
    table6 = bpResGetTexture(6);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (0));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    for (i = 0; i < 3; i++) {
        record = work->slotsE + i;
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)record), 4, 0, 1, 2);
        RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)record), 4, 0, 2, 3);
    }

    state1 = work->curTab;
    flag = 0;
    switch (state1) {
    case 0:
    case 2:
    case 1:
        flag = 1;
        break;
    case 3:
        state2 = work->overlayKind;
        switch (state2) {
        case 1:
            flag = 1;
            break;
        }
        break;
    }

    if (flag != 0) {
        frFontDrawListEx(work->ownedLayout, 1, 0);
        if (work->skillIconVisible != 0) {
            resource = bpTexGetFrame(table6, work->skillIconIndex + 0x20);
            texture = bpTexGetFrameRaster(resource);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(work->slot6900.vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->slot6900.vertices, 4, 0, 2, 3);
        }
    }
}

/* measured: after typing the cost field, stage the cost-glyph array
 * and capacity before the unsigned formatter call (nd 11 -> 0). */
#pragma push
#pragma opt_dead_assignments off
/* Show the confirmed skill's panel (single record, layout a).
 * Builds the 'single' record (layout a: label, cost digits with bpIFontSetNumber, frames of atlases 0 and 6) of the
 * confirmed skill. */
// FUN_0022BF60
void bcmPanelShowConfirmedSkill(void)
{
    BcmPanel* base;
    BcmPanelRecordA* slot;
    void*table0;
    void*table6;
    void*resource;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = sBcmPanel;
    table0 = bpResGetTexture(0);
    table6 = bpResGetTexture(6);
    bcmPanelInitConfirmedQuads();
    slot = &base->single.a;
    switch (slot->state) {
    case 0:
        resource = bpTexGetFrame(table0, 0x30);
        break;
    case 1:
        resource = bpTexGetFrame(table0, 0x31);
        break;
    }
    bpTexSetQuadFrame(slot->icon.vertices, resource);
    {
        BcmPanelSlot* glyphs = slot->cost;
        s32 capacity = ARRAY_SIZE(slot->cost);
        bpIFontSetNumber(&glyphs->vertices, capacity, slot->costValue, 1);
    }
    resource = bpTexGetFrame(table6, 0x2b);
    bpTexSetQuadFrame(slot->badge.vertices, resource);
    base->overlayKind = 3;
}
#pragma pop

/* Hide the confirmed skill's panel (clears the single-record tag).
 * sBcmPanel->overlayKind = 0 (the tag of the 'single' record union). */
// FUN_0022C0A0
void bcmPanelHideConfirmedSkill(void)
{
    K_ASSERT(sBcmPanel != NULL, 0xe6);
    (sBcmPanel)->overlayKind = 0;
}














/* W389 measured opt_lifetimes on: nd442/636B -> nd441/636B (window 640B). */



/* W310/W357 measured sflCardBeginRender: optimization_level 1 nd85/288B -> nd0/320B. */




/* W357 measured sflCardFindFreeNode: optimization_level 3 nd18/168B -> nd0/168B. */


/* Retail queueing performs its root census and action-record writes inline. */
/* W310 measured: opt_common_subs off nd434->407, object 668/672; reset nd434. */







/* W357 debt: sflCardUpdateNode at honest -O2 is 2860B vs 2656B window
 * (nd2145), 204B over. optimization_level 3 measures 2516B/2656
 * (nd1915) and preserves link layout; real repair needs retail frame
 * comparison, ordered helper call census, and the ABS_f32 stub sweep. */


/*
 * Retail offsets 0x9ec-0xbc4 count unowned roots, locate each by index, and redraw leaves.
 */
/* W310 measured: opt_loop_invariants on nd2267->2266, object 2908/3024; reset nd2267. */





/*
 * The command-panel work area lives in the same GP slot used by bcm_panel.c.
 */









/* measured: after typing the item count, stage the two real cost glyphs
 * and their capacity before the unsigned formatter call (nd 11 -> 0). */
#pragma push
#pragma opt_dead_assignments off
/* Show the confirmed item's panel (single record, layout b).
 * The same for the confirmed item (single record, layout b with the item count). */
// FUN_0022C0E0
void bcmPanelShowConfirmedItem(void)
{
    BcmPanel* base;
    BcmPanelRecordB* slot;
    void*table0;
    void*table6;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = sBcmPanel;
    table0 = bpResGetTexture(0);
    table6 = bpResGetTexture(6);
    bcmPanelInitConfirmedQuads();
    slot = &base->single.b;
    bpTexSetQuadFrame(slot->icon.vertices,
                 bpTexGetFrame(table0, 0x28));
    {
        BcmPanelSlot* digits = &slot->text;
        s32 capacity = 2;
        bpIFontSetNumber(&digits->vertices, capacity, slot->itemCount, 1);
    }
    bpTexSetQuadFrame(slot->badge.vertices,
                 bpTexGetFrame(table6, 0x1a));
    base->overlayKind = 4;
}
#pragma pop

// FUN_0022C1D0
void bcmPanelHideConfirmedItem(void)
{
    K_ASSERT(sBcmPanel != NULL, 0xe6);
    (sBcmPanel)->overlayKind = 0;
}

// FUN_0022C210
void bcmPanelInitConfirmedQuads(void)
{
    BcmPanel* base;
    void* table;
    BpTexFrameData* resource;

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = sBcmPanel;
    table = bpResGetTexture(0);
    resource = bpTexGetFrame(table, 0x42);
    bpTexSetQuadFrame(base->slot6a00.vertices, resource);
    bpTexSetQuadFrameMode(base->slot6b00.vertices, resource, 1);
    bpTexSetQuadFrame(base->slot6c00.vertices,
                 bpTexGetFrame(table, 0x43));
}

/* Lay out the three quads of the confirmed-command bar at y 317: left cap (atlas 0 frame 0x42) at x 57, the middle
 * piece (133 wide) after it and the right cap (frame 0x43) at x 400, each with alpha 255 * the panel's fade weight. */
// FUN_0022C2D0
void bcmPanelDrawConfirmedPanelLayout(void)
{
    BcmPanel* work;
    void*table0;
    BpTexFrameData* frame;
    f32 weight;
    f32 rect[4];
    u8 color[4];

    K_ASSERT(sBcmPanel != NULL, 0xe6);
    work = sBcmPanel;
    table0 = bpResGetTexture(0);
    weight = work->weight;

    frame = bpTexGetFrame(table0, 0x42);
    rect[0] = 57.0f;
    rect[1] = (f32)0x13d;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot6a00.vertices, rect);

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * weight);
    bpTexSetQuadColor(work->slot6a00.vertices, color);

    rect[0] = 57.0f + (f32)frame->width;
    rect[1] = (f32)0x13d;
    rect[2] = 133.0f;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot6b00.vertices, rect);

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * weight);
    bpTexSetQuadColor(work->slot6b00.vertices, color);

    frame = bpTexGetFrame(table0, 0x43);
    rect[0] = 400.0f;
    rect[1] = (f32)0x13d;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->slot6c00.vertices, rect);

    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * weight);
    bpTexSetQuadColor(work->slot6c00.vertices, color);
}







// FUN_0022C5A0
void bcmPanelDrawConfirmedPanel(void)
{
    u8* base;
    void*resource;
    K_ASSERT(sBcmPanel != NULL, 0xe6);
    base = (u8*)sBcmPanel;
    resource = bpTexGetFrame(bpResGetTexture(0), 0x42);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(resource));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(base + 0x6a00)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(base + 0x6a00)), 4, 0, 2, 3);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(base + 0x6b00)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(base + 0x6b00)), 4, 0, 2, 3);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(base + 0x6c00)), 4, 0, 1, 2);
    RwIm2DRenderTriangle((RwIm2DVertex *)((u32*)(base + 0x6c00)), 4, 0, 2, 3);
}




#pragma opt_common_subs reset

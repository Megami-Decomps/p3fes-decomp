#include "rw/rwcore.h"
#include "Main/Social/sfl_ids.h"
#include "Main/Social/sfl_count.h"
#include "libm.h"
#include "Main/datAuxData.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Social/sfl_res.h"
#include "rw/rprandom.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Social/sfl_cursor.h"
#include "Main/Social/sfl_card.h"

typedef struct {
    f32 sp80;
    f32 sp84;
    f32 sp88;
    f32 sp8C;
    f32 sp90;
    f32 sp94;
    f32 sp98;
    f32 sp9C;
    u8 padA0[0xc];
    u8 spAC;
    u8 spAD;
    u8 spAE;
    u8 spAF;
} SflCountStack;





/* Recovered battle-misc support prelude */
void sflCursorLayout(void);


typedef struct {
  u8 texturePadding[0x0c];
  s32 width;
  s32 height;
} SflCursorTexture;



enum SflCursorFlags {
    SFL_CURSOR_VISIBLE = 1,
    SFL_CURSOR_TRANSITIONING = 2
};

enum SflCursorTransition {
    SFL_CURSOR_MOVE = 0,
    SFL_CURSOR_CHANGE_SELECTION = 1, /* sflCursorChangeSelection jumps without the slide used by sflCursorMoveTo. */
    SFL_CURSOR_SHOW = 2,
    SFL_CURSOR_HIDE = 3
};



// FUN_0025a110
void sflCursorInit(SflCursorWork* work)
{

    work->flags = 0;
    gSflCursorWork = work;
}

// FUN_0025A120
void sflCursorShutdown(void)
{
    gSflCursorWork = NULL;
}

/* measured: sflCursorUpdate nd 149 -> 0 with loop invariants enabled. */
#pragma push
#pragma opt_loop_invariants on
/* Per-frame update of the card cursor (move / selection change / show / hide transitions and the per-card alpha). */
// FUN_0025A130
void sflCursorUpdate(void)
{
    SflCursorWork* work;
    SflCursorEntry* entry;
    s32 i;
    s32 maxAlpha;

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    if ((~work->flags & SFL_CURSOR_VISIBLE) == 0) {
        work->timer++;
        work->timer %= 60;
        if (work->flags & SFL_CURSOR_TRANSITIONING) {
            switch (work->state) {
            case SFL_CURSOR_MOVE:
            {
                RwV3d move;
                f32 t;
                work->frame++;
                if (work->frame == 4)
                    work->flags &= ~SFL_CURSOR_TRANSITIONING;
                t = (f32)work->frame / 4.0f;
                move.x = work->destination.x - work->origin.x;
                move.y = work->destination.y - work->origin.y;
                move.z = work->destination.z - work->origin.z;
                RwV3dScale(&move, &move, t);
                move.x += work->origin.x;
                move.y += work->origin.y;
                move.z += work->origin.z;
                work->location = move;
                break;
            }
            case SFL_CURSOR_CHANGE_SELECTION:
                work->frame++;
                if (work->frame == 4)
                    work->flags &= ~SFL_CURSOR_TRANSITIONING;
                break;
            case SFL_CURSOR_HIDE:
                work->frame++;
                if (work->frame == 16) {
                    work->flags &= ~SFL_CURSOR_TRANSITIONING;
                    work->flags &= ~SFL_CURSOR_VISIBLE;
                }
                break;
            case SFL_CURSOR_SHOW:
                work->frame++;
                if (work->frame == 16)
                    work->flags &= ~SFL_CURSOR_TRANSITIONING;
                break;
            }
        }
        maxAlpha = 0x100;
        for (i = 0; i < 6; i++) {
            entry = &work->entries[i];
            if (i == work->active) {
                if (entry->alpha < maxAlpha)
                    entry->alpha += 25;
                if (entry->alpha > maxAlpha)
                    entry->alpha = maxAlpha;
            } else {
                if (entry->alpha != 0)
                    entry->alpha -= 8;
                if (entry->alpha < 0)
                    entry->alpha = 0;
            }
            if (i == work->active) {
                if (entry->cardTintStrength < maxAlpha)
                    entry->cardTintStrength += 64;
                if (entry->cardTintStrength > maxAlpha)
                    entry->cardTintStrength = maxAlpha;
            } else {
                if (entry->cardTintStrength != 0)
                    entry->cardTintStrength -= 12;
                if (entry->cardTintStrength < 0)
                    entry->cardTintStrength = 0;
            }
        }
        sflCursorLayout();
    }
}

#pragma pop

/* Draws the card cursor (frame, highlight and overlay quads). */
// FUN_0025A440
void sflCursorDraw(void)
{
    SflCursorWork* work;
    s32 i;

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    if ((~work->flags & SFL_CURSOR_VISIBLE) == 0) {
        void* texture;

        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        texture = sflResGetBaseRaster(SFL_BASE_RASTER_CURSOR_MAIN);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
        RwIm2DRenderTriangle(work->primary, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->primary, 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->secondary, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->secondary, 4, 0, 2, 3);
        texture = sflResGetGroundRaster(SFL_GROUND_RASTER_CURSOR_PARTICLES);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
        RwIm2DRenderTriangle(work->tertiary, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->tertiary, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 6; i++) {
            SflCursorEntry* entry = &work->entries[i];
            s32 drawSelection = 0;

            if ((work->flags & SFL_CURSOR_TRANSITIONING) != 0 && work->state == SFL_CURSOR_CHANGE_SELECTION) {
                if (i == work->active || i == (s32)work->previous) {
                    drawSelection = 1;
                }
            } else if (i == work->active) {
                drawSelection = 1;
            }
            if (drawSelection) {
                texture = sflResGetBaseRaster(SFL_BASE_RASTER_CURSOR_HIGHLIGHT);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
                RwIm2DRenderTriangle(entry->highlight, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->highlight, 4, 0, 2, 3);
            }
            if (entry->alpha != 0) {
                texture = sflResGetBaseRaster(1);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
                RwIm2DRenderTriangle(entry->overlay, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->overlay, 4, 0, 2, 3);
            }
        }
    }
}

/* Shows the card cursor on the first card (fade in) when the pick phase starts. */
// FUN_0025A7D0
void sflCursorStart(void)
{
    SflCursorWork* work;
    s32 i;
    f32 width;
    f32 height;
    f32 rect[4];

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    work->flags = 0;

    {
        SflCursorTexture* tex = sflResGetBaseRaster(SFL_BASE_RASTER_CURSOR_MAIN);
        width = (f32)tex->width;
        height = (f32)tex->height;
        rect[0] = 1.0f / width;
        rect[1] = 0.0f / height;
        rect[2] = 117.0f / width;
        rect[3] = 32.0f / height;
        bpTexSetQuadUvRect(work->primary, rect);
        rect[0] = 1.0f / width;
        rect[1] = 32.0f / height;
        rect[2] = 117.0f / width;
        rect[3] = 32.0f / height;
        bpTexSetQuadUvRect(work->secondary, rect);
    }
    {
        SflCursorTexture* tex = sflResGetGroundRaster(SFL_GROUND_RASTER_CURSOR_PARTICLES);
        width = (f32)tex->width;
        height = (f32)tex->height;
        rect[0] = 0.0f / width;
        rect[1] = 84.0f / height;
        rect[2] = 63.0f / width;
        rect[3] = 20.0f / height;
        bpTexSetQuadUvRect(work->tertiary, rect);
    }
    sflCardGetRootPosition(0, &work->location);
    for (i = 0; i < 6; i++) {
        SflCursorEntry* entry = &work->entries[i];
        entry->alpha = 0;
        entry->cardTintStrength = 0;
        {
            SflCursorTexture* tex = sflResGetBaseRaster(SFL_BASE_RASTER_CURSOR_HIGHLIGHT);
            width = (f32)tex->width;
            height = (f32)tex->height;
            rect[0] = 0.0f / width;
            rect[1] = 0.0f / height;
            rect[2] = width / width;
            rect[3] = height / height;
            bpTexSetQuadUvRect(entry->highlight, rect);
        }
        {
            SflCursorTexture* tex = sflResGetBaseRaster(1);
            width = (f32)tex->width;
            height = (f32)tex->height;
            rect[0] = 0.0f / width;
            rect[1] = 0.0f / height;
            rect[2] = width / width;
            rect[3] = height / height;
            bpTexSetQuadUvRect(entry->overlay, rect);
        }
    }
    sflCursorLayout();
    work->active = 0;
    work->frame = 0;
    work->state = SFL_CURSOR_SHOW;
    work->flags |= SFL_CURSOR_TRANSITIONING;
    work->flags |= SFL_CURSOR_VISIBLE;
}


// FUN_0025AA70
void sflCursorHide(void)
{
    SflCursorWork* work;

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    work->frame = 0;
    work->state = SFL_CURSOR_HIDE;
    work->flags |= SFL_CURSOR_TRANSITIONING;
}

/* Recomputes the positions, alpha and pulse of the cursor's quads. */
// FUN_0025AAD0
void sflCursorLayout(void)
{
    SflCursorWork* work;
    SflCursorEntry* entry;
    SflCursorTexture* tex;
    struct SflCardNode* cardNode;
    s32 i;
    f32 width;
    f32 height;
    f32 alpha;
    f32 phase;
    f32 pulse;
    f32 brightness;
    f32 progress;
    f32 move;
    f32 ease;
    f32 root;
    s32 selected;
    u8 color[4];
    f32 pos[2];
    f32 overlayWidth;
    f32 overlayHeight;
    f32 posX;
    f32 posY;
    f32 scale;
    RwV3d node;
    BpTexGeometry rect;

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    sflResGetBaseRaster(SFL_BASE_RASTER_CURSOR_MAIN);
    rect[0] = 42.0f;
    rect[1] = 40.0f;
    rect[2] = 117.0f;
    rect[3] = 32.0f;
    bpTexSetQuadRect(work->primary, rect);
    rect[0] = 124.0f;
    rect[1] = 40.0f;
    rect[2] = 117.0f;
    rect[3] = 32.0f;
    bpTexSetQuadRect(work->secondary, rect);
    if (work->flags & SFL_CURSOR_TRANSITIONING) {
        switch (work->state) {
        case SFL_CURSOR_SHOW:
            alpha = (f32)work->frame / 16.0f;
            break;
        case SFL_CURSOR_HIDE:
            alpha = 1.0f - (f32)work->frame / 16.0f;
            break;
        default:
            alpha = 1.0f;
            break;
        }
    } else {
        alpha = 1.0f;
    }
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->primary, color);
    bpTexSetQuadColor(work->secondary, color);
    sflResGetGroundRaster(SFL_GROUND_RASTER_CURSOR_PARTICLES);
    rect[0] = 547;
    rect[1] = 406.0f;
    rect[2] = 63.0f;
    rect[3] = 20.0f;
    bpTexSetQuadRect(work->tertiary, rect);
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->tertiary, color);
    for (i = 0; i < 6; i++) {
        entry = &work->entries[i];
        selected = 0;
        if ((work->flags & SFL_CURSOR_TRANSITIONING) && work->state == SFL_CURSOR_CHANGE_SELECTION) {
            if (i == work->active || i == work->previous) {
                selected = 1;
            }
        } else if (i == work->active) {
            selected = 1;
        }
        if (selected) {
            tex = sflResGetBaseRaster(SFL_BASE_RASTER_CURSOR_HIGHLIGHT);
            width = (f32)tex->width;
            height = (f32)tex->height;
            if ((work->flags & SFL_CURSOR_TRANSITIONING) && work->state == SFL_CURSOR_CHANGE_SELECTION) {
                sflCardGetRootPosition(i, &node);
                gcPoseProjectToScreen(pos, &node);
                posX = pos[0];
                posY = pos[1];
            } else {
                gcPoseProjectToScreen(pos, &work->location);
                posX = pos[0];
                posY = pos[1];
            }
            scale = 1.0f;
            if (work->flags & SFL_CURSOR_TRANSITIONING) {
                switch (work->state) {
                case SFL_CURSOR_MOVE:
                    move = (f32)work->frame / 4.0f;
                    rwSqrt(&ease, 0.51f);
                    move = -0.7f + 1.4f * move;
                    rwSqrt(&root, 1.0f - move * move);
                    scale = 1.0f - (root - ease);
                    break;
                }
            }
            width = 450.0f * width / 100.0f * scale;
            height = 450.0f * height / 100.0f * scale;
            rect[0] = posX - width / 2.0f;
            rect[1] = posY - height / 2.0f;
            rect[2] = width;
            rect[3] = height;
            bpTexSetQuadRect(entry->highlight, rect);
            phase = (f32)work->timer / 60.0f;
            pulse = (1.0f + sinf(3.1415927f * (2.0f * phase))) / 2.0f;
            brightness = 0.2f + 0.4f * pulse;
            color[0] = 200;
            color[1] = 200;
            color[2] = 250;
            if ((work->flags & SFL_CURSOR_TRANSITIONING) && work->state == SFL_CURSOR_CHANGE_SELECTION) {
                if (i == work->active) {
                    progress = (f32)work->frame / 4.0f;
                } else {
                    progress = (f32)(4 - work->frame) / 4.0f;
                }
                color[3] = (u8)(alpha * (255.0f * progress * brightness));
            } else {
                color[3] = (u8)(255.0f * brightness * alpha);
            }
            bpTexSetQuadColor(entry->highlight, color);
        }
        if (entry->alpha != 0) {
            sflCardGetRootPosition(i, &node);
            gcPoseProjectToScreen(pos, &node);
            tex = sflResGetBaseRaster(1);
            overlayWidth = (f32)tex->width;
            overlayHeight = (f32)tex->height;
            posX = pos[0] - 92.0f;
            posY = pos[1] - 105.0f;
            overlayWidth = 260.0f * overlayWidth / 100.0f;
            overlayHeight = 260.0f * overlayHeight / 100.0f;
            rect[0] = posX;
            rect[1] = posY;
            rect[2] = overlayWidth;
            rect[3] = overlayHeight;
            bpTexSetQuadRect(entry->overlay, rect);
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
            color[3] = (u8)(255.0f * (f32)entry->alpha / 256.0f * alpha);
            bpTexSetQuadColor(entry->overlay, color);
        }
        if (entry->cardTintStrength != 0) {
            cardNode = sflCardFindRootByIndex(i);
            sflCardTintLeafPanelsPink((f32)entry->cardTintStrength / 256.0f * alpha, cardNode);
        }
    }
}

// FUN_0025B300
void sflCursorMoveTo(u32 cardIndex)
{
    SflCursorWork* work;

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    sflCardGetRootPosition(work->active, &work->origin);
    sflCardGetRootPosition(cardIndex, &work->destination);
    work->location = work->origin;
    work->previous = work->active;
    work->active = cardIndex;
    work->frame = 0;
    work->state = SFL_CURSOR_MOVE;
    work->flags |= SFL_CURSOR_TRANSITIONING;
    sflCursorLayout();
}

// FUN_0025B3B0
void sflCursorChangeSelection(u32 cursorId)
{
    SflCursorWork* work;

    K_ASSERT(gSflCursorWork != NULL, 0x47);
    work = gSflCursorWork;
    sflCardGetRootPosition(cursorId, &work->location);
    work->previous = work->active;
    work->active = cursorId;
    work->frame = 0;
    work->state = SFL_CURSOR_CHANGE_SELECTION;
    work->flags |= SFL_CURSOR_TRANSITIONING;
    sflCursorLayout();
}

/* Recovered battle-misc harvest: 0x0025AAD0-0x0025AAD0 */
// FUN_0025B440


void datInitShufflePickCounter(void)
{
  u32 limit;

  limit = 0x18;
  limit += (u32)RpRandom() % 5;
  datSetAuxData(DATAUX_SHUFFLE_COUNTER,0);
  datSetAuxData(DATAUX_SHUFFLE_COUNTER_LIMIT,limit);
}




/* Recovered battle-misc support prelude */






/* Recovered battle-misc harvest: 0x0025B4F0-0x0025BBF0 */

/* Removing this worsens sflCountUpdate (nd14 -> nd133) - measured W161. */

#pragma opt_loop_invariants reset

#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Social/sfl_ids.h"
#include "Main/Battle/Cmd/bp_dialog.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "rw/rwcore.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Social/sfl_res.h"
#include "h_snd.h"
#include "Main/Social/sfl_count.h"
#include "hsndIds.h"






/* Recovered battle-misc support prelude */

/* 0x30 bytes. Scratch corners and colour of one count-panel quad. */
typedef struct SflCountStack
{
    BpTexGeometry points; // 0x00: packed x, y coordinates
    u8 pad_20[0x0c];         // 0x20
    u8 color[4];             // 0x2c
} SflCountStack;

/* 0x14 bytes. Frame info of an atlas entry (FUN_0020e610 result). */
typedef struct SflCountFrame
{
    u32 parent; // 0x00
    u32 cpPixels; // 0x04
    u32 palette; // 0x08
    s32 width;  // 0x0c
    s32 height; // 0x10
} SflCountFrame;

// FUN_0025b4a0
void sflCountInit(SflCountWork* work)
{
    work->flags = 0;
    gSflCountWork = work;
}

// FUN_0025b4b0
void sflCountShutdown(void)
{
    K_ASSERT(gSflCountWork != NULL, 0x2b);
    gSflCountWork = NULL;
}

/* Start the card-selection countdown with full-raster UVs on both layers of all three icons. Reset both counters
 * and cancel any fade-out. Unless ended early, the icons pulse at frames 90, 120 and 150 and the panel deactivates
 * at 180. */
// FUN_0025B4F0
void sflCountStart(void)
{
    SflCountWork* work;
    SflCountFrame* frame;
    s32 i;
    f32 width;
    f32 height;
    f32 transform[4];

    K_ASSERT(gSflCountWork != NULL, 0x2b);
    work = gSflCountWork;
    for (i = 0; i < 3; i++) {
        frame = (SflCountFrame*)sflResGetBaseSecondaryRaster(i);
        width = (f32)frame->width;
        height = (f32)frame->height;
        transform[0] = 0.0f / width;
        transform[1] = 0.0f / height;
        transform[2] = width / width;
        transform[3] = height / height;
        bpTexSetQuadUvRect(work->animatedSlots[i].vertices, transform);
        bpTexSetQuadUvRect(work->fixedSlots[i].vertices, transform);
    }
    work->lifeFrames = 0;
    work->fadeFrames = 0;
    work->flags &= ~2;
    work->flags |= SFL_COUNT_ACTIVE;
}

// FUN_0025b5f0
void sflCountFadeOut(void)
{
    SflCountWork* work;

    K_ASSERT(gSflCountWork != NULL, 0x2b);
    work = gSflCountWork;
    work->fadeFrames = 0;
    work->flags |= SFL_COUNT_FADE_OUT_REQUESTED;
}

/* Recovered battle-misc harvest: 0x0025B4F0-0x0025BBF0 */
// FUN_0025b640
u32 sflCountIsActive(void)
{
    K_ASSERT(gSflCountWork != NULL, 0x2b);
    return gSflCountWork->flags & SFL_COUNT_ACTIVE;
}

/* Keep the affine transforms in three passes (without loop hoisting: nd 123, 1,376 B).
 * Disabling arithmetic reassociation preserves the final translation's operand order (nd 4 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_arithtransformation off
/* Per-frame update of the countdown panel (lifetime, fade-out and the three icon pulses). */
// FUN_0025B690
void sflCountUpdate(void)
{
    SflCountWork* work;
    RwRaster* icon;
    f32* xy;
    u32 flags;
    s32 i;
    s32 startFrame;
    s32 elapsed;
    s32 loop;
    f32 scale;
    f32 fadeScale;
    f32 opaque;
    f32 alpha;
    f32 opacity;
    f32 ratio;
    SflCountStack stack;

    K_ASSERT(gSflCountWork != NULL, 0x2b);
    work = gSflCountWork;
    if ((~work->flags & 1) == 0) {
        work->lifeFrames = work->lifeFrames + 1;
        if (work->lifeFrames == 0xb4) {
            flags = work->flags & ~2;
            work->flags = flags;
            work->flags = flags & ~1;
        }
        if (work->flags & SFL_COUNT_FADE_OUT_REQUESTED) {
            work->fadeFrames = work->fadeFrames + 1;
            if (work->fadeFrames == 0x14) {
                flags = work->flags & ~2;
                work->flags = flags;
                work->flags = flags & ~1;
            }
            ratio = (f32)work->fadeFrames;
            ratio = ratio / 20.0f;
            opaque = 1.0f;
            fadeScale = opaque - ratio;
        } else {
            opaque = 1.0f;
            fadeScale = opaque;
        }
        for (i = 0; i < 3; i++) {
            RwV2d extents;
            icon = sflResGetBaseSecondaryRaster(i);
            extents.x = (f32)icon->width;
            extents.y = (f32)icon->height;
            extents.x = 2.6f * extents.x;
            extents.y = 2.6f * extents.y;
            stack.points[0] = 236.0f;
            stack.points[1] = 196.0f;
            stack.points[2] = 236.0f + extents.x;
            stack.points[3] = 196.0f;
            stack.points[4] = stack.points[2];
            stack.points[5] = 196.0f + extents.y;
            stack.points[6] = 236.0f;
            stack.points[7] = stack.points[5];
            /* Past the pulse the quad is transparent. Retail leaves the scale in f24
             * unchanged in that case, including when the first icon has already faded. */
            startFrame = (2 - i) * 0x1e + 0x5a;
            if (work->lifeFrames < startFrame) {
                scale = opaque;
            } else {
                elapsed = work->lifeFrames - startFrame;
                if (elapsed < 0x14) {
                    scale = 0.5f + ((f32)elapsed / 20.0f);
                }
            }
            for (loop = 0; loop < 4; loop++) {
                xy = &stack.points[2 * loop];
                xy[0] -= 319.0f;
                xy[1] -= 279.0f;
            }
            for (loop = 0; loop < 4; loop++) {
                xy = &stack.points[2 * loop];
                xy[0] *= scale;
                xy[1] *= scale;
            }
            for (loop = 0; loop < 4; loop++) {
                xy = &stack.points[2 * loop];
                xy[0] += 319.0f;
                xy[1] += 279.0f;
            }
            bpTexSetQuadCorners(work->animatedSlots[i].vertices, stack.points);
            stack.points[0] = 236.0f;
            stack.points[1] = 196.0f;
            stack.points[2] = extents.x;
            stack.points[3] = extents.y;
            bpTexSetQuadRect(work->fixedSlots[i].vertices, stack.points);
            if (work->lifeFrames < startFrame) {
                alpha = 0.0f;
            } else {
                elapsed = work->lifeFrames - startFrame;
                if (elapsed == 0) {
                    sdkSndStartStream(HSND_BANK_BATTLE_SE, 1, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_COUNT_START);
                }
                if (elapsed < 0xa) {
                    alpha = (f32)elapsed / 10.0f;
                } else if (elapsed < 0xf) {
                    alpha = opaque;
                } else if (elapsed < 0x14) {
                    alpha = opaque - ((f32)(elapsed - 0xf) / 5.0f);
                } else {
                    alpha = 0.0f;
                }
            }
            stack.color[0] = 0xff;
            stack.color[1] = 0xff;
            stack.color[2] = 0xff;
            opacity = 255.0f * alpha * fadeScale;
            stack.color[3] = (u8)(0.25f * opacity);
            bpTexSetQuadColor(work->animatedSlots[i].vertices, stack.color);
            stack.color[0] = 0xff;
            stack.color[1] = 0xff;
            stack.color[2] = 0xff;
            stack.color[3] = (u8)opacity;
            bpTexSetQuadColor(work->fixedSlots[i].vertices, stack.color);
        }
    }
}
#pragma pop

/* While active, draw each countdown icon as an animated quad followed by its fixed quad. Set linear filtering and
 * back-face culling, leaving depth testing and writes disabled. */
// FUN_0025BBF0
void sflCountDraw(void)
{
    SflCountWork* work;
    void* resource;
    s32 i;

    K_ASSERT(gSflCountWork != NULL, 0x2b);
    work = gSflCountWork;
    if ((~work->flags & 1) == 0) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);

        for (i = 0; i < 3; i++) {
            resource = sflResGetBaseSecondaryRaster(i);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, resource);
            RwIm2DRenderTriangle(work->animatedSlots[i].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->animatedSlots[i].vertices, 4, 0, 2, 3);
            RwIm2DRenderTriangle(work->fixedSlots[i].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->fixedSlots[i].vertices, 4, 0, 2, 3);
        }
    }
}




/* Recovered battle-misc support prelude */








/* Recovered battle-misc harvest: 0x0025BE60-0x0025CF20 */

// W389 measured source regrouping plus six-knob singles/pairs: nd2/1940B
// -> nd2/1940B (window 1952B). Residual is commutative operand order of
// `mul.s $f20, $f20, $f0` versus retail's `mul.s $f20, $f0, $f20`;
// MWCCPS2 b210 canonicalizes the source form.

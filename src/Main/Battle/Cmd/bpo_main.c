#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bpd_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "rw/rwplcore.h"

#include "Battle/btlUnit.h"
#include "rw/rwcore.h"
#include "Main/Battle/Cmd/bpo_main.h"
#include "h_snd.h"
#include "libm.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Data/datCalc.h"
#include "hsndIds.h"





/* Recovered battle-misc support prelude */
void bpoAnimateQuads(void);


void bpoAnimateQuads(void);




// FUN_00251f20
void bpoInit(BpoVoiceWork* work)
{
    work->flags = 0;
    gBpoMainWork = work;
}
// FUN_00251f30
void bpoShutdown(void)
{
    gBpoMainWork = NULL;
}

/* r2 attack run: bpoAnimateQuads runs the 31 flips after it. */
/* Restart the One More popup at timer 0 and play its sound. Set all three quads to atlas frame 0x39 for
 * UNIT_GENUS_PC (mode 0) or 0x3a otherwise (mode 1). The popup fades to zero by frame 30. */
// FUN_00251F40
void bpoStartTurnPopup(s32 mode)
{
    u32 flags;
    BpoVoiceWork* work;
    void*texture;
    void*frame;

    K_ASSERT(gBpoMainWork != NULL, 0x36);
    work = gBpoMainWork;
    texture = bpResGetTexture(1);
    work->flags = 0;
    work->mode = mode;
    switch (mode) {
    case 0:
        frame = bpTexGetFrame(texture, 0x39);
        break;
    case 1:
        frame = bpTexGetFrame(texture, 0x3a);
        break;
    }
    bpTexSetQuadFrame(work->quads[0], frame);
    bpTexSetQuadFrame(work->quads[1], frame);
    bpTexSetQuadFrame(work->quads[2], frame);
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0xf, 2, HSND_BSE_TURN_POPUP);
    work->timer = 0;
    flags = work->flags | 1;
    work->flags = flags;
    work->flags = flags | 2;
}

/* Recovered battle-misc harvest: 0x00251F40-0x00252340 */
// FUN_00252060
void bpoUpdate(void)
{
    BpoVoiceWork* p;

    K_ASSERT(gBpoMainWork != NULL, 0x36);
    p = gBpoMainWork;
    if ((~p->flags & 1) == 0)
    {
        if ((int)p->timer < 0x1e)
        {
            p->timer = p->timer + 1;
        }
        else
        {
            p->flags &= 0xfffffffe;
        }
        bpoAnimateQuads();
    }
}

// FUN_002520F0
void bpoDraw(void)
{
    BpoVoiceWork* work;
    u32 flags;
    void* texture;
    void* frame;

    K_ASSERT(gBpoMainWork != NULL, 0x36);
    work = gBpoMainWork;
    texture = bpResGetTexture(1);
    flags = work->flags;
    if ((~flags & 1) == 0) {
        if ((flags & 2) != 0) {
            bpoAnimateQuads();
        }
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
        RwRenderStateSet(rwRENDERSTATECULLMODE, 2);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        // The only activation path (0x0028ac20) passes the 0/1 result of a genus test.
        switch (work->mode) {
        case 0:
            frame = bpTexGetFrame(texture, 0x39);
            break;
        case 1:
            frame = bpTexGetFrame(texture, 0x3a);
            break;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(work->quads[0], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[0], 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->quads[1], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[1], 4, 0, 2, 3);
        RwIm2DRenderTriangle(work->quads[2], 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quads[2], 4, 0, 2, 3);
    }
}

/* Draws the voice cut-in panels: the name plate, the rotated band behind it and the portrait that pops in.
 * measured: bpoAnimateQuads nd 220 -> 129 -> 0 with opt_loop_invariants on: retail hoists the 127/61 and 133/146 corner offsets out of
 * the four call-free corner loops. What closed the rest (43 edits):
 * - the timer ratio of the three eased scales is held in `t` before the sum, so the constant factor is loaded ahead of `1.0 - t`
 *   (0x00252624, 0x00252C0C, 0x00252C80); one `t` for all three (a ratio local with a single definition is sunk back into its use);
 * - `k = 0` precedes the angle conversion (0x0025287C), the loop itself starts at its test;
 * - the rotated y is `x * sin + y * cos`: retail calls sinf before cosf for both coordinates (0x002528F0). */
#pragma push
#pragma opt_loop_invariants on
/* Animate the corners and alpha of the popup quads.
 * Computes scale/rotation/alpha of the three quads from the timer (pop-in, angle, fade) and writes their vertices. */
// FUN_00252340
void bpoAnimateQuads(void)
{
    BpoVoiceWork* work;
    void* texture;
    BpTexFrameData* frame;
    f32 scale;
    f32 angle;
    f32 alpha;
    f32 radians;
    f32 popScale;
    f32 t;
    f32 corners[4][2];
    u8 color[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 m;
    s32 n;

    K_ASSERT(gBpoMainWork != NULL, 0x36);
    work = gBpoMainWork;
    texture = bpResGetTexture(1);
    switch (work->mode) {
    case 0:
        frame = bpTexGetFrame(texture, 0x39);
        break;
    case 1:
        frame = bpTexGetFrame(texture, 0x3a);
        break;
    }
    if (work->timer < 3) {
        alpha = (f32)work->timer / 3.0f;
    } else if (work->timer < 20) {
        alpha = 1.0f;
    } else if (work->timer < 30) {
        alpha = 1.0f - (f32)(work->timer - 20) / 10.0f;
    } else {
        alpha = 0.0f;
    }
    scale = 1.5f;
    corners[0][0] = 133.0f + (frame->width * -(scale - 1.0f)) / 2.0f;
    corners[0][1] = 146.0f + (frame->height * -(scale - 1.0f)) / 2.0f;
    corners[1][0] = frame->width * scale;
    corners[1][1] = frame->height * scale;
    bpTexSetQuadRect(work->quads[0], corners[0]);
    switch (work->mode) {
    case 0:
        color[0] = 0x66;
        color[1] = 0x99;
        color[2] = 0xff;
        break;
    case 1:
        color[0] = frame->corners[0].red;
        color[1] = frame->corners[0].green;
        color[2] = frame->corners[0].blue;
        break;
    }
    color[3] = 255.0f * alpha;
    bpTexSetQuadColor(work->quads[0], color);
    switch (work->mode) {
    case 0:
        t = (f32)work->timer / 30.0f;
        scale = 1.8f + 1.2f * (1.0f - t);
        break;
    case 1:
        scale = 1.8f + 1.2f * ((f32)work->timer / 30.0f);
        break;
    }
    switch (work->mode) {
    case 0:
        angle = 20.0f * ((f32)work->timer / 30.0f) - 10.0f;
        break;
    case 1:
        angle = 10.0f + -20.0f * ((f32)work->timer / 30.0f);
        break;
    }
    if (work->timer < 3) {
        alpha = (f32)work->timer / 3.0f;
    } else if (work->timer < 20) {
        alpha = 1.0f;
    } else if (work->timer < 30) {
        alpha = 1.0f - (f32)(work->timer - 20) / 10.0f;
    } else {
        alpha = 0.0f;
    }
    corners[0][0] = 0.0f;
    corners[0][1] = 0.0f;
    corners[1][0] = frame->width;
    corners[1][1] = 0.0f;
    corners[2][0] = frame->width;
    corners[2][1] = frame->height;
    corners[3][0] = 0.0f;
    corners[3][1] = frame->height;
    for (i = 0; i < 4; i++) {
        corners[i][0] -= 127.0f;
        corners[i][1] -= 61.0f;
    }
    for (j = 0; j < 4; j++) {
        corners[j][0] *= scale;
        corners[j][1] *= scale;
    }
    k = 0;
    radians = gPI2 * (2.0f * (angle / 360.0f));
    for (; k < 4; k++) {
        f32 x = corners[k][0] * cosf(radians) - corners[k][1] * sinf(radians);
        f32 y = corners[k][0] * sinf(radians) + corners[k][1] * cosf(radians);
        corners[k][0] = x;
        corners[k][1] = y;
    }
    for (l = 0; l < 4; l++) {
        corners[l][0] += 127.0f;
        corners[l][1] += 61.0f;
    }
    for (m = 0; m < 4; m++) {
        corners[m][0] += 133.0f;
        corners[m][1] += 146.0f;
    }
    bpTexSetQuadCorners(work->quads[1], corners[0]);
    switch (work->mode) {
    case 0:
        color[0] = 0;
        color[1] = 0;
        color[2] = 0xcc;
        break;
    case 1:
        color[0] = 0x99;
        color[1] = 0;
        color[2] = 0;
        break;
    }
    color[3] = 0.5f * (255.0f * alpha);
    bpTexSetQuadColor(work->quads[1], color);
    switch (work->mode) {
    case 0:
        frame = bpTexGetFrame(texture, 0x39);
        break;
    case 1:
        frame = bpTexGetFrame(texture, 0x3a);
        break;
    }
    if (work->timer < 0) {
        alpha = 0.0f;
    } else if (work->timer < 4) {
        alpha = (f32)work->timer / 4.0f;
    } else if (work->timer < 20) {
        alpha = 1.0f;
    } else if (work->timer < 30) {
        alpha = 1.0f - (f32)(work->timer - 20) / 10.0f;
    } else {
        alpha = 0.0f;
    }
    popScale = 0.0f;
    switch (work->mode) {
    case 0:
        if (work->timer < 0) {
            popScale = 1.0f;
        } else if (work->timer < 4) {
            t = (f32)work->timer / 4.0f;
            popScale = 1.5f + (1.0f - t);
        } else {
            popScale = 1.5f;
        }
        break;
    case 1:
        if (work->timer < 0) {
            popScale = 1.0f;
        } else if (work->timer < 4) {
            t = (f32)work->timer / 4.0f;
            popScale = 1.5f + -1.0f * (1.0f - t);
        } else {
            popScale = 1.5f;
        }
        break;
    }
    corners[0][0] = 133.0f + (frame->width * -(popScale - 1.0f)) / 2.0f;
    corners[0][1] = 146.0f + (frame->height * -(popScale - 1.0f)) / 2.0f;
    corners[1][0] = frame->width * popScale;
    corners[1][1] = frame->height * popScale;
    bpTexSetQuadRect(work->quads[2], corners[0]);
    switch (work->mode) {
    case 0:
        color[0] = 0x66;
        color[1] = 0x99;
        color[2] = 0xff;
        break;
    case 1:
        color[0] = frame->corners[0].red;
        color[1] = frame->corners[0].green;
        color[2] = frame->corners[0].blue;
        break;
    }
    color[3] = 255.0f * alpha;
    bpTexSetQuadColor(work->quads[2], color);
    work->flags &= ~2;
}
#pragma pop




/* Recovered battle-misc support prelude */









/* Removing this loses sflCardInit (MATCH nd0 -> MISMATCH nd16) - measured W161. */
#pragma opt_loop_invariants off
#pragma opt_loop_invariants on

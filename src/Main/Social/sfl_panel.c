#include "Main/Social/sfl_res.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "rw/rwcore.h"
#include "libm.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Social/sfl_panel.h"
#include "h_snd.h"
#include "Main/Social/sfl_ids.h"
#include "hsndIds.h"

/* This owner begins at 0x0023D7A0; 0x0023F480 switches to bi_main.c/DAT_007CE31C. */

float sinf(float);
float cosf(float);
void sflPanelUpdateQuads(void);


// FUN_0023D7A0
void sflPanelInit(SflPanelWork* work)
{

    work->flags = 0;
    gSflPanelWork = work;
}

// FUN_0023D7B0
void sflPanelShutdown(void)
{
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    gSflPanelWork = NULL;
}

// FUN_0023D7F0
void sflPanelActivate(void)
{
    SflPanelWork* work;
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;
    work->mode = SFL_PANEL_MODE_IDLE;
    K_ASSERT(~work->flags & 1, 0x9c);
    work->flags |= SFL_PANEL_FLAG_ACTIVE;
}

// FUN_0023D870
void sflPanelDeactivate(void)
{
    SflPanelWork* work;

    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;
    K_ASSERT(work->flags & 1, 0xa3);
    work->flags &= ~(u32)SFL_PANEL_FLAG_ACTIVE;
}

/* Per-frame update of the info panel animation (mode 0 also dollies the camera). */
// FUN_0023d8f0
void sflPanelUpdate(void)
{
    SflPanelWork* work;
    float t;
    RwV3d cameraOffset;
    float scale;
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;
    K_ASSERT(work->flags & 1, 0xb2);

    switch (work->mode) {
    case SFL_PANEL_MODE_OPENING:
        if (work->frame < 0x32) {
            work->frame++;
        } else {
            work->flags &= ~(u32)SFL_PANEL_FLAG_ANIMATING;
        }
        break;
    case SFL_PANEL_MODE_DOUBLE_UP_GLOW:
        if (work->frame < 0x1e) {
            work->frame++;
        } else {
            work->flags &= ~(u32)SFL_PANEL_FLAG_ANIMATING;
        }
        break;
    case SFL_PANEL_MODE_LAST_CHANCE_GLOW:
        if (work->frame < 0x1e) {
            work->frame++;
        } else {
            work->flags &= ~(u32)SFL_PANEL_FLAG_ANIMATING;
        }
        break;
    }
    sflPanelUpdateQuads();
    scale = 200.0f;

    switch (work->mode) {
    case SFL_PANEL_MODE_OPENING:
        if (work->frame < 0x32) {
            t = (float)(work->frame + 1) / 50.0f;
            t = t * scale - t * (t * 100.0f) - 100.0f;
            cameraOffset.x = 0.0f;
            cameraOffset.y = 0.0f;
            cameraOffset.z = t;
            RwFrameTranslate(kwlnGetMainCamera()->object.object.parent, &cameraOffset, 0);
        }
        break;
    default:
        break;
    }
}

/* Retail rodata 0x0068E800: key frames and values of the effect layers (four keys) and of the crest layer (three keys). */
extern const s32 gSflPanelEffectKeys[];
extern const f32 gSflPanelEffectScale[];
extern const f32 gSflPanelEffectAlpha[];
extern const s32 gSflPanelCrestKeys[];
extern const f32 gSflPanelCrestAlpha[];
extern f32 gSflPanelCrestAngle[];
extern f32 gSflPanelGlowAngle;

/* The base quad is scaled by the literal 1.0f: retail's first scale loop (0x0023DC44) keeps its test and increment and has no body,
 * because b210 folds a literal factor (and not a variable, a `const` or an inline argument). The secondary quad's real scale
 * is gSflPanelSecondaryScale. */
#define SFL_PANEL_BASE_SCALE 1.0f

/* measured: sflPanelUpdateQuads fnalign edit instructions 297 -> 157 with opt_loop_invariants (hoists the constants out of the quad
 * loops); the declaration order and the shared `ramp` (the case-1 scale, the glow-0 scale and the glow-1/2 alpha) fix
 * retail's f20-f24 assignment: 157 -> 0 together with the `t` locals, which fix the operand evaluation order. */
#pragma push
#pragma opt_loop_invariants on
/* Rebuilds the panel's quads (base, secondary, effect, glow) for the current mode and frame. */
// FUN_0023DAC0
void sflPanelUpdateQuads(void)
{
    f32 alpha;
    s32 idx;
    f32 alphaSecondary;
    s32 j;
    f32 glowW;
    s32 k;
    f32 center[2];
    u8 color[4];
    s32 i;
    f32 dir[2];
    f32 offset;
    f32* point;
    SflPanelWork* panel;
    f32 layout[4][2];
    f32 t;
    f32 glowH;
    f32 glowScale;
    f32 angle;
    f32 ramp;
    f32 size[2];
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    panel = gSflPanelWork;
    switch (panel->mode) {
    case 0:
        if (panel->frame < 4) {
            offset = (f32)0x20E;
        } else if (panel->frame < 8) {
            t = (f32)(panel->frame - 4) / 4.0f;
            offset = (f32)0x20E * (1.0f - t);
        } else {
            offset = 0.0f;
        }
        if (panel->frame < 0x1A) {
            alpha = 1.0f;
        } else {
            t = (f32)(panel->frame - 0x1A) / 24.0f;
            alpha = 1.0f - t;
        }
        layout[0][0] = 0.0f;
        layout[0][1] = 0.0f;
        layout[1][0] = 174.0f;
        layout[1][1] = 0.0f;
        layout[2][0] = 174.0f;
        layout[2][1] = 32.0f;
        layout[3][0] = 0.0f;
        layout[3][1] = 32.0f;
        for (k = 0; k < 4; k++) {
            point = layout[k];
            point[0] *= SFL_PANEL_BASE_SCALE;
            point[1] *= SFL_PANEL_BASE_SCALE;
        }
        for (k = 0; k < 4; k++) {
            point = layout[k];
            point[0] += 114.0f + offset;
            point[1] += 59.0f;
        }
        bpTexSetQuadRect(panel->base.vertices, layout[0]);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(panel->base.vertices, color);
        if (panel->frame < 4) {
            t = (f32)panel->frame / 4.0f;
            offset = (f32)0x266 * (1.0f - t);
        } else {
            offset = 0.0f;
        }
        if (panel->frame < 0x1A) {
            alphaSecondary = 1.0f;
        } else {
            t = (f32)(panel->frame - 0x1A) / 24.0f;
            alphaSecondary = 1.0f - t;
        }
        layout[0][0] = 0.0f;
        layout[0][1] = 0.0f;
        layout[1][0] = 64.0f;
        layout[1][1] = 0.0f;
        layout[2][0] = 64.0f;
        layout[2][1] = 64.0f;
        layout[3][0] = 0.0f;
        layout[3][1] = 64.0f;
        for (k = 0; k < 4; k++) {
            point = layout[k];
            point[0] *= gSflPanelSecondaryScale;
            point[1] *= gSflPanelSecondaryScale;
        }
        for (k = 0; k < 4; k++) {
            point = layout[k];
            point[0] += 26.0f + offset;
            point[1] += 65.0f;
        }
        bpTexSetQuadCorners(panel->secondary.vertices, layout[0]);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alphaSecondary);
        bpTexSetQuadColor(panel->secondary.vertices, color);
        break;
    case 1:
    case 2:
        for (i = 0; i < 2; i++) {
            switch (i) {
            case 0:
                dir[0] = 0.0f;
                dir[1] = -1.0f;
                if (panel->frame == 0x1E) {
                    idx = 3;
                } else {
                    idx = -1;
                    for (j = 0; j < 4; j++) {
                        if (panel->frame < gSflPanelEffectKeys[j]) {
                            idx = j - 1;
                            break;
                        }
                    }
                    K_ASSERT(idx >= 0, 0x1b7);
                    K_ASSERT(idx < 4, 0x1b8);
                }
                K_ASSERT(idx >= 0, 0x1bb);
                K_ASSERT(idx < 4, 0x1bc);
                t = (f32)(panel->frame - gSflPanelEffectKeys[idx]) /
                    (f32)(gSflPanelEffectKeys[idx + 1] - gSflPanelEffectKeys[idx]);
                alpha = gSflPanelEffectAlpha[idx] + t * (gSflPanelEffectAlpha[idx + 1] - gSflPanelEffectAlpha[idx]);
                ramp = gSflPanelEffectScale[idx] + t * (gSflPanelEffectScale[idx + 1] - gSflPanelEffectScale[idx]);
                break;
            case 1:
                ramp = 1.0f;
                if (panel->frame == 0x1E) {
                    ramp = gSflPanelCrestAngle[2];
                    idx = 2;
                } else {
                    idx = -1;
                    for (j = 0; j < 3; j++) {
                        if (panel->frame < gSflPanelCrestKeys[j]) {
                            idx = j - 1;
                            break;
                        }
                    }
                    K_ASSERT(idx >= 0, 0x1d8);
                }
                K_ASSERT(idx >= 0, 0x1db);
                K_ASSERT(idx < 3, 0x1dc);
                t = (f32)(panel->frame - gSflPanelCrestKeys[idx]) /
                    (f32)(gSflPanelCrestKeys[idx + 1] - gSflPanelCrestKeys[idx]);
                alpha = gSflPanelCrestAlpha[idx] + t * (gSflPanelCrestAlpha[idx + 1] - gSflPanelCrestAlpha[idx]);
                angle = gPI2 * (2.0f * ((gSflPanelCrestAngle[idx] +
                                         t * (gSflPanelCrestAngle[idx + 1] - gSflPanelCrestAngle[idx])) / 360.0f));
                dir[0] = sinf(angle);
                dir[1] = -cosf(angle);
                break;
            }
            center[0] = 320.0f;
            center[1] = 224.0f;
            size[0] = (f32)0x2B2 * ramp;
            size[1] = 488.0f * ramp;
            bpTexSetQuadRotated(panel->effect[i].vertices, center, dir, size);
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
            color[3] = (u8)(255.0f * alpha);
            bpTexSetQuadColor(panel->effect[i].vertices, color);
        }
        switch (panel->mode) {
        case 1:
            glowW = (f32)0x1CF;
            glowH = 89.0f;
            break;
        case 2:
            glowW = 510.0f;
            glowH = 89.0f;
            break;
        }
        dir[0] = sinf(gSflPanelGlowAngle);
        dir[1] = -cosf(gSflPanelGlowAngle);
        center[0] = 320.0f;
        center[1] = 182.0f;
        if (panel->frame < 7) {
            t = (f32)panel->frame / 7.0f;
            ramp = 1.0f + gSflPanelGlowPulse * (1.0f - t);
        } else {
            ramp = 1.0f;
        }
        if (panel->frame < 7) {
            alpha = (f32)panel->frame / 7.0f;
        } else if (panel->frame < 0xF) {
            alpha = 1.0f - (f32)(panel->frame - 7) / 8.0f;
        } else {
            alpha = 0.0f;
        }
        size[0] = glowW * ramp;
        size[1] = glowH * ramp;
        bpTexSetQuadRotated(panel->glow[0].vertices, center, dir, size);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * alpha);
        bpTexSetQuadColor(panel->glow[0].vertices, color);
        dir[0] = sinf(gSflPanelGlowAngle);
        dir[1] = -cosf(gSflPanelGlowAngle);
        center[0] = 320.0f;
        center[1] = 182.0f;
        if (panel->frame < 7) {
            ramp = 0.0f;
        } else if (panel->frame < 0xF) {
            ramp = (f32)(panel->frame - 7) / 8.0f;
        } else if (panel->frame < 0x16) {
            ramp = 1.0f;
        } else {
            ramp = 1.0f - (f32)(panel->frame - 0x16) / 8.0f;
        }
        glowScale = 1.0f;
        size[0] = glowW * glowScale;
        size[1] = glowH * glowScale;
        bpTexSetQuadRotated(panel->glow[1].vertices, center, dir, size);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * ramp);
        bpTexSetQuadColor(panel->glow[1].vertices, color);
        dir[0] = sinf(gSflPanelGlowAngle);
        dir[1] = -cosf(gSflPanelGlowAngle);
        center[0] = 320.0f;
        center[1] = 182.0f;
        if (panel->frame < 7) {
            glowScale = 1.0f;
        } else if (panel->frame < 0xF) {
            t = (f32)(panel->frame - 7) / 8.0f;
            glowScale = 1.0f + gSflPanelGlowPulse * (1.0f - t);
        } else if (panel->frame < 0x1A) {
            t = (f32)(panel->frame - 0xF) / 11.0f;
            glowScale = 1.0f + gSflPanelGlowPulse * t;
        } else {
            glowScale = 1.0f;
        }
        if (panel->frame < 7) {
            ramp = 0.0f;
        } else if (panel->frame < 0xF) {
            ramp = (f32)(panel->frame - 7) / 8.0f;
        } else if (panel->frame < 0x1A) {
            ramp = 1.0f - (f32)(panel->frame - 0xF) / 11.0f;
        } else {
            ramp = 0.0f;
        }
        size[0] = glowW * glowScale;
        size[1] = glowH * glowScale;
        bpTexSetQuadRotated(panel->glow[2].vertices, center, dir, size);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = (u8)(255.0f * ramp);
        bpTexSetQuadColor(panel->glow[2].vertices, color);
        break;
    }
}
#pragma pop
 

/* Draws the info panel. */
// FUN_0023E970
void sflPanelDraw(void)
{
    SflPanelWork* work;
    RwRaster* texture;
    s32 i;

    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;
    K_ASSERT(work->flags & 1, 0x29b);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    switch (work->mode) {
    case SFL_PANEL_MODE_OPENING: {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetBaseRaster(0));
        RwIm2DRenderTriangle(work->base.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->base.vertices, 4, 0, 2, 3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetBaseSecondaryRaster(work->slot - 1));
        RwIm2DRenderTriangle(work->secondary.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->secondary.vertices, 4, 0, 2, 3);
        break;
    }
    case SFL_PANEL_MODE_DOUBLE_UP_GLOW:
    case SFL_PANEL_MODE_LAST_CHANCE_GLOW:
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetEffectRaster(0));
        for (i = 0; i < 2; i++) {
            SflPanelQuad* quad = &work->effect[i];

            RwIm2DRenderTriangle(quad->vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertices, 4, 0, 2, 3);
        }
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);

        switch (work->mode) {
        case SFL_PANEL_MODE_DOUBLE_UP_GLOW:
            texture = sflResGetEffectRaster(1);
            break;
        case SFL_PANEL_MODE_LAST_CHANCE_GLOW:
            texture = sflResGetEffectRaster(2);
            break;
        }
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
        RwIm2DRenderTriangle(work->glow[2].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glow[2].vertices, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
        RwIm2DRenderTriangle(work->glow[1].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glow[1].vertices, 4, 0, 2, 3);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);
        RwIm2DRenderTriangle(work->glow[0].vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->glow[0].vertices, 4, 0, 2, 3);
        break;
    default:
        break;
    }
}

/* Starts the panel's opening animation (mode 0), labelled with the number of cards. */
// FUN_0023ee50
void sflPanelStartOpening(void)
{
    SflPanelWork* work;
    s32 selection;
    int* image;
    float uv[4];
    RwV3d origin;

    float width;
    float height;
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;
    selection = sflCardGetRootCount();
    origin.x = 0.0f;
    origin.y = 0.0f;
    origin.z = 0.0f;
    RwFrameTranslate(kwlnGetMainCamera()->object.object.parent, &origin, 0);
    K_ASSERT(selection != 0, 0x2fd);
    K_ASSERT(selection <= 6, 0x2fe);

    image = sflResGetBaseSecondaryRaster(selection - 1);
    width = (float)image[3];
    height = (float)image[4];
    uv[0] = 0.0f / width;
    uv[1] = 0.0f / height;
    uv[2] = width / width;
    uv[3] = height / height;
    bpTexSetQuadUvRect(work->secondary.vertices, uv);

    image = sflResGetBaseRaster(0);
    width = (float)image[3];
    height = (float)image[4];
    uv[0] = 1.0f / width;
    uv[1] = 0.0f / height;
    uv[2] = 174.0f / width;
    uv[3] = 32.0f / height;
    bpTexSetQuadUvRect(work->base.vertices, uv);

    work->frame = 0;
    work->mode = SFL_PANEL_MODE_OPENING;
    work->flags |= SFL_PANEL_FLAG_ANIMATING;
    work->slot = selection;
    sflPanelUpdateQuads();
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, 0);
}

/* Starts the panel's glow animation, variant A (mode 1). */
// FUN_0023f010
void sflPanelStartDoubleUpGlow(void)
{
    SflPanelWork* work;
    int* image;
    float uv[4];
    int i;
    float width;
    float height;

    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;

    {
        float u0;
        float v0;
        float u1;
        float v1;

        image = sflResGetEffectRaster(0);
        width = (float)image[3];
        height = (float)image[4];
        i = 0;
        u0 = 0.0f / width;
        v0 = 0.0f / height;
        u1 = width / width;
        v1 = height / height;
        while (i < 2) {
            uv[0] = u0;
            uv[1] = v0;
            uv[2] = u1;
            uv[3] = v1;
            bpTexSetQuadUvRect(work->effect[i].vertices, uv);
            i++;
        }
    }

    {
        float u0;
        float v0;
        float u1;
        float v1;

        image = sflResGetEffectRaster(1);
        width = (float)image[3];
        height = (float)image[4];
        i = 0;
        u0 = 1.0f / width;
        v0 = 1.0f / height;
        u1 = 463.0f / width;
        v1 = 89.0f / height;
        while (i < 3) {
            uv[0] = u0;
            uv[1] = v0;
            uv[2] = u1;
            uv[3] = v1;
            bpTexSetQuadUvRect(work->glow[i].vertices, uv);
            i++;
        }
    }

    work->frame = 0;
    work->mode = SFL_PANEL_MODE_DOUBLE_UP_GLOW;
    work->flags |= SFL_PANEL_FLAG_ANIMATING;
    sflPanelUpdateQuads();
}

/* Starts the panel's glow animation, variant B (mode 2). */
// FUN_0023f1d0
void sflPanelStartLastChanceGlow(void)
{
    SflPanelWork* work;
    int* image;
    float uv[4];
    int i;
    float width;
    float height;
    float u0;
    float v0;
    float u1;
    float v1;

    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    work = gSflPanelWork;

    image = sflResGetEffectRaster(0);
    width = (float)image[3];
    height = (float)image[4];
    i = 0;
    u0 = 0.0f / width;
    v0 = 0.0f / height;
    u1 = width / width;
    v1 = height / height;
    while (i < 2) {
        uv[0] = u0;
        uv[1] = v0;
        uv[2] = u1;
        uv[3] = v1;
        bpTexSetQuadUvRect(work->effect[i].vertices, uv);
        i++;
    }

    image = sflResGetEffectRaster(2);
    width = (float)image[3];
    height = (float)image[4];
    i = 0;
    u0 = 1.0f / width;
    v0 = 1.0f / height;
    u1 = 510.0f / width;
    v1 = 89.0f / height;
    while (i < 3) {
        uv[0] = u0;
        uv[1] = v0;
        uv[2] = u1;
        uv[3] = v1;
        bpTexSetQuadUvRect(work->glow[i].vertices, uv);
        i++;
    }

    work->frame = 0;
    work->mode = SFL_PANEL_MODE_LAST_CHANCE_GLOW;
    work->flags |= SFL_PANEL_FLAG_ANIMATING;
    sflPanelUpdateQuads();
}

// FUN_0023F390
u32 sflPanelIsAnimating(void)
{
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    return gSflPanelWork->flags & SFL_PANEL_FLAG_ANIMATING;
}

// Provisional name: the role of panel flag 8: read by no function of the decomp, only the 'pick phase begins' bracket is known
// FUN_0023F3E0
void sflPanelSetFlag8(void)
{
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    gSflPanelWork->flags |= SFL_PANEL_FLAG_AWAITING_PICK;
}

// Provisional name: the role of panel flag 8: read by no function of the decomp, only the 'pick confirmed' clear is known
// FUN_0023F430
void sflPanelClearFlag8(void)
{
    K_ASSERT(gSflPanelWork != NULL, 0x7f);
    gSflPanelWork->flags &= ~(u32)SFL_PANEL_FLAG_AWAITING_PICK;
}

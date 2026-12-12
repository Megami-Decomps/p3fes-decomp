#include "Kosaka/k_assert.h"
#include "GameIds/equipTypes.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "include_asm.h"
#include "temporary.h"
#include "fr_font_internal.h"
#include "frFont.h"
#include "itfMesManager.h"
#include "h_maestro.h"
#include "itfMesCallees.h"
#include "Main/Battle/Data/datCalc.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Script/scr.h"
#include "Script/scrTraceCode.h"
#include "Kosaka/k_assert.h"
#include "h_pad.h"
#include "h_snd.h"
#include "Main/g_data.h"
#include "Kernel/h_malloc.h"
#include "h_cutin.h"
#include "libm.h"
#include "dds3Process.h"
#include "Event/Fcl/fclPublic.h"
#include "pcId.h"
#include "g_flags.h"

#include "itfPanelTypes.h"
#include "frFontIds.h"
#include "itfMesIds.h"

typedef int (*code)(...);
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
/* Region call-cast macros */

/* declarations hoisted from between function bodies */

// Provisional name: whether the 8 points are two rects or one outline
extern s16 sItfPnlChoiceFrameCorners[];
extern const char* sItfMesFarewellPhrases[][4];
extern u32 datGetFarewellVariant(s32 index);
// Provisional name: the callee fmGslContDrawQuadSidesNoop is an empty function in retail so the role is only the one the call shape gives
extern u8 sItfPnlGradient1SideVertexOrder[4];
// Provisional name: the callee fmGslContDrawQuadSidesNoop is an empty function in retail so the role is only the one the call shape gives
extern u8 sItfPnlGradient2SideVertexOrder[4];
extern u8 sItfPnlQuadEdgesVertexOrder[4];
extern u8 sItfPnlQuadEdgesColorOrder[4];
extern u8 sItfPnlQuadVertexOrder[4];
// Provisional name: the callee is an empty function in retail so the order is only what the bytes and the count 6 show
extern u8 sItfPnlBandVertexOrder[6];
// Provisional name: the values do not alternate top and bottom the way the strip order suggests and the stub never reads them
extern u8 sItfPnlBandColorOrder[6];
extern u8 sItfPnlQuadColorOrder[4];
extern u32 gItfMesTag16UnusedArg0;
extern u32 gItfMesTag16UnusedArg1;
extern void MT_Scene_SetNpcModelIconById(u16 npcId,u16 value);

/* Absolute callback addresses keep the render-state setup in one local pointer. */

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void itfPnlDrawTriangleStrip(int x,int y,float depth,ItfMesVec2 *points,u32 count,u32 rgba,
                  s32 keepRenderState);
void itfPnlNoopBeforeDraw(s32 mode);
extern const s32 sItfMesBorderInsetY[3];
extern s16 fclBankManagerRequestBust(s32 id, s32 mask);
extern u8 H_Snd_PlayFile(s16 channel, const char* name);

/* Region call-cast macros */


/* opt_loop_invariants on: measured off nd 319, object 832/816 (over window); on nd 50, object 816/816 (retained). */
#pragma opt_loop_invariants on
/* Draw a triangle strip from a vertex list with the frame colour (asserts the vertex count). */
// FUN_003A87D0
void itfPnlDrawTriangleStrip(int x, int y, float depth, ItfMesVec2 *points, u32 count, u32 rgba,
                  s32 keepRenderState)
{
  RwSky2DVertex *vertices;
  u32 r;
  u32 g;
  u32 b;
  u32 a;
  u32 i;
  float fx;
  float fy;
  ItfMesVec2 *source;

  if ((points == NULL) || (count == 0)) {
    K_Assert("itfPanel.c", 0x39);
  }

  if (keepRenderState == 0) {
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);
    RwRenderStateSet(6, 1);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xe, NULL);
    RwRenderStateSet(1, NULL);
  }

  r = rgba >> 0x18 & 0xff;
  g = rgba >> 0x10 & 0xff;
  b = rgba >> 8 & 0xff;
  a = rgba & 0xff;
  depth = RwIm2DGetNearScreenZ() - depth;

  if ((keepRenderState != 0) || ((u8)rgba > 0)) {
    vertices = (RwSky2DVertex *)RwMalloc(count << 6, 0x40000);
    source = points;
    i = 0;
    fx = (float)x;
    fy = (float)y;
    while (i < count) {
      ItfMesVec2 *pt = &source[i];
      RwSky2DVertex *v = &vertices[i];
      v->u.els.scrVertex.x = fx + pt->x;
      v->u.els.scrVertex.y = fy + pt->y;
      v->u.els.scrVertex.z = depth;
      v->u.els.color.r = (float)r;
      v->u.els.color.g = (float)g;
      v->u.els.color.b = (float)b;
      v->u.els.color.a = (float)a;
      i = i + 1;
    }
    rwGlobals.device.fpIm2DRenderPrimitive(4, vertices, count);
    RwFree(vertices);
  }
}
#pragma opt_loop_invariants off

/* Allocates a frame task of the given kind (0..14) with its body block (size by kind), installs the open / close
 * steps of kinds 10..13 (a reset step too for kinds 10, 11 and 13; kind 14 has none) and, when `param` is not 0,
 * stores it in the first word of the body of kinds 6..9. */
// FUN_003A8B00
ItfMesFrameTask* itfPnlRegist2(s32 kind, u32 param)
{
    static s32 bodySize[0xf] = {0x60, 0x1c0, 0x160, 0x60, 0x30, 0x50, 4, 4, 0x64, 4, 0x10, 0x10, 0x10, 0x10, 0x10};
    ItfMesFrameTask* frame;
    void* body;

    printf("itfPnlRegist2()\n");
    if (kind < 0 || kind >= ITF_PNL_COUNT) {
        K_Assert("itfPanel.c", 0x1b5);
    }
    frame = H_Malloc(sizeof(ItfMesFrameTask));
    memset(frame, 0, sizeof(ItfMesFrameTask));
    frame->self = frame;
    frame->kind = kind;
    if (bodySize[kind] != 0) {
        body = H_Malloc(bodySize[kind]);
        frame->bodyBlock = body;
        frame->body = body;
        memset(body, 0, bodySize[kind]);
    }
    switch (kind) {
    case ITF_PNL_DIALOG:
        frame->step[0] = itfPnlDialogReset;
        frame->step[1] = itfPnlDialogOpenStep;
        frame->step[2] = itfPnlDialogCloseStep;
        break;
    case ITF_PNL_DIALOG_CHOICE:
        frame->step[0] = itfPnlDialogChoiceReset;
        frame->step[1] = itfPnlDialogChoiceOpenStep;
        frame->step[2] = itfPnlDialogChoiceCloseStep;
        break;
    case ITF_PNL_ASSIST:
        frame->step[1] = itfPnlAssistOpenStep;
        frame->step[2] = itfPnlAssistCloseStep;
        frame->step[3] = NULL;
        break;
    case ITF_PNL_POPUP:
        frame->step[0] = itfPnlPopupReset;
        frame->step[1] = itfPnlPopupOpenStep;
        frame->step[2] = itfPnlPopupCloseStep;
        break;
    case ITF_PNL_NONE:
        frame->step[1] = NULL;
        frame->step[2] = NULL;
        frame->step[3] = NULL;
        break;
    }
    if (param != 0) {
        switch (kind) {
        case ITF_PNL_WINDOW:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        case ITF_PNL_LABEL:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        case ITF_PNL_CHOICE_SHADE:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        case ITF_PNL_TEXTURED:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        }
    }
    return frame;
}

// FUN_003A8D60
void itfPnlRelease(ItfMesFrameTask* frame)
{
    printf("itfPnlRelease()\n");
    if (frame != NULL) {
        if (frame->body != NULL) {
            H_Free(frame->bodyBlock);
        }
        H_Free(frame->self);
    }
}

// FUN_003A8DC0
void itfPnlSetPosition(ItfMesFrameTask* frame, s32 x0, s32 y0, s32 x1, s32 y1, u32 color)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x24e);
    }
    printf("itfPnlSetPosition()\n");
    frame->rect[0] = x0;
    frame->rect[1] = y0;
    frame->rect[2] = x1;
    frame->rect[3] = y1;
    frame->color = color;
    if (gItfPnlGeomFuncs[frame->kind] != NULL) {
        gItfPnlGeomFuncs[frame->kind](frame->body, x0, y0, x1, y1);
    }
}

// FUN_003A8EA0
void itfPnlSetPositionOffset(ItfMesFrameTask* frame, s32 dx0, s32 dy0, s32 dx1, s32 dy1, s32 dColor)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x270);
    }
    printf("itfPnlSetPositionOffset()\n");
    frame->rect[0] += dx0;
    frame->rect[1] += dy0;
    frame->rect[2] += dx1;
    frame->rect[3] += dy1;
    frame->color += dColor;
    if (gItfPnlGeomFuncs[frame->kind] != NULL) {
        gItfPnlGeomFuncs[frame->kind](frame->body, frame->rect[0], frame->rect[1], frame->rect[2], frame->rect[3]);
    }
}

// FUN_003A8FB0
void itfPnlSetColor(ItfMesFrameTask* frame, s32 r, s32 g, s32 b, s32 a)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x294);
    }
    printf("itfPnlSetColor()\n");
    frame->rgba[0] = r;
    frame->rgba[1] = g;
    frame->rgba[2] = b;
    frame->rgba[3] = a;
    if (gItfPnlColorFuncs[frame->kind] != NULL) {
        gItfPnlColorFuncs[frame->kind](frame->body, r, g, b, a);
    }
}

// Provisional name: role read from the body and callers (Draws a frame (its kind's draw hook)), no retail string names it
// FUN_003A9080
void itfPnlDraw(ItfMesFrameTask* frame, s32 unused)
{
    itfPnlNoopBeforeDraw(0);
    itfPnlDispatchDraw(frame, 0);
}


// FUN_003A90C0
void itfPnlDispatchDraw(ItfMesFrameTask* frame, s32 mode)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x2d6);
    }
    gItfPnlDrawFuncs[frame->kind](frame, mode);
}

// FUN_003A9140
s32 itfPnlDialogReset(ItfMesFrameTask* frame)
{
    memset(frame->body, 0, sizeof(ItfMesFrameAnim));
    return 0;
}

// FUN_003A9170
s32 itfPnlDialogOpenStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    anim->slide = 100 - anim->tick * 100 / 6;
    if (anim->tick > 1) {
        anim->alpha = anim->tick * 255 / 6;
    } else {
        anim->alpha = 0;
    }
    if (anim->tick >= 6) {
        anim->phase = 2;
        anim->tick = 0;
        anim->slide = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A9230
s32 itfPnlDialogCloseStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = 0xff - anim->tick * 0xff / 10;
    if (anim->tick >= 10) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}



// FUN_003A92A0
s32 itfPnlDialogChoiceReset(ItfMesFrameTask* frame)
{
    memset(frame->body, 0, sizeof(ItfMesFrameAnim));
    return 0;
}

// FUN_003A92D0
s32 itfPnlDialogChoiceOpenStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    if (anim->tick < 4) {
        anim->slide = 100 - anim->tick * 100 / 4;
        anim->alpha = anim->tick * 255 / 10;
    } else {
        anim->slide = 0;
        anim->alpha = 0xff;
    }
    if (anim->tick >= 10) {
        anim->phase = 2;
        anim->tick = 0;
        anim->slide = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A93A0
s32 itfPnlDialogChoiceCloseStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = (1 - anim->tick) * 255;
    if (anim->tick > 0) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}

// FUN_003A9400
s32 itfPnlAssistOpenStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    anim->alpha = anim->tick * 255 / 15;
    if (anim->tick >= 15) {
        anim->phase = 2;
        anim->tick = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A9470
s32 itfPnlAssistCloseStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = 0xff - anim->tick * 255 / 5;
    if (anim->tick >= 5) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}

// FUN_003A94E0
s32 itfPnlPopupReset(ItfMesFrameTask* frame)
{
    memset(frame->body, 0, sizeof(ItfMesFrameAnim));
    return 0;
}

// FUN_003A9510
s32 itfPnlPopupOpenStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    anim->alpha = anim->tick * 255 / 6;
    if (anim->tick >= 6) {
        anim->phase = 2;
        anim->tick = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A9580
s32 itfPnlPopupCloseStep(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = 0xff - anim->tick * 255 / 10;
    if (anim->tick >= 10) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}

// FUN_003A95F0
s32 itfPnlRunResetStep(ItfMesFrameTask* frame)
{
    if (frame->step[0] != NULL) {
        return frame->step[0](frame);
    }
    return 1;
}

// FUN_003A9630
s32 itfPnlRunOpenStep(ItfMesFrameTask* frame)
{
    if (frame->step[1] != NULL) {
        return frame->step[1](frame);
    }
    return 1;
}

// FUN_003A9670
s32 itfPnlRunCloseStep(ItfMesFrameTask* frame)
{
    if (frame->step[2] != NULL) {
        return frame->step[2](frame);
    }
    return 1;
}

// FUN_003A96B0
s32 itfPnlRunIdleStep(ItfMesFrameTask* frame)
{
    if (frame->step[3] != NULL) {
        return frame->step[3](frame);
    }
    return 1;
}

// FUN_003A96F0
void itfPnlSetGeomStrips(ItfMesStrip* strip, s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 column[4];
    s32 i;

    column[0] = x0;
    column[1] = x0 + 0x200;
    column[2] = x1 - 0x200;
    column[3] = x1;
    if (x1 - 0x200 < x0 + 0x200) {
        column[1] = x0 + ((x1 - x0) >> 1);
        column[2] = column[1];
    }
    for (i = 0; i < 4; i++) {
        strip->x0 = column[i];
        strip->y0 = y0;
        strip->x1 = column[i];
        strip->y1 = y1;
        strip++;
    }
}


/* measured: itfPnlSetGeomGradient1 nd 176 -> 0 with opt_lifetimes and opt_loop_invariants. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Set the 4 x 4 grid of points of the first gradient frame kind from its rect: columns x0 - 0x100, x0 + 0x200, x1 -
 * 0x200, x1 + 0x100 and rows y0 -/+ 0x80, y1 -/+ 0x80. */
// FUN_003A9780
void itfPnlSetGeomGradient1(ItfMesPoint* points, s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 column[4];
    s32 row[4];
    s32 i, j, y;

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x200;
    column[2] = x1 - 0x200;
    column[3] = x1 + 0x100;
    row[0] = y0 - 0x80;
    row[1] = y0 + 0x80;
    row[2] = y1 - 0x80;
    row[3] = y1 + 0x80;

    for (i = 0; i < 4; i++) {
        j = 0;
        y = row[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x400;
    column[2] = x1 - 0x400;
    column[3] = x1 + 0x100;
    row[0] = y0;
    for (i = 0; i < 3; i++) {
        j = 0;
        y = row[0] + sItfMesBorderInsetY[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    row[0] = y1;
    for (i = 0; i < 3; i++) {
        j = 0;
        y = row[0] - sItfMesBorderInsetY[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }
}
#pragma pop

/* measured: itfPnlSetGeomGradient2 nd 147 -> 0 with opt_lifetimes and opt_loop_invariants. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Set the points of the second gradient frame kind: the 4 x 4 grid of itfPnlSetGeomGradient1 (columns x0 - 0x100, x0
 * + 0x200, x1 - 0x200, x1 + 0x100; rows y0 -/+ 0x80, y1 -/+ 0x80) followed by two 4-point rows at y0 and y0 + 8 and
 * two at y1 and y1 - 8 with columns x0 - 0x100, x0 + 0x400, x1 - 0x400, x1 + 0x100. */
// FUN_003A9930
void itfPnlSetGeomGradient2(ItfMesPoint* points, s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 column[4];
    s32 row[4];
    s32 i, j, y;

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x200;
    column[2] = x1 - 0x200;
    column[3] = x1 + 0x100;
    row[0] = y0 - 0x80;
    row[1] = y0 + 0x80;
    row[2] = y1 - 0x80;
    row[3] = y1 + 0x80;

    for (i = 0; i < 4; i++) {
        j = 0;
        y = row[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x400;
    column[2] = x1 - 0x400;
    column[3] = x1 + 0x100;
    row[0] = y0;
    for (i = 0; i < 2; i++) {
        j = 0;
        y = row[0] + i * 8;
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    row[0] = y1;
    for (i = 0; i < 2; i++) {
        j = 0;
        y = row[0] - i * 8;
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }
}
#pragma pop

// FUN_003A9AC0
void itfPnlSetGeomQuad(ItfMesFrameQuad* quad, s32 x0, s32 y0, s32 x1, s32 y1)
{
    // Retail 0x003a9ac0-0x003a9ae4
    quad->corner[0].x = x0;
    quad->corner[0].y = y0;
    quad->corner[1].x = x1;
    quad->corner[1].y = y0;
    quad->corner[2].x = x1;
    quad->corner[2].y = y1;
    quad->corner[3].x = x0;
    quad->corner[3].y = y1;
}

/* Set the 3 x 2 grid of points of the band frame kind: x0, x1 - 0x5a0 and x1 across, y0 and y1. */
// FUN_003A9AF0
void itfPnlSetGeomBand(ItfMesFrameBand* band, s32 x0, s32 y0, s32 x1, s32 y1)
{
    ItfMesPoint* point;
    s32 x[3];
    s32 y[2];
    s32 row;
    s32 col;
    s32 rowY;

    x[0] = x0;
    x[1] = x1 - 0x5a0;
    x[2] = x1;
    y[0] = y0;
    y[1] = y1;
    point = band->point;
    for (row = 0; row < 2; row++) {
        col = 0;
        rowY = y[row];
        for (; col < 3; col++) {
            point->x = x[col];
            point->y = rowY;
            point++;
        }
    }
}

// FUN_003A9B80
void itfPnlSetGeomTextured(ItfMesFrameTextured* body, s32 x0, s32 y0, s32 x1, s32 y1)
{
    ItfMesStrip* strip;
    s32 column[4];
    s32 top;
    s32 bottom;
    s32 i;

    strip = body->strip;
    column[0] = 0x1a0;
    column[1] = 0x480;
    column[2] = 0x1b70;
    column[3] = 0x1e50;
    top = y0 + 0x160;
    bottom = y1 - 0x140;
    for (i = 0; i < 4; i++) {
        strip->x0 = column[i];
        strip->y0 = top;
        strip->x1 = column[i];
        strip->y1 = bottom;
        strip++;
    }
}

// FUN_003A9C00
void itfPnlSetColorStrips(ItfMesFrameStrips* body, s32 r, s32 g, s32 b, s32 a)
{
    body->top.r = r;
    body->top.g = g;
    body->top.b = b;
    body->top.a = 0;
    body->bottom.r = r;
    body->bottom.g = g;
    body->bottom.b = b;
    body->bottom.a = a;
}

// FUN_003A9C30
void itfPnlSetColorGradient1(ItfMesFrameGradient1* body, s32 r, s32 g, s32 b, s32 a)
{
    ItfMesRgba* color;

    color = body->color;
    color[0].r = r;
    color[0].g = g;
    color[0].b = b;
    color[0].a = 1;
    color[1].r = r;
    color[1].g = g;
    color[1].b = b;
    color[1].a = a;
    fmGslContScaleColors(&color[2], r, g, b, a, sItfPnlGradient1Steps, 6);
}


// FUN_003A9C90
void itfPnlSetColorGradient2(ItfMesFrameGradient2* body, s32 r, s32 g, s32 b, s32 a)
{
    ItfMesRgba* color;

    color = body->color;
    color[0].r = r;
    color[0].g = g;
    color[0].b = b;
    color[0].a = 1;
    color[1].r = r;
    color[1].g = g;
    color[1].b = b;
    color[1].a = a;
    fmGslContScaleColors(&color[2], r, g, b, a, sItfPnlGradient2Steps, 4);
}


// FUN_003A9CF0
void itfPnlSetColorQuadEdges(ItfMesFrameQuadEdges* body, s32 r, s32 g, s32 b, s32 a)
{
    ItfMesRgba* color;

    color = &body->color;
    color[0].r = r;
    color[0].g = g;
    color[0].b = b;
    color[0].a = a;
    fmGslContScaleColors(&color[1], r, g, b, a, sItfPnlTintScaleDark, 1);
    fmGslContScaleColors(&color[2], r, g, b, 0x80, sItfPnlTintScaleBright, 2);
}

// FUN_003A9D90
void itfPnlSetColorQuad(ItfMesFrameQuad* body, s32 r, s32 g, s32 b, s32 a)
{
    // Retail 0x003a9d90-0x003a9da4
    body->color.r = r;
    body->color.g = g;
    body->color.b = b;
    body->color.a = a;
}

// FUN_003A9DB0
void itfPnlSetColorBand(ItfMesFrameBand* body, s32 r, s32 g, s32 b, s32 a)
{
    // Retail 0x003a9db0-0x003a9dd4
    body->top.r = r;
    body->top.g = g;
    body->top.b = b;
    body->top.a = 0;
    body->bottom.r = r;
    body->bottom.g = g;
    body->bottom.b = b;
    body->bottom.a = a;
}

// FUN_003A9DE0
void itfPnlSetColorTextured(ItfMesFrameTextured* body)
{
    // Retail 0x003a9de0-0x003a9e10
    body->color[0].r = 0x73;
    body->color[0].g = 0x87;
    body->color[0].b = 0xff;
    body->color[0].a = 0;
    body->color[1].r = 0x73;
    body->color[1].g = 0x87;
    body->color[1].b = 0xff;
    body->color[1].a = 0;
}

// FUN_003A9E20
void itfPnlDrawStrips(ItfMesFrameTask* frame, s32 mode)
{
    static u8 vertexIndex[3][4] = {{2, 0, 1, 3}, {3, 2, 4, 5}, {4, 6, 7, 5}};
    static u8 vertexUv[3][4] = {{1, 0, 0, 1}, {1, 1, 1, 1}, {1, 0, 0, 1}};
    s32 i;
    ItfMesFrameStrips* body;
    ItfMesRgba* color;

    body = frame->body;
    color = &body->top;
    body->bottom.a = frame->rgba[3];
    for (i = 0; i < 3; i++) {
        fmGslContDrawGouraudQuad(body, color, vertexIndex[i], vertexUv[i], frame->color, mode);
    }
}

// FUN_003A9ED0
void itfPnlDrawGradient1(ItfMesFrameTask* frame, s32 mode)
{
    static u8 gridIndex[3][8] = {{0, 1, 4, 5, 8, 9, 0xc, 0xd}, {1, 2, 5, 6, 9, 0xa, 0xd, 0xe}, {2, 3, 6, 7, 0xa, 0xb, 0xe, 0xf}};
    static u8 gridUv[3][8] = {{0, 0, 0, 1, 0, 1, 0, 0}, {0, 0, 1, 1, 1, 1, 0, 0}, {0, 0, 1, 0, 1, 0, 0, 0}};
    static u8 sideUv[6][4] = {{0, 2, 2, 0}, {0, 3, 3, 0}, {0, 4, 4, 0}, {0, 5, 5, 0}, {0, 6, 6, 0}, {0, 7, 7, 0}};
    // W383 residual: saved-register s2/s3/s4 3-cycle (param1/param2/index); declaration permutation was neutral, first-use index hoist worse, ABI/full-prototype probes neutral or worse.
    u32 alpha;
    ItfMesFrameGradient1* body;
    ItfMesRgba* color;
    s32 i;
    ItfMesRgba* step;
    s32 j;
    s32 k;

    alpha = frame->rgba[3];
    body = frame->body;
    color = body->color;
    step = color + 1;
    for (i = 1; i < 8; i++, step++) {
        step->a = alpha;
    }
    body = frame->body;
    color = body->color;
    for (j = 0; j < 3; j++) {
        fmGslContDrawQuadGridNoop(body, color, gridIndex[j], gridUv[j], 8, frame->color, mode);
    }
    for (k = 0; k < 6; k++) {
        fmGslContDrawQuadSidesNoop(&body->vertex[k * 4 + 0x10], color, sItfPnlGradient1SideVertexOrder, sideUv[k], 4, frame->color, mode);
    }
}

// FUN_003AA000
void itfPnlDrawGradient2(ItfMesFrameTask* frame, s32 mode)
{
    static u8 gridIndex[3][8] = {{0, 1, 4, 5, 8, 9, 0xc, 0xd}, {1, 2, 5, 6, 9, 0xa, 0xd, 0xe}, {2, 3, 6, 7, 0xa, 0xb, 0xe, 0xf}};
    static u8 gridUv[3][8] = {{0, 0, 0, 1, 0, 1, 0, 0}, {0, 0, 1, 1, 1, 1, 0, 0}, {0, 0, 1, 0, 1, 0, 0, 0}};
    static u8 sideUv[6][4] = {{0, 2, 2, 0}, {0, 3, 3, 0}, {0, 4, 4, 0}, {0, 5, 5, 0}, {0, 1, 2, 3}, {0, 4, 5, 6}};
    // W383 residual: saved-register s2/s3/s4 3-cycle (param1/param2/index); declaration permutation was neutral, first-use index hoist worse, ABI/full-prototype probes neutral or worse.
    u32 alpha;
    ItfMesFrameGradient2* body;
    ItfMesRgba* color;
    s32 i;
    ItfMesRgba* step;
    s32 j;
    s32 k;

    alpha = frame->rgba[3];
    body = frame->body;
    color = body->color;
    step = color + 1;
    for (i = 1; i < 6; i++, step++) {
        step->a = alpha;
    }
    body = frame->body;
    color = body->color;
    for (j = 0; j < 3; j++) {
        fmGslContDrawQuadGridNoop(body, color, gridIndex[j], gridUv[j], 8, frame->color, mode);
    }
    for (k = 0; k < 2; k++) {
        fmGslContDrawQuadSidesNoop(&body->vertex[k * 4 + 0x10], color, sItfPnlGradient2SideVertexOrder, sideUv[k], 4, frame->color, mode);
    }
}

/* opt_loop_invariants on: measured nd 235 -> 216, object 328/336 -> 328/336. */
#pragma opt_loop_invariants on
/* Draw a frame as a gouraud quad with its edge flags (fmGslContDrawGouraudQuad). */
// FUN_003AA130
void itfPnlDrawQuadEdges(ItfMesFrameTask* frame, s32 mode)
{
    static u8 insetIndex[3][5] = {{0, 1, 2, 3, 0}, {4, 5, 6, 7, 4}, {8, 9, 0xa, 0xb, 8}};
    static u8 insetUv[3][5] = {{3, 3, 3, 3, 3}, {2, 2, 2, 2, 2}, {3, 3, 3, 3, 3}};
    ItfMesFrameQuadEdges* body;
    ItfMesRgba* color;
    ItfMesPoint inset[3][4];
    s32 i;
    s32 k;

    body = frame->body;
    color = &body->color;
    for (i = 0; i < 3; i++) {
        inset[i][0].x = body->corner[0].x + i * 0x10;
        inset[i][0].y = body->corner[0].y + i * 8;
        inset[i][1].x = body->corner[1].x - i * 0x10;
        inset[i][1].y = body->corner[1].y + i * 8;
        inset[i][2].x = body->corner[2].x - i * 0x10;
        inset[i][2].y = body->corner[2].y - i * 8;
        inset[i][3].x = body->corner[3].x + i * 0x10;
        inset[i][3].y = body->corner[3].y - i * 8;
    }
    fmGslContDrawGouraudQuad(body, color, sItfPnlQuadEdgesVertexOrder, sItfPnlQuadEdgesColorOrder, frame->color, mode);
    for (k = 0; k < 3; k++) {
        fmGslContDrawQuadSidesNoop(inset, color, insetIndex[k], insetUv[k], 5, frame->color, mode);
    }
}
#pragma opt_loop_invariants reset

// FUN_003AA280
void itfPnlDrawQuad(ItfMesFrameTask* frame, s32 mode)
{
    ItfMesFrameQuad* body;
    ItfMesRgba* color;

    body = frame->body;
    color = &body->color;
    color->a = frame->rgba[3];
    fmGslContDrawGouraudQuad(body, color, sItfPnlQuadVertexOrder, sItfPnlQuadColorOrder, frame->color, mode);
}

// FUN_003AA2D0
void itfPnlDrawBand(ItfMesFrameTask* frame, u32 mode)
{
    ItfMesFrameBand* body;
    ItfMesRgba* color;

    body = frame->body;
    color = &body->top;
    body->bottom.a = frame->rgba[3];
    body = frame->body;
    fmGslContMessageBandDrawNoop(mode, 2, 0);
    fmGslContDrawQuadGridNoop(body, color, sItfPnlBandVertexOrder, sItfPnlBandColorOrder, 6, frame->color, mode);
    fmGslContMessageBandDrawNoop(mode, 0, 0);
}

/* Draw hook of frame kind 6 (default message window): two shaded side bars (fmGslContDrawFadeBars, three fan quads each)
 * and seven textured pieces through fmGslContDrawTexturedPieceNoop, an empty function in retail, so only the bars are drawn. */
// Provisional name: role read from the body and callers (Draw hook of frame kind 6 (default message window frame)), no retail string names it, never executed in the 96 traced runs
// FUN_003AA370
void itfPnlDrawWindow(ItfMesFrameTask* frame, s32 mode)
{
    static s32 barUv[4] = {0x20, 0x3c0, 0x730, 0x3e0};
    static s32 barUvFlipped[4] = {0x730, 0x3e0, 0x20, 0x3c0};
    static s32 capUv[4] = {0x30, 0x3c0, 0x40, 0x3e0};
    static s32 panelUv[4] = {0x20, 0x210, 0x290, 0x380};
    static s32 panelUvFlipped[4] = {0x290, 0x380, 0x20, 0x210};
    static ItfMesRgba tint[4] = {{30, 30, 30, 128}, {0, 0, 0, 128}, {128, 128, 128, 128}, {128, 128, 128, 128}};
    ItfMesFrameTextured* body;
    s32 bounds[4];
    s32 alpha;

    body = frame->body;
    tint[0].a = frame->rgba[3] * 0x39 / 128;
    bounds[0] = frame->rect[0];
    bounds[1] = frame->rect[1];
    bounds[2] = frame->rect[2];
    bounds[3] = frame->rect[3];
    fmGslContDrawFadeBars(bounds, &tint[0], frame->color, 0x490, mode);
    tint[1].a = frame->rgba[3] * 0x26 / 128;
    bounds[0] = frame->rect[0] + 0x720;
    bounds[1] = frame->rect[1];
    bounds[2] = bounds[0] + 0x10c0;
    bounds[3] = frame->rect[3];
    fmGslContDrawFadeBars(bounds, &tint[1], frame->color, 0x680, mode);
    bounds[0] = frame->rect[0] - 0x140;
    bounds[1] = frame->rect[1] + 0x48;
    bounds[2] = bounds[0] + 0xc80;
    bounds[3] = frame->rect[3];
    fmGslContDrawTexturedPieceNoop(bounds, panelUv, frame->rgba, frame->color, body->texture, 0, mode);
    if (frame->travel > 0 && frame->textY != frame->rect[1]) {
        alpha = 0x80 - (((frame->textY - frame->rect[1]) << 7) / frame->travel);
    } else {
        alpha = frame->rgba[3];
    }
    tint[3].a = alpha;
    bounds[0] = frame->rect[2] - 0xb40;
    bounds[1] = frame->rect[1];
    bounds[2] = bounds[0] + 0xc80;
    bounds[3] = frame->rect[3] - 0x48;
    fmGslContDrawTexturedPieceNoop(bounds, panelUvFlipped, &tint[3], frame->color, body->texture, 0, mode);
    tint[2].a = frame->rgba[3] * 0x46 / 128;
    bounds[0] = frame->rect[0] - 0x140;
    bounds[1] = frame->rect[1] - 0xb8;
    bounds[2] = bounds[0] + 0x1b80;
    bounds[3] = bounds[1] + 0xc0;
    fmGslContDrawTexturedPieceNoop(bounds, panelUv, &tint[2], frame->color, body->texture, 0, mode);
    bounds[0] = frame->rect[0] + 0x8b0;
    bounds[1] = frame->rect[1] - 0x10;
    bounds[2] = bounds[0] + 0x710;
    bounds[3] = bounds[1] + 0x10;
    fmGslContDrawTexturedPieceNoop(bounds, barUvFlipped, frame->rgba, frame->color, body->texture, 0, mode);
    bounds[0] = bounds[2];
    bounds[2] += 0x1040;
    fmGslContDrawTexturedPieceNoop(bounds, capUv, frame->rgba, frame->color, body->texture, 0, mode);
    bounds[0] = frame->rect[0] + 0x1020;
    bounds[1] = frame->rect[3] - 0x10;
    bounds[2] = bounds[0] + 0x710;
    bounds[3] = bounds[1] + 0x10;
    fmGslContDrawTexturedPieceNoop(bounds, barUv, frame->rgba, frame->color, body->texture, 0, mode);
    bounds[2] = bounds[0];
    bounds[0] -= 0x1220;
    fmGslContDrawTexturedPieceNoop(bounds, capUv, frame->rgba, frame->color, body->texture, 0, mode);
}

/* The eight sprite positions are a local initialiser; retail copies them from a rodata image. */
// FUN_003AA720
void itfPnlDrawDialog(ItfMesFrameTask* frame)
{
  s32 top;
  ItfMesFrameAnim* anim = frame->body;
  u32 rgba;
  MaestroRenderNode* sprite;
  u32 transparency;
  u8 alpha;
  s16 corners[16] = {20, 325, 20, 423, 367, 325, 367, 423, 20, 347, 20, 385, 610, 347, 610, 385};

  rgba = anim->alpha;
  top = anim->slide - 5;
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0);
  sprite->x = (float)(int)corners[0];
  sprite->y = (float)(top + corners[1]);
  sprite->depth = 0.0f;
  alpha = rgba & 0xff;
  transparency = 0xff - alpha;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 1);
  sprite->x = (float)(int)corners[2];
  sprite->y = (float)(top + corners[3]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 2);
  sprite->x = (float)(int)corners[4];
  sprite->y = (float)(top + corners[5]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 3);
  sprite->x = (float)(int)corners[6];
  sprite->y = (float)(top + corners[7]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 4);
  sprite->x = (float)(int)corners[8];
  sprite->y = (float)(top + corners[9]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 5);
  sprite->x = (float)(int)corners[10];
  sprite->y = (float)(top + corners[11]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 6);
  sprite->x = (float)(int)corners[12];
  sprite->y = (float)(top + corners[13]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 7);
  sprite->x = (float)(int)corners[14];
  sprite->y = (float)(top + corners[15]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
}

/* Draw hook of frame kind 11 (choice frame of the dialog window): eight corner / edge sprite pairs and a sliding
 * sprite, all with the frame's fade alpha. */
// FUN_003AAAE0
void itfPnlDrawDialogChoice(ItfMesFrameTask *frame)
{
  short x0;
  short y0;
  MaestroRenderNode *sprite;
  MaestroRenderNode *cornerSprite;
  short *src;
  short *dst;
  int count;
  int firstX;
  int firstY;
  u32 transparency;
  float offset;
  short coords[16];

  src = sItfPnlChoiceFrameCorners;
  dst = coords;
  count = 8;
  do {
    x0 = *src;
    y0 = src[1];
    src = src + 2;
    count = count - 1;
    *dst = x0;
    dst[1] = y0;
    dst = dst + 2;
  } while (0 < count);

  count = ((ItfMesFrameAnim *)frame->body)->alpha;
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x14);
  firstX = coords[0];
  sprite->x = (float)(firstX + 5);
  firstY = coords[1];
  sprite->y = (float)(firstY + 5);
  sprite->depth = 0.0f;
  transparency = 0xff - ((u32)count & 0xff);
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x15);
  sprite->x = (float)(coords[2] + 5);
  sprite->y = (float)(coords[3] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x16);
  sprite->x = (float)(coords[4] + 5);
  sprite->y = (float)(coords[5] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x17);
  sprite->x = (float)(coords[6] + 5);
  sprite->y = (float)(coords[7] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x18);
  sprite->x = (float)(coords[8] + 5);
  sprite->y = (float)(coords[9] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x19);
  sprite->x = (float)(coords[10] + 5);
  sprite->y = (float)(coords[11] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x1a);
  sprite->x = (float)(coords[12] + 5);
  sprite->y = (float)(coords[13] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x1b);
  sprite->x = (float)(coords[14] + 5);
  sprite->y = (float)(coords[15] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 8);
  sprite->x = (float)(int)firstX;
  sprite->y = (float)(int)firstY;
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 9);
  cornerSprite->x = (float)(int)coords[2];
  cornerSprite->y = (float)(int)coords[3];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 10);
  cornerSprite->x = (float)(int)coords[4];
  cornerSprite->y = (float)(int)coords[5];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xb);
  cornerSprite->x = (float)(int)coords[6];
  cornerSprite->y = (float)(int)coords[7];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xc);
  cornerSprite->x = (float)(int)coords[8];
  cornerSprite->y = (float)(int)coords[9];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xd);
  cornerSprite->x = (float)(int)coords[10];
  cornerSprite->y = (float)(int)coords[11];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xe);
  cornerSprite->x = (float)(int)coords[12];
  cornerSprite->y = (float)(int)coords[13];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xf);
  cornerSprite->x = (float)(int)coords[14];
  cornerSprite->y = (float)(int)coords[15];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x11);
  offset = (1.0f - (float)count / 255.0f) * 32.0f;
  cornerSprite->x = (float)(int)(offset + 549.0f);
  cornerSprite->y = (float)(int)(offset + 379.0f);
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);
}

// FUN_003AB2A0
void itfPnlSetAssistSlot(ItfMesFrameTask* frame, s32 assistSlot)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x80b);
    }
    if (frame->kind != ITF_PNL_ASSIST) {
        K_Assert("itfPanel.c", 0x80c);
    }
    ((ItfMesFrameAnim*)frame->body)->slide = assistSlot;
}

/* Kind 12 (assist window) frame draw. The frame body is an ItfMesFrameAnim whose `slide` carries the assist manager slot
 * (itfPnlSetAssistSlot): the open/close animation draws the same two sprites with timeline-driven fades, scales and a sine arc. */
// FUN_003AB320
void itfPnlDrawAssist(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;
    s32 alpha;
    s32 x;
    s32 closeAlpha;
    f32 fade;

    anim = frame->body;
    alpha = anim->alpha;
    switch (anim->phase) {
    case 0:
        break;
    case 1:
        if (anim->tick > 10 && anim->tick < 16) {
            fclMiscDrawSlotSprite(-0x4b, -0x39, 0.0f, 0.8f * (f32)alpha * (f32)(anim->tick - 10) / 5.0f, 0, 1, 5.5f,
                         6.90625f);
        }
        if (anim->tick < 6) {
            fclMiscDrawSlotSprite(-0x4b, 0x23, 0.0f, (f32)(anim->tick * 255) / 5.0f, 0, 0, 5.5f * (f32)anim->tick / 5.0f, 1.2f);
        } else if (anim->tick < 13) {
            fclMiscDrawSlotSprite(-0x4b, 0x23, 0.0f, 255, 0, 0, 5.5f, 1.2f);
        } else if (anim->tick < 16) {
            fclMiscDrawSlotSprite(-0x4b, 0x23, 0.0f, (f32)((15 - anim->tick) * 255) / 3.0f, 0, 0, 5.5f, 1.2f);
        }
        if (anim->tick > 5) {
            if (anim->tick < 13) {
                fclMiscDrawSlotSprite(-0x4b, (s32)(38.0f - (f32)((anim->tick - 5) * 95) / 7.0f), 0.0f,
                             (f32)((anim->tick - 5) * 255) / 7.0f, 0, 0, 5.5f,
                             6.90625f * (f32)(anim->tick - 5) / 7.0f);
            } else {
                fclMiscDrawSlotSprite(-0x4b, -0x39, 0.0f, 255, 0, 0, 4.845f, 6.90625f);
            }
        }
        if (anim->tick > 10) {
            if (anim->tick < 15) {
                x = (s32)(-31.0f - 64.0f * sinf(1.5707964f * (f32)(14 - anim->tick) / 4.0f));
                fclMiscDrawSlotSprite(x, (s32)(-16.0f + 64.0f * sinf(1.5707964f * (f32)(14 - anim->tick) / 4.0f)), 0.0f, 255,
                             anim->slide, 0, 1.328125f, 1.328125f);
            } else {
                fclMiscDrawSlotSprite(-0x1f, -0x10, 0.0f, 255, anim->slide, 0, 1.328125f, 1.328125f);
            }
        }
        break;
    case ITF_FRAME_ANIM_OPEN:
        fade = 0.8f * (f32)alpha;
        fclMiscDrawSlotSprite(-0x4b, -0x39, 0.0f, fade, 0, 1, 5.5f, 6.90625f);
        fclMiscDrawSlotSprite(-0x4b, -0x39, 0.0f, fade, 0, 0, 5.5f, 6.90625f);
        fclMiscDrawSlotSprite(-0x4b, 0x23, 0.0f, 0.18f * (f32)alpha, 0, 0, 5.5f, 1.2f);
        fclMiscDrawSlotSprite(-0x1f, -0x10, 0.0f, 255, anim->slide, 0, 1.328125f, 1.328125f);
        break;
    case ITF_FRAME_ANIM_CLOSING:
        closeAlpha = (s32)((f32)((5 - anim->tick) * 255) / 5.0f);
        fclMiscDrawSlotSprite(-0x4b, -0x39, 0.0f, closeAlpha, 0, 0, 5.5f * (1.0f + (f32)(anim->tick / 5)), 6.90625f);
        fclMiscDrawSlotSprite(-0x1f, -0x10, 0.0f, closeAlpha, anim->slide, 0, 1.328125f, 1.328125f);
        break;
    }
}


/* measured: itfPnlDrawPopup opt_lifetimes on, with the declaration order below: nd 39 -> 0 (the local `sprite` takes several unrelated sprites, so its live ranges split into separate webs, numbered after the shared temporaries as in retail). Levers kept from the earlier probes: `anim` is initialised at its declaration (the body pointer is loaded before the two triangle copies); the sliding sprite's offset shares `offset` with the triangle offsets (a single-use `slide` is sunk behind the campD8MakeSprite call). */
#pragma push
#pragma opt_lifetimes on
/* Draw the popup message frame: triangle-strip backdrop and the sprite pieces. */
// FUN_003ABB10
void itfPnlDrawPopup(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim = frame->body;
    ItfMesVec2 leftTriangle[3] = {{0.0f, 0.0f}, {0.0f, 180.0f}, {321.0f, 0.0f}};
    ItfMesVec2 rightTriangle[3] = {{492.0f, 447.0f}, {640.0f, 448.0f}, {640.0f, 364.0f}};
    s32 offset;
    MaestroRenderNode* sprite;
    u32 transparency;
    s32 alpha;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;

    x0 = frame->rect[0] >> 4;
    y0 = frame->rect[1] >> 3;
    x1 = frame->rect[2] >> 4;
    y1 = (frame->rect[3] >> 3) + 10;
    alpha = anim->alpha;
    switch (anim->phase) {
    case 1:
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x2a);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x83);
        sprite->depth = 0.0f;
        transparency = 0xff - ((u32)alpha & 0xff);
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        fclDrawFilledRect(x0, y0, x1, y1, (((alpha * 0xe5) / 255) & 0xff) | 0xb8bfc900);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x27);
        sprite->x = 0.0f;
        sprite->y = 125.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x28);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x81);
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        offset = ((0xff - alpha) * -0x8c) / 255;
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x26);
        sprite->x = (f32)(offset + 0x4a);
        sprite->y = 129.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        offset = ((0xff - alpha) * -0x141) / 255;
        itfPnlDrawTriangleStrip(offset, 0, 0.0f, leftTriangle, 3, 0x1b2d38ff, 0);
        itfPnlDrawTriangleStrip(-offset, 0, 0.0f, rightTriangle, 3, 0x1b2d38ff, 0);
        break;
    case ITF_FRAME_ANIM_OPEN:
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x2a);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x83);
        sprite->depth = 0.0f;
        transparency = 0xff - ((u32)alpha & 0xff);
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        fclDrawFilledRect(x0, y0, x1, y1, (((alpha * 0xe5) / 255) & 0xff) | 0xb8bfc900);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x27);
        sprite->x = 0.0f;
        sprite->y = 125.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x28);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x81);
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x26);
        sprite->x = 74.0f;
        sprite->y = 129.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        itfPnlDrawTriangleStrip(0, 0, 0.0f, leftTriangle, 3, 0x1b2d38ff, 0);
        itfPnlDrawTriangleStrip(0, 0, 0.0f, rightTriangle, 3, 0x1b2d38ff, 0);
        break;
    case ITF_FRAME_ANIM_CLOSING:
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x2a);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x83);
        sprite->depth = 0.0f;
        transparency = 0xff - ((u32)alpha & 0xff);
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        fclDrawFilledRect(x0, y0, x1, y1, (((alpha * 0xe5) / 255) & 0xff) | 0xb8bfc900);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x27);
        sprite->x = 0.0f;
        sprite->y = 125.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x28);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x81);
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x26);
        sprite->x = 74.0f;
        sprite->y = 129.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        offset = ((0xff - alpha) * -0xb4) / 255;
        itfPnlDrawTriangleStrip(0, offset, 0.0f, leftTriangle, 3, 0x1b2d38ff, 0);
        itfPnlDrawTriangleStrip(0, -offset, 0.0f, rightTriangle, 3, 0x1b2d38ff, 0);
        break;
    }
}
#pragma pop

// FUN_003AC230
void itfPnlDrawNone(void)
{
}


/* Draw hook of frame kind 7 (label frame): three textured tiles across the rectangle through fmGslContDrawTexturedPieceNoop /
 * fmGslContDrawTiledEdgeNoop, both empty in retail, so it draws nothing. */
// Provisional name: role read from the body and callers (Draw hook of frame kind 7 (speaker-label frame)), no retail string names it, never executed in the 96 traced runs
// FUN_003AC240
void itfPnlDrawLabel(ItfMesFrameTask *frame, s32 mode)
{
    static s32 tileUv[4] = {0x3f0, 0x2e0, 0x7c0, 0x3f0};
    static s32 edgeUv[4] = {0x7b0, 0x2e0, 0x7c0, 0x3f0};
  ItfMesFrameTextured *panel;
  int upper;
  s32 lower;
  s32 bounds[4];

  panel = (ItfMesFrameTextured *)frame->body;
  upper = frame->rect[0] + 0x3e0;
  lower = frame->rect[2] - 0x3e0;
  bounds[0] = frame->rect[0];
  bounds[1] = frame->rect[1];
  bounds[2] = upper;
  bounds[3] = frame->rect[3];
  fmGslContDrawTexturedPieceNoop(bounds, tileUv, frame->rgba,
               frame->color, panel->texture, 0, mode);

  bounds[0] = upper;
  bounds[1] = frame->rect[1];
  bounds[2] = lower;
  bounds[3] = frame->rect[3];
  fmGslContDrawTiledEdgeNoop(bounds, edgeUv, frame->rgba,
               frame->color, 0, mode);

  bounds[0] = frame->rect[2];
  bounds[1] = frame->rect[1];
  bounds[2] = lower;
  bounds[3] = frame->rect[3];
  fmGslContDrawTiledEdgeNoop(bounds, tileUv, frame->rgba,
               frame->color, 0, mode);
}

/* Draw hook of frame kind 8: three fan quads (fmGslContDrawGouraudQuad) then the textured panel in one piece or in three
 * pieces for tall frames; the panel calls fmGslContDrawTexturedPieceNoop, which is empty in retail. */
// Provisional name: role read from the body and callers (Draw hook of frame kind 8 (textured panel with gradient quads)), no retail string names it, never executed in the 96 traced runs
// FUN_003AC350
void itfPnlDrawTextured(ItfMesFrameTask* frame, s32 mode)
{
    static s32 textureTop[4] = {0x10, 0x10, 0x7d0, 0x168};
    static s32 textureSeam[4] = {0x10, 0x168, 0x7d0, 0x169};
    static s32 textureBottom[4] = {0x10, 0x168, 0x7d0, 0x2d0};
    static s32 textureWhole[4] = {0x10, 0x10, 0x7d0, 0x2d0};
    static u8 vertexIndex[3][4] = {{2, 0, 1, 3}, {3, 2, 4, 5}, {4, 6, 7, 5}};
    static u8 vertexUv[3][4] = {{1, 0, 0, 1}, {1, 1, 1, 1}, {1, 0, 0, 1}};
    ItfMesFrameTextured* body;
    s32 i;
    s32 bounds[4];
    ItfMesStrip* strip;
    ItfMesRgba* color;
    s32 lower;
    s32 upper;

    body = frame->body;
    strip = body->strip;
    color = body->color;
    body->color[1].a = (frame->rgba[3] << 5) >> 7;
    for (i = 0; i < 3; i++) {
        fmGslContDrawGouraudQuad(strip, color, vertexIndex[i], vertexUv[i], frame->color, mode);
    }
    if (frame->rect[3] - frame->rect[1] > 0x568) {
        upper = frame->rect[1] + 0x2b4;
        lower = frame->rect[3] - 0x2b4;
        bounds[0] = frame->rect[0];
        bounds[1] = frame->rect[1];
        bounds[2] = frame->rect[2];
        bounds[3] = upper;
        fmGslContDrawTexturedPieceNoop(bounds, textureTop, frame->rgba, frame->color, body->texture, 0, mode);
        bounds[1] = upper;
        bounds[3] = lower;
        fmGslContDrawTexturedPieceNoop(bounds, textureSeam, frame->rgba, frame->color, body->texture, 0, mode);
        bounds[1] = lower;
        bounds[3] = frame->rect[3];
        fmGslContDrawTexturedPieceNoop(bounds, textureBottom, frame->rgba, frame->color, body->texture, 0, mode);
    } else {
        fmGslContDrawTexturedPieceNoop(frame->rect, textureWhole, frame->rgba, frame->color, body->texture, 0, mode);
    }
}

// Provisional name: role read from the body and callers (Draw hook of frame kind 9 (shade behind a type-3 choice list)), no retail string names it, never executed in the 96 traced runs
// FUN_003AC500
void itfPnlDrawChoiceShade(ItfMesFrameTask *frame, s32 mode)
{
  static ItfMesRgba shade = {30, 30, 30, 128};
  int alphaScaled;
  int alpha;
  s32 rect[4];

  alphaScaled = frame->rgba[3] * 0x67;
  alpha = alphaScaled >> 7;
  if (alphaScaled < 0) {
    alphaScaled = alphaScaled + 0x7f;
    alpha = alphaScaled >> 7;
  }

  shade.a = alpha;

  rect[0] = frame->rect[0];
  rect[1] = frame->rect[1];
  rect[2] = frame->rect[2];
  rect[3] = frame->rect[3];

  fmGslContDrawFadeBars(rect, &shade, frame->color, 0x240, mode);
}

// Provisional name: the role of the hook before the dispatch (the body is empty); the name states only the call order
// FUN_003AC590
void itfPnlNoopBeforeDraw(s32 mode)
{
  return;
}

// FUN_003AC5A0
s32 itfMesCmdSetPalette(u32 arg, ItfMesCmdCtx* ctx)
{
    ctx->palette = itfMesCmdArg(itfMesCmdData(ctx));
    return 0;
}

// FUN_003AC600
s32 itfMesCmdInsertVariable(u32 arg, ItfMesCmdCtx* ctx)
{
    u16 index;

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        frFontFlushPendingLayout(ctx);
        frFontLayoutSlotText(index & 0xff, ctx);
    }
    return 0;
}

// FUN_003AC6C0
s32 itfMesCmdEndMessage(u32 arg, ItfMesCmdCtx* ctx)
{
    gFrFontStateFlags = gFrFontStateFlags | FRFONT_STATE_END;
    return 1;
}

// FUN_003AC6E0
s32 itfMesCmdNoop05(u32 arg, ItfMesCmdCtx* ctx)
{
    return 0;
}

// FUN_003AC6F0
s32 itfMesCmdSetFontSlot(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;

    data = (u8*)(ctx->text + (s32)ctx->cursor); /* addu order: text + cursor and cursor + text both nd 1 with the declared types. */
    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    ctx->fontSlot = high << 8 | low;
    return 0;
}

// FUN_003AC750
s32 itfMesCmdSetRevealSpeed(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;

    data = (u8*)(ctx->text + (s32)ctx->cursor); /* addu order: text + cursor and cursor + text both nd 1 with the declared types. */
    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    ctx->revealSpeed = high << 8 | low;
    return 0;
}

// FUN_003AC7B0
s32 itfMesCmdNoop08(u32 arg, ItfMesCmdCtx* ctx)
{
    return 0;
}

// FUN_003AC7C0
s32 itfMesCmdSetGlyphEffect(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;

    data = (u8*)(ctx->text + (s32)ctx->cursor); /* addu order: text + cursor and cursor + text both nd 1 with the declared types. */
    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    ctx->effect = high << 8 | low;
    return 0;
}

// FUN_003AC820
s32 itfMesCmdInsertHeroFamilyName(u32 arg, ItfMesCmdCtx* ctx)
{
    char text[8];
    const char* name;

    name = datPersonaGetFamilyName(PC_HERO);
    sprintf(text, "%s", name);
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(text, ctx);
    return 0;
}

// FUN_003AC890
s32 itfMesCmdInsertHeroGivenName(u32 arg, ItfMesCmdCtx* ctx)
{
    char text[8];
    const char* name;

    name = datPersonaGetGivenName(PC_HERO);
    sprintf(text, "%s", name);
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(text, ctx);
    return 0;
}

/* Message tag 0x0c: inserts the hero's full name: given name, a wide space and the family name, or the family name
 * alone when datGetScenarioMode() is non-zero. */
// FUN_003AC900
s32 itfMesCmdInsertHeroFullName(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 flag;
    const char* name;
    char text[16];

    flag = datGetScenarioMode();
    if (flag == 0) {
        name = datPersonaGetGivenName(PC_HERO);
        sprintf(text, "%s", name);
        frFontFlushPendingLayout(ctx);
        frFontLayoutText(text, ctx);
        text[0] = 0x83;
        text[1] = 0xf7;
        text[2] = 0;
        frFontFlushPendingLayout(ctx);
        frFontLayoutText(text, ctx);
        name = datPersonaGetFamilyName(PC_HERO);
        sprintf(text, "%s", name);
        frFontFlushPendingLayout(ctx);
        frFontLayoutText(text, ctx);
    } else {
        name = datPersonaGetFamilyName(PC_HERO);
        sprintf(text, "%s", name);
        frFontFlushPendingLayout(ctx);
        frFontLayoutText(text, ctx);
    }
    return 0;
}

// FUN_003ACA30
s32 itfMesCmdNoop0d(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003aca30-0x003aca38
    return 0;
}

// FUN_003ACA40
s32 itfMesCmdNoop0e(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003aca40-0x003aca48
    return 0;
}

// Provisional name: tag 0x0f is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003ACA50
s32 itfMesCmdNewLine(u32 arg, ItfMesCmdCtx* ctx)
{
    if ((gFrFontGlyphFlags & FRFONT_GLYPH_NEWLINE_CHARS) == 0) {
        frFontContextNewLine(ctx);
    }
    return 0;
}

// FUN_003ACA90
s32 itfMesCmdHideLabel(u32 arg, ItfMesCmdCtx* ctx)
{
    gFrFontStateFlags = gFrFontStateFlags | FRFONT_STATE_NO_LABEL;
    return 0;
}

// FUN_003ACAB0
u32 itfMesCmdEndOrNewLine(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 result;

    if ((gFrFontGlyphFlags & FRFONT_GLYPH_END_ON_TAG_11) != 0) {
        gFrFontStateFlags = gFrFontStateFlags | FRFONT_STATE_END;
        result = 1;
    } else {
        if ((gFrFontGlyphFlags & FRFONT_GLYPH_LINE_BREAK_ON_TAG_11) != 0) {
            frFontContextNewLine(ctx);
        }
        result = 0;
    }
    return result;
}

// Provisional name: tag 0x12 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003ACB10
s32 itfMesCmdSetRevealSpeedAndStep(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;

    ctx->revealSpeed = itfMesCmdArg(itfMesCmdData(ctx));
    data = ctx->cursor + ctx->text;
    ctx->revealStep = itfMesCmdArg(data + 2);
    return 0;
}

static inline s32 itfMesReadBiasedArg(const u8 *bytes, s32 offset)
{
    u8 low = bytes[offset] - 1;
    u8 high = bytes[offset + 1];
    if (high == 0xff) {
        high = 0;
    } else {
        high--;
    }
    return high << 8 | low;
}

/* measured: itfMesCmdPlayEventVoice nd 260 -> 0; keep each biased argument decode independent. */
#pragma push
#pragma opt_common_subs off
// FUN_003ACBC0
s32 itfMesCmdPlayEventVoice(u32 unused, ItfMesCmdCtx *ctx)
{
    s32 eventId;
    s32 sceneId;
    s32 lineId;
    char path[64];

    eventId = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    sceneId = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    lineId = itfMesReadBiasedArg(ctx->cursor + ctx->text, 4);
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    /* Voice commands encode event IDs from 0 through 500. */
    if (eventId >= 0 && eventId <= 400) {
        sprintf(path, "sound/voice_e%03d_%03d/%03d_%03d%05d.adx", eventId, sceneId, eventId, sceneId, lineId);
    } else if (eventId >= 401 && eventId <= 500) {
        sprintf(path, "sound/voice_e%03d_%03d/%03d_%03d_%04d.adx", eventId, sceneId / 20, eventId, sceneId, lineId);
    }
    H_Snd_PlayFile(HSND_CHANNEL_VOICE, path);
    return 0;
}

#pragma pop

// FUN_003ACDA0
s32 itfMesCmdPlayVoice(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 packed;

    packed = itfMesCmdArg(itfMesCmdData(ctx));
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    if ((gFrFontGlyphFlags & FRFONT_GLYPH_NO_VOICE) != 0) {
        return 0;
    }
    H_Snd_StartAfsTrack(HSND_AFS_BANK_MESSAGE_DEFAULT, HSND_CHANNEL_VOICE, packed);
    return 0;
}

/* measured: itfMesCmdPlayVoiceBank nd 130 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003ACE60
u32 itfMesCmdPlayVoiceBank(u32 unused, ItfMesCmdCtx *ctx)
{
    u32 first;
    u32 second;

    first = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    second = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);

    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    if ((gFrFontGlyphFlags & FRFONT_GLYPH_NO_VOICE) != 0) {
        return 0;
    }
    H_Snd_StartAfsTrack(first, HSND_CHANNEL_VOICE, second);
    return 0;
}
#pragma pop

// Provisional name: tag 0x4a is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003ACF80
u32 itfMesCmdPlayVoiceUnconditional(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 packed;

    packed = itfMesCmdArg(itfMesCmdData(ctx));
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    H_Snd_StartAfsTrack(HSND_AFS_BANK_MESSAGE_DEFAULT, HSND_CHANNEL_VOICE, packed);
    return 0;
}
/* measured: itfMesCmdPlayVoiceBankUnconditional nd 110 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// Provisional name: tag 0x4b is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (plays voice clip (bank, id) at once while the text is built) is read from the body, not seen
// FUN_003AD030
u32 itfMesCmdPlayVoiceBankUnconditional(u32 unused, ItfMesCmdCtx *ctx)
{
    u32 first;
    u32 second;

    first = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    second = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);

    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    H_Snd_StartAfsTrack(first, HSND_CHANNEL_VOICE, second);
    return 0;
}
#pragma pop

// FUN_003AD130
s32 itfMesCmdWaitFrames(u32 value, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad130-0x003ad1ac
    if (ctx->layout->commandPending != 0) {
        ctx->layout->commandChanged = 1;
    }
    ctx->layout->waitTag = value;
    ctx->layout->waitFrames = itfMesCmdArg(itfMesCmdData(ctx));
    return 0;
}

// Provisional name: tag 0x15 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (wait for the voice clip to end, then N frames (a fixed 35 ...) is read from the body, not seen
// FUN_003AD1B0
u32 itfMesCmdWaitVoiceEnd(u32 value, ItfMesCmdCtx* ctx)
{
    // b210 floor: swapping the integer operand order fixed the independent load
    // order; only commutative addu orientation remains (ours 21186200; retail 21184300).
    if (ctx->layout->commandPending != 0) {
        ctx->layout->commandChanged = 1;
    }
    ctx->layout->waitTag = value;
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        ctx->layout->waitFrames = 0x23;
    } else {
        ctx->layout->waitFrames = (s16)itfMesCmdArg(itfMesCmdData(ctx));
    }
    if (ctx->layout->waitFrames < 0) {
        ctx->layout->waitFrames = 0;
    }
    return 0;
}

// Provisional name: tag 0x16 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AD2A0
s32 itfMesCmdStoreTwoArguments(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad2a0-0x003ad354
    u8* data;

    gItfMesTag16UnusedArg0 = itfMesCmdArg(itfMesCmdData(ctx));
    data = ctx->cursor + ctx->text;
    gItfMesTag16UnusedArg1 = itfMesCmdArg(data + 2);
    gFrFontStateFlags = gFrFontStateFlags | FRFONT_STATE_ARGS_STORED;
    return 0;
}

// FUN_003AD360
s32 itfMesCmdMarkPendingCommand(u32 pending, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad360-0x003ad370
    ctx->layout->commandPending = pending;
    return 0;
}

// Provisional name: tag 0x18 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AD380
s32 itfMesCmdPauseFrames(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad380-0x003ad3f0
    if (itfMesCmdArg(itfMesCmdData(ctx)) != 0) {
        return 0;
    }
    gFrFontPauseFrames = 0x14;
    return 0;
}

// FUN_003AD400
u32 itfMesInsertItemWithIcon(u32 itemId, u32 rank, u32 unused, ItfMesCmdCtx* ctx)
{
    s32 icon = 0;
    s32 shift = 0;
    u8 saved = ctx->palette;
    const DatWeaponRecord* weapon;
    u32 flags;
    char prefix[8];  // Glyph prefix buffer, as in itfMesCmdInsertVariableWithIcon.

    ctx->palette = 3;
    switch (datGetItemCategory(itemId)) {
    case FCL_SHOP_CAT_WEAPON:
        weapon = datGetWeaponRecord(itemId);
        flags = weapon->type;
        if (flags & WEAPON_CATEGORY_FUSED_MASK) {
            shift = 8;
        }
        flags >>= shift;
        if (flags & WEAPON_CATEGORY_2H_SWORD) {
            icon = 0;
        } else if (flags & WEAPON_CATEGORY_1H_SWORD) {
            icon = 1;
        } else if (flags & WEAPON_CATEGORY_BOW) {
            icon = 2;
        } else if (flags & WEAPON_CATEGORY_SPEAR) {
            icon = 3;
        } else if (flags & WEAPON_CATEGORY_AXE) {
            icon = 4;
        } else if (flags & WEAPON_CATEGORY_FIST) {
            icon = 5;
        } else if (flags & WEAPON_CATEGORY_GUN) {
            icon = 6;
        } else if (flags & WEAPON_CATEGORY_KNIFE) {
            icon = 7;
        }
        break;
    case FCL_SHOP_CAT_ARMOR:
        icon = 9;
        break;
    case FCL_SHOP_CAT_FOOTWEAR:
        icon = 10;
        break;
    case FCL_SHOP_CAT_ACCESSORY:
        icon = 11;
        break;
    case FCL_SHOP_CAT_ITEM:
        icon = 13;
        break;
    }
    prefix[0] = 0x83;
    prefix[1] = icon + 0xC8;
    prefix[2] = '\0';
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(prefix, ctx);
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(datGetItemName(itemId, rank), ctx);
    ctx->palette = saved;
    return 0;
}

// Provisional name: the tag-0x19 message (an item-use result) was not in the shots
// FUN_003AD640
u32 itfMesCmdInsertVariableWithIcon(u32 arg, ItfMesCmdCtx* ctx)
{
    // measured: the fixed message buffer cuts nd157 to nd1; lint: allow S003
    u16 index;
    u8 saved;
    char msg[8];

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        saved = ctx->palette;
        ctx->palette = 3;
        msg[0] = 0x83;
        msg[1] = 0xd5;
        msg[2] = 0;
        frFontFlushPendingLayout(ctx);
        frFontLayoutText(msg, ctx);
        frFontFlushPendingLayout(ctx);
        frFontLayoutSlotText(index & 0xff, ctx);
        ctx->palette = saved;
    }
    return 0;
}

/* The command reloads both stream fields for each argument (opt_common_subs off: nd 136 -> 0). */
#pragma push
/* Removing this loses itfMesCmdInsertItemFromVariables (MATCH nd0 -> MISMATCH nd136) - measured. */
#pragma opt_common_subs off
// FUN_003AD740
s32 itfMesCmdInsertItemFromVariables(u32 owner, ItfMesCmdCtx* ctx)
{
    u16 variantIndex;
    u16 nameIndex;
    u32 variant;
    u32 name;
    const u32* variantEntry;
    const u32* nameEntry;

    variantIndex = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    nameIndex = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    name = 0;
    variant = 0;
    variantEntry = gFrFontTextSlots[variantIndex];
    if (variantEntry != NULL) {
        variant = *variantEntry;
    }
    nameEntry = gFrFontTextSlots[nameIndex];
    if (nameEntry != NULL) {
        name = *nameEntry;
    }
    itfMesInsertItemWithIcon(name, variant, owner, ctx);
    return 0;
}
#pragma pop

// Provisional name: tag 0x1b is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AD860
s32 itfMesCmdInsertVariableHighlighted(u32 arg, ItfMesCmdCtx* ctx)
{
    u16 index;
    u8 saved;

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        saved = ctx->palette;
        ctx->palette = 3;
        frFontFlushPendingLayout(ctx);
        frFontLayoutSlotText(index & 0xff, ctx);
        ctx->palette = saved;
    }
    return 0;
}

// Provisional name: tag 0x1c is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AD930
s32 itfMesCmdInsertVariableHighlightedAlt(u32 arg, ItfMesCmdCtx* ctx)
{
    u16 index;
    u8 saved;

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        saved = ctx->palette;
        ctx->palette = 3;
        frFontFlushPendingLayout(ctx);
        frFontLayoutSlotText(index & 0xff, ctx);
        ctx->palette = saved;
    }
    return 0;
}


/* Message tag 0x1d: inserts an item's name behind the item icon glyph 0x83d5 (the icon itfMesInsertItemWithIcon
 * uses for item category 4), in palette 3. */
// Provisional name: tag 0x1d is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (inserts an item's name with the consumable icon in palette 3) is read from the body, not seen
// FUN_003ADA00
u32 itfMesCmdInsertItemName(u32 unused, ItfMesCmdCtx* ctx)
{
    char control[8];
    u8 low;
    u8 high;
    u8 savedMode;
    const u8* code;
    const char* message;
    u16 nameId;

    code = itfMesCmdData(ctx);
    low = code[0] - 1;
    high = code[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high--;
    }
    control[0] = 0x83;
    control[1] = 0xd5;
    control[2] = 0;
    savedMode = ctx->palette;
    ctx->palette = 3;
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(control, ctx);
    frFontFlushPendingLayout(ctx);
    nameId = high << 8 | low;
    message = datGetItemName(nameId, 0);
    frFontLayoutText(message, ctx);
    ctx->palette = savedMode;
    return 0;
}

// Provisional name: tag 0x1e is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003ADB00
s32 itfMesCmdInsertItemByCategory(u32 value, ItfMesCmdCtx* ctx)
{
    u16 nameId = itfMesCmdArg(itfMesCmdData(ctx));
    itfMesInsertItemWithIcon(nameId, 2, value, ctx);
    return 0;
}


/* The command reloads both stream fields for each argument (opt_common_subs off: nd 227 -> 0). */
#pragma push
/* Removing this loses itfMesCmdRequestBust (MATCH nd0 -> MISMATCH nd227) - measured. */
#pragma opt_common_subs off
// Provisional name: tag 0x1f is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (requests a character bust display (type, entry, layer, mode)) is read from the body, not seen
// FUN_003ADB80
u32 itfMesCmdRequestBust(u32 unused, ItfMesCmdCtx* ctx)
{
    u32 type;
    u32 entry;
    u32 layer;
    u32 effectId;

    layer = itfMesReadBiasedArg(ctx->cursor + ctx->text, 4);
    type = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    entry = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    effectId = layer | ((type << 16) | (entry << 8));
    {
        u32 mode = itfMesReadBiasedArg(ctx->cursor + ctx->text, 6);
        s32 flags = 0;

        if (mode == 0) {
            flags |= 0x100;
        }
        fclBankManagerRequestBust(effectId, flags | 0x200);
    }
    return 0;
}
#pragma pop

// Provisional name: tag 0x20 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (closes all displayed busts) is read from the body, not seen
// FUN_003ADD00
u32 itfMesCmdCloseBusts(void)
{
  fclBankManagerCloseAll();
  return 0;
}

// FUN_003ADD30
u32 itfMesCmdNoop21(void)
{
  return 0;
}

/* measured: itfMesCmdRequestBustPlain nd 151 -> 0 with separate argument decodes. */
#pragma push
#pragma opt_common_subs off
// Provisional name: tag 0x22 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003ADD40
u32 itfMesCmdRequestBustPlain(u32 unused, ItfMesCmdCtx* ctx)
{
    u32 type;
    u32 entry;
    u32 layer;
    u32 effectId;

    layer = itfMesReadBiasedArg(ctx->cursor + ctx->text, 4);
    type = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    entry = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    effectId = layer | ((type << 16) | (entry << 8));
    fclBankManagerRequestBust(effectId, 0);
    return 0;
}
#pragma pop

// FUN_003ADE60
s32 itfMesCmdNoop23(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ade60-0x003ade68
    return 0;
}

/* Retail reloads the cursor for the second field (opt_common_subs off: nd 76 -> 0). */
#pragma push
/* Removing this loses itfMesCmdSetNpcModelIcon (MATCH nd0 -> MISMATCH nd76) - measured. */
#pragma opt_common_subs off
// FUN_003ADE70
u32 itfMesCmdSetNpcModelIcon(int unused, ItfMesCmdCtx* ctx)
{
    u32 resourceId;
    u16 value;

    resourceId = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    value = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    MT_Scene_SetNpcModelIconById(resourceId, value);
    return 0;
}
#pragma pop

// FUN_003ADF40
u32 itfMesCmdNoop25(void)
{
  return 0;
}

// FUN_003ADF50
u32 itfMesCmdNoop26(void)
{
  return 0;
}

// FUN_003ADF60
u32 itfMesCmdNoop27(void)
{
  return 0;
}

// Provisional name: tag 0x28 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003ADF70
s32 itfMesCmdAddSocialLinkExp(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 value;
    s32 id;

    value = itfMesCmdArg(itfMesCmdData(ctx));
    clndGetCurrentWeekDay();
    id = FUN_0016dd40();
    datAddSocialLinkExp(id, value);
    return 0;
}

/* Message tag handler: add social link exp for the active link (as itfMesCmdAddSocialLinkExp) and play the link-up
 * sound. */
// FUN_003AE000
u32 itfMesCmdAddSocialLinkExpWithSound(u32 unused, ItfMesCmdCtx *ctx)
{
  u32 points;
  u32 id;
  u32 index;
  s32 thresholds[3] = {5, 10, 1000};
  s32 soundVariants[3] = {0, 1, 2};

  points = itfMesCmdArg(itfMesCmdData(ctx));

  clndGetCurrentWeekDay();
  id = FUN_0016dd40();
  datAddSocialLinkExp(id, points);

  if (points == 0) {
    return 0;
  }

  index = 0;
  while (index < 3) {
    if (thresholds[index] >= (int)points) {
      break;
    }
    index = index + 1;
  }

  sdkSndStartStream(HSND_BANK_COMMON_SE, 0, HSND_COMSE_GROUP_LINK_EXP_AND_PARAMUD, (s16)soundVariants[index]);

  return 0;
}

// FUN_003AE140
s32 itfMesCmdNoop2a(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ae140-0x003ae148
    return 0;
}

// FUN_003AE150
s32 itfMesCmdNoop2b(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ae150-0x003ae158
    return 0;
}

/* measured: itfMesCmdSetFlag nd 122 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003AE160
s32 itfMesCmdSetFlag(u32 unused, ItfMesCmdCtx* ctx)
{
    s32 bank;
    s32 flagIndex;

    bank = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    flagIndex = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    {
        s32 flagBases[] = {0, 1024, 3072, 4096, 5120};

        datSetFlag(flagIndex + flagBases[bank], 1);
    }
    return 0;
}

#pragma pop

/* measured: itfMesCmdClearFlag nd 122 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003AE260
s32 itfMesCmdClearFlag(u32 unused, ItfMesCmdCtx* ctx)
{
    s32 bank;
    s32 flagIndex;

    bank = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    flagIndex = itfMesReadBiasedArg(ctx->cursor + ctx->text, 2);
    {
        s32 flagBases[] = {0, 1024, 3072, 4096, 5120};

        datSetFlag(flagIndex + flagBases[bank], 0);
    }
    return 0;
}
#pragma pop

// Provisional name: tag 0x2c is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AE360
u32 itfMesCmdInsertFarewell(u32 unused, ItfMesCmdCtx* ctx)
{
    u32 greetingId;
    const char** row;

    greetingId = itfMesCmdArg(itfMesCmdData(ctx));
    frFontFlushPendingLayout(ctx);
    row = sItfMesFarewellPhrases[greetingId];
    frFontLayoutText(row[datGetFarewellVariant(greetingId)], ctx);
    return 0;
}

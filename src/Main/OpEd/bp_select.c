#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Utils.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "rw/rwcore.h"
#include "Main/OpEd/bp_select.h"

/* GP-owned work records are shared with the adjacent opening/ending TU. */
#define sOpTailG (*(u32 **)(uintptr_t)0x007ce3e8)
#define OP_F80BC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cadac)
#define OP_F80D8 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cadc8)
#define OP_F81F8 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007caee8)
#define OP_F82BC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafac)
#define OP_F82C0 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafb0)
#define OP_F82C4 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafb4)
#define OP_F82FC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafec)
#define OP_F839C (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cb08c)

#include "h_cdvd.h"

void bpSelectUpdateQuad(void);
void bpSelectUpdateQuad(void);

/* 0x14 bytes. Frame info of an atlas entry (bpTexGetFrame result; the same layout as OpMenuFrame). */
typedef struct BpSelectFrame
{
    u32 texture; // 0x00
    u32 id; // 0x04
    u32 rasterIndex; // 0x08
    s32 width;  // 0x0c
    s32 height; // 0x10
} BpSelectFrame;

















































// FUN_0027B5B0
void bpSelectInit(BpSelectWork* work)
{
    work->flags = 0;
    work->position.x = 100.0f;
    work->position.y = 100.0f;
    gBpSelectWork = work;
}

// FUN_0027b5d0
void bpSelectShutdown(void)
{
    K_ASSERT(gBpSelectWork != NULL, 0x27);
    gBpSelectWork = NULL;
}

// FUN_0027b610
void bpSelectUpdate(void)
{
    BpSelectWork* work;
    u32 flags;

    K_ASSERT(gBpSelectWork != NULL, 0x27);
    work = gBpSelectWork;
    flags = work->flags;
    if ((~flags & 1) == 0) {
        if ((flags & 2) != 0) {
            if (work->timer < 0x14) {
                work->timer++;
            } else {
                work->flags = flags & ~1u;
            }
        } else if (work->timer < 0x14) {
            work->timer++;
        }
        bpSelectUpdateQuad();
    }
}

/* Positions the marker quad at `position` with the size of frame 0x3a of bpRes texture 2 and sets its alpha from
 * the fade: 1 - timer / 20 while fading out, timer / 20 while fading in, then 1. */
// FUN_0027b6c0
void bpSelectUpdateQuad(void)
{
    typedef struct {
        u8 scratch[0x1c];
        u8 rgba[4];
    } ColorWorkspace;
    BpSelectWork* work;
    void*texture;
    void*descriptor;
    ColorWorkspace color;
    f32 values[4];
    f32 alpha;

    K_ASSERT(gBpSelectWork != NULL, 0x27);
    work = gBpSelectWork;
    texture = bpResGetTexture(2);
    descriptor = bpTexGetFrame(texture, 0x3a);
    values[0] = work->position.x;
    values[1] = work->position.y;
    values[2] = (f32)((BpSelectFrame*)descriptor)->width;
    values[3] = (f32)((BpSelectFrame*)descriptor)->height;
    bpTexSetQuadRect(&work->quad, values);
    if ((work->flags & 2) != 0) {
        if (work->timer < 0x14) {
            alpha = 1.0f - (f32)work->timer / 20.0f;
        } else {
            alpha = 0.0f;
        }
    } else if (work->timer < 0x14) {
        alpha = (f32)work->timer / 20.0f;
    } else {
        alpha = 1.0f;
    }
    color.rgba[0] = 0xff;
    color.rgba[1] = 0xff;
    color.rgba[2] = 0xff;
    color.rgba[3] = (u8)(alpha * 255.0f);
    bpTexSetQuadColor(&work->quad, color.rgba);
}

// FUN_0027b880
void bpSelectDraw(void)
{
    BpSelectWork* work;
    void*texture;
    RwRaster* descriptor;

    K_ASSERT(gBpSelectWork != NULL, 0x27);
    work = gBpSelectWork;
    texture = bpResGetTexture(2);
    if ((~work->flags & 1) == 0) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        descriptor = bpTexGetFrameRaster(bpTexGetFrame(texture, 0x3a));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, descriptor);
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        RwIm2DRenderTriangle(work->quad.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->quad.vertices, 4, 0, 2, 3);
    }
}

// FUN_0027b9f0
void bpSelectShow(void)
{
    BpSelectWork* work;
    void*texture;

    K_ASSERT(gBpSelectWork != NULL, 0x27);
    work = gBpSelectWork;
    texture = bpTexGetFrame(bpResGetTexture(2), 0x3a);
    bpTexSetQuadFrame(&work->quad, texture);
    work->timer = 0;
    work->flags &= ~2u;
    bpSelectUpdateQuad();
    work->flags |= 1;
}

// FUN_0027ba90
void bpSelectHide(void)
{
    BpSelectWork* work;

    K_ASSERT(gBpSelectWork != NULL, 0x27);
    work = gBpSelectWork;
    work->timer = 0;
    work->flags |= 2;
}

// FUN_0027bae0
void bpSelectSetPosition(const BpSelectPosition* position)
{
    BpSelectWork* work;

    K_ASSERT(gBpSelectWork != NULL, 0x27);
    work = gBpSelectWork;
    work->position = *position;
    if ((work->flags & 1) != 0) {
        bpSelectUpdateQuad();
    }
}

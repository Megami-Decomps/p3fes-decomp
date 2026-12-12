#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Main/Battle/Panel/op_title.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_res.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "sce/eestruct.h"
#include "libm.h"

static inline void opWaitSetRect(f32* points, f32 x, f32 y, f32 width, f32 height)
{
    points[0] = x;
    points[1] = y;
    points[2] = x + width;
    points[3] = y;
    points[4] = x + width;
    points[5] = y + height;
    points[6] = x;
    points[7] = y + height;
}

#include "Main/OpEd/op_fade.h"




void opWaitBeginIntroTimer(void);
void opWaitCreateMeshes(void);
void opWaitUpdateQuads(void);
void opWaitStartOutroTimer(void);
extern void opWaitReleaseMeshes(void);


typedef struct OpWaitPart
{
    s32 startFrame;
    u8 pad_004[0x0c];
    BcmPanelSlot quad;
} OpWaitPart;

/* OpWaitWork::flags. */
#define OPWAIT_ACTIVE        0x1      /* opWaitStart sets, opWaitStop clears; update / draw return without it */
#define OPWAIT_MESHES        0x2      /* opWaitCreateMeshes sets; shutdown / stop free the meshes only when set */
#define OPWAIT_TIMER_RUNNING 0x4      /* the intro / outro timer (0xdc frames) */
#define OPWAIT_INTRO_SWEEP   0x8      /* counters[7] < 0xbe; cleared by opWaitSkipIntro */

typedef struct OpWaitWork
{
    u32 flags;                  /* 0x0000 */
    s32 mode;                   /* 0x0004 */
    s32 timer;                  /* 0x0008 */
    s32 counters[10];           /* 0x000c..0x0033 */
    u8 pad_34[0x0c];       /* 0x0034..0x003f */
    BcmPanelSlot quads[14];        /* 0x0040..0x0e3f */
    OpWaitPart parts[3];        /* 0x0e40..0x116f */
    void* resources[2];         /* 0x1170/0x1174 */
    f32 alpha;                  /* 0x1178 */
} OpWaitWork;
static OpWaitWork* sOpWait; // DAT_007ce3b8
static inline f32 opWaitClamp01(s32 value, s32 begin, s32 end)
{
    if (value < begin)
        return 0.0f;
    if (value < end)
        return (f32)(value - begin) / (f32)(end - begin);
    return 1.0f;
}

// FUN_0026dd10
void opWaitInit(OpWaitWork* work)
{
    K_ASSERT(sOpWait == NULL, 0xe2);
    work->flags = 0;
    sOpWait = work;
}

// FUN_0026dd60
void opWaitShutdown(void)
{
    K_ASSERT(sOpWait != NULL, 0xdb);
    if (sOpWait->flags & OPWAIT_MESHES)
        opWaitReleaseMeshes();
    sOpWait = NULL;
}

/* Per-frame update of the title wait scene: steps the wave clocks, the intro sweep counter and the intro / outro
 * timer, then lays the quads and meshes out for the frame. */
// FUN_0026DDC0
void opWaitUpdate(void)
{
    OpWaitWork* work;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    if ((~work->flags & OPWAIT_ACTIVE) == 0)
    {
        work->counters[0]++;
        work->counters[0] %= 0x5a;
        work->counters[1]++;
        work->counters[1] %= 0x32;
        work->counters[2]++;
        work->counters[2] %= 0x1e;
        work->counters[3]++;
        work->counters[3] %= 0x2b2;
        work->counters[4]++;
        work->counters[4] %= 0x46;
        work->counters[5]++;
        work->counters[5] %= 0x2b2;
        work->counters[6]++;
        work->counters[6] %= 0x400;
        work->counters[8]++;
        work->counters[8] %= 0x168;
        work->counters[9]++;
        work->counters[9] %= 0x400;

        if ((work->flags & OPWAIT_INTRO_SWEEP) != 0)
        {
            if (work->counters[7] < 0xbe)
                work->counters[7]++;
            else
                work->flags &= ~OPWAIT_INTRO_SWEEP;
        }

        if ((work->flags & OPWAIT_TIMER_RUNNING) != 0)
        {
            switch (work->mode)
            {
                case 0:
                    if (work->timer < 0xdc)
                        work->timer++;
                    else
                        work->flags &= ~OPWAIT_TIMER_RUNNING;
                    break;
                case 1:
                    if (work->timer < 0xdc)
                        work->timer++;
                    else
                        work->flags &= ~OPWAIT_TIMER_RUNNING;
                    break;
            }
        }
        opWaitUpdateQuads();
    }
}

// FUN_0026E000
void opWaitDraw(void)
{
    OpWaitWork* work;
    void* sprite;
    s32 partIndex;
    s32 raster;
    RwRaster* overlayRaster;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    sprite = opResGetTitleSprite(OPRES_TITLE_AGSTITLESPR01);
    if ((~work->flags & OPWAIT_ACTIVE) != 0) {
        return;
    }
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE015)));
    RwIm2DRenderTriangle(work->quads[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[0].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE016)));
    RwIm2DRenderTriangle(work->quads[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[1].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE017)));
    RwIm2DRenderTriangle(work->quads[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[2].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    /* The three animated band segments each use a separate raster. */
    for (partIndex = 0; partIndex < 3; ++partIndex) {
        OpWaitPart* part = &work->parts[partIndex];

        switch (partIndex) {
        case 0:
            raster = OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE018);
            break;
        case 1:
            raster = OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE019);
            break;
        case 2:
            raster = OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE020);
            break;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(raster));
        RwIm2DRenderTriangle(part->quad.vertices, 4, 0, 1, 2);
        RwIm2DRenderTriangle(part->quad.vertices, 4, 0, 2, 3);
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    /* Draw the overlays after the band, then the sprite-sheet labels. */
    overlayRaster = opResGetTitleRaster(OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE021));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, overlayRaster);
    RwIm2DRenderTriangle(work->quads[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[3].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE021)));
    RwIm2DRenderTriangle(work->quads[4].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[4].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(OPRES_TITLE_TMXID(OPRES_TITLE_NEWTITLE022)));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    opTitleDrawMesh(work->resources[0]);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 0, 128, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    opTitleDrawMesh(work->resources[1]);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 1, 1, 0));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(sprite, 0x13)));
    RwIm2DRenderTriangle(work->quads[9].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[9].vertices, 4, 0, 2, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(sprite, 0x26)));
    RwIm2DRenderTriangle(work->quads[10].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[10].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(sprite, 0xa)));
    RwIm2DRenderTriangle(work->quads[11].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[11].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST(1, 0, 128, 1, 0, 0, 1, 3));
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(sprite, 0x10)));
    RwIm2DRenderTriangle(work->quads[13].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->quads[13].vertices, 4, 0, 2, 3);
}

/* Starts the wait scene: builds its quads (the three band segments in a random order), sets the label frames,
 * starts the intro timer, creates the meshes and does the first layout. */
// FUN_0026E780
void opWaitStart(void)
{
    OpWaitWork* work;
    void* atlas;
    RwRaster* raster;
    BpTexFrameData* frame;
    f32 layout[8];
    s32 order[3];
    s32 i;
    s32 j;
    s32 k;
    s32 width;
    s32 height;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    atlas = opResGetTitleSprite(0);
    kwlnGetMainCamera();
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->quads[0].vertices, layout);
    bpTexSetQuadDepth(work->quads[0].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->quads[1].vertices, layout);
    bpTexSetQuadDepth(work->quads[1].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->quads[2].vertices, layout);
    bpTexSetQuadDepth(work->quads[2].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    for (i = 0; i < 3; i++)
        order[i] = i;
    for (j = 0; j < 0x10; j++)
    {
        s32 a = (u32)RpRandom() % 3;
        s32 b = RpRandom() & 1;
        s32 t;
        if (b < a)
        {
        }
        else
            b++;
        t = order[a];
        order[a] = order[b];
        order[b] = t;
    }
    for (k = 0; k < 3; k++)
    {
        OpWaitPart* part = &work->parts[k];

        part->startFrame = order[k] * 100 + 0x3c;
        bpTexSetQuadUvCorners(part->quad.vertices, layout);
        bpTexSetQuadDepth(part->quad.vertices, 0.0f);
    }
    raster = opResGetTitleRaster(0xc);
    width = raster->width;
    height = raster->height;
    layout[0] = 2.0f / (f32)width;
    layout[1] = 2.0f / (f32)height;
    layout[2] = 640.0f / (f32)width;
    layout[3] = 448.0f / (f32)height;
    bpTexSetQuadUvRect(work->quads[3].vertices, layout);
    bpTexSetQuadDepth(work->quads[3].vertices, 0.0f);
    layout[0] = 651.0f / (f32)width;
    layout[1] = 2.0f / (f32)height;
    layout[2] = 232.0f / (f32)width;
    layout[3] = 416.0f / (f32)height;
    bpTexSetQuadUvRect(work->quads[4].vertices, layout);
    bpTexSetQuadDepth(work->quads[4].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvRect(work->quads[8].vertices, layout);
    bpTexSetQuadDepth(work->quads[8].vertices, 0.0f);
    frame = bpTexGetFrame(atlas, 0x13);
    bpTexSetQuadFrame(work->quads[9].vertices, frame);
    frame = bpTexGetFrame(atlas, 0x26);
    bpTexSetQuadFrame(work->quads[10].vertices, frame);
    frame = bpTexGetFrame(atlas, 0xa);
    bpTexSetQuadFrame(work->quads[11].vertices, frame);
    frame = bpTexGetFrame(atlas, 0xb);
    bpTexSetQuadFrame(work->quads[12].vertices, frame);
    frame = bpTexGetFrame(atlas, 0x10);
    bpTexSetQuadFrame(work->quads[13].vertices, frame);
    opWaitBeginIntroTimer();
    work->counters[0] = 0;
    work->counters[1] = 0;
    work->counters[2] = 0;
    work->counters[3] = 0;
    work->counters[4] = 0;
    work->counters[5] = 0;
    work->counters[6] = 0;
    work->counters[7] = 0;
    work->flags |= OPWAIT_INTRO_SWEEP;
    opWaitCreateMeshes();
    opWaitUpdateQuads();
    work->counters[8] = 0;
    work->counters[9] = 0;
    work->flags |= OPWAIT_ACTIVE;
}

// FUN_0026EBF0
void opWaitStop(void)
{
    u32 flags;

    K_ASSERT(sOpWait != NULL, 0xdb);
    flags = sOpWait->flags & ~OPWAIT_ACTIVE;
    sOpWait->flags = flags;
    if (flags & OPWAIT_MESHES)
        opWaitReleaseMeshes();
}

// FUN_0026EC50
void opWaitBeginIntroTimer(void)
{
    OpWaitWork* work;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    work->timer = 0;
    work->mode = 0;
    work->flags |= OPWAIT_TIMER_RUNNING;
}

// FUN_0026ECA0
void opWaitCreateMeshes(void)
{
    OpWaitWork* work;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    if (work->flags & OPWAIT_MESHES)
        opWaitReleaseMeshes();
    work->resources[0] = opTitleCreateMesh(1, 0xc, 9);
    work->resources[1] = opTitleCreateMesh(1, 0xc, 9);
    work->flags |= OPWAIT_MESHES;
}

// FUN_0026ED40
void opWaitReleaseMeshes(void)
{
    OpWaitWork* work;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    opTitleFreeMesh(work->resources[0]);
    opTitleFreeMesh(work->resources[1]);
    work->flags &= ~OPWAIT_MESHES;
}

// FUN_0026edb0
void opWaitBeginOutro(void)
{
    opWaitStartOutroTimer();
}

// FUN_0026EDD0
void opWaitStartOutroTimer(void)
{
    OpWaitWork* work;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    sOpWait->timer = 0;
    work->mode = 1;
    work->flags |= OPWAIT_TIMER_RUNNING;
}

// FUN_0026EE30
u32 opWaitIsTimerRunning(void)
{
    K_ASSERT(sOpWait != NULL, 0xdb);
    return sOpWait->flags & OPWAIT_TIMER_RUNNING;
}

// FUN_0026EE80
u32 opWaitIsIntroRunning(void)
{
    K_ASSERT(sOpWait != NULL, 0xdb);
    return sOpWait->flags & OPWAIT_INTRO_SWEEP;
}


void opWaitMeshWarpVertex(OpTitleMeshArgs* meshArgs);
void opWaitMeshShadeVertex(OpTitleMeshArgs* meshArgs);

// Retail's frame-0x10 overlay uses a dynamic x offset and fixed 256/375/202 geometry.
// Keep the explicit atlas lookup and default-mode alpha path; strict endpoint
// tests in opWaitClamp01 reproduce the retail branch orientation.
/* measured: opt_loop_invariants on, opWaitUpdateQuads 261 -> 0 edit instructions (the quads' scale and offset loops
 * keep their factors in preheader registers). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0026EED0
void opWaitUpdateQuads(void)
{
    // opt_lifetimes is off here, so retail gives each variable one register, and its colouring shows the quads sharing a few working floats:
    // x/y hold each quad's position or offset (and the part loop's progress and fade), startX/startY/endX/endY the slide endpoints (Q4 parks its
    // ease and offsets there, Q8 its angle in endX, Q13 its slide), theta Q8's x scale. Q4 and Q8 scale about a centre held in centerX/centerY,
    // declared before the scales (retail colours the centre x after the scale). Declaration order from a hill climb on the edit count.
    // Q3 keeps its x scale in `stretch` (Q1's vertical stretch), set after the loop counter: retail computes it after `k = 0`
    // with the y scale a hoisted temporary; any other placement swaps the grow ramp's and the scale's colours.
    u8 color[4];
    OpTitleMeshCallback cb;
    BpTexGeometry geometry;
    OpWaitWork* work;
    void* atlas;
    BpTexFrameData* frame;
    f32 stretch;
    f32 phase;
    f32 ease;
    f32 inv;
    f32 centerX;
    f32 centerY;
    f32 grow;
    f32 scaleX;
    f32 scaleB;
    f32 halfH;
    f32 halfW;
    f32 alpha;
    f32 shimmer;
    f32 x;
    f32 y;
    f32 startX;
    f32 startY;
    f32 endY;
    f32 width;
    f32 height;
    f32 from;
    f32 to;
    f32 theta;
    f32 endX;
    f32 tx;
    f32 ty;
    s32 elapsed;
    s32 start;
    s32 hold;
    s32 end;
    s32 i;
    OpWaitPart* part;
    f32* px;
    f32* py;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    atlas = opResGetTitleSprite(0);

    /* quad 0: full-screen backdrop */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 0, 100);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 40);
        alpha = 1.0f - phase;
        break;
    }
    geometry[0] = 0.0f;
    geometry[1] = 0.0f;
    geometry[2] = 640.0f;
    geometry[3] = 448.0f;
    bpTexSetQuadRect(work->quads[0].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[0].vertices, color);

    /* quad 1: shimmering band, only stretched vertically (scale 1.0) */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 110, 200);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 40);
        alpha = 1.0f - phase;
        break;
    }
    stretch = 1.0f;
    shimmer = 0.75f + 0.15f * sinf(3.1415927f * (2.0f * ((f32)work->counters[4] / 70.0f)));
    width = 643.0f;
    height = 419.0f;
    opWaitSetRect(geometry, -1.0f, 29.0f, width, height);
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            geometry[k * 2 + 1] -= 448.0f;
        }
    }
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            geometry[k * 2 + 1] *= stretch;
        }
    }
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            geometry[k * 2 + 1] += 448.0f;
        }
    }
    bpTexSetQuadCorners(work->quads[1].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha * shimmer);
    bpTexSetQuadColor(work->quads[1].vertices, color);

    /* quad 2 */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 0, 200);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 20);
        alpha = 1.0f - phase;
        break;
    }
    ease = (f32)work->counters[5] / 690.0f;
    startX = 210.0f;
    startY = 69.0f;
    endY = -24.0f;
    x = startX + ease * (22.0f - startX);
    y = startY + ease * (endY - startY);
    geometry[0] = x;
    geometry[1] = y;
    geometry[2] = 256.0f;
    geometry[3] = 256.0f;
    bpTexSetQuadRect(work->quads[2].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[2].vertices, color);

    /* quad 3 */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 0, 60);
        geometry[0] = 0.0f;
        geometry[1] = 0.0f;
        geometry[2] = 640.0f;
        geometry[3] = 448.0f;
        bpTexSetQuadRect(work->quads[3].vertices, geometry);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 30);
        alpha = 1.0f - phase;
        grow = opWaitClamp01(work->timer, 0, 40);
        opWaitSetRect(geometry, 0.0f, 0.0f, 640.0f, 448.0f);
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] -= 140.0f;
                geometry[k * 2 + 1] -= 150.0f;
            }
        }
        {
            s32 k;
            k = 0;
            stretch = 1.0f + 4.5f * grow;
            for (; k < 4; k++) {
                geometry[k * 2] *= stretch;
                geometry[k * 2 + 1] *= 1.0f + 6.75f * grow;
            }
        }
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] += 140.0f;
                geometry[k * 2 + 1] += 150.0f;
            }
        }
        bpTexSetQuadCorners(work->quads[3].vertices, geometry);
        break;
    }
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[3].vertices, color);

    /* quad 4 */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 55, 60);
        phase = opWaitClamp01(work->timer, 55, 100);
        startX = phase * phase;
        startX = 2.0f * phase - startX;
        x = -370.0f;
        x *= 1.0f - startX;
        y = 100.0f;
        y *= 1.0f - startX;
        geometry[0] = 335.0f + x;
        geometry[1] = 32.0f + y;
        geometry[2] = 232.0f;
        geometry[3] = 416.0f;
        bpTexSetQuadRect(work->quads[4].vertices, geometry);
        break;
    case 1:
        ease = opWaitClamp01(work->timer, 10, 10);
        alpha = 1.0f - ease;
        phase = opWaitClamp01(work->timer, 0, 10);
        startX = 500.0f * phase;
        startY = 400.0f * phase;
        grow = 2.0f * opWaitClamp01(work->timer, 0, 10);
        scaleX = 1.0f + grow;
        x = (335.0f + startX) - 30.0f;
        y = 32.0f + startY;
        width = 232.0f;
        height = 416.0f;
        centerX = x + width * 0.5f;
        centerY = y + height * 0.5f;
        opWaitSetRect(geometry, x, y, width, height);
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] -= centerX;
                geometry[k * 2 + 1] -= centerY;
            }
        }
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] *= scaleX;
                geometry[k * 2 + 1] *= scaleX;
            }
        }
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] += centerX;
                geometry[k * 2 + 1] += centerY;
            }
        }
        bpTexSetQuadCorners(work->quads[4].vertices, geometry);
        break;
    }
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[4].vertices, color);

    /* quad 6 */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 100, 180);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 20);
        alpha = 1.0f - phase;
        break;
    }
    shimmer = 0.85f + 0.15f * sinf(3.1415927f * (2.0f * ((f32)work->counters[1] / 50.0f)));
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha * shimmer);
    bpTexSetQuadColor(work->quads[6].vertices, color);

    /* quad 7: retail keeps a `beq mode, 1` to the next instruction (0x0026ff5c), the trace of a fade ramp emptied by
       dead-code removal: the same switch as quads 0-6, whose result Q7's own phase overwrites (Q7 is drawn opaque).
       Its bounds are not recoverable. */
    switch (work->mode) {
    case 0:
        phase = opWaitClamp01(work->timer, 0, 20);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 20);
        break;
    }
    ease = (f32)work->counters[0] / 90.0f;
    phase = 4.0f * ease - (4.0f * ease) * ease;
    inv = 0.2f * phase;
    geometry[0] = (0.5f - inv) - 0.3f;
    geometry[1] = geometry[0];
    geometry[2] = 0.3f + (0.5f + inv);
    geometry[3] = geometry[2];
    bpTexSetQuadUvCorners(work->quads[7].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = 0xFF;
    bpTexSetQuadColor(work->quads[7].vertices, color);

    /* quad 8: breathing full-screen glow */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 40, 150);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 40);
        alpha = 1.0f - phase;
        break;
    }
    work->alpha = alpha;
    endX = 3.1415927f * (2.0f * ((f32)work->counters[2] / 30.0f));
    theta = 1.1f + 0.05f * sinf(endX);
    scaleB = 1.1f + 0.05f * sinf(endX);
    centerX = 320.0f;
    centerY = 224.0f;
    opWaitSetRect(geometry, 0.0f, 0.0f, 640.0f, 448.0f);
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            geometry[k * 2] -= centerX;
            geometry[k * 2 + 1] -= centerY;
        }
    }
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            geometry[k * 2] *= theta;
            geometry[k * 2 + 1] *= scaleB;
        }
    }
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            geometry[k * 2] += centerX;
            geometry[k * 2 + 1] += centerY;
        }
    }
    bpTexSetQuadCorners(work->quads[8].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[8].vertices, color);

    /* quads 10 and 9: bottom labels sliding out */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 200, 220);
        x = 0.0f;
        y = 0.0f;
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 10);
        alpha = 1.0f - phase;
        x = 100.0f * phase;
        y = 50.0f * phase;
        break;
    }
    frame = bpTexGetFrame(atlas, 0x26);
    geometry[0] = 350.0f + x;
    endX = 401.0f + y;
    geometry[1] = endX;
    geometry[2] = (f32)frame->width;
    geometry[3] = (f32)frame->height;
    bpTexSetQuadRect(work->quads[10].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[10].vertices, color);
    frame = bpTexGetFrame(atlas, 0x13);
    geometry[0] = 416.0f + x;
    geometry[1] = endX;
    geometry[2] = (f32)frame->width;
    geometry[3] = (f32)frame->height;
    bpTexSetQuadRect(work->quads[9].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[9].vertices, color);

    /* quad 11 */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 170, 210);
        x = 0.0f;
        y = 0.0f;
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 10);
        alpha = 1.0f - phase;
        x = -100.0f * phase;
        y = -50.0f * phase;
        break;
    }
    frame = bpTexGetFrame(atlas, 0xA);
    geometry[0] = 12.0f + x;
    geometry[1] = 15.0f + y;
    geometry[2] = (f32)frame->width;
    geometry[3] = (f32)frame->height;
    bpTexSetQuadRect(work->quads[11].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[11].vertices, color);

    /* quad 13 */
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 210, 220);
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 10);
        alpha = 1.0f - phase;
        break;
    }
    switch (work->mode) {
    case 0:
        alpha = opWaitClamp01(work->timer, 70, 150);
        startX = 0.0f;
        break;
    case 1:
        phase = opWaitClamp01(work->timer, 0, 30);
        alpha = 1.0f - phase;
        startX = 0.0f;
        break;
    }
    endX = -300.0f * ((f32)work->counters[3] / 690.0f);
    y = startX + endX;
    bpTexGetFrame(atlas, 0x10);
    geometry[0] = 341.0f + y;
    geometry[1] = 256.0f;
    geometry[2] = 374.0f;
    geometry[3] = 202.0f;
    bpTexSetQuadRect(work->quads[13].vertices, geometry);
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = (u8)(255.0f * alpha);
    bpTexSetQuadColor(work->quads[13].vertices, color);

    /* the three band segments */
    for (i = 0; i < 3; i++) {
        part = &work->parts[i];
        if (work->counters[6] < part->startFrame) {
            alpha = 0.0f;
        } else {
            elapsed = work->counters[6] - part->startFrame;
            switch (i) {
            case 0:
                start = 100;
                break;
            case 1:
                start = 100;
                break;
            case 2:
                start = 100;
                break;
            }
            switch (i) {
            case 0:
                hold = 160;
                break;
            case 1:
                hold = 160;
                break;
            case 2:
                hold = 160;
                break;
            }
            switch (i) {
            case 0:
                end = 200;
                break;
            case 1:
                end = 100;
                break;
            case 2:
                end = 200;
                break;
            }
            if (elapsed < start) {
                alpha = (f32)elapsed / (f32)start;
            } else if (elapsed < hold) {
                alpha = 1.0f;
            } else if (elapsed < end) {
                alpha = 1.0f - ((f32)(elapsed - hold) / (f32)(end - hold));
            } else {
                alpha = 0.0f;
            }
        }
        switch (work->mode) {
        case 1:
            phase = opWaitClamp01(work->timer, 0, 20);
            y = 1.0f - phase;
            break;
        default:
            y = 1.0f;
            break;
        }
        switch (i) {
        case 0:
            startX = 196.0f;
            startY = 84.0f;
            endX = -115.0f;
            endY = 233.0f;
            break;
        case 1:
            startX = 123.0f;
            startY = 237.0f;
            endX = -123.0f;
            endY = 21.0f;
            break;
        case 2:
            startX = -77.0f;
            startY = 173.0f;
            endX = 271.0f;
            endY = 47.0f;
            break;
        }
        switch (i) {
        case 0:
            end = 200;
            break;
        case 1:
            end = 100;
            break;
        case 2:
            end = 200;
            break;
        }
        switch (i) {
        case 0:
            width = 256.0f;
            height = 128.0f;
            break;
        case 1:
            width = 256.0f;
            height = 128.0f;
            break;
        case 2:
            width = 256.0f;
            height = 256.0f;
            break;
        }
        opWaitSetRect(geometry, 0.0f, 0.0f, width, height);
        halfW = width / 2.0f;
        halfH = height / 2.0f;
        switch (i) {
        case 0:
            from = -3.1415927f / 6.0f;
            to = 3.1415927f / 6.0f;
            break;
        case 1:
            from = -3.1415927f / 6.0f;
            to = 3.1415927f / 6.0f;
            break;
        case 2:
            from = -3.1415927f / 6.0f;
            to = 3.1415927f / 6.0f;
            break;
        }
        x = (f32)elapsed / (f32)end;
        theta = from + x * (to - from);
        opWaitSetRect(geometry, 0.0f, 0.0f, width, height);
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] -= halfW;
                geometry[k * 2 + 1] -= halfH;
            }
        }
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                px = &geometry[k * 2];
                py = px + 1;
                tx = *px * cosf(theta) - *py * sinf(theta);
                ty = *px * sinf(theta) + *py * cosf(theta);
                *px = tx;
                *py = ty;
            }
        }
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                geometry[k * 2] += halfW;
                geometry[k * 2 + 1] += halfH;
            }
        }
        {
            f32 posX = startX + x * (endX - startX);
            f32 posY = startY + x * (endY - startY);
            s32 k;

            for (k = 0; k < 4; k++) {
                geometry[k * 2] += posX;
                geometry[k * 2 + 1] += posY;
            }
        }
        bpTexSetQuadCorners(part->quad.vertices, geometry);
        color[0] = 0xFF;
        color[1] = 0xFF;
        color[2] = 0xFF;
        color[3] = (u8)(255.0f * alpha * y);
        bpTexSetQuadColor(part->quad.vertices, color);
    }

    cb.user = work;
    cb.function = opWaitMeshWarpVertex;
    opTitle00269a10(work->resources[0], &cb);
    cb.function = opWaitMeshShadeVertex;
    opTitle00269a10(work->resources[1], &cb);
}
#pragma pop

// FUN_00271230
void opWaitMeshWarpVertex(OpTitleMeshArgs* meshArgs)
{
    OpWaitWork* work;
    RwIm2DVertex* vertex;
    u32 alpha;
    f32 reciprocalZ;
    f32 primaryClock;
    f32 theta;
    f32 secondaryClock;
    f32 shimmerClock;
    f32 dx;
    f32 dy;
    f32 radius;
    f32 warpedRadius;
    f32 warpAngle;
    f32 transformedX;
    f32 transformedY;
    f32 shimmerDx;
    f32 shimmerDy;
    f32 shimmerTheta;
    f32 shimmerRadius;
    f32 x;
    f32 y;
    f32 wave;
    f32 wave2;
    f32 opacity;

    work = meshArgs->user;
    reciprocalZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    /* UV and opacity use separate phase locals; retail merges their reads of counters[8]. */
    primaryClock = (f32)work->counters[8] / 180.0f;
    secondaryClock = (f32)work->counters[9] / 512.0f;
    shimmerClock = (f32)work->counters[8] / 180.0f;
    x = 640.0f * meshArgs->u;
    y = 448.0f * meshArgs->v;
    dx = x - 100.0f;
    dy = y - 100.0f;
    theta = atan2f(dy, dx);
    radius = sqrtf(dx * dx + dy * dy);
    wave = 20.0f * opTitleSinf(3.1415927f * (2.0f * (-primaryClock + radius / 1200.0f)));
    if (wave > 0.0f)
        wave *= -1.0f;
    warpedRadius = radius + wave * (radius / 400.0f);
    warpAngle = theta + 0.0f * opTitleSinf(3.1415927f * (2.0f * (-secondaryClock + radius / 640.0f)));
    transformedX = 100.0f + warpedRadius * opTitleCosf(warpAngle);
    transformedY = 100.0f + warpedRadius * opTitleSinf(warpAngle);

    x = 640.0f * meshArgs->u;
    y = 448.0f * meshArgs->v;
    shimmerDx = x - 100.0f;
    shimmerDy = y - 100.0f;
    shimmerTheta = atan2f(shimmerDy, shimmerDx);
    shimmerRadius = sqrtf(shimmerDx * shimmerDx + shimmerDy * shimmerDy);
    opTitleSinf(shimmerTheta + 3.1415927f * (2.0f * (-shimmerClock + shimmerRadius / 300.0f)));
    wave2 = opTitleSinf(3.0f * ((f32)work->counters[9] / 30.0f) - shimmerRadius / 100.0f);
    wave = opTitleSinf(3.1415927f * (2.0f * (shimmerRadius / 1200.0f + shimmerTheta / 6.2831855f + 0.2f * wave2)));
    opacity = 0.5f + 0.5f * wave;
    opacity = 0.2f + 0.8f * (1.0f - opacity);

    vertex = &meshArgs->mesh->vertices[meshArgs->index];
    x = 640.0f * meshArgs->u;
    y = 448.0f * meshArgs->v;
    alpha = (u8)(255.0f * opacity * work->alpha);
    vertex->u.els.scrVertex.x = x;
    vertex->u.els.scrVertex.y = y;
    vertex->u.els.u = transformedX / 640.0f;
    vertex->u.els.v = transformedY / 448.0f;
    vertex->u.els.color.r = 255.0f;
    vertex->u.els.color.g = 255.0f;
    vertex->u.els.color.b = 255.0f;
    vertex->u.els.color.a = (f32)alpha;
    vertex->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertex->u.els.recipZ = reciprocalZ;
}

/* The sibling of opWaitMeshWarpVertex: the same ripple, but the texture coordinates are the untouched x / 640, y / 448 and the
 * shade is 0.8 + 0.2 * wave at 204 alpha.
 * measured: opt_lifetimes on, opWaitMeshShadeVertex 25 -> 0 edit instructions (the first x/y web is call-crossing, the later ones
 * are temporaries). */
#pragma push
#pragma opt_lifetimes on
// FUN_002716D0
void opWaitMeshShadeVertex(OpTitleMeshArgs* meshArgs)
{
    OpWaitWork* work;
    RwIm2DVertex* vertex;
    f32 reciprocalZ;
    f32 x;
    f32 y;
    f32 primaryClock;
    f32 secondaryClock;
    f32 dx;
    f32 dy;
    f32 centerX;
    f32 centerY;
    f32 theta;
    f32 radius;
    f32 wave;
    f32 warpedRadius;
    f32 warpAngle;
    f32 transformedX;
    f32 transformedY;
    f32 texU;
    f32 texV;
    f32 opacity;
    f32 intensity;
    u8 alpha;

    work = meshArgs->user;
    reciprocalZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    primaryClock = (f32)work->counters[8] / 180.0f;
    secondaryClock = (f32)work->counters[9] / 512.0f;
    x = 640.0f * meshArgs->u;
    y = 448.0f * meshArgs->v;
    centerX = 100.0f;
    centerY = 100.0f;
    dx = x - centerX;
    dy = y - centerY;
    theta = atan2f(dy, dx);
    radius = sqrtf(dx * dx + dy * dy);
    /* copy of opWaitMeshWarpVertex's warp; results unused in retail, the calls at 0x002717DC, 0x00271834 and 0x00271840 remain.
     * The dead `if` also splits the frontend flow graph, which keeps the final x below from being propagated into its store. */
    wave = 20.0f * opTitleSinf(3.1415927f * (2.0f * (0.05f + (-primaryClock + radius / 1200.0f))));
    if (wave > 0.0f)
        wave *= -1.0f;
    warpedRadius = radius + wave * (radius / 400.0f);
    warpAngle = theta + 0.01f * opTitleSinf(3.1415927f * (2.0f * (-secondaryClock + radius / 640.0f)));
    transformedX = 100.0f + warpedRadius * opTitleCosf(warpAngle);
    transformedY = 100.0f + warpedRadius * opTitleSinf(warpAngle);
    texU = x / 640.0f;
    texV = y / 448.0f;
    centerX = 0.0f;
    centerY = 0.0f;
    x = 640.0f * meshArgs->u;
    y = 448.0f * meshArgs->v;
    dx = x - centerX;
    dy = y - centerY;
    radius = sqrtf(dx * dx + dy * dy);
    wave = opTitleSinf(3.0f * ((f32)work->counters[9] / 30.0f) - radius / 100.0f);
    wave = opTitleSinf(3.1415927f * (2.0f * (radius / 1200.0f + theta / 6.2831855f + 0.2f * wave)));
    opacity = 0.8f + 0.2f * wave;

    vertex = &meshArgs->mesh->vertices[meshArgs->index];
    x = 640.0f * meshArgs->u;
    y = 448.0f * meshArgs->v;
    alpha = (u8)(204.0f * opacity * work->alpha);
    vertex->u.els.scrVertex.x = x;
    vertex->u.els.scrVertex.y = y;
    vertex->u.els.u = texU;
    vertex->u.els.v = texV;
    intensity = 255.0f * opacity;
    vertex->u.els.color.r = (u8)intensity;
    vertex->u.els.color.g = (u8)intensity;
    vertex->u.els.color.b = (u8)intensity;
    vertex->u.els.color.a = alpha;
    vertex->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertex->u.els.recipZ = reciprocalZ;
}
#pragma pop

// FUN_00271C10
void opWaitSkipIntro(void)
{
    OpWaitWork* work;

    K_ASSERT(sOpWait != NULL, 0xdb);
    work = sOpWait;
    K_ASSERT((work->flags & OPWAIT_TIMER_RUNNING) != 0, 0x7fe);
    K_ASSERT(work->mode == 0, 0x7ff);
    if (work->timer < 0xdc)
    {
        work->timer = 0xdc;
        work->counters[7] = 0xdc;
        work->flags &= ~OPWAIT_INTRO_SWEEP;
    }
}





















#include "rw/rwplcore.h"
#include "Main/Social/sfl_panel.h"
#include "include_asm.h"
#include "Main/Social/sfl_res.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "Main/Social/sfl_ground.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Social/sfl_ids.h"
typedef struct SflGroundRwObject
{
    u8 type;
    u8 subType;
    u8 flags;
    u8 privateFlags;
    void* parent;
} SflGroundRwObject;
typedef struct SflGroundRwObjectHasFrame
{
    SflGroundRwObject object;
} SflGroundRwObjectHasFrame;
typedef struct SflGroundRwCamera
{
    SflGroundRwObjectHasFrame object;
    u8 pad_08[0x78];
    f32 nearPlane;      /* 0x80 */
} SflGroundRwCamera;




typedef struct SflGroundVec2
{
    f32 x;
    f32 y;
} SflGroundVec2;

typedef struct SflGroundColor
{
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} SflGroundColor;
/* The screen vertex (0x40 bytes) is the RenderWare 2D vertex; a sprite is four of them. */
typedef RwIm2DVertex SflGroundVertex;

typedef struct SflGroundQuad
{
    SflGroundVertex vertex[4];
} SflGroundQuad;

typedef struct SflGroundBanner
{
    SflGroundQuad quad[2];
} SflGroundBanner;

typedef struct SflGroundParticle
{
    u32 flags;          /* 0x000 */
    u32 kind;           /* 0x004 */
    u8 pad_008[8];
    SflGroundQuad quad; /* 0x010 */
    s32 age;            /* 0x110 */
    s32 life;           /* 0x114 */
    SflGroundVec2 start;    /* 0x118 */
    SflGroundVec2 end;      /* 0x120 */
    u8 pad_128[8];
} SflGroundParticle;

typedef struct SflGroundRibbon
{
    u8 pad_00[0x10];
    SflGroundQuad quad[4];  /* 0x010 */
    f32 phase;          /* 0x410 */
    u32 counter;        /* 0x414 */
    u32 seed;           /* 0x418 */
    u8 pad_41c[4];
} SflGroundRibbon;

/* The Ground task work area (0x8780 bytes); the Bpe icon work follows it. */
typedef struct SflGroundWork
{
    u32 flags;                      /* 0x0000 */
    s32 timer;                      /* 0x0004 */
    s32 stage;                      /* 0x0008 */
    u32 mode;                       /* 0x000c */
    SflGroundQuad background;       /* 0x0010 */
    SflGroundBanner banner[6];      /* 0x0110 */
    SflGroundParticle particle[48]; /* 0x0d10 */
    SflGroundQuad flashA;           /* 0x4610 */
    SflGroundQuad flashB;           /* 0x4710 */
    SflGroundRibbon ribbon[7];      /* 0x4810 */
    SflGroundQuad strip[6];         /* 0x64f0 */
    s32 stripTimer;                 /* 0x6af0 */
    u8 pad_6af4[0x0c];
    SflGroundVertex grid[9 * 11];    /* 0x6b00 */
    u16 cellIndex[80 * 6];           /* 0x83c0 */
} SflGroundWork;
typedef char SflGroundWorkSize[(sizeof(SflGroundWork) == 0x8780) ? 1 : -1];

/* The Ground task owns this 0x8780-byte Social work area. */
static SflGroundWork* sSflGround; // puGpffffb624 / DAT_007ce314
/* 0x0023D7A0 onward is Panel: it switches to gSflPanelWork and sfl_panel.c asserts. */


typedef void (*SflGroundTickCallback)(void* owner);
typedef void (*SflGroundRenderQuadCallback)(void* vertices, u32 count,
                                             u32 group, u32 pass, u32 blend);

extern const u32 DAT_0096009c[];

void sflEffIconDestroy(void* work);
void sflEffIconDraw();
void sflEffIconInit(void* work);


/* Initialises the Shuffle Time background ('ground'): work block, grid indices, quads. */
// FUN_00239170 NONMATCHING
#ifdef NON_MATCHING
void sflGroundInit(void* memory)
{
    // Residual: nd 16/268 B; retail forms the second store base before the next vertex, not after.
    SflGroundWork* work;
    u16* indices;
    s32 col;
    s32 row;
    s32 index;
    s32 vertex;

    K_ASSERT(sSflGround == NULL, 0x90);
    work = (SflGroundWork*)memory;
    work->flags = 0;
    work->mode = SFL_GROUND_MODE_NONE;
    index = 0;
    vertex = 0;
    row = 0;
    indices = work->cellIndex;
    for (; row < 8; row++) {
        for (col = 0; col < 10; col++) {
            s32 nextVertex;
            indices[index] = (u16)vertex;
            nextVertex = vertex + 1;
            work->cellIndex[index + 1] = nextVertex;
            work->cellIndex[index + 2] = (u16)(vertex + 11);
            work->cellIndex[index + 3] = nextVertex;
            work->cellIndex[index + 4] = (u16)(vertex + 12);
            work->cellIndex[index + 5] = (u16)(vertex + 11);
            index += 6;
            vertex = nextVertex;
        }
        vertex++;
    }
    sflEffIconInit(work + 1);
    sSflGround = work;
}
#else
INCLUDE_ASM("Main/Social/sfl_ground", sflGroundInit);
#endif

void sflEffIconBuild(void* work);
void bpTexSetQuadColor(void* destination, const void* color);
void bpTexSetQuadRotated(void* destination, const void* center,
                   const void* direction, const void* size);
void bpTexSetQuadUvRect(void* destination, const f32* layout);
void sflGroundSetBannerColor();










// FUN_00239280
void sflGroundShutdown(void)
{
    K_ASSERT(sSflGround != NULL, 0x87);
    sflEffIconDestroy(sSflGround + 1);
    sSflGround = NULL;
}

extern f32 sqrtf(f32 value);
extern f32 opTitleSinf(f32 angle);
extern f32 opTitleCosf(f32 angle);
extern f32 func_0052ea18(f32 y, f32 x);
extern f32 sinf(f32 angle);
extern f32 cosf(f32 angle);
extern void bpTexSetQuadRect(void* destination, const f32* rect);
extern void sflGroundPlaceBanner(SflGroundBanner* banner, const SflGroundVec2* position,
                         const SflGroundVec2* direction, const SflGroundVec2* scale);
extern void sflEffIconSetColor(void* work, const SflGroundColor* color);
extern void sflEffIconUpdate(void* work);


/* measured: sflGroundUpdate nd 667 -> 0 (opt_loop_invariants alone 182, opt_lifetimes alone 643): the grid loop's
 * invariants (row * 11, the row's y and dy, the 610304.0f operand, 204.0f * backgroundFade, the frame angles) are
 * written inside the loop and hoisted, as retail has them. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Per-frame update of the animated background of the Shuffle Time screen. */
// FUN_002392D0
void sflGroundUpdate(void)
{
    SflGroundWork* work;
    SflGroundParticle* particle;
    SflGroundVertex* tile;
    SflGroundRibbon* ribbon;
    SflGroundVec2 center;
    SflGroundVec2 direction;
    SflGroundVec2 scale;
    SflGroundColor color;
    f32 rect[8]; /* the 8-float panel geometry of bp_tex.h (BpTexGeometry); retail reserves 0x20 bytes at sp+0xB0 */
    f32 fade;
    f32 zoom;
    f32 backgroundFade;
    f32 particleFade;
    f32 ribbonOpacity;
    f32 bannerPhase;
    f32 doublePhase;
    f32 normalPhase;
    f32 x;
    f32 phase;
    f32 angle;
    f32 dy;
    f32 y;
    f32 distance;
    f32 wave;
    f32 wave2;
    f32 alpha;
    s32 i;
    s32 j;
    s32 column;
    s32 row;
    f32 elapsedFrames;
    s32 active;
    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    kwlnGetMainCamera();
    particleFade = 0.0f;

    /* Entrance and exit each have their own frame limit and enable flag. */
    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS:
        if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
            if (work->timer < 20)
                work->timer++;
            else
                work->flags &= ~1;
        }
        break;
    case SFL_GROUND_MODE_FLASH:
        if ((work->flags & SFL_GROUND_FLAG_FLASH) != 0) {
            if (work->timer < 30)
                work->timer++;
            else
                work->flags &= ~4;
        }
        break;
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
        if ((work->flags & SFL_GROUND_FLAG_DOUBLE_UP) != 0) {
            if (work->timer < 30)
                work->timer++;
            else
                work->flags &= ~2;
        }
        work->stripTimer = work->stripTimer + 1;
        if (work->stripTimer > 80)
            work->flags &= ~8;
        if (work->stripTimer > 160)
            work->flags &= ~0x10;
        work->stripTimer = work->stripTimer % 240;
        break;
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        if ((work->flags & SFL_GROUND_FLAG_LAST_CHANCE) != 0) {
            if (work->timer < 30)
                work->timer++;
            else
                work->flags &= ~0x20;
        }
        work->stripTimer = work->stripTimer + 1;
        if (work->stripTimer > 80)
            work->flags &= ~8;
        if (work->stripTimer > 160)
            work->flags &= ~0x10;
        work->stripTimer = work->stripTimer % 240;
        break;
    default:
        break;
    }
    work->stage++;
    work->stage = work->stage % 180;
    elapsedFrames = (f32)work->stage;
    doublePhase = elapsedFrames / 90.0f;
    normalPhase = elapsedFrames / 180.0f;
    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS:
    case SFL_GROUND_MODE_FLASH:
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        switch (work->mode) {
        case SFL_GROUND_MODE_BANNERS:
            if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
                if (work->timer < 10) {
                    fade = 0.0f;
                } else {
                    fade = (f32)(work->timer - 10) / 10.0f;
                }
            } else {
                fade = 1.0f;
            }
            break;
        case SFL_GROUND_MODE_FLASH:
        case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
        case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
            fade = 1.0f;
            break;
        }
        backgroundFade = fade;
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        rect[2] = 640.0f;
        rect[3] = 448.0f;
        bpTexSetQuadRect(&work->background, rect);
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * fade);
        bpTexSetQuadColor(&work->background, &color);
        break;
    case SFL_GROUND_MODE_BACKDROP:
        backgroundFade = 1.0f;
        break;
    default:
        backgroundFade = 0.0f;
        break;
    }

    for (row = 0; row < 9; row++) {
        for (column = 0; column < 11; column++) {
            f32 dx;
            f32 radialX;
            f32 diagonal;
            tile = &work->grid[row * 11 + column];
            x = 640.0f * (f32)column / 10.0f;
            y = 448.0f * (f32)row / 8.0f;
            dy = 448.0f * (f32)row / 8.0f - 224.0f;
            tile->u.els.scrVertex.x = x;
            tile->u.els.scrVertex.y = y;
            tile->u.els.color.r = 255.0f;
            tile->u.els.color.g = 255.0f;
            tile->u.els.color.b = 255.0f;
            tile->u.els.color.a = (u8)(204.0f * backgroundFade);
            dx = x - 320.0f;
            rwSqrt(&distance, dx * dx + dy * dy);
            angle = func_0052ea18(dx, dy);
            rwSqrt(&diagonal, 640.0f * 640.0f + 448.0f * 448.0f);
            phase = distance / diagonal;
            wave = 90.0f + 90.0f * (-1.0f + opTitleSinf(3.1415927f * (2.0f * (0.8f * phase)) - 3.1415927f * (2.0f * doublePhase)));
            if (!(wave <= 0.0f)) {
                wave *= -1.0f;
            }
            /* wave is the radial offset, then the displaced radius, then the vertex's screen y (reused in place) */
            wave = 4.0f * (distance + wave) / 5.0f;
            wave2 = opTitleSinf(3.1415927f * (2.0f * (3.0f * phase)) - 3.1415927f * (2.0f * normalPhase));
            wave2 *= 3.1415927f * (2.0f * (12.0f * phase / 100.0f));
            angle += wave2;
            radialX = 320.0f + wave * opTitleSinf(angle);
            wave = 224.0f + wave * opTitleCosf(angle);
            tile->u.els.u = radialX / 640.0f;
            tile->u.els.v = wave / 448.0f;
        }
    }

    switch (work->mode) {
    case SFL_GROUND_MODE_FLASH:
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS: {
        rect[0] = 0.0f;
        rect[1] = 220.0f;
        rect[2] = 640.0f;
        rect[3] = 238.0f;
        bpTexSetQuadRect(&work->flashA, rect);
        switch (work->mode) {
        case SFL_GROUND_MODE_FLASH:
            if (work->timer < 30) {
                fade = (f32)work->timer / 30.0f;
            } else {
                fade = 1.0f;
            }
            break;
        case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
        case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
            fade = 1.0f;
            break;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)((20.0f * (255.0f * fade)) / 100.0f);
        bpTexSetQuadColor(&work->flashA, &color);
        break;
    }
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS: {
        f32 slide;
        switch (work->mode) {
        case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
        case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS: {
            s32 flashFrame = work->timer;
            if (flashFrame < 30) {
                /* slide is the entrance progress first, then the remaining offset (computed in place) */
                slide = (f32)flashFrame / 30.0f;
                slide = 40.0f * (1.0f - slide);
            } else {
                slide = 0.0f;
            }
            if (flashFrame < 30) {
                fade = (f32)flashFrame / 30.0f;
            } else {
                fade = 1.0f;
            }
            break;
        }
        default:
            slide = 0.0f;
            fade = slide;
            break;
        }
        rect[0] = 0.0f;
        rect[1] = 206.0f + slide;
        rect[2] = 640.0f;
        rect[3] = 252.16f;
        bpTexSetQuadRect(&work->flashB, rect);
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(102.0f * fade);
        bpTexSetQuadColor(&work->flashB, &color);
        break;
    }
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS: {
        if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
            s32 frame = work->timer;
            if (frame < 4) {
                fade = (f32)frame / 4.0f;
            } else if (frame < 10) {
                fade = 1.0f;
            } else {
                fade = 1.0f - (f32)(frame - 10) / 10.0f;
            }
            if (frame < 8) {
                /* zoom is the zoom progress first, then the scale (computed in place) */
                zoom = (f32)frame / 8.0f;
                zoom = 1.0f + (1.4f - 1.0f) * (1.0f - zoom);
            } else {
                zoom = 1.0f;
            }
        } else {
            fade = 0.0f;
            zoom = 1.0f;
        }
        center.x = 320.0f;
        center.y = 224.0f;
        direction.x = cosf((-10.0f * 3.1415927f / 180.0f));
        direction.y = sinf((-10.0f * 3.1415927f / 180.0f));
        scale.x = 1.0f;
        scale.y = 1.0f;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * fade);
        sflGroundPlaceBanner(&work->banner[4], &center, &direction, &scale);
        sflGroundSetBannerColor(&work->banner[4], &color);
        center.x = 320.0f;
        center.y = 224.0f;
        direction.x = cosf((-10.0f * 3.1415927f / 180.0f));
        direction.y = sinf((-10.0f * 3.1415927f / 180.0f));
        scale.x = zoom;
        scale.y = zoom;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * fade);
        sflGroundPlaceBanner(&work->banner[5], &center, &direction, &scale);
        sflGroundSetBannerColor(&work->banner[5], &color);

        bannerPhase = (f32)(work->timer % 40) / 40.0f;
        if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
            center.x = 320.0f + (bannerPhase * (600.0f * cosf((-10.0f * 3.1415927f / 180.0f)) - -600.0f * cosf((-10.0f * 3.1415927f / 180.0f))) +
                                -600.0f * cosf((-10.0f * 3.1415927f / 180.0f)));
            center.y = 30.0f + (bannerPhase * (600.0f * sinf((-10.0f * 3.1415927f / 180.0f)) - -600.0f * sinf((-10.0f * 3.1415927f / 180.0f))) +
                                -600.0f * sinf((-10.0f * 3.1415927f / 180.0f)));
        } else {
            center.x = 320.0f;
            center.y = 30.0f;
        }
        direction.x = cosf((-10.0f * 3.1415927f / 180.0f));
        direction.y = sinf((-10.0f * 3.1415927f / 180.0f));
        scale.x = 1.0f;
        scale.y = 1.0f;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(76.5f * fade);
        sflGroundPlaceBanner(&work->banner[0], &center, &direction, &scale);
        sflGroundSetBannerColor(&work->banner[0], &color);

        bannerPhase = (f32)((work->timer + 20) % 40) / 40.0f;
        if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
            center.x = 320.0f + (bannerPhase * (600.0f * cosf((-10.0f * 3.1415927f / 180.0f)) - -600.0f * cosf((-10.0f * 3.1415927f / 180.0f))) +
                                -600.0f * cosf((-10.0f * 3.1415927f / 180.0f)));
            center.y = 30.0f + (bannerPhase * (600.0f * sinf((-10.0f * 3.1415927f / 180.0f)) - -600.0f * sinf((-10.0f * 3.1415927f / 180.0f))) +
                                -600.0f * sinf((-10.0f * 3.1415927f / 180.0f)));
        } else {
            center.x = 320.0f;
            center.y = 30.0f;
        }
        direction.x = cosf((-10.0f * 3.1415927f / 180.0f));
        direction.y = sinf((-10.0f * 3.1415927f / 180.0f));
        scale.x = 1.0f;
        scale.y = 1.0f;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(76.5f * fade);
        sflGroundPlaceBanner(&work->banner[1], &center, &direction, &scale);
        sflGroundSetBannerColor(&work->banner[1], &color);

        bannerPhase = (f32)(work->timer % 40) / 40.0f;
        if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
            center.x = 320.0f + (bannerPhase * (-600.0f * cosf((-10.0f * 3.1415927f / 180.0f)) - 600.0f * cosf((-10.0f * 3.1415927f / 180.0f))) +
                                 600.0f * cosf((-10.0f * 3.1415927f / 180.0f)));
            center.y = 418.0f + (bannerPhase * (-600.0f * sinf((-10.0f * 3.1415927f / 180.0f)) - 600.0f * sinf((-10.0f * 3.1415927f / 180.0f))) +
                                 600.0f * sinf((-10.0f * 3.1415927f / 180.0f)));
        } else {
            center.x = 320.0f;
            center.y = 418.0f;
        }
        direction.x = cosf((-10.0f * 3.1415927f / 180.0f));
        direction.y = sinf((-10.0f * 3.1415927f / 180.0f));
        scale.x = 1.0f;
        scale.y = 1.0f;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(76.5f * fade);
        sflGroundPlaceBanner(&work->banner[2], &center, &direction, &scale);
        sflGroundSetBannerColor(&work->banner[2], &color);

        bannerPhase = (f32)((work->timer + 20) % 40) / 40.0f;
        if ((work->flags & SFL_GROUND_FLAG_BANNERS) != 0) {
            center.x = 320.0f + (bannerPhase * (-600.0f * cosf((-10.0f * 3.1415927f / 180.0f)) - 600.0f * cosf((-10.0f * 3.1415927f / 180.0f))) +
                                 600.0f * cosf((-10.0f * 3.1415927f / 180.0f)));
            center.y = 418.0f + (bannerPhase * (-600.0f * sinf((-10.0f * 3.1415927f / 180.0f)) - 600.0f * sinf((-10.0f * 3.1415927f / 180.0f))) +
                                 600.0f * sinf((-10.0f * 3.1415927f / 180.0f)));
        } else {
            center.x = 320.0f;
            center.y = 418.0f;
        }
        direction.x = cosf((-10.0f * 3.1415927f / 180.0f));
        direction.y = sinf((-10.0f * 3.1415927f / 180.0f));
        scale.x = 1.0f;
        scale.y = 1.0f;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(76.5f * fade);
        sflGroundPlaceBanner(&work->banner[3], &center, &direction, &scale);
        sflGroundSetBannerColor(&work->banner[3], &color);
        break;
    }
    }

    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS:
        particleFade = backgroundFade;
        break;
    case SFL_GROUND_MODE_FLASH:
        particleFade = 1.0f;
        break;
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        if (work->timer < 30) {
            particleFade = 1.0f - (f32)work->timer / 30.0f;
        } else {
            particleFade = 0.0f;
        }
        break;
    case SFL_GROUND_MODE_BACKDROP:
        particleFade = backgroundFade;
        break;

    }
    active = 0;
    for (i = 0; i < 48; i++) {
        const SflGroundParticle* current = &work->particle[i];
        if ((current->flags & SFL_PARTICLE_ACTIVE) != 0) {
            active++;
        }
    }
    if (active < 48) {
        s32 emptyCount = 48 - active;
        for (i = 0; i < emptyCount; i++) {
            u32 randomValue;

            for (j = 0; j < 48; j++) {
                particle = work->particle + j;
                if ((particle->flags & SFL_PARTICLE_ACTIVE) == 0) {
                    break;
                }
            }
            K_ASSERT(j < 48, 0x2e4);

            particle->flags |= SFL_PARTICLE_ACTIVE;
            particle->age = 0;
            randomValue = RpRandom();
            particle->life = randomValue % 0x3c + 0x78;
            randomValue = RpRandom();
            particle->kind = randomValue % 3;

            particle->start.x = 640.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
            particle->start.y = 448.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
            particle->end.x = 640.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
            particle->end.y = 448.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
        }
    }

    for (i = 0; i < 48; i++) {
        f32 progress;
        f32 deltaX;
        f32 deltaY;

        particle = &work->particle[i];
        if (~particle->flags & 1) {
            continue;
        }
        particle->age++;
        if (particle->life < particle->age) {
            particle->flags &= ~1;
            continue;
        }
        switch (particle->kind) {
        case 0:
            zoom = 1.3f;
            fade = 0.2f;
            break;
        case 1:
            zoom = 1.8f;
            fade = 0.2f;
            break;
        case 2:
            zoom = 1.2f;
            fade = 0.13333334f;
            break;
        }
        progress = (f32)particle->age / (f32)particle->life;
        if (progress < 0.2f) {
            alpha = progress / 0.2f;
        } else if (progress < 0.8f) {
            alpha = 1.0f;
        } else {
            alpha = 1.0f - (progress - 0.8f) / (1.0f - 0.8f);
        }
        scale.x = 63.0f * zoom;
        scale.y = 81.0f * zoom;
        deltaX = particle->end.x - particle->start.x;
        center.x = particle->start.x + progress * deltaX;
        deltaY = particle->end.y - particle->start.y;
        center.y = particle->start.y + progress * deltaY;
        direction.x = particle->end.x - particle->start.x;
        direction.y = particle->end.y - particle->start.y;
        bpTexSetQuadRotated(&particle->quad, &center, &direction, &scale);
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(alpha * (255.0f * particleFade * fade));
        bpTexSetQuadColor(&particle->quad, &color);
    }

    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS: {
        if (work->timer < 30) {
            ribbonOpacity = 1.0f - (f32)work->timer / 30.0f;
        } else {
            ribbonOpacity = 1.0f;
        }
        break;
    }
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS: {
        for (i = 0; i < 7; i++) {
            f32 waveFade;
            ribbon = &work->ribbon[i];
            ribbon->phase += 0.08f;
            if (!(ribbon->phase <= 1.0f)) {
                ribbon->phase -= 1.0f;
            }
            ribbon->counter++;
            ribbon->counter %= 4096;
            waveFade = 0.2f + 0.3f * ((1.0f + sinf(0.0f)) / 2.0f);
            scale.x = 76.5f;
            scale.y = 192.0f;
            center.x = 640.0f * (0.5f + (f32)i) / 7.0f;
            direction.x = 0.0f;
            direction.y = -0.1f;
            for (j = 0; j < 4; j++) {
                f32 ribbonPhase = (f32)j / 4.0f + ribbon->phase;
                if (!(ribbonPhase <= 1.0f)) {
                    ribbonPhase -= 1.0f;
                }
                if (i & 1) {
                    ribbonPhase = 1.0f - ribbonPhase;
                }
                center.y = -96.0f + 640.0f * ribbonPhase;
                bpTexSetQuadRotated(&ribbon->quad[j], &center, &direction, &scale);
                color.r = 255;
                color.g = 255;
                color.b = 255;
                color.a = (u8)(255.0f * ribbonOpacity * waveFade);
                bpTexSetQuadColor(&ribbon->quad[j], &color);
            }
        }
        break;
    }
    }

    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS: {
        f32 stripFade;
        f32 shift;

        shift = (f32)work->stripTimer / 240.0f;
        rect[0] = 1659.0f * (1.0f - shift) - 503.0f;
        rect[1] = 0.0f;
        rect[2] = 503.0f;
        rect[3] = 44.0f;
        bpTexSetQuadRect(&work->strip[0], rect);
        if (work->timer < 30) {
            stripFade = (f32)work->timer / 30.0f;
        } else {
            stripFade = 1.0f;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * stripFade);
        bpTexSetQuadColor(&work->strip[0], &color);

        shift = (f32)((work->stripTimer + 160) % 240) / 240.0f;
        rect[0] = 1659.0f * (1.0f - shift) - 503.0f;
        rect[1] = 0.0f;
        rect[2] = 503.0f;
        rect[3] = 44.0f;
        bpTexSetQuadRect(&work->strip[1], rect);
        if (work->timer < 30) {
            stripFade = (f32)work->timer / 30.0f;
        } else {
            stripFade = 1.0f;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * stripFade);
        bpTexSetQuadColor(&work->strip[1], &color);

        shift = (f32)((work->stripTimer + 80) % 240) / 240.0f;
        rect[0] = 1659.0f * (1.0f - shift) - 503.0f;
        rect[1] = 0.0f;
        rect[2] = 503.0f;
        rect[3] = 44.0f;
        bpTexSetQuadRect(&work->strip[2], rect);
        if (work->timer < 30) {
            stripFade = (f32)work->timer / 30.0f;
        } else {
            stripFade = 1.0f;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * stripFade);
        bpTexSetQuadColor(&work->strip[2], &color);

        shift = (f32)work->stripTimer / 240.0f;
        rect[0] = 1659.0f * shift - 503.0f;
        rect[1] = 404.0f;
        rect[2] = 503.0f;
        rect[3] = 44.0f;
        bpTexSetQuadRect(&work->strip[3], rect);
        if (work->timer < 30) {
            stripFade = (f32)work->timer / 30.0f;
        } else {
            stripFade = 1.0f;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * stripFade);
        bpTexSetQuadColor(&work->strip[3], &color);

        shift = (f32)((work->stripTimer + 160) % 240) / 240.0f;
        rect[0] = 1659.0f * shift - 503.0f;
        rect[1] = 404.0f;
        rect[2] = 503.0f;
        rect[3] = 44.0f;
        bpTexSetQuadRect(&work->strip[4], rect);
        if (work->timer < 30) {
            stripFade = (f32)work->timer / 30.0f;
        } else {
            stripFade = 1.0f;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * stripFade);
        bpTexSetQuadColor(&work->strip[4], &color);

        shift = (f32)((work->stripTimer + 80) % 240) / 240.0f;
        rect[0] = 1659.0f * shift - 503.0f;
        rect[1] = 404.0f;
        rect[2] = 503.0f;
        rect[3] = 44.0f;
        bpTexSetQuadRect(&work->strip[5], rect);
        if (work->timer < 30) {
            stripFade = (f32)work->timer / 30.0f;
        } else {
            stripFade = 1.0f;
        }
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = (u8)(255.0f * stripFade);
        bpTexSetQuadColor(&work->strip[5], &color);
        break;
    }
    }

    /* The adjoining Bpe icon work uses only the background fade. */
    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = (u8)(128.0f * backgroundFade);
    sflEffIconSetColor(work + 1, &color);
    sflEffIconUpdate(work + 1);
}
#pragma pop

/* Draws the Ground screen: the wave grid, banners, particles, ribbons, flash bars and strips. */
// FUN_0023B990
void sflGroundDraw(void)
{
    s32 j;
    SflGroundWork* work;
    SflGroundParticle* particle;
    SflGroundRibbon* ribbon;
    SflGroundVertex* quad;
    s32 i;
    s32 k;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    RwRenderStateSet(rwRENDERSTATECULLMODE, 2);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS:
    case SFL_GROUND_MODE_FLASH:
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
    case SFL_GROUND_MODE_BACKDROP:
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetGroundRaster(0));
        RwIm2DRenderTriangle(work->background.vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->background.vertex, 4, 0, 2, 3);
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, work->grid, 99, work->cellIndex, 480);
        break;
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS:
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 3);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 4);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 6);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 1);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 5);
        for (k = 0; k < 6; k++) {
            sflGroundDrawBanner(&work->banner[k]);
        }
        break;
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_BANNERS:
    case SFL_GROUND_MODE_FLASH:
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
    case SFL_GROUND_MODE_BACKDROP:
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetGroundRaster(2));
        for (i = 0; i < 48; i++) {
            particle = &work->particle[i];
            if ((~particle->flags & 1) == 0) {
                switch (particle->kind) {
                case 0:
                case 2:
                    RpSkyRenderStateSet(3, (void*)0x717fb);
                    RpSkyRenderStateSet(2, (void*)0x44);
                    break;
                case 1:
                    RpSkyRenderStateSet(3, (void*)0x71801);
                    RpSkyRenderStateSet(2, (void*)0x48);
                    break;
                }
                RwIm2DRenderTriangle(particle->quad.vertex, 4, 0, 1, 2);
                RwIm2DRenderTriangle(particle->quad.vertex, 4, 0, 2, 3);
            }
        }
        break;
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetEffectRaster(4));
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        for (i = 0; i < 7; i++) {
            ribbon = &work->ribbon[i];
            for (j = 0; j < 4; j++) {
                quad = ribbon->quad[j].vertex;
                RwIm2DRenderTriangle(quad, 4, 0, 1, 2);
                RwIm2DRenderTriangle(quad, 4, 0, 2, 3);
            }
        }
        break;
    }
    sflEffIconDraw(work + 1);
    switch (work->mode) {
    case SFL_GROUND_MODE_FLASH:
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetBaseRaster(3));
        RwIm2DRenderTriangle(work->flashA.vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->flashA.vertex, 4, 0, 2, 3);
        break;
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetEffectRaster(5));
        RwIm2DRenderTriangle(work->flashB.vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->flashB.vertex, 4, 0, 2, 3);
        break;
    }
    switch (work->mode) {
    case SFL_GROUND_MODE_DOUBLE_UP_RIBBONS:
    case SFL_GROUND_MODE_LAST_CHANCE_RIBBONS:
        RpSkyRenderStateSet(3, (void*)0x71801);
        RpSkyRenderStateSet(2, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sflResGetEffectRaster(3));
        RwIm2DRenderTriangle(work->strip[0].vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->strip[0].vertex, 4, 0, 2, 3);
        if ((~work->flags & 8) != 0) {
            RwIm2DRenderTriangle(work->strip[1].vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->strip[1].vertex, 4, 0, 2, 3);
        }
        if ((~work->flags & 0x10) != 0) {
            RwIm2DRenderTriangle(work->strip[2].vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->strip[2].vertex, 4, 0, 2, 3);
        }
        RwIm2DRenderTriangle(work->strip[3].vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->strip[3].vertex, 4, 0, 2, 3);
        if ((~work->flags & 8) != 0) {
            RwIm2DRenderTriangle(work->strip[4].vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->strip[4].vertex, 4, 0, 2, 3);
        }
        if ((~work->flags & 0x10) != 0) {
            RwIm2DRenderTriangle(work->strip[5].vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->strip[5].vertex, 4, 0, 2, 3);
        }
        break;
    }
}

// FUN_0023C280
void sflGroundStartBanners(void)
{
    SflGroundWork* work;
    s32 i;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    K_ASSERT((~work->flags & 1) != 0, 0x4f2);
    for (i = 0; i < 6; i++) {
        sflGroundInitBanner(&work->banner[i]);
    }
    sflGroundInitParticles();
    sflGroundInitBackground();
    work->mode = SFL_GROUND_MODE_BANNERS;
    work->timer = 0;
    work->stage = 0;
    work->flags |= SFL_GROUND_FLAG_BANNERS;
}

// FUN_0023C350
u32 sflGroundIsBannerPhaseActive(void)
{
    K_ASSERT(sSflGround != NULL, 0x87);
    return sSflGround->flags & SFL_GROUND_FLAG_BANNERS;
}

/* Removing this loses sflGroundInitBanner (MATCH nd0 -> MISMATCH nd34) - measured W161. */
#pragma opt_loop_invariants on
/* Initialises one banner (two quads from ground raster 1). */
// FUN_0023C3A0
void sflGroundInitBanner(SflGroundBanner* banner)
{
    RwRaster* viewport;
    f32 cameraScale;
    f32 width;
    f32 height;
    f32 invWidth;
    f32 rect[4];
    SflGroundQuad* quad;
    s32 i;
    s32 j;

    cameraScale = 1.0f / kwlnGetMainCamera()->nearPlane;
    viewport = sflResGetGroundRaster(1);
    width = (f32)viewport->width;
    height = (f32)viewport->height;
    invWidth = 1.0f / width;
    rect[0] = invWidth;
    rect[1] = 1.0f / height;
    rect[2] = 253.0f / width;
    rect[3] = 51.0f / height;
    bpTexSetQuadUvRect(&banner->quad[0], rect);
    rect[0] = invWidth;
    rect[1] = 52.0f / height;
    rect[2] = 182.0f / width;
    rect[3] = 75.0f / height;
    bpTexSetQuadUvRect(&banner->quad[1], rect);
    for (i = 0; i < 2; i++) {
        j = 0;
        quad = &banner->quad[i];
        while (j < 4) {
            quad->vertex[j].u.els.scrVertex.z = rwGlobals.device.zBufferNear;
            quad->vertex[j].u.els.recipZ = cameraScale;
            j++;
        }
    }
}
#pragma opt_loop_invariants off

extern f32 sqrtf(f32 value);
extern f32 sinf(f32 angle);
extern f32 cosf(f32 angle);
extern void bpTexSetQuadCorners(void* destination, const f32* layout);

/* Measured: lose lifetimes nd 0 -> 65, loop invariants nd 0 -> 307.
 * Keep the original vertex passes and the two trig expressions per point. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Places and rotates a banner at a position along a direction with a scale. */
// FUN_0023C520
void sflGroundPlaceBanner(SflGroundBanner* banner, const SflGroundVec2* position,
                   const SflGroundVec2* direction, const SflGroundVec2* scale)
{
    /* The two quads use the retail 64-byte template at 0068e7c0. */
    SflGroundVec2 vertices[2][4] = {
        {{0.0f, 0.0f}, {253.0f, 0.0f}, {253.0f, 51.0f}, {0.0f, 51.0f}},
        {{251.0f, -15.0f}, {433.0f, -15.0f}, {433.0f, 60.0f}, {251.0f, 60.0f}},
    };
    s32 layer;
    s32 vertex;
    f32 dy = direction->y;
    f32 dx = direction->x;
    f32 length = sqrtf(dx * dx + dy * dy);
    f32 angle = func_0052ea18(dx / length, -(dy / length)) - 1.5707964f;

    for (layer = 0; layer < 2; layer++) {
        for (vertex = 0; vertex < 4; vertex++) {
            SflGroundVec2* point = &vertices[layer][vertex];
            point->x -= 216.5f;
            point->y -= 25.5f;
        }
    }
    for (layer = 0; layer < 2; layer++) {
        for (vertex = 0; vertex < 4; vertex++) {
            SflGroundVec2* point = &vertices[layer][vertex];
            f32 sx = 1.4f * scale->x;
            point->x *= sx;
            {
                f32 sy = 1.4f * scale->y;
                point->y *= sy;
            }
        }
    }
    for (layer = 0; layer < 2; layer++) {
        for (vertex = 0; vertex < 4; vertex++) {
            SflGroundVec2* point = &vertices[layer][vertex];
            f32* pointY = &point->y;
            f32 x;
            f32 y;
            x = point->x * cosf(angle) - *pointY * sinf(angle);
            y = point->x * sinf(angle) + *pointY * cosf(angle);
            point->x = x;
            *pointY = y;
        }
    }
    for (layer = 0; layer < 2; layer++) {
        for (vertex = 0; vertex < 4; vertex++) {
            SflGroundVec2* point = &vertices[layer][vertex];
            point->x += position->x;
            point->y += position->y;
        }
    }
    for (layer = 0; layer < 2; layer++) {
        bpTexSetQuadCorners(&banner->quad[layer], &vertices[layer][0].x);
    }
}
#pragma pop

// FUN_0023C850
void sflGroundSetBannerColor(SflGroundBanner* banner, const SflGroundColor* color)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        bpTexSetQuadColor(&banner->quad[i], color);
    }
}

/* Removing this loses sflGroundDrawBanner (MATCH nd0 -> MISMATCH nd228), newly over-window 336/336 -> 352/336 - measured W161. */
#pragma optimization_level 1
// FUN_0023C8C0
void sflGroundDrawBanner(SflGroundBanner* banner)
{
    RwRenderStateSetFunc* setState;
    const u32* drawTable;

    setState = &rwGlobals.device.setRenderState;
    (*setState)(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
    (*setState)(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
    (*setState)(rwRENDERSTATEZWRITEENABLE, NULL);
    (*setState)(rwRENDERSTATEZTESTENABLE, NULL);
    RpSkyRenderStateSet(3, (void*)0x71801);
    RpSkyRenderStateSet(2, (void*)0x48);
    (*setState)(rwRENDERSTATETEXTURERASTER, sflResGetGroundRaster(1));
    drawTable = DAT_0096009c;
    ((SflGroundRenderQuadCallback)(void*)drawTable[0])(&banner->quad[0], 4, 0, 1, 2);
    ((SflGroundRenderQuadCallback)(void*)drawTable[0])(&banner->quad[0], 4, 0, 2, 3);
    ((SflGroundRenderQuadCallback)(void*)drawTable[0])(&banner->quad[1], 4, 0, 1, 2);
    ((SflGroundRenderQuadCallback)(void*)drawTable[0])(&banner->quad[1], 4, 0, 2, 3);
}
#pragma optimization_level 2

/* Keep the strip base live across each texture-coordinate update (nd 90 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Starts ribbon / strip effect A of the background (mode 3). */
// FUN_0023CA10
void sflGroundStartDoubleUpRibbons(void)
{
    SflGroundWork* work;
    const RwRaster* raster;
    f32 cameraScale;
    f32 width;
    f32 height;
    f32 rect[4];
    s32 ribbonIndex;
    s32 quadIndex;
    s32 stripIndex;
    SflGroundRibbon* ribbon;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    cameraScale = 1.0f / kwlnGetMainCamera()->nearPlane;
    raster = sflResGetEffectRaster(5);
    width = (f32)raster->width;
    height = (f32)raster->height;
    rect[0] = 0.0f / width;
    rect[1] = 0.0f / height;
    rect[2] = width / width;
    rect[3] = height / height;
    bpTexSetQuadUvRect(&work->flashB, rect);
    raster = sflResGetEffectRaster(4);
    width = (f32)raster->width;
    height = (f32)raster->height;
    rect[0] = 1.0f / width;
    rect[1] = 0.0f / height;
    rect[2] = 51.0f / width;
    rect[3] = 128.0f / height;
    for (ribbonIndex = 0; ribbonIndex < 7; ribbonIndex++) {
        ribbon = &work->ribbon[ribbonIndex];
        for (quadIndex = 0; quadIndex < 4; quadIndex++) {
            bpTexSetQuadUvRect(&ribbon->quad[quadIndex], rect);
        }
    }
    for (quadIndex = 0; quadIndex < 7; quadIndex++) {
        ribbon = &work->ribbon[quadIndex];
        ribbon->phase = (f32)(RpRandom() & 0xfff) / 4095.0f;
        ribbon->seed = RpRandom();
        ribbon->counter = 0;
    }
    raster = sflResGetEffectRaster(3);
    width = (f32)raster->width;
    height = (f32)raster->height;
    rect[0] = 1.0f / width;
    rect[1] = 2.0f / height;
    rect[2] = 503.0f / width;
    rect[3] = 44.0f / height;
    for (stripIndex = 0; stripIndex < 6; stripIndex++) {
        bpTexSetQuadUvRect(&work->strip[stripIndex], rect);
        work->strip[stripIndex].vertex[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
        work->strip[stripIndex].vertex[0].u.els.recipZ = cameraScale;
    }
    work->timer = 0;
    work->stripTimer = 0x78;
    work->flags |= SFL_GROUND_FLAG_HIDE_STRIPS_1_4;
    work->flags |= SFL_GROUND_FLAG_HIDE_STRIPS_2_5;
    work->flags |= SFL_GROUND_FLAG_DOUBLE_UP;
    work->mode = SFL_GROUND_MODE_DOUBLE_UP_RIBBONS;
}
#pragma pop

// FUN_0023CD50
u32 sflGroundIsDoubleUpRibbonsActive(void)
{
    K_ASSERT(sSflGround != NULL, 0x87);
    return sSflGround->flags & SFL_GROUND_FLAG_DOUBLE_UP;
}

/* Keep the strip base live across each texture-coordinate update (nd 90 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Starts ribbon / strip effect B of the background (mode 4). */
// FUN_0023CDA0
void sflGroundStartLastChanceRibbons(void)
{
    SflGroundWork* work;
    const RwRaster* raster;
    f32 cameraScale;
    f32 width;
    f32 height;
    f32 rect[4];
    s32 ribbonIndex;
    s32 quadIndex;
    s32 stripIndex;
    SflGroundRibbon* ribbon;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    cameraScale = 1.0f / kwlnGetMainCamera()->nearPlane;
    raster = sflResGetEffectRaster(5);
    width = (f32)raster->width;
    height = (f32)raster->height;
    rect[0] = 0.0f / width;
    rect[1] = 0.0f / height;
    rect[2] = width / width;
    rect[3] = height / height;
    bpTexSetQuadUvRect(&work->flashB, rect);
    raster = sflResGetEffectRaster(4);
    width = (f32)raster->width;
    height = (f32)raster->height;
    rect[0] = 1.0f / width;
    rect[1] = 0.0f / height;
    rect[2] = 51.0f / width;
    rect[3] = 128.0f / height;
    for (ribbonIndex = 0; ribbonIndex < 7; ribbonIndex++) {
        ribbon = &work->ribbon[ribbonIndex];
        for (quadIndex = 0; quadIndex < 4; quadIndex++) {
            bpTexSetQuadUvRect(&ribbon->quad[quadIndex], rect);
        }
    }
    for (quadIndex = 0; quadIndex < 7; quadIndex++) {
        ribbon = &work->ribbon[quadIndex];
        ribbon->phase = (f32)(RpRandom() & 0xfff) / 4095.0f;
        ribbon->seed = RpRandom();
        ribbon->counter = 0;
    }
    raster = sflResGetEffectRaster(3);
    width = (f32)raster->width;
    height = (f32)raster->height;
    rect[0] = 1.0f / width;
    rect[1] = 47.0f / height;
    rect[2] = 511.0f / width;
    rect[3] = 44.0f / height;
    for (stripIndex = 0; stripIndex < 6; stripIndex++) {
        bpTexSetQuadUvRect(&work->strip[stripIndex], rect);
        work->strip[stripIndex].vertex[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
        work->strip[stripIndex].vertex[0].u.els.recipZ = cameraScale;
    }
    work->timer = 0;
    work->stripTimer = 0x78;
    work->flags |= SFL_GROUND_FLAG_HIDE_STRIPS_1_4;
    work->flags |= SFL_GROUND_FLAG_HIDE_STRIPS_2_5;
    work->flags |= SFL_GROUND_FLAG_LAST_CHANCE;
    work->mode = SFL_GROUND_MODE_LAST_CHANCE_RIBBONS;
}
#pragma pop

// FUN_0023D0E0
u32 sflGroundIsLastChanceRibbonsActive(void)
{
    K_ASSERT(sSflGround != NULL, 0x87);
    return sSflGround->flags & SFL_GROUND_FLAG_LAST_CHANCE;
}

// FUN_0023D130
void sflGroundStartFlash(void)
{
    SflGroundWork* work;
    RwRaster* viewport;
    f32 width;
    f32 height;
    f32 rect[4];

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    viewport = sflResGetBaseRaster(SFL_BASE_RASTER_FLASH);
    width = (f32)viewport->width;
    height = (f32)viewport->height;
    rect[0] = 0.0f / width;
    rect[1] = 0.0f / height;
    rect[2] = width / width;
    rect[3] = height / height;
    bpTexSetQuadUvRect(&work->flashA, rect);
    sflEffIconBuild(&work[1]);
    work->timer = 0;
    work->flags |= SFL_GROUND_FLAG_FLASH;
    work->mode = SFL_GROUND_MODE_FLASH;
}
// FUN_0023D1F0
u32 sflGroundIsFlashActive(void)
{
    K_ASSERT(sSflGround != NULL, 0x87);
    return sSflGround->flags & SFL_GROUND_FLAG_FLASH;
}

// Provisional name: runev2p-bab (FORCED reachability only): patched to ret all 29 shots are identical (called at flip 2523 when the room appears)
// FUN_0023D240
void sflGroundStartBackdrop(void)
{
    SflGroundWork* work;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    sflGroundInitParticles();
    sflGroundInitBackground();
    work->stage = 0;
    work->mode = SFL_GROUND_MODE_BACKDROP;
}

/* Initialises the 48 background particles with random lifetimes, kinds and paths. */
// FUN_0023D2A0
void sflGroundInitParticles(void)
{
    SflGroundWork* work;
    RwRaster* viewport;
    f32 width;
    f32 height;
    f32 rect0;
    f32 rect1;
    f32 rect2;
    f32 rect3;
    f32 rect[4];
    s32 i;
    s32 j;
    SflGroundParticle* particle;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    viewport = sflResGetGroundRaster(SFL_GROUND_RASTER_CURSOR_PARTICLES);
    width = (f32)viewport->width;
    height = (f32)viewport->height;
    i = 0;
    rect0 = 0.0f / width;
    rect1 = 1.0f / height;
    rect2 = 63.0f / width;
    rect3 = 81.0f / height;
    for (; i < 48; i++) {
        particle = &work->particle[i];
        particle->flags = 0;
        rect[0] = rect0;
        rect[1] = rect1;
        rect[2] = rect2;
        rect[3] = rect3;
        bpTexSetQuadUvRect(&particle->quad, rect);
    }
    for (j = 0; j < 48; j++) {
        particle = &work->particle[j];
        particle->flags |= SFL_PARTICLE_ACTIVE;
        particle->life = 0x78 + RpRandom() % 0x3c;
        particle->kind = RpRandom() % 3;
        particle->start.x = -20.0f + 680.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
        particle->start.y = -20.0f + 488.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
        particle->end.x = 640.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
        particle->end.y = 448.0f * (f32)(RpRandom() & 0xfff) / 4095.0f;
        particle->age = RpRandom() % particle->life;
    }
}
/* Measured: keep the grid row index and device base across the vertex loop (nd 100 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Initialises the background quad and the 9 x 11 vertex grid (white). */
// FUN_0023D650
void sflGroundInitBackground(void)
{
    SflGroundWork* work;
    RwRaster* viewport;
    f32 cameraScale;
    f32 width;
    f32 height;
    f32 rect[4];
    s32 column;
    f32 white;
    s32 row;

    K_ASSERT(sSflGround != NULL, 0x87);
    work = sSflGround;
    cameraScale = 1.0f / kwlnGetMainCamera()->nearPlane;
    viewport = sflResGetGroundRaster(0);
    width = (f32)viewport->width;
    height = (f32)viewport->height;
    rect[0] = 1.0f / width;
    rect[1] = 1.0f / height;
    rect[2] = (width - 2.0f) / width;
    rect[3] = (height - 2.0f) / height;
    bpTexSetQuadUvRect(&work->background, rect);
    white = 255.0f;
    row = 0;
    for (; row < 9; row++) {
        for (column = 0; column < 11; column++) {
            SflGroundVertex* vertex;

            vertex = &work->grid[column + row * 11];
            vertex->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
            vertex->u.els.recipZ = cameraScale;
            vertex->u.els.color.r = white;
            vertex->u.els.color.g = white;
            vertex->u.els.color.b = white;
            vertex->u.els.color.a = white;
        }
    }
}
#pragma pop
#pragma opt_loop_invariants reset
#pragma opt_loop_invariants reset



/* This owner begins at 0x0023D7A0; 0x0023F480 switches to bi_main.c/DAT_007CE31C. */







 

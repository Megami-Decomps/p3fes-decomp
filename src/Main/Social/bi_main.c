#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/btlTargetGeometry.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "rw/rwcore.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Social/bi_main.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "Battle/btlUnit.h"



/* bi_main.c owns 16 battle-information slots, each 0xF50 bytes. */
typedef struct BiMainWork BiMainWork;
static BiMainWork* sBiMain; // DAT_007CE31C / GP -0x49D4
/* 0x00242C40 switches to bpc_main.c and its gBpcWork work pointer. */


/* One battle-information slot (sizeof(BiSlot) bytes). */
typedef struct BiGlyph
{
    RwIm2DVertex vertices[4];
} BiGlyph;

typedef struct BiSlot
{
    u32 flags;                  /* 0x000 */
    u32 mode;                   /* 0x004 */
    u8 pad_008[8];
    BiGlyph glyphs[3];          /* 0x010 */
    s32 age;                    /* 0x310 */
    u32 unitId;                 /* 0x314 */
    u8 pad_318[8];
    BiGlyph firstDigits[5];     /* 0x320 */
    u32 firstValue;             /* 0x820 */
    u32 firstLength;            /* 0x824 */
    u8 pad_828[8];
    BiGlyph secondDigits[5];    /* 0x830 */
    u32 secondValue;            /* 0xd30 */
    u32 secondLength;           /* 0xd34 */
    u8 pad_d38[8];
    BiGlyph effects[2];         /* 0xd40 */
    s32 rightValue;             /* 0xf40 */
    s32 leftValue;              /* 0xf44 */
    u8 pad_f48[8];
} BiSlot;

typedef char BiSlotSizeCheck[(sizeof(BiSlot) == 0xf50) ? 1 : -1];

typedef struct BiMainWork
{
    BiSlot slots[16];
} BiMainWork;

/* Slot header: +0 flags, +4 display mode, +0x310 age, +0x314 unit id. */
enum
{
    BI_SLOT_ACTIVE = 1,
    BI_SLOT_INITIALIZED = 2,
    BI_SLOT_GLYPH_OVERLAY = 4, /* Provisional name: the overlay role is read from the two extra glyph quads drawn for modes 0 and 1; atlas frames 0x0a/0x12 are not identified */
    BI_SLOT_HIDDEN = 8,
    BI_SLOT_READY = 0x10,
    BI_SLOT_RANGE = 0x20,
    BI_SLOT_TEXT_0 = 0x40,
    BI_SLOT_TEXT_1 = 0x80,
    BI_SLOT_NUMERIC_0 = 0x100,
    BI_SLOT_NUMERIC_1 = 0x200
};

void btlUnitGetHudAnchor(BtlUnit* unit, RwV3d* position);
f32 cosf(f32 angle);
f32 sinf(f32 angle);
int sprintf(char*, const char*, ...);
u32 strlen(const char*);
void biSetDigitFrames(BiGlyph* glyphs, s32 capacity, s32 value);
f32 biGetNumberWidth(s32 value);







void biSetDigitFrame(BiGlyph* glyph, s32 digit);



/* Removing this loses biMainInit (MATCH nd0 -> MISMATCH nd15) - measured W161. */
#pragma optimization_level 1


#include "Utils.h"
#include "Battle/battle.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "rw/rwplcore.h"
#include "Battle/btlEffect.h"

typedef unsigned int uint;
typedef unsigned short ushort;
typedef unsigned int ulong;

// Typed aliases preserve the established ABI of unrelated callers.




/* High-gap entry points; declarations keep cross-calls typed under MWCC. */


/* At level 2, loop-invariant motion hoists the slot size as retail does (nd 15 -> 0). */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0023F480
void biMainInit(BiMainWork* work)
{
    s32 i;

    K_ASSERT(sBiMain == NULL, 0x92);
    for (i = 0; i < (s32)(ARRAY_SIZE(work->slots)); i++) {
        work->slots[i].flags = 0;
    }
    sBiMain = work;
}
#pragma pop
#pragma optimization_level 2

// FUN_0023F500
void biMainShutdown(void)
{
    K_ASSERT(sBiMain != NULL, 0x8a);
    sBiMain = NULL;
}

#pragma push
/* measured: opt_loop_invariants on, biMainUpdate nd 723 -> 22 (the corner-loop constants are hoisted) */
#pragma opt_loop_invariants on
/* Battle-information panel draw: slot ticking, then per-mode sprites (0/1 base + two overlays, 3 single sprite, 2 three-stage sequence) and the two digit rows. */
// FUN_0023F540
void biMainUpdate(void)
{
    // measured: opt_loop_invariants on (file-level push above) 723 -> 22 edit instructions, 22 -> 0 with the in-place slide-in distance (`travel` holds the progress, then the distance: the quotient is the variable's first value, so 50.0f loads before 1.0f as retail has it); the corner loops use `a += c` (variable-first add.s, `a = a + c` emits constant-first); each corner loop has its own block-scoped counter (one shared counter costs 56 edit instructions per loop); declaration order of atlas, holdEnd, j, digit and of the f32 pairs (slideX/travel before digitAlpha/digitDrop, x and y last) is the colouring order, found with tools/ra_want.py.
    u8 color[4];
    RwV2d screen;
    RwV3d anchor;
    BpTexGeometry geometry;
    const BpTexFrameData* frame;
    BiGlyph* spriteGlyphs;
    BiGlyph* secondGlyph;
    BiGlyph* firstGlyph;
    BiMainWork* work;
    f32 slideY;
    BiSlot* slot;
    BtlUnit* unit;
    BiGlyph* glyphs;
    f32 alpha;
    f32 quadW;
    f32 quadH;
    f32 slideX;
    f32 travel;
    f32 digitAlpha;
    f32 digitDrop;
    f32 yShift;
    f32 flashAlpha;
    f32 scale0;
    f32 scale1;
    f32 x;
    f32 y;
    s32 stage;
    s32 elapsed;
    s32 i;
    void* atlas;
    s32 holdEnd;
    s32 j;
    s32 digit;
    s32 fadeEnd;

    K_ASSERT(sBiMain != NULL, 0x8a);
    work = sBiMain;
    atlas = bpResGetTexture(1);
    for (i = 0; i < 16; i++) {
        slot = &work->slots[i];
        if ((~slot->flags & BI_SLOT_ACTIVE) == 0) {
            unit = btlUnitFindFromId(slot->unitId);
            if (slot->age < 0x32) {
                slot->age++;
            }
            if ((slot->age == 0x32) || (unit == NULL)) {
                slot->flags &= ~BI_SLOT_INITIALIZED;
                slot->flags &= ~BI_SLOT_ACTIVE;
            }
        }
    }
    for (j = 0; j < 16; j++) {
        slot = &work->slots[j];
        if ((~slot->flags & BI_SLOT_ACTIVE) == 0) {
            unit = btlUnitFindFromId(slot->unitId);
            btlUnitGetHudAnchor(unit, &anchor);
            if ((btlTargetFindInRange(&anchor, &screen) != 0) && (unit->cols[1].a != 0)) {
                slot->flags &= ~BI_SLOT_HIDDEN;
            } else {
                slot->flags |= BI_SLOT_HIDDEN;
            }
            geometry[0] = screen.x - 1.0f;
            geometry[1] = screen.y - 100.0f;
            geometry[2] = 2.0f;
            geometry[3] = 200.0f;
            bpTexSetQuadRect(slot->effects[0].vertices, geometry);
            geometry[0] = screen.x - 100.0f;
            geometry[1] = screen.y - 1.0f;
            geometry[2] = 200.0f;
            geometry[3] = 2.0f;
            bpTexSetQuadRect(slot->effects[1].vertices, geometry);
            if (slot->flags & BI_SLOT_READY) {
                switch (slot->mode) {
                case 0:
                    glyphs = slot->glyphs;
                    x = 9.0f + (screen.x - 110.0f);
                    y = ((screen.y - 60.0f) - 7.0f) - 14.0f;
                    frame = bpTexGetFrame(atlas, 0xB);
                    geometry[0] = 53.0f + x;
                    geometry[1] = 51.0f + y;
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    bpTexSetQuadRect(glyphs->vertices, geometry);
                    if (slot->age < 0) {
                        alpha = 0.0f;
                    } else if (slot->age < 3) {
                        alpha = (f32) slot->age / 3.0f;
                    } else if (slot->age < 0x1E) {
                        alpha = 1.0f;
                    } else if (slot->age < 0x22) {
                        alpha = 1.0f - ((f32) (slot->age - 0x22) / 4.0f);
                    } else {
                        alpha = 0.0f;
                    }
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                    color[3] = (u8)(255.0f * alpha);
                    bpTexSetQuadColor(glyphs->vertices, color);
                    if (slot->flags & BI_SLOT_GLYPH_OVERLAY) {
                        frame = bpTexGetFrame(atlas, 0xA);
                        if (slot->age < 0) {
                            scale0 = 1.0f;
                        } else if (slot->age < 0xC) {
                        f32 t = (f32)slot->age / 12.0f;
                        f32 amplitude = 1.0f; /* measured: a literal `1.0f * t` folds to t and drops the multiply retail keeps */
                        f32 drag = amplitude * t;

                        scale0 = 2.0f * t - t * drag;
                        } else {
                            scale0 = 1.0f;
                        }
                        geometry[0] = 0.0f;
                        geometry[1] = 0.0f;
                        quadW = (f32) frame->width;
                        geometry[2] = quadW;
                        geometry[3] = 0.0f;
                        geometry[4] = quadW;
                        quadH = (f32) frame->height;
                        geometry[5] = quadH;
                        geometry[6] = 0.0f;
                        geometry[7] = quadH;
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] -= 75.0f;
                                geometry[corner * 2 + 1] -= 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] *= scale0;
                                geometry[corner * 2 + 1] *= scale0;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += 75.0f;
                                geometry[corner * 2 + 1] += 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += (75.0f + x);
                                geometry[corner * 2 + 1] += (29.0f + y);
                            }
                        }
                        bpTexSetQuadCorners(glyphs[1].vertices, geometry);
                        if (slot->age < 0) {
                            alpha = 0.0f;
                        } else if (slot->age < 8) {
                            alpha = (f32) slot->age / 8.0f;
                        } else if (slot->age < 0x1E) {
                            alpha = 1.0f;
                        } else if (slot->age < 0x22) {
                            alpha = 1.0f - ((f32) (slot->age - 0x22) / 4.0f);
                        } else {
                            alpha = 0.0f;
                        }
                        color[0] = 0xFF;
                        color[1] = 0xFF;
                        color[2] = 0xFF;
                        color[3] = (u8)(255.0f * alpha);
                        bpTexSetQuadColor(glyphs[1].vertices, color);
                    }
                    if (slot->flags & BI_SLOT_GLYPH_OVERLAY) {
                        frame = bpTexGetFrame(atlas, 0xA);
                        if (slot->age < 0) {
                            scale0 = 1.0f;
                        } else if (slot->age < 8) {
                            scale0 = 2.0f;
                        } else if (slot->age < 8) {
                            scale0 = 2.0f;
                        } else if (slot->age < 0x22) {
                            scale0 = 1.0f + (1.0f - ((f32) (slot->age - 8) / 26.0f));
                        } else {
                            scale0 = 1.0f;
                        }
                        geometry[0] = 0.0f;
                        geometry[1] = 0.0f;
                        quadW = (f32) frame->width;
                        geometry[2] = quadW;
                        geometry[3] = 0.0f;
                        geometry[4] = quadW;
                        quadH = (f32) frame->height;
                        geometry[5] = quadH;
                        geometry[6] = 0.0f;
                        geometry[7] = quadH;
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] -= 75.0f;
                                geometry[corner * 2 + 1] -= 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] *= scale0;
                                geometry[corner * 2 + 1] *= scale0;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += 75.0f;
                                geometry[corner * 2 + 1] += 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += (75.0f + x);
                                geometry[corner * 2 + 1] += (29.0f + y);
                            }
                        }
                        bpTexSetQuadCorners(glyphs[2].vertices, geometry);
                        if (slot->age < 0) {
                            alpha = 0.0f;
                        } else if (slot->age < 8) {
                            alpha = 1.0f;
                        } else if (slot->age < 8) {
                            alpha = 1.0f;
                        } else if (slot->age < 0x22) {
                            alpha = 1.0f - ((f32) (slot->age - 8) / 26.0f);
                        } else {
                            alpha = 0.0f;
                        }
                        color[0] = 0x64;
                        color[1] = 0x64;
                        color[2] = 0xFF;
                        color[3] = (u8)(255.0f * alpha);
                        bpTexSetQuadColor(glyphs[2].vertices, color);
                    }
                    break;
                case 1:
                    glyphs = slot->glyphs;
                    x = 9.0f + (screen.x - 110.0f);
                    y = ((screen.y - 60.0f) - 7.0f) - 14.0f;
                    frame = bpTexGetFrame(atlas, 0xB);
                    geometry[0] = 53.0f + x;
                    geometry[1] = 51.0f + y;
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    bpTexSetQuadRect(glyphs->vertices, geometry);
                    if (slot->age < 0) {
                        alpha = 0.0f;
                    } else if (slot->age < 3) {
                        alpha = (f32) slot->age / 3.0f;
                    } else if (slot->age < 0x1E) {
                        alpha = 1.0f;
                    } else if (slot->age < 0x22) {
                        alpha = 1.0f - ((f32) (slot->age - 0x22) / 4.0f);
                    } else {
                        alpha = 0.0f;
                    }
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                    color[3] = (u8)(255.0f * alpha);
                    bpTexSetQuadColor(glyphs->vertices, color);
                    if (slot->flags & BI_SLOT_GLYPH_OVERLAY) {
                        frame = bpTexGetFrame(atlas, 0xA);
                        if (slot->age < 0) {
                            scale1 = 1.0f;
                        } else if (slot->age < 0xC) {
                        f32 t = (f32)slot->age / 12.0f;
                        f32 amplitude = 1.0f; /* measured: a literal `1.0f * t` folds to t and drops the multiply retail keeps */
                        f32 drag = amplitude * t;

                        scale1 = 2.0f * t - t * drag;
                        } else {
                            scale1 = 1.0f;
                        }
                        geometry[0] = 0.0f;
                        geometry[1] = 0.0f;
                        quadW = (f32) frame->width;
                        geometry[2] = quadW;
                        geometry[3] = 0.0f;
                        geometry[4] = quadW;
                        quadH = (f32) frame->height;
                        geometry[5] = quadH;
                        geometry[6] = 0.0f;
                        geometry[7] = quadH;
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] -= 75.0f;
                                geometry[corner * 2 + 1] -= 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] *= scale1;
                                geometry[corner * 2 + 1] *= scale1;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += 75.0f;
                                geometry[corner * 2 + 1] += 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += (75.0f + x);
                                geometry[corner * 2 + 1] += (29.0f + y);
                            }
                        }
                        bpTexSetQuadCorners(glyphs[1].vertices, geometry);
                        if (slot->age < 0) {
                            alpha = 0.0f;
                        } else if (slot->age < 8) {
                            alpha = (f32) slot->age / 8.0f;
                        } else if (slot->age < 0x1E) {
                            alpha = 1.0f;
                        } else if (slot->age < 0x22) {
                            alpha = 1.0f - ((f32) (slot->age - 0x22) / 4.0f);
                        } else {
                            alpha = 0.0f;
                        }
                        color[0] = 0xFF;
                        color[1] = 0xFF;
                        color[2] = 0xFF;
                        color[3] = (u8)(255.0f * alpha);
                        bpTexSetQuadColor(glyphs[1].vertices, color);
                    }
                    if (slot->flags & BI_SLOT_GLYPH_OVERLAY) {
                        frame = bpTexGetFrame(atlas, 0xA);
                        if (slot->age < 0) {
                            scale1 = 1.0f;
                        } else if (slot->age < 8) {
                            scale1 = 2.0f;
                        } else if (slot->age < 8) {
                            scale1 = 2.0f;
                        } else if (slot->age < 0x22) {
                            scale1 = 1.0f + (1.0f - ((f32) (slot->age - 8) / 26.0f));
                        } else {
                            scale1 = 1.0f;
                        }
                        geometry[0] = 0.0f;
                        geometry[1] = 0.0f;
                        quadW = (f32) frame->width;
                        geometry[2] = quadW;
                        geometry[3] = 0.0f;
                        geometry[4] = quadW;
                        quadH = (f32) frame->height;
                        geometry[5] = quadH;
                        geometry[6] = 0.0f;
                        geometry[7] = quadH;
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] -= 75.0f;
                                geometry[corner * 2 + 1] -= 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] *= scale1;
                                geometry[corner * 2 + 1] *= scale1;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += 75.0f;
                                geometry[corner * 2 + 1] += 34.0f;
                            }
                        }
                        {
                            s32 corner;

                            for (corner = 0; corner < 4; corner++) {
                                geometry[corner * 2] += (75.0f + x);
                                geometry[corner * 2 + 1] += (29.0f + y);
                            }
                        }
                        bpTexSetQuadCorners(glyphs[2].vertices, geometry);
                        if (slot->age < 0) {
                            alpha = 0.0f;
                        } else if (slot->age < 8) {
                            alpha = 1.0f;
                        } else if (slot->age < 8) {
                            alpha = 1.0f;
                        } else if (slot->age < 0x22) {
                            alpha = 1.0f - ((f32) (slot->age - 8) / 26.0f);
                        } else {
                            alpha = 0.0f;
                        }
                        color[0] = 0x46;
                        color[1] = 0x32;
                        color[2] = 0xA;
                        color[3] = (u8)(255.0f * alpha);
                        bpTexSetQuadColor(glyphs[2].vertices, color);
                    }
                    break;
                case BI_SLOT_MISS:
                    frame = bpTexGetFrame(atlas, 0x22);
                    geometry[0] = screen.x - (f32) (frame->width / 2);
                    geometry[1] = screen.y - (f32) (frame->height / 2);
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    bpTexSetQuadRect(slot->glyphs[0].vertices, geometry);
                    break;
                case BI_SLOT_BLOCK:
                    spriteGlyphs = slot->glyphs;
                    x = screen.x - 135.0f;
                    y = screen.y - 87.0f;
                    frame = bpTexGetFrame(atlas, 0x1E);
                    geometry[0] = 86.0f + x;
                    geometry[1] = 78.0f + y;
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    bpTexSetQuadRect(spriteGlyphs->vertices, geometry);
                    if (slot->age < 0) {
                        alpha = 0.0f;
                    } else if (slot->age < 3) {
                        alpha = (f32) slot->age / 3.0f;
                    } else if (slot->age < 0x1E) {
                        alpha = 1.0f;
                    } else if (slot->age < 0x22) {
                        alpha = 1.0f - ((f32) (slot->age - 0x22) / 4.0f);
                    } else {
                        alpha = 0.0f;
                    }
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                    color[3] = (u8)(255.0f * alpha);
                    bpTexSetQuadColor(spriteGlyphs->vertices, color);
                    frame = bpTexGetFrame(atlas, 0x1D);
                    if (slot->age < 0) {
                        flashAlpha = 0.0f;
                    } else if (slot->age < 8) {
                        flashAlpha = (f32) slot->age / 8.0f;
                    } else if (slot->age < 0x1E) {
                        flashAlpha = 1.0f;
                    } else if (slot->age < 0x22) {
                        flashAlpha = 1.0f;
                    } else {
                        flashAlpha = 1.0f;
                    }
                    geometry[0] = 0.0f;
                    geometry[1] = 0.0f;
                    quadW = (f32) frame->width;
                    geometry[2] = quadW;
                    geometry[3] = 0.0f;
                    geometry[4] = quadW;
                    quadH = (f32) frame->height;
                    geometry[5] = quadH;
                    geometry[6] = 0.0f;
                    geometry[7] = quadH;
                    {
                        s32 corner;

                        for (corner = 0; corner < 4; corner++) {
                            geometry[corner * 2] -= frame->width / 2;
                            geometry[corner * 2 + 1] -= frame->height / 2;
                        }
                    }
                    {
                        s32 corner;

                        for (corner = 0; corner < 4; corner++) {
                            geometry[corner * 2] *= flashAlpha;
                            geometry[corner * 2 + 1] *= flashAlpha;
                        }
                    }
                    {
                        s32 corner;

                        for (corner = 0; corner < 4; corner++) {
                            geometry[corner * 2] += frame->width / 2;
                            geometry[corner * 2 + 1] += frame->height / 2;
                        }
                    }
                    {
                        s32 corner;

                        for (corner = 0; corner < 4; corner++) {
                            geometry[corner * 2] += (83.0f + x);
                            geometry[corner * 2 + 1] += (63.0f + y);
                        }
                    }
                    bpTexSetQuadCorners(spriteGlyphs[1].vertices, geometry);
                    if (slot->age < 0) {
                        alpha = 0.0f;
                    } else if (slot->age < 8) {
                        alpha = 1.0f;
                    } else if (slot->age < 0x1E) {
                        alpha = 1.0f;
                    } else if (slot->age < 0x22) {
                        alpha = 1.0f - ((f32) (slot->age - 0x22) / 4.0f);
                    } else {
                        alpha = 0.0f;
                    }
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                    color[3] = (u8)(255.0f * alpha);
                    bpTexSetQuadColor(spriteGlyphs[1].vertices, color);
                    frame = bpTexGetFrame(atlas, 0x1C);
                    if (slot->age < 8) {
                        slideX = 0.0f;
                        slideY = 0.0f;
                    } else {
                        stage = slot->age - 8;
                        if (stage < 6) {
                            /* travel is the slide-in progress first, then the remaining distance (computed in place) */
                            travel = (f32) stage / 6.0f;
                            travel = 50.0f * (1.0f - travel);
                            slideX = -travel * cosf(3.1415927f / 9.0f);
                            slideY = travel * sinf(3.1415927f / 9.0f);
                        } else if (stage < 0x16) {
                            slideX = 0.0f;
                            slideY = 0.0f;
                        } else if (stage < 0x22) {
                            slideX = 0.0f;
                            slideY = 0.0f;
                        } else {
                            slideX = 0.0f;
                            slideY = 0.0f;
                        }
                    }
                    geometry[0] = 75.0f + x + slideX;
                    geometry[1] = 61.0f + y + slideY;
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    bpTexSetQuadRect(spriteGlyphs[2].vertices, geometry);
                    if (slot->age < 8) {
                        alpha = 0.0f;
                    } else {
                        stage = slot->age - 8;
                        if (stage < 6) {
                            alpha = 1.0f;
                        } else if (stage < 0x16) {
                            alpha = 1.0f;
                        } else if (stage < 0x22) {
                            alpha = 1.0f - ((f32) (stage - 0x22) / 12.0f);
                        } else {
                            alpha = 0.0f;
                        }
                    }
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                    color[3] = (u8)(255.0f * alpha);
                    bpTexSetQuadColor(spriteGlyphs[2].vertices, color);
                    break;
                }
            }
            if (slot->flags & BI_SLOT_NUMERIC_0) {
                frame = bpTexGetFrame(atlas, 0x2E);
                x = screen.x - (biGetNumberWidth((s32) slot->firstValue) / 2.0f);
                y = screen.y - (f32) (frame->height / 2);
                if ((slot->flags & BI_SLOT_RANGE) && (slot->leftValue < (slot->rightValue - 1))) {
                    holdEnd = 0xE;
                    fadeEnd = 0x12;
                } else {
                    holdEnd = 0x1E;
                    fadeEnd = 0x22;
                }
                for (digit = 0; digit < (s32) slot->firstLength; digit++) {
                    if (slot->age < digit) {
                        digitDrop = 0.0f;
                        digitAlpha = 0.0f;
                    } else {
                        elapsed = slot->age - digit;
                        if (elapsed < 6) {
                            digitAlpha = (f32) elapsed / 6.0f;
                            digitDrop = 30.0f * (1.0f - digitAlpha);
                        } else if (slot->age < holdEnd) {
                            digitDrop = 0.0f;
                            digitAlpha = 1.0f;
                        } else if (slot->age < fadeEnd) {
                            digitDrop = 0.0f;
                            digitAlpha = 1.0f - ((f32) (slot->age - holdEnd) / (f32) (fadeEnd - holdEnd));
                        } else {
                            digitDrop = 0.0f;
                            digitAlpha = 0.0f;
                        }
                    }
                    if (slot->flags & BI_SLOT_RANGE) {
                        if (slot->leftValue == (slot->rightValue - 1)) {
                            yShift = 0.0f;
                        } else if (slot->age < 7) {
                            yShift = 0.0f;
                        } else if (slot->age < 0xD) {
                            yShift = -28.0f * ((f32) (slot->age - 7) / 6.0f);
                        } else if ((slot->rightValue - slot->leftValue) >= 3) {
                            if (slot->age < 0xE) {
                                yShift = -28.0f;
                            } else if (slot->age < 0x14) {
                                yShift = (-28.0f * ((f32) (slot->age - 0xE) / 6.0f)) - 28.0f;
                            } else {
                                yShift = -56.0f;
                            }
                        } else {
                            yShift = -28.0f;
                        }
                    } else if (slot->flags & BI_SLOT_NUMERIC_1) {
                        yShift = -28.0f;
                    } else {
                        yShift = 0.0f;
                    }
                    frame = bpTexGetFrame(atlas, 0x2E);
                    geometry[0] = (0.0f + x) + 28.0f * (f32)digit;
                    geometry[1] = yShift + (y + digitDrop);
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    firstGlyph = &slot->firstDigits[digit];
                    bpTexSetQuadRect(firstGlyph->vertices, geometry);
                    if (slot->flags & BI_SLOT_TEXT_0) {
                        color[0] = 0xFF;
                        color[1] = 0xFF;
                        color[2] = 0xFF;
                    } else {
                        color[0] = 0xBE;
                        color[1] = 0xFF;
                        color[2] = 0xD2;
                    }
                    color[3] = (u8)(255.0f * digitAlpha);
                    bpTexSetQuadColor(firstGlyph->vertices, color);
                }
                for (; digit < 5; digit++) {
                    geometry[0] = x;
                    geometry[1] = y;
                    geometry[2] = 0.0f;
                    geometry[3] = 0.0f;
                    bpTexSetQuadRect(slot->firstDigits[digit].vertices, geometry);
                }
            }
            if (slot->flags & BI_SLOT_NUMERIC_1) {
                frame = bpTexGetFrame(atlas, 0x2E);
                x = screen.x - (biGetNumberWidth((s32) slot->secondValue) / 2.0f);
                y = screen.y - (f32) (frame->height / 2);
                for (digit = 0; digit < (s32) slot->secondLength; digit++) {
                    if (slot->age < digit) {
                        digitDrop = 0.0f;
                        digitAlpha = 0.0f;
                    } else {
                        elapsed = slot->age - digit;
                        if (elapsed < 6) {
                            digitAlpha = (f32) elapsed / 6.0f;
                            digitDrop = 30.0f * (1.0f - digitAlpha);
                        } else if (slot->age < 0x1E) {
                            digitDrop = 0.0f;
                            digitAlpha = 1.0f;
                        } else if (slot->age < 0x22) {
                            digitDrop = 0.0f;
                            digitAlpha = 1.0f - ((f32) (slot->age - 0x1E) / 4.0f);
                        } else {
                            digitDrop = 0.0f;
                            digitAlpha = 0.0f;
                        }
                    }
                    frame = bpTexGetFrame(atlas, 0x2E);
                    yShift = 0.0f;
                    geometry[0] = (0.0f + x) + 28.0f * (f32)digit;
                    geometry[1] = yShift + (y + digitDrop);
                    geometry[2] = (f32) frame->width;
                    geometry[3] = (f32) frame->height;
                    secondGlyph = &slot->secondDigits[digit];
                    bpTexSetQuadRect(secondGlyph->vertices, geometry);
                    if (slot->flags & BI_SLOT_TEXT_1) {
                        color[0] = 0xF0;
                        color[1] = 0xAA;
                        color[2] = 0xFF;
                    } else {
                        color[0] = 0xBE;
                        color[1] = 0xD2;
                        color[2] = 0xFF;
                    }
                    color[3] = (u8)(255.0f * digitAlpha);
                    bpTexSetQuadColor(secondGlyph->vertices, color);
                }
                for (; digit < 5; digit++) {
                    geometry[0] = x;
                    geometry[1] = y;
                    geometry[2] = 0.0f;
                    geometry[3] = 0.0f;
                    bpTexSetQuadRect(slot->secondDigits[digit].vertices, geometry);
                }
            }
        }
    }
}
#pragma pop

/* Draws the battle info slots. */
// FUN_00241910
void biMainDraw(void)
{
    BiMainWork* work;
    void* frame;
    s32 panelIndex;
    s32 firstDigit;
    void* atlas;
    RwRaster* raster;

    K_ASSERT(sBiMain != NULL, 0x8a);
    work = sBiMain;
    atlas = bpResGetTexture(1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);

    for (panelIndex = 0; panelIndex < 16; panelIndex++) {
        BiSlot* slot = &work->slots[panelIndex];
        u32 flags = slot->flags;

        if ((~flags & BI_SLOT_ACTIVE) != 0 ||
            (flags & BI_SLOT_HIDDEN) != 0 ||
            (flags & BI_SLOT_READY) == 0) {
            continue;
        }

        switch (slot->mode) {
        case 0: {
            BiGlyph* panel = slot->glyphs;

            frame = bpTexGetFrame(atlas, 0xa);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            if ((slot->flags & BI_SLOT_GLYPH_OVERLAY) != 0) {
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(panel[1].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(panel[1].vertices, 4, 0, 2, 3);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                RwIm2DRenderTriangle(panel[2].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(panel[2].vertices, 4, 0, 2, 3);
            }

            frame = bpTexGetFrame(atlas, 0xb);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 2, 3);
            break;
        }
        case 1: {
            BiGlyph* panel = slot->glyphs;

            frame = bpTexGetFrame(atlas, 0x12);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            if ((slot->flags & BI_SLOT_GLYPH_OVERLAY) != 0) {
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(panel[1].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(panel[1].vertices, 4, 0, 2, 3);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                RwIm2DRenderTriangle(panel[2].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(panel[2].vertices, 4, 0, 2, 3);
            }

            frame = bpTexGetFrame(atlas, 0x13);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 2, 3);
            break;
        }
        case BI_SLOT_MISS: {
            BiGlyph* panel = slot->glyphs;

            frame = bpTexGetFrame(atlas, 0x22);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 2, 3);
            break;
        }
        case BI_SLOT_BLOCK: {
            BiGlyph* panel = slot->glyphs;
            RwRenderStateSetFunc* setOverlayState;

            frame = bpTexGetFrame(atlas, 0x1d);
            setOverlayState = &rwGlobals.device.setRenderState;
            raster = bpTexGetFrameRaster(frame);
            (*setOverlayState)(rwRENDERSTATETEXTURERASTER, raster);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(panel[1].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(panel[1].vertices, 4, 0, 2, 3);
            frame = bpTexGetFrame(atlas, 0x1c);
            (*setOverlayState)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(panel[2].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(panel[2].vertices, 4, 0, 2, 3);
            frame = bpTexGetFrame(atlas, 0x1e);
            (*setOverlayState)(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(panel[0].vertices, 4, 0, 2, 3);
            break;
        }
        }
    }

    btlEffectDrawAllUnitHpGauges();

    /* The numeric pass reloads each display flag after preceding draws. */
    {
        RwIm2DVertex* firstQuad;
        RwIm2DVertex* secondQuad;
        s32 slotIndex;

        for (slotIndex = 0; slotIndex < 16; slotIndex++) {
            BiSlot* slot = &work->slots[slotIndex];
            u32 flags = slot->flags;

            if ((~flags & BI_SLOT_ACTIVE) != 0 || (flags & BI_SLOT_HIDDEN) != 0) {
                continue;
            }

            if ((flags & BI_SLOT_NUMERIC_0) != 0) {
                frame = bpTexGetFrame(atlas, 0x2e);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                for (firstDigit = 0; firstDigit < 5; firstDigit++) {
                    firstQuad = slot->firstDigits[firstDigit].vertices;
                    RwIm2DRenderTriangle(firstQuad, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(firstQuad, 4, 0, 2, 3);
                }
            }
            if ((slot->flags & BI_SLOT_NUMERIC_1) != 0) {
                s32 secondDigit;

                frame = bpTexGetFrame(atlas, 0x2e);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                for (secondDigit = 0; secondDigit < 5; secondDigit++) {
                    secondQuad = slot->secondDigits[secondDigit].vertices;
                    RwIm2DRenderTriangle(secondQuad, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(secondQuad, 4, 0, 2, 3);
                }
            }
        }
    }
}

/* Removing this loses biMainAllocSlot (MATCH nd0 -> MISMATCH nd18) - measured W161. */
#pragma optimization_level 1
/* measured: biMainAllocSlot nd 77 -> 0; hoist the typed slot size and test the inactive bit. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_00242260
BiSlot* biMainAllocSlot(void)
{
    s32 i;
    BiSlot* slot;
    BiMainWork* work;

    K_ASSERT(sBiMain != NULL, 0x8a);
    work = sBiMain;
    for (i = 0; i < 16; i++) {
        slot = &work->slots[i];
        if ((~slot->flags & BI_SLOT_ACTIVE) != 0) {
            break;
        }
    }
    K_ASSERT(i < 16, 0x583);
    /* Retail stores zero to reset the flags, then stores the active bit. */
    slot->flags = 0;
    slot->flags |= BI_SLOT_ACTIVE;
    return slot;
}
#pragma pop
#pragma optimization_level 2

/* Chooses the sprite layout (mode 0..3) of a battle info slot. */
// FUN_00242320
void biSlotSetMode(BiSlot* slot, s32 mode)
{
    void* renderContext;

    renderContext = (void*)bpResGetTexture(1);
    kwlnGetMainCamera();
    switch (mode) {
    case 0: {
        BiGlyph* glyphs;
        s32 i;
        void* resource;

        glyphs = slot->glyphs;
        bpTexSetQuadFrame(glyphs->vertices, bpTexGetFrame(renderContext, 0xb));
        resource = bpTexGetFrame(renderContext, 0xa);
        for (i = 0; i < 2; i++) {
            bpTexSetQuadFrame((&glyphs[i] + 1)->vertices, resource);
        }
        break;
    }
    case 1: {
        BiGlyph* glyphs;
        void* resource;
        s32 i;

        glyphs = slot->glyphs;
        bpTexSetQuadFrame(glyphs->vertices, bpTexGetFrame(renderContext, 0x13));
        resource = bpTexGetFrame(renderContext, 0x12);
        for (i = 0; i < 2; i++) {
            bpTexSetQuadFrame((&glyphs[i] + 1)->vertices, resource);
        }
        break;
    }
    case 3:
        bpTexSetQuadFrame(slot->glyphs[0].vertices, bpTexGetFrame(renderContext, 0x22));
        break;
    case 2: {
        BiGlyph* glyphs;

        glyphs = slot->glyphs;
        bpTexSetQuadFrame(glyphs[0].vertices, bpTexGetFrame(renderContext, 0x1e));
        bpTexSetQuadFrame(glyphs[1].vertices, bpTexGetFrame(renderContext, 0x1d));
        bpTexSetQuadFrame(glyphs[2].vertices, bpTexGetFrame(renderContext, 0x1c));
        break;
    }
    }
    slot->mode = mode;
    slot->flags |= BI_SLOT_READY;
}

/* Removing this loses biSlotFinishInit (MATCH nd0 -> MISMATCH nd131), newly over-window 184/192 -> 200/192 - measured W161. */
#pragma optimization_level 1
/* Initialises the two effect quads (red) of a battle info slot. */
// Provisional name: The two red bar quads are laid out in the update but no draw code in bi_main submits slot->effects (possibly debug geometry); the INITIALIZED flag has no reader
// FUN_00242540
void biSlotFinishInit(BiSlot* slot)
{
    RwRGBA color;
    f32 origin[4];
    s32 opaque;

    opaque = 0xff;
    color.r = opaque;
    color.g = 0;
    color.b = 0;
    color.a = opaque;
    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;
    origin[3] = 0.0f;
    bpTexSetQuadUvCorners(slot->effects[0].vertices, origin);
    bpTexSetQuadColor(slot->effects[0].vertices, (const u8*)&color);
    bpTexSetQuadDepth(slot->effects[0].vertices, 0.0f);
    bpTexSetQuadUvCorners(slot->effects[1].vertices, origin);
    bpTexSetQuadColor(slot->effects[1].vertices, (const u8*)&color);
    bpTexSetQuadDepth(slot->effects[1].vertices, 0.0f);
    slot->age = 0;
    slot->flags |= BI_SLOT_INITIALIZED;
}
#pragma optimization_level 2

/* Removing this loses biSlotSetFirstValue (MATCH nd0 -> MISMATCH nd208), newly over-window 284/288 -> 300/288; loses biSlotSetSecondValue (MATCH nd0 -> MISMATCH nd208), newly over-window 284/288 -> 300/288 - measured W161. */
#pragma optimization_level 1
/* Sets the first number shown by a battle info slot (sign, up to 99999). */
// FUN_00242600
void biSlotSetFirstValue(BiSlot* slot, u32 rawValue)
{
    s32 value = rawValue;
    char digits[256];
    s32 length;
    s32 magnitude;
    void* glyphs;
    s32 capacity;
    s32 displayValue;

    if (value >= 0) {
        magnitude = value;
    } else {
        slot->flags |= BI_SLOT_TEXT_0;
        magnitude = -value;
    }
    K_ASSERT(magnitude >= 0, 0x603);
    if (magnitude < 100000) {
        slot->firstValue = magnitude;
    } else {
        slot->firstValue = 99999;
    }
    sprintf(digits, "%d", slot->firstValue);
    length = strlen(digits);
    K_ASSERT(length > 0, 0x610);
    K_ASSERT(length <= 5, 0x611);
    slot->firstLength = length;
    slot->flags |= BI_SLOT_NUMERIC_0;
    glyphs = slot->firstDigits;
    capacity = 5;
    displayValue = slot->firstValue;
    biSetDigitFrames(glyphs, capacity, displayValue);
}

/* Sets the second number shown by a battle info slot. */
// Provisional name: whether it draws (the effect may only appear in other battle starts - ambush / first-strike - or inside the unit-load fade that the shots miss)
// FUN_00242720
void biSlotSetSecondValue(BiSlot* slot, u32 rawValue)
{
    s32 value = rawValue;
    char digits[256];
    s32 length;
    s32 magnitude;
    void* glyphs;
    s32 capacity;
    s32 displayValue;

    if (value >= 0) {
        magnitude = value;
    } else {
        magnitude = -value;
        slot->flags |= BI_SLOT_TEXT_1;
    }
    K_ASSERT(magnitude >= 0, 0x628);
    if (magnitude < 100000) {
        slot->secondValue = magnitude;
    } else {
        slot->secondValue = 99999;
    }
    sprintf(digits, "%d", slot->secondValue);
    length = strlen(digits);
    K_ASSERT(length > 0, 0x635);
    K_ASSERT(length <= 5, 0x636);
    slot->secondLength = length;
    slot->flags |= BI_SLOT_NUMERIC_1;
    glyphs = slot->secondDigits;
    capacity = 5;
    displayValue = slot->secondValue;
    biSetDigitFrames(glyphs, capacity, displayValue);
}
#pragma optimization_level 2

// FUN_00242840
void biSetDigitFrames(BiGlyph* glyphs, s32 capacity, s32 value)
{
    char digits[256];
    s32 i;
    s32 length;

    sprintf(digits, "%d", value);
    length = strlen(digits);
    K_ASSERT(capacity >= length, 0x645);
    for (i = 0; i < length; i++) {
        biSetDigitFrame(&glyphs[i], digits[i] - '0');
    }
}

// FUN_002428F0
void biSetDigitFrame(BiGlyph* glyph, s32 digit)
{
    bpTexSetQuadFrame(glyph->vertices, bpTexGetFrame(bpResGetTexture(1), digit + 0x2e));
}

// FUN_00242950
f32 biGetNumberWidth(s32 value)
{
    char digits[256];
    s32 length;
    void* renderContext;
    BpTexFrameData* glyphResource;

    renderContext = (void*)bpResGetTexture(1);
    sprintf(digits, "%d", value);
    length = strlen(digits);
    glyphResource = bpTexGetFrame(renderContext, 0x2e);
    K_ASSERT(length > 0, 0x666);
    K_ASSERT(length <= 5, 0x667);
    return (f32)glyphResource->width + 28.0f * (f32)(length - 1);
}

// Provisional name: The glyph-overlay role is read from the two extra glyph quads drawn for modes 0 and 1; the atlas frames 0x0a/0x12 are not identified (the flag is renamed with the function)
// FUN_00242A30
void biSlotEnableGlyphOverlay(BiSlot* slot)
{
    slot->flags |= BI_SLOT_GLYPH_OVERLAY;
}

// FUN_00242A50
void biSlotSetUnit(BiSlot* slot, u32 unitId)
{
    slot->unitId = unitId;
}

/* Removing this loses biMainHasFreeSlot (MATCH nd0 -> MISMATCH nd18) - measured W161. */
#pragma optimization_level 1
/* measured: biMainHasFreeSlot nd 53 -> 0; hoist the typed slot size and test the inactive bit. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_00242A60
s32 biMainHasFreeSlot(void)
{
    s32 i;
    BiMainWork* work;

    K_ASSERT(sBiMain != NULL, 0x8a);
    work = sBiMain;
    for (i = 0; i < 16; i++) {
        if ((~work->slots[i].flags & BI_SLOT_ACTIVE) != 0) {
            break;
        }
    }
    return i < 16;
}
#pragma pop
#pragma optimization_level 2

#pragma optimization_level 1
/* measured: biMainHasSlotForUnit nd 66 -> 0; hoist the typed slot size and test the inactive bit. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_00242AE0
s32 biMainHasSlotForUnit(u32 unitId)
{
    s32 i;
    BiMainWork* work;
    BiSlot* slot;

    K_ASSERT(sBiMain != NULL, 0x8a);
    work = sBiMain;
    for (i = 0; i < 16; i++) {
        slot = &work->slots[i];
        if ((~slot->flags & BI_SLOT_ACTIVE) == 0 &&
            slot->unitId == unitId) {
            break;
        }
    }
    return i < 16;
}
#pragma pop
#pragma optimization_level 2

// FUN_00242B80
u32 biGetUnitScreenPos(u16 unitId, RwV2d* screenPosition)
{
    void* unit;
    RwV3d projected;
    RwV2d transformed;

    unit = btlUnitFindFromId((u32)unitId);
    if (unit == NULL) {
        return 0;
    }
    btlUnitGetHudAnchor(unit, &projected);
    if (btlTargetFindInRange(&projected, &transformed) == 0) {
        return 0;
    }
    screenPosition->x = transformed.x;
    screenPosition->y = transformed.y + 14.0f;
    return 1;
}

// FUN_00242C20
void biSlotSetMultiHitTiming(BiSlot* slot, u32 leftValue, u32 rightValue)
{
    slot->flags |= BI_SLOT_RANGE;
    slot->leftValue = leftValue;
    slot->rightValue = rightValue;
}







































/* W389 measured opt_dead_assignments off: nd16/1264B -> nd8/1264B (window 1264B). */
/* W389 qualified staging of calc/skill and mode/skill loads was neutral at nd8/1264B; reverted. */

























/* W389 measured opt_propagation off: nd7126/9636B -> nd6938/9468B (window 9712B). */

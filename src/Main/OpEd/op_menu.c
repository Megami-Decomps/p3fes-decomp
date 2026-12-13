#include "rw/rwcore.h"
#include "Main/OpEd/op_root.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_res.h"
#include "Main/OpEd/op_root.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bp_panelWork.h"

extern f32 sinf(f32 value);
extern f32 cosf(f32 angle);

void opMenuShowGameList(void);
void opMenuStartEntrance(void);

/* Opening menu work area (partial layout). */
// 0x310 bytes
typedef struct OpMenuItem
{
    s32 state;                // 0x00. 0 = selected, 8 = idle
    s32 deselectFrame;               // 0x04
    u8 pad_08[8];
    BcmPanelSlot sprites[3];  // 0x10
} OpMenuItem;

// 0x210 bytes. Cursor sprite pair, read as one record by the draw routine.
typedef struct OpMenuCursorRecord
{
    s32 fadeFrame;           // 0x00. Cursor fade-in frame, counted up to 8 (both cursor sprites' alpha = fadeFrame / 8)
    s32 unused04; // 0x04. Only opMenuStart zeroes it, nothing reads it
    u8  pad_08[8];           // 0x08
    BcmPanelSlot sprites[2]; // 0x10
} OpMenuCursorRecord;

/* OpMenuWork::flags. The two counters differ: OPMENU_ENTRANCE is the 80-frame slide-in counted by entranceFrame, OPMENU_INTRO the 40-frame input lockout (w5rev-op). */
#define OPMENU_ACTIVE         0x1      /* opMenuStart sets, opMenuStop clears */
#define OPMENU_ENTRANCE       0x4      /* 80-frame slide-in running (opMenuStartEntrance) */
#define OPMENU_INTRO          0x8      /* 40-frame input lockout (opMenuIsIntroPlaying) */
#define OPMENU_SHOW_MAIN_LIST 0x20     /* set: the 4-item main list, clear: the 2-item game list */

typedef struct OpMenuWork
{
    u32 flags;                    // 0x00
    u8 pad_04[0xc];
    BcmPanelSlot sprites[9];      // 0x10
    s32 bgClocks[3];               // 0x910
    s32 entranceFrame;            // 0x91c. Entrance animation frame 0..0x50 (flag 4); drives every sprite's slide and fade
    BcmPanelSlot titleSprite;     // 0x920
    RwIm2DVertex triangle[3];    // 0xa20. Corners of the fade bar
    s32 clocks[6];               // 0xae0
    s32 selected;                 // 0xaf8
    u8 pad_afc[4];
    OpMenuItem items[4];          // 0xb00
    OpMenuCursorRecord cursor;    // 0x1740
    u8 pad_1950[0x100];
    s32 selected2;                // 0x1a50
    u8 pad_1a54[0xc];
    OpMenuItem items2[2];         // 0x1a60
    u8 pad_2080[0x10];            // 0x2080. Pads the area to the 0x2090 OpRootWork reserves
} OpMenuWork;
typedef char OpMenuWork_size_check[sizeof(OpMenuWork) == 0x2090 ? 1 : -1];
static OpMenuWork* sOpMenu; // 007ce3b4
static inline void opMenuColor(BcmPanelSlot* quad, f32 alpha, u8* color)
{
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = (u8)alpha;
    bpTexSetQuadColor(quad->vertices, color);
}


static inline void opMenuSetRect(f32* rect, BcmPanelSlot* sprite, f32 x, f32 y, f32 width, f32 height)
{
    rect[0] = x;
    rect[1] = y;
    rect[2] = width;
    rect[3] = height;
    bpTexSetQuadRect(sprite->vertices, rect);
}



static inline f32 opMenuFade(s32 value, s32 begin, s32 end)
{
    if (value < begin)
        return 0.0f;
    if (value < end)
        return (f32)(value - begin) / (f32)(end - begin);
    return 1.0f;
}

// FUN_0026a230
void opMenuInit(OpMenuWork* work)
{
    K_ASSERT(sOpMenu == NULL, 0x8e);
    work->flags = 0;
    sOpMenu = work;
}

// FUN_0026a280
void opMenuShutdown(void)
{
    K_ASSERT(sOpMenu != NULL, 0x87);
    sOpMenu = NULL;
}
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* measured: opMenuUpdate fnalign edit instructions 876 -> 135 -> 11 -> 0 (angleSwing/scaleX reuse angle/scale: a later web is numbered after the inline helper's return temporaries): opt_loop_invariants hoists the 320/224/scale constants out of the quad transform loops, opt_lifetimes + declaration order give retail s0 item, s1 work, s2 loop index, s3 id, s4 atlas */
// FUN_0026A2C0
void opMenuUpdate(void)
{
    BpTexFrameData* frame;
    void* atlas;
    s32 id;
    f32* px;
    s32 age;
    f32 poly[8];
    u8 color[4];
    f32 fade;
    f32 fadeBar;
    f32 shimmer;
    f32 angle;
    f32 angleWave;
    f32 scale;
    f32 ease;
    f32 scaleY;
    f32 slideX;
    f32 appear;
    f32 barX;
    f32 pivotX;
    f32 pivotY;
    OpMenuCursorRecord* cursor;
    s32 j;
    s32 begin;
    OpMenuWork* work;
    OpMenuItem* item;
    s32 start;
    RwIm2DVertex* layer;
    s32 i;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    atlas = opResGetTitleSprite(0);
    if ((~work->flags & OPMENU_ACTIVE) == 0) {
        work->bgClocks[0]++;
        work->bgClocks[0] %= 1300;
        work->bgClocks[1]++;
        work->bgClocks[1] %= 500;
        work->bgClocks[2]++;
        work->bgClocks[2] %= 150;
        work->clocks[1]++;
        work->clocks[1] %= 150;
        work->clocks[0]++;
        work->clocks[0] %= 80;
        work->clocks[2]++;
        work->clocks[2] %= 150;
        work->clocks[4]++;
        work->clocks[4] %= 150;
        work->clocks[3]++;
        work->clocks[3] %= 150;
        if (work->clocks[5] < 0x28) {
            work->clocks[5]++;
        } else {
            work->flags &= ~OPMENU_INTRO;
        }
        if (work->flags & OPMENU_ENTRANCE) {
            if (work->entranceFrame < 0x50) {
                work->entranceFrame++;
            } else {
                work->flags &= ~OPMENU_ENTRANCE;
            }
        }
        if (work->flags & OPMENU_SHOW_MAIN_LIST) {
            for (i = 0; i < 4; i++) {
                item = &work->items[i];
                if (item->state < 8) {
                    item->state++;
                }
                if (i != work->selected) {
                    if (item->deselectFrame < 0x10) {
                        item->deselectFrame++;
                    }
                }
            }
            cursor = &work->cursor;
            if (cursor->fadeFrame < 8) {
                cursor->fadeFrame++;
            }
        } else {
            for (i = 0; i < 2; i++) {
                item = &work->items2[i];
                if (item->state < 8) {
                    item->state++;
                }
                if (i != work->selected2) {
                    if (item->deselectFrame < 0x10) {
                        item->deselectFrame++;
                    }
                }
            }
        }

        fade = opMenuFade(work->entranceFrame, 0, 70);
        opMenuSetRect(poly, &work->sprites[0], 0.0f, 0.0f, 640.0f, 448.0f);
        opMenuColor(&work->sprites[0], 255.0f * fade, color);

        fadeBar = opMenuFade(work->entranceFrame, 0, 0);
        ease = (f32)work->bgClocks[0] / 1300.0f;
        barX = -320.0f - 1100.0f * (1.0f - ease);
        ease = (f32)work->bgClocks[1] / 500.0f;
        shimmer = 0.45f + 0.25f * sinf(3.1415927f * (2.0f * ease));
        opMenuSetRect(poly, &work->sprites[1], barX, 0.0f, 1280.0f, 448.0f);
        ease = (f32)work->bgClocks[0] / 1300.0f;
        opMenuSetRect(poly, &work->sprites[2], 1100.0f + (-320.0f - 1100.0f * (1.0f - ease)), 0.0f, 1280.0f, 448.0f);
        opMenuColor(&work->sprites[1], 255.0f * fadeBar * shimmer, color);
        bpTexSetQuadColor(work->sprites[2].vertices, color);

        angle = 3.1415927f * (2.0f * ((1.5f * sinf(3.1415927f * (2.0f * ((f32)work->clocks[2] / 150.0f)))) / 360.0f));
        poly[0] = 0.0f;
        poly[1] = 0.0f;
        poly[2] = 640.0f;
        poly[3] = 0.0f;
        poly[4] = 640.0f;
        poly[5] = 448.0f;
        poly[6] = 0.0f;
        poly[7] = 448.0f;
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] -= 320.0f;
            px[1] -= 224.0f;
        }
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] *= 1.1f;
            px[1] *= 1.1f;
        }
        for (j = 0; j < 4; j++) {
            f32* qx = &poly[j * 2];
            f32* qy = qx + 1;
            f32 outX = *qx * cosf(angle) - *qy * sinf(angle);
            f32 outY = *qx * sinf(angle) + *qy * cosf(angle);
            *qx = outX;
            *qy = outY;
        }
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] += 320.0f;
            px[1] += 224.0f;
        }
        bpTexSetQuadCorners(work->sprites[3].vertices, poly);

        angle = 3.1415927f * (2.0f * ((1.5f * sinf(3.1415927f * (2.0f * (0.2f + (f32)work->clocks[4] / 150.0f)))) / 360.0f));
        if (work->clocks[3] < 0x41) {
            scale = 1.1f;
        } else if (work->clocks[3] < 0x5f) {
            ease = 0.2f * ((f32)(work->clocks[3] - 0x41) / 30.0f);
            scale = 1.1f + ease;
        } else if (work->clocks[3] < 0x73) {
            scale = 1.1f;
        } else if (work->clocks[3] < 0x91) {
            scale = 1.1f;
        } else {
            scale = 1.1f;
        }
        poly[0] = 0.0f;
        poly[1] = 0.0f;
        poly[2] = 640.0f;
        poly[3] = 0.0f;
        poly[4] = 640.0f;
        poly[5] = 448.0f;
        poly[6] = 0.0f;
        poly[7] = 448.0f;
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] -= 320.0f;
            px[1] -= 224.0f;
        }
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] *= scale;
            px[1] *= scale;
        }
        for (j = 0; j < 4; j++) {
            f32* qx = &poly[j * 2];
            f32* qy = qx + 1;
            f32 outX = *qx * cosf(angle) - *qy * sinf(angle);
            f32 outY = *qx * sinf(angle) + *qy * cosf(angle);
            *qx = outX;
            *qy = outY;
        }
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] += 320.0f;
            px[1] += 224.0f;
        }
        bpTexSetQuadCorners(work->sprites[4].vertices, poly);
        opMenuColor(&work->sprites[3], 255.0f, color);
        opMenuColor(&work->sprites[4], 255.0f, color);

        fadeBar = opMenuFade(work->entranceFrame, 0, 0);
        angle = 3.1415927f * (2.0f * ((25.0f * sinf(3.1415927f * (2.0f * (0.2f + (f32)work->clocks[1] / 150.0f)))) / 360.0f));
        angleWave = 3.1415927f * (2.0f * ((f32)work->clocks[0] / 80.0f));
        scale = 1.7f + 0.25f * sinf(angleWave);
        scaleY = 1.7f + 0.25f * sinf(angleWave);
        poly[0] = 0.0f;
        poly[1] = 0.0f;
        poly[2] = 640.0f;
        poly[3] = 0.0f;
        poly[4] = 640.0f;
        poly[5] = 448.0f;
        poly[6] = 0.0f;
        poly[7] = 448.0f;
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] -= 320.0f;
            px[1] -= 224.0f;
        }
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] *= scale;
            px[1] *= scaleY;
        }
        for (j = 0; j < 4; j++) {
            f32* qx = &poly[j * 2];
            f32* qy = qx + 1;
            f32 outX = *qx * cosf(angle) - *qy * sinf(angle);
            f32 outY = *qx * sinf(angle) + *qy * cosf(angle);
            *qx = outX;
            *qy = outY;
        }
        for (i = 0; i < 4; i++) {
            px = &poly[i * 2];
            px[0] += 320.0f;
            px[1] += 224.0f;
        }
        bpTexSetQuadCorners(work->sprites[5].vertices, poly);
        bpTexSetQuadCorners(work->sprites[6].vertices, poly);
        opMenuColor(&work->sprites[5], 255.0f * fadeBar, color);
        age = work->clocks[3];
        if (age < 0x41) {
            appear = 1.0f;
        } else if (age < 0x5f) {
            appear = 1.0f - (f32)(age - 0x41) / 30.0f;
        } else if (age < 0x73) {
            appear = 0.0f;
        } else if (age < 0x91) {
            appear = (f32)(age - 0x73) / 30.0f;
        } else {
            appear = 1.0f;
        }
        opMenuColor(&work->sprites[6], 153.0f * fadeBar * appear, color);

        fade = opMenuFade(work->entranceFrame, 20, 50);
        opMenuSetRect(poly, &work->sprites[7], 0.0f, 0.0f, 640.0f, 448.0f);
        opMenuColor(&work->sprites[7], 204.0f * fade, color);
        fade = opMenuFade(work->entranceFrame, 10, 80);
        opMenuSetRect(poly, &work->sprites[8], 0.0f, 0.0f, 640.0f, 448.0f);
        opMenuColor(&work->sprites[8], 255.0f * fade, color);

        age = work->entranceFrame;
        if (age < 20) {
            slideX = (f32)750;
        } else if (age < 40) {
            fade = (f32)(age - 20) / 20.0f;
            ease = 2.0f * fade - fade * fade;
            slideX = (f32)750 * (1.0f - ease);
        } else {
            slideX = 0.0f;
        }
        bpTexGetFrame(atlas, 0x15);
        opMenuSetRect(poly, &work->titleSprite, slideX, 95.0f, 313.90002f, 403.12503f);
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0xff;
        bpTexSetQuadColor(work->titleSprite.vertices, color);

        if (work->flags & OPMENU_SHOW_MAIN_LIST) {
            for (i = 0; i < 4; i++) {
                f32 rowFade;
                f32 rowSlide;
                f32 rowX;
                item = &work->items[i];
                begin = i * 5;
                start = begin + 20;
                age = work->entranceFrame;
                if (age < start) {
                    rowSlide = -50.0f;
                } else if (age < begin + 30) {
                    appear = (f32)(age - start) / 10.0f;
                    ease = 2.0f * appear - appear * appear;
                    rowSlide = -50.0f * (1.0f - ease);
                } else {
                    rowSlide = 0.0f;
                }
                if (age < start) {
                    rowFade = 0.0f;
                } else if (age < begin + 30) {
                    rowFade = (f32)(age - start) / 10.0f;
                } else {
                    rowFade = 1.0f;
                }
                switch (i) {
                case 0: id = 0; break;
                case 1: id = 2; break;
                case OPROOT_ITEM_CONFIG: id = 4; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: id = 0x19; break;
                }
                frame = bpTexGetFrame(atlas, id);
                rowX = 20.0f + rowSlide;
                poly[0] = rowX;
                switch (i) {
                case 0: poly[1] = 298.0f; break;
                case 1: poly[1] = (f32)0x143; break;
                case OPROOT_ITEM_CONFIG: poly[1] = 346.0f; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: poly[1] = (f32)0x173; break;
                }
                poly[2] = (f32)frame->width;
                poly[3] = (f32)frame->height;
                bpTexSetQuadRect(item->sprites[0].vertices, poly);
                appear = (1.0f - (f32)item->deselectFrame / 16.0f);
                color[0] = 0xff;
                color[1] = 0xff;
                color[2] = 0xff;
                color[3] = (u8)(255.0f * appear * rowFade);
                bpTexSetQuadColor(item->sprites[0].vertices, color);
                switch (i) {
                case 0: id = 1; break;
                case 1: id = 3; break;
                case OPROOT_ITEM_CONFIG: id = 5; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: id = 0x1a; break;
                }
                frame = bpTexGetFrame(atlas, id);
                poly[0] = rowX;
                switch (i) {
                case 0: poly[1] = 298.0f; break;
                case 1: poly[1] = (f32)0x143; break;
                case OPROOT_ITEM_CONFIG: poly[1] = 346.0f; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: poly[1] = (f32)0x173; break;
                }
                poly[2] = (f32)frame->width;
                poly[3] = (f32)frame->height;
                bpTexSetQuadRect(item->sprites[1].vertices, poly);
                appear = (1.0f - (f32)item->state / 8.0f);
                color[0] = 0xff;
                color[1] = 0xff;
                color[2] = 0xff;
                color[3] = (u8)(127.5f * appear * rowFade);
                bpTexSetQuadColor(item->sprites[1].vertices, color);
                switch (i) {
                case 0: id = 6; break;
                case 1: id = 7; break;
                case OPROOT_ITEM_CONFIG: id = 8; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: id = 0x1b; break;
                }
                frame = bpTexGetFrame(atlas, id);
                poly[0] = rowX;
                switch (i) {
                case 0: poly[1] = 298.0f; break;
                case 1: poly[1] = (f32)0x143; break;
                case OPROOT_ITEM_CONFIG: poly[1] = 346.0f; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: poly[1] = (f32)0x173; break;
                }
                poly[2] = (f32)frame->width;
                poly[3] = (f32)frame->height;
                bpTexSetQuadRect(item->sprites[2].vertices, poly);
                appear = (f32)item->deselectFrame / 16.0f;
                color[0] = 0xff;
                color[1] = 0xff;
                color[2] = 0xff;
                color[3] = (u8)(255.0f * appear * rowFade);
                bpTexSetQuadColor(item->sprites[2].vertices, color);
            }
            cursor = &work->cursor;
            frame = bpTexGetFrame(atlas, 0x22);
            poly[0] = (f32)0x143;
            poly[1] = 115.0f;
            poly[2] = (f32)frame->width;
            poly[3] = (f32)frame->height;
            bpTexSetQuadRect(cursor->sprites[0].vertices, poly);
            frame = bpTexGetFrame(atlas, 0x23);
            poly[0] = (f32)0x143;
            poly[1] = 115.0f;
            poly[2] = (f32)frame->width;
            poly[3] = (f32)frame->height;
            bpTexSetQuadRect(cursor->sprites[1].vertices, poly);
            appear = (f32)cursor->fadeFrame / 8.0f;
            color[0] = 0xff;
            color[1] = 0xff;
            color[2] = 0xff;
            color[3] = (u8)(255.0f * appear);
            bpTexSetQuadColor(cursor->sprites[0].vertices, color);
            bpTexSetQuadColor(cursor->sprites[1].vertices, color);
        } else {
            for (i = 0; i < 2; i++) {
                f32 rowSlide;
                f32 rowX;
                f32 rowFade;
                item = &work->items2[i];
                begin = i * 5;
                start = begin + 20;
                age = work->entranceFrame;
                if (age < start) {
                    rowSlide = -50.0f;
                } else if (age < begin + 30) {
                    appear = (f32)(age - start) / 10.0f;
                    ease = 2.0f * appear - appear * appear;
                    rowSlide = -50.0f * (1.0f - ease);
                } else {
                    rowSlide = 0.0f;
                }
                if (age < start) {
                    rowFade = 0.0f;
                } else if (age < begin + 30) {
                    rowFade = (f32)(age - start) / 10.0f;
                } else {
                    rowFade = 1.0f;
                }
                switch (i) {
                case 0: id = 0x1c; break;
                case 1: id = 0x1e; break;
                }
                frame = bpTexGetFrame(atlas, id);
                rowX = 26.0f + rowSlide;
                poly[0] = rowX;
                switch (i) {
                case 0: poly[1] = (f32)0x159; break;
                case 1: poly[1] = 382.0f; break;
                }
                poly[2] = (f32)frame->width;
                poly[3] = (f32)frame->height;
                bpTexSetQuadRect(item->sprites[0].vertices, poly);
                appear = (1.0f - (f32)item->deselectFrame / 16.0f);
                color[0] = 0xff;
                color[1] = 0xff;
                color[2] = 0xff;
                color[3] = (u8)(255.0f * appear * rowFade);
                bpTexSetQuadColor(item->sprites[0].vertices, color);
                switch (i) {
                case 0: id = 0x1d; break;
                case 1: id = 0x1f; break;
                }
                frame = bpTexGetFrame(atlas, id);
                poly[0] = rowX;
                switch (i) {
                case 0: poly[1] = (f32)0x159; break;
                case 1: poly[1] = 382.0f; break;
                }
                poly[2] = (f32)frame->width;
                poly[3] = (f32)frame->height;
                bpTexSetQuadRect(item->sprites[1].vertices, poly);
                appear = (f32)item->deselectFrame / 16.0f;
                color[0] = 0xff;
                color[1] = 0xff;
                color[2] = 0xff;
                color[3] = (u8)(255.0f * appear * rowFade);
                bpTexSetQuadColor(item->sprites[1].vertices, color);
            }
        }

        fadeBar = opMenuFade(work->entranceFrame, 0, 0);
        poly[0] = 0.0f;
        poly[1] = -88.0f;
        poly[2] = (f32)0x43e;
        poly[3] = 448.0f;
        poly[4] = 0.0f;
        poly[5] = 448.0f;
        angle = 3.1415927f * (2.0f * ((f32)work->bgClocks[2] / 150.0f));
        scale = 1.35f + 0.35f * sinf(angle);
        scaleY = 1.35f + 0.35f * sinf(angle);
        pivotX = 0.0f;
        pivotY = 448.0f;
        for (i = 0; i < 3; i++) {
            px = &poly[i * 2];
            px[0] -= pivotX;
            px[1] -= pivotY;
        }
        for (i = 0; i < 3; i++) {
            px = &poly[i * 2];
            px[0] *= scale;
            px[1] *= scaleY;
        }
        for (i = 0; i < 3; i++) {
            px = &poly[i * 2];
            px[0] += pivotX;
            px[1] += pivotY;
        }
        layer = work->triangle;
        layer[0].u.els.scrVertex.x = poly[0];
        layer[0].u.els.scrVertex.y = poly[1];
        layer[1].u.els.scrVertex.x = poly[2];
        layer[1].u.els.scrVertex.y = poly[3];
        layer[2].u.els.scrVertex.x = poly[4];
        layer[2].u.els.scrVertex.y = poly[5];
        color[0] = 0xa;
        color[1] = 0x11;
        color[2] = 0x30;
        color[3] = 0;
        layer[0].u.els.color.r = (f32)(u32)color[0];
        layer[0].u.els.color.g = (f32)(u32)color[1];
        layer[0].u.els.color.b = (f32)(u32)color[2];
        layer[0].u.els.color.a = (f32)(u32)color[3];
        color[0] = 0;
        color[1] = 7;
        color[2] = 0x26;
        color[3] = 0;
        layer[1].u.els.color.r = (f32)(u32)color[0];
        layer[1].u.els.color.g = (f32)(u32)color[1];
        layer[1].u.els.color.b = (f32)(u32)color[2];
        layer[1].u.els.color.a = (f32)(u32)color[3];
        color[0] = 0;
        color[1] = 7;
        color[2] = 0x26;
        color[3] = (u8)(178.5f * fadeBar);
        layer[2].u.els.color.r = (f32)(u32)color[0];
        layer[2].u.els.color.g = (f32)(u32)color[1];
        layer[2].u.els.color.b = (f32)(u32)color[2];
        layer[2].u.els.color.a = (f32)(u32)color[3];
    }
}
#pragma pop

/* Draws the title menu's background layers in order: the backdrop, the two bars, the overlays and the fade
 * triangle, each with its own raster and GS state. */
// FUN_0026C710
void opMenuDrawTitleRasters(void)
{
    OpMenuWork* work;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    opResGetTitleSprite(0);
    if ((~work->flags & OPMENU_ACTIVE) != 0)
        return;
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(1));
    RwIm2DRenderTriangle(work->sprites[0].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[0].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(0));
    RwIm2DRenderTriangle(work->sprites[1].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[1].vertices, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->sprites[2].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[2].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x6a);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(3));
    RwIm2DRenderTriangle(work->sprites[5].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[5].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x58);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(4));
    RwIm2DRenderTriangle(work->sprites[3].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[3].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x6a);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(3));
    RwIm2DRenderTriangle(work->sprites[6].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[6].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x58);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(4));
    RwIm2DRenderTriangle(work->sprites[4].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[4].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(2));
    RwIm2DRenderTriangle(work->sprites[7].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[7].vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderTriangle(work->triangle, 3, 0, 1, 2);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, opResGetTitleRaster(5));
    RwIm2DRenderTriangle(work->sprites[8].vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->sprites[8].vertices, 4, 0, 2, 3);
}

/* Draws the title logo sprite, then the active list's rows (the 4 rows' bright and dim labels with the glow layer,
 * or the 2 game list rows) and the cursor sprites. */
// FUN_0026CC90
void opMenuDrawTitleSprite(void)
{
    OpMenuWork* work;
    void* atlas;
    RwRaster* frame;
    s32 i;
    u32 id;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    atlas = opResGetTitleSprite(0);
    if ((~work->flags & OPMENU_ACTIVE) != 0)
        return;

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, 0x15));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
    RwIm2DRenderTriangle(work->titleSprite.vertices, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->titleSprite.vertices, 4, 0, 2, 3);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);

    if ((work->flags & OPMENU_SHOW_MAIN_LIST) != 0)
    {
        for (i = 0; i < 4; i++)
        {
            OpMenuItem* item = &work->items[i];
            switch (i)
            {
                case 0: id = 0; break;
                case 1: id = 2; break;
                case OPROOT_ITEM_CONFIG: id = 4; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: id = 0x19; break;
            }
            frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, id));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
            RwIm2DRenderTriangle(item->sprites[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(item->sprites[0].vertices, 4, 0, 2, 3);
            switch (i)
            {
                case 0: id = 6; break;
                case 1: id = 7; break;
                case OPROOT_ITEM_CONFIG: id = 8; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: id = 0x1b; break;
            }
            frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, id));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
            RwIm2DRenderTriangle(item->sprites[2].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(item->sprites[2].vertices, 4, 0, 2, 3);
        }
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 4; i++)
        {
            OpMenuItem* item = &work->items[i];
            switch (i)
            {
                case 0: id = 1; break;
                case 1: id = 3; break;
                case OPROOT_ITEM_CONFIG: id = 5; break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT: id = 0x1a; break;
            }
            frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, id));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
            RwIm2DRenderTriangle(item->sprites[1].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(item->sprites[1].vertices, 4, 0, 2, 3);
        }
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        {
            OpMenuCursorRecord* cursor = &work->cursor;
            id = work->selected2 + 0x22;
            frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, id));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
            if (work->selected2 == 0)
            {
                RwIm2DRenderTriangle(cursor->sprites[0].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(cursor->sprites[0].vertices, 4, 0, 2, 3);
            }
            else
            {
                RwIm2DRenderTriangle(cursor->sprites[1].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(cursor->sprites[1].vertices, 4, 0, 2, 3);
            }
        }
    }
    else
    {
        for (i = 0; i < 2; i++)
        {
            OpMenuItem* item = &work->items2[i];
            switch (i)
            {
                case 0: id = 0x1c; break;
                case 1: id = 0x1e; break;
            }
            frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, id));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
            RwIm2DRenderTriangle(item->sprites[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(item->sprites[0].vertices, 4, 0, 2, 3);
        }
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 2; i++)
        {
            OpMenuItem* item = &work->items2[i];
            switch (i)
            {
                case 0: id = 0x1d; break;
                case 1: id = 0x1f; break;
            }
            frame = bpTexGetFrameRaster(bpTexGetFrame(atlas, id));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frame);
            RwIm2DRenderTriangle(item->sprites[1].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(item->sprites[1].vertices, 4, 0, 2, 3);
        }
    }
}


/* measured: opt_lifetimes on keeps the layout/frame temporaries in retail's registers (nd 124 -> 34 before the store-order fixes; 97 words without it). */
#pragma push
#pragma opt_lifetimes on
/* Starts the title menu: builds every quad and frame, resets both lists to item 0, zeroes the animation clocks,
 * starts the entrance animation and marks the menu active. */
// FUN_0026D430
void opMenuStart(void)
{
    OpMenuWork* work;
    void* atlas;
    f32 layout[8];
    f32 inverseZ;
    void* frame;
    s32 i;
    u32 choice;
    OpMenuItem* item;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    atlas = opResGetTitleSprite(0);
    inverseZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->sprites[0].vertices, layout);
    bpTexSetQuadDepth(work->sprites[0].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->sprites[1].vertices, layout);
    bpTexSetQuadDepth(work->sprites[1].vertices, 0.0f);
    bpTexSetQuadUvCorners(work->sprites[2].vertices, layout);
    bpTexSetQuadDepth(work->sprites[2].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->sprites[3].vertices, layout);
    bpTexSetQuadDepth(work->sprites[3].vertices, 0.0f);
    bpTexSetQuadUvCorners(work->sprites[4].vertices, layout);
    bpTexSetQuadDepth(work->sprites[4].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->sprites[5].vertices, layout);
    bpTexSetQuadDepth(work->sprites[5].vertices, 0.0f);
    bpTexSetQuadUvCorners(work->sprites[6].vertices, layout);
    bpTexSetQuadDepth(work->sprites[6].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->sprites[7].vertices, layout);
    bpTexSetQuadDepth(work->sprites[7].vertices, 0.0f);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 1.0f;
    layout[3] = 1.0f;
    bpTexSetQuadUvCorners(work->sprites[8].vertices, layout);
    bpTexSetQuadDepth(work->sprites[8].vertices, 0.0f);

    frame = bpTexGetFrame(atlas, 0x15);
    bpTexSetQuadFrame(work->titleSprite.vertices, frame);

    work->selected = 0;
    for (i = 0; i < 4; i++)
    {
        item = &work->items[i];
        if (i == work->selected)
            item->state = 0;
        else
            item->state = 8;
        item->deselectFrame = 0;
        switch (i)
        {
        case 0:
            choice = 0;
            break;
        case 1:
            choice = 2;
            break;
        case OPROOT_ITEM_CONFIG:
            choice = 4;
            break;
        case OPROOT_ITEM_RETURN_TO_GAME_SELECT:
            choice = 0x19;
            break;
        }
        frame = bpTexGetFrame(atlas, choice);
        bpTexSetQuadFrame(work->items[i].sprites[0].vertices, frame);
        switch (i)
        {
        case 0:
            choice = 1;
            break;
        case 1:
            choice = 3;
            break;
        case OPROOT_ITEM_CONFIG:
            choice = 5;
            break;
        case OPROOT_ITEM_RETURN_TO_GAME_SELECT:
            choice = 0x1a;
            break;
        }
        frame = bpTexGetFrame(atlas, choice);
        bpTexSetQuadFrame(work->items[i].sprites[1].vertices, frame);
        switch (i)
        {
        case 0:
            choice = 6;
            break;
        case 1:
            choice = 7;
            break;
        case OPROOT_ITEM_CONFIG:
            choice = 8;
            break;
        case OPROOT_ITEM_RETURN_TO_GAME_SELECT:
            choice = 0x1b;
            break;
        }
        frame = bpTexGetFrame(atlas, choice);
        bpTexSetQuadFrame(work->items[i].sprites[2].vertices, frame);
    }

    work->cursor.fadeFrame = 0;
    work->cursor.unused04 = 0;
    frame = bpTexGetFrame(atlas, 0x22);
    bpTexSetQuadFrame(work->cursor.sprites[0].vertices, frame);
    choice = 0x23;
    frame = bpTexGetFrame(atlas, choice);
    bpTexSetQuadFrame(work->cursor.sprites[1].vertices, frame);

    work->selected2 = 0;
    for (i = 0; i < 2; i++)
    {
        item = &work->items2[i];
        if (i == work->selected2)
            item->state = 0;
        else
            item->state = 8;
        item->deselectFrame = 0;
        switch (i)
        {
        case 0:
            choice = 0x1c;
            break;
        case 1:
            choice = 0x1e;
            break;
        }
        frame = bpTexGetFrame(atlas, choice);
        bpTexSetQuadFrame(work->items2[i].sprites[0].vertices, frame);
        switch (i)
        {
        case 0:
            choice = 0x1d;
            break;
        case 1:
            choice = 0x1f;
            break;
        }
        frame = bpTexGetFrame(atlas, choice);
        bpTexSetQuadFrame(work->items2[i].sprites[1].vertices, frame);
    }

    work->triangle[0].u.els.u = 0;
    work->triangle[0].u.els.v = 0;
    work->triangle[0].u.els.recipZ = inverseZ;
    work->triangle[0].u.els.scrVertex.z = 0;
    work->triangle[1].u.els.u = 0;
    work->triangle[1].u.els.v = 0;
    work->triangle[1].u.els.recipZ = inverseZ;
    work->triangle[1].u.els.scrVertex.z = 0;
    work->triangle[2].u.els.u = 0;
    work->triangle[2].u.els.v = 0;
    work->triangle[2].u.els.recipZ = inverseZ;
    work->triangle[2].u.els.scrVertex.z = 0;
    work->bgClocks[0] = 0;
    work->bgClocks[1] = 0;
    work->bgClocks[2] = 0;
    work->clocks[0] = 0;
    work->clocks[1] = 0;
    work->clocks[2] = 0;
    work->clocks[3] = 0;
    work->clocks[4] = 0;
    work->clocks[5] = 0;
    work->flags |= OPMENU_INTRO;
    opMenuStartEntrance();
    work->flags |= OPMENU_ACTIVE;
}
#pragma pop

// FUN_0026da10
void opMenuStop(void)
{
    OpMenuWork* work;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    opMenuSelectItem(0);
    opMenuSelectSecondItem(0);
    opMenuShowGameList();
    work->flags &= ~OPMENU_ACTIVE;
}

// FUN_0026DA90
void opMenuSelectItem(s32 index)
{
    OpMenuWork* work;
    OpMenuItem* item;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    work->items[index].state = 8;
    item = &work->items[index];
    work->items[work->selected].deselectFrame = 0;
    work->selected = index;
    item->state = 0;
    item->deselectFrame = 0;
}

// FUN_0026DB30
void opMenuSelectSecondItem(s32 index)
{
    OpMenuWork* work;
    OpMenuItem* item;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    work->items2[index].state = 8;
    item = &work->items2[index];
    work->items2[work->selected2].deselectFrame = 0;
    work->selected2 = index;
    item->state = 0;
    item->deselectFrame = 0;
}

// FUN_0026dbd0
void opMenuShowMainList(void)
{
    K_ASSERT(sOpMenu != NULL, 0x87);
    sOpMenu->flags |= OPMENU_SHOW_MAIN_LIST;
}

// FUN_0026DC20
void opMenuShowGameList(void)
{
    K_ASSERT(sOpMenu != NULL, 0x87);
    sOpMenu->flags &= ~OPMENU_SHOW_MAIN_LIST;
}

// FUN_0026dc70
void opMenuStartEntrance(void)
{
    OpMenuWork* work;

    K_ASSERT(sOpMenu != NULL, 0x87);
    work = sOpMenu;
    work->entranceFrame = 0;
    work->flags |= OPMENU_ENTRANCE;
}

// FUN_0026dcc0
u32 opMenuIsIntroPlaying(void)
{
    K_ASSERT(sOpMenu != NULL, 0x87);
    return sOpMenu->flags & OPMENU_INTRO;
}

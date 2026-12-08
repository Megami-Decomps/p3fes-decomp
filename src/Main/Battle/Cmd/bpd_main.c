#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/btlUnit.h"
#include "Battle/battle.h"
#include "Battle/btlTarget.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "libm.h"
#include "Kosaka/k_assert.h"
#include "rw/rwcore.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bpd_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Battle/btlTargetGeometry.h"
#include "Main/Battle/Data/datUnit.h"


/* 0x1264 bytes. One battle-result card slot; sfl_card.c walks the same array. */
typedef struct BpdCardSlot
{
    u32 unk_00;         // 0x0000
    u32 flags;          // 0x0004
    u8  unk_08[0x10];   // 0x0008
    s32 index;          // 0x0018
    u8  unk_1c[0x1248]; // 0x001c
} BpdCardSlot;          // 0x1264

/* Work area of the battle-result card list (sBpd664). Only initialised fields are named. */
typedef struct BpdCardWork
{
    BpdCardSlot slots[16]; // 0x0000
    u8  unk_12640[0x1c];   // 0x12640
    u32 unk_1265c;         // 0x1265c
    u32 unk_12660;         // 0x12660
    u8  unk_12664[0x18];   // 0x12664
    u32 unk_1267c;         // 0x1267c
    u8  unk_12680[0x04];   // 0x12680
    u32 unk_12684;         // 0x12684
    u8  unk_12688[0x120];  // 0x12688
    u32 unk_127a8;         // 0x127a8
    u8  unk_127ac[0xd4];   // 0x127ac
    u32 unk_12880;         // 0x12880
} BpdCardWork;             // 0x12884

/* Frame info of a texture atlas entry (bpTexGetFrame result). */
typedef struct BpdFrameInfo
{
    u32 unk_00; // 0x00
    u32 unk_04; // 0x04
    u32 unk_08; // 0x08
    s32 width;  // 0x0c
    s32 height; // 0x10
} BpdFrameInfo;



static u32* sBpd664;

RwRaster* bpTexGetFrameRaster(void* frame);
void bpTexSetQuadFrame(void* destination, void* frame);

// FUN_00252e90
void bpdEnable(void)
{
    K_ASSERT(gBpdMainWork != NULL, 0x25);
    gBpdMainWork->flags |= 1;
}

// FUN_00252ee0
void bpdDisable(void)
{
    K_ASSERT(gBpdMainWork != NULL, 0x25);
    gBpdMainWork->flags &= ~1;
}

/* Collect the screen positions of the downed units for the down markers.
 * When enabled counts a 0xf-flip blink frame, and for every unit with flags3 & 8 whose status-marker point projects
 * on screen (btlUnitGetStatusMarkerPoint, btlTargetFindInRange) and datCalcChkBadStatus(DOWN) stores an entry (unit
 * id, screen x/y, alpha from ... */
// FUN_00252F30
void bpdUpdate(void)
{
    void* texture;
    s32 i;
    BtlUnit* unit;
    BpdPanelWork* work;
    BpdFrameInfo* frame;
    Battle* battle;
    BtlUnitList* list;
    s32 hit;
    s32 count;
    f32 offsetY;
    f32 alpha;
    f32 x;
    f32 y;
    f32 width;
    f32 height;
    s32 index;
    struct
    {
        RwV4d rect;
        u8 unk_10[0x10];
        RwV3d projected;
        f32 unk_2c;
        RwV2d screen;
        u32 unk_38;
        RwRGBA color;
    } layout;

    K_ASSERT(gBpdMainWork != NULL, 0x25);
    work = gBpdMainWork;
    texture = bpResGetTexture(1);
    battle = (Battle*)gBtl;
    if (((~work->flags & 2) == 0) && ((~work->flags & 1) == 0))
    {
        work->frame = work->frame + 1;
        work->frame = work->frame % 0xf;
        count = 0;
        for (i = 0; i < 4; i++)
        {
            list = &battle->unitLists[i];
            for (unit = list->head; unit != NULL; unit = unit->next)
            {
                if ((~unit->flags3 & 8) == 0)
                {
                    btlUnitGetStatusMarkerPoint(unit, &layout.projected);
                    hit = btlTargetFindInRange(&layout.projected, &layout.screen);
                    if ((hit != 0) && (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) != 0))
                    {
                        BpdPanelEntry* entry;
                        entry = &work->entries[count];
                        entry->id = unit->id;
                        entry->x = layout.screen.x;
                        entry->y = layout.screen.y;
                        entry->alpha = (f32)btlUnitGetDrawColor(unit)->a / 255.0f;
                        count++;
                    }
                }
            }
        }
        work->count = count;
        for (index = 0; index < work->count; index++)
        {
            BpdPanelEntry* entry;
            entry = &work->entries[index];
            x = entry->x;
            y = entry->y;
            alpha = entry->alpha;
            offsetY = 3.0f * sinf(3.1415927f * (((f32)work->frame / 15.0f) * 2.0f));
            frame = bpTexGetFrame(texture, 0x4c);
            width = (f32)frame->width;
            layout.rect.x = x - width / 2.0f;
            height = (f32)frame->height;
            layout.rect.y = offsetY + ((y - height / 2.0f) - 10.0f);
            layout.rect.z = width;
            layout.rect.w = height;
            bpTexSetQuadRect(&entry->slot, &layout.rect.x);
            layout.color.r = 0xff;
            layout.color.g = 0xff;
            layout.color.b = 0xff;
            layout.color.a = (u8)(255.0f * alpha);
            bpTexSetQuadColor(&entry->slot, &layout.color.r);
        }
    }
}

/* Draw the down-status markers.
 * Draws one quad per entry with atlas frame 0x4c when flags & 3. */
// FUN_002532B0
void bpdDraw(void)
{
    void* texture;
    RwRaster* raster;
    BpdPanelWork* work;
    s32 index;
    BpdPanelEntry* entry;
    BpdFrameInfo* frame;

    K_ASSERT(gBpdMainWork != NULL, 0x25);
    work = gBpdMainWork;
    texture = bpResGetTexture(1);
    if (((~work->flags & 2) == 0) && ((~work->flags & 1) == 0))
    {
        frame = bpTexGetFrame(texture, 0x4c);
        raster = bpTexGetFrameRaster(frame);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        for (index = 0; index < work->count; index++)
        {
            entry = &work->entries[index];
            RwIm2DRenderTriangle(entry->slot.vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(entry->slot.vertices, 4, 0, 2, 3);
        }
    }
}

// FUN_00253410
void bpd00253410(void)
{
    BpdPanelWork* work;
    BpdFrameInfo* frame;
    s32 i;

    K_ASSERT(gBpdMainWork != NULL, 0x25);
    work = gBpdMainWork;
    frame = bpTexGetFrame(bpResGetTexture(1), 0x4c);
    for (i = 0; i < 10; i++)
    {
        bpTexSetQuadFrame(&work->entries[i].slot, frame);
    }
    work->count = 0;
    work->flags |= 2;
}

/* Removing this loses FUN_002534d0 (MATCH nd0 -> MISMATCH nd16) - measured W161. */
#pragma opt_loop_invariants on
// FUN_002534D0
void FUN_002534d0(void* memory)
{
    BpdCardWork* work;
    s32 i;

    work = (BpdCardWork*)memory;
    work->slots[0].unk_00 = 0;
    work->unk_1267c = 0;
    work->unk_12684 = 0;
    work->unk_1265c = 0;
    work->unk_12660 = 0;
    work->unk_127a8 = 0;
    for (i = 0; i < 0x10; i++)
    {
        work->slots[i].flags = 0;
        work->slots[i].index = i;
    }
    work->unk_12880 = 0x100;
    sBpd664 = memory;
}
#pragma opt_loop_invariants off

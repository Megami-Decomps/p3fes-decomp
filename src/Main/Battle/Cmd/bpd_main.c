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


/* Frame info of a texture atlas entry (bpTexGetFrame result). */
typedef struct BpdFrameInfo
{
    u32 unk_00; // 0x00
    u32 unk_04; // 0x04
    u32 unk_08; // 0x08
    s32 width;  // 0x0c
    s32 height; // 0x10
} BpdFrameInfo;




RwRaster* bpTexGetFrameRaster(void* frame);
void bpTexSetQuadFrame(void* destination, void* frame);

// FUN_00252e60
void bpdInit(BpdPanelWork* work)
{
    work->flags = 0;
    work->frame = 0;
    gBpdMainWork = work;
}
/* Recovered battle-misc harvest: 0x00252E80-0x002534D0 */
// FUN_00252E80


void bpdShutdown(void)



{

  gBpdMainWork = 0;

  return;

}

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

// Provisional name: 'slots' = the ten down-marker quads (atlas 1 frame 0x4c): sets them once the panel archive is loaded; the word 'Load' is the call site's (after the archive finished)
// FUN_00253410
void bpdLoadSlots(void)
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


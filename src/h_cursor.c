#include "h_cursor.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"

void* H_Cursor_UpdateTask(KwlnTask* hcursorTask);
/* measured: loop invariants on hoists the rwGlobals page address out of the vertex loop (edit instructions 84 -> 3). */
#pragma push
#pragma opt_loop_invariants on
/* Draw callback of the 'H CURSOR Draw' task: sets the 2D render states and, when shouldDraw is set, draws the
 * cursor's coloured rectangle (a 4-vertex strip from pos and rect, z shifted by zOffset); state 2 ends the task. */
// FUN_00100230
void* H_Cursor_UpdateTask(KwlnTask* hcursorTask)
{
    HCursorWork* work = hcursorTask->workData;
    f32 recipZ;
    s16 i;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(0xb, 9);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(1, 0);
    if (work->shouldDraw == 0) {
        return NULL;
    }
    switch (work->state) {
    case 0:
    case 1:
        recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
        for (i = 0; i < 4; i++) {
            work->vertices[i].u.els.scrVertex.z = RwIm2DGetNearScreenZ() - work->zOffset;
            work->vertices[i].u.els.recipZ = recipZ;
            work->vertices[i].u.els.color.r = work->colors[i].r;
            work->vertices[i].u.els.color.g = work->colors[i].g;
            work->vertices[i].u.els.color.b = work->colors[i].b;
            work->vertices[i].u.els.color.a = work->colors[i].a;
        }
        work->vertices[0].u.els.scrVertex.x = work->pos.x;
        work->vertices[0].u.els.scrVertex.y = work->pos.y;
        work->vertices[1].u.els.scrVertex.x = work->pos.x + (f32)work->rect.w;
        work->vertices[1].u.els.scrVertex.y = work->pos.y;
        work->vertices[2].u.els.scrVertex.x = work->pos.x;
        work->vertices[2].u.els.scrVertex.y = work->pos.y + (f32)work->rect.h;
        work->vertices[3].u.els.scrVertex.x = work->pos.x + (f32)work->rect.w;
        work->vertices[3].u.els.scrVertex.y = work->pos.y + (f32)work->rect.h;
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->vertices, 4);
        work->state = 1;
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return NULL;
}
#pragma pop

/* Returns the ADDRESS of the cursor's shouldDraw word (the one the draw tests); callers store 0 / 1 through the result, so it is not a predicate. */
// FUN_00100570
u32* H_Cursor_GetShouldDrawPtr(KwlnTask* hcursorTask)
{
    return &((HCursorWork*)hcursorTask->workData)->shouldDraw;
}

// FUN_00100580
void H_Cursor_DestroyTask(KwlnTask* hcursorTask)
{
    RwFree(hcursorTask->workData);
}

/* Creates the 'H CURSOR Draw' task: a rectangle cursor at `pos` of size `rect`, all four corners one colour, drawn
 * from the start (its users are the calendar's debug cursors, datCalendar.c). */
// FUN_001005b0
KwlnTask* H_Cursor_CreateTask(KwlnTask* parent, f32 zOffset, RwV2d pos, RwRect rect, RwRGBA color)
{
    HCursorWork* work;
    KwlnTask* task;
    RwRect _rect;

    _rect = rect;

    work = RwCalloc(1, sizeof(HCursorWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent,
                          "H CURSOR Draw",
                          KWLN_PRIO_ETC_DRAW,
                          H_Cursor_UpdateTask,
                          H_Cursor_DestroyTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }

    work->zOffset = zOffset;
    work->pos = pos;
    work->rect = _rect;
    work->colors[0] = color;
    work->colors[1] = color;
    work->colors[2] = color;
    work->colors[3] = color;
    work->shouldDraw = true;

    return task;
}

// FUN_00100710
void H_Cursor_SetPos(KwlnTask* hcursorTask, RwV2d pos)
{
    ((HCursorWork*)hcursorTask->workData)->pos = pos;
}

// FUN_00100740
void H_Cursor_SetRect(KwlnTask* hcursorTask, RwRect rect)
{
    ((HCursorWork*)hcursorTask->workData)->rect = rect;
}

// FUN_00100770
void H_Cursor_SetZOffset(KwlnTask* hcursorTask, f32 zOffset)
{
    ((HCursorWork*)hcursorTask->workData)->zOffset = zOffset;
}

// FUN_00100780
void H_Cursor_SetColor(KwlnTask* hcursorTask, RwRGBA color)
{
    HCursorWork* work;
    work = (HCursorWork*)hcursorTask->workData;

    work->colors[0] = color;
    work->colors[1] = color;
    work->colors[2] = color;
    work->colors[3] = color;
}

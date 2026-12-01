#include "Kosaka/k_view.h"
#include "rw/rwplcore.h"
#include "Kernel/Kwln/kwln.h"
#include "libm.h"





#include "Kosaka/k_window.h"
#include "rw/rwcore.h"
#include "h_dbprt.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_lbox.h"
#include "libc.h"
extern void H_Dbprt_Fmt3D(RwV2d pos, const char* fmt, ...);
extern void H_Dbprt_FmtCol3D(RwV2d pos, RwRGBA color, const char* fmt, ...);
extern const char sKLboxSourceFile[];
void func_001a3c30(KwlnTask* task);
KWindowEntry* func_001a4330(KwlnTask* task, s32 id);

static inline KWindowManagerWork* KWindow_GetManager(KwlnTask* task)
{
    return (KWindowManagerWork*)task->workData;
}
// FUN_001A3F20
u32 func_001a3f20(KwlnTask* task, const char* name)
{
    KWindowManagerWork* manager;
    KWindowEntry* entry;
    KWindowEntry** link;

    manager = KWindow_GetManager(task);
    entry = (KWindowEntry*)RwCalloc(1, sizeof(KWindowEntry),
                                    rwMEMHINTDUR_GLOBAL);
    if (entry == NULL)
    {
        K_Assert(sKLboxSourceFile, 0x31b);
    }

    strcpy(entry->name, name);
    entry->type = 0;
    entry->id = manager->nextId;
    manager->nextId++;
    link = &manager->entries;
    while (*link != NULL)
    {
        entry->previous = *link;
        link = &(*link)->next;
    }
    *link = entry;
    manager->entryCount++;
    func_001a3c30(task);
    return (u32)entry->id;
}

// FUN_001A4010
char* func_001a4010(KwlnTask* task, s32 id)
{
    KWindowEntry* entry;

    entry = func_001a4330(task, id);
    if (entry == NULL)
    {
        return NULL;
    }
    return entry->name;
}









 





/*
 * The task below owns the small text/value editor used by the debug window.
 * Its work area is deliberately kept separate from KWindowTaskWork above:
 * the retail task stores the manager at KwlnTask::workData and all offsets
 * below are relative to that manager block.
 */

















 







// FUN_001A4050
void sdkLboxSetCallback(KwlnTask* task, u32 id, KWindowEntryCallback callback)
{
    KWindowEntry* entry;

    entry = (KWindowEntry*)func_001a4330(task, id);
    if (entry != NULL)
    {
        entry->callback = callback;
    }
}
// FUN_001A4090
void func_001a4090(KwlnTask* task, u32 id, const char* text)
{
    KWindowEntry* entry;

    entry = (KWindowEntry*)func_001a4330(task, id);
    if (entry != NULL && entry->type == 0)
    {
        entry->type = 1;
        if (text != NULL)
        {
            strcpy(entry->text, text);
        }
        func_001a3c30(task);
    }
}

// FUN_001A4110
void func_001a4110(KwlnTask* task, u32 id, s32 value, s32 minValue,
                   s32 maxValue, s32 flags)
{
    KWindowEntry* entry;

    entry = (KWindowEntry*)func_001a4330(task, id);
    if (entry != NULL && entry->type == 0)
    {
        entry->type = 3;
        entry->intValue = value;
        entry->minValue = minValue;
        entry->maxValue = maxValue;
        entry->flags = flags;
        func_001a3c30(task);
    }
}

// FUN_001A41B0
/* The value slot of a list entry. What it holds is the user's business (a number, a 16-bit resource id, a node
 * pointer: the field editors in k_vpad.c use all three), hence void*. */
void* sdkLboxGetValuePtr(KwlnTask* task, u32 id)
{
    KWindowEntry* entry;

    entry = func_001a4330(task, id);
    if (entry == NULL)
    {
        return NULL;
    }
    return &entry->intValue;
}

// FUN_001A41F0
void func_001a41f0(KwlnTask* task, u32 id, s32 value)
{
    KWindowEntry* entry;

    entry = (KWindowEntry*)func_001a4330(task, id);
    if (entry != NULL && entry->type == 0)
    {
        entry->type = 2;
        entry->intValue = value;
        entry->minValue = 0;
        entry->maxValue = 1;
        func_001a3c30(task);
    }
}

// FUN_001A4260
void func_001a4260(KwlnTask* task, u32 id, s32 value, s32 minValue,
                   s32 maxValue)
{
    KWindowEntry* entry;

    entry = (KWindowEntry*)func_001a4330(task, id);
    if (entry != NULL && entry->type == 0)
    {
        entry->type = 4;
        entry->floatValue = (f32)value;
        entry->minValue = minValue;
        entry->maxValue = maxValue;
        func_001a3c30(task);
    }
}

// FUN_001A42F0
f32* func_001a42f0(KwlnTask* task, u32 id)
{
    KWindowEntry* entry;

    entry = (KWindowEntry*)func_001a4330(task, id);
    if (entry == NULL)
    {
        return NULL;
    }
    return &entry->floatValue;
}

// FUN_001A4330
KWindowEntry* func_001a4330(KwlnTask* task, s32 id)
{
    KWindowEntry* entry;

    entry = KWindow_GetManager(task)->entries;
    if (id == -1)
    {
        return NULL;
    }
    while (entry->id != id)
    {
        entry = entry->next;
    }
    return entry;
}

// FUN_001A4380
void func_001a4380(KwlnTask* task, s32 id)
{
    KWindowManagerWork* manager;
    KWindowEntry* entry;
    manager = KWindow_GetManager(task);
    entry = manager->entries;
    if (id == -1)
    {
        entry = NULL;
    }
    else
    {
        while (entry->id != id)
        {
            entry = entry->next;
        }
    }
    if (entry == NULL)
    {
        return;
    }

    if (entry->previous != NULL)
    {
        entry->previous->next = entry->next;
    }
    else
    {
        manager->entries = entry->next;
    }
    if (entry->next != NULL)
    {
        entry->next->previous = entry->previous;
    }
    RwFree(entry);
    manager->entryCount--;
    if (manager->entryCount == 0)
    {
        manager->entries = NULL;
        manager->cursor = 0;
        manager->firstVisible = 0;
    }
    else if (manager->entryCount < manager->visibleRows)
    {
        if (manager->cursor + manager->firstVisible >=
            manager->entryCount)
        {
            manager->cursor = manager->entryCount - 1;
            manager->firstVisible = 0;
        }
    }
    func_001a3c30(task);
}

// FUN_001A44A0
void func_001a44a0(KwlnTask* task)
{
    KWindowManagerWork* manager;
    KWindowEntry* entry;
    KWindowEntry* next;

    manager = (KWindowManagerWork*)task->workData;
    entry = manager->entries;
    while (entry != NULL)
    {
        next = entry->next;
        RwFree(entry);
        entry = next;
    }
    manager->entryCount = 0;
    manager->cursor = 0;
    manager->firstVisible = 0;
}

/* measured: staged firstVisible/cursor loads need opt_propagation off (nd 3 -> 0). */
#pragma push
#pragma opt_propagation off
// FUN_001A4510
s32 func_001a4510(KwlnTask* task)
{
    KWindowManagerWork* manager;
    KWindowEntry* entry;
    s32 firstVisible;
    s32 cursor;
    s32 index;
    s32 i;

    manager = (KWindowManagerWork*)task->workData;
    entry = manager->entries;
    firstVisible = manager->firstVisible;
    cursor = manager->cursor;
    index = cursor + firstVisible;
    if (index >= manager->entryCount)
    {
        return -1;
    }
    for (i = 0; i < index; i++)
    {
        entry = entry->next;
    }
    return entry->id;
}
#pragma pop
#pragma opt_propagation reset

// FUN_001a4580
void K_View_SetFov(RwCamera* camera, f32 fov)
{
    RwV2d viewWindow;

    viewWindow.y = tanf(DEG_TO_RAD(fov) / 2.0f);
    viewWindow.x = 1.3333334f * viewWindow.y;

    RwCameraSetViewWindow(camera, &viewWindow);
}

// FUN_001a4600
f32 K_View_GetFov(RwCamera* camera)
{
    f32 x;
    RwV2d* viewWindow;

    viewWindow = &camera->viewWindow;

    // Retained unused retail call; removing it changes the matched instruction sequence.
    atanf(viewWindow->x);
    x = atanf(viewWindow->y) * 2.0f;

    return RAD_TO_DEG(x);
}

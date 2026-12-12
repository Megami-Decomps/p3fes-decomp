#ifndef KOSAKA_K_LBOX_H
#define KOSAKA_K_LBOX_H

#include "Utils.h"
#include "Kosaka/k_window.h"
/* The list-box task (sdkLbox*): the manager lives in KwlnTask::workData, its entries form a doubly linked list. */
typedef void (*KWindowEntryCallback)(void* value);
/* KWindowEntry::type / KWindowEntryDescriptor::type: the entry kind. The draw code prints the false / true text for ON_OFF, the integer format for INT and the
 * float format for FLOAT; the update task toggles ON_OFF and counts INT up to maxValue. */
typedef enum KlboxEntryType
{
    KLBOX_ENTRY_LABEL = 0,
    KLBOX_ENTRY_TEXT = 1,
    KLBOX_ENTRY_ON_OFF = 2,
    KLBOX_ENTRY_INT = 3,
    KLBOX_ENTRY_FLOAT = 4
} KlboxEntryType;
typedef struct KWindowEntry
{
    s32 id;                         /* 0x000 */
    s32 type;                       /* 0x004. 0 label, 1 text, 2 on/off, 3 integer, 4 float */
    char name[0x100];               /* 0x008 */
    char text[0x100];               /* 0x108 */
    s32 intValue;                   /* 0x208 */
    f32 floatValue;                 /* 0x20c */
    s32 minValue;                   /* 0x210 */
    s32 maxValue;                   /* 0x214 */
    s32 flags;                      /* 0x218 */
    KWindowEntryCallback callback;  /* 0x21c */
    void* callbackValue;            /* 0x220 */
    struct KWindowEntry* previous;  /* 0x224 */
    struct KWindowEntry* next;      /* 0x228 */
} KWindowEntry;
/* One row of a list box's descriptor table (sdkLboxAddDescriptors reads count of them). The fields after
 * `type` follow KWindowEntry: type 1 reads `text`, type 2 `value`, type 3 `value`, `minValue`, `maxValue`
 * and `flags`, type 4 `value`, `minValue` and `maxValue`; type 0 is a bare label. `callback` is optional. */
typedef struct KWindowEntryDescriptor
{
    const char* name;               /* 0x00 */
    s32 type;                       /* 0x04 */
    const char* text;               /* 0x08 */
    s32 value;                      /* 0x0c */
    s32 minValue;                   /* 0x10 */
    s32 maxValue;                   /* 0x14 */
    s32 flags;                      /* 0x18 */
    KWindowEntryCallback callback;  /* 0x1c */
} KWindowEntryDescriptor;
typedef struct KWindowManagerWork
{
    s32 state;                      /* 0x00 */
    u32 flags;                      /* 0x04 */
    s32 mode;                       /* 0x08 */
    u32 request;                    /* 0x0c */
    s32 x;                          /* 0x10 */
    s32 y;                          /* 0x14 */
    s32 width;                      /* 0x18 */
    s32 height;                     /* 0x1c */
    RpAtomic* renderData;               /* 0x20 */
    RpMaterial* colorData;                /* 0x24 */
    KwlnTask* windowTask;           /* 0x28 */
    s32 cursor;                     /* 0x2c. Highlighted row inside the window */
    s32 firstVisible;               /* 0x30. Index of the first entry drawn */
    s32 visibleRows;                /* 0x34 */
    s32 entryCount;                 /* 0x38 */
    KWindowEntry* entries;          /* 0x3c */
    s32 nextId;                     /* 0x40 */
} KWindowManagerWork;

void sdkLboxRemoveEntry(KwlnTask* task, s32 id);
void sdkLboxSetEntryInt(KwlnTask* task, u32 id, s32 value, s32 minValue, s32 maxValue, s32 flags);

u32 sdkLboxAddEntry(KwlnTask* task, const char* name);
char* sdkLboxGetEntryName(KwlnTask* task, s32 id);
KwlnTask* sdkLboxCreate(KwlnTask* parent, u32 x, u32 y);
void sdkLboxAddDescriptors(KwlnTask* task, const KWindowEntryDescriptor* descriptors, u32 count);
void sdkLboxSetRequest(KwlnTask* task, u32 request);
void* sdkLboxGetValuePtr(KwlnTask* task, u32 id);
f32* sdkLboxGetFloatValuePtr(KwlnTask* task, u32 id);

/* KWindowManagerWork.state. */
enum KListBoxState {
    K_LIST_BOX_WAIT_WINDOW = 2,
    K_LIST_BOX_INPUT = 3,
    K_LIST_BOX_STOP = 5,
};

#endif
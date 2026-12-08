#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "include_asm.h"
#include "temporary.h"
#include "fr_font_internal.h"
#include "frFont.h"
#include "itfMesManager.h"
#include "h_maestro.h"
#include "itfMesCallees.h"
#include "Main/Battle/Data/datCalc.h"
#include "Script/scr.h"
#include "Script/scrTraceCode.h"
#include "Kosaka/k_assert.h"
#include "h_pad.h"
#include "h_snd.h"
#include "Main/g_data.h"
#include "Kernel/h_malloc.h"
#include "h_cutin.h"
#include "libm.h"
#include "dds3Process.h"
#include "Event/Fcl/fclPublic.h"
#include "pcId.h"
#include "g_flags.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
typedef struct ItfMesFrame
{
    u8 unk_00[0x04];
    s32 y;      // 0x04
    u8 unk_08[0x04];
    u32 rgba;   // 0x0c
} ItfMesFrame;

typedef struct ItfMesWindowOwner
{
    u8 unk_00[0x08];
    ItfMesFrame* frame; // 0x08
} ItfMesWindowOwner;

typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern ItfMesEntry* DAT_00958be8[];


typedef char ItfMesName[0x20];
extern ItfMesName DAT_00959870[];
extern ItfMesName DAT_00958bf0[];
extern s8 DAT_00959eb0[];

#define ITFMES_HANDLE_STRIDE            0x34
#define ITFMES_HANDLE_ACTIVE_MES_OFFSET 0x2c

typedef struct ItfMesHandleSystem
{
    u8 bytes[0x100]; // Interpreted as an array of ItfMesHandleSlot
} ItfMesHandleSystem;

typedef struct ItfMesTextWork
{
  u8 unknown_00[0x10];
  u32 flags;
  u16 unknown_14;
  s16 lineStart;
  s16 lineEnd;
} ItfMesTextWork;


typedef struct ItfMesChoiceWork
{
  u8 unknown_00[0x26];
  s16 count;
  ItfMesChoiceEntry entries[15];
} ItfMesChoiceWork;

static ItfMesHandleSystem sItfMesHandleSystem;

extern u32 gp0xffffb930;




/* Region 0x390000-0x3CFFFF recovered prototypes */
s32 itfMesMngInitialize(BmdHeader* bmdHeader);
u32 itfMesMngCheckBmdMagic(BmdHeader* bmdHeader);
u32 itfMesMngRequestMessage(s32,s32,u16);
void FUN_003a37c0(s32 handle, u32 choiceIndex);
u32 FUN_003a4360(u32,int);
void itfMesApplyRelocs(int output, int source, int end, u32 length);
void FUN_003a67e0(ItfMes* object);
void FUN_003a7cb0(ItfMesSelection* selection, int delta);
s32 FUN_003a7d60(ItfMesSelection* selection);
void FUN_003a8350(ItfMes* object);
void itfMesListEnableVisible(FrFontLineLayout* line);
extern u32 frFontMaskFlags(u32 flags);
extern void frFontResetLineSpacing(void);
extern void frFontSetLineSpacing(s32 pending);
FrFontLineLayout* thunk_FUN_003a628c(FrFontLineLayout* line);
s32 FUN_003a62e0(FrFontLineLayout* first, FrFontLineLayout* last);
void FUN_003a5980(ItfMes* object);
u8* FUN_003a6030(ItfMes* object);
void FUN_003a62b0(FrFontLineLayout* line, ItfMesRow* row);
static void FUN_003a6380();
void FUN_003a6e30(ItfMes* object);
void FUN_003a7120(ItfMes* object);
void FUN_003a7dd0(ItfMes* object);
void FUN_003a7e90(ItfMes* object);
void FUN_003a8080(ItfMes* object);
u32 FUN_003a8440(void);
u32 itfMesFlushPending(void);
void FUN_003a8530(void);

/* Region call-cast macros */

/* declarations hoisted from between function bodies */



extern s16 DAT_006a2080[];

extern const char* PTR_s_Sayonara_006a24d0[][4];
extern u32 FUN_0017c860(s32 index);
extern u32 gp0xffffa7d0;
extern u32 gp0xffffa7d4;
extern u8 gp0xffffa7d8[4];
extern u8 gp0xffffa7dc[4];
extern u8 gp0xffffa7e0[4];
extern u32 gp0xffffa7e8;
extern u32 gp0xffffa7f0;
extern u8 gp0xffffb934[4];
extern u32 gp0xffffb938;
extern u32 gp0xffffb93c;
extern void FUN_003bb060(u16,u16);

// FUN_003A2150
u32 FUN_003a2150(void)
{
    s32 index;
    s32 handle;
    ItfMes* object;
    ItfMesRow* row;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x202);
    handle = scrGetIntPara(0);
    row = &object->row;
    if (row->state == 0) {
        FUN_003a4360(index, 4);
        if (itfMesMngRequestMessage(index, handle, 0) == 0) {
            return 1;
        }
    } else if (row->state < 0) {
        row->state = 0;
        return 1;
    }
    return 0;
}
// FUN_003A2260
u32 FUN_003a2260(void)
{
    s32 index;
    s32 handle;
    s32 result;
    ItfMes* object;
    ItfMesRow* row;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x231);
    handle = scrGetIntPara(0);
    row = &object->row;
    if (row->state == 0) {
        FUN_003a4360(index, 6);
        itfMesMng003a3e10(index, 0x200000);
        result = itfMesMngRequestMessage(index, handle, 0);
        FUN_003c9570(index);
        FUN_003a5210(index, 0, 0, 0x20, 0);
        if (result == 0) {
            return 1;
        }
    } else if (row->state < 0) {
        if (row->state == -1) {
            FUN_003a2a30(index);
            FUN_003a3420(index, 0);
            row->state = -2;
        } else if ((object->flags & 0x300) == 0) {
            FUN_003a4360(index, 4);
            FUN_003a6900(&object->label, 1);
            FUN_003a6930(&object->row, 1);
            FUN_003a69d0(&object->box);
            itfMesMng003a3e90(index, 0x400000);
            row->state = 0;
            return 1;
        }
    }
    return 0;
}
// FUN_003A2440
u32 FUN_003a2440(void)
{
    s32 index;
    s32 handle;
    s32 result;
    ItfMes* object;
    ItfMesRow* row;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x272);
    handle = scrGetIntPara(0);
    row = &object->row;
    if (row->state == 0) {
        FUN_003a4360(index, 7);
        itfMesMng003a3e10(index, 0x200000);
        result = itfMesMngRequestMessage(index, handle, 0);
        FUN_003c9570(index);
        FUN_003a5210(index, 1, 5, 0x20, 0);
        if (result == 0) {
            return 1;
        }
    } else if (row->state < 0) {
        row->state = 0;
        return 1;
    }
    return 0;
}
// FUN_003A2580
s8 FUN_003a2580(s32 index)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x2bd);
    return object->row.state;
}
// FUN_003A25F0
void FUN_003a25f0(s32 index, u8 state)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x2d8);
    object->row.state = state;
}
// FUN_003A2660
u32 FUN_003a2660(void)
{
    s32 index;
    s32 handle;
    ItfMes* object;
    ItfMesSelection* selection;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x3a9);
    handle = scrGetIntPara(0);
    selection = &object->selection;
    if (selection->state == 0) {
        FUN_003a37c0(index, handle);
    } else if (selection->state < 0) {
        selection->state = 0;
        scrSetIntReturnVal(selection->cursor);
        FUN_003a3ab0(index);
        return 1;
    }
    return 0;
}
// FUN_003A2750
s16 FUN_003a2750(s32 index)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x424);
    return object->selection.state;
}
// FUN_003A27C0
void FUN_003a27c0(s32 index, u16 state)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x43a);
    object->selection.state = state;
}
// FUN_003A2830
s16 FUN_003a2830(s32 index)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x453);
    return object->selection.cursor;
}
// FUN_003A28A0
u32 itfMesCmdWindowSetHandle(void)
{
    s32 index;
    u32 handle;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    handle = scrGetIntPara(0);
    itfMesMng003a3ba0(index, handle);
    return 1;
}
// FUN_003A2900
u32 FUN_003a2900(void)
{
    s32 index;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    itfMesMngChangeWindowType(index, 4, 0);
    itfMesMng003a3e10(index, 0x200000);
    return 1;
}
// FUN_003A2970
u32 FUN_003a2970(void)
{
    s32 index;
    ItfMes* object;
    u32 phase;
    u32 done;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        done = 1;
    } else {
        object = gItfMesManager.entries[index].object;
        K_ASSERT(object != NULL, 0x4cb);
        phase = object->flags & 0x300;
        if (phase == 0x100 || phase == 0x200) {
            FUN_003a2a30(index);
        }
        done = phase == 0;
    }
    return done;
}
// FUN_003A2A30
void FUN_003a2a30(s32 index)
{
    ItfMes* object;
    u32 flags;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x4f3);
    if (object->type == 4) {
        FUN_003cf440();
    }
    flags = object->flags;
    if ((flags & 0x300) != 0) {
        object->flags &= ~0x300;
        object->flags |= 0x300;
    }
    if ((flags & 0x3000) != 0) {
        flags = object->flags;
        object->flags &= ~0x3000;
        object->flags |= 0x3000;
    }
    FUN_003a3420(index, 1);
    FUN_003a3ab0(index);
    object->flags &= ~0x200000;
}
// FUN_003A2B30
u32 itfMesCmdWindowSetValue(void)
{
  int handle;
  u32 slotIndex;
  u32 value;
  u32 format;

  handle = scrGetMesHandleIdx();
  if (handle < 0) {
    return 1;
  }
  slotIndex = scrGetIntPara(0);
  value = scrGetIntPara(1);
  format = scrGetIntPara(2);
  printf("CALL SET_MSG_VAR(INT,INT,INT) index=%d val=%d type=%d\n",slotIndex,value,format);
  slotIndex = scrGetIntPara(0);
  value = scrGetIntPara(1);
  format = scrGetIntPara(2);
  FUN_003a4010((s32)handle, (s32)slotIndex, (s32)value, format);
  return 1;
}
// FUN_003A2C10
u32 itfMesCmdWindowSetParam(void)
{
  s32 handle;
  u32 button;
  u32 entryIndex;

  handle = scrGetMesHandleIdx();
  if (handle < 0) {
    return 1;
  }
  button = scrGetIntPara(0);
  entryIndex = scrGetIntPara(1);
  FUN_003a4a70((s32)handle, (s32)button, (s32)entryIndex);
  return 1;
}
// FUN_003A2C90
ItfMesSlot* FUN_003a2c90(ItfMesEntry* entry, s32 slotIndex)
{
    ItfMesSlot* slot;
    ItfMes* old;
    ItfMes saved;
    s32 hadObject;

    hadObject = 0;
    K_ASSERT(slotIndex >= 0 && slotIndex < 4, 0x659);
    if (entry->slot[slotIndex].mes == NULL) {
        return NULL;
    }
    old = entry->object;
    if (old != NULL) {
        memcpy(&saved, old, sizeof(ItfMes));
        hadObject = 1;
    }
    slot = &entry->slot[slotIndex];
    entry->object = slot->mes;
    entry->active = slot->mes;
    if (hadObject != 0) {
        entry->object->flags = saved.flags;
        memcpy(&entry->object->box, &saved.box, sizeof(ItfMesBox));
    }
    return slot;
}

/* Retail inlines assertion line 0x66d between the caller's lines 0x6a1 and 0x6a8. */
static inline s32 itfMesInstallInFreeSlot(ItfMesEntry* entry, ItfMes* mes)
{
    s32 slot;

    K_ASSERT(entry != NULL && mes != NULL, 0x66d);
    for (slot = 0; slot < 4; slot++) {
        ItfMesSlot* entrySlot = &entry->slot[slot];
        if (entrySlot->mes == NULL) {
            entry->slot[slot].shown = mes;
            entrySlot->mes = mes;
            return slot;
        }
    }
    return -1;
}

// FUN_003a2d80
s32 itfMesMngInitialize(BmdHeader* bmdHeader)
{
    ItfMesEntry* entry;
    s32 result;
    ItfMes* mes;
    s32 slot;

    K_ASSERT(itfMesMngCheckBmdMagic(bmdHeader) == 1, 0x69d);

    entry = fmGslContPoolAlloc(&gItfMesManager.pool);
    K_ASSERT(entry != NULL, 0x6a1);

    result = entry->handle;
    mes = FUN_003a2ef0(bmdHeader);
    slot = itfMesInstallInFreeSlot(entry, mes);
    K_ASSERT(slot == 0, 0x6a8);

    FUN_003a2c90(entry, slot);
    gItfMesManager.windowCount++;
    printf("itfMesMngInitialize() type=%d\n", mes->type);
    return result;
}
// FUN_003A2EF0
ItfMes* FUN_003a2ef0(BmdHeader* bmd)
{
    ItfMes* mes;

    K_ASSERT(itfMesMngCheckBmdMagic(bmd) == 1, 0x6d3);
    if (datGetFlag(FLG_MES_RW_ALLOC) != 0) {
        mes = RwMalloc(sizeof(ItfMes), rwMEMHINTDUR_GLOBAL);
    } else {
        mes = H_Malloc(sizeof(ItfMes));
    }
    mes->bmd = NULL;
    FUN_003a42c0(mes, bmd);
    mes->flags = 0;
    mes->value = 0;
    mes->type = 0;
    mes->callback = NULL;
    FUN_003a6900(&mes->label, 1);
    FUN_003a6930(&mes->row, 1);
    FUN_003a6980(&mes->selection);
    FUN_003a69d0(&mes->box);
    itfMesClearSlots(&mes->slots);
    FUN_003a6a40(&mes->placement, 0);
    return mes;
}
// FUN_003A3010
u32 FUN_003a3010(BmdHeader* bmd)
{
    K_ASSERT(itfMesMngCheckBmdMagic(bmd) == 1, 0x6fc);
    return bmd->entryCount;
}
// FUN_003A3060
void itfMesMngDestroyHandle(s32 mesHandleIdx)
{
    if (mesHandleIdx >= 0) {
        /* Form the entry address before loading its object (E.5). */
        ItfMesEntry* entry = &gItfMesManager.entries[mesHandleIdx];
        if (entry->object != NULL) {
            FUN_003a4dd0(mesHandleIdx);
        }
    }
}
/* measured: itfMesMngRequestMessage nd 384 -> 0 with opt_propagation off, retaining the installed label width. */
#pragma push
#pragma opt_propagation off
// FUN_003A30C0
u32 itfMesMngRequestMessage(s32 handleIndex, s32 recordIndex, u16 textIndex)
{
    ItfMes* object;
    ItfMesRow* row;
    ItfMesLabel* label;
    ItfMesRecordEntry* entry;
    ItfMesTextRecord* record;
    u16 labelIndex;
    u8* text;
    s32 width;
    u32 phase;

    object = gItfMesManager.entries[handleIndex].object;
    K_ASSERT(object != NULL, 0x749);
    entry = itfMesRecordEntry(object, recordIndex);
    K_ASSERT(entry->kind == 0, 0x751);
    record = (ItfMesTextRecord*)entry->data;
    row = &object->row;
    row->record = (BmdHeader*)record;
    row->index = textIndex;
    row->count = record->count;
    if (record->count == 0) {
        return 0;
    }

    itfMesApplySlotTable(&object->slots);
    if (object->font != 0) {
        frFontLoadSystemSlot(object->font);
    }
    frFontSetFlagBits(0x100);
    FUN_003a5980(object);
    frFontClearFlagBits(0x100);

    label = &object->label;
    labelIndex = record->labelIndex;
    if (label->index != labelIndex) {
        u16 installedLabel = labelIndex;
        if (label->list != 0) {
            frFontListReleaseWhenFaded(label->list);
            label->list = 0;
        }
        label->index = installedLabel;
        if (installedLabel != 0xffff) {
            if (object->box.frame[0] != NULL) {
                itfPnlRelease(object->box.frame[0]);
                object->box.frame[0] = NULL;
            }
            if (installedLabel & 0x8000) {
                text = FUN_003a3f90(handleIndex, installedLabel & 0x7fff);
                label->list = frFontBuildTextSimple(label->x, label->y, 0, 1, 0, 0xff, text, 0);
            } else {
                text = FUN_003a6030(object);
                label->list = frFontBuildTextSimple(label->x, label->y, 0, 1, 0, 0xff, text, 0);
            }
            width = FUN_003b1b00(0, label->list);
            if (width > 0x68) {
                frFontSetLinePosition(label->list, label->x, label->y);
            } else {
                FUN_003b1c90(0x5c0, label->y, label->list);
            }
            thunk_FUN_003a6360(label->list, object->value);
        }
    }
    if (object->label.list != 0) {
        thunk_FUN_003b0e54(object->label.list, -1);
        thunk_FUN_003b0e04(object->label.list, 1);
    }
    FUN_003a67e0(object);
    phase = object->flags & 0x300;
    if ((object->flags & 0x200000) && (phase == 0 || phase == 0x300)) {
        printf("open message request!!\n");
        FUN_003a6520(object);
        FUN_003a95f0(object->box.frame[1]);
        object->flags &= ~7;
        object->flags |= 2;
    } else {
        object->flags &= ~7;
        object->flags |= 3;
    }
    row->state = 1;
    object->flags |= 0x1000000;
    printf("itfMesMngRequestMessage() type=%d \n", object->type);
    return 1;
}
#pragma pop









// FUN_003A3420
void FUN_003a3420(s32 index, s32 clearLabel)
{
    if (index < 0) {
        return;
    }
    FUN_003a3470(gItfMesManager.entries[index].object, clearLabel);
}
// FUN_003A3470
void FUN_003a3470(ItfMes* object, s32 clearLabel)
{
    ItfMesRow* row;
    ItfMesLabel* label;
    FrFontLineLayout* list;

    row = &object->row;
    list = row->list;
    if (list != 0) {
        frFontListReleaseWhenFaded(list);
        row->list = 0;
    }
    FUN_003a6930(row, 0);
    object->flags &= ~0x7;
    object->flags &= ~0x20000;
    if (clearLabel != 0) {
        label = &object->label;
        list = label->list;
        if (list != 0) {
            frFontListReleaseWhenFaded(list);
            label->list = 0;
        }
        FUN_003a6900(&object->label, 0);
    }
}
// FUN_003A3530
void FUN_003a3530(ItfMes* object)
{
    ItfMesBox* box;
    ItfMesSelection* selection;
    s32 maxWidth;
    s32 height;
    s32 i;
    s32 width;

    box = &object->box;
    selection = &object->selection;
    maxWidth = 0;
    FUN_003b1c90(0x1000, 0x4b0, selection->list);
    height = selection->count * 200;
    for (i = 0; i < selection->count; i++) {
        width = FUN_003b1b00(i, selection->list);
        if (maxWidth < width) {
            maxWidth = width;
        }
    }
    box->frame[2] = itfPnlRegist2(9, gItfMesManager.frameBase);
    width = maxWidth / 2;
    itfPnlSetPosition(box->frame[2], 0xe00 - width, 0x430, width + 0x1200, height + 0x530, object->value);
    itfPnlSetColor(box->frame[2], 0, 0, 0, 0);
    object->flags &= 0xfffff3ff;
    object->flags |= 0x400;
}
// FUN_003A3680
void FUN_003a3680(ItfMes* object)
{
    ItfMesBox* box;
    ItfMesSelection* selection;
    s32 maxWidth;
    s32 height;
    s32 i;
    s32 width;

    box = &object->box;
    selection = &object->selection;
    maxWidth = 0;
    height = (selection->count + 1) * 200;
    for (i = 0; i < selection->count; i++) {
        width = FUN_003b1b00(i, selection->list);
        if (maxWidth < width) {
            maxWidth = width;
        }
    }
    box->frame[2] = itfPnlRegist2(0xb, gItfMesManager.frameBase);
    width = maxWidth / 2;
    itfPnlSetPosition(box->frame[2], 0xef0 - width, 0x788, width + 0xef0, height + 0x788, object->value);
    itfPnlSetColor(box->frame[2], 0, 0, 0, 0);
    object->flags &= 0xfffff3ff;
    object->flags |= 0x400;
}
/* measured: FUN_003a37c0 nd 24 -> 0 with opt_propagation off for row height. */
#pragma push
#pragma opt_propagation off
// FUN_003A37C0
void FUN_003a37c0(s32 handle, u32 choiceIndex)
{
    ItfMes* object;
    ItfMesRecordEntry* entry;
    ItfMesSelection* selection;
    ItfMesChoiceRecord* record;
    s32 count;
    u8** text;
    u32 skip;
    u32 hidden;
    s32 i;
    s32 visible;
    s32 y;
    s32 step;

    object = gItfMesManager.entries[handle].object;
    K_ASSERT(object != NULL, 0x8ba);
    entry = itfMesRecordEntry(object, choiceIndex);
    K_ASSERT(entry->kind == 1, 0x8be);
    selection = &object->selection;
    if (selection->list != 0) {
        frFontListReleaseWhenFaded(selection->list);
        selection->list = 0;
    }
    record = (ItfMesChoiceRecord*)entry->data;
    skip = selection->hiddenMask;
    count = record->count;
    text = record->texts;
    hidden = 0;
    for (i = 0; i < count; i++, text++) {
        if (skip & 1) {
            skip >>= 1;
        } else {
            /* Retail advances skip only for a choice already marked hidden. */
            FUN_003b2bf0(*text, 0, 0xf340);
            if (frFontMaskFlags(0x20) != 0) {
                hidden |= 1U << i;
            }
        }
    }
    selection->hiddenMask |= hidden;
    visible = itfMesCountClearBits(record->count, selection->hiddenMask);
    switch (object->type) {
    case 4:
        if (visible == 4) {
            y = 0x788;
            step = 200;
        } else {
            step = (s32)(75.0f / (f32)visible);
            y = (step >> 1) * 8 + 0x788;
            step *= 8;
        }
        selection->x = 0xef0;
        selection->y = y;
        break;
    default: {
        s32 height = (visible - 1) * 200;
        y = selection->y - height;
        step = 0;
        break;
    }
    }
    itfMesApplySlotTable(&object->slots);
    if (object->font != 0) {
        frFontLoadSystemSlot(object->font);
    }
    selection->list = FUN_003a6140(record->texts, record->count, selection->hiddenMask, selection->x, y,
                                  object->value, step, 1);
    selection->count = visible;
    object->flags &= ~0x38;
    object->flags |= 0x10;
    switch (object->type) {
    case 3:
        FUN_003a3530(object);
        break;
    case 4:
        FUN_003a3680(object);
        break;
    }
    selection->state = 1;
    selection->recordIndex = choiceIndex;
}
#pragma pop
// FUN_003A3AB0
void FUN_003a3ab0(s32 index)
{
    FUN_003a3b00(gItfMesManager.entries[index].object);
}
// FUN_003A3B00
void FUN_003a3b00(ItfMes* object)
{
    ItfMesSelection* selection;

    K_ASSERT(object != NULL, 0x932);
    selection = &object->selection;
    if (selection->list != 0) {
        frFontListReleaseWhenFaded(selection->list);
        selection->list = 0;
    }
    selection->state = 0;
    selection->count = 0;
    selection->cursor = -1;
    selection->hiddenMask = 0;
    object->flags &= 0xffffffc7;
    object->flags &= 0xfffbffff;
}
// FUN_003A3BA0
void itfMesMng003a3ba0(s32 mesHandleIdx, u32 hiddenMask)
{
    ItfMes* object;

    object = gItfMesManager.entries[mesHandleIdx].object;
    K_ASSERT(object != NULL, 0x956);
    object->selection.hiddenMask = hiddenMask;
}
// FUN_003A3C10
void FUN_003a3c10(s32 index, s32 entryIndex)
{
    ItfMes* object;
    ItfMesSelection* selection;
    u32 mask;
    s32 i;
    s32 visible;
    s32 line;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x96b);
    selection = &object->selection;
    visible = 0;
    mask = selection->hiddenMask;
    i = 0;
    while (1) {
        if ((mask & 1) == 0) {
            visible++;
        }
        if (entryIndex <= i) {
            break;
        }
        i++;
        mask >>= 1;
    }
    if ((mask & 1) != 0) {
        line = 0;
    } else {
        line = visible - 1;
    }
    selection->cursor = line;
    selection->selected = line;
}
/* measured: FUN_003a4360 edit instructions 266 -> 0 with the label/row moves and the flag setters expanded
   (scoped auto_inline at their definitions); the standalone callees keep their bytes. The label
   move is a static helper retail never emits: its assert line 0x996 sits between FUN_003a3c10's
   0x96b and FUN_003a3ce0's 0x9d0, and 003a4360 holds its only expansions. */
#pragma push
#pragma auto_inline on
static inline void itfMesMngMoveLabel(s32 index, s32 x, s32 y)
{
    ItfMes* object;
    ItfMesLabel* label;
    s32 dx;
    s32 dy;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x996);
    label = &object->label;
    dx = x - label->x;
    dy = y - label->y;
    if (dx != 0 || dy != 0) {
        thunk_FUN_003a6334(label->list, dx, dy);
        label->x = x;
        label->y = y;
    }
}
// FUN_003A3CE0
void FUN_003a3ce0(s32 index, s32 x, s32 y)
{
    ItfMes* object;
    ItfMesRow* row;
    s32 dx;
    s32 dy;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x9d0);
    row = &object->row;
    dx = x - row->x;
    dy = y - row->y;
    if (dx != 0 || dy != 0) {
        thunk_FUN_003a6334(row->list, dx, dy);
        row->x = x;
        row->y = y;
    }
}
#pragma pop
// FUN_003a3da0
u32 itfMesMng003a3da0(s32 mesHandleIdx)
{
    u32* p;

    p = ((ItfMesHandleSlot*)sItfMesHandleSystem.bytes)[mesHandleIdx].object;
    K_ASSERT(p != NULL, 0xa54);
    return *p;
}
/* measured: FUN_003a4360 edit instructions 266 -> 0, flag setters expanded (see FUN_003a3c10's neighbour above). */
#pragma push
#pragma auto_inline on
// FUN_003A3E10
void itfMesMng003a3e10(s32 mesHandleIdx, u32 flags)
{
    ItfMes* object;

    object = gItfMesManager.entries[mesHandleIdx].object;
    K_ASSERT(object != NULL, 0xa81);
    object->flags |= flags & 0xffff0000;
}
// FUN_003A3E90
void itfMesMng003a3e90(s32 mesHandleIdx, u32 flags)
{
    ItfMes* object;

    object = gItfMesManager.entries[mesHandleIdx].object;
    K_ASSERT(object != NULL, 0xa96);
    object->flags &= ~(flags & 0xffff0000);
}
#pragma pop
// FUN_003A3F20
s16 itfMesMng003a3f20(s32 mesHandleIdx)
{
    ItfMes* object;

    object = gItfMesManager.entries[mesHandleIdx].object;
    K_ASSERT(object != NULL, 0xaa9);
    return object->selection.cursor;
}
// FUN_003A3F90
u8* FUN_003a3f90(s32 index, s32 slot)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0xada);
    return object->slots.objects[slot];
}


// FUN_003A4010
void FUN_003a4010(s32 index, s32 slot, s32 value, u32 format)
{
    char buffer[0x10];
    u16 text[0x20];
    u16* cursor;
    u16* end;
    s8 flag;

    switch (format) {
    case 0:
        sprintf(buffer, "%d");
        FUN_003a4220(index, slot, buffer);
        break;
    case 16:
        FUN_003a4220(index, slot, gDatCharNames[value].text);
        break;
    case 8:
        FUN_003a4220(index, slot, gDatArcanaNames[value].text);
        break;
    case 3:
        FUN_003a4220(index, slot, datGetItemName((s16)(value & 0xffff), 2));
        break;
    case 17:
        FUN_003a4270(index, slot, value);
        break;
    case 4:
        cursor = text;
        if (value > 0x3e8) {
            cursor[0] = 0xb280;
            cursor[1] = 0;
        } else {
            if (value < 0) {
                value = -value;
                cursor[0] = 0xa280;
                cursor += 1;
            }
            end = FUN_003a6c10(value, cursor);
            end[0] = 0xa680;
            end[1] = 0;
        }
        FUN_003a4220(index, slot, text);
        break;
    case 5:
        FUN_003a4220(index, slot, gSkillNameTable[value]);
        break;
    case 6:
        FUN_003a4220(index, slot, DAT_00959870[value]);
        break;
    case 7:
        FUN_003a4220(index, slot, DAT_00958bf0[value]);
        break;
    case 9:
        flag = DAT_00959eb0[value];
        FUN_003a4220(index, slot, (const void*)flag);
        break;
    case 1:
    case 2:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    default:
        break;
    }
}
// FUN_003A4220
void FUN_003a4220(s32 index, s32 slot, const void* text)
{
    FUN_003a5ca0(gItfMesManager.entries[index].object, slot, text, 0);
}
// FUN_003A4270
void FUN_003a4270(s32 index, s32 slot, u32 value)
{
    FUN_003a5ea0(gItfMesManager.entries[index].object, slot, value);
}
// FUN_003A42C0
BmdHeader* FUN_003a42c0(ItfMes* mes, BmdHeader* bmd)
{
    BmdHeader* old;
    ItfMesRecordTail* tail;
    u32 font;

    K_ASSERT(mes != NULL, 0xc0d);
    old = mes->bmd;
    mes->bmd = bmd;
    FUN_003a5030(bmd);
    tail = itfMesRecordTail(bmd);
    if (bmd->magic == BMD_HEADER_MAGIC1) {
        font = tail->font;
    } else {
        font = 0;
    }
    mes->font = font;
    return old;
}
// FUN_003A4360
u32 FUN_003a4360(u32 index, int type)
{
    switch (type) {
    case 4:
        itfMesMngMoveLabel(index, 0x290, 0xa48);
        FUN_003a3ce0(index, 0x360, 0xb18);
        itfMesMngChangeWindowType(index, 4, 0);
        itfMesMng003a3e90(index, 0x02000000);
        itfMesMng003a3e90(index, 0x100000);
        itfMesMng003a3e90(index, 0x400000);
        itfMesMng003a3e90(index, 0x800000);
        FUN_003a6a80(index, 0x231, 0x18b);
        break;
    case 5:
        itfMesMngMoveLabel(index, 0xa0, 0x28);
        FUN_003a3ce0(index, 0x790, 0xb8);
        itfMesMngChangeWindowType(index, 5, 0);
        itfMesMng003a3e10(index, 0x02000000);
        itfMesMng003a3e10(index, 0x04000000);
        itfMesMng003a3e10(index, 0x100000);
        itfMesMng003a3e10(index, 0x400000);
        break;
    case 6:
        itfMesMngChangeWindowType(index, 6, 0);
        itfMesMng003a3e90(index, 0x02000000);
        itfMesMng003a3e90(index, 0x100000);
        itfMesMng003a3e10(index, 0x400000);
        itfMesMng003a3e90(index, 0x800000);
        break;
    case 7:
        itfMesMngChangeWindowType(index, 7, 0);
        itfMesMng003a3e10(index, 0x02000000);
        itfMesMng003a3e90(index, 0x100000);
        itfMesMng003a3e10(index, 0x400000);
        itfMesMng003a3e90(index, 0x800000);
        break;
    }
    return 0;
}
// FUN_003A4990
void itfMesMngChangeWindowType(s32 mesHandleIdx, s32 type, u32 alpha)
{
    ItfMes* mes;
    ItfMesBox* box;

    mes = gItfMesManager.entries[mesHandleIdx].object;
    box = &mes->box;
    if ((mes->flags & 0x3300) == 0) {
        if (mes->type != type || box->alpha != alpha) {
            mes->type = type;
            printf("itfMesMngChangeWindowType() type=%d\n", type);
            FUN_003a6ca0(&mes->box, type, alpha);
            if (box->frame[1] != 0) {
                itfPnlRelease(box->frame[1]);
                box->frame[1] = 0;
            }
        }
    }
}
/* measured: retail forms the binding address base first (nd 1 -> 0, same 280 bytes). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003A4A70
u32 FUN_003a4a70(s32 index, s32 button, s32 entryIndex)
{
    ItfMes* object;
    ItfMesSelection* selection;
    ItfMesChoiceEntry* found;
    s32 count;
    s32 i;

    object = gItfMesManager.entries[index].object;
    selection = &object->selection;
    found = NULL;
    if (button < 0 || button >= 0x10) {
        return 0;
    }
    if (button == 6) {
        button = 5;
    }
    if (button == 6 || button == 0xc || button == 0xe) {
        return 0;
    }
    i = 0;
    count = selection->bindingCount;
    while (i < count) {
        if (selection->bindings[i].type == button) {
            found = &selection->bindings[i];
            break;
        }
        i++;
    }
    if (found == NULL) {
        if (count >= 0xf) {
            return 0;
        }
        found = &selection->bindings[count];
        selection->bindingCount++;
    }
    found->type = button;
    found->value = entryIndex;
    return 1;
}
#pragma pop
// FUN_003A4B90
u32 FUN_003a4b90(s32 index, s32 recordIndex, s32 textIndex)
{
    u32 width;
    FrFontLineLayout* list;
    u8* text;
    ItfMesTextRecord* record;
    ItfMesRecordEntry* entry;
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0xcfe);
    entry = itfMesRecordEntry(object, recordIndex);
    K_ASSERT(entry->kind == 0, 0xd03);
    record = (ItfMesTextRecord*)entry->data;
    if (record->count == 0) {
        return 0;
    }
    itfMesApplySlotTable(&object->slots);
    if (object->font != 0) {
        frFontLoadSystemSlot(object->font);
    }
    text = itfMesRecordTextAt(record, textIndex);
    if (text == 0) {
        return 0;
    }
    list = FUN_003b2900(0, 0, text, 0);
    width = itfMesListWidth(list);
    frFontListReleaseWhenFaded(list);
    return width;
}
// FUN_003A4CE0
void FUN_003a4ce0(void)
{
    ItfMesEntry* entry;

    gItfMesManager.windowCount = 0;
    gItfMesManager.flushCount = 0;
    gItfMesManager.flags = 0;
    fmGslContPoolInit(&gItfMesManager.pool, gItfMesManager.entries, 0x40, 0x34);
    for (entry = gItfMesManager.pool.unusedHead; entry != NULL; entry = entry->next) {
        entry->object = NULL;
    }
    FUN_0035ad80("CalcMsgMng", 0x106f, 0, 0, FUN_003a8440, FUN_003a8530, 0);
    FUN_00194c50("DrawMsgMng", 0x1cbf, itfMesFlushPending, FUN_003a8530, 0);
    printf("[%s] init mes manage\n", "itfMesManager.c");
}
// FUN_003A4DD0
void FUN_003a4dd0(s32 handleIndex)
{
    ItfMesEntry* entry;
    ItfMes** mesPtr;
    ItfMes* mes;
    s32 slot;

    entry = &gItfMesManager.entries[handleIndex];
    if (entry->object != NULL) {
        FUN_003a6b00(entry->object);
    }
    entry->object = NULL;
    for (slot = 0; slot < 4; slot++) {
        K_ASSERT(entry != NULL && slot >= 0 && slot < 4, 0x67a);
        mesPtr = &entry->slot[slot].mes;
        mes = entry->slot[slot].mes;
        if (mes != NULL) {
            entry->slot[slot].shown = NULL;
            *mesPtr = NULL;
        } else {
            mes = NULL;
        }
        if (mes != NULL) {
            FUN_003a4ef0(mes);
        }
    }
    fmGslContPoolUnlink(entry, &gItfMesManager.pool);
    gItfMesManager.windowCount--;
}
// FUN_003A4EF0
void FUN_003a4ef0(ItfMes* object)
{
    ItfMesRow* row;
    ItfMesLabel* label;
    ItfMesSelection* selection;


    if (object != NULL) {
        row = &object->row;
        if (row->list != 0) {
            frFontListReleaseWhenFaded(row->list);
            row->list = 0;
        }
        FUN_003a6930(row, 0);
        object->flags &= 0xfffffff8;
        object->flags &= 0xfffdffff;
        label = &object->label;
        if (label->list != 0) {
            frFontListReleaseWhenFaded(label->list);
            label->list = 0;
        }
        FUN_003a6900(&object->label, 0);
        K_ASSERT(object != NULL, 0x932);
        selection = &object->selection;
        if (selection->list != 0) {
            frFontListReleaseWhenFaded(selection->list);
            selection->list = 0;
        }
        selection->state = 0;
        selection->count = 0;
        selection->cursor = -1;
        selection->hiddenMask = 0;
        object->flags &= 0xffffffc7;
        object->flags &= 0xfffbffff;
        FUN_003a6b90(&object->slots);
        object->flags = 0;
        H_Free(object);
    }
}
// FUN_003A5030
void FUN_003a5030(BmdHeader* bmd)
{
    s32 base;
    s32 end;

    if (bmd->relocated == 0) {
        base = (s32)bmd->entries;
        end = (s32)bmd + bmd->relocationOffset;
        itfMesApplyRelocs(base, base, end, bmd->relocationSize);
        bmd->relocated = 1;
    }
}
// FUN_003a5090
u32 itfMesMngCheckBmdMagic(BmdHeader* bmdHeader)
{
    s8 isMagicValid;

    isMagicValid = true;
    switch (bmdHeader->magic)
    {
        case BMD_HEADER_MAGIC1:
        case BMD_HEADER_MAGIC0: break;

        default: isMagicValid = false;
    }
    
    if (isMagicValid)
    {
        return true;
    }
    
    return false;
}
// FUN_003A50E0
ItfMesRecordEntry* itfMesRecordEntry(ItfMes* object, s32 index)
{
    ItfMesRecordEntry* base;

    base = object->bmd->entries;
    return &base[index];
}
// FUN_003A5100
ItfMesRecordTail* itfMesRecordTail(BmdHeader* bmd)
{
    s32 offset;

    offset = bmd->entryCount * 8;
    return (ItfMesRecordTail*)(offset + (s32)bmd + BMD_ENTRIES_OFFSET);
}
// FUN_003A5120
u32 FUN_003a5120(s32 index, s32 recordIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0xf30);
    return object->bmd->entries[recordIndex].kind;
}
// FUN_003A51A0
u32 FUN_003a51a0(s32 index)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0xf47);
    return object->bmd->entryCount;
}
#undef frFontSetListMode
#undef FUN_003b0c20
#undef frFontSetListSlot
#undef thunk_FUN_003b0e04
// FUN_003A5210
void FUN_003a5210(s32 index, s32 slot, u8 effect, u8 flags, s32 nodeId)
{
    FrFontLineLayout* list;

    list = gItfMesManager.entries[index].object->row.list;
    frFontSetListMode(list, flags & 0xff);
    FUN_003b0c20(list, nodeId);
    frFontSetListSlot(list, slot);
    thunk_FUN_003b0e04(list, effect & 0xff);
}
// FUN_003A52C0
FrFontLineLayout* FUN_003a52c0(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 handle, s32 recordIndex)
{
    FrFontLineLayout* list;

    itfMesApplySlotTable(&gItfMesManager.entries[handle].object->slots);
    list = FUN_003a53b0(x, y, scale, color, style, effect, 0, handle, recordIndex);
    frFontSetListSlot(list, style);
    return list;
}


// FUN_003A53B0
FrFontLineLayout* FUN_003a53b0(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex)
{
    ItfMes* object;
    BmdHeader* bmd;
    ItfMesRecordEntry* base;
    ItfMesRecordEntry* entry;
    ItfMesTextRecord* record;
    u8* text;
    FrFontLineLayout* list;

    object = gItfMesManager.entries[handle].object;
    K_ASSERT(object != NULL, 0xfad);
    bmd = object->bmd;
    base = bmd->entries;
    entry = &base[recordIndex];
    K_ASSERT(entry != NULL, 0xfb0);
    record = (ItfMesTextRecord*)entry->data;
    K_ASSERT(record != NULL, 0xfb3);
    text = itfMesRecordTextAt(record, 0);
    K_ASSERT(text != 0, 0xfb6);
    list = frFontBuildTextSimple(x << 4, y << 3, style, effect, 0, 0xff, text, 0);
    if ((flags & 1) != 0) {
        thunk_FUN_003b0e04(list, effect);
    }
    thunk_FUN_003b0e54(list, color);
    return list;
}
// FUN_003A5540
FrFontLineLayout* FUN_003a5540(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 handle, s32 recordIndex)
{
    return FUN_003a53b0(x, y, scale, color, style, effect, 0, handle, recordIndex);
}
// FUN_003A5570
FrFontLineLayout* FUN_003a5570(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex)
{
    // W212: correcting the mixed-ABI signature from integer-like u64 slots to
    // the matched sibling's s32/f32 contract held nd 222 -> 222 and changed
    // 380 -> 356 bytes (384 window). The first residual is now the +0x0 frame
    // (ours 0xb0, retail 0xa0); the typed contract is retained as honest source.
    ItfMes* object;
    FrFontLineLayout* list;

    object = gItfMesManager.entries[handle].object;
    if (effect == 10) {
        effect = 5;
        color = color & 0xffffff00 | (s32)(0.85f * (f32)(color & 0xff));
    }
    itfMesApplySlotTable(&object->slots);
    list = FUN_003a53b0(x, y, scale, color, style, effect, flags, handle, recordIndex);
    frFontSetListSlot(list, style);
    frFontDrawListMode(list, 1);
    frFontListReleaseWhenFaded(list);
    return 0;
}
// FUN_003A56F0
FrFontLineLayout* FUN_003a56f0(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex, s32 secondHandle, s32 secondRecordIndex)
{
    ItfMes* object;
    FrFontLineLayout* list;
    FrFontLineLayout* second;

    object = gItfMesManager.entries[handle].object;
    K_ASSERT(handle >= 0, 0xfeb);
    K_ASSERT(secondHandle >= 0, 0xfec);
    if (effect == 10) {
        effect = 5;
        color = color & 0xffffff00 | (s32)(0.85f * (f32)(color & 0xff));
    }
    itfMesApplySlotTable(&object->slots);
    list = FUN_003a53b0(x, y, scale, color, style, effect, flags, handle, recordIndex);
    if (secondRecordIndex != 0) {
        if (list->prev == NULL) {
            second = FUN_003a53b0(x, y + 0x19, scale, color, style, effect, flags, secondHandle, secondRecordIndex);
        } else {
            second = FUN_003a53b0(x, y + 0x32, scale, color, style, effect, flags, secondHandle, secondRecordIndex);
        }
        list = frFontAppendList(list, second, 0);
    }
    frFontSetListSlot(list, style);
    frFontDrawListMode(list, 1);
    frFontListReleaseWhenFaded(list);
    return 0;
}
/* Retail calls this out of line at 003a4c64 and 003a5488, before the definition;
   the identical bounds check is expanded in the following FUN_003a5980. */
// FUN_003A5940
inline u8* itfMesRecordTextAt(ItfMesTextRecord* record, s32 index)
{
    u8* text;
    s32 count;

    count = record->count;
    if (index < 0 || index >= count) {
        text = 0;
    } else {
        text = record->texts[index];
    }
    return text;
}
// FUN_003A5980
void FUN_003a5980(ItfMes* object)
{
    ItfMesRow* row;
    s16 index;
    u8* text;
    FrFontLineLayout* list;
    u32 fontFlags;
    FrFontLineLayout* tail;

    row = &object->row;
    if (row->list != 0) {
        frFontListReleaseWhenFaded(row->list);
        row->list = 0;
    }
    index = row->index;
    text = itfMesRecordTextAt((ItfMesTextRecord*)row->record, index);
    K_ASSERT(text != 0, 0x1036);
    if (object->type == 4 && (object->flags & 0x200000) != 0) {
        frFontSetLineSpacing(0x14);
        gFrFontHeightScale = 0x74;
    } else {
        frFontResetLineSpacing();
    }
    list = frFontBuildTextSimple(row->x, row->y, row->style, row->palette, row->effect, row->intensity, text, 0);
    if (gFrFontHeightScale > 0) {
        frFontResetLineSpacing();
        gFrFontHeightScale = 0;
    }
    if (object->type == 3) {
        if (FUN_003b1a90(list) == 1) {
            FUN_003b1c90(0x1000, 0xc60, list);
        } else {
            FUN_003b1c90(0x1000, 0xbf8, list);
        }
    }
    if ((object->flags & 0x400000) == 0 && (gItfMesManager.flags & 1) != 0) {
        itfMesListEnableVisible(list);
    }
    FUN_003a62b0(list, row);
    row->flags = frFontMaskFlags(3);
    if ((row->flags & 2) != 0) {
        object->flags |= 0x10000;
    } else {
        object->flags &= ~0x10000;
    }
    fontFlags = frFontMaskFlags(0xc0);
    if (fontFlags != 0) {
        object->flags |= 0x8000000;
    } else {
        object->flags &= ~0x8000000;
    }
    if ((fontFlags & 0x80) != 0) {
        object->flags |= 0x4000000;
    } else {
        object->flags &= ~0x4000000;
    }
    if (frFontMaskFlags(4) != 0 && object->callback != NULL) {
        object->callback();
    }
    frFontMaskFlags(8);
    thunk_FUN_003a6360(list, object->value);
    tail = thunk_FUN_003a628c(list);
    row->lineCount = FUN_003a62e0(tail, list);
    if (frFontMaskFlags(0x10) != 0) {
        FUN_003a6060(object, gItfMesInlineText);
    }
    row->list = list;
}
/* measured: FUN_003a5ca0 opt_lifetimes on: 42 -> 0 edits (the local `size` takes two unrelated values, one per branch, and its live ranges split into separate webs numbered after the shared temporaries, as in retail). */
#pragma push
#pragma opt_lifetimes on
// FUN_003A5CA0
void FUN_003a5ca0(ItfMes* object, s32 slot, const void* text, s32 length)
{
    ItfMesAllocationSlots* slots;
    u32 size;

    K_ASSERT(object != NULL, 0x10a7);
    K_ASSERT(slot >= 0 && slot < ITF_MES_SLOT_COUNT, 0x10a8);
    slots = &object->slots;
    if (slots->objects[slot] != 0) {
        H_Free(slots->allocations[slot]);
        slots->objects[slot] = 0;
    }
    if (length < 1) {
        size = (strlen(text) + 4U) & 0xfffffffc;
        if (datGetFlag(FLG_MES_RW_ALLOC) != 0) {
            slots->allocations[slot] = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
        } else {
            slots->allocations[slot] = H_Malloc(size);
        }
        slots->objects[slot] = slots->allocations[slot];
        memcpy(slots->objects[slot], text, size);
    } else {
        size = (length + 5U) & 0xfffffffc;
        if (datGetFlag(FLG_MES_RW_ALLOC) != 0) {
            slots->allocations[slot] = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
        } else {
            slots->allocations[slot] = H_Malloc(size);
        }
        slots->objects[slot] = slots->allocations[slot];
        memset(slots->objects[slot], 0, size);
        memcpy(slots->objects[slot], text, length);
    }
}
#pragma pop



// FUN_003A5EA0
void FUN_003a5ea0(ItfMes* object, s32 slot, u32 value)
{
    ItfMesAllocationSlots* slots;

    K_ASSERT(object != NULL, 0x10ea);
    K_ASSERT(slot >= 0 && slot < ITF_MES_SLOT_COUNT, 0x10eb);
    slots = &object->slots;
    if (slots->objects[slot] != 0) {
        H_Free(slots->allocations[slot]);
        slots->objects[slot] = 0;
    }
    if (datGetFlag(FLG_MES_RW_ALLOC) != 0) {
        slots->allocations[slot] = RwMalloc(4, rwMEMHINTDUR_GLOBAL);
    } else {
        slots->allocations[slot] = H_Malloc(4);
    }
    slots->objects[slot] = slots->allocations[slot];
    *(u32*)slots->objects[slot] = value;
}
// FUN_003A5FD0
void itfMesApplySlotTable(ItfMesAllocationSlots* slots)
{
    s32 i;

    for (i = 0; i < 0x20; i++) {
        frFontSetTextSlot(i, slots->objects[i]);
    }
}
// FUN_003A6030
u8* FUN_003a6030(ItfMes* object)
{
    u16 labelIndex;
    BmdHeader* bmd;
    s32 offset;
    ItfMesRecordTail* tail;

    labelIndex = object->label.index;
    bmd = object->bmd;
    offset = bmd->entryCount * 8;
    tail = (ItfMesRecordTail*)(offset + (s32)bmd + BMD_ENTRIES_OFFSET);
    return ((u8**)tail->names)[labelIndex];
}
// FUN_003A6060
void FUN_003a6060(ItfMes* object, const void* text)
{
    ItfMesLabel* label;

    K_ASSERT(object != NULL, 0x1136);
    label = &object->label;
    if (label->list != 0) {
        frFontListReleaseWhenFaded(label->list);
    }
    label->list = frFontBuildTextSimple(label->x, label->y, 0, 1, 0, 0xff, (u8*)text, 0);
    label->index = 0xffff;
}
// FUN_003A6100
s32 itfMesCountClearBits(s32 count, u32 mask)
{
    s32 clear;

    clear = 0;
    for (; 0 < count;) {
        if ((mask & 1) == 0) {
            clear = clear + 1;
        }
        count = count + -1;
        mask = mask >> 1;
    }
    return clear;
}
// FUN_003A6140
FrFontLineLayout* FUN_003a6140(u8** texts, s32 count, u32 skipMask, s32 x, s32 y, u32 color, s32 step, u32 style)
{
    s32 i;
    FrFontLineLayout* list;

    list = 0;
    for (i = 0; i < count; i++, texts++) {
        if ((skipMask & 1) != 0) {
            skipMask = skipMask >> 1;
        } else {
            list = frFontBuildTextSimple(x, y, (u8)style, 0, 0, 0xff, *texts, list);
            if (step == 0) {
                y = y + list->glyphHeight * 8;
            } else {
                y = y + step;
            }
            skipMask = skipMask >> 1;
        }
    }
    if (list != 0) {
        thunk_FUN_003a6360(list, color);
        itfMesListSetAlpha(list, 0xff);
    }
    return list;
}





// FUN_003A6280 thunk_FUN_003a628c
FrFontLineLayout* thunk_FUN_003a628c(FrFontLineLayout* line)
{
  while (line->prev != NULL) {
    line = line->prev;
  }
  return line;
}
// FUN_003A62B0
void FUN_003a62b0(FrFontLineLayout* line, ItfMesRow* row)
{
  FrFontGlyphData* glyph;

  glyph = line->lastGlyph;
  row->intensity = (u8)((s32)(u32)line->mode >> 1);
  row->style = glyph->slot;
  row->palette = glyph->palette;
  row->effect = glyph->effect;
}
// FUN_003A62E0
s32 FUN_003a62e0(FrFontLineLayout* first, FrFontLineLayout* last)
{
    return ((last->y - first->y) >> 3) / last->glyphHeight + 1;
}





// FUN_003A6310 thunk_FUN_003a6334
void thunk_FUN_003a6334(FrFontLineLayout* line, s32 dx, s32 dy)
{
  for (; line != NULL; line = line->prev) {
    line->x = line->x + dx;
    line->y = line->y + dy;
  }
}

// FUN_003A6350 thunk_FUN_003a6360
void thunk_FUN_003a6360(FrFontLineLayout* line, u32 color)
{
    for (; line != NULL; line = line->prev) {
        line->scaleFixed = color;
    }
}

// FUN_003A6380
static void FUN_003a6380(list,firstLine,lastLine,palette)
FrFontLineLayout *list;
int firstLine;
int lastLine;
u8 palette;
{
  int color;
  int lineCount;
  int lineY;
  FrFontGlyphData *glyph;

  lineCount = lastLine - firstLine - 1;
  lineY = list->y;
  while (lineCount > 0) {
    while (lineY == list->y) {
      list = list->prev;
      if (list == NULL) {
        return;
      }
    }
    lineCount--;
    lineY = list->y;
  }
  color = (u8)palette;
  do {
    for (glyph = list->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->palette = (u8)color;
    }
    list = list->prev;
  } while (list != NULL && lineY == list->y);
}
#pragma push
/* Removing this loses FUN_003a6410 (MATCH nd0 -> MISMATCH nd24) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003A6410
void itfMesListSetAlpha(FrFontLineLayout* line, u32 alpha)
{
    FrFontGlyphData* glyph;

    for (; line != NULL; line = line->prev) {
        for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
            glyph->color = glyph->color & 0xffffff00 | alpha;
        }
    }
}
#pragma pop
// FUN_003A6460
s32 itfMesListWidth(FrFontLineLayout* line)
{
    s32 widest;
    s32 rowY;
    s32 rowWidth;

    widest = 0;
    while (line != NULL) {
        rowY = line->y;
        rowWidth = 0;
        do {
            rowWidth += line->width;
            line = line->prev;
            if (line == NULL) {
                break;
            }
        } while (rowY == line->y);
        if (widest < rowWidth) {
            widest = rowWidth;
        }
    }
    return widest << 4;
}
// FUN_003A64C0
void itfMesListEnableVisible(FrFontLineLayout* line)
{
    for (; line != NULL; line = line->prev) {
        if (line->glyphs->effect == 0) {
            frFontEnableList(line);
        }
    }
}
// FUN_003A6520
void FUN_003a6520(ItfMes* object)
{
    ItfMesBox* box;
    ItfMesLabel* label;
    ItfMesRow* row;
    s32 width;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;

    box = &object->box;
    row = &object->row;
    if (box->frame[1] == NULL) {
        switch (object->type) {
        case 0:
        case 1:
        case 2:
        case 3:
        default:
            box->frame[1] = itfPnlRegist2(6, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = FUN_003b1b00(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case 4:
            box->frame[1] = itfPnlRegist2(10, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = FUN_003b1b00(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case 5:
            box->frame[1] = itfPnlRegist2(12, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = FUN_003b1b00(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case 6:
            box->frame[1] = itfPnlRegist2(13, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = FUN_003b1b00(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case 7:
            box->frame[1] = itfPnlRegist2(14, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = FUN_003b1b00(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
        }
    }
    if (object->type != 5) {
        if (object->type != 4) {
            x0 = row->x + box->x0;
            y0 = row->y + box->y0;
            x1 = row->x + box->x1;
            y1 = row->y + box->y1;
        } else {
            x0 = 0;
            y0 = 0;
            x1 = 0;
            y1 = 0;
        }
    } else {
        x0 = 0;
        y0 = 0;
        x1 = 600;
        y1 = 100;
    }
    itfPnlSetPosition(box->frame[1], x0, y0, x1, y1, object->value);
    box->frame[1]->textY = y0;
    itfPnlSetColor(box->frame[1], box->red, box->green, box->blue, 0);
    object->flags &= 0xfffffcff;
    object->flags |= 0x100;
}
// FUN_003A67E0
void FUN_003a67e0(ItfMes* object)
{
  ItfMesLabel* label;
  ItfMesBox* box;
  int lineWidth;
  ItfMesFrameTask* task;

  box = &object->box;
  label = &object->label;
  if ((label->list != 0) && ((object->flags & 0x10000) == 0)) {
    if (box->frame[0] == NULL) {
      lineWidth = (label->list)->width;
      task = itfPnlRegist2(7, gItfMesManager.frameBase);
      box->frame[0] = task;
      itfPnlSetPosition(task, label->x - 0x2d0, label->y - 0x68,
                   label->x + lineWidth * 0x10 + 0x2d0,
                   label->y + 0x110, object->value);
      itfPnlSetColor(box->frame[0], 0x7f, 0x7f, 0x7f, 0);
    }
    object->flags &= 0xffffcfff;
    object->flags |= 0x1000;
  } else if (box->frame[0] != NULL) {
    object->flags &= 0xffffcfff;
    object->flags |= 0x3000;
  }
}
// FUN_003A6900
void FUN_003a6900(ItfMesLabel* label, s32 resetPosition)
{
    if (resetPosition != 0) {
        label->x = 0x290;
        label->y = 0xa48;
    }
    label->list = 0;
    label->index = 0xffff;
}
// FUN_003A6930
void FUN_003a6930(ItfMesRow* row, s32 resetPosition)
{
    if (resetPosition != 0) {
        row->x = 0x360;
        row->y = 0xb18;
    }
    row->record = NULL;
    row->list = 0;
    row->state = 0;
    row->flags = 0;
    row->lineCount = 0;
    row->index = 0;
    row->count = 0;
    row->style = 0;
    row->palette = 0;
    row->effect = 0;
    row->intensity = 0xff;
}
// FUN_003A6980
void FUN_003a6980(ItfMesSelection* selection)
{
    selection->x = 0xef0;
    selection->y = 0xf40;
    selection->list = 0;
    selection->hiddenMask = 0;
    selection->state = 0;
    selection->cursor = -1;
    selection->selected = -1;
    selection->count = 0;
    selection->unk_1c = 0;
    selection->unk_20 = 0;
    selection->unk_24 = 0;
    selection->bindingCount = 0;
}
// FUN_003A69D0
void FUN_003a69d0(ItfMesBox* box)
{
    box->frame[0] = 0;
    box->frame[1] = 0;
    box->frame[2] = 0;
    FUN_003a6ca0(box, 0, 0);
}
// FUN_003A6A10
void itfMesClearSlots(ItfMesAllocationSlots* slots)
{
    s32 i;

    for (i = 0; i < 0x20; i++) {
        slots->objects[i] = 0;
    }
}
// FUN_003A6A40
void FUN_003a6a40(ItfMesPlacement* placement, s32 keepEnabled)
{
    if (keepEnabled == 0) {
        placement->enabled = 0;
    }
    placement->slideState = 0;
    placement->slideFrame = 0;
    placement->slideOffset = 0;
    placement->unk_08 = 0;
    placement->x = 0x238;
    placement->y = 0x18b;
}
// FUN_003A6A80
void FUN_003a6a80(s32 index, u16 x, u16 y)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x1420);
    object->placement.x = x;
    object->placement.y = y;
}
// FUN_003A6B00
void FUN_003a6b00(ItfMes* object)
{
    ItfMesBox* box;
    u32 handle;

    box = &object->box;
    handle = (u32)box->frame[0];
    if (handle != 0) {
        itfPnlRelease((ItfMesFrameTask*)handle);
        box->frame[0] = 0;
    }
    handle = (u32)box->frame[1];
    if (handle != 0) {
        itfPnlRelease((ItfMesFrameTask*)handle);
        box->frame[1] = 0;
    }
    handle = (u32)box->frame[2];
    if (handle != 0) {
        itfPnlRelease((ItfMesFrameTask*)handle);
        box->frame[2] = 0;
    }
    object->flags &= 0xfffff0ff;
}
// FUN_003A6B90
void FUN_003a6b90(ItfMesAllocationSlots* slots)
{
    void** shown;
    s32 i;

    for (i = 0; i < ITF_MES_SLOT_COUNT; i++) {
        shown = &slots->objects[i];
        if (*shown != 0) {
            H_Free(slots->allocations[i]);
            *shown = 0;
        }
    }
}
#pragma push
/* Removing this loses FUN_003a6c10 (MATCH nd0 -> MISMATCH nd1) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003A6C10
u16* FUN_003a6c10(s32 value, u16* out)
{
    s32 digits[12];
    s32 count;
    s32 i;

    count = 0;
    do {
        digits[count] = value % 10;
        value = value / 10;
        count++;
    } while (value >= 1 && count < 10);
    i = count - 1;
    while (i >= 0) {
        *out = (digits[i] + 0x10) * 0x100 + 0x8080;
        i--;
        out++;
    }
    *out = 0;
    return out;
}
#pragma pop
// FUN_003A6CA0
void FUN_003a6ca0(ItfMesBox* box, s32 type, s32 alpha)
{
    switch (type) {
    default:  // Retail has a separate narrow-box default arm.
        box->x0 = -0x390;
        box->y0 = -0x80;
        box->x1 = 0x1a30;
        box->y1 = 0x288;
        box->red = 0x80;
        box->green = 0x80;
        box->blue = 0x80;
        box->alpha = alpha <= 0 ? 0x80 : alpha;
        break;
    case 1:
        box->x0 = -0x390;
        box->y0 = -0x80;
        box->x1 = 0x1a30;
        box->y1 = 0x288;
        box->red = 0x80;
        box->green = 0x80;
        box->blue = 0x80;
        box->alpha = alpha <= 0 ? 0x80 : alpha;
        break;
    case 2:
        box->x0 = -0x610;
        box->y0 = -0x80;
        box->x1 = 0x1cb0;
        box->y1 = 0x288;
        box->red = 0x80;
        box->green = 0x80;
        box->blue = 0x80;
        box->alpha = alpha <= 0 ? 0x80 : alpha;
        break;
    case 4:
        box->x0 = 0;
        box->y0 = 0;
        box->x1 = 0;
        box->y1 = 0;
        box->red = 0;
        box->green = 0;
        box->blue = 0;
        if (alpha < 1) {
            alpha = 0x80;
        }
        box->alpha = alpha;
        break;
    case 5:
        box->x0 = 0;
        box->y0 = 0;
        box->x1 = 0x2580;
        box->y1 = 0x640;
        box->red = 0;
        box->green = 0;
        box->blue = 0;
        if (alpha < 1) {
            alpha = 0x80;
        }
        box->alpha = alpha;
        break;
    }
}
// FUN_003A6E30
void FUN_003a6e30(ItfMes* object)
{
  short textIdx;
  ItfMesFrameTask* frameTask;
  int done;
  int alpha;
  u32 phase;
  u8* text;
  ItfMesBox* box;
  ItfMesTextRecord* record;
  ItfMesFrameTask* primary;
  int entryCount;

  box = &object->box;
  frameTask = box->frame[1];

  phase = object->flags & 0x300;
  switch (phase) {
  case 0x100:
    if (((object->flags & 0x2000000) != 0 || ((done = fclBankManagerIsBusy()) == 0)) &&
        ((done = FUN_003a9630(frameTask)) != 0)) {
      textIdx = object->row.index;
      record = (ItfMesTextRecord*)object->row.record;
      entryCount = record->count;
      if ((textIdx < 0) || (textIdx >= entryCount)) {
        text = 0;
      } else {
        text = record->texts[textIdx];
      }
      FUN_003b2bf0(text, 0, 0xf248);
      textIdx = object->row.index;
      record = (ItfMesTextRecord*)object->row.record;
      entryCount = record->count;
      if ((textIdx < 0) || (textIdx >= entryCount)) {
        text = 0;
      } else {
        text = record->texts[textIdx];
      }
      FUN_003b2bf0(text, 0, 0xf349);
      phase = object->flags;
      object->flags = phase & 0xfffffcf8;
      object->flags = phase & 0xfffffcf8 | 0x203;
    }
    break;
  case 0x200:
    FUN_003a96b0(frameTask);
    break;
  case 0x300:
    done = FUN_003a9670(frameTask);
    if (done != 0) {
      object->flags = object->flags & 0xfffffcff;
    }
    break;
  }

  primary = box->frame[0];

  phase = object->flags & 0x3000;
  switch (phase) {
  case 0x1000:
    if ((object->flags & 0x2000000) != 0 || ((done = fclBankManagerIsBusy()) == 0)) {
      alpha = primary->inner[3] + 0x20;
      primary->inner[3] = alpha;
      if (alpha < 200) {
        break;
      }
      primary->inner[3] = 200;
      phase = object->flags;
      object->flags = phase & 0xffffcfff;
      object->flags = phase & 0xffffcfff | 0x2000;
    }
    break;
  case 0x3000:
    alpha = primary->inner[3] + -0x20;
    primary->inner[3] = alpha;
    if (alpha < 1) {
      primary->inner[3] = 0;
      object->flags = object->flags & 0xffffcfff;
      itfPnlRelease(primary);
      box->frame[0] = NULL;
    }
    break;
  }

  frameTask = box->frame[2];

  switch (object->flags & 0xc00) {
  case 0x400:
    done = FUN_003a9630(frameTask);
    if (done != 0) {
      phase = object->flags;
      object->flags = phase & 0xfffff3f8;
      object->flags = phase & 0xfffff3f8 | 0x803;
    }
    break;
  case 0xc00:
    done = FUN_003a9670(frameTask);
    if (done != 0) {
      object->flags = object->flags & 0xfffff3ff;
      itfPnlRelease(frameTask);
      box->frame[2] = NULL;
    }
    break;
  }
}
// FUN_003A7120
void FUN_003a7120(ItfMes* object)
{
    ItfMesRow* row;
    ItfMesPlacement saved;
    FrFontLineLayout* line;
    s32 i;
    void** slot;
    FrFontLineLayout* list;

    row = &object->row;
    if (row->state != 1) {
        return;
    }
    if ((object->flags & 7) == 4) {
        object->placement.unk_08++;
        if (object->flags & 0x800000) {
            row->state = -1;
            return;
        }
        if (!(object->flags & 0x100000)) {
            object->placement.enabled = 1;
        }
        if ((!(object->flags & 0x4000000) &&
             (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS) ||
              HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CIRCLE) ||
              (HPAD_CHKBTN_PRESSED(HPAD_PORT_1, HPAD_BTN_TRIANGLE) && object->placement.unk_08 > 4 &&
               !(gp0xffffb930 & 1)))) ||
            row->flags == 0 ||
            ((object->flags & 0x8000000) && FUN_003b1710(row->list) != 0)) {
            printf("push kai page button!!\n");
            memcpy(&saved, &object->placement, sizeof(ItfMesPlacement));
            object->placement.enabled = 0;
            object->placement.slideState = 0;
            object->placement.slideFrame = 0;
            object->placement.slideOffset = 0;
            object->placement.unk_08 = 0;
            object->placement.x = 0x238;
            object->placement.y = 0x18b;
            row->index++;
            func_00109f60(2, 0);
            if (row->index >= (s16)row->count) {
                row->state = -1;
                return;
            }
            for (i = 0; i < ITF_MES_SLOT_COUNT; i++) {
                slot = &object->slots.objects[i];
                frFontSetTextSlot(i, *slot);
            }
            if (object->font != 0) {
                frFontLoadSystemSlot(object->font);
            }
            FUN_003a5980(object);
            if (object->type == 6) {
                list = object->row.list;
                frFontSetListMode(list, 0x20);
                FUN_003b0c20(list, 0);
                frFontSetListSlot(list, 0);
                thunk_FUN_003b0e04(list, 0);
                object->placement.x = saved.x;
                object->placement.y = saved.y;
            }
            FUN_003a67e0(object);
            object->flags &= ~7;
            object->flags |= 3;
        }
    } else {
        if (!(object->flags & 0x4000000) &&
            (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS) ||
             HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CIRCLE) ||
             (HPAD_CHKBTN_PRESSED(HPAD_PORT_1, HPAD_BTN_TRIANGLE) && !(gp0xffffb930 & 1))) &&
            !(object->flags & 0x400000) && !(object->flags & 0x1000000)) {
            for (line = row->list; line != NULL; line = line->prev) {
                frFontEnableList(line);
            }
            if (object->label.list != 0) {
                frFontEnableList(object->label.list);
            }
        }
        object->flags &= 0xfeffffff;
    }
}
// FUN_003A7490
void FUN_003a7490(ItfMes* object)
{
    ItfMesSelection* selection;
    ItfMesRow* row;
    FrFontLineLayout* line;
    ItfMesRecordEntry* entry;
    ItfMesChoiceRecord* record;
    u8** text;
    s32 top;
    s32 bottom;
    s32 i;
    s32 cursor;
    s32 count;
    u32 flags;

    selection = &object->selection;
    row = &object->row;
    flags = object->flags;
    switch (selection->state) {
    case 1:
        switch (object->type) {
        case 4:
            if ((flags & 0xc00) != 0x400) {
                object->flags &= ~0x38;
                object->flags |= 0x18;
                selection->state = 2;
                if (object->label.list != 0) {
                    thunk_FUN_003b0e54(object->label.list, -0x80);
                    thunk_FUN_003b0e04(object->label.list, 0);
                    frFontSetListMode(object->label.list->line, 0);
                }
                if (object->row.list != 0) {
                    thunk_FUN_003b0e54(object->row.list, -0x80);
                    frFontSetListMode(object->row.list, 0);
                }
            }
            break;
        default:
        case 3:
            if ((flags & 0xc00) != 0x400) {
                object->flags &= ~0x38;
                object->flags |= 0x18;
                selection->state = 2;
                thunk_FUN_003b0e54(object->label.list, -0x80);
                thunk_FUN_003b0e54(object->row.list, -0x80);
            }
            break;
        case 2:
            bottom = row->y + row->lineCount * 200;
            top = selection->y - (selection->count - 1) * 200;
            if (row->y == 0xb18 && object->box.frame[1] != NULL) {
                object->box.frame[1]->travel = bottom - top;
                object->box.frame[1]->travel -= object->box.frame[1]->travel % 0x40;
                object->box.frame[1]->travel += 0x40;
            }
            if (row->list != 0 && top < bottom) {
                FUN_003a7940(object, -0x40);
                return;
            }
            if ((flags & 0xc00) != 0x400) {
                if (row->list != 0) {
                    for (line = row->list; line != NULL; line = line->prev) {
                        FrFontGlyphData* glyph;
                        for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
                            glyph->palette = 0;
                        }
                    }
                }
                object->flags &= ~0x38;
                object->flags |= 0x18;
                selection->state = 2;
            }
            break;
        }
        break;
    case 2:
        if ((flags & 0x38) == 0x20 && FUN_003a7a40(object) == 1) {
            if (selection->list != 0) {
                frFontListReleaseWhenFadedAlt(selection->list);
                selection->list = 0;
            }
            record = (ItfMesChoiceRecord*)object->bmd->entries[selection->recordIndex].data;
            cursor = selection->cursor;
            count = record->count;
            text = record->texts;
            i = 0;
            while (i < count) {
                if (i == cursor) {
                    frFontSetFlagBits(0x80);
                    FUN_003b2bf0(*text, 0, 0xf541);
                    frFontClearFlagBits(0x80);
                }
                i++;
                text++;
            }
            if ((flags & 0xc00) == 0x800) {
                object->flags &= ~0xc00;
                object->flags |= 0xc00;
            }
            selection->bindingCount = 0;
            object->placement.slideState = 1;
            object->placement.slideFrame = 0x7f;
            object->placement.slideOffset = 0;
            object->flags &= ~0x38;
            object->flags |= 0x28;
            selection->unk_24 = 0x80;
            selection->state = 3;
        }
        break;
    case 3:
        selection->unk_24 -= 0x10;
        if ((s16)selection->unk_24 <= 0) {
            selection->unk_24 = 0;
            selection->state = 4;
            object->placement.enabled = 0;
            object->placement.slideState = 0;
            object->placement.slideFrame = 0;
            object->placement.slideOffset = 0;
            object->placement.unk_08 = 0;
            object->placement.x = 0x238;
            object->placement.y = 0x18b;
        }
        break;
    case 4:
        if (row->list != 0 && row->y < 0xb18) {
            FUN_003a7940(object, 0x40);
        } else {
            selection->state = -1;
        }
        break;
    }
}
// FUN_003A7940
void FUN_003a7940(ItfMes* object, s32 dy)
{
    ItfMesLabel* label;
    ItfMesBox* box;
    FrFontLineLayout* line;

    label = &object->label;
    box = &object->box;
    object->row.y += dy;
    for (line = object->row.list; line != NULL; line = line->prev) {
        line->y += dy;
    }
    if (box->frame[1] != NULL) {
        itfPnlSetPositionOffset(box->frame[1], 0, dy, 0, 0, 0);
    }
    if (box->frame[0] != NULL) {
        itfPnlSetPositionOffset(box->frame[0], 0, dy, 0, dy, 0);
    }
    if (label->list != 0) {
        label->y += dy;
        for (line = label->list; line != NULL; line = line->prev) {
            line->y += dy;
        }
    }
}
// FUN_003A7A40
u32 FUN_003a7a40(ItfMes* object)
{
    ItfMesSelection* selection;
    s32 step;
    u16 repeat;

    selection = &object->selection;
    step = 0;
    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
    if ((repeat & HPAD_BTN_UP) ||
        (gPads[HPAD_PORT_1].btn[1].justReleased & HPAD_BTN_UP)) {
        if (selection->cursor == 0) {
            if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_UP) ||
                (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_UP)) {
                step = -1;
            }
        } else {
            step = -1;
        }
    } else if ((repeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].btn[1].justReleased & HPAD_BTN_DOWN)) {
        if (selection->cursor == (s16)selection->count - 1) {
            if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_DOWN) ||
                (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_DOWN)) {
                step = 1;
            }
        } else {
            step = 1;
        }
    }
    if (step != 0) {
        FUN_003a7cb0(selection, step);
        object->placement.slideState = 0;
        object->placement.slideFrame = 0;
        object->placement.slideOffset = 0;
        object->placement.unk_08 = 0;
        object->placement.x = 0x238;
        object->placement.y = 0x18b;
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        s32 visibleIndex;
        u32 hidden;
        s32 i;

        sdkSndStartStream(0, 0, 0, 1);
        printf("ok button push\n");
        hidden = selection->hiddenMask;
        visibleIndex = selection->cursor;
        i = 0;
        while (i < 0x20) {
            if ((hidden & 1) == 0 && --visibleIndex < 0) {
                break;
            }
            i++;
            hidden >>= 1;
        }
        selection->cursor = i;
        return 1;
    }
    if (selection->bindingCount > 0) {
        s32 index = FUN_003a7d60(selection);
        if (index >= 0) {
            sdkSndStartStream(0, 0, 0, 2);
            if (index != selection->cursor) {
                FUN_003a6380(selection->list, selection->cursor, (s16)selection->count, 0);
                FUN_003a6380(selection->list, index, (s16)selection->count, 6);
                selection->cursor = index;
                selection->selected = index;
            }
            return 1;
        }
    }
    return 0;
}
/* Retail's old-style non-prototype call keeps the loaded current index in $v0:
   FUN_003a6380 does not clobber $v0, so the caller reuses it after the call. */
// FUN_003A7CB0
void FUN_003a7cb0(ItfMesSelection* selection, int delta)
{
  int cur;
  int next;

  cur = selection->cursor;
  FUN_003a6380(selection->list, cur, selection->count, 0);
  if (delta < 0) {
    next = cur - 1;
    if (next < 0) {
      next = selection->count - 1;
    }
  } else {
    next = cur + 1;
    if (next < selection->count) {
    } else {
      next = 0;
    }
  }
  {
    int max = selection->count;
    FUN_003a6380(selection->list, next, max, 6);
  }
  selection->cursor = next;
  selection->selected = next;
  sdkSndStartStream(0, 0, 0, 0);
}
#pragma push
/* Removing this loses FUN_003a7d60 (MATCH nd0 -> MISMATCH nd21) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003A7D60 MATCHING
s32 FUN_003a7d60(ItfMesSelection* selection)
{
  int index;
  u32 flags;
  s32 count;
  ItfMesChoiceEntry* entry;

  index = 0;
  flags = gPads[HPAD_PORT_1].btn[0].justPressed;
  count = selection->bindingCount;

  while (index < count) {
    entry = &selection->bindings[index];
    if ((flags & (1 << entry->type)) != 0) {
      return entry->value;
    }
    index = index + 1;
  }

  return -1;
}
#pragma pop

// FUN_003A7DD0
void FUN_003a7dd0(ItfMes* object)
{
    ItfMesPlacement* placement = &object->placement;
    s16 offsets[6] = {0, -32, -12, 6, -4, 0};

    if (placement->enabled != 0) {
        switch (placement->slideState) {
        case 0:
            placement->slideFrame++;
            placement->slideOffset = offsets[placement->slideFrame];
            if (placement->slideFrame >= 5) {
                placement->slideState = 1;
                placement->slideFrame = 5;
            }
            break;
        case 1:
            break;
        }
    }
}

// FUN_003A7E90
void FUN_003a7e90(ItfMes* object)
{
    u32 flags;
    FrFontLineLayout* labelList;
    FrFontLineLayout* rowList;
    FrFontLineLayout* choiceList;

    flags = object->flags;
    gItfMesManager.flags &= ~2;
    FUN_003a8080(object);
    labelList = object->label.list;
    if ((flags & 0x20000) == 0 && (flags & 7) >= 3 &&
        (flags & 0x10000) == 0 && labelList != NULL) {
        frFontDrawList(labelList);
    }
    rowList = object->row.list;
    if ((flags & 0x20000) == 0 && (flags & 7) >= 3 &&
        frFontDrawList(rowList) > 0 && (object->flags & 7) != 4) {
        object->flags &= ~7;
        object->flags |= 4;
        object->placement.unk_08 = 0;
    }
    if ((object->placement.enabled & 2) != 0) {
        switch (object->type) {
        case 3:
            FUN_003a8260(object);
            break;
        default:
            FUN_003a8170(object);
            break;
        }
    }
    choiceList = object->selection.list;
    if ((flags & 0x40000) == 0 && (flags & 0x38) >= 0x18 &&
        frFontDrawListMode(choiceList, 1) > 0 && (flags & 0x38) == 0x18) {
        ItfMesSelection* selection = &object->selection;
        if (selection->cursor == -1) {
            selection->cursor = 0;
            selection->selected = 0;
        }
        FUN_003a6380(selection->list, selection->cursor, (s16)selection->count, 6);
        object->flags &= ~0x38;
        object->flags |= 0x20;
        object->placement.enabled = 2;
    }
    if (object->placement.enabled & 1) {
        FUN_003a8350(object);
    }
}
// FUN_003A8080
void FUN_003a8080(ItfMes* object)
{
  ItfMesBox* box;

  if ((object->flags & 0x80000) == 0) {
    box = &object->box;
    if ((object->flags & 0x300) >= 0x100U) {
      switch (object->type) {
      case 0:
      case 1:
      case 2:
      case 4:
      case 5:
      default:
        FUN_003a9080(box->frame[1], 0);
        break;
      case 3:
        break;
      }
      gItfMesManager.flags |= 2;
      if (box->frame[2] != NULL) {
        FUN_003a9080(box->frame[2], 0);
      }
    }
    if ((DAT_00958be8[0] != NULL) &&
        ((DAT_00958be8[0])->object == object) && (box != NULL)) {
      FUN_003a8590(box->frame[1]);
    }
  }
}
// FUN_003A8170 MATCHING
void FUN_003a8170(ItfMes* object)
{
    ItfMesSelection* selection;
    s16 selected;
    s32 step;
    s32 product;
    s32 y;
    s32 row;

    selection = &object->selection;
    selected = selection->selected;
    if ((selected != -1) && (selection->list != 0)) {
        if (selection->count == 4) {
            y = 200 * selected + 0x788;
        } else {
            step = (s32)(75.0f / (f32)selection->count);
            product = step * 8;
            y = (step >> 1) * 8 + 0x788 + product * selected;
        }
        row = (y >> 3) + 2;
        FUN_003a8710(0xe1, row, 0.0f, 0xff, 0x12);
        FUN_003a8710(0x231, row, 0.0f, 0xff, 0x13);
    }
}
// FUN_003A8260
void FUN_003a8260(ItfMes* object)
{
    ItfMesSelection* selection;
    s16 selected;
    s32 i;
    s32 width;
    u32 pos[2];

    selection = &object->selection;
    selected = selection->selected;
    if (selected != -1) {
        printf("%s drawCursolVist\n", "itfMesManager.c");
        for (i = 0; i < FUN_003b1a90(selection->list); i++) {
            width = FUN_003b1b00(i, selection->list);
            if ((s32)selection->unk_20 < width) {
                FUN_003b1bc0(pos, i, selection->list);
                selection->unk_1c = pos[0];
                selection->unk_20 = width;
            }
        }
        FUN_003b1bc0(pos, selected, selection->list);
    }
}
/* Draws the slide marker of a message window at its placement. The position is a local vector with a { 1.0f, 3.0f }
 * initialiser (image 0x007CD4B8, copied at 0x003A8358) that is then set from the placement; retail keeps both stores
 * (0x003A8370, 0x003A8384) and converts the coordinates straight from the registers. */
// FUN_003A8350
void FUN_003a8350(ItfMes* object)
{
  RwV2d position = { 1.0f, 3.0f };

  position.x = (f32)object->placement.x;
  position.y = (f32)object->placement.y;
  FUN_003a8710((s32)position.x, (s32)position.y - 5 + object->placement.slideOffset, 0.0f,
               (u8)((f32)(object->placement.slideFrame * 0xff) / 5.0f), 0x10);
}
// FUN_003A8440
u32 FUN_003a8440(void)
{
  ItfMesEntry* current;
  ItfMes* object;

  current = gItfMesManager.pool.usedHead;
  while (current != NULL) {
    object = current->object;
    FUN_003a6e30(object);
    FUN_003a7120(object);
    FUN_003a7490(object);
    FUN_003a7dd0(object);
    current = current->next;
  }
  return 0;
}

// FUN_003A84C0


u32 itfMesFlushPending(void)
{
    ItfMesEntry* current;
    u32 count;

    current = gItfMesManager.pool.usedHead;
    while (current != NULL) {
        FUN_003a7e90(current->object);
        current = current->next;
    }
    count = gItfMesManager.flushCount;
    gItfMesManager.flushCount = count + 1;
    return 0;
}

// FUN_003A8530
void FUN_003a8530(void)
{
    ItfMesEntry* current;
    ItfMesEntry* next;

    current = gItfMesManager.pool.usedHead;
    while (current != NULL) {
        next = current->next;
        FUN_003a4dd0(current->handle);
        current = next;
    }
    gItfMesManager.frameBase = 0;
}

// FUN_003A8590
void FUN_003a8590(ItfMesFrameTask* frame)
{
    ItfMesPoint corner[4] = {0};

    corner[0].x = frame->rect[0];
    corner[0].y = frame->rect[1];
    corner[1].x = frame->rect[2];
    corner[1].y = frame->rect[1];
    corner[2].x = frame->rect[2];
    corner[2].y = frame->rect[3];
    corner[3].x = frame->rect[0];
    corner[3].y = frame->rect[3];
}
// FUN_003A8600
void FUN_003a8600(s32 index, s32 slide)
{
    FUN_003ab2a0(gItfMesManager.entries[index].object->box.frame[1], slide);
}
// FUN_003A8650
void FUN_003a8650(s32 index, s32 x0, s32 y0, u32 color, s32 x1, s32 y1)
{
    ItfMes* object;

    object = gItfMesManager.entries[index].object;
    K_ASSERT(object != NULL, 0x1d35);
    itfPnlSetPosition(object->box.frame[1], x0, y0, x1, y1, color);
}
// FUN_003A8710
u32 FUN_003a8710(int x, int y, float depth, u8 alpha, int frame)
{
    MaestroRenderNode* sprite;

    sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, frame);
    sprite->x = (float)x;
    sprite->y = (float)y;
    sprite->depth = depth;
    sprite->alphaLoss = 0xff - alpha;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    return 0;
}


 
/* Absolute callback addresses keep the render-state setup in one local pointer. */

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void FUN_003a87d0(int,int,float,ItfMesVec2 *,u32,u32,
                  s32);
void FUN_003ac590(s32 mode);
extern const s32 sItfMesBorderInsetY[3];
extern s16 fclBankManager003cf160(s32 id, s32 mask);
extern u8 func_0010a370(s16 channelIndex, const char* name);

/* Region call-cast macros */


/* opt_loop_invariants on: measured off nd 319, object 832/816 (over window); on nd 50, object 816/816 (retained). */
#pragma opt_loop_invariants on
// FUN_003A87D0
void FUN_003a87d0(int x, int y, float depth, ItfMesVec2 *points, u32 count, u32 rgba,
                  s32 keepState)
{
  RwSky2DVertex *vertices;
  u32 r;
  u32 g;
  u32 b;
  u32 a;
  u32 i;
  float fx;
  float fy;
  ItfMesVec2 *source;

  if ((points == NULL) || (count == 0)) {
    K_Assert("itfPanel.c", 0x39);
  }

  if (keepState == 0) {
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    RwRenderStateSet(6, 1);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xe, NULL);
    RwRenderStateSet(1, NULL);
  }

  r = rgba >> 0x18 & 0xff;
  g = rgba >> 0x10 & 0xff;
  b = rgba >> 8 & 0xff;
  a = rgba & 0xff;
  depth = RwIm2DGetNearScreenZ() - depth;

  if ((keepState != 0) || ((u8)rgba > 0)) {
    vertices = (RwSky2DVertex *)RwMalloc(count << 6, 0x40000);
    source = points;
    i = 0;
    fx = (float)x;
    fy = (float)y;
    while (i < count) {
      ItfMesVec2 *pt = &source[i];
      RwSky2DVertex *v = &vertices[i];
      v->u.els.scrVertex.x = fx + pt->x;
      v->u.els.scrVertex.y = fy + pt->y;
      v->u.els.scrVertex.z = depth;
      v->u.els.color.r = (float)r;
      v->u.els.color.g = (float)g;
      v->u.els.color.b = (float)b;
      v->u.els.color.a = (float)a;
      i = i + 1;
    }
    rwGlobals.device.fpIm2DRenderPrimitive(4, vertices, count);
    RwFree(vertices);
  }
}
#pragma opt_loop_invariants off

// FUN_003A8B00
ItfMesFrameTask* itfPnlRegist2(s32 kind, u32 param)
{
    static s32 bodySize[0xf] = {0x60, 0x1c0, 0x160, 0x60, 0x30, 0x50, 4, 4, 0x64, 4, 0x10, 0x10, 0x10, 0x10, 0x10};
    ItfMesFrameTask* frame;
    void* body;

    printf("itfPnlRegist2()\n");
    if (kind < 0 || kind >= 0xf) {
        K_Assert("itfPanel.c", 0x1b5);
    }
    frame = H_Malloc(sizeof(ItfMesFrameTask));
    memset(frame, 0, sizeof(ItfMesFrameTask));
    frame->self = frame;
    frame->kind = kind;
    if (bodySize[kind] != 0) {
        body = H_Malloc(bodySize[kind]);
        frame->bodyBlock = body;
        frame->body = body;
        memset(body, 0, bodySize[kind]);
    }
    switch (kind) {
    case 10:
        frame->step[0] = FUN_003a9140;
        frame->step[1] = FUN_003a9170;
        frame->step[2] = FUN_003a9230;
        break;
    case 11:
        frame->step[0] = FUN_003a92a0;
        frame->step[1] = FUN_003a92d0;
        frame->step[2] = FUN_003a93a0;
        break;
    case 12:
        frame->step[1] = FUN_003a9400;
        frame->step[2] = FUN_003a9470;
        frame->step[3] = NULL;
        break;
    case 13:
        frame->step[0] = FUN_003a94e0;
        frame->step[1] = FUN_003a9510;
        frame->step[2] = FUN_003a9580;
        break;
    case 14:
        frame->step[1] = NULL;
        frame->step[2] = NULL;
        frame->step[3] = NULL;
        break;
    }
    if (param != 0) {
        switch (kind) {
        case 6:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        case 7:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        case 9:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        case 8:
            ((ItfMesFrameAnim*)frame->body)->phase = param;
            break;
        }
    }
    return frame;
}

// FUN_003A8D60
void itfPnlRelease(ItfMesFrameTask* frame)
{
    printf("itfPnlRelease()\n");
    if (frame != NULL) {
        if (frame->body != NULL) {
            H_Free(frame->bodyBlock);
        }
        H_Free(frame->self);
    }
}

// FUN_003A8DC0
void itfPnlSetPosition(ItfMesFrameTask* frame, s32 x0, s32 y0, s32 x1, s32 y1, u32 color)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x24e);
    }
    printf("itfPnlSetPosition()\n");
    frame->rect[0] = x0;
    frame->rect[1] = y0;
    frame->rect[2] = x1;
    frame->rect[3] = y1;
    frame->color = color;
    if (PTR_FUN_006a1c10[frame->kind] != NULL) {
        PTR_FUN_006a1c10[frame->kind](frame->body, x0, y0, x1, y1);
    }
}

// FUN_003A8EA0
void itfPnlSetPositionOffset(ItfMesFrameTask* frame, s32 dx0, s32 dy0, s32 dx1, s32 dy1, s32 dColor)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x270);
    }
    printf("itfPnlSetPositionOffset()\n");
    frame->rect[0] += dx0;
    frame->rect[1] += dy0;
    frame->rect[2] += dx1;
    frame->rect[3] += dy1;
    frame->color += dColor;
    if (PTR_FUN_006a1c10[frame->kind] != NULL) {
        PTR_FUN_006a1c10[frame->kind](frame->body, frame->rect[0], frame->rect[1], frame->rect[2], frame->rect[3]);
    }
}

// FUN_003A8FB0
void itfPnlSetColor(ItfMesFrameTask* frame, s32 x0, s32 y0, s32 x1, s32 y1)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x294);
    }
    printf("itfPnlSetColor()\n");
    frame->inner[0] = x0;
    frame->inner[1] = y0;
    frame->inner[2] = x1;
    frame->inner[3] = y1;
    if (PTR_LAB_006a1c50[frame->kind] != NULL) {
        PTR_LAB_006a1c50[frame->kind](frame->body, x0, y0, x1, y1);
    }
}

// FUN_003A9080
void FUN_003a9080(ItfMesFrameTask* frame, s32 unused)
{
    FUN_003ac590(0);
    FUN_003a90c0(frame, 0);
}


// FUN_003A90C0
void FUN_003a90c0(ItfMesFrameTask* frame, s32 arg)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x2d6);
    }
    PTR_FUN_006a1c90[frame->kind](frame, arg);
}

// FUN_003A9140
s32 FUN_003a9140(ItfMesFrameTask* frame)
{
    memset(frame->body, 0, sizeof(ItfMesFrameAnim));
    return 0;
}

// FUN_003A9170
s32 FUN_003a9170(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    anim->slide = 100 - anim->tick * 100 / 6;
    if (anim->tick > 1) {
        anim->alpha = anim->tick * 255 / 6;
    } else {
        anim->alpha = 0;
    }
    if (anim->tick >= 6) {
        anim->phase = 2;
        anim->tick = 0;
        anim->slide = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A9230
s32 FUN_003a9230(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = 0xff - anim->tick * 0xff / 10;
    if (anim->tick >= 10) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}



// FUN_003A92A0
s32 FUN_003a92a0(ItfMesFrameTask* frame)
{
    memset(frame->body, 0, sizeof(ItfMesFrameAnim));
    return 0;
}

// FUN_003A92D0
s32 FUN_003a92d0(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    if (anim->tick < 4) {
        anim->slide = 100 - anim->tick * 100 / 4;
        anim->alpha = anim->tick * 255 / 10;
    } else {
        anim->slide = 0;
        anim->alpha = 0xff;
    }
    if (anim->tick >= 10) {
        anim->phase = 2;
        anim->tick = 0;
        anim->slide = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A93A0
s32 FUN_003a93a0(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = (1 - anim->tick) * 255;
    if (anim->tick > 0) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}

// FUN_003A9400
s32 FUN_003a9400(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    anim->alpha = anim->tick * 255 / 15;
    if (anim->tick >= 15) {
        anim->phase = 2;
        anim->tick = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A9470
s32 FUN_003a9470(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = 0xff - anim->tick * 255 / 5;
    if (anim->tick >= 5) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}

// FUN_003A94E0
s32 FUN_003a94e0(ItfMesFrameTask* frame)
{
    memset(frame->body, 0, sizeof(ItfMesFrameAnim));
    return 0;
}

// FUN_003A9510
s32 FUN_003a9510(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 1;
    anim->tick = anim->tick + 1;
    anim->alpha = anim->tick * 255 / 6;
    if (anim->tick >= 6) {
        anim->phase = 2;
        anim->tick = 0;
        anim->alpha = 0xff;
        return 1;
    }
    return 0;
}

// FUN_003A9580
s32 FUN_003a9580(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;

    anim = frame->body;
    anim->phase = 3;
    anim->tick = anim->tick + 1;
    anim->alpha = 0xff - anim->tick * 255 / 10;
    if (anim->tick >= 10) {
        anim->phase = 0;
        anim->tick = 0;
        anim->alpha = 0;
        return 1;
    }
    return 0;
}

// FUN_003A95F0
s32 FUN_003a95f0(ItfMesFrameTask* frame)
{
    if (frame->step[0] != NULL) {
        return frame->step[0](frame);
    }
    return 1;
}

// FUN_003A9630
s32 FUN_003a9630(ItfMesFrameTask* frame)
{
    if (frame->step[1] != NULL) {
        return frame->step[1](frame);
    }
    return 1;
}

// FUN_003A9670
s32 FUN_003a9670(ItfMesFrameTask* frame)
{
    if (frame->step[2] != NULL) {
        return frame->step[2](frame);
    }
    return 1;
}

// FUN_003A96B0
s32 FUN_003a96b0(ItfMesFrameTask* frame)
{
    if (frame->step[3] != NULL) {
        return frame->step[3](frame);
    }
    return 1;
}

// FUN_003A96F0
void FUN_003a96f0(ItfMesStrip* strip, s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 column[4];
    s32 i;

    column[0] = x0;
    column[1] = x0 + 0x200;
    column[2] = x1 - 0x200;
    column[3] = x1;
    if (x1 - 0x200 < x0 + 0x200) {
        column[1] = x0 + ((x1 - x0) >> 1);
        column[2] = column[1];
    }
    for (i = 0; i < 4; i++) {
        strip->x0 = column[i];
        strip->y0 = y0;
        strip->x1 = column[i];
        strip->y1 = y1;
        strip++;
    }
}


/* measured: FUN_003a9780 nd 176 -> 0 with opt_lifetimes and opt_loop_invariants. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_003A9780
void FUN_003a9780(ItfMesPoint* points, s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 column[4];
    s32 row[4];
    s32 i, j, y;

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x200;
    column[2] = x1 - 0x200;
    column[3] = x1 + 0x100;
    row[0] = y0 - 0x80;
    row[1] = y0 + 0x80;
    row[2] = y1 - 0x80;
    row[3] = y1 + 0x80;

    for (i = 0; i < 4; i++) {
        j = 0;
        y = row[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x400;
    column[2] = x1 - 0x400;
    column[3] = x1 + 0x100;
    row[0] = y0;
    for (i = 0; i < 3; i++) {
        j = 0;
        y = row[0] + sItfMesBorderInsetY[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    row[0] = y1;
    for (i = 0; i < 3; i++) {
        j = 0;
        y = row[0] - sItfMesBorderInsetY[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }
}
#pragma pop

/* measured: FUN_003a9930 nd 147 -> 0 with opt_lifetimes and opt_loop_invariants. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_003A9930
void FUN_003a9930(ItfMesPoint* points, s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 column[4];
    s32 row[4];
    s32 i, j, y;

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x200;
    column[2] = x1 - 0x200;
    column[3] = x1 + 0x100;
    row[0] = y0 - 0x80;
    row[1] = y0 + 0x80;
    row[2] = y1 - 0x80;
    row[3] = y1 + 0x80;

    for (i = 0; i < 4; i++) {
        j = 0;
        y = row[i];
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    column[0] = x0 - 0x100;
    column[1] = x0 + 0x400;
    column[2] = x1 - 0x400;
    column[3] = x1 + 0x100;
    row[0] = y0;
    for (i = 0; i < 2; i++) {
        j = 0;
        y = row[0] + i * 8;
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }

    row[0] = y1;
    for (i = 0; i < 2; i++) {
        j = 0;
        y = row[0] - i * 8;
        while (j < 4) {
            points->x = column[j];
            points->y = y;
            points++;
            j++;
        }
    }
}
#pragma pop

// FUN_003A9AC0
void FUN_003a9ac0(ItfMesFrameQuad* quad, s32 x0, s32 y0, s32 x1, s32 y1)
{
    // Retail 0x003a9ac0-0x003a9ae4
    quad->corner[0].x = x0;
    quad->corner[0].y = y0;
    quad->corner[1].x = x1;
    quad->corner[1].y = y0;
    quad->corner[2].x = x1;
    quad->corner[2].y = y1;
    quad->corner[3].x = x0;
    quad->corner[3].y = y1;
}

// FUN_003A9AF0
void FUN_003a9af0(ItfMesFrameBand* band, s32 x0, s32 y0, s32 x1, s32 y1)
{
    ItfMesPoint* point;
    s32 x[3];
    s32 y[2];
    s32 row;
    s32 col;
    s32 rowY;

    x[0] = x0;
    x[1] = x1 - 0x5a0;
    x[2] = x1;
    y[0] = y0;
    y[1] = y1;
    point = band->point;
    for (row = 0; row < 2; row++) {
        col = 0;
        rowY = y[row];
        for (; col < 3; col++) {
            point->x = x[col];
            point->y = rowY;
            point++;
        }
    }
}

// FUN_003A9B80
void FUN_003a9b80(ItfMesFrameTextured* body, s32 x0, s32 y0, s32 x1, s32 y1)
{
    ItfMesStrip* strip;
    s32 column[4];
    s32 top;
    s32 bottom;
    s32 i;

    strip = body->strip;
    column[0] = 0x1a0;
    column[1] = 0x480;
    column[2] = 0x1b70;
    column[3] = 0x1e50;
    top = y0 + 0x160;
    bottom = y1 - 0x140;
    for (i = 0; i < 4; i++) {
        strip->x0 = column[i];
        strip->y0 = top;
        strip->x1 = column[i];
        strip->y1 = bottom;
        strip++;
    }
}

// FUN_003A9C00
void FUN_003a9c00(ItfMesFrameStrips* body, s32 r, s32 g, s32 b, s32 a)
{
    body->top.r = r;
    body->top.g = g;
    body->top.b = b;
    body->top.a = 0;
    body->bottom.r = r;
    body->bottom.g = g;
    body->bottom.b = b;
    body->bottom.a = a;
}

// FUN_003A9C30
void FUN_003a9c30(ItfMesFrameGradient1* body, s32 r, s32 g, s32 b, s32 a)
{
    ItfMesRgba* color;

    color = body->color;
    color[0].r = r;
    color[0].g = g;
    color[0].b = b;
    color[0].a = 1;
    color[1].r = r;
    color[1].g = g;
    color[1].b = b;
    color[1].a = a;
    FUN_003b4a90(&color[2], r, g, b, a, FUN_006a1e00, 6);
}


// FUN_003A9C90
void FUN_003a9c90(ItfMesFrameGradient2* body, s32 r, s32 g, s32 b, s32 a)
{
    ItfMesRgba* color;

    color = body->color;
    color[0].r = r;
    color[0].g = g;
    color[0].b = b;
    color[0].a = 1;
    color[1].r = r;
    color[1].g = g;
    color[1].b = b;
    color[1].a = a;
    FUN_003b4a90(&color[2], r, g, b, a, FUN_006a1e60, 4);
}


// FUN_003A9CF0
void FUN_003a9cf0(ItfMesFrameQuadEdges* body, s32 r, s32 g, s32 b, s32 a)
{
    ItfMesRgba* color;

    color = &body->color;
    color[0].r = r;
    color[0].g = g;
    color[0].b = b;
    color[0].a = a;
    FUN_003b4a90(&color[1], r, g, b, a, FUN_006a1ea0, 1);
    FUN_003b4a90(&color[2], r, g, b, 0x80, FUN_006a1eb0, 2);
}

// FUN_003A9D90
void FUN_003a9d90(ItfMesFrameQuad* body, s32 r, s32 g, s32 b, s32 a)
{
    // Retail 0x003a9d90-0x003a9da4
    body->color.r = r;
    body->color.g = g;
    body->color.b = b;
    body->color.a = a;
}

// FUN_003A9DB0
void FUN_003a9db0(ItfMesFrameBand* body, s32 r, s32 g, s32 b, s32 a)
{
    // Retail 0x003a9db0-0x003a9dd4
    body->top.r = r;
    body->top.g = g;
    body->top.b = b;
    body->top.a = 0;
    body->bottom.r = r;
    body->bottom.g = g;
    body->bottom.b = b;
    body->bottom.a = a;
}

// FUN_003A9DE0
void FUN_003a9de0(ItfMesFrameTextured* body)
{
    // Retail 0x003a9de0-0x003a9e10
    body->color[0].r = 0x73;
    body->color[0].g = 0x87;
    body->color[0].b = 0xff;
    body->color[0].a = 0;
    body->color[1].r = 0x73;
    body->color[1].g = 0x87;
    body->color[1].b = 0xff;
    body->color[1].a = 0;
}

// FUN_003A9E20
void FUN_003a9e20(ItfMesFrameTask* frame, s32 mode)
{
    static u8 vertexIndex[3][4] = {{2, 0, 1, 3}, {3, 2, 4, 5}, {4, 6, 7, 5}};
    static u8 vertexUv[3][4] = {{1, 0, 0, 1}, {1, 1, 1, 1}, {1, 0, 0, 1}};
    s32 i;
    ItfMesFrameStrips* body;
    ItfMesRgba* color;

    body = frame->body;
    color = &body->top;
    body->bottom.a = frame->inner[3];
    for (i = 0; i < 3; i++) {
        FUN_003b4b40(body, color, vertexIndex[i], vertexUv[i], frame->color, mode);
    }
}

// FUN_003A9ED0
void FUN_003a9ed0(ItfMesFrameTask* frame, s32 mode)
{
    static u8 gridIndex[3][8] = {{0, 1, 4, 5, 8, 9, 0xc, 0xd}, {1, 2, 5, 6, 9, 0xa, 0xd, 0xe}, {2, 3, 6, 7, 0xa, 0xb, 0xe, 0xf}};
    static u8 gridUv[3][8] = {{0, 0, 0, 1, 0, 1, 0, 0}, {0, 0, 1, 1, 1, 1, 0, 0}, {0, 0, 1, 0, 1, 0, 0, 0}};
    static u8 sideUv[6][4] = {{0, 2, 2, 0}, {0, 3, 3, 0}, {0, 4, 4, 0}, {0, 5, 5, 0}, {0, 6, 6, 0}, {0, 7, 7, 0}};
    // W383 residual: saved-register s2/s3/s4 3-cycle (param1/param2/index); declaration permutation was neutral, first-use index hoist worse, ABI/full-prototype probes neutral or worse.
    u32 alpha;
    ItfMesFrameGradient1* body;
    ItfMesRgba* color;
    s32 i;
    ItfMesRgba* step;
    s32 j;
    s32 k;

    alpha = frame->inner[3];
    body = frame->body;
    color = body->color;
    step = color + 1;
    for (i = 1; i < 8; i++, step++) {
        step->a = alpha;
    }
    body = frame->body;
    color = body->color;
    for (j = 0; j < 3; j++) {
        FUN_003b4eb0(body, color, gridIndex[j], gridUv[j], 8, frame->color, mode);
    }
    for (k = 0; k < 6; k++) {
        FUN_003b4ec0(&body->vertex[k * 4 + 0x10], color, &gp0xffffa7d0, sideUv[k], 4, frame->color, mode);
    }
}

// FUN_003AA000
void FUN_003aa000(ItfMesFrameTask* frame, s32 mode)
{
    static u8 gridIndex[3][8] = {{0, 1, 4, 5, 8, 9, 0xc, 0xd}, {1, 2, 5, 6, 9, 0xa, 0xd, 0xe}, {2, 3, 6, 7, 0xa, 0xb, 0xe, 0xf}};
    static u8 gridUv[3][8] = {{0, 0, 0, 1, 0, 1, 0, 0}, {0, 0, 1, 1, 1, 1, 0, 0}, {0, 0, 1, 0, 1, 0, 0, 0}};
    static u8 sideUv[6][4] = {{0, 2, 2, 0}, {0, 3, 3, 0}, {0, 4, 4, 0}, {0, 5, 5, 0}, {0, 1, 2, 3}, {0, 4, 5, 6}};
    // W383 residual: saved-register s2/s3/s4 3-cycle (param1/param2/index); declaration permutation was neutral, first-use index hoist worse, ABI/full-prototype probes neutral or worse.
    u32 alpha;
    ItfMesFrameGradient2* body;
    ItfMesRgba* color;
    s32 i;
    ItfMesRgba* step;
    s32 j;
    s32 k;

    alpha = frame->inner[3];
    body = frame->body;
    color = body->color;
    step = color + 1;
    for (i = 1; i < 6; i++, step++) {
        step->a = alpha;
    }
    body = frame->body;
    color = body->color;
    for (j = 0; j < 3; j++) {
        FUN_003b4eb0(body, color, gridIndex[j], gridUv[j], 8, frame->color, mode);
    }
    for (k = 0; k < 2; k++) {
        FUN_003b4ec0(&body->vertex[k * 4 + 0x10], color, &gp0xffffa7d4, sideUv[k], 4, frame->color, mode);
    }
}

/* opt_loop_invariants on: measured nd 235 -> 216, object 328/336 -> 328/336. */
#pragma opt_loop_invariants on
// FUN_003AA130
void FUN_003aa130(ItfMesFrameTask* frame, s32 mode)
{
    static u8 insetIndex[3][5] = {{0, 1, 2, 3, 0}, {4, 5, 6, 7, 4}, {8, 9, 0xa, 0xb, 8}};
    static u8 insetUv[3][5] = {{3, 3, 3, 3, 3}, {2, 2, 2, 2, 2}, {3, 3, 3, 3, 3}};
    ItfMesFrameQuadEdges* body;
    ItfMesRgba* color;
    ItfMesPoint inset[3][4];
    s32 i;
    s32 k;

    body = frame->body;
    color = &body->color;
    for (i = 0; i < 3; i++) {
        inset[i][0].x = body->corner[0].x + i * 0x10;
        inset[i][0].y = body->corner[0].y + i * 8;
        inset[i][1].x = body->corner[1].x - i * 0x10;
        inset[i][1].y = body->corner[1].y + i * 8;
        inset[i][2].x = body->corner[2].x - i * 0x10;
        inset[i][2].y = body->corner[2].y - i * 8;
        inset[i][3].x = body->corner[3].x + i * 0x10;
        inset[i][3].y = body->corner[3].y - i * 8;
    }
    FUN_003b4b40(body, color, gp0xffffa7d8, gp0xffffa7dc, frame->color, mode);
    for (k = 0; k < 3; k++) {
        FUN_003b4ec0(inset, color, insetIndex[k], insetUv[k], 5, frame->color, mode);
    }
}
#pragma opt_loop_invariants reset

// FUN_003AA280
void FUN_003aa280(ItfMesFrameTask* frame, s32 mode)
{
    ItfMesFrameQuad* body;
    ItfMesRgba* color;

    body = frame->body;
    color = &body->color;
    color->a = frame->inner[3];
    FUN_003b4b40(body, color, gp0xffffa7e0, gp0xffffb934, frame->color, mode);
}

// FUN_003AA2D0
void FUN_003aa2d0(ItfMesFrameTask* frame, u32 mode)
{
    ItfMesFrameBand* body;
    ItfMesRgba* color;

    body = frame->body;
    color = &body->top;
    body->bottom.a = frame->inner[3];
    body = frame->body;
    FUN_003b4ed0(mode, 2, 0);
    FUN_003b4eb0(body, color, &gp0xffffa7e8, &gp0xffffa7f0, 6, frame->color, mode);
    FUN_003b4ed0(mode, 0, 0);
}

// FUN_003AA370
void FUN_003aa370(ItfMesFrameTask* frame, s32 mode)
{
    static s32 barUv[4] = {0x20, 0x3c0, 0x730, 0x3e0};
    static s32 barUvFlipped[4] = {0x730, 0x3e0, 0x20, 0x3c0};
    static s32 capUv[4] = {0x30, 0x3c0, 0x40, 0x3e0};
    static s32 panelUv[4] = {0x20, 0x210, 0x290, 0x380};
    static s32 panelUvFlipped[4] = {0x290, 0x380, 0x20, 0x210};
    static ItfMesRgba tint[4] = {{30, 30, 30, 128}, {0, 0, 0, 128}, {128, 128, 128, 128}, {128, 128, 128, 128}};
    ItfMesFrameTextured* body;
    s32 bounds[4];
    s32 alpha;

    body = frame->body;
    tint[0].a = frame->inner[3] * 0x39 / 128;
    bounds[0] = frame->rect[0];
    bounds[1] = frame->rect[1];
    bounds[2] = frame->rect[2];
    bounds[3] = frame->rect[3];
    FUN_003b4d10(bounds, &tint[0], frame->color, 0x490, mode);
    tint[1].a = frame->inner[3] * 0x26 / 128;
    bounds[0] = frame->rect[0] + 0x720;
    bounds[1] = frame->rect[1];
    bounds[2] = bounds[0] + 0x10c0;
    bounds[3] = frame->rect[3];
    FUN_003b4d10(bounds, &tint[1], frame->color, 0x680, mode);
    bounds[0] = frame->rect[0] - 0x140;
    bounds[1] = frame->rect[1] + 0x48;
    bounds[2] = bounds[0] + 0xc80;
    bounds[3] = frame->rect[3];
    FUN_003b4e90(bounds, panelUv, frame->inner, frame->color, body->texture, 0, mode);
    if (frame->travel > 0 && frame->textY != frame->rect[1]) {
        alpha = 0x80 - (((frame->textY - frame->rect[1]) << 7) / frame->travel);
    } else {
        alpha = frame->inner[3];
    }
    tint[3].a = alpha;
    bounds[0] = frame->rect[2] - 0xb40;
    bounds[1] = frame->rect[1];
    bounds[2] = bounds[0] + 0xc80;
    bounds[3] = frame->rect[3] - 0x48;
    FUN_003b4e90(bounds, panelUvFlipped, &tint[3], frame->color, body->texture, 0, mode);
    tint[2].a = frame->inner[3] * 0x46 / 128;
    bounds[0] = frame->rect[0] - 0x140;
    bounds[1] = frame->rect[1] - 0xb8;
    bounds[2] = bounds[0] + 0x1b80;
    bounds[3] = bounds[1] + 0xc0;
    FUN_003b4e90(bounds, panelUv, &tint[2], frame->color, body->texture, 0, mode);
    bounds[0] = frame->rect[0] + 0x8b0;
    bounds[1] = frame->rect[1] - 0x10;
    bounds[2] = bounds[0] + 0x710;
    bounds[3] = bounds[1] + 0x10;
    FUN_003b4e90(bounds, barUvFlipped, frame->inner, frame->color, body->texture, 0, mode);
    bounds[0] = bounds[2];
    bounds[2] += 0x1040;
    FUN_003b4e90(bounds, capUv, frame->inner, frame->color, body->texture, 0, mode);
    bounds[0] = frame->rect[0] + 0x1020;
    bounds[1] = frame->rect[3] - 0x10;
    bounds[2] = bounds[0] + 0x710;
    bounds[3] = bounds[1] + 0x10;
    FUN_003b4e90(bounds, barUv, frame->inner, frame->color, body->texture, 0, mode);
    bounds[2] = bounds[0];
    bounds[0] -= 0x1220;
    FUN_003b4e90(bounds, capUv, frame->inner, frame->color, body->texture, 0, mode);
}

/* The eight sprite positions are a local initialiser; retail copies them from a rodata image. */
// FUN_003AA720
void FUN_003aa720(ItfMesWindowOwner* owner)
{
  s32 top;
  ItfMesFrame* frame = owner->frame;
  u32 rgba;
  MaestroRenderNode* sprite;
  u32 transparency;
  u8 alpha;
  s16 corners[16] = {20, 325, 20, 423, 367, 325, 367, 423, 20, 347, 20, 385, 610, 347, 610, 385};

  rgba = frame->rgba;
  top = frame->y - 5;
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0);
  sprite->x = (float)(int)corners[0];
  sprite->y = (float)(top + corners[1]);
  sprite->depth = 0.0f;
  alpha = rgba & 0xff;
  transparency = 0xff - alpha;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 1);
  sprite->x = (float)(int)corners[2];
  sprite->y = (float)(top + corners[3]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 2);
  sprite->x = (float)(int)corners[4];
  sprite->y = (float)(top + corners[5]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 3);
  sprite->x = (float)(int)corners[6];
  sprite->y = (float)(top + corners[7]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 4);
  sprite->x = (float)(int)corners[8];
  sprite->y = (float)(top + corners[9]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 5);
  sprite->x = (float)(int)corners[10];
  sprite->y = (float)(top + corners[11]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 6);
  sprite->x = (float)(int)corners[12];
  sprite->y = (float)(top + corners[13]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 7);
  sprite->x = (float)(int)corners[14];
  sprite->y = (float)(top + corners[15]);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
}

// FUN_003AAAE0
void FUN_003aaae0(ItfMesFrameTask *frame)
{
  short x0;
  short y0;
  MaestroRenderNode *sprite;
  MaestroRenderNode *cornerSprite;
  short *src;
  short *dst;
  int count;
  int firstX;
  int firstY;
  u32 transparency;
  float offset;
  short coords[16];

  src = DAT_006a2080;
  dst = coords;
  count = 8;
  do {
    x0 = *src;
    y0 = src[1];
    src = src + 2;
    count = count - 1;
    *dst = x0;
    dst[1] = y0;
    dst = dst + 2;
  } while (0 < count);

  count = ((ItfMesFrameAnim *)frame->body)->alpha;
  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x14);
  firstX = coords[0];
  sprite->x = (float)(firstX + 5);
  firstY = coords[1];
  sprite->y = (float)(firstY + 5);
  sprite->depth = 0.0f;
  transparency = 0xff - ((u32)count & 0xff);
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x15);
  sprite->x = (float)(coords[2] + 5);
  sprite->y = (float)(coords[3] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x16);
  sprite->x = (float)(coords[4] + 5);
  sprite->y = (float)(coords[5] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x17);
  sprite->x = (float)(coords[6] + 5);
  sprite->y = (float)(coords[7] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x18);
  sprite->x = (float)(coords[8] + 5);
  sprite->y = (float)(coords[9] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x19);
  sprite->x = (float)(coords[10] + 5);
  sprite->y = (float)(coords[11] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x1a);
  sprite->x = (float)(coords[12] + 5);
  sprite->y = (float)(coords[13] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x1b);
  sprite->x = (float)(coords[14] + 5);
  sprite->y = (float)(coords[15] + 5);
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 8);
  sprite->x = (float)(int)firstX;
  sprite->y = (float)(int)firstY;
  sprite->depth = 0.0f;
  sprite->alphaLoss = transparency;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 9);
  cornerSprite->x = (float)(int)coords[2];
  cornerSprite->y = (float)(int)coords[3];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 10);
  cornerSprite->x = (float)(int)coords[4];
  cornerSprite->y = (float)(int)coords[5];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xb);
  cornerSprite->x = (float)(int)coords[6];
  cornerSprite->y = (float)(int)coords[7];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xc);
  cornerSprite->x = (float)(int)coords[8];
  cornerSprite->y = (float)(int)coords[9];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xd);
  cornerSprite->x = (float)(int)coords[10];
  cornerSprite->y = (float)(int)coords[11];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xe);
  cornerSprite->x = (float)(int)coords[12];
  cornerSprite->y = (float)(int)coords[13];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0xf);
  cornerSprite->x = (float)(int)coords[14];
  cornerSprite->y = (float)(int)coords[15];
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);

  cornerSprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x11);
  offset = (1.0f - (float)count / 255.0f) * 32.0f;
  cornerSprite->x = (float)(int)(offset + 549.0f);
  cornerSprite->y = (float)(int)(offset + 379.0f);
  cornerSprite->depth = 0.0f;
  cornerSprite->alphaLoss = transparency;
  campD8SetSprite(cornerSprite, 1);
  campD8SubmitSprite(cornerSprite);
}

// FUN_003AB2A0
void FUN_003ab2a0(ItfMesFrameTask* frame, s32 slide)
{
    if (frame == NULL) {
        K_Assert("itfPanel.c", 0x80b);
    }
    if (frame->kind != 12) {
        K_Assert("itfPanel.c", 0x80c);
    }
    ((ItfMesFrameAnim*)frame->body)->slide = slide;
}

/* Kind 12 (assist window) frame draw. The frame body is an ItfMesFrameAnim whose `slide` carries the assist manager slot
 * (FUN_003ab2a0): the open/close animation draws the same two sprites with timeline-driven fades, scales and a sine arc. */
// FUN_003AB320
void FUN_003ab320(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim;
    s32 alpha;
    s32 x;
    s32 closeAlpha;
    f32 fade;

    anim = frame->body;
    alpha = anim->alpha;
    switch (anim->phase) {
    case 0:
        break;
    case 1:
        if (anim->tick > 10 && anim->tick < 16) {
            FUN_003c9000(-0x4b, -0x39, 0.0f, 0.8f * (f32)alpha * (f32)(anim->tick - 10) / 5.0f, 0, 1, 5.5f,
                         6.90625f);
        }
        if (anim->tick < 6) {
            FUN_003c9000(-0x4b, 0x23, 0.0f, (f32)(anim->tick * 255) / 5.0f, 0, 0, 5.5f * (f32)anim->tick / 5.0f, 1.2f);
        } else if (anim->tick < 13) {
            FUN_003c9000(-0x4b, 0x23, 0.0f, 255, 0, 0, 5.5f, 1.2f);
        } else if (anim->tick < 16) {
            FUN_003c9000(-0x4b, 0x23, 0.0f, (f32)((15 - anim->tick) * 255) / 3.0f, 0, 0, 5.5f, 1.2f);
        }
        if (anim->tick > 5) {
            if (anim->tick < 13) {
                FUN_003c9000(-0x4b, (s32)(38.0f - (f32)((anim->tick - 5) * 95) / 7.0f), 0.0f,
                             (f32)((anim->tick - 5) * 255) / 7.0f, 0, 0, 5.5f,
                             6.90625f * (f32)(anim->tick - 5) / 7.0f);
            } else {
                FUN_003c9000(-0x4b, -0x39, 0.0f, 255, 0, 0, 4.845f, 6.90625f);
            }
        }
        if (anim->tick > 10) {
            if (anim->tick < 15) {
                x = (s32)(-31.0f - 64.0f * sinf(1.5707964f * (f32)(14 - anim->tick) / 4.0f));
                FUN_003c9000(x, (s32)(-16.0f + 64.0f * sinf(1.5707964f * (f32)(14 - anim->tick) / 4.0f)), 0.0f, 255,
                             anim->slide, 0, 1.328125f, 1.328125f);
            } else {
                FUN_003c9000(-0x1f, -0x10, 0.0f, 255, anim->slide, 0, 1.328125f, 1.328125f);
            }
        }
        break;
    case 2:
        fade = 0.8f * (f32)alpha;
        FUN_003c9000(-0x4b, -0x39, 0.0f, fade, 0, 1, 5.5f, 6.90625f);
        FUN_003c9000(-0x4b, -0x39, 0.0f, fade, 0, 0, 5.5f, 6.90625f);
        FUN_003c9000(-0x4b, 0x23, 0.0f, 0.18f * (f32)alpha, 0, 0, 5.5f, 1.2f);
        FUN_003c9000(-0x1f, -0x10, 0.0f, 255, anim->slide, 0, 1.328125f, 1.328125f);
        break;
    case 3:
        closeAlpha = (s32)((f32)((5 - anim->tick) * 255) / 5.0f);
        FUN_003c9000(-0x4b, -0x39, 0.0f, closeAlpha, 0, 0, 5.5f * (1.0f + (f32)(anim->tick / 5)), 6.90625f);
        FUN_003c9000(-0x1f, -0x10, 0.0f, closeAlpha, anim->slide, 0, 1.328125f, 1.328125f);
        break;
    }
}


/* measured: FUN_003abb10 opt_lifetimes on, with the declaration order below: nd 39 -> 0 (the local `sprite` takes several unrelated sprites, so its live ranges split into separate webs, numbered after the shared temporaries as in retail). Levers kept from the earlier probes: `anim` is initialised at its declaration (the body pointer is loaded before the two triangle copies); the sliding sprite's offset shares `offset` with the triangle offsets (a single-use `slide` is sunk behind the campD8MakeSprite call). */
#pragma push
#pragma opt_lifetimes on
// FUN_003ABB10
void FUN_003abb10(ItfMesFrameTask* frame)
{
    ItfMesFrameAnim* anim = frame->body;
    ItfMesVec2 leftTriangle[3] = {{0.0f, 0.0f}, {0.0f, 180.0f}, {321.0f, 0.0f}};
    ItfMesVec2 rightTriangle[3] = {{492.0f, 447.0f}, {640.0f, 448.0f}, {640.0f, 364.0f}};
    s32 offset;
    MaestroRenderNode* sprite;
    u32 transparency;
    s32 alpha;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;

    x0 = frame->rect[0] >> 4;
    y0 = frame->rect[1] >> 3;
    x1 = frame->rect[2] >> 4;
    y1 = (frame->rect[3] >> 3) + 10;
    alpha = anim->alpha;
    switch (anim->phase) {
    case 1:
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x2a);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x83);
        sprite->depth = 0.0f;
        transparency = 0xff - ((u32)alpha & 0xff);
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        FUN_0040d5b0(x0, y0, x1, y1, (((alpha * 0xe5) / 255) & 0xff) | 0xb8bfc900);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x27);
        sprite->x = 0.0f;
        sprite->y = 125.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x28);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x81);
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        offset = ((0xff - alpha) * -0x8c) / 255;
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x26);
        sprite->x = (f32)(offset + 0x4a);
        sprite->y = 129.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        offset = ((0xff - alpha) * -0x141) / 255;
        FUN_003a87d0(offset, 0, 0.0f, leftTriangle, 3, 0x1b2d38ff, 0);
        FUN_003a87d0(-offset, 0, 0.0f, rightTriangle, 3, 0x1b2d38ff, 0);
        break;
    case 2:
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x2a);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x83);
        sprite->depth = 0.0f;
        transparency = 0xff - ((u32)alpha & 0xff);
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        FUN_0040d5b0(x0, y0, x1, y1, (((alpha * 0xe5) / 255) & 0xff) | 0xb8bfc900);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x27);
        sprite->x = 0.0f;
        sprite->y = 125.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x28);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x81);
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x26);
        sprite->x = 74.0f;
        sprite->y = 129.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        FUN_003a87d0(0, 0, 0.0f, leftTriangle, 3, 0x1b2d38ff, 0);
        FUN_003a87d0(0, 0, 0.0f, rightTriangle, 3, 0x1b2d38ff, 0);
        break;
    case 3:
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x2a);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x83);
        sprite->depth = 0.0f;
        transparency = 0xff - ((u32)alpha & 0xff);
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        FUN_0040d5b0(x0, y0, x1, y1, (((alpha * 0xe5) / 255) & 0xff) | 0xb8bfc900);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x27);
        sprite->x = 0.0f;
        sprite->y = 125.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x28);
        sprite->x = 0.0f;
        sprite->y = (f32)(y1 + 0x81);
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, 0x26);
        sprite->x = 74.0f;
        sprite->y = 129.0f;
        sprite->depth = 0.0f;
        sprite->alphaLoss = transparency;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        offset = ((0xff - alpha) * -0xb4) / 255;
        FUN_003a87d0(0, offset, 0.0f, leftTriangle, 3, 0x1b2d38ff, 0);
        FUN_003a87d0(0, -offset, 0.0f, rightTriangle, 3, 0x1b2d38ff, 0);
        break;
    }
}
#pragma pop

// FUN_003AC230
void FUN_003ac230(void)
{
}


// FUN_003AC240
void FUN_003ac240(ItfMesFrameTask *frame, s32 mode)
{
    static s32 tileUv[4] = {0x3f0, 0x2e0, 0x7c0, 0x3f0};
    static s32 edgeUv[4] = {0x7b0, 0x2e0, 0x7c0, 0x3f0};
  ItfMesFrameTextured *panel;
  int upper;
  s32 lower;
  s32 bounds[4];

  panel = (ItfMesFrameTextured *)frame->body;
  upper = frame->rect[0] + 0x3e0;
  lower = frame->rect[2] - 0x3e0;
  bounds[0] = frame->rect[0];
  bounds[1] = frame->rect[1];
  bounds[2] = upper;
  bounds[3] = frame->rect[3];
  FUN_003b4e90(bounds, tileUv, frame->inner,
               frame->color, panel->texture, 0, mode);

  bounds[0] = upper;
  bounds[1] = frame->rect[1];
  bounds[2] = lower;
  bounds[3] = frame->rect[3];
  FUN_003b4ea0(bounds, edgeUv, frame->inner,
               frame->color, 0, mode);

  bounds[0] = frame->rect[2];
  bounds[1] = frame->rect[1];
  bounds[2] = lower;
  bounds[3] = frame->rect[3];
  FUN_003b4ea0(bounds, tileUv, frame->inner,
               frame->color, 0, mode);
}

// FUN_003AC350
void FUN_003ac350(ItfMesFrameTask* frame, s32 mode)
{
    static s32 textureTop[4] = {0x10, 0x10, 0x7d0, 0x168};
    static s32 textureSeam[4] = {0x10, 0x168, 0x7d0, 0x169};
    static s32 textureBottom[4] = {0x10, 0x168, 0x7d0, 0x2d0};
    static s32 textureWhole[4] = {0x10, 0x10, 0x7d0, 0x2d0};
    static u8 vertexIndex[3][4] = {{2, 0, 1, 3}, {3, 2, 4, 5}, {4, 6, 7, 5}};
    static u8 vertexUv[3][4] = {{1, 0, 0, 1}, {1, 1, 1, 1}, {1, 0, 0, 1}};
    ItfMesFrameTextured* body;
    s32 i;
    s32 bounds[4];
    ItfMesStrip* strip;
    ItfMesRgba* color;
    s32 lower;
    s32 upper;

    body = frame->body;
    strip = body->strip;
    color = body->color;
    body->color[1].a = (frame->inner[3] << 5) >> 7;
    for (i = 0; i < 3; i++) {
        FUN_003b4b40(strip, color, vertexIndex[i], vertexUv[i], frame->color, mode);
    }
    if (frame->rect[3] - frame->rect[1] > 0x568) {
        upper = frame->rect[1] + 0x2b4;
        lower = frame->rect[3] - 0x2b4;
        bounds[0] = frame->rect[0];
        bounds[1] = frame->rect[1];
        bounds[2] = frame->rect[2];
        bounds[3] = upper;
        FUN_003b4e90(bounds, textureTop, frame->inner, frame->color, body->texture, 0, mode);
        bounds[1] = upper;
        bounds[3] = lower;
        FUN_003b4e90(bounds, textureSeam, frame->inner, frame->color, body->texture, 0, mode);
        bounds[1] = lower;
        bounds[3] = frame->rect[3];
        FUN_003b4e90(bounds, textureBottom, frame->inner, frame->color, body->texture, 0, mode);
    } else {
        FUN_003b4e90(frame->rect, textureWhole, frame->inner, frame->color, body->texture, 0, mode);
    }
}

// FUN_003AC500
void FUN_003ac500(ItfMesFrameTask *frame, s32 mode)
{
  static ItfMesRgba shade = {30, 30, 30, 128};
  int alphaScaled;
  int alpha;
  s32 rect[4];

  alphaScaled = frame->inner[3] * 0x67;
  alpha = alphaScaled >> 7;
  if (alphaScaled < 0) {
    alphaScaled = alphaScaled + 0x7f;
    alpha = alphaScaled >> 7;
  }

  shade.a = alpha;

  rect[0] = frame->rect[0];
  rect[1] = frame->rect[1];
  rect[2] = frame->rect[2];
  rect[3] = frame->rect[3];

  FUN_003b4d10(rect, &shade, frame->color, 0x240, mode);
}

// FUN_003AC590
void FUN_003ac590(s32 mode)
{
  return;
}

// FUN_003AC5A0
s32 FUN_003ac5a0(u32 arg, ItfMesCmdCtx* ctx)
{
    ctx->slot[1] = itfMesCmdArg(itfMesCmdData(ctx));
    return 0;
}

// FUN_003AC600
s32 FUN_003ac600(u32 arg, ItfMesCmdCtx* ctx)
{
    u16 index;

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        FUN_003b22a0(ctx);
        FUN_003b1d90(index & 0xff, ctx);
    }
    return 0;
}

// FUN_003AC6C0
s32 FUN_003ac6c0(u32 arg, ItfMesCmdCtx* ctx)
{
    gFrFontStateFlags = gFrFontStateFlags | 1;
    return 1;
}

// FUN_003AC6E0
s32 FUN_003ac6e0(u32 arg, ItfMesCmdCtx* ctx)
{
    return 0;
}

// FUN_003AC6F0
s32 FUN_003ac6f0(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;

    data = (u8*)(ctx->pos + (s32)ctx->stream); /* addu order: typed pos + stream and stream + pos both nd 1. */
    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    ctx->slot[0] = high << 8 | low;
    return 0;
}

// FUN_003AC750
s32 FUN_003ac750(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;

    data = (u8*)(ctx->pos + (s32)ctx->stream); /* addu order: typed pos + stream and stream + pos both nd 1. */
    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    ctx->slot[3] = high << 8 | low;
    return 0;
}

// FUN_003AC7B0
s32 FUN_003ac7b0(u32 arg, ItfMesCmdCtx* ctx)
{
    return 0;
}

// FUN_003AC7C0
s32 FUN_003ac7c0(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;

    data = (u8*)(ctx->pos + (s32)ctx->stream); /* addu order: typed pos + stream and stream + pos both nd 1. */
    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    ctx->slot[2] = high << 8 | low;
    return 0;
}

// FUN_003AC820
s32 FUN_003ac820(u32 arg, ItfMesCmdCtx* ctx)
{
    char text[8];
    const char* name;

    name = datPersonaGetFamilyName(PC_HERO);
    sprintf(text, "%s", name);
    FUN_003b22a0(ctx);
    FUN_003b2020(text, ctx);
    return 0;
}

// FUN_003AC890
s32 FUN_003ac890(u32 arg, ItfMesCmdCtx* ctx)
{
    char text[8];
    const char* name;

    name = datPersonaGetGivenName(PC_HERO);
    sprintf(text, "%s", name);
    FUN_003b22a0(ctx);
    FUN_003b2020(text, ctx);
    return 0;
}

// FUN_003AC900
s32 FUN_003ac900(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 flag;
    const char* name;
    char text[16];

    flag = datGetScenarioMode();
    if (flag == 0) {
        name = datPersonaGetGivenName(PC_HERO);
        sprintf(text, "%s", name);
        FUN_003b22a0(ctx);
        FUN_003b2020(text, ctx);
        text[0] = 0x83;
        text[1] = 0xf7;
        text[2] = 0;
        FUN_003b22a0(ctx);
        FUN_003b2020(text, ctx);
        name = datPersonaGetFamilyName(PC_HERO);
        sprintf(text, "%s", name);
        FUN_003b22a0(ctx);
        FUN_003b2020(text, ctx);
    } else {
        name = datPersonaGetFamilyName(PC_HERO);
        sprintf(text, "%s", name);
        FUN_003b22a0(ctx);
        FUN_003b2020(text, ctx);
    }
    return 0;
}

// FUN_003ACA30
s32 FUN_003aca30(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003aca30-0x003aca38
    return 0;
}

// FUN_003ACA40
s32 FUN_003aca40(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003aca40-0x003aca48
    return 0;
}

// FUN_003ACA50
s32 FUN_003aca50(u32 arg, ItfMesCmdCtx* ctx)
{
    if ((gFrFontGlyphFlags & 4) == 0) {
        FUN_003b2400(ctx);
    }
    return 0;
}

// FUN_003ACA90
s32 FUN_003aca90(u32 arg, ItfMesCmdCtx* ctx)
{
    gFrFontStateFlags = gFrFontStateFlags | 2;
    return 0;
}

// FUN_003ACAB0
u32 FUN_003acab0(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 result;

    if ((gFrFontGlyphFlags & 8) != 0) {
        gFrFontStateFlags = gFrFontStateFlags | 1;
        result = 1;
    } else {
        if ((gFrFontGlyphFlags & 0x20) != 0) {
            FUN_003b2400(ctx);
        }
        result = 0;
    }
    return result;
}

// FUN_003ACB10
s32 FUN_003acb10(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;

    ctx->slot[3] = itfMesCmdArg(itfMesCmdData(ctx));
    data = ctx->stream + ctx->pos;
    ctx->extra = itfMesCmdArg(data + 2);
    return 0;
}

static inline s32 itfMesReadBiasedArg(const u8 *bytes, s32 offset)
{
    u8 low = bytes[offset] - 1;
    u8 high = bytes[offset + 1];
    if (high == 0xff) {
        high = 0;
    } else {
        high--;
    }
    return high << 8 | low;
}

/* measured: itfMesCmdPlayEventVoice nd 260 -> 0; keep each biased argument decode independent. */
#pragma push
#pragma opt_common_subs off
// FUN_003ACBC0
s32 itfMesCmdPlayEventVoice(u32 unused, ItfMesCmdCtx *ctx)
{
    s32 eventId;
    s32 sceneId;
    s32 lineId;
    char path[64];

    eventId = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    sceneId = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    lineId = itfMesReadBiasedArg(ctx->stream + ctx->pos, 4);
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    /* Voice commands encode event IDs from 0 through 500. */
    if (eventId >= 0 && eventId <= 400) {
        sprintf(path, "sound/voice_e%03d_%03d/%03d_%03d%05d.adx", eventId, sceneId, eventId, sceneId, lineId);
    } else if (eventId >= 401 && eventId <= 500) {
        sprintf(path, "sound/voice_e%03d_%03d/%03d_%03d_%04d.adx", eventId, sceneId / 20, eventId, sceneId, lineId);
    }
    func_0010a370(2, path);
    return 0;
}

#pragma pop

// FUN_003ACDA0
s32 FUN_003acda0(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 packed;

    packed = itfMesCmdArg(itfMesCmdData(ctx));
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    if ((gFrFontGlyphFlags & 0x100) != 0) {
        return 0;
    }
    func_0010a2e0(2, 2, packed);
    return 0;
}

/* measured: FUN_003ace60 nd 130 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003ACE60
u32 FUN_003ace60(u32 unused, ItfMesCmdCtx *ctx)
{
    u32 first;
    u32 second;

    first = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    second = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);

    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    if ((gFrFontGlyphFlags & 0x100) != 0) {
        return 0;
    }
    func_0010a2e0(first, 2, second);
    return 0;
}
#pragma pop

// FUN_003ACF80
u32 FUN_003acf80(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 packed;

    packed = itfMesCmdArg(itfMesCmdData(ctx));
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    func_0010a2e0(2, 2, packed);
    return 0;
}
/* measured: FUN_003ad030 nd 110 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003AD030
u32 FUN_003ad030(u32 unused, ItfMesCmdCtx *ctx)
{
    u32 first;
    u32 second;

    first = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    second = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);

    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        return 0;
    }
    func_0010a2e0(first, 2, second);
    return 0;
}
#pragma pop

// FUN_003AD130
s32 FUN_003ad130(u32 value, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad130-0x003ad1ac
    if (ctx->target->commandPending != 0) {
        ctx->target->commandChanged = 1;
    }
    ctx->target->commandOwner = value;
    ctx->target->commandValue = itfMesCmdArg(itfMesCmdData(ctx));
    return 0;
}

// FUN_003AD1B0
u32 FUN_003ad1b0(u32 value, ItfMesCmdCtx* ctx)
{
    // b210 floor: swapping the integer operand order fixed the independent load
    // order; only commutative addu orientation remains (ours 21186200; retail 21184300).
    if (ctx->target->commandPending != 0) {
        ctx->target->commandChanged = 1;
    }
    ctx->target->commandOwner = value;
    if (datGetFlag(FLG_OPT_VOICE) == 0) {
        ctx->target->commandValue = 0x23;
    } else {
        ctx->target->commandValue = (s16)itfMesCmdArg(itfMesCmdData(ctx));
    }
    if (ctx->target->commandValue < 0) {
        ctx->target->commandValue = 0;
    }
    return 0;
}

// FUN_003AD2A0
s32 FUN_003ad2a0(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad2a0-0x003ad354
    u8* data;

    gp0xffffb938 = itfMesCmdArg(itfMesCmdData(ctx));
    data = ctx->stream + ctx->pos;
    gp0xffffb93c = itfMesCmdArg(data + 2);
    gFrFontStateFlags = gFrFontStateFlags | 8;
    return 0;
}

// FUN_003AD360
s32 FUN_003ad360(u32 pending, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad360-0x003ad370
    ctx->target->commandPending = pending;
    return 0;
}

// FUN_003AD380
s32 FUN_003ad380(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ad380-0x003ad3f0
    if (itfMesCmdArg(itfMesCmdData(ctx)) != 0) {
        return 0;
    }
    gFrFontPauseFrames = 0x14;
    return 0;
}

// FUN_003AD400
u32 FUN_003ad400(u32 nameId, u32 variant, u32 unused, ItfMesCmdCtx* ctx)
{
    s32 icon = 0;
    s32 shift = 0;
    u8 saved = ctx->slot[1];
    const DatWeaponRecord* weapon;
    u32 flags;
    char prefix[8];  // Glyph prefix buffer, as in FUN_003ad640.

    ctx->slot[1] = 3;
    switch (datGetItemCategory(nameId)) {
    case 0:
        weapon = datGetWeaponRecord(nameId);
        flags = weapon->type;
        if (flags & 0xFF00) {
            shift = 8;
        }
        flags >>= shift;
        if (flags & 1) {
            icon = 0;
        } else if (flags & 2) {
            icon = 1;
        } else if (flags & 4) {
            icon = 2;
        } else if (flags & 8) {
            icon = 3;
        } else if (flags & 0x10) {
            icon = 4;
        } else if (flags & 0x20) {
            icon = 5;
        } else if (flags & 0x40) {
            icon = 6;
        } else if (flags & 0x80) {
            icon = 7;
        }
        break;
    case 1:
        icon = 9;
        break;
    case 2:
        icon = 10;
        break;
    case 3:
        icon = 11;
        break;
    case 4:
        icon = 13;
        break;
    }
    prefix[0] = 0x83;
    prefix[1] = icon + 0xC8;
    prefix[2] = '\0';
    FUN_003b22a0(ctx);
    FUN_003b2020(prefix, ctx);
    FUN_003b22a0(ctx);
    FUN_003b2020(datGetItemName(nameId, variant), ctx);
    ctx->slot[1] = saved;
    return 0;
}

// FUN_003AD640
u32 FUN_003ad640(u32 arg, ItfMesCmdCtx* ctx)
{
    // measured: the fixed message buffer cuts nd157 to nd1; lint: allow S003
    u16 index;
    u8 saved;
    char msg[8];

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        saved = ctx->slot[1];
        ctx->slot[1] = 3;
        msg[0] = 0x83;
        msg[1] = 0xd5;
        msg[2] = 0;
        FUN_003b22a0(ctx);
        FUN_003b2020(msg, ctx);
        FUN_003b22a0(ctx);
        FUN_003b1d90(index & 0xff, ctx);
        ctx->slot[1] = saved;
    }
    return 0;
}

/* The command reloads both stream fields for each argument (opt_common_subs off: nd 136 -> 0). */
#pragma push
/* Removing this loses FUN_003AD740 (MATCH nd0 -> MISMATCH nd136) - measured. */
#pragma opt_common_subs off
// FUN_003AD740
s32 FUN_003ad740(u32 owner, ItfMesCmdCtx* ctx)
{
    u16 variantIndex;
    u16 nameIndex;
    u32 variant;
    u32 name;
    const u32* variantEntry;
    const u32* nameEntry;

    variantIndex = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    nameIndex = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    name = 0;
    variant = 0;
    variantEntry = gFrFontTextSlots[variantIndex];
    if (variantEntry != NULL) {
        variant = *variantEntry;
    }
    nameEntry = gFrFontTextSlots[nameIndex];
    if (nameEntry != NULL) {
        name = *nameEntry;
    }
    FUN_003ad400(name, variant, owner, ctx);
    return 0;
}
#pragma pop

// FUN_003AD860
s32 FUN_003ad860(u32 arg, ItfMesCmdCtx* ctx)
{
    u16 index;
    u8 saved;

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        saved = ctx->slot[1];
        ctx->slot[1] = 3;
        FUN_003b22a0(ctx);
        FUN_003b1d90(index & 0xff, ctx);
        ctx->slot[1] = saved;
    }
    return 0;
}

// FUN_003AD930
s32 FUN_003ad930(u32 arg, ItfMesCmdCtx* ctx)
{
    u16 index;
    u8 saved;

    index = itfMesCmdArg(itfMesCmdData(ctx));
    if (gFrFontTextSlots[index] != 0) {
        saved = ctx->slot[1];
        ctx->slot[1] = 3;
        FUN_003b22a0(ctx);
        FUN_003b1d90(index & 0xff, ctx);
        ctx->slot[1] = saved;
    }
    return 0;
}


// FUN_003ADA00
u32 FUN_003ada00(u32 unused, ItfMesCmdCtx* ctx)
{
    char control[8];
    u8 low;
    u8 high;
    u8 savedMode;
    const u8* code;
    const char* message;
    u16 nameId;

    code = itfMesCmdData(ctx);
    low = code[0] - 1;
    high = code[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high--;
    }
    control[0] = 0x83;
    control[1] = 0xd5;
    control[2] = 0;
    savedMode = ctx->slot[1];
    ctx->slot[1] = 3;
    FUN_003b22a0(ctx);
    FUN_003b2020(control, ctx);
    FUN_003b22a0(ctx);
    nameId = high << 8 | low;
    message = datGetItemName(nameId, 0);
    FUN_003b2020(message, ctx);
    ctx->slot[1] = savedMode;
    return 0;
}

// FUN_003ADB00
s32 FUN_003adb00(u32 value, ItfMesCmdCtx* ctx)
{
    u16 nameId = itfMesCmdArg(itfMesCmdData(ctx));
    FUN_003ad400(nameId, 2, value, ctx);
    return 0;
}


/* The command reloads both stream fields for each argument (opt_common_subs off: nd 227 -> 0). */
#pragma push
/* Removing this loses FUN_003ADB80 (MATCH nd0 -> MISMATCH nd227) - measured. */
#pragma opt_common_subs off
// FUN_003ADB80
u32 FUN_003adb80(u32 unused, ItfMesCmdCtx* ctx)
{
    u32 type;
    u32 entry;
    u32 layer;
    u32 effectId;

    layer = itfMesReadBiasedArg(ctx->stream + ctx->pos, 4);
    type = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    entry = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    effectId = layer | ((type << 16) | (entry << 8));
    {
        u32 mode = itfMesReadBiasedArg(ctx->stream + ctx->pos, 6);
        s32 flags = 0;

        if (mode == 0) {
            flags |= 0x100;
        }
        fclBankManager003cf160(effectId, flags | 0x200);
    }
    return 0;
}
#pragma pop

// FUN_003ADD00
u32 FUN_003add00(void)
{
  fclCombine003cf520();
  return 0;
}

// FUN_003ADD30
u32 FUN_003add30(void)
{
  return 0;
}

/* measured: FUN_003add40 nd 151 -> 0 with separate argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003ADD40
u32 FUN_003add40(u32 unused, ItfMesCmdCtx* ctx)
{
    u32 type;
    u32 entry;
    u32 layer;
    u32 effectId;

    layer = itfMesReadBiasedArg(ctx->stream + ctx->pos, 4);
    type = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    entry = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    effectId = layer | ((type << 16) | (entry << 8));
    fclBankManager003cf160(effectId, 0);
    return 0;
}
#pragma pop

// FUN_003ADE60
s32 FUN_003ade60(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ade60-0x003ade68
    return 0;
}

/* Retail reloads the cursor for the second field (opt_common_subs off: nd 76 -> 0). */
#pragma push
/* Removing this loses FUN_003ADE70 (MATCH nd0 -> MISMATCH nd76) - measured. */
#pragma opt_common_subs off
// FUN_003ADE70
u32 FUN_003ade70(int unused, ItfMesCmdCtx* ctx)
{
    u32 resourceId;
    u16 value;

    resourceId = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    value = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    FUN_003bb060(resourceId, value);
    return 0;
}
#pragma pop

// FUN_003ADF40
u32 FUN_003adf40(void)
{
  return 0;
}

// FUN_003ADF50
u32 FUN_003adf50(void)
{
  return 0;
}

// FUN_003ADF60
u32 FUN_003adf60(void)
{
  return 0;
}

// FUN_003ADF70
s32 FUN_003adf70(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 value;
    s32 id;

    value = itfMesCmdArg(itfMesCmdData(ctx));
    clndGetCurrentWeekDay();
    id = FUN_0016dd40();
    datAddSocialLinkExp(id, value);
    return 0;
}

// FUN_003AE000
u32 itfPanelSelectThresholdTableValue(u32 unused, ItfMesCmdCtx *ctx)
{
  u32 packedValue;
  u32 id;
  u32 index;
  s32 thresholdTable[3] = {5, 10, 1000};
  s32 valueTable[3] = {0, 1, 2};

  packedValue = itfMesCmdArg(itfMesCmdData(ctx));

  clndGetCurrentWeekDay();
  id = FUN_0016dd40();
  datAddSocialLinkExp(id, packedValue);

  if (packedValue == 0) {
    return 0;
  }

  index = 0;
  while (index < 3) {
    if (thresholdTable[index] >= (int)packedValue) {
      break;
    }
    index = index + 1;
  }

  sdkSndStartStream(0, 0, 4, (s16)valueTable[index]);

  return 0;
}

// FUN_003AE140
s32 FUN_003ae140(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ae140-0x003ae148
    return 0;
}

// FUN_003AE150
s32 FUN_003ae150(u32 arg, ItfMesCmdCtx* ctx)
{
    // Retail 0x003ae150-0x003ae158
    return 0;
}

/* measured: FUN_003ae160 nd 122 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003AE160
s32 FUN_003ae160(u32 unused, ItfMesCmdCtx* ctx)
{
    s32 bank;
    s32 flagIndex;

    bank = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    flagIndex = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    {
        s32 flagBases[] = {0, 1024, 3072, 4096, 5120};

        datSetFlag(flagIndex + flagBases[bank], 1);
    }
    return 0;
}

#pragma pop

/* measured: FUN_003ae260 nd 122 -> 0 with independent argument decodes. */
#pragma push
#pragma opt_common_subs off
// FUN_003AE260
s32 FUN_003ae260(u32 unused, ItfMesCmdCtx* ctx)
{
    s32 bank;
    s32 flagIndex;

    bank = itfMesReadBiasedArg(itfMesCmdData(ctx), 0);
    flagIndex = itfMesReadBiasedArg(ctx->stream + ctx->pos, 2);
    {
        s32 flagBases[] = {0, 1024, 3072, 4096, 5120};

        datSetFlag(flagIndex + flagBases[bank], 0);
    }
    return 0;
}
#pragma pop

// FUN_003AE360
u32 FUN_003ae360(u32 unused, ItfMesCmdCtx* ctx)
{
    u32 greetingId;
    const char** row;

    greetingId = itfMesCmdArg(itfMesCmdData(ctx));
    FUN_003b22a0(ctx);
    row = PTR_s_Sayonara_006a24d0[greetingId];
    FUN_003b2020(row[FUN_0017c860(greetingId)], ctx);
    return 0;
}


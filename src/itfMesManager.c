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

#include "itfPanelTypes.h"
#include "frFontIds.h"
#include "itfMesIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "hsndIds.h"

typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
// Provisional name: the array length is unknown and the debug outline use is inferred from the callee drawing nothing
extern ItfMesEntry* gItfMesDebugOutlineEntry[];


typedef char ItfMesName[0x20];
// Provisional name: what the names are (filled by code outside the unit)
extern ItfMesName gItfMesNameTable6[];
// Provisional name: what the names are (filled by code outside the unit)
extern ItfMesName gItfMesNameTable7[];
// Provisional name: the byte is used as a text pointer (looks mistyped)
extern s8 gItfMesByteTable9[];

#define ITFMES_HANDLE_STRIDE            0x34
#define ITFMES_HANDLE_ACTIVE_MES_OFFSET 0x2c

typedef struct ItfMesHandleSystem
{
    u8 bytes[0x100]; // Interpreted as an array of ItfMesHandleSlot
} ItfMesHandleSystem;

typedef struct ItfMesTextWork
{
  u8 pad_00[0x10];
  u32 flags;
  u16 pad_14;
  s16 lineStart;
  s16 lineEnd;
} ItfMesTextWork;


typedef struct ItfMesChoiceWork
{
  u8 pad_00[0x26];
  s16 count;
  ItfMesChoiceEntry entries[15];
} ItfMesChoiceWork;

static ItfMesHandleSystem sItfMesHandleSystem;

// Provisional name: whether it is a debug toggle or a leftover is not shown since only the reading side exists
extern u32 gItfMesTriangleSkipBlocked;




/* Region 0x390000-0x3CFFFF recovered prototypes */
s32 itfMesMngInitialize(BmdHeader* bmdHeader);
u32 itfMesMngCheckBmdMagic(BmdHeader* bmdHeader);
u32 itfMesMngRequestMessage(s32 handleIndex,s32 recordIndex,u16 textIndex);
void itfMesMngOpenChoice(s32 windowIndex, u32 recordIndex);
u32 itfMesMngApplyWindowPreset(u32 windowIndex,int type);
void itfMesApplyRelocs(int output, int base, int relocs, u32 length);
void itfMesUpdateLabelFrame(ItfMes* object);
void itfMesMoveChoiceCursor(ItfMesSelection* selection, int delta);
s32 itfMesFindBoundChoice(ItfMesSelection* selection);
void itfMesDrawMarker(ItfMes* object);
void itfMesListEnableVisible(FrFontLineLayout* line);
extern u32 frFontMaskFlags(u32 mask);
extern void frFontResetLineSpacing(void);
extern void frFontSetLineSpacing(s32 pending);
FrFontLineLayout* itfMesListFirst(FrFontLineLayout* line);
s32 itfMesListLineCount(FrFontLineLayout* first, FrFontLineLayout* last);
void itfMesBuildPageText(ItfMes* object);
u8* itfMesGetLabelText(ItfMes* object);
void itfMesRowCaptureStyle(FrFontLineLayout* line, ItfMesRow* row);
static void itfMesPaintChoiceRow();
void itfMesUpdateFrames(ItfMes* object);
void itfMesUpdateRow(ItfMes* object);
void itfMesUpdateMarker(ItfMes* object);
void itfMesDraw(ItfMes* object);
void itfMesDrawFrames(ItfMes* object);
void* itfMesMngCalcTask(KwlnTask* task);
void* itfMesMngDrawTask(KwlnTask* task);
void itfMesMngShutdown(KwlnTask* task);

/* Region call-cast macros */

/* declarations hoisted from between function bodies */



/* Script command 0: show message record N in the standard window and return once it has been confirmed. */
// FUN_003A2150
u32 itfMesCmdWindowShowMessage(void)
{
    s32 windowIndex;
    s32 recordIndex;
    ItfMes* object;
    ItfMesRow* row;

    windowIndex = scrGetMesHandleIdx();
    if (windowIndex < 0) {
        return 1;
    }
    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x202);
    recordIndex = scrGetIntPara(0);
    row = &object->row;
    if (row->state == ITF_MES_ROWSTATE_IDLE) {
        itfMesMngApplyWindowPreset(windowIndex, ITF_MES_WINDOW_DIALOG);
        if (itfMesMngRequestMessage(windowIndex, recordIndex, 0) == 0) {
            return 1;
        }
    } else if (row->state < 0) {
        row->state = ITF_MES_ROWSTATE_IDLE;
        return 1;
    }
    return 0;
}
/* Script command 38 handler: shows one message in the type-6 box (window preset 6, flag 0x200000; the row's font
 * list gets font slot 0, palette 0 and reveal speed 0x20), then closes the window itself (row state -1 -> close,
 * -2 -> wait until closed) and restores the type-4 preset. */
// Provisional name: the function may serve only other message kinds (the shots have the Fuuka support line, the wheel and the banner)
// FUN_003A2260
u32 itfMesCmdWindowShowPopup(void)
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
    if (row->state == ITF_MES_ROWSTATE_IDLE) {
        itfMesMngApplyWindowPreset(index, ITF_MES_WINDOW_POPUP);
        itfMesMngSetFlagBits(index, ITF_MES_OPEN_WITH_MESSAGE);
        result = itfMesMngRequestMessage(index, handle, 0);
        fclMiscApplyMessageLayout(index);
        itfMesMngStyleRowText(index, 0, 0, 0x20, 0);
        if (result == 0) {
            return 1;
        }
    } else if (row->state < 0) {
        if (row->state == ITF_MES_ROWSTATE_DONE) {
            itfMesMngCloseWindow(index);
            itfMesMngReleaseRowText(index, 0);
            row->state = ITF_MES_ROWSTATE_CLOSING;
        } else if ((object->flags & ITF_MES_FRAME_PHASE_MASK) == ITF_MES_FRAME_CLOSED) {
            itfMesMngApplyWindowPreset(index, ITF_MES_WINDOW_DIALOG);
            itfMesLabelReset(&object->label, 1);
            itfMesRowReset(&object->row, 1);
            itfMesBoxInit(&object->box);
            itfMesMngClearFlagBits(index, ITF_MES_NO_SKIP);
            row->state = ITF_MES_ROWSTATE_IDLE;
            return 1;
        }
    }
    return 0;
}
/* Script command 39 handler: like the type-6 popup command (script command 38) but for window type 7, whose frame
 * (kind 14) draws nothing; the row's font list gets font slot 1, palette 5 and reveal speed 0x20, and the window
 * is not closed afterwards. */
// Provisional name: command 39 -> this handler is confirmed in gScrCmdTable (0x7b92b0, my own read), the window kind and the message behaviour are read from the body (shows a message in the frameless type-7 window)
// FUN_003A2440
u32 itfMesCmdWindowShowFramelessMessage(void)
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
    if (row->state == ITF_MES_ROWSTATE_IDLE) {
        itfMesMngApplyWindowPreset(index, ITF_MES_WINDOW_FRAMELESS);
        itfMesMngSetFlagBits(index, ITF_MES_OPEN_WITH_MESSAGE);
        result = itfMesMngRequestMessage(index, handle, 0);
        fclMiscApplyMessageLayout(index);
        itfMesMngStyleRowText(index, 1, 5, 0x20, 0);
        if (result == 0) {
            return 1;
        }
    } else if (row->state < 0) {
        row->state = ITF_MES_ROWSTATE_IDLE;
        return 1;
    }
    return 0;
}
// FUN_003A2580
s8 itfMesMngGetRowState(s32 windowIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x2bd);
    return object->row.state;
}
// FUN_003A25F0
void itfMesMngSetRowState(s32 windowIndex, u8 state)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x2d8);
    object->row.state = state;
}
/* COMM 3: the selected row can run tag 0x41 before the VM gets the cursor. See docs/modder-joins.md#dialogue-audit. */
// FUN_003A2660
u32 itfMesCmdWindowChoose(void)
{
    s32 windowIndex;
    s32 choiceRecordIndex;
    ItfMes* object;
    ItfMesSelection* selection;

    windowIndex = scrGetMesHandleIdx();
    if (windowIndex < 0) {
        return 1;
    }
    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x3a9);
    choiceRecordIndex = scrGetIntPara(0);
    selection = &object->selection;
    if (selection->state == ITF_MES_CHOICE_IDLE) {
        itfMesMngOpenChoice(windowIndex, choiceRecordIndex);
    } else if (selection->state < 0) {
        selection->state = ITF_MES_CHOICE_IDLE;
        scrSetIntReturnVal(selection->cursor);
        itfMesMngClearChoice(windowIndex);
        return 1;
    }
    return 0;
}
// FUN_003A2750
s16 itfMesMngGetChoiceState(s32 windowIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x424);
    return object->selection.state;
}
// FUN_003A27C0
void itfMesMngSetChoiceState(s32 windowIndex, u16 state)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x43a);
    object->selection.state = state;
}
// FUN_003A2830
s16 itfMesMngGetChoiceCursor(s32 windowIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x453);
    return object->selection.cursor;
}
// FUN_003A28A0
u32 itfMesCmdWindowSetHiddenMask(void)
{
    s32 index;
    u32 hiddenMask;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    hiddenMask = scrGetIntPara(0);
    itfMesMngSetChoiceHiddenMask(index, hiddenMask);
    return 1;
}
// FUN_003A2900
u32 itfMesCmdWindowOpen(void)
{
    s32 index;

    index = scrGetMesHandleIdx();
    if (index < 0) {
        return 1;
    }
    itfMesMngChangeWindowType(index, ITF_MES_WINDOW_DIALOG, 0);
    itfMesMngSetFlagBits(index, ITF_MES_OPEN_WITH_MESSAGE);
    return 1;
}
// FUN_003A2970
u32 itfMesCmdWindowClose(void)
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
        phase = object->flags & ITF_MES_FRAME_PHASE_MASK;
        if (phase == ITF_MES_FRAME_OPENING || phase == ITF_MES_FRAME_OPEN) {
            itfMesMngCloseWindow(index);
        }
        done = phase == ITF_MES_FRAME_CLOSED;
    }
    return done;
}
// FUN_003A2A30
void itfMesMngCloseWindow(s32 windowIndex)
{
    ItfMes* object;
    u32 flags;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x4f3);
    if (object->type == ITF_MES_WINDOW_DIALOG) {
        fclBankManagerCloseAllAndFlush();
    }
    flags = object->flags;
    if ((flags & ITF_MES_FRAME_PHASE_MASK) != ITF_MES_FRAME_CLOSED) {
        object->flags &= ~ITF_MES_FRAME_PHASE_MASK;
        object->flags |= ITF_MES_FRAME_CLOSING;
    }
    if ((flags & ITF_MES_LABEL_PHASE_MASK) != ITF_MES_LABEL_NONE) {
        flags = object->flags;
        object->flags &= ~ITF_MES_LABEL_PHASE_MASK;
        object->flags |= ITF_MES_LABEL_CLOSING;
    }
    itfMesMngReleaseRowText(windowIndex, 1);
    itfMesMngClearChoice(windowIndex);
    object->flags &= ~ITF_MES_OPEN_WITH_MESSAGE;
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
  itfMesMngSetVariable((s32)handle, (s32)slotIndex, (s32)value, format);
  return 1;
}
// FUN_003A2C10
u32 itfMesCmdWindowBindChoiceButton(void)
{
  s32 handle;
  u32 button;
  u32 choiceRow;

  handle = scrGetMesHandleIdx();
  if (handle < 0) {
    return 1;
  }
  button = scrGetIntPara(0);
  choiceRow = scrGetIntPara(1);
  itfMesMngBindChoiceButton((s32)handle, (s32)button, (s32)choiceRow);
  return 1;
}
/* Makes one of an entry's four message slots the active message object, keeping the previous flags and box. */
// Provisional name: the function may serve only other message kinds (the shots have the Fuuka support line, the wheel and the banner)
// FUN_003A2C90
ItfMesSlot* itfMesMngActivateSlot(ItfMesEntry* entry, s32 slotIndex)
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

    result = entry->links.index;
    mes = itfMesObjectCreate(bmdHeader);
    slot = itfMesInstallInFreeSlot(entry, mes);
    K_ASSERT(slot == 0, 0x6a8);

    itfMesMngActivateSlot(entry, slot);
    gItfMesManager.windowCount++;
    printf("itfMesMngInitialize() type=%d\n", mes->type);
    return result;
}
// FUN_003A2EF0
ItfMes* itfMesObjectCreate(BmdHeader* bmd)
{
    ItfMes* mes;

    K_ASSERT(itfMesMngCheckBmdMagic(bmd) == 1, 0x6d3);
    if (datGetFlag(FLG_MES_RW_ALLOC) != 0) {
        mes = RwMalloc(sizeof(ItfMes), rwMEMHINTDUR_GLOBAL);
    } else {
        mes = H_Malloc(sizeof(ItfMes));
    }
    mes->bmd = NULL;
    itfMesObjectSetRecord(mes, bmd);
    mes->flags = 0;
    mes->value = 0;
    mes->type = ITF_MES_WINDOW_DEFAULT;
    mes->callback = NULL;
    itfMesLabelReset(&mes->label, 1);
    itfMesRowReset(&mes->row, 1);
    itfMesChoiceReset(&mes->selection);
    itfMesBoxInit(&mes->box);
    itfMesClearSlots(&mes->slots);
    itfMesPlacementReset(&mes->placement, 0);
    return mes;
}
// FUN_003A3010
u32 itfMesRecordCount(BmdHeader* bmd)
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
            itfMesMngFreeHandle(mesHandleIdx);
        }
    }
}
/* measured: itfMesMngRequestMessage nd 384 -> 0 with opt_propagation off, retaining the installed label width. */
#pragma push
#pragma opt_propagation off
/* Request a message in a window handle: build its text list, set the flags, centre the rows and open the window
 * (prints "open message request!!"). */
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
    row->pageIndex = textIndex;
    row->pageCount = record->count;
    if (record->count == 0) {
        return 0;
    }

    itfMesApplySlotTable(&object->slots);
    if (object->fontData != 0) {
        frFontLoadSystemSlot(object->fontData);
    }
    frFontSetFlagBits(FRFONT_GLYPH_NO_VOICE);
    itfMesBuildPageText(object);
    frFontClearFlagBits(FRFONT_GLYPH_NO_VOICE);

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
                text = itfMesMngGetVariableText(handleIndex, installedLabel & 0x7fff);
                label->list = frFontBuildTextSimple(label->x, label->y, 0, 1, 0, 0xff, text, 0);
            } else {
                text = itfMesGetLabelText(object);
                label->list = frFontBuildTextSimple(label->x, label->y, 0, 1, 0, 0xff, text, 0);
            }
            width = frFontListRowWidth(0, label->list);
            if (width > 0x68) {
                frFontSetLinePosition(label->list, label->x, label->y);
            } else {
                frFontListCenterRows(0x5c0, label->y, label->list);
            }
            itfMesListSetDepthBits(label->list, object->value);
        }
    }
    if (object->label.list != 0) {
        frFontSetListColor(object->label.list, -1);
        frFontSetListPalette(object->label.list, 1);
    }
    itfMesUpdateLabelFrame(object);
    phase = object->flags & ITF_MES_FRAME_PHASE_MASK;
    if ((object->flags & ITF_MES_OPEN_WITH_MESSAGE) && (phase == ITF_MES_FRAME_CLOSED || phase == ITF_MES_FRAME_CLOSING)) {
        printf("open message request!!\n");
        itfMesCreateWindowFrame(object);
        itfPnlRunResetStep(object->box.frame[1]);
        object->flags &= ~ITF_MES_ROW_PHASE_MASK;
        object->flags |= ITF_MES_ROW_OPENING;
    } else {
        object->flags &= ~ITF_MES_ROW_PHASE_MASK;
        object->flags |= ITF_MES_ROW_REVEALING;
    }
    row->state = ITF_MES_ROWSTATE_SHOWING;
    object->flags |= ITF_MES_JUST_REQUESTED;
    printf("itfMesMngRequestMessage() type=%d \n", object->type);
    return 1;
}
#pragma pop









// FUN_003A3420
void itfMesMngReleaseRowText(s32 windowIndex, s32 releaseLabel)
{
    if (windowIndex < 0) {
        return;
    }
    itfMesReleaseRowText(gItfMesManager.entries[windowIndex].object, releaseLabel);
}
/* Release the text list of one row when it has faded and reset its label. */
// FUN_003A3470
void itfMesReleaseRowText(ItfMes* object, s32 releaseLabel)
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
    itfMesRowReset(row, 0);
    object->flags &= ~ITF_MES_ROW_PHASE_MASK;
    object->flags &= ~ITF_MES_HIDE_TEXT;
    if (releaseLabel != 0) {
        label = &object->label;
        list = label->list;
        if (list != 0) {
            frFontListReleaseWhenFaded(list);
            label->list = 0;
        }
        itfMesLabelReset(&object->label, 0);
    }
}
/* Builds the frame behind a type-3 choice list: centres the list, measures the widest row, registers a kind-9
 * frame around it and starts the choice-frame opening phase. */
// Provisional name: role read from the body and callers (Builds the frame behind a type-3 choice list (frame kind 9)), no retail string names it, never executed in the 96 traced runs
// FUN_003A3530
void itfMesCreateChoiceFrameType3(ItfMes* object)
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
    frFontListCenterRows(0x1000, 0x4b0, selection->list);
    height = selection->count * 200;
    for (i = 0; i < selection->count; i++) {
        width = frFontListRowWidth(i, selection->list);
        if (maxWidth < width) {
            maxWidth = width;
        }
    }
    box->frame[2] = itfPnlRegist2(ITF_PNL_CHOICE_SHADE, gItfMesManager.frameBase);
    width = maxWidth / 2;
    itfPnlSetPosition(box->frame[2], 0xe00 - width, 0x430, width + 0x1200, height + 0x530, object->value);
    itfPnlSetColor(box->frame[2], 0, 0, 0, 0);
    object->flags &= ~ITF_MES_CHOICE_FRAME_PHASE_MASK;
    object->flags |= ITF_MES_CHOICE_FRAME_OPENING;
}
/* Builds the frame behind a type-4 (dialog) choice list: measures the widest row, registers a kind-11 frame sized
 * by the row count and starts the choice-frame opening phase. */
// FUN_003A3680
void itfMesCreateChoiceFrameType4(ItfMes* object)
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
        width = frFontListRowWidth(i, selection->list);
        if (maxWidth < width) {
            maxWidth = width;
        }
    }
    box->frame[2] = itfPnlRegist2(ITF_PNL_DIALOG_CHOICE, gItfMesManager.frameBase);
    width = maxWidth / 2;
    itfPnlSetPosition(box->frame[2], 0xef0 - width, 0x788, width + 0xef0, height + 0x788, object->value);
    itfPnlSetColor(box->frame[2], 0, 0, 0, 0);
    object->flags &= ~ITF_MES_CHOICE_FRAME_PHASE_MASK;
    object->flags |= ITF_MES_CHOICE_FRAME_OPENING;
}
/* measured: itfMesMngOpenChoice nd 24 -> 0 with opt_propagation off for row height. */
#pragma push
#pragma opt_propagation off
// FUN_003A37C0
void itfMesMngOpenChoice(s32 windowIndex, u32 recordIndex)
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

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x8ba);
    entry = itfMesRecordEntry(object, recordIndex);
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
            frFontRunTagInText(*text, 0, FRFONT_TAG_TOKEN(3, FRFONT_TAG_HIDE_CHOICE_IF));
            if (frFontMaskFlags(FRFONT_STATE_HIDE_CHOICE) != 0) {
                hidden |= 1U << i;
            }
        }
    }
    selection->hiddenMask |= hidden;
    visible = itfMesCountClearBits(record->count, selection->hiddenMask);
    switch (object->type) {
    case ITF_MES_WINDOW_DIALOG:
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
    if (object->fontData != 0) {
        frFontLoadSystemSlot(object->fontData);
    }
    selection->list = itfMesBuildChoiceList(record->texts, record->count, selection->hiddenMask, selection->x, y,
                                  object->value, step, 1);
    selection->count = visible;
    object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
    object->flags |= ITF_MES_CHOICE_REQUESTED;
    switch (object->type) {
    case ITF_MES_WINDOW_CHOICE_CENTERED:
        itfMesCreateChoiceFrameType3(object);
        break;
    case ITF_MES_WINDOW_DIALOG:
        itfMesCreateChoiceFrameType4(object);
        break;
    }
    selection->state = ITF_MES_CHOICE_OPENING;
    selection->recordIndex = recordIndex;
}
#pragma pop
// FUN_003A3AB0
void itfMesMngClearChoice(s32 windowIndex)
{
    itfMesClearChoice(gItfMesManager.entries[windowIndex].object);
}
// FUN_003A3B00
void itfMesClearChoice(ItfMes* object)
{
    ItfMesSelection* selection;

    K_ASSERT(object != NULL, 0x932);
    selection = &object->selection;
    if (selection->list != 0) {
        frFontListReleaseWhenFaded(selection->list);
        selection->list = 0;
    }
    selection->state = ITF_MES_CHOICE_IDLE;
    selection->count = 0;
    selection->cursor = -1;
    selection->hiddenMask = 0;
    object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
    object->flags &= ~ITF_MES_HIDE_CHOICE;
}
// FUN_003A3BA0
void itfMesMngSetChoiceHiddenMask(s32 windowIndex, u32 hiddenMask)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x956);
    object->selection.hiddenMask = hiddenMask;
}
/* Place the choice cursor of a window on entry entryIndex, counting only the entries not hidden by the selection's
 * hiddenMask. */
// FUN_003A3C10
void itfMesMngSetChoiceCursor(s32 windowIndex, s32 entryIndex)
{
    ItfMes* object;
    ItfMesSelection* selection;
    u32 mask;
    s32 i;
    s32 visible;
    s32 line;

    object = gItfMesManager.entries[windowIndex].object;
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
/* measured: itfMesMngApplyWindowPreset edit instructions 266 -> 0 with the label/row moves and the flag setters expanded
   (scoped auto_inline at their definitions); the standalone callees keep their bytes. The label
   move is a static helper retail never emits: its assert line 0x996 sits between itfMesMngSetChoiceCursor's
   0x96b and itfMesMngSetRowPosition's 0x9d0, and 003a4360 holds its only expansions. */
#pragma push
#pragma auto_inline on
static inline void itfMesMngMoveLabel(s32 windowIndex, s32 x, s32 y)
{
    ItfMes* object;
    ItfMesLabel* label;
    s32 dx;
    s32 dy;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x996);
    label = &object->label;
    dx = x - label->x;
    dy = y - label->y;
    if (dx != 0 || dy != 0) {
        itfMesListMove(label->list, dx, dy);
        label->x = x;
        label->y = y;
    }
}
// FUN_003A3CE0
void itfMesMngSetRowPosition(s32 windowIndex, s32 x, s32 y)
{
    ItfMes* object;
    ItfMesRow* row;
    s32 dx;
    s32 dy;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x9d0);
    row = &object->row;
    dx = x - row->x;
    dy = y - row->y;
    if (dx != 0 || dy != 0) {
        itfMesListMove(row->list, dx, dy);
        row->x = x;
        row->y = y;
    }
}
#pragma pop
// FUN_003a3da0
u32 itfMesMngGetFlags(s32 windowIndex)
{
    u32* p;

    p = ((ItfMesHandleSlot*)sItfMesHandleSystem.bytes)[windowIndex].object;
    K_ASSERT(p != NULL, 0xa54);
    return *p;
}
/* measured: itfMesMngApplyWindowPreset edit instructions 266 -> 0, flag setters expanded (see itfMesMngSetChoiceCursor's neighbour above). */
#pragma push
#pragma auto_inline on
// FUN_003A3E10
void itfMesMngSetFlagBits(s32 windowIndex, u32 flags)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xa81);
    object->flags |= flags & ITF_MES_OUTSIDE_FLAG_MASK;
}
// FUN_003A3E90
void itfMesMngClearFlagBits(s32 windowIndex, u32 flags)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xa96);
    object->flags &= ~(flags & ITF_MES_OUTSIDE_FLAG_MASK);
}
#pragma pop
// FUN_003A3F20
s16 itfMesMngGetChoiceCursorAlt(s32 windowIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xaa9);
    return object->selection.cursor;
}
// FUN_003A3F90
u8* itfMesMngGetVariableText(s32 windowIndex, s32 slot)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xada);
    return object->slots.objects[slot];
}


/* Stores a formatted value in message variable slot `slot` (SET_MSG_VAR): the format selects decimal text, an item
 * / skill / arcana / character name, a decorated number or a raw 4-byte value. */
// FUN_003A4010
void itfMesMngSetVariable(s32 windowIndex, s32 slot, s32 value, u32 format)
{
    char buffer[0x10];
    u16 text[0x20];
    u16* cursor;
    u16* end;
    s8 flag;

    switch (format) {
    case ITF_MES_VAR_NUMBER:
        sprintf(buffer, "%d");
        itfMesMngSetVariableText(windowIndex, slot, buffer);
        break;
    case ITF_MES_VAR_CHARACTER_NAME:
        itfMesMngSetVariableText(windowIndex, slot, gDatCharNames[value].text);
        break;
    case ITF_MES_VAR_ARCANA_NAME:
        itfMesMngSetVariableText(windowIndex, slot, gDatArcanaNames[value].text);
        break;
    case ITF_MES_VAR_ITEM_NAME:
        itfMesMngSetVariableText(windowIndex, slot, datGetItemName((s16)(value & 0xffff), 2));
        break;
    case ITF_MES_VAR_RAW_VALUE:
        itfMesMngSetVariableValue(windowIndex, slot, value);
        break;
    case ITF_MES_VAR_DECORATED_NUMBER:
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
            end = itfMesFormatDigits(value, cursor);
            end[0] = 0xa680;
            end[1] = 0;
        }
        itfMesMngSetVariableText(windowIndex, slot, text);
        break;
    case ITF_MES_VAR_SKILL_NAME:
        itfMesMngSetVariableText(windowIndex, slot, gSkillNameTable[value]);
        break;
    case ITF_MES_VAR_NAME_TABLE_6:
        itfMesMngSetVariableText(windowIndex, slot, gItfMesNameTable6[value]);
        break;
    case ITF_MES_VAR_NAME_TABLE_7:
        itfMesMngSetVariableText(windowIndex, slot, gItfMesNameTable7[value]);
        break;
    case ITF_MES_VAR_BYTE_TABLE:
        flag = gItfMesByteTable9[value];
        itfMesMngSetVariableText(windowIndex, slot, (const void*)flag);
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
void itfMesMngSetVariableText(s32 windowIndex, s32 slot, const void* text)
{
    itfMesObjectSetString(gItfMesManager.entries[windowIndex].object, slot, text, 0);
}
// FUN_003A4270
void itfMesMngSetVariableValue(s32 windowIndex, s32 slot, u32 value)
{
    itfMesObjectSetNumber(gItfMesManager.entries[windowIndex].object, slot, value);
}
// FUN_003A42C0
BmdHeader* itfMesObjectSetRecord(ItfMes* mes, BmdHeader* bmd)
{
    BmdHeader* old;
    ItfMesRecordTail* tail;
    struct FrFontFileHeader* font;

    K_ASSERT(mes != NULL, 0xc0d);
    old = mes->bmd;
    mes->bmd = bmd;
    itfMesRecordFixup(bmd);
    tail = itfMesRecordTail(bmd);
    if (bmd->magic == BMD_HEADER_MAGIC1) {
        font = tail->font;
    } else {
        font = 0;
    }
    mes->fontData = font;
    return old;
}
/* Applies the preset of window type 4..7: switches the window type and sets or clears the option flags 0x02000000,
 * 0x04000000, 0x100000, 0x400000 and 0x800000; types 4 and 5 also move the label and the text row to their
 * position, type 4 also sets the marker position. */
// FUN_003A4360
u32 itfMesMngApplyWindowPreset(u32 windowIndex, int type)
{
    switch (type) {
    case ITF_MES_WINDOW_DIALOG:
        itfMesMngMoveLabel(windowIndex, 0x290, 0xa48);
        itfMesMngSetRowPosition(windowIndex, 0x360, 0xb18);
        itfMesMngChangeWindowType(windowIndex, ITF_MES_WINDOW_DIALOG, 0);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_NO_BUST_WAIT);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_NO_MARKER);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_NO_SKIP);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_AUTO_END);
        itfMesMngSetMarkerPosition(windowIndex, 0x231, 0x18b);
        break;
    case ITF_MES_WINDOW_ASSIST:
        itfMesMngMoveLabel(windowIndex, 0xa0, 0x28);
        itfMesMngSetRowPosition(windowIndex, 0x790, 0xb8);
        itfMesMngChangeWindowType(windowIndex, ITF_MES_WINDOW_ASSIST, 0);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_BUST_WAIT);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_BUTTON_ADVANCE);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_MARKER);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_SKIP);
        break;
    case ITF_MES_WINDOW_POPUP:
        itfMesMngChangeWindowType(windowIndex, ITF_MES_WINDOW_POPUP, 0);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_NO_BUST_WAIT);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_NO_MARKER);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_SKIP);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_AUTO_END);
        break;
    case ITF_MES_WINDOW_FRAMELESS:
        itfMesMngChangeWindowType(windowIndex, ITF_MES_WINDOW_FRAMELESS, 0);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_BUST_WAIT);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_NO_MARKER);
        itfMesMngSetFlagBits(windowIndex, ITF_MES_NO_SKIP);
        itfMesMngClearFlagBits(windowIndex, ITF_MES_AUTO_END);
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
    if ((mes->flags & (ITF_MES_LABEL_PHASE_MASK | ITF_MES_FRAME_PHASE_MASK)) == 0) {
        if (mes->type != type || box->alpha != alpha) {
            mes->type = type;
            printf("itfMesMngChangeWindowType() type=%d\n", type);
            itfMesBoxSetType(&mes->box, type, alpha);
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
/* Bind a pad button (0..15; 6 is mapped to 5, 0xc and 0xe are refused) to a choice row of the window's selection;
 * returns 0 when refused. */
// FUN_003A4A70
u32 itfMesMngBindChoiceButton(s32 windowIndex, s32 button, s32 choiceRow)
{
    ItfMes* object;
    ItfMesSelection* selection;
    ItfMesChoiceEntry* binding;
    s32 bindingCount;
    s32 i;

    object = gItfMesManager.entries[windowIndex].object;
    selection = &object->selection;
    binding = NULL;
    if (button < 0 || button >= 0x10) {
        return 0;
    }
    if (button == ITF_CHOICE_BUTTON_CROSS) {
        button = 5;
    }
    if (button == ITF_CHOICE_BUTTON_CROSS || button == ITF_CHOICE_BUTTON_UP || button == ITF_CHOICE_BUTTON_DOWN) {
        return 0;
    }
    i = 0;
    bindingCount = selection->bindingCount;
    while (i < bindingCount) {
        if (selection->bindings[i].button == button) {
            binding = &selection->bindings[i];
            break;
        }
        i++;
    }
    if (binding == NULL) {
        if (bindingCount >= 0xf) {
            return 0;
        }
        binding = &selection->bindings[bindingCount];
        selection->bindingCount++;
    }
    binding->button = button;
    binding->choiceRow = choiceRow;
    return 1;
}
#pragma pop
/* Measures text `textIndex` of a record without showing it: builds the font list, takes the widest row's width and
 * releases the list. */
// FUN_003A4B90
u32 itfMesMngMeasureText(s32 windowIndex, s32 recordIndex, s32 textIndex)
{
    u32 width;
    FrFontLineLayout* list;
    u8* text;
    ItfMesTextRecord* record;
    ItfMesRecordEntry* entry;
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xcfe);
    entry = itfMesRecordEntry(object, recordIndex);
    K_ASSERT(entry->kind == 0, 0xd03);
    record = (ItfMesTextRecord*)entry->data;
    if (record->count == 0) {
        return 0;
    }
    itfMesApplySlotTable(&object->slots);
    if (object->fontData != 0) {
        frFontLoadSystemSlot(object->fontData);
    }
    text = itfMesRecordTextAt(record, textIndex);
    if (text == 0) {
        return 0;
    }
    list = frFontBuildTextDefault(0, 0, text, 0);
    width = itfMesListWidth(list);
    frFontListReleaseWhenFaded(list);
    return width;
}
// FUN_003A4CE0
void itfMesMngSetup(void)
{
    ItfMesEntry* entry;

    gItfMesManager.windowCount = 0;
    gItfMesManager.flushCount = 0;
    gItfMesManager.flags = 0;
    fmGslContPoolInit(&gItfMesManager.pool, &gItfMesManager.entries[0].links, 0x40, sizeof(ItfMesEntry));
    for (entry = (ItfMesEntry*)gItfMesManager.pool.unusedHead; entry != NULL; entry = (ItfMesEntry*)entry->links.next) {
        entry->object = NULL;
    }
    dds3InitProcess("CalcMsgMng", 0x106f, 0, 0, itfMesMngCalcTask, itfMesMngShutdown, NULL);
    kwlnTaskInit("DrawMsgMng", 0x1cbf, itfMesMngDrawTask, itfMesMngShutdown, NULL);
    printf("[%s] init mes manage\n", "itfMesManager.c");
}
/* Frees a window handle: releases its frames, frees the message objects of its four slots, unlinks the pool entry
 * and decrements windowCount. */
// FUN_003A4DD0
void itfMesMngFreeHandle(s32 windowIndex)
{
    ItfMesEntry* entry;
    ItfMes** mesPtr;
    ItfMes* mes;
    s32 slot;

    entry = &gItfMesManager.entries[windowIndex];
    if (entry->object != NULL) {
        itfMesReleaseFrames(entry->object);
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
            itfMesObjectFree(mes);
        }
    }
    fmGslContPoolUnlink(&entry->links, &gItfMesManager.pool);
    gItfMesManager.windowCount--;
}
/* Releases and frees one message object: row, label and choice lists, the variable slots, then the object itself. */
// FUN_003A4EF0
void itfMesObjectFree(ItfMes* object)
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
        itfMesRowReset(row, 0);
        object->flags &= ~ITF_MES_ROW_PHASE_MASK;
        object->flags &= ~ITF_MES_HIDE_TEXT;
        label = &object->label;
        if (label->list != 0) {
            frFontListReleaseWhenFaded(label->list);
            label->list = 0;
        }
        itfMesLabelReset(&object->label, 0);
        K_ASSERT(object != NULL, 0x932);
        selection = &object->selection;
        if (selection->list != 0) {
            frFontListReleaseWhenFaded(selection->list);
            selection->list = 0;
        }
        selection->state = ITF_MES_CHOICE_IDLE;
        selection->count = 0;
        selection->cursor = -1;
        selection->hiddenMask = 0;
        object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
        object->flags &= ~ITF_MES_HIDE_CHOICE;
        itfMesFreeSlots(&object->slots);
        object->flags = 0;
        H_Free(object);
    }
}
// FUN_003A5030
void itfMesRecordFixup(BmdHeader* bmd)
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
u32 itfMesMngGetRecordKind(s32 windowIndex, s32 recordIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xf30);
    return object->bmd->entries[recordIndex].kind;
}
// FUN_003A51A0
u32 itfMesMngGetRecordCount(s32 windowIndex)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xf47);
    return object->bmd->entryCount;
}
#undef frFontSetListMode
#undef frFontSetListRevealStep
#undef frFontSetListSlot
#undef frFontSetListPalette
// FUN_003A5210
void itfMesMngStyleRowText(s32 index, s32 slot, u8 effect, u8 flags, s32 nodeId)
{
    FrFontLineLayout* list;

    list = gItfMesManager.entries[index].object->row.list;
    frFontSetListMode(list, flags & 0xff);
    frFontSetListRevealStep(list, nodeId);
    frFontSetListSlot(list, slot);
    frFontSetListPalette(list, effect & 0xff);
}
// Provisional name: the function may serve only other message kinds (the shots have the Fuuka support line, the wheel and the banner)
// FUN_003A52C0
FrFontLineLayout* itfMesMngBuildRecordTextWithSlots(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 handle, s32 recordIndex)
{
    FrFontLineLayout* list;

    itfMesApplySlotTable(&gItfMesManager.entries[handle].object->slots);
    list = itfMesMngBuildRecordText(x, y, scale, color, style, effect, 0, handle, recordIndex);
    frFontSetListSlot(list, style);
    return list;
}


/* Builds the font list for the first text of a record at pixel position (x, y) (asserts on a missing record or
 * text), sets its colour and, when bit 0 of flags is set, its palette. */
// FUN_003A53B0
FrFontLineLayout* itfMesMngBuildRecordText(s32 x, s32 y, f32 scale, u32 color, s32 fontSlot, s32 palette, u32 flags, s32 windowIndex, s32 recordIndex)
{
    ItfMes* object;
    BmdHeader* bmd;
    ItfMesRecordEntry* base;
    ItfMesRecordEntry* entry;
    ItfMesTextRecord* record;
    u8* text;
    FrFontLineLayout* list;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0xfad);
    bmd = object->bmd;
    base = bmd->entries;
    entry = &base[recordIndex];
    K_ASSERT(entry != NULL, 0xfb0);
    record = (ItfMesTextRecord*)entry->data;
    K_ASSERT(record != NULL, 0xfb3);
    text = itfMesRecordTextAt(record, 0);
    K_ASSERT(text != 0, 0xfb6);
    list = frFontBuildTextSimple(x << 4, y << 3, fontSlot, palette, 0, 0xff, text, 0);
    if ((flags & 1) != 0) {
        frFontSetListPalette(list, palette);
    }
    frFontSetListColor(list, color);
    return list;
}
// Provisional name: role read from the body and callers (Builds the font list for a record's text with default flags), no retail string names it | runev1 run, still open: a stall does not show what it builds
// FUN_003A5540
FrFontLineLayout* itfMesMngBuildRecordTextSimple(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 handle, s32 recordIndex)
{
    return itfMesMngBuildRecordText(x, y, scale, color, style, effect, 0, handle, recordIndex);
}
// Provisional name: the function may serve only other message kinds (the shots have the Fuuka support line, the wheel and the banner)
// FUN_003A5570
FrFontLineLayout* itfMesMngDrawRecordText(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex)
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
    list = itfMesMngBuildRecordText(x, y, scale, color, style, effect, flags, handle, recordIndex);
    frFontSetListSlot(list, style);
    frFontDrawListMode(list, 1);
    frFontListReleaseWhenFaded(list);
    return 0;
}
/* Draws one or two stacked record texts for one frame. */
// FUN_003A56F0
FrFontLineLayout* itfMesMngDrawRecordTextPair(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex, s32 secondHandle, s32 secondRecordIndex)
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
    list = itfMesMngBuildRecordText(x, y, scale, color, style, effect, flags, handle, recordIndex);
    if (secondRecordIndex != 0) {
        if (list->prev == NULL) {
            second = itfMesMngBuildRecordText(x, y + 0x19, scale, color, style, effect, flags, secondHandle, secondRecordIndex);
        } else {
            second = itfMesMngBuildRecordText(x, y + 0x32, scale, color, style, effect, flags, secondHandle, secondRecordIndex);
        }
        list = frFontAppendList(list, second, 0);
    }
    frFontSetListSlot(list, style);
    frFontDrawListMode(list, 1);
    frFontListReleaseWhenFaded(list);
    return 0;
}
/* Retail calls this out of line at 003a4c64 and 003a5488, before the definition;
   the identical bounds check is expanded in the following itfMesBuildPageText. */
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
/* Builds the font list of the current page (row.pageIndex) of the message row, sets line spacing for an explicitly
 * opened type 4, and derives the row flags and the window flags 0x10000 / 0x4000000 / 0x8000000 from the text
 * state bits left by the tags (also the page callback and the inline label). */
// FUN_003A5980
void itfMesBuildPageText(ItfMes* object)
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
    index = row->pageIndex;
    text = itfMesRecordTextAt((ItfMesTextRecord*)row->record, index);
    K_ASSERT(text != 0, 0x1036);
    if (object->type == ITF_MES_WINDOW_DIALOG && (object->flags & ITF_MES_OPEN_WITH_MESSAGE) != 0) {
        frFontSetLineSpacing(0x14);
        gFrFontHeightScale = 0x74;
    } else {
        frFontResetLineSpacing();
    }
    list = frFontBuildTextSimple(row->x, row->y, row->fontSlot, row->palette, row->effect, row->revealSpeed, text, 0);
    if (gFrFontHeightScale > 0) {
        frFontResetLineSpacing();
        gFrFontHeightScale = 0;
    }
    if (object->type == ITF_MES_WINDOW_CHOICE_CENTERED) {
        if (frFontCountRuns(list) == 1) {
            frFontListCenterRows(0x1000, 0xc60, list);
        } else {
            frFontListCenterRows(0x1000, 0xbf8, list);
        }
    }
    if ((object->flags & ITF_MES_NO_SKIP) == 0 && (gItfMesManager.flags & 1) != 0) {
        itfMesListEnableVisible(list);
    }
    itfMesRowCaptureStyle(list, row);
    row->endBits = frFontMaskFlags(FRFONT_STATE_END | FRFONT_STATE_NO_LABEL);
    if ((row->endBits & FRFONT_STATE_NO_LABEL) != 0) {
        object->flags |= ITF_MES_NO_LABEL;
    } else {
        object->flags &= ~ITF_MES_NO_LABEL;
    }
    fontFlags = frFontMaskFlags(FRFONT_STATE_AUTO_ADVANCE_VOICE | FRFONT_STATE_AUTO_ADVANCE_TIMED);
    if (fontFlags != 0) {
        object->flags |= ITF_MES_AUTO_ADVANCE;
    } else {
        object->flags &= ~ITF_MES_AUTO_ADVANCE;
    }
    if ((fontFlags & FRFONT_STATE_AUTO_ADVANCE_TIMED) != 0) {
        object->flags |= ITF_MES_NO_BUTTON_ADVANCE;
    } else {
        object->flags &= ~ITF_MES_NO_BUTTON_ADVANCE;
    }
    if (frFontMaskFlags(FRFONT_STATE_PAGE_CALLBACK) != 0 && object->callback != NULL) {
        object->callback();
    }
    frFontMaskFlags(FRFONT_STATE_ARGS_STORED);
    itfMesListSetDepthBits(list, object->value);
    tail = itfMesListFirst(list);
    row->lineCount = itfMesListLineCount(tail, list);
    if (frFontMaskFlags(FRFONT_STATE_INLINE_LABEL) != 0) {
        itfMesSetInlineLabel(object, gItfMesInlineText);
    }
    row->list = list;
}
/* measured: itfMesObjectSetString opt_lifetimes on: 42 -> 0 edits (the local `size` takes two unrelated values, one per branch, and its live ranges split into separate webs numbered after the shared temporaries, as in retail). */
#pragma push
#pragma opt_lifetimes on
/* Replace the string in slot `slot` of a message object: free the old allocation and copy the new text into a fresh
 * 4-byte-aligned buffer (RwMalloc when FLG_MES_RW_ALLOC is set, else H_Malloc). */
// FUN_003A5CA0
void itfMesObjectSetString(ItfMes* object, s32 slot, const void* text, s32 length)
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
void itfMesObjectSetNumber(ItfMes* object, s32 slot, u32 value)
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
u8* itfMesGetLabelText(ItfMes* object)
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
void itfMesSetInlineLabel(ItfMes* object, const void* text)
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
/* Build the text list of a choice window from its records and apply the row alpha. */
// FUN_003A6140
FrFontLineLayout* itfMesBuildChoiceList(u8** texts, s32 count, u32 hiddenMask, s32 x, s32 y, u32 color, s32 rowStep, u32 fontSlot)
{
    s32 i;
    FrFontLineLayout* list;

    list = 0;
    for (i = 0; i < count; i++, texts++) {
        if ((hiddenMask & 1) != 0) {
            hiddenMask = hiddenMask >> 1;
        } else {
            list = frFontBuildTextSimple(x, y, (u8)fontSlot, 0, 0, 0xff, *texts, list);
            if (rowStep == 0) {
                y = y + list->glyphHeight * 8;
            } else {
                y = y + rowStep;
            }
            hiddenMask = hiddenMask >> 1;
        }
    }
    if (list != 0) {
        itfMesListSetDepthBits(list, color);
        itfMesListSetAlpha(list, 0xff);
    }
    return list;
}





// FUN_003A6280 itfMesListFirst
FrFontLineLayout* itfMesListFirst(FrFontLineLayout* line)
{
  while (line->prev != NULL) {
    line = line->prev;
  }
  return line;
}
// FUN_003A62B0
void itfMesRowCaptureStyle(FrFontLineLayout* line, ItfMesRow* row)
{
  FrFontGlyphData* glyph;

  glyph = line->lastGlyph;
  row->revealSpeed = (u8)((s32)(u32)line->revealSpeed >> 1);
  row->fontSlot = glyph->slot;
  row->palette = glyph->palette;
  row->effect = glyph->effect;
}
// FUN_003A62E0
s32 itfMesListLineCount(FrFontLineLayout* first, FrFontLineLayout* last)
{
    return ((last->y - first->y) >> 3) / last->glyphHeight + 1;
}





// FUN_003A6310 itfMesListMove
void itfMesListMove(FrFontLineLayout* line, s32 dx, s32 dy)
{
  for (; line != NULL; line = line->prev) {
    line->x = line->x + dx;
    line->y = line->y + dy;
  }
}

// Provisional name: the callers pass values named color / object->value, while the field it writes is the union member depthBits (the integer view of the line depth that frFontSetListDepth stores as float), whether the callers hand in depth bit patterns is not witnessed
// FUN_003A6350 itfMesListSetDepthBits
void itfMesListSetDepthBits(FrFontLineLayout* line, u32 color)
{
    for (; line != NULL; line = line->prev) {
        line->depthBits = color;
    }
}

/* Sets the palette of every glyph of one row (counted from the end of the list by y) of the choice list; used to
 * highlight (palette 6) or un-highlight (0) a choice row. */
// FUN_003A6380
static void itfMesPaintChoiceRow(choiceList,row,rowCount,palette)
FrFontLineLayout *choiceList;
int row;
int rowCount;
u8 palette;
{
  int color;
  int lineCount;
  int lineY;
  FrFontGlyphData *glyph;

  lineCount = rowCount - row - 1;
  lineY = choiceList->y;
  while (lineCount > 0) {
    while (lineY == choiceList->y) {
      choiceList = choiceList->prev;
      if (choiceList == NULL) {
        return;
      }
    }
    lineCount--;
    lineY = choiceList->y;
  }
  color = (u8)palette;
  do {
    for (glyph = choiceList->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->palette = (u8)color;
    }
    choiceList = choiceList->prev;
  } while (choiceList != NULL && lineY == choiceList->y);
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
/* Creates the main frame of the window for its window type (kinds 6, 10, 12, 13, 14), stores the label's right
 * edge, positions it (type 4 empty, type 5 fixed, others row + box) and starts the frame opening phase (0x100). */
// FUN_003A6520
void itfMesCreateWindowFrame(ItfMes* object)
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
        case ITF_MES_WINDOW_DEFAULT:
        case ITF_MES_WINDOW_DEFAULT_1:
        case ITF_MES_WINDOW_WIDE:
        case ITF_MES_WINDOW_CHOICE_CENTERED:
        default:
            box->frame[1] = itfPnlRegist2(ITF_PNL_WINDOW, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = frFontListRowWidth(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case ITF_MES_WINDOW_DIALOG:
            box->frame[1] = itfPnlRegist2(ITF_PNL_DIALOG, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = frFontListRowWidth(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case ITF_MES_WINDOW_ASSIST:
            box->frame[1] = itfPnlRegist2(ITF_PNL_ASSIST, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = frFontListRowWidth(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case ITF_MES_WINDOW_POPUP:
            box->frame[1] = itfPnlRegist2(ITF_PNL_POPUP, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = frFontListRowWidth(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
            break;
        case ITF_MES_WINDOW_FRAMELESS:
            box->frame[1] = itfPnlRegist2(ITF_PNL_NONE, gItfMesManager.frameBase);
            if (box->frame[0] != NULL) {
                width = frFontListRowWidth(0, object->label.list);
                box->frame[1]->textX = object->label.list->x + width;
            }
        }
    }
    if (object->type != ITF_MES_WINDOW_ASSIST) {
        if (object->type != ITF_MES_WINDOW_DIALOG) {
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
    object->flags &= ~ITF_MES_FRAME_PHASE_MASK;
    object->flags |= ITF_MES_FRAME_OPENING;
}
/* Opens the speaker-label frame (kind 7) when the page has a label and flag 0x10000 is clear, otherwise starts
 * closing it. */
// FUN_003A67E0
void itfMesUpdateLabelFrame(ItfMes* object)
{
  ItfMesLabel* label;
  ItfMesBox* box;
  int lineWidth;
  ItfMesFrameTask* task;

  box = &object->box;
  label = &object->label;
  if ((label->list != 0) && ((object->flags & ITF_MES_NO_LABEL) == 0)) {
    if (box->frame[0] == NULL) {
      lineWidth = (label->list)->width;
      task = itfPnlRegist2(ITF_PNL_LABEL, gItfMesManager.frameBase);
      box->frame[0] = task;
      itfPnlSetPosition(task, label->x - 0x2d0, label->y - 0x68,
                   label->x + lineWidth * 0x10 + 0x2d0,
                   label->y + 0x110, object->value);
      itfPnlSetColor(box->frame[0], 0x7f, 0x7f, 0x7f, 0);
    }
    object->flags &= ~ITF_MES_LABEL_PHASE_MASK;
    object->flags |= ITF_MES_LABEL_OPENING;
  } else if (box->frame[0] != NULL) {
    object->flags &= ~ITF_MES_LABEL_PHASE_MASK;
    object->flags |= ITF_MES_LABEL_CLOSING;
  }
}
// FUN_003A6900
void itfMesLabelReset(ItfMesLabel* label, s32 resetPosition)
{
    if (resetPosition != 0) {
        label->x = 0x290;
        label->y = 0xa48;
    }
    label->list = 0;
    label->index = 0xffff;
}
// FUN_003A6930
void itfMesRowReset(ItfMesRow* row, s32 resetPosition)
{
    if (resetPosition != 0) {
        row->x = 0x360;
        row->y = 0xb18;
    }
    row->record = NULL;
    row->list = 0;
    row->state = ITF_MES_ROWSTATE_IDLE;
    row->endBits = 0;
    row->lineCount = 0;
    row->pageIndex = 0;
    row->pageCount = 0;
    row->fontSlot = 0;
    row->palette = 0;
    row->effect = 0;
    row->revealSpeed = 0xff;
}
// FUN_003A6980
void itfMesChoiceReset(ItfMesSelection* selection)
{
    selection->x = 0xef0;
    selection->y = 0xf40;
    selection->list = 0;
    selection->hiddenMask = 0;
    selection->state = ITF_MES_CHOICE_IDLE;
    selection->cursor = -1;
    selection->selected = -1;
    selection->count = 0;
    selection->unused1c = 0;
    selection->widestRowWidth = 0;
    selection->confirmFade = 0;
    selection->bindingCount = 0;
}
// FUN_003A69D0
void itfMesBoxInit(ItfMesBox* box)
{
    box->frame[0] = 0;
    box->frame[1] = 0;
    box->frame[2] = 0;
    itfMesBoxSetType(box, ITF_MES_WINDOW_DEFAULT, 0);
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
void itfMesPlacementReset(ItfMesPlacement* placement, s32 keepEnabled)
{
    if (keepEnabled == 0) {
        placement->drawMask = 0;
    }
    placement->slideState = 0;
    placement->slideFrame = 0;
    placement->slideOffset = 0;
    placement->pageWaitFrames = 0;
    placement->x = 0x238;
    placement->y = 0x18b;
}
// FUN_003A6A80
void itfMesMngSetMarkerPosition(s32 windowIndex, u16 x, u16 y)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x1420);
    object->placement.x = x;
    object->placement.y = y;
}
// FUN_003A6B00
void itfMesReleaseFrames(ItfMes* object)
{
    ItfMesBox* box;
    ItfMesFrameTask* handle;

    box = &object->box;
    handle = box->frame[0];
    if (handle != 0) {
        itfPnlRelease(handle);
        box->frame[0] = 0;
    }
    handle = box->frame[1];
    if (handle != 0) {
        itfPnlRelease(handle);
        box->frame[1] = 0;
    }
    handle = box->frame[2];
    if (handle != 0) {
        itfPnlRelease(handle);
        box->frame[2] = 0;
    }
    object->flags &= ~(ITF_MES_FRAME_PHASE_MASK | ITF_MES_CHOICE_FRAME_PHASE_MASK);
}
// FUN_003A6B90
void itfMesFreeSlots(ItfMesAllocationSlots* slots)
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
/* Removing this loses itfMesFormatDigits (MATCH nd0 -> MISMATCH nd1) - measured W161. */
#pragma opt_loop_invariants on
// Provisional name: role read from the body and callers (Converts a number to message glyph codes), no retail string names it, never executed in the 96 traced runs
// FUN_003A6C10
u16* itfMesFormatDigits(s32 value, u16* out)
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
void itfMesBoxSetType(ItfMesBox* box, s32 type, s32 alpha)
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
    case ITF_MES_WINDOW_DEFAULT_1:
        box->x0 = -0x390;
        box->y0 = -0x80;
        box->x1 = 0x1a30;
        box->y1 = 0x288;
        box->red = 0x80;
        box->green = 0x80;
        box->blue = 0x80;
        box->alpha = alpha <= 0 ? 0x80 : alpha;
        break;
    case ITF_MES_WINDOW_WIDE:
        box->x0 = -0x610;
        box->y0 = -0x80;
        box->x1 = 0x1cb0;
        box->y1 = 0x288;
        box->red = 0x80;
        box->green = 0x80;
        box->blue = 0x80;
        box->alpha = alpha <= 0 ? 0x80 : alpha;
        break;
    case ITF_MES_WINDOW_DIALOG:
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
    case ITF_MES_WINDOW_ASSIST:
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
/* Per-frame state machine of the window's three frames: main frame open / close steps (waits while
 * fclBankManagerIsBusy() unless flag 0x2000000), label frame fade, choice frame open / close. */
// FUN_003A6E30
void itfMesUpdateFrames(ItfMes* object)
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

  phase = object->flags & ITF_MES_FRAME_PHASE_MASK;
  switch (phase) {
  case ITF_MES_FRAME_OPENING:
    if (((object->flags & ITF_MES_NO_BUST_WAIT) != 0 || ((done = fclBankManagerIsBusy()) == 0)) &&
        ((done = itfPnlRunOpenStep(frameTask)) != 0)) {
      textIdx = object->row.pageIndex;
      record = (ItfMesTextRecord*)object->row.record;
      entryCount = record->count;
      if ((textIdx < 0) || (textIdx >= entryCount)) {
        text = 0;
      } else {
        text = record->texts[textIdx];
      }
      frFontRunTagInText(text, 0, FRFONT_TAG_TOKEN(2, FRFONT_TAG_PLAY_VOICE));
      textIdx = object->row.pageIndex;
      record = (ItfMesTextRecord*)object->row.record;
      entryCount = record->count;
      if ((textIdx < 0) || (textIdx >= entryCount)) {
        text = 0;
      } else {
        text = record->texts[textIdx];
      }
      frFontRunTagInText(text, 0, FRFONT_TAG_TOKEN(3, FRFONT_TAG_PLAY_VOICE_BANK));
      phase = object->flags;
      object->flags = phase & ~(ITF_MES_FRAME_PHASE_MASK | ITF_MES_ROW_PHASE_MASK);
      object->flags = phase & ~(ITF_MES_FRAME_PHASE_MASK | ITF_MES_ROW_PHASE_MASK) | (ITF_MES_FRAME_OPEN | ITF_MES_ROW_REVEALING);
    }
    break;
  case ITF_MES_FRAME_OPEN:
    itfPnlRunIdleStep(frameTask);
    break;
  case ITF_MES_FRAME_CLOSING:
    done = itfPnlRunCloseStep(frameTask);
    if (done != 0) {
      object->flags = object->flags & ~ITF_MES_FRAME_PHASE_MASK;
    }
    break;
  }

  primary = box->frame[0];

  phase = object->flags & ITF_MES_LABEL_PHASE_MASK;
  switch (phase) {
  case ITF_MES_LABEL_OPENING:
    if ((object->flags & ITF_MES_NO_BUST_WAIT) != 0 || ((done = fclBankManagerIsBusy()) == 0)) {
      alpha = primary->rgba[3] + 0x20;
      primary->rgba[3] = alpha;
      if (alpha < 200) {
        break;
      }
      primary->rgba[3] = 200;
      phase = object->flags;
      object->flags = phase & ~ITF_MES_LABEL_PHASE_MASK;
      object->flags = phase & ~ITF_MES_LABEL_PHASE_MASK | ITF_MES_LABEL_OPEN;
    }
    break;
  case ITF_MES_LABEL_CLOSING:
    alpha = primary->rgba[3] + -0x20;
    primary->rgba[3] = alpha;
    if (alpha < 1) {
      primary->rgba[3] = 0;
      object->flags = object->flags & ~ITF_MES_LABEL_PHASE_MASK;
      itfPnlRelease(primary);
      box->frame[0] = NULL;
    }
    break;
  }

  frameTask = box->frame[2];

  switch (object->flags & ITF_MES_CHOICE_FRAME_PHASE_MASK) {
  case ITF_MES_CHOICE_FRAME_OPENING:
    done = itfPnlRunOpenStep(frameTask);
    if (done != 0) {
      phase = object->flags;
      object->flags = phase & ~(ITF_MES_CHOICE_FRAME_PHASE_MASK | ITF_MES_ROW_PHASE_MASK);
      object->flags = phase & ~(ITF_MES_CHOICE_FRAME_PHASE_MASK | ITF_MES_ROW_PHASE_MASK) | (ITF_MES_CHOICE_FRAME_OPEN | ITF_MES_ROW_REVEALING);
    }
    break;
  case ITF_MES_CHOICE_FRAME_CLOSING:
    done = itfPnlRunCloseStep(frameTask);
    if (done != 0) {
      object->flags = object->flags & ~ITF_MES_CHOICE_FRAME_PHASE_MASK;
      itfPnlRelease(frameTask);
      box->frame[2] = NULL;
    }
    break;
  }
}
/* Message page flow while row.state == 1: waits for the button (or auto-advance) at the end of a page, then shows
 * the next page or ends the message (state -1); a button press while the text is still revealing shows it at once. */
// FUN_003A7120
void itfMesUpdateRow(ItfMes* object)
{
    ItfMesRow* row;
    ItfMesPlacement saved;
    FrFontLineLayout* line;
    s32 i;
    void** slot;
    FrFontLineLayout* list;

    row = &object->row;
    if (row->state != ITF_MES_ROWSTATE_SHOWING) {
        return;
    }
    if ((object->flags & ITF_MES_ROW_PHASE_MASK) == ITF_MES_ROW_WAIT_BUTTON) {
        object->placement.pageWaitFrames++;
        if (object->flags & ITF_MES_AUTO_END) {
            row->state = ITF_MES_ROWSTATE_DONE;
            return;
        }
        if (!(object->flags & ITF_MES_NO_MARKER)) {
            object->placement.drawMask = 1;
        }
        if ((!(object->flags & ITF_MES_NO_BUTTON_ADVANCE) &&
             (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS) ||
              HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CIRCLE) ||
              (HPAD_CHKBTN_PRESSED(HPAD_PORT_1, HPAD_BTN_TRIANGLE) && object->placement.pageWaitFrames > 4 &&
               !(gItfMesTriangleSkipBlocked & 1)))) ||
            row->endBits == 0 ||
            ((object->flags & ITF_MES_AUTO_ADVANCE) && frFontListIsFinished(row->list) != 0)) {
            printf("push kai page button!!\n");
            memcpy(&saved, &object->placement, sizeof(ItfMesPlacement));
            object->placement.drawMask = 0;
            object->placement.slideState = 0;
            object->placement.slideFrame = 0;
            object->placement.slideOffset = 0;
            object->placement.pageWaitFrames = 0;
            object->placement.x = 0x238;
            object->placement.y = 0x18b;
            row->pageIndex++;
            H_Snd_StopChannelNow(HSND_CHANNEL_VOICE, 0);
            if (row->pageIndex >= (s16)row->pageCount) {
                row->state = ITF_MES_ROWSTATE_DONE;
                return;
            }
            for (i = 0; i < ITF_MES_SLOT_COUNT; i++) {
                slot = &object->slots.objects[i];
                frFontSetTextSlot(i, *slot);
            }
            if (object->fontData != 0) {
                frFontLoadSystemSlot(object->fontData);
            }
            itfMesBuildPageText(object);
            if (object->type == ITF_MES_WINDOW_POPUP) {
                list = object->row.list;
                frFontSetListMode(list, 0x20);
                frFontSetListRevealStep(list, 0);
                frFontSetListSlot(list, 0);
                frFontSetListPalette(list, 0);
                object->placement.x = saved.x;
                object->placement.y = saved.y;
            }
            itfMesUpdateLabelFrame(object);
            object->flags &= ~ITF_MES_ROW_PHASE_MASK;
            object->flags |= ITF_MES_ROW_REVEALING;
        }
    } else {
        if (!(object->flags & ITF_MES_NO_BUTTON_ADVANCE) &&
            (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS) ||
             HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CIRCLE) ||
             (HPAD_CHKBTN_PRESSED(HPAD_PORT_1, HPAD_BTN_TRIANGLE) && !(gItfMesTriangleSkipBlocked & 1))) &&
            !(object->flags & ITF_MES_NO_SKIP) && !(object->flags & ITF_MES_JUST_REQUESTED)) {
            for (line = row->list; line != NULL; line = line->prev) {
                frFontEnableList(line);
            }
            if (object->label.list != 0) {
                frFontEnableList(object->label.list);
            }
        }
        object->flags &= ~ITF_MES_JUST_REQUESTED;
    }
}
/* Choice list state machine on selection.state: 1 requested, 2 waiting for input, 3 confirm fade, 4 scroll back,
 * then -1 finished. */
// FUN_003A7490
void itfMesUpdateChoice(ItfMes* object)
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
    case ITF_MES_CHOICE_OPENING:
        switch (object->type) {
        case ITF_MES_WINDOW_DIALOG:
            if ((flags & ITF_MES_CHOICE_FRAME_PHASE_MASK) != ITF_MES_CHOICE_FRAME_OPENING) {
                object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
                object->flags |= ITF_MES_CHOICE_REVEALING;
                selection->state = ITF_MES_CHOICE_WAIT_INPUT;
                if (object->label.list != 0) {
                    frFontSetListColor(object->label.list, -0x80);
                    frFontSetListPalette(object->label.list, 0);
                    frFontSetListMode(object->label.list->line, 0);
                }
                if (object->row.list != 0) {
                    frFontSetListColor(object->row.list, -0x80);
                    frFontSetListMode(object->row.list, 0);
                }
            }
            break;
        default:
        case ITF_MES_WINDOW_CHOICE_CENTERED:
            if ((flags & ITF_MES_CHOICE_FRAME_PHASE_MASK) != ITF_MES_CHOICE_FRAME_OPENING) {
                object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
                object->flags |= ITF_MES_CHOICE_REVEALING;
                selection->state = ITF_MES_CHOICE_WAIT_INPUT;
                frFontSetListColor(object->label.list, -0x80);
                frFontSetListColor(object->row.list, -0x80);
            }
            break;
        case ITF_MES_WINDOW_WIDE:
            bottom = row->y + row->lineCount * 200;
            top = selection->y - (selection->count - 1) * 200;
            if (row->y == 0xb18 && object->box.frame[1] != NULL) {
                object->box.frame[1]->travel = bottom - top;
                object->box.frame[1]->travel -= object->box.frame[1]->travel % 0x40;
                object->box.frame[1]->travel += 0x40;
            }
            if (row->list != 0 && top < bottom) {
                itfMesScrollWindow(object, -0x40);
                return;
            }
            if ((flags & ITF_MES_CHOICE_FRAME_PHASE_MASK) != ITF_MES_CHOICE_FRAME_OPENING) {
                if (row->list != 0) {
                    for (line = row->list; line != NULL; line = line->prev) {
                        FrFontGlyphData* glyph;
                        for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
                            glyph->palette = 0;
                        }
                    }
                }
                object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
                object->flags |= ITF_MES_CHOICE_REVEALING;
                selection->state = ITF_MES_CHOICE_WAIT_INPUT;
            }
            break;
        }
        break;
    case ITF_MES_CHOICE_WAIT_INPUT:
        if ((flags & ITF_MES_CHOICE_PHASE_MASK) == ITF_MES_CHOICE_INTERACTIVE && itfMesUpdateChoiceInput(object) == 1) {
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
                    frFontSetFlagBits(FRFONT_GLYPH_CHOICE_ACTION);
                    frFontRunTagInText(*text, 0, FRFONT_TAG_TOKEN(5, FRFONT_TAG_CHOICE_ACTION));
                    frFontClearFlagBits(FRFONT_GLYPH_CHOICE_ACTION);
                }
                i++;
                text++;
            }
            if ((flags & ITF_MES_CHOICE_FRAME_PHASE_MASK) == ITF_MES_CHOICE_FRAME_OPEN) {
                object->flags &= ~ITF_MES_CHOICE_FRAME_PHASE_MASK;
                object->flags |= ITF_MES_CHOICE_FRAME_CLOSING;
            }
            selection->bindingCount = 0;
            object->placement.slideState = 1;
            object->placement.slideFrame = 0x7f;
            object->placement.slideOffset = 0;
            object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
            object->flags |= ITF_MES_CHOICE_CONFIRMED;
            selection->confirmFade = 0x80;
            selection->state = ITF_MES_CHOICE_CONFIRM_FADE;
        }
        break;
    case ITF_MES_CHOICE_CONFIRM_FADE:
        selection->confirmFade -= 0x10;
        if ((s16)selection->confirmFade <= 0) {
            selection->confirmFade = 0;
            selection->state = ITF_MES_CHOICE_SCROLL_BACK;
            object->placement.drawMask = 0;
            object->placement.slideState = 0;
            object->placement.slideFrame = 0;
            object->placement.slideOffset = 0;
            object->placement.pageWaitFrames = 0;
            object->placement.x = 0x238;
            object->placement.y = 0x18b;
        }
        break;
    case ITF_MES_CHOICE_SCROLL_BACK:
        if (row->list != 0 && row->y < 0xb18) {
            itfMesScrollWindow(object, 0x40);
        } else {
            selection->state = ITF_MES_CHOICE_DONE;
        }
        break;
    }
}
/* Move a message window vertically by dy: its row text, both frames and its label. */
// FUN_003A7940
void itfMesScrollWindow(ItfMes* object, s32 dy)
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
/* Handle the pad input of an open choice: move the cursor, repaint the rows, play the cursor sound and confirm ("ok
 * button push"). */
// FUN_003A7A40
u32 itfMesUpdateChoiceInput(ItfMes* object)
{
    ItfMesSelection* selection;
    s32 step;
    u16 repeat;

    selection = &object->selection;
    step = 0;
    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if ((repeat & HPAD_BTN_UP) ||
        (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP)) {
        if (selection->cursor == 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP)) {
                step = -1;
            }
        } else {
            step = -1;
        }
    } else if ((repeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN)) {
        if (selection->cursor == (s16)selection->count - 1) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN)) {
                step = 1;
            }
        } else {
            step = 1;
        }
    }
    if (step != 0) {
        itfMesMoveChoiceCursor(selection, step);
        object->placement.slideState = 0;
        object->placement.slideFrame = 0;
        object->placement.slideOffset = 0;
        object->placement.pageWaitFrames = 0;
        object->placement.x = 0x238;
        object->placement.y = 0x18b;
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        s32 visibleIndex;
        u32 hidden;
        s32 i;

        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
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
        s32 index = itfMesFindBoundChoice(selection);
        if (index >= 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            if (index != selection->cursor) {
                itfMesPaintChoiceRow(selection->list, selection->cursor, (s16)selection->count, 0);
                itfMesPaintChoiceRow(selection->list, index, (s16)selection->count, ITF_CHOICE_PALETTE_SELECTED);
                selection->cursor = index;
                selection->selected = index;
            }
            return 1;
        }
    }
    return 0;
}
/* Retail's old-style non-prototype call keeps the loaded current index in $v0:
   itfMesPaintChoiceRow does not clobber $v0, so the caller reuses it after the call. */
// FUN_003A7CB0
void itfMesMoveChoiceCursor(ItfMesSelection* selection, int delta)
{
  int cur;
  int next;

  cur = selection->cursor;
  itfMesPaintChoiceRow(selection->list, cur, selection->count, 0);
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
    itfMesPaintChoiceRow(selection->list, next, max, ITF_CHOICE_PALETTE_SELECTED);
  }
  selection->cursor = next;
  selection->selected = next;
  sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
}
#pragma push
/* Removing this loses itfMesFindBoundChoice (MATCH nd0 -> MISMATCH nd21) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003A7D60 MATCHING
s32 itfMesFindBoundChoice(ItfMesSelection* selection)
{
  int index;
  u32 flags;
  s32 count;
  ItfMesChoiceEntry* entry;

  index = 0;
  flags = gPads[HPAD_PORT_1].btn.justPressed;
  count = selection->bindingCount;

  while (index < count) {
    entry = &selection->bindings[index];
    if ((flags & (1 << entry->button)) != 0) {
      return entry->choiceRow;
    }
    index = index + 1;
  }

  return -1;
}
#pragma pop

// FUN_003A7DD0
void itfMesUpdateMarker(ItfMes* object)
{
    ItfMesPlacement* placement = &object->placement;
    s16 offsets[6] = {0, -32, -12, 6, -4, 0};

    if (placement->drawMask != 0) {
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

/* Draws one window: frames, label, row text, choice list with its cursor and the 'more' marker; advances the row
 * and choice phases when their text has fully appeared. */
// FUN_003A7E90
void itfMesDraw(ItfMes* object)
{
    u32 flags;
    FrFontLineLayout* labelList;
    FrFontLineLayout* rowList;
    FrFontLineLayout* choiceList;

    flags = object->flags;
    gItfMesManager.flags &= ~2;
    itfMesDrawFrames(object);
    labelList = object->label.list;
    if ((flags & ITF_MES_HIDE_TEXT) == 0 && (flags & ITF_MES_ROW_PHASE_MASK) >= ITF_MES_ROW_REVEALING &&
        (flags & ITF_MES_NO_LABEL) == 0 && labelList != NULL) {
        frFontDrawList(labelList);
    }
    rowList = object->row.list;
    if ((flags & ITF_MES_HIDE_TEXT) == 0 && (flags & ITF_MES_ROW_PHASE_MASK) >= ITF_MES_ROW_REVEALING &&
        frFontDrawList(rowList) > 0 && (object->flags & ITF_MES_ROW_PHASE_MASK) != ITF_MES_ROW_WAIT_BUTTON) {
        object->flags &= ~ITF_MES_ROW_PHASE_MASK;
        object->flags |= ITF_MES_ROW_WAIT_BUTTON;
        object->placement.pageWaitFrames = 0;
    }
    if ((object->placement.drawMask & 2) != 0) {
        switch (object->type) {
        case ITF_MES_WINDOW_CHOICE_CENTERED:
            itfMesMeasureCenteredChoiceRows(object);
            break;
        default:
            itfMesDrawChoiceCursor(object);
            break;
        }
    }
    choiceList = object->selection.list;
    if ((flags & ITF_MES_HIDE_CHOICE) == 0 && (flags & ITF_MES_CHOICE_PHASE_MASK) >= ITF_MES_CHOICE_REVEALING &&
        frFontDrawListMode(choiceList, 1) > 0 && (flags & ITF_MES_CHOICE_PHASE_MASK) == ITF_MES_CHOICE_REVEALING) {
        ItfMesSelection* selection = &object->selection;
        if (selection->cursor == -1) {
            selection->cursor = 0;
            selection->selected = 0;
        }
        itfMesPaintChoiceRow(selection->list, selection->cursor, (s16)selection->count, ITF_CHOICE_PALETTE_SELECTED);
        object->flags &= ~ITF_MES_CHOICE_PHASE_MASK;
        object->flags |= ITF_MES_CHOICE_INTERACTIVE;
        object->placement.drawMask = 2;
    }
    if (object->placement.drawMask & 1) {
        itfMesDrawMarker(object);
    }
}
/* Draws the main frame and the choice frame (not for type 3 main frames) unless flag 0x80000 hides them and
 * records in manager flag 2 that a frame was drawn. */
// FUN_003A8080
void itfMesDrawFrames(ItfMes* object)
{
  ItfMesBox* box;

  if ((object->flags & ITF_MES_HIDE_FRAMES) == 0) {
    box = &object->box;
    if ((object->flags & ITF_MES_FRAME_PHASE_MASK) >= ITF_MES_FRAME_OPENING) {
      switch (object->type) {
      case ITF_MES_WINDOW_DEFAULT:
      case ITF_MES_WINDOW_DEFAULT_1:
      case ITF_MES_WINDOW_WIDE:
      case ITF_MES_WINDOW_DIALOG:
      case ITF_MES_WINDOW_ASSIST:
      default:
        itfPnlDraw(box->frame[1], 0);
        break;
      case ITF_MES_WINDOW_CHOICE_CENTERED:
        break;
      }
      gItfMesManager.flags |= 2;
      if (box->frame[2] != NULL) {
        itfPnlDraw(box->frame[2], 0);
      }
    }
    if ((gItfMesDebugOutlineEntry[0] != NULL) &&
        ((gItfMesDebugOutlineEntry[0])->object == object) && (box != NULL)) {
      itfMesBuildFrameCorners(box->frame[1]);
    }
  }
}
// FUN_003A8170 MATCHING
void itfMesDrawChoiceCursor(ItfMes* object)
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
        itfMesDrawWindowSprite(0xe1, row, 0.0f, 0xff, 0x12);
        itfMesDrawWindowSprite(0x231, row, 0.0f, 0xff, 0x13);
    }
}
// Provisional name: The selected-row position computed last is discarded; the retail debug string "drawCursolVist" suggests a removed draw
// FUN_003A8260
void itfMesMeasureCenteredChoiceRows(ItfMes* object)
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
        for (i = 0; i < frFontCountRuns(selection->list); i++) {
            width = frFontListRowWidth(i, selection->list);
            if ((s32)selection->widestRowWidth < width) {
                frFontListRowPosition(pos, i, selection->list);
                selection->unused1c = pos[0];
                selection->widestRowWidth = width;
            }
        }
        frFontListRowPosition(pos, selected, selection->list);
    }
}
/* Draws the slide marker of a message window at its placement. The position is a local vector with a { 1.0f, 3.0f }
 * initialiser (image 0x007CD4B8, copied at 0x003A8358) that is then set from the placement; retail keeps both stores
 * (0x003A8370, 0x003A8384) and converts the coordinates straight from the registers. */
// FUN_003A8350
void itfMesDrawMarker(ItfMes* object)
{
  RwV2d position = { 1.0f, 3.0f };

  position.x = (f32)object->placement.x;
  position.y = (f32)object->placement.y;
  itfMesDrawWindowSprite((s32)position.x, (s32)position.y - 5 + object->placement.slideOffset, 0.0f,
               (u8)((f32)(object->placement.slideFrame * 0xff) / 5.0f), 0x10);
}
// FUN_003A8440
void* itfMesMngCalcTask(KwlnTask* task)
{
  ItfMesEntry* current;
  ItfMes* object;

  current = (ItfMesEntry*)gItfMesManager.pool.usedHead;
  while (current != NULL) {
    object = current->object;
    itfMesUpdateFrames(object);
    itfMesUpdateRow(object);
    itfMesUpdateChoice(object);
    itfMesUpdateMarker(object);
    current = (ItfMesEntry*)current->links.next;
  }
  return KWLNTASK_CONTINUE;
}

// FUN_003A84C0


void* itfMesMngDrawTask(KwlnTask* task)
{
    ItfMesEntry* current;
    u32 count;

    current = (ItfMesEntry*)gItfMesManager.pool.usedHead;
    while (current != NULL) {
        itfMesDraw(current->object);
        current = (ItfMesEntry*)current->links.next;
    }
    count = gItfMesManager.flushCount;
    gItfMesManager.flushCount = count + 1;
    return KWLNTASK_CONTINUE;
}

// FUN_003A8530
void itfMesMngShutdown(KwlnTask* task)
{
    FmGslContNode* current;
    FmGslContNode* next;

    current = gItfMesManager.pool.usedHead;
    while (current != NULL) {
        next = current->next;
        itfMesMngFreeHandle(current->index);
        current = next;
    }
    gItfMesManager.frameBase = 0;
}

// Provisional name: the result is discarded, so the purpose (a debug rectangle outline) is only the caller context
// FUN_003A8590
void itfMesBuildFrameCorners(ItfMesFrameTask* frame)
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
void itfMesMngSetAssistSlot(s32 windowIndex, s32 assistSlot)
{
    itfPnlSetAssistSlot(gItfMesManager.entries[windowIndex].object->box.frame[1], assistSlot);
}
// FUN_003A8650
void itfMesMngSetFramePosition(s32 windowIndex, s32 x0, s32 y0, u32 color, s32 x1, s32 y1)
{
    ItfMes* object;

    object = gItfMesManager.entries[windowIndex].object;
    K_ASSERT(object != NULL, 0x1d35);
    itfPnlSetPosition(object->box.frame[1], x0, y0, x1, y1, color);
}
// FUN_003A8710
u32 itfMesDrawWindowSprite(int x, int y, float depth, u8 alpha, int spriteFrame)
{
    MaestroRenderNode* sprite;

    sprite = campD8MakeSprite(NULL, gItfMesWindowSprites, spriteFrame);
    sprite->x = (float)x;
    sprite->y = (float)y;
    sprite->depth = depth;
    sprite->alphaLoss = 0xff - alpha;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    return 0;
}


 


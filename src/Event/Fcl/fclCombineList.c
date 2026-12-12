#include "Kernel/Kwln/kwln.h"
#include "libc.h"
#include "pcId.h"
#include "g_flags.h"
#include "Event/Fcl/fclCombineIds.h"
#include "nmCmdListIds.h"
#include "frFontIds.h"
#include "hsndIds.h"
#include "Event/Fcl/fclRound2Ids.h"













/* 006A6B20: two motion presets per shop result slot. */
typedef FclPanelMotion FclShopResultPresets[18][2];

typedef char FclShopResultPresetsSizeCheck[(sizeof(FclShopResultPresets) == 0x3f0) ? 1 : -1];

/* FUSION_PROTOS */



void nmListInsertAfter(NmList *list, NmNode *after, NmNode *node);
NmNode *nmListUnlinkNode(NmList *list, NmNode *node);














/* code typedef moved above prototypes */





s32 sprintf(char*, const char*, ...);
void K_Assert(const char* file, s32 line);













enum FclSelectionState {
    FCL_SELECTION_STATE_INITIALIZE = 0,
    FCL_SELECTION_STATE_READY = 1,
    FCL_SELECTION_STATE_FINISH = 2,
    FCL_SELECTION_STATE_FINISHED = 3,
    FCL_SELECTION_STATE_INPUT = 4,
    FCL_SELECTION_STATE_ACTION_PENDING = 5,
    FCL_SELECTION_STATE_ACTION_WAIT = 6,
    FCL_SELECTION_STATE_ACTION_START = 7,
    FCL_SELECTION_STATE_ACTION_RESULT = 8
};

enum FclSelectionFlag {
    FCL_SELECTION_FLAG_VISIBLE = 0x01,
    FCL_SELECTION_FLAG_CONFIRM = 0x02,
    FCL_SELECTION_FLAG_UI_ACTION_3 = 0x04,
    FCL_SELECTION_FLAG_UI_ACTION_4 = 0x08,
    FCL_SELECTION_FLAG_UI_ACTION_2 = 0x10
};

enum FclCombineResultFlag {
    FCL_FUSION_OUTPUT_ACTION_3 = 0x02,
    FCL_FUSION_OUTPUT_ACTION_2 = 0x08,
    FCL_FUSION_OUTPUT_ACTION_RESULT = 0x10
};





 














struct FclTextResourceNode {
    s32 display_index;                    /* 0x000 */
    byte pad04[0x10];                     /* 0x004 */
    FclTextResourceMeta* meta;            /* 0x014 */
};
















                          /* 0x10 */




typedef void (*FclCallback)(void);
















typedef char FclDrawCallbackRecordSizeMustBe1C[
    sizeof(FclDrawCallbackRecord) == 0x1c ? 1 : -1
];






void nmListDestroyContext(NmContext* ctx);
NmNode *nmListCursorToHead(NmContext *ctx, NmList *list);
void* nmSeqGetExtra();
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
void nmCmdListRequestCloseAndFinish(NmContext* ctx);
void nmMesWindowQueueCurrentChoice(s32 string);

NmContext* fclCombineGetContext(void);




/* ABI reorder retained: 003dc2d0 nd574->534, 003dd260 nd911->901, 003dca10 MATCH. */
/* ABI reorder retained: 003dfae0 alias-only nd501->462. */
byte datGetLevel(s16 pcId);
/* The fusion list has a separate GP format at 007CD798. */
static char sFclFusionLevelFormat[4] = "%d";
static char fclShopTaskName[] = "fclShop";














/* Creates the ingredient picker for a Normal (2) or Triangle (3) fusion: one list row per owned Persona plus the result
 * and hero panels. */
// FUN_003da0c0
FclList* fclCombineListCreateIngredientList(FclCombineSlot* stock, s32 spread, s32 reserved)
{
    NmContext* task;
    s32 capacity;
    FclList* work;

    switch (spread) {
    case FCL_SPREAD_NORMAL:
        capacity = 2;
        break;
    case FCL_SPREAD_TRIANGLE:
        capacity = 3;
        break;
    default:
        K_ASSERT(0, 0x3b8);
        break;
    }
    task = nmCmdListCreate(0, capacity * 4 + 0x1b0, 0xc, 0x18);
    work = nmContextManager(task)->work;
    work->list = task;
    work->spread = spread;
    work->ingredientCount = capacity;
    work->flags = 0;
    work->picked = work->embedded_values;
    memcpy(work->slots, stock, sizeof(work->slots));
    work->panels = fclPanelStreamCreate(work);
    fclCombineListBuildIngredientRows(work);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ROW_FRAME, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_INGREDIENT_FRAME, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_ROW_COUNT, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_CAPACITY, FCL_PANEL_ENTER);
    fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_INGREDIENTS, FCL_PANEL_ENTER);
    return work;
}

// Reuse the first-loop node register as the second-loop counter to match retail's
// saved-register coloring; this preserves the pointer traversal in a separate scan local.
/* After the first pick of a Triangle fusion, stores for each candidate row the mask of third personas that make a valid
 * fusion. */
// FUN_003da2a0
void fclCombineListSetPartnerMasks(FclList* work)
{
    FclNodeData* data;
    FclTaskLink* node;
    s32 scanned;
    s32 i;

    i = 0;
    node = (FclTaskLink *)work->list->list.head;
    while (node != 0) {
        data = node->payload->data.node_data;
        if (data->persona != 0 &&
            data->persona == fclCombineListGetPicked(work, 0))
            break;
        node = node->next;
        i++;
    }
    data->partnerMask = 0;
    {
        FclTaskLink* scan;

        scanned = 0;
        scan = (FclTaskLink *)work->list->list.head;
        while (scan != 0) {
            data = scan->payload->data.node_data;
            if (data->persona != 0 && scanned != i)
                data->partnerMask = fclCombineGetTrianglePartnerMask(work->slots, i, scanned);
            else
                data->partnerMask = 0;
            scanned = scanned + 1;
            scan = scan->next;
        }
    }
}

// FUN_003da3a0
void fclCombineListDestroy(FclList* work)
{
    NmContext* list;
    list = work->list;
    fclPanelStreamDestroy(work->panels);
    nmCmdListDestroy(list);
}
// FUN_003da3e0
inline DatPersonaWork *fclCombineListGetPicked(FclList *work, s32 index)
{
    DatPersonaWork *value;
    K_ASSERT(work != NULL, 0x411);
    if (work->ingredientCount <= index) {
        return NULL;
    }
    {
        DatPersonaWork **entries = work->picked;
        value = entries[index];
    }
    return value != NULL ? value : NULL;
}
static inline s32 fclCombineListGetValue(FclList* work, s32 index)
{
    s32 p;
    K_ASSERT(work != 0, 0x411);
    if (work->ingredientCount <= index) return 0;
    p = (s32)(void *)work->picked;
    p += index << 2;
    p = *(s32 *)p;
    if (p != 0) return p;
    return 0;
}
/* Returns the persona if it has already been picked as an ingredient, else NULL. */
// FUN_003da470
DatPersonaWork *fclCombineListFindPicked(FclList *work, DatPersonaWork *value)
{
    s32 i;
    DatPersonaWork *current;

    K_ASSERT(work != 0, 0x438);
    if (value == 0) return 0;
    for (i = 0; i < work->pickedCount; i++) {
        current = (DatPersonaWork *)fclCombineListGetValue(work, i);
        if (current == value)
            return value;
    }
    return 0;
}

/* measured: 003DA570 nd 9 -> 0; preserve the typed selection-array load and branch. */
static inline s32 fclCombineFindSelection(FclList *work, FclNodeData *data)
{
    s32 i;
    for (i = 0; i < work->ingredientCount; i++) {
        DatPersonaWork *value = fclCombineListGetPicked(work, i);
        if (value == data->persona) {
            return i;
        }
    }
    return -1;
}

#pragma push
#pragma opt_propagation off
/* With one ingredient left and PREVIEWED clear, build results for unpicked rows in list order. Inheritance
 * may draw even for a row never chosen. Backing up below that point clears PREVIEWED; reopening after
 * confirmation cancel need not rebuild the cache. */
// FUN_003DA570
void fclCombineListPreviewResults(FclList *work, const FclNodeData *unused)
{
    FclTaskLink *node = (FclTaskLink *)work->list->list.head;
    s32 mode = work->spread;
    DatPersonaWork *inputs[8];

    memset(inputs, 0, sizeof(inputs));
    memcpy(inputs, work->picked, work->pickedCount * sizeof(*inputs));
    for (; node != NULL; node = node->next) {
        FclNodeData *data = node->payload->data.node_data;
        s32 index = fclCombineFindSelection(work, data);
        if (index == -1) {
            inputs[work->pickedCount] = data->persona;
            fclCombineBuildResult(&data->fusion, mode, inputs);
            inputs[work->pickedCount] = NULL;
        } else {
            memset(&data->fusion, 0, sizeof(data->fusion));
        }
    }
}
#pragma opt_propagation reset
#pragma pop
static inline s32 fclCombineListFindLastMaterialRow(FclList *work)
{
    FclTaskLink *row = (FclTaskLink *)work->list->list.head;
    while (row != NULL) {
        FclNodeMeta *item = row->payload;
        if (item->data.node_data->persona == work->picked[work->pickedCount - 1]) {
            return item->index - 1;
        }
        row = row->next;
    }
    return -1;
}

/* Preserve the invariant selection index in the row scan. */
#pragma push
#pragma opt_loop_invariants on
/* Update of the Normal/Triangle ingredient picker (returns 1 confirmed, 2 cancelled, 0 running): pick/unpick personas,
 * Triangle opens the detail panel, the confirm sub-screen asks Yes/No, and on Yes the accident, Wild Card and Heart
 * Item rolls are made. */
// FUN_003DA700
s32 fclCombineListUpdateIngredientList(FclList *work)
{
    FclCombineResult transformed;
    u16 selectedIds[12];
    s32 i;
    s32 accidentMode;
    NmContext *list = work->list;

    if (nmCmdListUpdate(list) == NMCMD_UPDATE_CLOSED_FINISHED) {
        if ((work->flags & FCL_LIST_CONFIRMED) != 0) {
            return 1;
        }
        fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_INGREDIENTS, FCL_PANEL_EXIT);
        return 2;
    }
    if (nmCmdListGetMovedDown(list) != 0 || nmCmdListGetMovedUp(list) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(list) != 0 || nmCmdListWasPagedUp(list) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    switch (work->state) {
    case 0:
    case 1:
    case FCL_PICKER_CLOSING:
        break;

    case FCL_PICKER_SELECT: {
        FclTaskLink *selected;
        fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ROW_FRAME, FCL_PANEL_EXIT);
        selected = (FclTaskLink *)nmCmdListGetConfirmed(list);
        if (selected != NULL) {
            FclNodeData *data = selected->payload->data.node_data;
            DatPersonaWork *persona;
            s32 allowed;
            K_ASSERT(work != NULL, 0x465);
            K_ASSERT(data != NULL, 0x466);
            if (data->persona == NULL) {
                allowed = 0;
            } else if (fclCombineListFindPicked(work, data->persona) != NULL) {
                allowed = 0;
            } else if ((work->flags & FCL_LIST_LAST_OPEN) != 0 && data->fusion.persona.id == 0) {
                allowed = 0;
            } else {
                allowed = 1;
            }
            if (allowed == 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
            } else {
                s32 used;
                s32 capacity;
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                nmListCursorToHead(list, &list->list);
                persona = data->persona;
                K_ASSERT(work != NULL, 0x3ff);
                work->picked[work->pickedCount] = persona;
                used = ++work->pickedCount;
                capacity = work->ingredientCount;
                if (used >= capacity) {
                    work->state = 4;
                    nmCmdListRequestClose(list);
                    /* The final pick copies the cached result. Accident handling is separate. */
                    memcpy(&work->fusion, &data->fusion, sizeof(work->fusion));
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_INGREDIENT_FRAME, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RESULT_FRAME, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_PREVIOUS_PICK, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ALL_PICKED_CARDS, FCL_PANEL_EXIT);
                } else {
                    if (used + 1 >= capacity) {
                        if ((work->flags & FCL_LIST_PREVIEWED) == 0) {
                            K_ASSERT(used + 1 == capacity, 0x4ab);
                            fclCombineListPreviewResults(work, data);
                        }
                        work->flags |= FCL_LIST_LAST_OPEN;
                        work->flags |= FCL_LIST_PREVIEWED;
                        fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_EXIT);
                        fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_ROW_COUNT, FCL_PANEL_EXIT);
                        fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RESULT, FCL_PANEL_ENTER);
                        fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RESULT_FRAME, FCL_PANEL_ENTER);
                    } else if (work->spread == FCL_SPREAD_TRIANGLE && used + 2 == capacity) {
                        fclCombineListSetPartnerMasks(work);
                        fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_CAPACITY, FCL_PANEL_EXIT);
                    }
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_PREVIOUS_PICK, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ADD_PICKED_CARD, FCL_PANEL_ENTER);
                }
            }
        } else if (nmCmdListIsCancelled(list) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            if (work->pickedCount != 0 || work->pickedCount == work->ingredientCount - 1) {
                nmListSelectNodeByIndex(work->list, &work->list->list,
                             fclCombineListFindLastMaterialRow(work));
                K_ASSERT(work != NULL, 0x408);
                work->pickedCount--;
                work->picked[work->pickedCount] = NULL;
                if ((work->flags & FCL_LIST_LAST_OPEN) != 0) {
                    work->flags &= ~FCL_LIST_LAST_OPEN;
                    fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RESULT, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_ROW_COUNT, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RESULT_FRAME, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_NEXT_PICK, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_NEXT_CARD, FCL_PANEL_EXIT);
                } else {
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_NEXT_PICK, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_NEXT_CARD, FCL_PANEL_EXIT);
                }
                if (work->pickedCount < work->ingredientCount - 1) {
                    work->flags &= ~FCL_LIST_PREVIEWED;
                }
                if (work->pickedCount == 0 && work->spread == FCL_SPREAD_TRIANGLE) {
                    FclTaskLink *row;
                    for (row = (FclTaskLink *)work->list->list.head; row != NULL; row = row->next) {
                        row->payload->data.node_data->partnerMask = 0;
                    }
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_CAPACITY, FCL_PANEL_ENTER);
                }
            } else {
                nmCmdListRequestCloseAndFinish(list);
                work->state = 2;
                fclCombineListPlayPanelGroup(work, 0, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_INGREDIENT_FRAME, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_ROW_COUNT, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_CAPACITY, FCL_PANEL_EXIT);
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE) != 0 ||
                   (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_TRIANGLE) != 0) {
            FclTaskLink *row;
            FclNodeData *data;
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
            row = (FclTaskLink *)list->list.cursor;
            data = row->payload->data.node_data;
            if (data != NULL && data->persona != NULL) {
                work->state = 6;
                nmCmdListRequestClose(list);
                nmCmdListLockInput(list);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_INGREDIENT_FRAME, FCL_PANEL_EXIT);
                if ((work->flags & FCL_LIST_LAST_OPEN) != 0) {
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RESULT_FRAME, FCL_PANEL_EXIT);
                } else {
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_ROW_COUNT, FCL_PANEL_EXIT);
                }
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ALL_PICKED_CARDS, FCL_PANEL_EXIT);
                if (work->pickedCount == 0) {
                    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_CAPACITY, FCL_PANEL_EXIT);
                }
            }
        }
        break;
    }
    case FCL_PICKER_ENTER_CONFIRM:
        if (fclPanelStreamIsSettled(work->panels) == 0) {
            break;
        }
        fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_INGREDIENTS, FCL_PANEL_EXIT);
        fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_CONFIRM, FCL_PANEL_ENTER);
        work->state = 5;
        fclCombineConfirmInit(work, &work->confirm);
        /* fall through */
    case FCL_PICKER_CONFIRM:
        switch (fclCombineConfirmUpdate(&work->confirm)) {
        case 1:
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_CONFIRM, FCL_PANEL_EXIT);
            /* The constructors only admit modes 0 and 1 (003DB0D4-003DB0F8). */
            if (work->spread == FCL_SPREAD_NORMAL) {
                accidentMode = 0;
            } else if (work->spread == FCL_SPREAD_TRIANGLE) {
                accidentMode = 1;
            }
            if ((work->fusion.flags & FCL_RESULT_SPECIAL) != 0) {
                accidentMode = 2;
            }
            if (fclCombineRollAccident(accidentMode) != 0) {
                memset(selectedIds, 0, sizeof(selectedIds));
                for (i = 0; i < work->ingredientCount; i++) {
                    K_ASSERT(work->picked[i] != NULL, 0x504);
                    selectedIds[i] = work->picked[i]->id;
                }
                if (fclCombineRollWildCard(accidentMode) != 0) {
                    if (fclCombineMakeWildCard(&transformed, &work->fusion, selectedIds) != 0) {
                        work->flags |= FCL_LIST_ACCIDENT;
                        work->flags |= FCL_LIST_WILD_CARD;
                        memcpy(&work->fusion, &transformed, sizeof(work->fusion));
                    }
                } else if (fclCombineMakeAccidentPersona(&transformed, &work->fusion, selectedIds) != 0) {
                    work->flags |= FCL_LIST_ACCIDENT;
                    memcpy(&work->fusion, &transformed, sizeof(work->fusion));
                }
            }
            fclCombineRollHeartItem(&work->fusion.persona);
            nmCmdListRequestClose(list);
            nmCmdListRequestCloseAndFinish(list);
            work->state = 2;
            work->flags |= FCL_LIST_CONFIRMED;
            break;
        case 2:
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_INGREDIENTS, FCL_PANEL_ENTER);
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_CONFIRM, FCL_PANEL_EXIT);
            work->state = 3;
            K_ASSERT(work != NULL, 0x408);
            work->pickedCount--;
            work->picked[work->pickedCount] = NULL;
            nmCmdListRequestOpen(list);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_INGREDIENT_FRAME, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RESULT_FRAME, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ALL_PICKED_CARDS, FCL_PANEL_ENTER);
            break;
        }
        break;
    case FCL_PICKER_ENTER_DETAIL:
        if ((nmCmdListGetStatus(list) & NMCMD_STATUS_SHOWN_OR_FADING_MASK) != 0) {
            break;
        }
        work->state = 7;
        fclCombineListShowDetail(work);
        fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_INGREDIENTS, FCL_PANEL_EXIT);
        fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_DETAIL, FCL_PANEL_ENTER);
        /* fall through */
    case FCL_PICKER_DETAIL:
        if (fclCombineListPollDetailClose(work) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CLOSE);
            work->state = 3;
            nmCmdListRequestOpen(list);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_INGREDIENT_FRAME, FCL_PANEL_ENTER);
            if ((work->flags & FCL_LIST_LAST_OPEN) != 0) {
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RESULT_FRAME, FCL_PANEL_ENTER);
            } else {
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_ROW_COUNT, FCL_PANEL_ENTER);
            }
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ALL_PICKED_CARDS, FCL_PANEL_ENTER);
            if (work->pickedCount == 0) {
                fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_CAPACITY, FCL_PANEL_ENTER);
            }
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_INGREDIENTS, FCL_PANEL_ENTER);
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_DETAIL, FCL_PANEL_EXIT);
            nmCmdListUnlockInput(list);
        }
        break;
    }
    return 0;
}

#pragma pop
// Provisional name: the name covers the draw only; the function also refreshes the detail panel and the confirm screen
// FUN_003db580
s32 fclCombineListDraw(FclList* work)
{
    if (work == 0) return 0;
    nmCmdListDraw(work->list);
    fclCombineListRefreshDetail(work);
    fclCombineConfirmRefresh(&work->confirm);
    return 0;
}

// FUN_003DB5E0
void fclCombineListUpdateCallback(void* context)
{
    NmContext* owner = context;
    FclTaskLink* node;

    fclPanelStreamUpdate(((FclList *)nmContextManager(owner)->work)->panels);
    for (node = (FclTaskLink *)owner->list.head; node != 0; node = node->next) {
        fclPanelStreamUpdate(node->payload->data.node_data->panels);
    }
}


/* Measured: disabling propagation keeps the two Persona table index
 * widths distinct and preserves the scale-step and pad-depth setup. */
#pragma push
#pragma opt_propagation off
/* Draws one panel of the picker's own panel stream: frames, hero name and level, spread header, slot markers and the
 * picked-ingredient cards. */
// FUN_003DB650
void fclCombineListDrawPanel(FclPanelStream* stream, void* payload, void* context)
{
    FclDb650Result* panel = payload;
    NmContext * owner = context;
    FclList *work;
    s32 mode;
    s32 x;
    s32 y;
    s32 frameAlpha;
    char heroLevelText[8];
    char firstLevelText[8];
    char secondLevelText[8];
    work = nmContextManager(owner)->work;
    x = panel->x;
    y = panel->y;
    frameAlpha = panel->alpha;
    mode = panel->mode;

    switch (mode) {
    case FCL_PICKER_PANEL_INGREDIENT_FRAME: {
        s16 alpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x1a, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x1b, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x1c, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x1d, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x1e, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x1f, 0);
        return;
    }
    case FCL_PICKER_PANEL_ROW_COUNT: {
        s16 alpha;
        u32 index;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x20, 0);
        for (index = 0; index < owner->list.count; index++) {
            fclDrawPackSprite(x + index * 0x16, y, 0.0f, alpha, 0x21, index * 2);
        }
        return;
    }
    case FCL_PICKER_PANEL_RESULT_FRAME: {
        s16 alpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x32, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x33, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x34, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x35, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x36, 0);
        return;
    }
    case FCL_PICKER_PANEL_RECIPE_RESULT_FRAME: {
        s16 alpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x47, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x48, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x49, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x4a, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x4b, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x4c, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x4d, 0);
        return;
    }
    case FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME: {
        s16 alpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x3f, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x40, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x41, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x42, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x43, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x44, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x45, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x46, 0);
        return;
    }
    case FCL_PICKER_PANEL_HERO_LEVEL: {
        s32 alpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        alpha = (s16)frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x0e, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x0f, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x10, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x11, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x12, 0);
        frFontDrawTextWidthScaled(x + 0x197, y + 0x33, 0.0f, alpha | 0xffffff00U,
                             6, 1, datPersonaGetGivenName(PC_HERO), FRFONT_ALIGN_MIDDLE, 0x74);
        fclDrawPackSprite(x + 3, y, 0.0f, alpha, 0x13, 0);
        sprintf(heroLevelText, sFclFusionLevelFormat, (s32)datGetLevel(PC_HERO));
        fclDrawNumber(x + 0x26b, y + 0x35, 0.0f, alpha, 3, heroLevelText, 1);
        return;
    }
    case FCL_PICKER_PANEL_CAPACITY: {
        s32 rank;
        f32 scale;
        f32 rankValue;
        f32 scaleStep;
        if ((work->flags & FCL_LIST_DRAW_FRONT) == 0) {
            return;
        }
        rank = (u16)datPersonaGetHeroStockCapacity() - 4;
        rankValue = (f32)rank;
        scaleStep = gFloat0p2;
        scale = 1.0f + scaleStep * rankValue;
        fclDrawPackSpriteEx(x + 0x16c + rank * 5, y + 0x88 + rank * 6,
                     0.0f, (s16)frameAlpha, 0x2e, 0, 0, 0, 0.0f, scale, scale);
        return;
    }
    case FCL_PICKER_PANEL_CAPACITY_ZOOM: {
        s32 alpha;
        u16 count;
        s32 rank;
        f32 scale;
        f32 rankValue;
        f32 scaleStep;
        f32 zoom;
        s32 drawX;
        s32 drawY;
        if ((work->flags & FCL_LIST_DRAW_FRONT) == 0) {
            return;
        }
        count = datPersonaGetHeroStockCapacity();
        alpha = (s16)frameAlpha;
        zoom = (0.4f * (255 - alpha)) / 255.0f;
        rank = count - 4;
        rankValue = (f32)rank;
        scaleStep = gFloat0p2;
        scale = 1.0f + scaleStep * rankValue;
        scale += zoom;
        drawX = (f32)(x + 0x16c + rank * 5) - 25.0f * zoom;
        drawY = (f32)(y + 0x88 + rank * 6) - 30.0f * zoom;
        fclDrawPackSpriteEx(drawX, drawY, 0.0f, alpha, 0x2e, 0, 0, 0, 0.0f, scale, scale);
        return;
    }
    case FCL_PICKER_PANEL_SPREAD: {
        s16 alpha;
        s32 spread;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        spread = work->spread;
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 2.0f, alpha, 0x0b, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x0c, spread);
        return;
    }
    case FCL_PICKER_PANEL_PRE_PICK:
    case FCL_PICKER_PANEL_ONE_PICKED:
    case FCL_PICKER_PANEL_TWO_PICKED:
    case FCL_PICKER_PANEL_RECIPE_PICK: {
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        fclDrawPackSprite(x, y, 1.0f, (s16)frameAlpha, 0x0d, mode - 0x10);
        return;
    }
    case FCL_PICKER_PANEL_FIRST_CARD: {
        s16 alpha;
        const FclDb650TextData *textData;
        s32 personaId;
        s16 nameId;
        s32 cardAlpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        textData = panel->text_data;
        alpha = frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x15, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x16, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x17, 0);

        if (textData == NULL) {
            return;
        }
        personaId = textData->glyph_index;
        if (personaId == 0) {
            return;
        }
        nameId = (s16)personaId;
        cardAlpha = (s16)frameAlpha;
        fclDrawPackSprite(x, y, 0.0f, cardAlpha, 0x18,
                     (u8)((gPersonaTable[(u16)personaId].arcana - 1) * 2));
        frFontDrawTextWidthScaled(x + 0x8a, y + 0x35, 0.0f, (u8)cardAlpha | 0xffffff00U,
                             6, 3, gDatPersonaNames[nameId].text, FRFONT_ALIGN_MIDDLE, 0x6e);
        fclDrawPackSprite(x, y, 0.0f, cardAlpha, 0x14, 0);
        sprintf(firstLevelText, sFclFusionLevelFormat, (s32)textData->decimal_value);
        fclDrawNumber(x + 0x157, y + 0x34, 0.0f, cardAlpha, 3, firstLevelText, 1);
        return;
    }
    case FCL_PICKER_PANEL_SECOND_CARD: {
        s16 alpha;
        const FclDb650TextData *textData;
        s32 personaId;
        s16 nameId;
        s32 cardAlpha;
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        textData = panel->text_data;
        alpha = frameAlpha;
        fclDrawPackSprite(x, y + 0x1a, 0.0f, alpha, 0x16, 1);
        fclDrawPackSprite(x, y + 0x1a, 0.0f, alpha, 0x17, 0);

        if (textData == NULL) {
            return;
        }
        personaId = textData->glyph_index;
        if (personaId == 0) {
            return;
        }
        nameId = (s16)personaId;
        cardAlpha = (s16)frameAlpha;
        fclDrawPackSprite(x, y + 0x1a, 0.0f, cardAlpha, 0x18,
                     (gPersonaTable[(u16)personaId].arcana - 1) * 2);
        frFontDrawTextWidthScaled(x + 0x8a, y + 0x4f, 0.0f, (u8)cardAlpha | 0xffffff00U,
                             6, 3, gDatPersonaNames[nameId].text, FRFONT_ALIGN_MIDDLE, 0x6e);
        fclDrawPackSprite(x, y + 0x1a, 0.0f, cardAlpha, 0x14, 0);
        sprintf(secondLevelText, sFclFusionLevelFormat, (s32)textData->decimal_value);
        fclDrawNumber(x + 0x157, y + 0x4e, 0.0f, cardAlpha, 3, secondLevelText, 1);
        return;
    }
    default:
        return;
    }
}
#pragma pop
#pragma opt_propagation reset

// FUN_003dc210
void fclCombineListDrawCallback(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext* owner = context;
    FclList* work = nmContextManager(owner)->work;

    fclPanelStreamForEach(work->panels, fclCombineListDrawPanel, owner);
    work->flags |= FCL_LIST_DRAW_FRONT;
    nmListRemoveCheckedNodes(owner);
    work->flags &= ~FCL_LIST_DRAW_FRONT;
    work->flags |= FCL_LIST_DRAW_FRONT;
    fclPanelStreamForEach(work->panels, fclCombineListDrawPanel, owner);
    work->flags &= ~FCL_LIST_DRAW_FRONT;
}

/* Draws an ingredient row of the picker: arcana card, Persona name and level, slot icon (empty rows draw the blank
 * frame). */
// FUN_003DC2D0
void fclCombineListDrawStockRow(s32 x, s32 y, s32 alpha, NmContext *owner, FclTaskLink *link,
                           s32 selected, s32 unavailable)
{
    s16 nameFonts[2] = {6, 5};
    s16 numberFonts[2] = {3, 4};
    char text[40];
    DatPersonaWork *persona = link->payload->data.node_data->persona;

    if (persona != NULL) {
        s16 id = persona->id;
        s16 arcana = gPersonaTable[id].arcana;
        sprintf(text, sFclFusionLevelFormat, persona->level);
        if (unavailable == 0) {
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 spritePair = (arcana - 1) * 2;
                fclDrawPackSprite(x, y, depth, opacity, 0x25, spritePair + selected);
            }
            {
                s32 textX = x + 0x76;
                s32 textY = y + 0x7e;
                f32 depth = 0.0f;
                u32 color = (u8)alpha | 0xffffff00;
                s8 font = nameFonts[selected];
                frFontDrawTextWidthScaled(textX, textY, depth, color, font, 1, gDatPersonaNames[id].text, FRFONT_ALIGN_MIDDLE, 0x6e);
            }
            fclDrawNumber(x + 0x145, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
        } else {
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = ((s16)arcana - 1) * 2 + 1;
                fclDrawPackSprite(x, y, depth, opacity, 0x25, sprite);
            }
            if (selected != 0) {
                s32 textX = x + 0x76;
                s32 textY = y + 0x7e;
                f32 depth = 0.0f;
                u32 color = (u8)alpha | 0xffffff00;
                s8 font = nameFonts[selected];
                frFontDrawTextWidthScaled(textX, textY, depth, color, font, 1, gDatPersonaNames[id].text, FRFONT_ALIGN_MIDDLE, 0x6e);
                fclDrawNumber(x + 0x145, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
            } else {
                f32 dimmed = gFloat0p7 * (f32)alpha;
                u32 color = (u8)(s32)dimmed | 0xffffff00;
                frFontDrawTextWidthScaled(x + 0x76, y + 0x7e, 0.0f, color, (s8)nameFonts[0], 1, gDatPersonaNames[id].text, FRFONT_ALIGN_MIDDLE, 0x6e);
                fclDrawNumber(x + 0x145, y + 0x7f, 0.0f, (u8)dimmed, numberFonts[0], text, 1);
            }
        }
    } else {
        s32 i;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x26, 0);
        for (i = 0; i < 8; i++) {
            s32 tileX = x + i * 21;
            f32 depth = 0.0f;
            u8 opacity = alpha;
            fclDrawPackSprite(tileX, y, depth, opacity, 0x27, selected);
        }
        for (i = 0; i < 2; i++) {
            s32 tileX = x + i * 21;
            f32 depth = 0.0f;
            u8 opacity = alpha;
            fclDrawPackSprite(tileX, y, depth, opacity, 0x28, selected);
        }
    }
    if (unavailable == 0 && selected == 0) {
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x24, (link->id - 1) * 2);
    } else {
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x24, (link->id - 1) * 2 + 1);
    }
}

/* measured: 003DC700 nd 232 -> 0; stage the font and sprite arguments. */
#pragma push
#pragma opt_propagation off
/* Draws the ingredient list of a special recipe row: owned personas bright, missing ones dimmed by name. */
// FUN_003DC700
void fclCombineListDrawRecipeRow(s32 x, s32 y, s32 alpha, NmContext *owner, FclTaskLink *link, s32 selected, s32 unused)
{
    s16 nameFonts[2] = {6, 5};
    s16 numberFonts[2] = {3, 4};
    char text[40];
    FclList *work = nmContextManager(owner)->work;
    FclFusionPreview *preview = &link->payload->data.node_data->preview;
    s32 i = 0;
    const s16 *nameFont = &nameFonts[selected];
    u8 opacity = alpha;
    u32 color = opacity | 0xffffff00;
    const s16 *numberFont = &numberFonts[selected];
    u32 mutedColor = (u8)(s32)(gFloat0p7 * (f32)alpha) | 0xffffff00;

    for (; i < work->ingredientCount; i++) {
        /* Form the slot address first: retail uses the base-first sum at 003DC7D8 (E.5). */
        DatPersonaWork *const *slot = &preview->ingredients[i];
        DatPersonaWork *persona = *slot;
        if (persona != NULL) {
            s16 personaId = persona->id;
            const DatPersonaTableEntry *definition = &gPersonaTable[personaId];
            s16 arcana = definition->arcana;
            s32 rowY = y + i * 24;
            sprintf(text, sFclFusionLevelFormat, persona->level);
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = (arcana - 1) * 2;
                sprite += selected;
                fclDrawPackSprite(x, rowY, depth, opacity, 0x25, sprite);
            }
            {
                s32 textX = x + 0x76;
                s32 textY = rowY + 0x7e;
                f32 depth = 0.0f;
                s8 font = *nameFont;
                const char *name = gDatPersonaNames[personaId].text;
                frFontDrawTextWidthScaled(textX, textY, depth, color, font, 1, name, FRFONT_ALIGN_MIDDLE, 0x6e);
            }
            fclDrawNumber(x + 0x145, rowY + 0x7f, 0.0f, alpha, *numberFont, text, 1);
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = i * 2;
                sprite += selected;
                fclDrawPackSprite(x, rowY, depth, opacity, 0x24, sprite);
            }
        } else {
            s32 rowPair = i * 2;
            s16 personaId = preview->recipe->requirements.entries[i].id;
            const DatPersonaTableEntry *definition = &gPersonaTable[personaId];
            s16 arcana = definition->arcana;
            s32 rowY = y + i * 24;
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = (arcana - 1) * 2 + 1;
                fclDrawPackSprite(x, rowY, depth, opacity, 0x25, sprite);
            }
            {
                s32 textX = x + 0x76;
                s32 textY = rowY + 0x7e;
                f32 depth = 0.0f;
                s8 font = *nameFont;
                const char *name = gDatPersonaNames[personaId].text;
                frFontDrawTextWidthScaled(textX, textY, depth, mutedColor, font, 1, name, FRFONT_ALIGN_MIDDLE, 0x6e);
            }
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = rowPair + 1;
                fclDrawPackSprite(x, rowY, depth, opacity, 0x24, sprite);
            }
        }
    }
}
#pragma pop
#pragma opt_propagation reset

/* Draws the row's 12-dot strip showing which stock slots are valid partners for it. */
// FUN_003dca10
void fclCombineListDrawSlotMask(s32 base_x, s32 base_y, s32 alpha, NmContext* owner,
                             FclTaskLink* source_link, s32 selected_style)
{
    FclTextResourceData* resource_data;
    s32 available_count;

    available_count = (s32)(datPersonaGetHeroStockCapacity() & 0xffff);
    resource_data = (FclTextResourceData*)source_link->payload->data.text_node;

    if (((FclList *)nmContextManager(owner)->work)->ingredientCount == 3) {
        s32 i;

        for (i = 0; i < 0xc; i++) {
            if (i < available_count) {
                if ((resource_data->partnerMask & (1 << i)) != 0) {
                    fclDrawPackSprite(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2a, selected_style);
                } else {
                    fclDrawPackSprite(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2b, selected_style);
                }
            } else {
                fclDrawPackSprite(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2d, 0);
            }
        }
    } else {
        s32 i;

        for (i = 0; i < 0xc; i++) {
            if (i < available_count) {
                if ((resource_data->partnerMask & (1 << i)) != 0) {
                    fclDrawPackSprite(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2a, selected_style);
                } else {
                    fclDrawPackSprite(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2b, selected_style);
                }
            } else {
                fclDrawPackSprite(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2d, 0);
            }
        }
    }
}

/* measured: 003DCC90 nd 535 -> 0; keep depth, byte opacity, and the sprite strip calculation ordered. */
#pragma push
#pragma opt_propagation off
/* Draws the result persona (card, name, level) a row would give, or '?' tiles when unknown. */
// FUN_003DCC90
void fclCombineListDrawResult(s32 x, s32 y, s32 alpha, NmContext *unused, FclTaskLink *sourceLink, s32 selected)
{
    s16 nameFonts[2] = {6, 5};
    s16 numberFonts[2] = {3, 4};
    char text[40];
    DatPersonaWork preview;
    FclNodeData *data = sourceLink->payload->data.node_data;
    DatPersonaWork *result = &data->fusion.persona;
    s16 personaId = result->id;

    if (personaId != 0) {
        s16 displayId = personaId;
        s16 arcana = gPersonaTable[displayId].arcana;
        {
            f32 depth = 0.0f;
            u8 opacity = alpha;
            s32 sprite = (arcana - 1) * 2;
            sprite += selected;
            fclDrawPackSprite(x, y, depth, opacity, 0x39, sprite);
        }
        frFontDrawTextWidthScaled(x + 0x19c, y + 0x7e, 0.0f, (u8)alpha | 0xffffff00, (s8)nameFonts[selected], 1,
                             gDatPersonaNames[displayId].text, FRFONT_ALIGN_MIDDLE, 0x6e);
        sprintf(text, sFclFusionLevelFormat, result->level);
        fclDrawNumber(x + 0x260, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
        return;
    }
    if (data->preview.recipe != NULL) {
        const FclCombineRecipe *recipe = data->preview.recipe;
        DatPersonaWork *persona;
        s16 id;
        s16 arcana;
        u32 flags;

        datPersonaInit(&preview, recipe->resultId);
        persona = &preview;
        id = preview.id;
        arcana = gPersonaTable[id].arcana;
        {
            f32 depth = 0.0f;
            u8 opacity = alpha;
            s32 sprite = (arcana - 1) * 2;
            sprite += selected;
            fclDrawPackSprite(x, y, depth, opacity, 0x39, sprite);
        }
        flags = data->preview.flags;
        if ((flags & 2) != 0 || (flags & 1) == 0) {
            frFontDrawTextWidthScaled(x + 0x19c, y + 0x7e, 0.0f, (u8)alpha | 0xffffff00, (s8)nameFonts[selected], 1,
                                 gDatPersonaNames[id].text, FRFONT_ALIGN_MIDDLE, 0x6e);
            sprintf(text, sFclFusionLevelFormat, persona->level);
            fclDrawNumber(x + 0x260, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
        } else {
            s32 i;
            for (i = 0; i < 8; i++) {
                fclDrawPackSprite(x + 0x122 + i * 0x15, y, 0.0f, alpha, 0x27, selected);
            }
            for (i = 0; i < 2; i++) {
                fclDrawPackSprite(x + 0x122 + i * 0x15, y, 0.0f, alpha, 0x28, selected);
            }
        }
    }
}
#pragma pop
#pragma opt_propagation reset

/* measured: 003DCFB0 nd 357 -> 0; keep the signed alpha snapshot at each draw group. */
#pragma push
#pragma opt_propagation off
/* Draws the decorative footer frame of the highlighted/other row. */
// Provisional name: the sprite roles (frame vs footer) of frames 0x2f..0x53 are not identified; the name says frame because the sprites sit under the row | runev1 run, still open: whether the sprites are 'frame' or 'footer'
// FUN_003DCFB0
void fclCombineListDrawRowFrame(FclPanelStream *stream, FclDrawResult *result, FclDrawCallbackRecord *record, s32 selected)
{
    s32 x = record->x + result->x_offset;
    s32 y = record->y + result->y_offset;
    s16 alpha = record->alpha * result->alpha_scale / 255;
    FclList *work;

    if (selected == 0) {
        alpha = (s16)((f32)alpha * gFloat0p8);
    }
    work = nmContextManager(record->owner)->work;
    if (work->spread >= FCL_SPREAD_CROSS) {
        s16 opacity = alpha;
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x53, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x51, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x52, 0);
        return;
    }
    if ((record->work->flags & FCL_LIST_LAST_OPEN) != 0) {
        if ((record->flags & FCL_CANDIDATE_UNAVAILABLE) != 0) {
            s16 opacity = alpha;
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x31, 0);
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x3d, 0);
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x3e, 0);
        } else {
            s16 opacity = alpha;
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x31, 0);
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x3c, 0);
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x2f, 0);
            fclDrawPackSprite(x, y, 0.0f, opacity, 0x3b, 0);
        }
    } else {
        s16 opacity = alpha;
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x31, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x2f, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x30, 0);
    }
}
#pragma pop
#pragma opt_propagation reset
/* measured: O1 places the case-8 index and list in retail's registers (56 edits with O2);
 * common_subs retains the flags mask reused by case 3 (22 edits with O1 alone). */
#pragma push
#pragma optimization_level 1
#pragma opt_common_subs on
/* Draws one panel of a picker row's stream: the stock row, slot dots, result column, recipe ingredients or footer
 * frame, depending on the panel id. */
// FUN_003dd260
void fclCombineListDrawRowPanel(FclPanelStream* stream, void* payload, void* context)
{
    FclDrawResult* result = payload;
    FclDrawCallbackRecord* record = context;
    s32 rowY;
    s32 yOffset;
    s32 alpha;
    s16 blendedAlpha;
    s32 flags;
    s32 y;
    FclList* list;
    s16 highlighted;
    s32 x;
    s16 unavailable;
    FclFusionPreview* preview;

    highlighted = 0;
    unavailable = 0;
    x = record->x + result->x_offset;
    yOffset = result->y_offset;
    y = record->y + yOffset;
    blendedAlpha = record->alpha * result->alpha_scale / 255;
    flags = record->flags;
    if ((flags & FCL_CANDIDATE_HIGHLIGHTED) != 0) {
        highlighted = 1;
    }
    if ((flags & FCL_CANDIDATE_UNAVAILABLE) != 0) {
        unavailable = 1;
    }
    alpha = blendedAlpha;
    if (alpha != 0) {
        switch (result->mode) {
        case FCL_PICKER_PANEL_ROW_FRAME:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) == 0) {
                fclCombineListDrawRowFrame(stream, result, record, highlighted);
            }
            break;

        case 0:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                if (unavailable == 0) {
                    fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x22, highlighted);
                } else {
                    fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x23, highlighted);
                }
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x29, 0);
            } else {
                fclCombineListDrawStockRow(x, y, alpha, record->owner, record->candidate,
                                        highlighted, unavailable);
            }
            break;

        case 1:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                fclCombineListDrawSlotMask(x, y, alpha, record->owner,
                                        record->candidate, highlighted);
            }
            break;

        case FCL_PICKER_ROW_GLOW:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x31, 0);
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x3d, 0);
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x3e, 0);
            }
            break;

        case FCL_PICKER_ROW_RESULT:
            if ((flags & FCL_CANDIDATE_UNAVAILABLE) == 0) {
                if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                    fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x37, 0);
                    fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x38, highlighted);
                    fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x3a, 0);
                } else {
                    fclCombineListDrawResult(x, y, alpha, record->owner,
                                            record->candidate, highlighted);
                }
            }
            break;

        case FCL_PICKER_ROW_RECIPE_RESULT:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                fclDrawPackSprite(x - 0x145, y, 0.0f, (byte)alpha, 0x37, 0);
                fclDrawPackSprite(x - 0x145, y, 0.0f, (byte)alpha, 0x38, highlighted);
                fclDrawPackSprite(x - 0x145, y, 0.0f, (byte)alpha, 0x3a, 0);
            } else {
                fclCombineListDrawResult(x - 0x145, y, alpha, record->owner,
                                        record->candidate, highlighted);
            }
            break;

        case FCL_PICKER_ROW_RECIPE_INGREDIENTS:
            if (highlighted) {
                if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                    s32 i;
                    list = nmContextManager(record->owner)->work;
                    preview = &record->candidate->payload->data.node_data->preview;
                    for (i = 0; i < list->ingredientCount; i++) {
                        DatPersonaWork** ingredientSlot = &preview->ingredients[i]; /* E.5: retail adds the preview base first at 003dd6d8. */
                        if (*ingredientSlot != NULL) {
                            rowY = yOffset + i * 0x18;
                            fclDrawPackSprite(x + 0x128, rowY, 0.0f, (byte)alpha, 0x22, 0);
                            fclDrawPackSprite(x + 0x128, rowY, 0.0f, (byte)alpha, 0x29, 0);
                        } else {
                            rowY = yOffset + i * 0x18;
                            fclDrawPackSprite(x + 0x128, rowY, 0.0f, (byte)alpha, 0x23, 0);
                            fclDrawPackSprite(x + 0x128, rowY, 0.0f, (byte)alpha, 0x29, 0);
                        }
                    }
                } else {
                    fclCombineListDrawRecipeRow(x + 0x128, yOffset, alpha,
                                            record->owner, record->candidate, 0, 0);
                }
            }
            break;
        }
    }
}
#pragma pop

/* measured: 003DD800 nd 9 -> 0; materialize the selection-array base before the element index. */
static inline DatPersonaWork *fclCombineLookupSelection(FclList *work, DatPersonaWork *persona)
{
    s32 index;
    K_ASSERT(work != NULL, 0x438);
    if (persona == NULL) {
        return NULL;
    }
    for (index = 0; index < work->pickedCount; index++) {
        DatPersonaWork *value = fclCombineListGetPicked(work, index);
        if (value == persona) {
            return persona;
        }
    }
    return NULL;
}

#pragma push
#pragma opt_propagation off
/* Per-row draw callback of the ingredient picker. */
// FUN_003DD800
void fclCombineListItemCallback(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    NmContext * owner = context;
    FclTaskLink * candidate = node;
    FclDrawCallbackRecord record;
    FclList *work;
    FclNodeData *data;
    DatPersonaWork *detail;

    memset(&record, 0, sizeof(record));
    work = nmContextManager(owner)->work;
    data = candidate->payload->data.node_data;
    detail = data->persona;
    if (candidate == (FclTaskLink *)owner->list.cursor) {
        record.flags |= FCL_CANDIDATE_HIGHLIGHTED;
    }
    if (detail == NULL || ((work->flags & FCL_LIST_LAST_OPEN) != 0 && data->fusion.persona.id == 0) ||
        fclCombineLookupSelection(work, detail) != NULL) {
        record.flags |= FCL_CANDIDATE_UNAVAILABLE;
    }
    record.x = x;
    record.y = y;
    record.alpha = alpha;
    record.work = work;
    record.candidate_data = data;
    record.owner = owner;
    record.candidate = candidate;
    fclPanelStreamForEach(data->panels, fclCombineListDrawRowPanel, &record);
}
#pragma opt_propagation reset
#pragma pop

// FUN_003dd9e0
s32 fclCombineListShowDetail(FclList* list)
{
    FclNodeData* data;

    data = ((FclTaskLink *)list->list->list.cursor)->payload->data.node_data;
    list->flags |= FCL_LIST_DETAIL_OPEN;
    psStatusSetStateON(list->statusPanel, PS_STATUS_RESET_PERSONA);
    psStatusSetStateON(list->statusPanel, PS_STATUS_FADE_IN);
    psStatusSetLabelMode(list->statusPanel, 0);
    psStatusSetPersonaTint(list->statusPanel, -1);
    psStatusSetPreview(list->statusPanel, data->persona, 0);
    return 0;
}

// FUN_003dda80
s32 fclCombineListPollDetailClose(FclList* work)
{
    s32 enabled = 0;

    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0 ||
        (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE) != 0) {
        enabled = 1;
        work->flags &= ~FCL_LIST_DETAIL_OPEN;
        psStatusSetStateON(work->statusPanel, PS_STATUS_FADE_OUT);
    }
    return enabled;
}

// FUN_003ddb00
s32 fclCombineListRefreshDetail(FclList* list)
{
    FclNodeData* data;
    FclSelectionSnapshot local;
    byte* cleared;
    s32 clear_count;

    cleared = local.values;
    clear_count = sizeof(local);
    if (cleared != 0) {
        do {
            *cleared = 0;
            cleared++;
            clear_count--;
        } while (clear_count != 0);
    }
    if ((list->flags & FCL_LIST_DETAIL_OPEN) == 0) return 0;

    data = ((FclTaskLink *)list->list->list.cursor)->payload->data.node_data;
    psStatusSetPreview(list->statusPanel, data->persona, 0);
    return 0;
}

/* measured: retail forms both stat addresses base first (nd 4 -> 0, same 396 bytes). */
#pragma push
#pragma opt_loop_invariants on
/* Sets up the confirm sub-screen of a fusion: result persona detail, browse the ingredients, bonus EXP from the Social
 * Link. */
// FUN_003ddb90
void fclCombineConfirmInit(FclList* list, FclSelection* selection)
{
    s32 result_choice_index;
    s32 i;
    s32 social_link_index;
    s32 bonus_experience;

    memset(selection, 0, sizeof(*selection));
    selection->flags |= FCL_CONFIRM_ACTIVE;
    selection->state = 0;
    selection->choice_list = list->picked;
    result_choice_index = list->ingredientCount;
    selection->result_choice_index = result_choice_index;
    selection->current_choice_index = result_choice_index;
    memcpy(&selection->fusion, &list->fusion, sizeof(selection->fusion));
    memcpy(&selection->result_detail, &list->fusion.persona, sizeof(selection->result_detail));
    /* Only the detail copy backs out the natural stat gain. */
    for (i = 0; i < 5; i++) {
        selection->result_detail.naturalStats[i] -=
            list->fusion.statGain[i];
    }
    selection->statusPanel = list->statusPanel;
    psStatusSetStateON(selection->statusPanel, PS_STATUS_RESET_PERSONA);
    psStatusSetStateON(selection->statusPanel, PS_STATUS_FADE_IN);
    psStatusSetLabelMode(selection->statusPanel, PS_LABEL_MODE_COMBINE_CONFIRM);
    psStatusSetTabs(selection->statusPanel, (s8)(selection->result_choice_index + 1),
                  (s8)selection->current_choice_index);
    psStatusSetPreview(selection->statusPanel, &selection->result_detail, &selection->fusion);
    social_link_index = datFindSocialLinkByArcana(gPersonaTable[selection->result_detail.id].arcana);
    if (datGetSocialLinkLevel(social_link_index) != 0) {
        bonus_experience = fclCombineCalcSocialLinkBonusExp(social_link_index, selection->result_detail.level);
        selection->bonus_experience = bonus_experience;
        selection->fusion.bonusExperience = bonus_experience;
    }
}
#pragma pop

/* Fusion confirmation: L1/R1 browse the ingredients and result. CROSS on the result checks above-level first,
 * then owned, then fusion mask 8 for a notice or a prompt by definition arcana (links can share one).
 * On close, test selection->fusion.flags 0x10 first, not the selection->flags bit set by the notice. Only then,
 * after both level and ownership notice checks, does choice 0 accept. Returns 1 accepted, 2 refused. */
// FUN_003DDD20
s32 fclCombineConfirmUpdate(FclSelection *selection)
{
    s32 allowInput = 0;

    switch (selection->state) {
    case 0:
        selection->state = 1;
        break;
    case 1:
        selection->state = 4;
        break;
    case FCL_CONFIRM_STATE_FINISH:
        selection->state = 3;
        selection->flags &= ~FCL_CONFIRM_ACTIVE;
        psStatusSetStateON(selection->statusPanel, PS_STATUS_FADE_OUT);
        if ((selection->flags & FCL_CONFIRM_ACCEPTED) != 0) {
            selection->flags &= ~FCL_CONFIRM_ACCEPTED;
            return 1;
        }
        return 2;
    case FCL_CONFIRM_STATE_START_PROMPT:
        selection->state = 7;
        break;
    case FCL_CONFIRM_STATE_WAIT_PRIOR_MESSAGE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            selection->state = 7;
        }
        break;
    case FCL_CONFIRM_STATE_PROMPT:
        if ((selection->fusion.flags & FCL_RESULT_ABOVE_LEVEL) != 0) {
            selection->flags |= FCL_CONFIRM_LEVEL_NOTICE;
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_LEVEL_TOO_HIGH);
        } else if (fclCombineIsResultOwned(&selection->fusion, selection->choice_list,
                                               selection->result_choice_index) != 0) {
            selection->flags |= FCL_CONFIRM_OWNED_NOTICE;
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_ALREADY_OWNED);
        } else if ((selection->fusion.flags & 8) != 0) {
            selection->flags |= 0x10;
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_COMU_NONE);
        } else {
            s32 glyph = fclCombineGetSocialLinkPromptMessage(selection->fusion.persona.id);
            nmMesWindowRequestCurrentMessage(glyph);
            nmMesWindowQueueCurrentChoice(FCL_COMBINE_MSG_SELECT_YES_NO);
        }
        selection->state = 8;
        /* fall through */
    case FCL_CONFIRM_STATE_WAIT_PROMPT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            if ((selection->fusion.flags & 0x10) != 0) {
                selection->flags &= ~0x10;
                selection->state = 4;
            } else if ((selection->flags & FCL_CONFIRM_LEVEL_NOTICE) != 0) {
                selection->flags &= ~FCL_CONFIRM_LEVEL_NOTICE;
                selection->state = 4;
            } else if ((selection->flags & FCL_CONFIRM_OWNED_NOTICE) != 0) {
                selection->flags &= ~FCL_CONFIRM_OWNED_NOTICE;
                selection->state = 4;
            } else if (nmMesWindowGetCurrentChoice() == 0) {
                selection->state = 2;
                selection->flags |= FCL_CONFIRM_ACCEPTED;
            } else {
                selection->state = 4;
            }
        }
        break;
    case FCL_CONFIRM_STATE_INPUT:
        allowInput = 1;
        break;
    }
    if (allowInput == 0) {
        return 0;
    }
    {
        u32 pressed = gPads[HPAD_PORT_1].btn.justPressed;
        u32 repeated;

        /* Read the repeat mask only if the fresh press has not already selected L1. */
        if ((pressed & HPAD_BTN_L1) != 0 ||
            ((repeated = gPads[HPAD_PORT_1].virtualBtn.justPressed) & HPAD_BTN_L1) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
            selection->current_choice_index--;
            if (selection->current_choice_index < 0) {
                selection->current_choice_index = selection->result_choice_index;
            }
        } else if ((pressed & HPAD_BTN_R1) != 0 || (repeated & HPAD_BTN_R1) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
            selection->current_choice_index++;
            if (selection->current_choice_index > selection->result_choice_index) {
                selection->current_choice_index = 0;
            }
        } else if ((pressed & HPAD_BTN_CROSS) != 0 || (repeated & HPAD_BTN_CROSS) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            if (selection->current_choice_index != selection->result_choice_index) {
                selection->current_choice_index = selection->result_choice_index;
            } else {
                selection->state = 5;
            }
        } else if ((pressed & HPAD_BTN_CIRCLE) != 0 || (repeated & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            if (selection->current_choice_index != selection->result_choice_index) {
                selection->current_choice_index = selection->result_choice_index;
            } else {
                selection->state = 2;
            }
        }
    }
    return 0;
}

/* Keeps the confirm sub-screen's status panel on the browsed entry. */
// FUN_003de160
s32 fclCombineConfirmRefresh(FclSelection* selection)
{
    KwlnTask* ui;
    DatPersonaWork* detail;
    FclCombineResult* fusion;
    u32 flags;
    FclSelectionSnapshot local;
    byte* cleared;
    s32 clear_count;

    ui = selection->statusPanel;
    cleared = local.values;
    clear_count = sizeof(local);
    if (cleared != 0) {
        do {
            *cleared = 0;
            cleared++;
            clear_count--;
        } while (clear_count != 0);
    }
    if ((selection->flags & FCL_CONFIRM_ACTIVE) == 0) return 0;

    if (selection->current_choice_index == selection->result_choice_index) {
        detail = &selection->result_detail;
        fusion = &selection->fusion;
        flags = selection->fusion.flags;
    } else {
        detail = selection->choice_list[selection->current_choice_index];
        fusion = 0;
        flags = 0;
    }
    psStatusSetTabIndex(ui, (s8)selection->current_choice_index);
    psStatusSetPreview(ui, detail, fusion);
    if ((flags & 2) != 0 || (flags & 8) != 0)
        psStatusSetPersonaTint(ui, 0x202020ff);
    else
        psStatusSetPersonaTint(ui, -1);
    return 0;
}

/* Creates the recipe picker of a special spread (4, 5 or 6 ingredients): one row per unlocked recipe. */
// FUN_003de290
FclList* fclCombineListCreateRecipeList(FclCombineSlot* stock, s32 spread, s32 reserved)
{
    NmContext* task;
    FclList* work;
    s32 capacity;

    switch (spread) {
    case FCL_SPREAD_CROSS:
        capacity = 4;
        break;
    case FCL_SPREAD_PENTAGON:
        capacity = 5;
        break;
    case FCL_SPREAD_HEXAGON:
        capacity = 6;
        break;
    default:
        K_Assert((const char *)"fclCombineList.c", 0x966);
        break;
    }
    task = nmCmdListCreate(0, capacity * 4 + 0x1b0, 0xc, 0x18);
    work = nmContextManager(task)->work;
    work->list = task;
    work->spread = spread;
    work->ingredientCount = capacity;
    work->flags = 0;
    work->picked = work->embedded_values;
    memcpy(work->slots, stock, sizeof(work->slots));
    work->panels = fclPanelStreamCreate(work);
    fclCombineListBuildRecipeRows(work);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ROW_FRAME, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_RESULT, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_INGREDIENTS, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_RESULT_FRAME, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
    fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_RECIPES, FCL_PANEL_ENTER);
    return work;
}

/* Update of the special-spread recipe picker: choose a recipe, confirm; returns 1 confirmed, 2 cancelled, 0 running. */
// FUN_003de470
s32 fclCombineListUpdateRecipeList(FclList* work)
{
    s32 selection_state;
    s32 i;
    FclCombineResult validated_input;
    s16 selected_values[0xc];
    FclResourceNode* selection;
    FclResourceData* resource_data;
    NmContext* task = work->list;

    if (nmCmdListUpdate(task) == NMCMD_UPDATE_CLOSED_FINISHED) {
        if ((work->flags & FCL_LIST_CONFIRMED) != 0) return 1;
        fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_RECIPES, FCL_PANEL_EXIT);
        return 2;
    }
    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0)
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0)
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);

    switch (work->state) {
    case FCL_PICKER_CLOSING:
        break;

    case FCL_PICKER_SELECT:
        fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ROW_FRAME, FCL_PANEL_EXIT);
        selection = (FclResourceNode*)nmCmdListGetConfirmed(task);
        if (selection != 0) {
            resource_data = selection->meta->data;
            if ((resource_data->mode_flags & 1) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                break;
            }
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            work->state = 4;
            nmCmdListRequestClose(task);
            memcpy(&work->fusion, resource_data->input, sizeof(work->fusion));
            fclCombineListCopyRecipeIngredients(work);
            fclCombineBuildResult(&work->fusion, work->spread,
                         work->picked);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_RESULT, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_INGREDIENTS, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_RESULT_FRAME, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_EXIT);
        } else if (nmCmdListIsCancelled(task) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(task);
            work->state = 2;
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_RESULT, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_INGREDIENTS, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_RESULT_FRAME, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_EXIT);
        }
        break;

    case FCL_PICKER_ENTER_CONFIRM:
        if (fclPanelStreamIsSettled(work->panels) != 0) {
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_RECIPES, FCL_PANEL_EXIT);
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_CONFIRM, FCL_PANEL_ENTER);
            work->state = 5;
            fclCombineConfirmInit(work, &work->confirm);
        } else {
            break;
        }
    case FCL_PICKER_CONFIRM:
        selection_state = fclCombineConfirmUpdate(&work->confirm);
        switch (selection_state) {
        case 1:
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_CONFIRM, FCL_PANEL_EXIT);
            if (fclCombineRollAccident(2) != 0) {
                memset(selected_values, 0, sizeof(selected_values));
                for (i = 0; i < work->ingredientCount; i++) {
                    K_ASSERT(work->picked[i] != 0, 0x9c4);
                    selected_values[i] = work->picked[i]->id;
                }
                if (fclCombineMakeAccidentPersona(&validated_input, &work->fusion, selected_values) != 0) {
                    work->flags |= FCL_LIST_ACCIDENT;
                    memcpy(&work->fusion, &validated_input, sizeof(work->fusion));
                }
            }
            fclCombineRollHeartItem(&work->fusion.persona);
            nmCmdListRequestClose(task);
            nmCmdListRequestCloseAndFinish(task);
            work->state = 2;
            work->flags |= FCL_LIST_CONFIRMED;
            break;

        case 2:
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_RECIPES, FCL_PANEL_ENTER);
            fclCombinePlayScreenPanel(nmSeqGetExtra(fclCombineGetContext()), FCL_FUSION_PRESET_CONFIRM, FCL_PANEL_EXIT);
            work->state = 3;
            K_ASSERT(work != 0, 0x408);
            work->pickedCount--;
            work->picked[work->pickedCount] = 0;
            nmCmdListRequestOpen(task);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_ROW_FRAME, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_RESULT, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_RECIPE_INGREDIENTS, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_RESULT_FRAME, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_HERO_LEVEL, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_PANEL_SPREAD, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, FCL_PICKER_GROUP_CURRENT_PICK, FCL_PANEL_ENTER);
        }
        break;
    }
    return 0;
}

// FUN_003deb20
void fclCombineListCopyRecipeIngredients(FclList* work)
{
    FclResourceData* data = ((FclResourceNode *)work->list->list.cursor)->meta->data;
    s32 i;
    s32 used;

    for (used = 0, i = 0; i < work->ingredientCount; used++, i++) {
        /* Retail forms the source slot address base first (E.5). */
        DatPersonaWork** value = &data->selection_values[i];
        work->picked[i] = *value;
    }
    work->pickedCount = used;
}

// FUN_003deb80
void fclCombineListRecipeDrawCallback(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext* owner = context;
    FclList* work = nmContextManager(owner)->work;

    fclPanelStreamForEach(work->panels, fclCombineListDrawPanel, owner);
    work->flags |= FCL_LIST_DRAW_FRONT;
    nmListRemoveCheckedNodes(owner);
    work->flags &= ~FCL_LIST_DRAW_FRONT;
}

// FUN_003dec00
void fclCombineListRecipeItemCallback(s32 x, s32 y, u32 alpha, void* context, void* nodeArg)
{
    NmContext* owner = context;
    FclResourceNode* node = nodeArg;
    FclDrawCallbackData data;
    FclList* work;
    FclResourceData* resource_data;

    memset(&data, 0, sizeof(data));
    work = nmContextManager(owner)->work;
    resource_data = node->meta->data;
    if (node == (FclResourceNode *)owner->list.cursor) data.flags |= 1;
    data.callback_arg0 = x;
    data.callback_arg1 = y;
    data.callback_arg2 = alpha;
    data.work = work;
    data.resource_data = resource_data;
    data.owner = owner;
    data.node = node;
    fclPanelStreamForEach(resource_data->callback_target, fclCombineListDrawRowPanel, &data);
}

// FUN_003decd0
FclCombineArc* fclCombineArcCreate(NmContext *owner)
{
    NmContext* created;
    FclCombineArc* proxy;

    K_ASSERT(owner != 0, 0xa3e);
    created = nmListAllocContext(0x14, 0, 0, fclPanelStreamStepNode);
    proxy = created->work;
    proxy->list = created;
    proxy->owner = owner;
    return proxy;
}

// FUN_003ded40
void fclCombineArcDestroy(FclCombineArc* proxy)
{
    if (proxy != 0) nmListDestroyContext(proxy->list);
}

// FUN_003ded70
void fclCombineArcUpdate(FclCombineArc* proxy)
{
    nmListRemoveCheckedNodes(proxy->list);
}

/* The list allocator puts each node's work immediately after the NmNode.
 * Animation result lists allocate FclPanelNode work there, not NmObject. */
static inline FclPanelNode *fclAnimationPayload(NmNode *link)
{
    return link->obj;
}

/* Draws the arc items, the selected one on top. */
// FUN_003deda0
void fclCombineArcDraw(FclCombineArc* arc)
{
    NmContext* list;
    NmNode* primary_node;
    NmNode* secondary_node;
    FclPanelNode* payload;
    FclPanelNode* selected;

    if (arc == 0) return;
    list = arc->list;
    selected = fclCombineArcGetSelected(arc);
    if (selected == 0) return;

    primary_node = list->list.head;
    while (primary_node != 0) {
        if (primary_node == selected->link) break;
        payload = fclAnimationPayload(primary_node);
        fclCombineArcDrawItem(arc, payload);
        primary_node = primary_node->next;
    }

    secondary_node = list->list.tail;
    while (secondary_node != 0) {
        if (secondary_node == selected->link) break;
        payload = fclAnimationPayload(secondary_node);
        fclCombineArcDrawItem(arc, payload);
        secondary_node = secondary_node->prev;
    }

    if (selected->link != 0) {
        payload = fclAnimationPayload(selected->link);
        fclCombineArcDrawItem(arc, payload);
    }
}

// FUN_003dee80
FclPanelNode* fclCombineArcAddItem(FclCombineArc* context, s32 value, s32 preset,
                                          s32 itemId, s32 direction, s32 duration)
{
    FclPanelNode* payload;

    payload = fclCombineArcAllocItem(context, 0);
    fclCombineArcStartItemMotion(payload, value, preset, itemId, direction, duration);
    return payload;
}

// FUN_003DEF10
s32 fclCombineArcGetSpan(u32 value)
{
    if (value > 1) {
        return (value + 1) * 9;
    }
    return 0;
}

// FUN_003def40
s32 fclCombineArcGetItemAngle(s32 width, s32 count, s32 index)
{
    s32 step;

    if (count > 1) {
        step = (index * width) / (count - 1);
    } else {
        step = 0;
    }
    return (width >> 1) - step + 0x5a;
}

// FUN_003def80
s32 fclCombineArcSwingToSelected(FclCombineArc* arc)
{
    NmNode* node;
    FclPanelNode* selected;
    node = arc->list->list.head;
    selected = fclCombineArcGetSelected(arc);
    if (selected == 0)
        return 0;
    while (node != 0) {
        FclPanelNode* payload = fclAnimationPayload(node);
        if ((payload->flags & FCL_PANEL_FLAG_SETTLED) != 0) {
            s32 direction = selected->angle;

            fclCombineArcStartItemMotion(payload, payload->value, 1, payload->panelId,
                                    direction, 0);
        }
        node = node->next;
    }
    return 1;
}

// FUN_003df010
s32 fclCombineArcIsSettled(FclCombineArc* context)
{
    NmNode* node = context->list->list.head;

    if (fclCombineArcGetSelected(context) == 0) return 1;
    while (node != 0) {
        if ((fclAnimationPayload(node)->flags & FCL_PANEL_FLAG_SETTLED) == 0) return 0;
        node = node->next;
    }
    return 1;
}

// FUN_003df090
FclPanelNode* fclCombineArcAllocItem(FclCombineArc* context,
                                          s32 extraSize)
{
    NmNode* link;
    FclPanelNode* payload;

    link = nmListAppendNewNode(context->list, context->list->list.count + 1,
                         extraSize + 0x38);
    payload = fclAnimationPayload(link);
    payload->link = link;
    if (extraSize != 0) payload->value_storage = &payload->inline_storage;
    payload->phase = FCL_PANEL_PHASE_NEW;
    payload->flags |= FCL_PANEL_FLAG_SETTLED;
    return payload;
}

// FUN_003df100
FclPanelNode* fclPanelStreamApplyRecord(FclPanelNode* node,
                                          FclPanelMotion* record)
{
    node->panelId = record->panelId;
    if (record->x == -0x8000) node->startX = node->current_x;
    else node->current_x = node->startX = record->x;
    if (record->y == -0x8000) node->startY = node->current_y;
    else node->current_y = node->startY = record->y;
    if (record->endX != -0x8000) node->endX = record->endX;
    if (record->endY != -0x8000) node->endY = record->endY;
    if (record->angle == -0x8000) node->startAngle = node->angle;
    else node->angle = node->startAngle = record->angle;
    if (record->endAngle != -0x8000) node->endAngle = record->endAngle;
    if (record->alpha == -0x8000) node->startAlpha = node->alpha;
    else node->alpha = node->startAlpha = record->alpha;
    if (record->endAlpha != -0x8000) node->endAlpha = record->endAlpha;
    node->delay = record->delay;
    node->moveFrames = record->moveFrames;
    return node;
}

/* Starts the fly-in (preset 0) or the swing-and-fade-out (preset 1) motion of an arc item. */
// FUN_003DF220
void fclCombineArcStartItemMotion(FclPanelNode *node, s32 value, s32 preset,
                            s32 itemId, s32 direction, s32 delay)
{
    if (node == NULL) {
        K_Assert("fclCombineList.c", 0xb1b);
    }
    if ((node->flags & FCL_PANEL_FLAG_SETTLED) == 0) {
        return;
    }
    switch (preset) {
    case 0: {
        f32 radians;
        f32 x;
        f32 y;

        node->current_x = 320;
        node->startX = 320;
        node->current_y = 504;
        node->startY = 504;
        node->alpha = 0;
        node->startAlpha = 0;
        node->endAlpha = 255;
        node->endAngle = direction;
        node->startAngle = direction;
        node->angle = direction;
        node->moveFrames = 10;
        radians = gDegToRad * (f32)node->endAngle;
        x = 464.0f * cosf(radians);
        y = 464.0f * sinf(radians);
        node->endX = (s16)(320.0f + x);
        node->endY = (s16)(504.0f - y);
        break;
    }
    case 1: {
        f32 radians;
        f32 x;
        f32 y;

        node->startX = node->current_x;
        node->startY = node->current_y;
        node->startAlpha = node->alpha;
        node->endAlpha = 0;
        node->startAngle = node->angle;
        node->endAngle = direction;
        node->moveFrames = 10;
        radians = gDegToRad * (f32)node->endAngle;
        x = 464.0f * cosf(radians);
        y = 464.0f * sinf(radians);
        node->endX = (s16)(320.0f + x);
        node->endY = (s16)(504.0f - y);
        node->flags |= FCL_PANEL_FLAG_ARC;
        break;
    }
    }
    node->panelId = itemId;
    node->delay = delay;
    node->value = value;
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= ~4;
}

// HARVESTED 3D-42FF





















/* Per-frame step of a panel/arc node: counts the start delay down, then moves position, angle and alpha towards the end
 * values. */
// FUN_003DF4A0
u32 fclPanelStreamStepNode(void* context, void* nodeArg)
{
    NmNode * link = nodeArg;
    FclPanelNode *node = fclAnimationPayload(link);
    switch (node->phase) {
    case FCL_PANEL_PHASE_DELAY:
        if (--node->delay <= 0) {
            node->delay = 0;
            if ((node->flags & FCL_PANEL_FLAG_ARC) != 0) {
                node->phase = FCL_PANEL_PHASE_ARC_START;
            } else {
                node->phase = FCL_PANEL_PHASE_LINEAR_START;
            }
        }
        break;
    case FCL_PANEL_PHASE_LINEAR_START:
        node->phase = FCL_PANEL_PHASE_LINEAR;
        node->elapsed = 0;
        /* fall through */
    case FCL_PANEL_PHASE_LINEAR: {
        s16 start;
        f32 step;
        f32 displacement;

        node->elapsed++;
        start = node->startX;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->moveFrames);
        displacement = (f32)(node->endX - start);
        node->current_x = (s16)((f32)start + displacement * step);
        start = node->startY;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->moveFrames);
        displacement = (f32)(node->endY - start);
        node->current_y = (s16)((f32)start + displacement * step);
        start = node->startAngle;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->moveFrames);
        displacement = (f32)(node->endAngle - start);
        node->angle = (s16)((f32)start + displacement * step);
        node->alpha = node->startAlpha + (node->elapsed * (node->endAlpha - node->startAlpha)) / node->moveFrames;
        if (node->elapsed >= node->moveFrames) {
            node->current_x = node->endX;
            node->current_y = node->endY;
            node->angle = node->endAngle;
            node->alpha = node->endAlpha;
            node->elapsed = 0;
            node->phase = FCL_PANEL_PHASE_DONE;
            node->flags |= FCL_PANEL_FLAG_SETTLED;
        }
        break;
    }
    case FCL_PANEL_PHASE_ARC_START:
        node->phase = FCL_PANEL_PHASE_ARC;
        node->elapsed = 0;
        /* fall through */
    case FCL_PANEL_PHASE_ARC: {
        s16 start;
        s16 angle;
        f32 step;
        f32 displacement;
        f32 radians;
        f32 x;
        f32 y;

        node->elapsed++;
        start = node->startAngle;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->moveFrames);
        displacement = (f32)(node->endAngle - start);
        node->angle = (s16)((f32)start + displacement * step);
        angle = node->angle;
        radians = gDegToRad * (f32)angle;
        x = 464.0f * cosf(radians);
        y = 464.0f * sinf(radians);
        node->current_x = (s16)(x + 320.0f);
        node->current_y = (s16)(504.0f - y);
        node->alpha = node->startAlpha + (node->elapsed * (node->endAlpha - node->startAlpha)) / node->moveFrames;
        if (node->elapsed >= node->moveFrames) {
            node->current_x = node->endX;
            node->current_y = node->endY;
            node->angle = node->endAngle;
            node->alpha = node->endAlpha;
            node->elapsed = 0;
            node->phase = FCL_PANEL_PHASE_DONE;
            node->flags |= FCL_PANEL_FLAG_SETTLED;
        }
        break;
    }
    case FCL_PANEL_PHASE_NEW:
    case FCL_PANEL_PHASE_DONE:
        break;
    }
    return 0;
}

// FUN_003DFAC0
FclPanelNode *fclCombineArcGetSelected(FclCombineArc *context)
{
    NmNode *entry = context->owner->list.cursor;
    FclShopListMeta *meta = entry->obj;
    FclPanelNode **animation = meta->data;

    return *animation;
}

static inline void fclCombineDrawNativeSprite(s32 x, s32 y, s32 angle, s16 alpha,
                                              s32 sprite, s32 style, s32 originX, s32 originY)
{
    u8 opacity = alpha;
    f32 depth = 0.0f;
    f32 rotation = angle;
    f32 nativeScale = 1.0f;
    fclDrawPackSpriteEx(x, y, depth, opacity, sprite, style, originX, originY, rotation, nativeScale, nativeScale);
}

/* Draws one item of the radial menu (plate, icon, and the card when highlighted). */
// FUN_003DFAE0
void fclCombineArcDrawItem(FclCombineArc *context, FclPanelNode *node)
{
    f32 scale = 1.0f;
    s32 source;
    s32 x;
    s32 y;
    s32 selected;
    s16 alpha;
    s32 angle;

    selected = 0;
    source = node->panelId;
    /* This animation stores the owning menu node in its value word. */
    if (context->owner->list.cursor == (NmNode *)node->value) {
        selected = 1;
        scale = 1.48f;
    }
    x = node->current_x;
    y = node->current_y;
    alpha = node->alpha;
    angle = -(node->angle - 90);
    if (selected != 0) {
        fclCombineDrawNativeSprite(x, y, angle, alpha, 2, selected, 0x26, 0);
        if ((node->flags & FCL_PANEL_FLAG_ARC) == 0) {
            f32 radians;
            f32 offsetX;
            f32 offsetY;
            f32 rotatedX;
            f32 rotatedY;

            if (source == (FCL_MENU_TALK + 1)) {
                offsetX = 36.0f - 68.0f * scale;
                offsetY = -2.0f - scale;
            } else {
                offsetX = -34.0f * scale;
                offsetY = 42.0f - 41.0f * scale;
            }
            radians = gDegToRad * (f32)-angle;
            rotatedX = offsetX * cosf(radians) + offsetY * sinf(radians);
            rotatedY = -offsetX * sinf(radians) + offsetY * cosf(radians);
            {
                f32 depth = 0.0f;
                fclDrawPackSpriteEx((s32)(x + rotatedX), (s32)(y + rotatedY), depth, alpha,
                             4, (source - 1) * 2, 0, 0, angle, scale, scale);
            }
        }
        fclCombineDrawNativeSprite(x, y, angle, alpha, 6, (source - 1) * 2, 0x32, -0x60);
        if (source != (FCL_MENU_TALK + 1) && source != (FCL_MENU_EXIT + 1)) {
            fclCombineDrawNativeSprite(x, y, angle, alpha, 7, 0, 0x32, -0x71);
        }
    } else {
        s32 style;
        fclCombineDrawNativeSprite(x, y, angle, alpha, 2, selected, 0x26, 0);
        style = (source - 1) * 2;
        fclCombineDrawNativeSprite(x, y, angle, alpha, 3, style + selected, 0x22, 0);
        fclCombineDrawNativeSprite(x, y, angle, alpha, selected + 5, style, 0x1d, -0x4f);
    }
}

// FUN_003DFEB0
FclPanelStream* fclPanelStreamCreate(void* owner)
{
    NmContext* task;
    FclPanelStream* stream;

    task = nmListAllocContext(8, 0, 0, fclPanelStreamStepNode);
    stream = task->work;
    stream->list = task;
    stream->work = owner;
    return stream;
}

// FUN_003DFF00
void fclPanelStreamDestroy(FclPanelStream* stream)
{
    if (stream != 0) {
        nmListDestroyContext(stream->list);
    }
}

// FUN_003DFF30
u32 fclPanelStreamIsSettled(FclPanelStream* stream)
{
    NmNode* link;

    for (link = stream->list->list.head; link != 0; link = link->next) {
        if ((fclAnimationPayload(link)->flags & FCL_PANEL_FLAG_SETTLED) == 0) {
            return 0;
        }
    }
    return 1;
}

static inline FclPanelNode* fclResultFindNode(NmContext* list, s32 value)
{
    NmNode* link;

    for (link = list->list.head; link != NULL; link = link->next) {
        FclPanelNode* node = fclAnimationPayload(link);
        if (node->panelId == value) {
            return node;
        }
    }
    return NULL;
}

// FUN_003DFF80
FclPanelNode* fclPanelStreamFind(FclPanelStream* stream, s32 panelId)
{
    return fclResultFindNode(stream->list, panelId);
}

// FUN_003DFFC0
FclPanelNode *fclPanelStreamStartPanel(FclPanelStream *stream, s32 panelId, u32 extraSize)
{
    NmContext *list;
    NmNode *link;
    FclPanelNode *node;

    list = stream->list;
    node = fclResultFindNode(list, panelId);
    if (node == 0) {
        link = nmListAppendNewNode(list, list->list.count + 1,
                                          extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0) {
            node->value_storage = &node->inline_storage;
        }
        node->phase = FCL_PANEL_PHASE_NEW;
        node->flags |= FCL_PANEL_FLAG_SETTLED;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= ~4;
    return node;
}

/* Motion preset of one of the picker's 22 panels. */
// FUN_003E0080
void fclCombineListGetPanelPreset(FclPanelMotion* out, s32 row, s32 column, s32 delay)
{
    FclPanelMotion presets[22][2] = {
        {
            { row, 0, -60, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, delay, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, delay, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, delay, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -60, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 60, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, delay, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, delay, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0, delay, 1 },
            { row, 0, 0, 0, 0, 0, 0, 0, 0xff, 0, delay, 18 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 10 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 4 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 4 },
            { row, 0, 0, 0, 0, 0, 0, 0, 0xff, 0, delay, 8 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { row, 52, -300, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 52, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 4 }
        },
        {
            { row, 52, -300, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { row, 52, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 4 }
        }
    };

    memcpy(out, &presets[row][column], sizeof(*out));
}

/* Starts the enter/exit motion of one picker panel. */
// FUN_003E0260
FclPanelNode* fclCombineListStartPanel(FclPanelStream* stream, s32 panel, s32 phase, s32 delay)
{
    FclPanelMotion result;
    s32 extraSize;
    FclPanelNode* node;
    NmNode* link;

    fclCombineListGetPanelPreset(&result, panel, phase, delay);
    extraSize = result.extraSize;
    node = fclPanelStreamFind(stream, panel);
    if (node == 0) {
        link = nmListAppendNewNode(stream->list, stream->list->list.count + 1,
                            extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0)
            node->value_storage = &node->inline_storage;
        node->phase = FCL_PANEL_PHASE_NEW;
        node->flags |= FCL_PANEL_FLAG_SETTLED;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= ~(u32)FCL_PANEL_FLAG_SETTLED;
    fclPanelStreamApplyRecord(node, &result);
    return node;
}

/* Starts the enter/exit motion of one panel (0-7) of a row menu. */
// FUN_003E0330
FclPanelNode* fclRowMenuStartPanel(FclPanelStream* stream, s32 panel, s32 phase, s32 delay)
{
    FclPanelMotion result;
    FclPanelMotion presets[8][2] = {
        {
            { panel, 0, 0, -32768, 0, 0, 0, 0, -32768, 0xff, delay, 10 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, 0, 0, 0, 0, 0, 0, 0, 0, delay, 1 },
            { panel, 0, 0, 0, 0, 0, 0, 0, 0xff, 0, delay, 4 }
        },
        {
            { panel, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, 0x258, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 14 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10 }
        }
    };
    s32 extraSize;
    FclPanelNode* node;
    NmNode* link;

    memcpy(&result, &presets[panel][phase], sizeof(result));
    extraSize = result.extraSize;
    node = fclPanelStreamFind(stream, panel);
    if (node == 0) {
        link = nmListAppendNewNode(stream->list, stream->list->list.count + 1,
                            extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0)
            node->value_storage = &node->inline_storage;
        node->phase = FCL_PANEL_PHASE_NEW;
        node->flags |= FCL_PANEL_FLAG_SETTLED;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= ~(u32)FCL_PANEL_FLAG_SETTLED;
    fclPanelStreamApplyRecord(node, &result);
    return node;
}

/* Starts the enter/exit motion of one panel (0-3) of the party member list. */
// FUN_003E04E0
FclPanelNode* fclPanelStreamStartShopPartyListPanel(FclPanelStream* stream, s32 panel, s32 phase, u16 delay)
{
    FclPanelMotion result;
    FclPanelMotion presets[4][2] = {
        {
            { panel, 0, 0x190, 0, 0, 0, 0, 0, 0xff, 0xff, delay, 6 },
            { panel, 0, -32768, 0, 0x190, 0, 0, 0, -32768, 0, delay, 10 }
        },
        {
            { panel, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 6 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 4 }
        },
        {
            { panel, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 6 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 4 }
        },
        {
            { panel, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, delay, 6 },
            { panel, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 4 }
        }
    };
    s32 extraSize;
    FclPanelNode* node;
    NmNode* link;

    memcpy(&result, &presets[panel][phase], sizeof(result));
    extraSize = result.extraSize;
    node = fclPanelStreamFind(stream, panel);
    if (node == 0) {
        link = nmListAppendNewNode(stream->list, stream->list->list.count + 1,
                            extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0)
            node->value_storage = &node->inline_storage;
        node->phase = FCL_PANEL_PHASE_NEW;
        node->flags |= FCL_PANEL_FLAG_SETTLED;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= ~(u32)FCL_PANEL_FLAG_SETTLED;
    fclPanelStreamApplyRecord(node, &result);
    return node;
}

// FUN_003E0650
u32 fclPanelStreamUpdate(FclPanelStream* stream)
{
    nmListRemoveCheckedNodes(stream->list);
    return 0;
}

// FUN_003E0680
void fclPanelStreamForEach(FclPanelStream* stream, FclResultCallback callback, void* context)
{
    NmNode* link;

    for (link = stream->list->list.head; link != 0; link = link->next) {
        callback(stream, fclAnimationPayload(link), context);
    }
}




// Exact-size sniper pass retained as NONMATCHING after diff characterization.
// 1065 non-relocation differing words span all 256-byte buckets of the body.
// The residual is diffuse register-bank/control-flow layout drift, not a
// localized type, signedness, addressing-mode, or operand-order mismatch.
// No source-level experiment improved the authoritative normalized_diff (3396).
/* Measured: opt_common_subs off gives nd3327/obj6208 for the draw unit; reset gives nd3362/obj6208. */






/* Reached only through a shop function-pointer table, never by jal, which is why nothing
 * in this file references it. Retail 0x003e8e10 is `daddu $v0, $zero, $zero; jr $ra; nop`. */




















































































/* Measured: opt_loop_invariants on gives fclShopSubtitleNodeDraw nd989/obj1724; reset gives nd995/obj1728. */
#undef fclDrawPackSprite

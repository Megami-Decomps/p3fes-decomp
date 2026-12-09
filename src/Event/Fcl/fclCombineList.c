#include "Kernel/Kwln/kwln.h"
#include "libc.h"
#include "pcId.h"
#include "g_flags.h"
#include "Event/Fcl/fclCombineIds.h"








u32 RpRandom(void);





extern void (*PTR_LAB_007bb900[])();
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
NmNode *FUN_003c4e50(NmContext *ctx, NmList *list);
void* FUN_003c5460();
NmNode* FUN_003c6c50(NmContext* ctx);
void FUN_003c6f50(NmContext* ctx);
void FUN_003c74e0(s32);

NmContext* fclCombineGetContext(void);




/* ABI reorder retained: 003dc2d0 nd574->534, 003dd260 nd911->901, 003dca10 MATCH. */
/* ABI reorder retained: 003dfae0 alias-only nd501->462. */
byte datGetLevel(s16);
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
    task = FUN_003c58f0(0, capacity * 4 + 0x1b0, 0xc, 0x18);
    work = nmContextManager(task)->work;
    work->list = task;
    work->spread = spread;
    work->ingredientCount = capacity;
    work->flags = 0;
    work->values = work->embedded_values;
    memcpy(work->slots, stock, sizeof(work->slots));
    work->panels = fclPanelStreamCreate(work);
    fclCombineListBuildIngredientRows(work);
    fclCombineListPlayPanelGroup(work, 0xb, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 4, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 5, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0xd, FCL_PANEL_ENTER);
    fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 5, FCL_PANEL_ENTER);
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
    FUN_003c5a20(list);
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
        DatPersonaWork **entries = work->values;
        value = entries[index];
    }
    return value != NULL ? value : NULL;
}
static inline s32 fclCombineListGetValue(FclList* work, s32 index)
{
    s32 p;
    K_ASSERT(work != 0, 0x411);
    if (work->ingredientCount <= index) return 0;
    p = (s32)(void *)work->values;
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
/* Computes, per candidate row, the fusion result that picking it as the final ingredient would give. */
// FUN_003DA570
void fclCombineListPreviewResults(FclList *work, const FclNodeData *unused)
{
    FclTaskLink *node = (FclTaskLink *)work->list->list.head;
    s32 mode = work->spread;
    DatPersonaWork *inputs[8];

    memset(inputs, 0, sizeof(inputs));
    memcpy(inputs, work->values, work->pickedCount * sizeof(*inputs));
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
        if (item->data.node_data->persona == work->values[work->pickedCount - 1]) {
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

    if (FUN_003c6270(list) == 3) {
        if ((work->flags & FCL_LIST_CONFIRMED) != 0) {
            return 1;
        }
        fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 5, FCL_PANEL_EXIT);
        return 2;
    }
    if (FUN_003c6ce0(list) != 0 || FUN_003c6d10(list) != 0) {
        sdkSndStartStream(0, 0, 0, 0);
    }
    if (FUN_003c6ca0(list) != 0 || FUN_003c6cc0(list) != 0) {
        sdkSndStartStream(0, 0, 0, 5);
    }
    switch (work->state) {
    case 0:
    case 1:
    case 2:
        break;

    case 3: {
        FclTaskLink *selected;
        fclCombineListPlayPanelGroup(work, 0xb, FCL_PANEL_EXIT);
        selected = (FclTaskLink *)FUN_003c6c50(list);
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
                sdkSndStartStream(0, 0, 0, 8);
            } else {
                s32 used;
                s32 capacity;
                sdkSndStartStream(0, 0, 0, 1);
                FUN_003c4e50(list, &list->list);
                persona = data->persona;
                K_ASSERT(work != NULL, 0x3ff);
                work->values[work->pickedCount] = persona;
                used = ++work->pickedCount;
                capacity = work->ingredientCount;
                if (used >= capacity) {
                    work->state = 4;
                    FUN_003c6f10(list);
                    memcpy(&work->fusion, &data->fusion, sizeof(work->fusion));
                    fclCombineListPlayPanelGroup(work, 4, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 6, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0x17, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0x1c, FCL_PANEL_EXIT);
                } else {
                    if (used + 1 >= capacity) {
                        if ((work->flags & FCL_LIST_PREVIEWED) == 0) {
                            K_ASSERT(used + 1 == capacity, 0x4ab);
                            fclCombineListPreviewResults(work, data);
                        }
                        work->flags |= FCL_LIST_LAST_OPEN;
                        work->flags |= FCL_LIST_PREVIEWED;
                        fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_EXIT);
                        fclCombineListPlayPanelGroup(work, 5, FCL_PANEL_EXIT);
                        fclCombineListPlayPanelGroup(work, 3, FCL_PANEL_ENTER);
                        fclCombineListPlayPanelGroup(work, 6, FCL_PANEL_ENTER);
                    } else if (work->spread == FCL_SPREAD_TRIANGLE && used + 2 == capacity) {
                        fclCombineListSetPartnerMasks(work);
                        fclCombineListPlayPanelGroup(work, 0xd, FCL_PANEL_EXIT);
                    }
                    fclCombineListPlayPanelGroup(work, 0x17, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, 0x19, FCL_PANEL_ENTER);
                }
            }
        } else if (FUN_003c6c80(list) != 0) {
            sdkSndStartStream(0, 0, 0, 2);
            if (work->pickedCount != 0 || work->pickedCount == work->ingredientCount - 1) {
                FUN_003c4df0(work->list, &work->list->list,
                             fclCombineListFindLastMaterialRow(work));
                K_ASSERT(work != NULL, 0x408);
                work->pickedCount--;
                work->values[work->pickedCount] = NULL;
                if ((work->flags & FCL_LIST_LAST_OPEN) != 0) {
                    work->flags &= ~FCL_LIST_LAST_OPEN;
                    fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, 3, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 5, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, 6, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, 0x18, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0x1b, FCL_PANEL_EXIT);
                } else {
                    fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
                    fclCombineListPlayPanelGroup(work, 0x18, FCL_PANEL_EXIT);
                    fclCombineListPlayPanelGroup(work, 0x1b, FCL_PANEL_EXIT);
                }
                if (work->pickedCount < work->ingredientCount - 1) {
                    work->flags &= ~FCL_LIST_PREVIEWED;
                }
                if (work->pickedCount == 0 && work->spread == FCL_SPREAD_TRIANGLE) {
                    FclTaskLink *row;
                    for (row = (FclTaskLink *)work->list->list.head; row != NULL; row = row->next) {
                        row->payload->data.node_data->partnerMask = 0;
                    }
                    fclCombineListPlayPanelGroup(work, 0xd, FCL_PANEL_ENTER);
                }
            } else {
                FUN_003c6f50(list);
                work->state = 2;
                fclCombineListPlayPanelGroup(work, 0, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 1, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 4, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 5, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0xd, FCL_PANEL_EXIT);
            }
        } else if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_TRIANGLE) != 0 ||
                   (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_TRIANGLE) != 0) {
            FclTaskLink *row;
            FclNodeData *data;
            sdkSndStartStream(0, 0, 0, 3);
            row = (FclTaskLink *)list->list.cursor;
            data = row->payload->data.node_data;
            if (data != NULL && data->persona != NULL) {
                work->state = 6;
                FUN_003c6f10(list);
                FUN_003c6ea0(list);
                fclCombineListPlayPanelGroup(work, 4, FCL_PANEL_EXIT);
                if ((work->flags & FCL_LIST_LAST_OPEN) != 0) {
                    fclCombineListPlayPanelGroup(work, 6, FCL_PANEL_EXIT);
                } else {
                    fclCombineListPlayPanelGroup(work, 5, FCL_PANEL_EXIT);
                }
                fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_EXIT);
                fclCombineListPlayPanelGroup(work, 0x1c, FCL_PANEL_EXIT);
                if (work->pickedCount == 0) {
                    fclCombineListPlayPanelGroup(work, 0xd, FCL_PANEL_EXIT);
                }
            }
        }
        break;
    }
    case 4:
        if (fclPanelStreamIsSettled(work->panels) == 0) {
            break;
        }
        fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 5, FCL_PANEL_EXIT);
        fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 9, FCL_PANEL_ENTER);
        work->state = 5;
        fclCombineConfirmInit(work, &work->selection);
        /* fall through */
    case 5:
        switch (fclCombineConfirmUpdate(&work->selection)) {
        case 1:
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 9, FCL_PANEL_EXIT);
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
                    K_ASSERT(work->values[i] != NULL, 0x504);
                    selectedIds[i] = work->values[i]->id;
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
            FUN_003c6f10(list);
            FUN_003c6f50(list);
            work->state = 2;
            work->flags |= FCL_LIST_CONFIRMED;
            break;
        case 2:
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 5, FCL_PANEL_ENTER);
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 9, FCL_PANEL_EXIT);
            work->state = 3;
            K_ASSERT(work != NULL, 0x408);
            work->pickedCount--;
            work->values[work->pickedCount] = NULL;
            FUN_003c6ee0(list);
            fclCombineListPlayPanelGroup(work, 4, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 6, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0x1c, FCL_PANEL_ENTER);
            break;
        }
        break;
    case 6:
        if ((FUN_003c6d80(list) & 5) != 0) {
            break;
        }
        work->state = 7;
        fclCombineListShowDetail(work);
        fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 5, FCL_PANEL_EXIT);
        fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 8, FCL_PANEL_ENTER);
        /* fall through */
    case 7:
        if (fclCombineListPollDetailClose(work) != 0) {
            sdkSndStartStream(0, 0, 0, 4);
            work->state = 3;
            FUN_003c6ee0(list);
            fclCombineListPlayPanelGroup(work, 4, FCL_PANEL_ENTER);
            if ((work->flags & FCL_LIST_LAST_OPEN) != 0) {
                fclCombineListPlayPanelGroup(work, 6, FCL_PANEL_ENTER);
            } else {
                fclCombineListPlayPanelGroup(work, 5, FCL_PANEL_ENTER);
            }
            fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0x1c, FCL_PANEL_ENTER);
            if (work->pickedCount == 0) {
                fclCombineListPlayPanelGroup(work, 0xd, FCL_PANEL_ENTER);
            }
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 5, FCL_PANEL_ENTER);
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 8, FCL_PANEL_EXIT);
            FUN_003c6ec0(list);
        }
        break;
    }
    return 0;
}

#pragma pop
// FUN_003db580
s32 fclCombineList003db580(FclList* work)
{
    if (work == 0) return 0;
    FUN_003c6380(work->list);
    fclCombineListRefreshDetail(work);
    fclCombineConfirmRefresh(&work->selection);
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
    case 4: {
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
    case 5: {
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
    case 6: {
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
    case 9: {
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
    case 10: {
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
    case 12: {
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
        frFontDrawTextEffect(x + 0x197, y + 0x33, 0.0f, alpha | 0xffffff00U,
                             6, 1, datPersonaGetGivenName(PC_HERO), 0x10, 0x74);
        fclDrawPackSprite(x + 3, y, 0.0f, alpha, 0x13, 0);
        sprintf(heroLevelText, sFclFusionLevelFormat, (s32)datGetLevel(PC_HERO));
        fclDrawNumber(x + 0x26b, y + 0x35, 0.0f, alpha, 3, heroLevelText, 1);
        return;
    }
    case 13: {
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
    case 14: {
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
    case 15: {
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
    case 16:
    case 17:
    case 18:
    case 19: {
        if ((work->flags & FCL_LIST_DRAW_FRONT) != 0) {
            return;
        }
        fclDrawPackSprite(x, y, 1.0f, (s16)frameAlpha, 0x0d, mode - 0x10);
        return;
    }
    case 20: {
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
        frFontDrawTextEffect(x + 0x8a, y + 0x35, 0.0f, (u8)cardAlpha | 0xffffff00U,
                             6, 3, gDatPersonaNames[nameId].text, 0x10, 0x6e);
        fclDrawPackSprite(x, y, 0.0f, cardAlpha, 0x14, 0);
        sprintf(firstLevelText, sFclFusionLevelFormat, (s32)textData->decimal_value);
        fclDrawNumber(x + 0x157, y + 0x34, 0.0f, cardAlpha, 3, firstLevelText, 1);
        return;
    }
    case 21: {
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
        frFontDrawTextEffect(x + 0x8a, y + 0x4f, 0.0f, (u8)cardAlpha | 0xffffff00U,
                             6, 3, gDatPersonaNames[nameId].text, 0x10, 0x6e);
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
                frFontDrawTextEffect(textX, textY, depth, color, font, 1, gDatPersonaNames[id].text, 0x10, 0x6e);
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
                frFontDrawTextEffect(textX, textY, depth, color, font, 1, gDatPersonaNames[id].text, 0x10, 0x6e);
                fclDrawNumber(x + 0x145, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
            } else {
                f32 dimmed = gUnk_007cadd0 * (f32)alpha;
                u32 color = (u8)(s32)dimmed | 0xffffff00;
                frFontDrawTextEffect(x + 0x76, y + 0x7e, 0.0f, color, (s8)nameFonts[0], 1, gDatPersonaNames[id].text, 0x10, 0x6e);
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
void fclCombineListDrawRecipeRow(s32 x, s32 y, s32 alpha, NmContext *owner, FclTaskLink *link, s32 selected, s32 unavailable)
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
    u32 mutedColor = (u8)(s32)(gUnk_007cadd0 * (f32)alpha) | 0xffffff00;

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
                frFontDrawTextEffect(textX, textY, depth, color, font, 1, name, 0x10, 0x6e);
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
                frFontDrawTextEffect(textX, textY, depth, mutedColor, font, 1, name, 0x10, 0x6e);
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
        frFontDrawTextEffect(x + 0x19c, y + 0x7e, 0.0f, (u8)alpha | 0xffffff00, (s8)nameFonts[selected], 1,
                             gDatPersonaNames[displayId].text, 0x10, 0x6e);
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
            frFontDrawTextEffect(x + 0x19c, y + 0x7e, 0.0f, (u8)alpha | 0xffffff00, (s8)nameFonts[selected], 1,
                                 gDatPersonaNames[id].text, 0x10, 0x6e);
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
// FUN_003DCFB0
void fclCombineList003dcfb0(FclPanelStream *unused, FclDrawResult *result, FclDrawCallbackRecord *record, s32 selected)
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
        if ((record->flags & 2) != 0) {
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
    if ((flags & 1) != 0) {
        highlighted = 1;
    }
    if ((flags & 2) != 0) {
        unavailable = 1;
    }
    alpha = blendedAlpha;
    if (alpha != 0) {
        switch (result->mode) {
        case 11:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) == 0) {
                fclCombineList003dcfb0(stream, result, record, highlighted);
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

        case 2:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x31, 0);
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x3d, 0);
                fclDrawPackSprite(x, y, 0.0f, (byte)alpha, 0x3e, 0);
            }
            break;

        case 3:
            if ((flags & 2) == 0) {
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

        case 7:
            if ((record->work->flags & FCL_LIST_DRAW_FRONT) != 0) {
                fclDrawPackSprite(x - 0x145, y, 0.0f, (byte)alpha, 0x37, 0);
                fclDrawPackSprite(x - 0x145, y, 0.0f, (byte)alpha, 0x38, highlighted);
                fclDrawPackSprite(x - 0x145, y, 0.0f, (byte)alpha, 0x3a, 0);
            } else {
                fclCombineListDrawResult(x - 0x145, y, alpha, record->owner,
                                        record->candidate, highlighted);
            }
            break;

        case 8:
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
        record.flags |= 1;
    }
    if (detail == NULL || ((work->flags & FCL_LIST_LAST_OPEN) != 0 && data->fusion.persona.id == 0) ||
        fclCombineLookupSelection(work, detail) != NULL) {
        record.flags |= 2;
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
    psStatusSetStateON(list->statusPanel, 4);
    psStatusSetStateON(list->statusPanel, 8);
    psStatusSetLabelMode(list->statusPanel, 0);
    psStatusSetPersonaTint(list->statusPanel, -1);
    psStatusSetPreview(list->statusPanel, data->persona, 0);
    return 0;
}

// FUN_003dda80
s32 fclCombineListPollDetailClose(FclList* work)
{
    s32 enabled = 0;

    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) != 0 ||
        (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_CIRCLE) != 0) {
        enabled = 1;
        work->flags &= ~FCL_LIST_DETAIL_OPEN;
        psStatusSetStateON(work->statusPanel, 0x10);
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

    memset(selection, 0, 0xa8);
    selection->flags |= FCL_CONFIRM_ACTIVE;
    selection->state = 0;
    selection->choice_list = list->values;
    result_choice_index = list->ingredientCount;
    selection->result_choice_index = result_choice_index;
    selection->current_choice_index = result_choice_index;
    memcpy(&selection->fusion, &list->fusion, 0x54);
    memcpy(&selection->result_detail, &list->fusion.persona, 0x34);
    for (i = 0; i < 5; i++) {
        selection->result_detail.naturalStats[i] -=
            list->fusion.statGain[i];
    }
    selection->statusPanel = list->statusPanel;
    psStatusSetStateON(selection->statusPanel, 4);
    psStatusSetStateON(selection->statusPanel, 8);
    psStatusSetLabelMode(selection->statusPanel, 2);
    FUN_003c9e30(selection->statusPanel, (s8)(selection->result_choice_index + 1),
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

/* Update of the fusion confirm sub-screen: L1/R1 browse the ingredients and the result, CROSS on the result checks
 * level and ownership, shows the Social Link prompt and asks Yes/No (returns 1 accepted, 2 refused). */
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
    case 2:
        selection->state = 3;
        selection->flags &= ~FCL_CONFIRM_ACTIVE;
        psStatusSetStateON(selection->statusPanel, 0x10);
        if ((selection->flags & FCL_CONFIRM_ACCEPTED) != 0) {
            selection->flags &= ~FCL_CONFIRM_ACCEPTED;
            return 1;
        }
        return 2;
    case 5:
        selection->state = 7;
        break;
    case 6:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            selection->state = 7;
        }
        break;
    case 7:
        if ((selection->fusion.flags & FCL_RESULT_ABOVE_LEVEL) != 0) {
            selection->flags |= FCL_CONFIRM_LEVEL_NOTICE;
            FUN_003c7430(FCL_COMBINE_MSG_LEVEL_TOO_HIGH);
        } else if (fclCombineIsResultOwned(&selection->fusion, selection->choice_list,
                                               selection->result_choice_index) != 0) {
            selection->flags |= FCL_CONFIRM_OWNED_NOTICE;
            FUN_003c7430(FCL_COMBINE_MSG_ALREADY_OWNED);
        } else if ((selection->fusion.flags & 8) != 0) {
            selection->flags |= 0x10;
            FUN_003c7430(FCL_COMBINE_MSG_COMU_NONE);
        } else {
            s32 glyph = fclCombineGetSocialLinkPromptMessage(selection->fusion.persona.id);
            FUN_003c7430(glyph);
            FUN_003c74e0(FCL_COMBINE_MSG_SELECT_YES_NO);
        }
        selection->state = 8;
        /* fall through */
    case 8:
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
            } else if (nmMesWindowCurrentAnimFlag() == 0) {
                selection->state = 2;
                selection->flags |= FCL_CONFIRM_ACCEPTED;
            } else {
                selection->state = 4;
            }
        }
        break;
    case 4:
        allowInput = 1;
        break;
    }
    if (allowInput == 0) {
        return 0;
    }
    {
        u32 pressed = gPads[HPAD_PORT_1].btn[0].justPressed;
        u32 repeated;

        /* Read the repeat mask only if the fresh press has not already selected L1. */
        if ((pressed & HPAD_BTN_L1) != 0 ||
            ((repeated = gPads[HPAD_PORT_1].btn[1].released) & HPAD_BTN_L1) != 0) {
            sdkSndStartStream(0, 0, 0, 5);
            selection->current_choice_index--;
            if (selection->current_choice_index < 0) {
                selection->current_choice_index = selection->result_choice_index;
            }
        } else if ((pressed & HPAD_BTN_R1) != 0 || (repeated & HPAD_BTN_R1) != 0) {
            sdkSndStartStream(0, 0, 0, 5);
            selection->current_choice_index++;
            if (selection->current_choice_index > selection->result_choice_index) {
                selection->current_choice_index = 0;
            }
        } else if ((pressed & HPAD_BTN_CROSS) != 0 || (repeated & HPAD_BTN_CROSS) != 0) {
            sdkSndStartStream(0, 0, 0, 1);
            if (selection->current_choice_index != selection->result_choice_index) {
                selection->current_choice_index = selection->result_choice_index;
            } else {
                selection->state = 5;
            }
        } else if ((pressed & HPAD_BTN_CIRCLE) != 0 || (repeated & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(0, 0, 0, 2);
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
    FUN_003c9e70(ui, (s8)selection->current_choice_index);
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
    task = FUN_003c58f0(0, capacity * 4 + 0x1b0, 0xc, 0x18);
    work = nmContextManager(task)->work;
    work->list = task;
    work->spread = spread;
    work->ingredientCount = capacity;
    work->flags = 0;
    work->values = work->embedded_values;
    memcpy(work->slots, stock, sizeof(work->slots));
    work->panels = fclPanelStreamCreate(work);
    fclCombineListBuildRecipeRows(work);
    fclCombineListPlayPanelGroup(work, 0xb, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 7, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 8, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 9, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0xa, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_ENTER);
    fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
    fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 6, FCL_PANEL_ENTER);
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

    if (FUN_003c6270(task) == 3) {
        if ((work->flags & FCL_LIST_CONFIRMED) != 0) return 1;
        fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 6, FCL_PANEL_EXIT);
        return 2;
    }
    if (FUN_003c6ce0(task) != 0 || FUN_003c6d10(task) != 0)
        sdkSndStartStream(0, 0, 0, 0);
    if (FUN_003c6ca0(task) != 0 || FUN_003c6cc0(task) != 0)
        sdkSndStartStream(0, 0, 0, 5);

    switch (work->state) {
    case 2:
        break;

    case 3:
        fclCombineListPlayPanelGroup(work, 0xb, FCL_PANEL_EXIT);
        selection = (FclResourceNode*)FUN_003c6c50(task);
        if (selection != 0) {
            resource_data = selection->meta->data;
            if ((resource_data->mode_flags & 1) != 0) {
                sdkSndStartStream(0, 0, 0, 8);
                break;
            }
            sdkSndStartStream(0, 0, 0, 1);
            work->state = 4;
            FUN_003c6f10(task);
            memcpy(&work->fusion, resource_data->input, sizeof(work->fusion));
            fclCombineListCopyRecipeIngredients(work);
            fclCombineBuildResult(&work->fusion, work->spread,
                         work->values);
            fclCombineListPlayPanelGroup(work, 7, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 8, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 9, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0xa, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_EXIT);
        } else if (FUN_003c6c80(task) != 0) {
            sdkSndStartStream(0, 0, 0, 2);
            FUN_003c6f50(task);
            work->state = 2;
            fclCombineListPlayPanelGroup(work, 7, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 8, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 9, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0xa, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_EXIT);
            fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_EXIT);
        }
        break;

    case 4:
        if (fclPanelStreamIsSettled(work->panels) != 0) {
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 6, FCL_PANEL_EXIT);
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 9, FCL_PANEL_ENTER);
            work->state = 5;
            fclCombineConfirmInit(work, &work->selection);
        } else {
            break;
        }
    case 5:
        selection_state = fclCombineConfirmUpdate(&work->selection);
        switch (selection_state) {
        case 1:
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 9, FCL_PANEL_EXIT);
            if (fclCombineRollAccident(2) != 0) {
                memset(selected_values, 0, sizeof(selected_values));
                for (i = 0; i < work->ingredientCount; i++) {
                    K_ASSERT(work->values[i] != 0, 0x9c4);
                    selected_values[i] = work->values[i]->id;
                }
                if (fclCombineMakeAccidentPersona(&validated_input, &work->fusion, selected_values) != 0) {
                    work->flags |= FCL_LIST_ACCIDENT;
                    memcpy(&work->fusion, &validated_input, sizeof(work->fusion));
                }
            }
            fclCombineRollHeartItem(&work->fusion.persona);
            FUN_003c6f10(task);
            FUN_003c6f50(task);
            work->state = 2;
            work->flags |= FCL_LIST_CONFIRMED;
            break;

        case 2:
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 6, FCL_PANEL_ENTER);
            fclCombinePlayScreenPanel(FUN_003c5460(fclCombineGetContext()), 9, FCL_PANEL_EXIT);
            work->state = 3;
            K_ASSERT(work != 0, 0x408);
            work->pickedCount--;
            work->values[work->pickedCount] = 0;
            FUN_003c6ee0(task);
            fclCombineListPlayPanelGroup(work, 0xb, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 7, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 8, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 9, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0xa, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0xc, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0xf, FCL_PANEL_ENTER);
            fclCombineListPlayPanelGroup(work, 0x16, FCL_PANEL_ENTER);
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
        work->values[i] = *value;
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
FclCombineArc* fclCombineList003decd0(NmContext *owner)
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
void fclCombineList003ded40(FclCombineArc* proxy)
{
    if (proxy != 0) nmListDestroyContext(proxy->list);
}

// FUN_003ded70
void fclCombineList003ded70(FclCombineArc* proxy)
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
    selected = FUN_003dfac0(arc);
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
FclPanelNode* fclCombineList003dee80(FclCombineArc* context, s32 value, s32 preset,
                                          s32 source_value, s32 direction, s32 duration)
{
    FclPanelNode* payload;

    payload = fclCombineList003df090(context, 0);
    fclCombineArcStartItemMotion(payload, value, preset, source_value, direction, duration);
    return payload;
}

// FUN_003DEF10
s32 fclCombineList003def10(u32 value)
{
    if (value > 1) {
        return (value + 1) * 9;
    }
    return 0;
}

// FUN_003def40
s32 fclCombineList003def40(s32 width, s32 count, s32 index)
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
    selected = FUN_003dfac0(arc);
    if (selected == 0)
        return 0;
    while (node != 0) {
        FclPanelNode* payload = fclAnimationPayload(node);
        if ((payload->flags & 4) != 0) {
            s32 direction = selected->angle;

            fclCombineArcStartItemMotion(payload, payload->value, 1, payload->panelId,
                                    direction, 0);
        }
        node = node->next;
    }
    return 1;
}

// FUN_003df010
s32 fclCombineList003df010(FclCombineArc* context)
{
    NmNode* node = context->list->list.head;

    if (FUN_003dfac0(context) == 0) return 1;
    while (node != 0) {
        if ((fclAnimationPayload(node)->flags & 4) == 0) return 0;
        node = node->next;
    }
    return 1;
}

// FUN_003df090
FclPanelNode* fclCombineList003df090(FclCombineArc* context,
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
    payload->flags |= 4;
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
    if ((node->flags & 4) == 0) {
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
        node->flags |= 2;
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
            if ((node->flags & 2) != 0) {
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
            node->flags |= 4;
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
            node->flags |= 4;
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
FclPanelNode *FUN_003dfac0(FclCombineArc *context)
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
        if ((node->flags & 2) == 0) {
            f32 radians;
            f32 offsetX;
            f32 offsetY;
            f32 rotatedX;
            f32 rotatedY;

            if (source == 6) {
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
        if (source != 6 && source != 7) {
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
        if ((fclAnimationPayload(link)->flags & 4) == 0) {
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
        node->flags |= 4;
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
        node->flags |= 4;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= 0xfffffffb;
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
        node->flags |= 4;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= 0xfffffffb;
    fclPanelStreamApplyRecord(node, &result);
    return node;
}

/* Starts the enter/exit motion of one panel (0-3) of the party member list. */
// FUN_003E04E0
FclPanelNode* fclShopPartyListStartPanel(FclPanelStream* stream, s32 panel, s32 phase, u16 delay)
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
        node->flags |= 4;
    }
    node->phase = FCL_PANEL_PHASE_DELAY;
    node->flags &= 0xfffffffb;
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

// FUN_003E0700
void fclShopStart(s32 mode)
{
    u32 arg = (u32)mode;

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 4:
        adminiChangeSeq(7, &arg, 4, 0);
        break;
    default:
        fclShopCreateTasks(mode);
        break;
    }
}

// FUN_003E0780
void fclShopCreateTasks(u32 mode)
{
    FclShopMain* main;
    KwlnTask* task;

    fclShopCreateContext(mode);
    main = FUN_003c5460(gFclShopContext);
    task = kwlnTaskCreate(NULL, fclShopTaskName, 10, fclShopUpdateTask, NULL, NULL);
    main->task = task;
    task = kwlnTaskCreate(task, "fclShopDraw", 0x18b6, fclShopUpdateDrawTask, NULL, NULL);
    kwlnTaskCreate(task, "fclShopDraw2", 0x106f, fclShopUpdateDraw2Task, NULL, NULL);
}

// FUN_003E0830
void* fclShopUpdateTask(KwlnTask *task)
{
    if (fclShopUpdateContext() != 0) {
        return KWLNTASK_STOP;
    }
    return 0;
}

// FUN_003E0870
void* fclShopUpdateDrawTask(KwlnTask *task)
{
    FclShopMain* main = (FclShopMain*)FUN_003c5460(gFclShopContext);

    fclShopDrawContext();
    main->flags |= 0x20;
    fclPanelStreamForEach(main->result, fclShopDrawScreenPanel, 0);
    main->flags &= 0xffffffdf;
    return 0;
}

// FUN_003E08E0
void* fclShopUpdateDraw2Task(KwlnTask *task)
{
    FclShopMain* main = (FclShopMain*)FUN_003c5460(gFclShopContext);

    fclPanelStreamForEach(main->result, fclShopDrawScreenPanel, 0);
    return 0;
}

// FUN_003E0920


u32 FUN_003e0920(void)



{

  return fclShopIsActive();

}

// FUN_003E0940
NmContext *fclShopGetContext(void)
{
    return gFclShopContext;

}

/* measured: default nd 16 -> nd 0 with opt_common_subs off. */
#pragma push
#pragma opt_common_subs off
// FUN_003E0950
void fclShopCreateContext(s32 mode)
{
    FclShopMain* main;

    if (gFclShopContext != 0) {
        return;
    }
    gFclShopContext = FUN_003c5180(fclShopUpdateSequence, 0x9c);
    main = (FclShopMain*)FUN_003c5460(gFclShopContext);
    main->mode = mode;
    main->result = fclPanelStreamCreate(main);
    main->state = 1;
    printf("[%s:%d]", "fclShop.c", 0x1a9);
    printf("SHOP TYPE%d\n", mode);
    H_Dbprt_FmtLog("SHOP TYPE%d\n", mode);
}
#pragma pop
#pragma opt_common_subs reset

/* opt_loop_invariants on hoists the request-slot base, giving retail's base + i*8 + 0x60 order; measured: off nd58 -> on nd0. */
#pragma opt_loop_invariants on
/* Releases a shop's scene, message handles, CDVD requests and panel stream. */
// FUN_003E0A10
void fclShopReleaseResources(NmContext* ctx)
{
    FclShopMain* main;
    s32 i;

    main = (FclShopMain*)FUN_003c5460(ctx);
    if (datGetFlag(0x121f) == 1) {
        datSetFlag(FLG_HIDE_DATE_HUD, 0);
    }
    fclSpritePackDestroy();
    switch (main->mode) {
    case 0:
    case 1:
    case 2:
    case 4:
        MT_Scene_Destroy();
        break;
    case 8:
        nmMesWindowReleaseHandle(8);
        nmMesWindowReleaseHandle(9);
        break;
    }
    FUN_003c77a0();
    if (main->cdvdHandle != 0) {
        H_Cdvd_Destroy(main->cdvdHandle);
        main->cdvdHandle = 0;
    } else {
        for (i = 0; i < 2; i++) {
            if (main->messageFiles[i].handle != 0) {
                H_Cdvd_Destroy(main->messageFiles[i].handle);
                main->messageFiles[i].handle = 0;
                main->messageFiles[i].data = NULL;
            }
        }
    }
    fclPanelStreamDestroy(main->result);
}
#pragma opt_loop_invariants reset



// FUN_003E0B70
void fclShopDestroy(void)
{
    if (gFclShopContext != 0) {
        fclShopReleaseResources(gFclShopContext);
        FUN_003c5220(gFclShopContext);
    }
    gFclShopContext = 0;
}

// FUN_003E0BB0


u32 fclShopIsActive(void)



{

  return gFclShopContext != 0;

}

// FUN_003E0BC0
u32 fclShopUpdateContext(void)
{
    if (FUN_003c5490(gFclShopContext) != 0) {
        fclShopReleaseResources(gFclShopContext);
        FUN_003c5220(gFclShopContext);
        gFclShopContext = 0;
        return 1;
    }
    return 0;
}

/* The sentinel retains the node's current value for that axis. */
#define FCL_KEEP_AXIS (-32768)
#define FCL_SHOP_SLIDE_PAIR \
    {{value, 0, 200, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
     {value, 0, 0, 0, -30, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 4}}

/* 006A6B20: start/end motions for the 18 result slots. The local slot ID and
 * delay vary by command; the rest of each preset comes from the same table. */
#define FCL_SHOP_MOTION_TABLE \
    { \
        {{value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 10}}, \
        {{value, 0, 32, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 5}}, \
        {{value, 0, 300, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 100, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 5}}, \
        {{value, 0, 300, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 100, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 5}}, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        {{value, 1040, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 10}}, \
    }

#define FCL_SHOP_READ_MOTION(ID, SIDE, DELAY, MOTION) \
    FclPanelStream *stream = shop->result; \
    s16 delay = (DELAY); \
    s32 value = (ID); \
    FclShopResultPresets presets = FCL_SHOP_MOTION_TABLE; \
    memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION))

#define FCL_SHOP_APPLY_MOTION(ID, SIDE, DELAY, MOTION) \
    do { \
        FCL_SHOP_READ_MOTION(ID, SIDE, DELAY, MOTION); \
        fclPanelStreamApplyRecord(fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize), &(MOTION)); \
    } while (0)

/* Starts the enter (phase 0) or exit (phase 1) motion of one of the shop screen's 18 panel groups from the 18 x 2
 * preset table. */
// FUN_003E0C20
void fclShopPlayScreenPanel(FclShopMain *shop, u32 panel, u32 phase)
{
    /* Selected records stay live for the node update, independently of the
     * full local preset table in each phase arm. */
    FclPanelMotion motion0Start, motion0End;
    FclPanelMotion motion1Start, motion1End;
    FclPanelMotion motion2Start, motion2End, motion2EndNow;
    FclPanelMotion motion3Start, motion3End, motion3EndNow;
    FclPanelMotion motion4Start, motion4End;
    FclPanelMotion motion5Start, motion5End;
    FclPanelMotion motion6Start, motion6End;
    FclPanelMotion motion7Start, motion7End;
    FclPanelMotion motion8Start, motion8End;
    FclPanelMotion motion9Start, motion9End;
    FclPanelMotion motion10Start, motion10End;
    FclPanelMotion motion11Start, motion11End;
    FclPanelMotion motion12Start, motion12End;
    FclPanelMotion motion13Start, motion13End;
    FclPanelMotion motion14Start, motion14End;
    FclPanelMotion motion15Start, motion15End;
    FclPanelMotion motion16Start, motion16End;
    FclPanelMotion motion17Start, motion17End;

    switch (panel) {
    case 0:
        if (shop->mode == 3) {
            return;
        }
        if (phase == 0) {
            FclPanelNode *node;
            FCL_SHOP_READ_MOTION(0, 0, 0, motion0Start);
            node = fclPanelStreamStartPanel(stream, 0, motion0Start.extraSize);
            nmListUnlinkNode(&stream->list->list, node->link);
            nmListInsertAfter(&stream->list->list, NULL, node->link);
            fclPanelStreamApplyRecord(node, &motion0Start);
            return;
        }
        if (phase == 1) {
            FclPanelNode *node;
            FCL_SHOP_READ_MOTION(0, 1, 0, motion0End);
            node = fclPanelStreamStartPanel(stream, 0, motion0End.extraSize);
            nmListUnlinkNode(&stream->list->list, node->link);
            nmListInsertAfter(&stream->list->list, NULL, node->link);
            fclPanelStreamApplyRecord(node, &motion0End);
            return;
        }
        break;
    case 1:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(1, 0, 0, motion1Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(1, 1, 0, motion1End);
            return;
        }
        break;
    case 2:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(2, 0, 0, motion2Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(2, 1, 30, motion2End);
            return;
        }
        if (phase == 2) {
            FCL_SHOP_APPLY_MOTION(2, 1, 0, motion2EndNow);
            return;
        }
        break;
    case 3:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(3, 0, 0, motion3Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(3, 1, 30, motion3End);
            return;
        }
        if (phase == 2) {
            FCL_SHOP_APPLY_MOTION(3, 1, 0, motion3EndNow);
            return;
        }
        break;
    case 4:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(4, 0, 0, motion4Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(4, 1, 0, motion4End);
            return;
        }
        break;
    case 5:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(5, 0, 0, motion5Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(5, 1, 0, motion5End);
            return;
        }
        break;
    case 6:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(6, 0, 0, motion6Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(6, 1, 0, motion6End);
            return;
        }
        break;
    case 7:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(7, 0, 0, motion7Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(7, 1, 0, motion7End);
            return;
        }
        break;
    case 8:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(8, 0, 0, motion8Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(8, 1, 0, motion8End);
            return;
        }
        break;
    case 9:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(9, 0, 0, motion9Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(9, 1, 0, motion9End);
            return;
        }
        break;
    case 10:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(10, 0, 0, motion10Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(10, 1, 0, motion10End);
            return;
        }
        break;
    case 11:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(11, 0, 0, motion11Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(11, 1, 0, motion11End);
            return;
        }
        break;
    case 12:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(12, 0, 0, motion12Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(12, 1, 0, motion12End);
            return;
        }
        break;
    case 13:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(13, 0, 0, motion13Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(13, 1, 0, motion13End);
            return;
        }
        break;
    case 14:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(14, 0, 0, motion14Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(14, 1, 0, motion14End);
            return;
        }
        break;
    case 15:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(15, 0, 0, motion15Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(15, 1, 0, motion15End);
            return;
        }
        break;
    case 16:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(16, 0, 0, motion16Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(16, 1, 0, motion16End);
            return;
        }
        break;
    case 17:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(17, 0, 0, motion17Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(17, 1, 0, motion17End);
            return;
        }
        if (phase == 3) {
            FclPanelNode *node = fclPanelStreamFind(shop->result, 17);
            ((FclNodeValueStorage *)node->value_storage)->values[0] |= 2;
            return;
        }
        if (phase == 4) {
            FclPanelNode *node = fclPanelStreamFind(shop->result, 17);
            ((FclNodeValueStorage *)node->value_storage)->values[0] &= ~2;
        }
        break;
    }
}




#undef FCL_SHOP_APPLY_MOTION
#undef FCL_SHOP_READ_MOTION
#undef FCL_SHOP_MOTION_TABLE
#undef FCL_SHOP_SLIDE_PAIR
#undef FCL_KEEP_AXIS

/* auto-extern (generated) */
typedef unsigned int ShopU128 __attribute__((mode(TI)));


/* FUSION_EXACT_PROTOS */








































































































/* FUSION_GLOBALS */
u32 LAB_003e7330[];
u32 LAB_003e789c[];
u32 LAB_003e8b7c[];
u32 LAB_003ec618[];


/* Particle `index` of a set, written at every use: FUN_003e5b00 re-forms set + index * 16 at the start of each store group
 * (retail recomputes it after the RpRandom calls; a slot pointer local holds it once with the array offset folded in, 27 edit
 * instructions), FUN_003e6130 takes its loop pointer from it. */
static inline FclParticle *fclParticleAt(FclParticleSet *set, s32 index)
{
    return &set->particle[index];
}

/* Spawns drifting sprite particles into a particle set. */
// FUN_003E5B00
void FUN_003e5b00(FclParticleSet* set, u32 source, char direction, int count, int magnitude)
{
    u32 random;
    s32 index;
    s32 created;
    s32 negativeDirection;

    created = 0;
    index = 0;
    negativeDirection = -direction;
    while (index < 64) {
        if (fclParticleAt(set, index)->timer == 0) {
            fclParticleAt(set, index)->source = source;
            if (source != 0) {
                random = RpRandom();
                fclParticleAt(set, index)->timer = (u16)(((random % 0xffff) * 20) / 0xffff + 30);
            } else {
                random = RpRandom();
                fclParticleAt(set, index)->timer = (u16)(((random % 0xffff) * 10) / 0xffff + 20);
            }
            random = RpRandom();
            fclParticleAt(set, index)->delay = (u8)((magnitude * (random % 0xffff)) / 0xffff);
            if ((set->flags & 2) != 0) {
                fclParticleAt(set, index)->direction =
                    (s8)(negativeDirection + (((RpRandom() % 0xffff) * 5) / 0xffff));
                random = RpRandom();
                fclParticleAt(set, index)->x = (s16)(0x294 - ((random % 0xffff) * 10) / 0xffff);
                random = RpRandom();
                fclParticleAt(set, index)->y = (s16)(((random % 0xffff) * 400) / 0xffff - 100);
            } else {
                fclParticleAt(set, index)->direction =
                    (s8)(direction + (((RpRandom() % 0xffff) * 5) / 0xffff));
                random = RpRandom();
                fclParticleAt(set, index)->x = (s16)(((random % 0xffff) * 10) / 0xffff - 20);
                random = RpRandom();
                fclParticleAt(set, index)->y = (s16)(((random % 0xffff) * 400) / 0xffff - 100);
            }
            fclParticleAt(set, index)->alpha = 0xff;
            fclParticleAt(set, index)->spin = 0;
            random = RpRandom();
            fclParticleAt(set, index)->angle = (s16)(((random % 0xffff) * 360) / 0xffff);
            created++;
            set->count++;
            if (created >= count) {
                return;
            }
        }
        index++;
    }
}

/* Steps and draws one drifting particle sprite of the shop backdrop. */
// FUN_003E5E20
void FUN_003e5e20(FclParticleSet* set, FclParticle* particle)
{
    s16 step;

    if (particle->delay > 0) {
        particle->delay--;
    } else {
        step = (s32)(0.25f * (f32)(particle->spin + particle->direction));
        particle->x += step;
        particle->y += (particle->direction & 1) * 2 + 2;
        particle->spin--;
        if (particle->spin < 1) {
            particle->spin = (s8)((((u32)RpRandom() % 0xffffU) * 10U) / 0xffffU);
        }
        particle->angle = (s16)((f32)particle->angle + (1.0f + (f32)particle->spin / 5.0f));
        if (particle->angle < 0) {
            particle->angle += 0x168;
        }
        if (particle->angle > 0x168) {
            particle->angle -= 0x168;
        }
        if (particle->timer < 0x19) {
            particle->alpha = (u8)((f32)(set->alpha * particle->timer) / 25.0f);
        } else {
            particle->alpha = set->alpha;
        }
        if (particle->alpha != 0) {
            fclDrawPackSpriteEx(particle->x, particle->y, 0.0f, (u8)(0.15f * (f32)particle->alpha),
                         0xf7, 0, 0, 0, (f32)particle->angle, 1.0f, 1.0f);
        }
        particle->timer--;
        if (particle->timer == 0) {
            set->count--;
        }
    }
}

/* Per-frame spawn and update of the shop backdrop's particle layer. */
// FUN_003E6130
void FUN_003e6130(FclParticleDraw* draw)
{
    FclParticleSet* set;
    FclShopMain* context;
    FclParticle* particle;
    u32 random;
    s32 scale;
    u32 expected;
    s32 i;

    context = (FclShopMain*)FUN_003c5460(gFclShopContext);
    set = draw->set;
    expected = 0;
    if (set->interval == 0) {
        random = RpRandom();
        set->interval = (random % 0xffff * 60) / 0xffff + 10;
    }
    set->alpha = draw->alpha;
    set->frame = set->frame + 1;
    if (set->frame >= set->interval) {
        set->frame = 0;
        random = RpRandom();
        set->interval = (random % 0xffff * 60) / 0xffff + 10;
        scale = 5;
        if (set->interval >= 50) {
            random = RpRandom();
            set->spawnDirection = (random % 0xffff * 15) / 0xffff + 15;
        } else {
            random = RpRandom();
            set->spawnDirection = (random % 0xffff * 15) / 0xffff + 10;
        }
        if (set->spawnDirection >= 25) {
            scale = 30;
        }
        FUN_003e5b00(set, 0, set->spawnDirection, (s32)(gUnk_007cadd0 * (f32)scale), 0x28);
        if (set->spawnDirection == 28) {
            FUN_003e5b00(set, 1, (s8)((f32)set->spawnDirection * 0.5f), scale, 0x28);
        } else {
            FUN_003e5b00(set, 1, (s8)((f32)set->spawnDirection * 0.5f),
                         (s32)(0.3f * (f32)scale), 0x28);
        }
    }
    if ((context->flags & 0x20) != 0) {
        expected = 1;
    }
    for (i = 0; i < 0x40; i++) {
        particle = fclParticleAt(set, i);
        if (particle->timer > 0 && particle->source == expected) {
            FUN_003e5e20(set, particle);
        }
    }
}

typedef struct FclShopButtonGroup {
    s32 *sprites;
    s32 count;
} FclShopButtonGroup;

static char sFclShopBackdropNumber[4] = "%d";

/* Draws one panel of the shop screen: backdrop, money, button hints for the shop type, particles. */
// FUN_003E6400
void fclShopDrawScreenPanel(FclPanelStream* unused, void* payload, void* context)
{
    FclParticleDraw * panel = payload;
    FclShopMain *shop = FUN_003c5460(gFclShopContext);
    s32 weaponButtons[3] = { 31, 32, 33 };
    s32 armorButtons[3] = { 31, 32, 33 };
    s32 accessoryButtons[3] = { 35, 36, 37 };
    s32 tradeButtons[2] = { 20, 21 };
    s32 defaultButtons[3] = { 87, 88, 89 };
    s32 alternateButtons[6] = { 30, 31, 109, 110, 32, 33 };
    /* The per-shop counts come with the button lists. */
    FclShopButtonGroup buttons[9] = {
        { NULL, 3 }, { NULL, 3 }, { NULL, 3 }, { NULL, 2 }, { NULL, 3 },
        { NULL, 3 }, { NULL, 3 }, { NULL, 3 }, { NULL, 6 }
    };
    s32 x;
    s32 y;
    s32 alpha;

    buttons[0].sprites = weaponButtons;
    buttons[1].sprites = armorButtons;
    buttons[2].sprites = accessoryButtons;
    buttons[3].sprites = tradeButtons;
    buttons[4].sprites = defaultButtons;
    buttons[5].sprites = defaultButtons;
    buttons[6].sprites = defaultButtons;
    buttons[7].sprites = defaultButtons;
    buttons[8].sprites = alternateButtons;
    x = panel->x;
    y = panel->y;
    alpha = panel->alpha;
    switch (panel->mode) {
    case 0:
        if ((shop->flags & 0x20) == 0) {
            FclShopMain *owner = FUN_003c5460(gFclShopContext);
            if (owner->mode != 8) {
                fclDrawPackSpriteEx(x, y, 100.0f, (u8)(s16)alpha, 2, 0, 0, 0, 0.0f, 5.0f, 3.5f);
            } else {
                f32 zoom = 2.5f;
                fclDrawPackSpriteEx(x, y, 100.0f, (u8)(s16)alpha, 0x9c, 0, 0, 0, 0.0f, zoom, zoom);
            }
        }
        break;
    case 1:
        if ((shop->flags & 0x20) == 0) {
            fclDrawPackSprite(x, y, 0.0f, (u8)alpha, 0xa6, 0);
        }
        break;
    case 2:
        if ((shop->flags & 0x20) != 0) {
            s64 opacity = (s16)alpha;
            char money[32];
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x6f, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x70, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x71, 0);
            sprintf(money, sFclShopBackdropNumber, FUN_003eed50());
            fclDrawNumber(x + 0x24f, y + 0x19, 0.0f, (u8)opacity, 3, money, 9);
        }
        break;
    case 3:
        if ((shop->flags & 0x20) != 0) {
            s64 opacity = (s16)alpha;
            char money[32];
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x72, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x73, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x74, 0);
            fclDrawPackSprite(x, y - 1, 0.0f, (u8)opacity, 0x70, 0);
            fclDrawPackSprite(x, y - 1, 0.0f, (u8)opacity, 0x71, 0);
            sprintf(money, sFclShopBackdropNumber, FUN_003eed50());
            fclDrawNumber(x + 0x24f, y + 0x18, 0.0f, (u8)opacity, 3, money, 9);
        }
        break;
    case 4:
    case 6:
    case 7:
    case 11:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 5:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            u32 mode = fclShopGetMode();
            switch (mode) {
            case 0:
            case 1:
                fclDrawPackSprite(x + 0x156, y + 0x199, 0.0f, (u8)alpha, sprites[2], 0);
                fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
                fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
                break;
            default:
                fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
                fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
            }
        }
        break;
    case 8:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x192, y + 0x199, 0.0f, (u8)alpha, sprites[2], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 9:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1f2, y + 0x184, 0.0f, (u8)alpha, sprites[2], 0);
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 10:
        if ((shop->flags & 0x20) != 0) {
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, buttons[fclShopGetMode()].sprites[1], 0);
        }
        break;
    case 12:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 13:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[4], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 14:
        if ((shop->flags & 0x20) != 0) {
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, buttons[fclShopGetMode()].sprites[1], 0);
        }
        break;
    case 15:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 16:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[5], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 17:
        FUN_003e6130(panel);
        break;
    }
}
#undef auStack_f0
#undef auStack_d0
#undef apuStack_b0
#undef auStack_60
#undef uStack_48
#undef uStack_44
#undef uStack_40
#undef uStack_38
#undef uStack_34
#undef uStack_30
#undef uStack_2c
#undef uStack_28
#undef uStack_20
#undef uStack_1c
#undef uStack_18
#undef uStack_10
#undef uStack_c
#undef uStack_8

// FUN_003E6D40


u32 fclShopDrawContext(void)



{

  FUN_003c5760(gFclShopContext);

  return 0;

}

// FUN_003E6D70
u32 FUN_003e6d70(void)
{
    FclShopMain* main;

    if (gFclShopContext != 0) {
        main = (FclShopMain*)FUN_003c5460(gFclShopContext);
        if ((main->flags & 4) != 0) {
            return 1;
        }
    }
    return 0;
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

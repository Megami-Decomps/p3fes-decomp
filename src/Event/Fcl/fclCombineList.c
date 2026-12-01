#include "Kernel/Kwln/kwln.h"
#include "libc.h"








u32 RpRandom(void);





extern void (*PTR_LAB_007bb900[])();
/* 006A6B20: two motion presets per shop result slot. */
typedef FclAnimationResultRecord FclShopResultPresets[18][2];

typedef char FclShopResultPresetsSizeCheck[(sizeof(FclShopResultPresets) == 0x3f0) ? 1 : -1];

/* FUSION_PROTOS */



void FUN_003c4710(NmList *list, NmNode *after, NmNode *node);
NmNode *FUN_003c4820(NmList *list, NmNode *node);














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






void FUN_003c45f0(NmContext* ctx);
NmNode *FUN_003c4e50(NmContext *ctx, NmList *list);
void* FUN_003c5460();
NmNode* FUN_003c6c50(NmContext* ctx);
void FUN_003c6f50(NmContext* ctx);
void FUN_003c74e0(s32);

s32 FUN_003d02e0(void);




/* ABI reorder retained: 003dc2d0 nd574->534, 003dd260 nd911->901, 003dca10 MATCH. */
/* ABI reorder retained: 003dfae0 alias-only nd501->462. */
byte datGetLevel(s16);
/* The fusion list has a separate GP format at 007CD798. */
static char sFclFusionLevelFormat[4] = "%d";
static char fclShopTaskName[] = "fclShop";














// FUN_003da0c0
FclList* fclCombineList003da0c0(FclCombineSlot* input, s32 kind, s32 reserved)
{
    NmContext* task;
    s32 capacity;
    FclList* work;

    switch (kind) {
    case 0:
        capacity = 2;
        break;
    case 1:
        capacity = 3;
        break;
    default:
        K_ASSERT(0, 0x3b8);
        break;
    }
    task = FUN_003c58f0(0, capacity * 4 + 0x1b0, 0xc, 0x18);
    work = nmContextManager(task)->work;
    work->list = task;
    work->mode = kind;
    work->capacity = capacity;
    work->flags = 0;
    work->values = work->embedded_values;
    memcpy(work->slots, input, sizeof(work->slots));
    work->result = FUN_003dfeb0(work);
    FUN_003d9cc0(work);
    FUN_003d8850(work, 0xb, 0);
    FUN_003d8850(work, 0, 0);
    FUN_003d8850(work, 1, 0);
    FUN_003d8850(work, 4, 0);
    FUN_003d8850(work, 5, 0);
    FUN_003d8850(work, 0xc, 0);
    FUN_003d8850(work, 0xf, 0);
    FUN_003d8850(work, 0x16, 0);
    FUN_003d8850(work, 0xd, 0);
    FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 5, 0);
    return work;
}

// Reuse the first-loop node register as the second-loop counter to match retail's
// saved-register coloring; this preserves the pointer traversal in a separate scan local.
// FUN_003da2a0
void fclCombineList003da2a0(FclList* work)
{
    FclNodeData* data;
    FclTaskLink* node;
    s32 scanned;
    s32 i;

    i = 0;
    node = (FclTaskLink *)work->list->list.head;
    while (node != 0) {
        data = node->payload->data.node_data;
        if (data->selection_detail != 0 &&
            data->selection_detail == fclCombineList003da3e0(work, 0))
            break;
        node = node->next;
        i++;
    }
    data->record = 0;
    {
        FclTaskLink* scan;

        scanned = 0;
        scan = (FclTaskLink *)work->list->list.head;
        while (scan != 0) {
            data = scan->payload->data.node_data;
            if (data->selection_detail != 0 && scanned != i)
                data->record = (FclNodeData*)FUN_003d8370(work->slots, i, scanned);
            else
                data->record = 0;
            scanned = scanned + 1;
            scan = scan->next;
        }
    }
}

// FUN_003da3a0
void fclCombineList003da3a0(FclList* work)
{
    NmContext* list;
    list = work->list;
    FUN_003dff00(work->result);
    FUN_003c5a20(list);
}
// FUN_003da3e0
inline DatPersonaWork *fclCombineList003da3e0(FclList *work, s32 index)
{
    DatPersonaWork *value;
    K_ASSERT(work != NULL, 0x411);
    if (work->capacity <= index) {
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
    if (work->capacity <= index) return 0;
    p = (s32)(void *)work->values;
    p += index << 2;
    p = *(s32 *)p;
    if (p != 0) return p;
    return 0;
}
// FUN_003da470
DatPersonaWork *fclCombineList003da470(FclList *work, DatPersonaWork *value)
{
    s32 i;
    DatPersonaWork *current;

    K_ASSERT(work != 0, 0x438);
    if (value == 0) return 0;
    for (i = 0; i < work->used; i++) {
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
    for (i = 0; i < work->capacity; i++) {
        DatPersonaWork *value = fclCombineList003da3e0(work, i);
        if (value == data->selection_detail) {
            return i;
        }
    }
    return -1;
}

#pragma push
#pragma opt_propagation off
// FUN_003DA570
void fclCombineList003da570(FclList *work, const FclNodeData *unused)
{
    FclTaskLink *node = (FclTaskLink *)work->list->list.head;
    s32 mode = work->mode;
    DatPersonaWork *inputs[8];

    memset(inputs, 0, sizeof(inputs));
    memcpy(inputs, work->values, work->used * sizeof(*inputs));
    for (; node != NULL; node = node->next) {
        FclNodeData *data = node->payload->data.node_data;
        s32 index = fclCombineFindSelection(work, data);
        if (index == -1) {
            inputs[work->used] = data->selection_detail;
            FUN_003d6ae0(&data->fusion, mode, inputs);
            inputs[work->used] = NULL;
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
        if (item->data.node_data->selection_detail == work->values[work->used - 1]) {
            return item->index - 1;
        }
        row = row->next;
    }
    return -1;
}

/* Preserve the invariant selection index in the row scan. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003DA700
s32 fclCombineList003da700(FclList *work)
{
    FclCombineResult transformed;
    u16 selectedIds[12];
    s32 i;
    s32 accidentMode;
    NmContext *list = work->list;

    if (FUN_003c6270(list) == 3) {
        if ((work->flags & 0x10) != 0) {
            return 1;
        }
        FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 5, 1);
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
        FUN_003d8850(work, 0xb, 1);
        selected = (FclTaskLink *)FUN_003c6c50(list);
        if (selected != NULL) {
            FclNodeData *data = selected->payload->data.node_data;
            DatPersonaWork *persona;
            s32 allowed;
            K_ASSERT(work != NULL, 0x465);
            K_ASSERT(data != NULL, 0x466);
            if (data->selection_detail == NULL) {
                allowed = 0;
            } else if (fclCombineList003da470(work, data->selection_detail) != NULL) {
                allowed = 0;
            } else if ((work->flags & 1) != 0 && data->fusion.persona.id == 0) {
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
                persona = data->selection_detail;
                K_ASSERT(work != NULL, 0x3ff);
                work->values[work->used] = persona;
                used = ++work->used;
                capacity = work->capacity;
                if (used >= capacity) {
                    work->state = 4;
                    FUN_003c6f10(list);
                    memcpy(&work->fusion, &data->fusion, sizeof(work->fusion));
                    FUN_003d8850(work, 4, 1);
                    FUN_003d8850(work, 6, 1);
                    FUN_003d8850(work, 0xc, 1);
                    FUN_003d8850(work, 0xf, 1);
                    FUN_003d8850(work, 0x17, 1);
                    FUN_003d8850(work, 0x1c, 1);
                } else {
                    if (used + 1 >= capacity) {
                        if ((work->flags & 8) == 0) {
                            K_ASSERT(used + 1 == capacity, 0x4ab);
                            fclCombineList003da570(work, data);
                        }
                        work->flags |= 1;
                        work->flags |= 8;
                        FUN_003d8850(work, 1, 1);
                        FUN_003d8850(work, 5, 1);
                        FUN_003d8850(work, 3, 0);
                        FUN_003d8850(work, 6, 0);
                    } else if (work->mode == 1 && used + 2 == capacity) {
                        fclCombineList003da2a0(work);
                        FUN_003d8850(work, 0xd, 1);
                    }
                    FUN_003d8850(work, 0x17, 1);
                    FUN_003d8850(work, 0x16, 0);
                    FUN_003d8850(work, 0x19, 0);
                }
            }
        } else if (FUN_003c6c80(list) != 0) {
            sdkSndStartStream(0, 0, 0, 2);
            if (work->used != 0 || work->used == work->capacity - 1) {
                FUN_003c4df0(work->list, &work->list->list,
                             fclCombineListFindLastMaterialRow(work));
                K_ASSERT(work != NULL, 0x408);
                work->used--;
                work->values[work->used] = NULL;
                if ((work->flags & 1) != 0) {
                    work->flags &= ~1U;
                    FUN_003d8850(work, 1, 0);
                    FUN_003d8850(work, 3, 1);
                    FUN_003d8850(work, 5, 0);
                    FUN_003d8850(work, 6, 1);
                    FUN_003d8850(work, 0x16, 0);
                    FUN_003d8850(work, 0x18, 1);
                    FUN_003d8850(work, 0x1b, 1);
                } else {
                    FUN_003d8850(work, 0x16, 0);
                    FUN_003d8850(work, 0x18, 1);
                    FUN_003d8850(work, 0x1b, 1);
                }
                if (work->used < work->capacity - 1) {
                    work->flags &= ~8U;
                }
                if (work->used == 0 && work->mode == 1) {
                    FclTaskLink *row;
                    for (row = (FclTaskLink *)work->list->list.head; row != NULL; row = row->next) {
                        row->payload->data.node_data->record = NULL;
                    }
                    FUN_003d8850(work, 0xd, 0);
                }
            } else {
                FUN_003c6f50(list);
                work->state = 2;
                FUN_003d8850(work, 0, 1);
                FUN_003d8850(work, 1, 1);
                FUN_003d8850(work, 4, 1);
                FUN_003d8850(work, 5, 1);
                FUN_003d8850(work, 0xc, 1);
                FUN_003d8850(work, 0xf, 1);
                FUN_003d8850(work, 0x16, 1);
                FUN_003d8850(work, 0xd, 1);
            }
        } else if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_TRIANGLE) != 0 ||
                   (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_TRIANGLE) != 0) {
            FclTaskLink *row;
            FclNodeData *data;
            sdkSndStartStream(0, 0, 0, 3);
            row = (FclTaskLink *)list->list.cursor;
            data = row->payload->data.node_data;
            if (data != NULL && data->selection_detail != NULL) {
                work->state = 6;
                FUN_003c6f10(list);
                FUN_003c6ea0(list);
                FUN_003d8850(work, 4, 1);
                if ((work->flags & 1) != 0) {
                    FUN_003d8850(work, 6, 1);
                } else {
                    FUN_003d8850(work, 5, 1);
                }
                FUN_003d8850(work, 0xc, 1);
                FUN_003d8850(work, 0xf, 1);
                FUN_003d8850(work, 0x16, 1);
                FUN_003d8850(work, 0x1c, 1);
                if (work->used == 0) {
                    FUN_003d8850(work, 0xd, 1);
                }
            }
        }
        break;
    }
    case 4:
        if (FUN_003dff30(work->result) == 0) {
            break;
        }
        FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 5, 1);
        FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 9, 0);
        work->state = 5;
        fclCombineList003ddb90(work, &work->selection);
        /* fall through */
    case 5:
        switch (fclCombineList003ddd20(&work->selection)) {
        case 1:
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 9, 1);
            /* The constructors only admit modes 0 and 1 (003DB0D4-003DB0F8). */
            if (work->mode == 0) {
                accidentMode = 0;
            } else if (work->mode == 1) {
                accidentMode = 1;
            }
            if ((work->fusion.flags & 4) != 0) {
                accidentMode = 2;
            }
            if (FUN_003d6c90(accidentMode) != 0) {
                memset(selectedIds, 0, sizeof(selectedIds));
                for (i = 0; i < work->capacity; i++) {
                    K_ASSERT(work->values[i] != NULL, 0x504);
                    selectedIds[i] = work->values[i]->id;
                }
                if (fclCombineMisc003d7180(accidentMode) != 0) {
                    if (FUN_003d71d0(&transformed, &work->fusion, selectedIds) != 0) {
                        work->flags |= 0x40;
                        work->flags |= 0x80;
                        memcpy(&work->fusion, &transformed, sizeof(work->fusion));
                    }
                } else if (FUN_003d6f80(&transformed, &work->fusion, selectedIds) != 0) {
                    work->flags |= 0x40;
                    memcpy(&work->fusion, &transformed, sizeof(work->fusion));
                }
            }
            FUN_003d72f0(&work->fusion.persona);
            FUN_003c6f10(list);
            FUN_003c6f50(list);
            work->state = 2;
            work->flags |= 0x10;
            break;
        case 2:
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 5, 0);
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 9, 1);
            work->state = 3;
            K_ASSERT(work != NULL, 0x408);
            work->used--;
            work->values[work->used] = NULL;
            FUN_003c6ee0(list);
            FUN_003d8850(work, 4, 0);
            FUN_003d8850(work, 6, 0);
            FUN_003d8850(work, 0xc, 0);
            FUN_003d8850(work, 0xf, 0);
            FUN_003d8850(work, 0x16, 0);
            FUN_003d8850(work, 0x1c, 0);
            break;
        }
        break;
    case 6:
        if ((FUN_003c6d80(list) & 5) != 0) {
            break;
        }
        work->state = 7;
        fclCombineList003dd9e0(work);
        FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 5, 1);
        FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 8, 0);
        /* fall through */
    case 7:
        if (fclCombineList003dda80(work) != 0) {
            sdkSndStartStream(0, 0, 0, 4);
            work->state = 3;
            FUN_003c6ee0(list);
            FUN_003d8850(work, 4, 0);
            if ((work->flags & 1) != 0) {
                FUN_003d8850(work, 6, 0);
            } else {
                FUN_003d8850(work, 5, 0);
            }
            FUN_003d8850(work, 0xc, 0);
            FUN_003d8850(work, 0xf, 0);
            FUN_003d8850(work, 0x16, 0);
            FUN_003d8850(work, 0x1c, 0);
            if (work->used == 0) {
                FUN_003d8850(work, 0xd, 0);
            }
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 5, 0);
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 8, 1);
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
    fclCombineList003ddb00(work);
    fclCombineList003de160(&work->selection);
    return 0;
}

// FUN_003DB5E0
void fclCombineList003db5e0(void* context)
{
    NmContext* owner = context;
    FclTaskLink* node;

    FUN_003e0650(((FclList *)nmContextManager(owner)->work)->result);
    for (node = (FclTaskLink *)owner->list.head; node != 0; node = node->next) {
        FUN_003e0650(node->payload->data.node_data->callback_target);
    }
}


/* Measured: disabling propagation keeps the two Persona table index
 * widths distinct and preserves the scale-step and pad-depth setup. */
#pragma push
#pragma opt_propagation off
// FUN_003DB650
void fclCombineList003db650(FclResultStream* stream, void* payload, void* context)
{
    FclDb650Result* result = payload;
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
    x = result->x;
    y = result->y;
    frameAlpha = result->alpha;
    mode = result->mode;

    switch (mode) {
    case 4: {
        s16 alpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x1a, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x1b, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x1c, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x1d, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x1e, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x1f, 0);
        return;
    }
    case 5: {
        s16 alpha;
        u32 index;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x20, 0);
        for (index = 0; index < owner->list.count; index++) {
            FUN_0040e3c0(x + index * 0x16, y, 0.0f, alpha, 0x21, index * 2);
        }
        return;
    }
    case 6: {
        s16 alpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x32, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x33, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x34, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x35, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x36, 0);
        return;
    }
    case 9: {
        s16 alpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x47, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x48, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x49, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x4a, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x4b, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x4c, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x4d, 0);
        return;
    }
    case 10: {
        s16 alpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x3f, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x40, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x41, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x42, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x43, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x44, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x45, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x46, 0);
        return;
    }
    case 12: {
        s32 alpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        alpha = (s16)frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x0e, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x0f, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x10, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x11, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x12, 0);
        frFontDrawTextEffect(x + 0x197, y + 0x33, 0.0f, alpha | 0xffffff00U,
                             6, 1, func_00177790(1), 0x10, 0x74);
        FUN_0040e3c0(x + 3, y, 0.0f, alpha, 0x13, 0);
        sprintf(heroLevelText, sFclFusionLevelFormat, (s32)datGetLevel(1));
        FUN_0040eb50(x + 0x26b, y + 0x35, 0.0f, alpha, 3, heroLevelText, 1);
        return;
    }
    case 13: {
        s32 rank;
        f32 scale;
        f32 rankValue;
        f32 scaleStep;
        if ((work->flags & 0x10000) == 0) {
            return;
        }
        rank = (u16)FUN_00175410() - 4;
        rankValue = (f32)rank;
        scaleStep = gFloat0p2;
        scale = 1.0f + scaleStep * rankValue;
        FUN_0040e3f0(x + 0x16c + rank * 5, y + 0x88 + rank * 6,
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
        if ((work->flags & 0x10000) == 0) {
            return;
        }
        count = FUN_00175410();
        alpha = (s16)frameAlpha;
        zoom = (0.4f * (255 - alpha)) / 255.0f;
        rank = count - 4;
        rankValue = (f32)rank;
        scaleStep = gFloat0p2;
        scale = 1.0f + scaleStep * rankValue;
        scale += zoom;
        drawX = (f32)(x + 0x16c + rank * 5) - 25.0f * zoom;
        drawY = (f32)(y + 0x88 + rank * 6) - 30.0f * zoom;
        FUN_0040e3f0(drawX, drawY, 0.0f, alpha, 0x2e, 0, 0, 0, 0.0f, scale, scale);
        return;
    }
    case 15: {
        s16 alpha;
        s32 spread;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        spread = work->mode;
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 2.0f, alpha, 0x0b, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x0c, spread);
        return;
    }
    case 16:
    case 17:
    case 18:
    case 19: {
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        FUN_0040e3c0(x, y, 1.0f, (s16)frameAlpha, 0x0d, mode - 0x10);
        return;
    }
    case 20: {
        s16 alpha;
        const FclDb650TextData *textData;
        s32 personaId;
        s16 nameId;
        s32 cardAlpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        textData = result->text_data;
        alpha = frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x15, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x16, 0);
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x17, 0);

        if (textData == NULL) {
            return;
        }
        personaId = textData->glyph_index;
        if (personaId == 0) {
            return;
        }
        nameId = (s16)personaId;
        cardAlpha = (s16)frameAlpha;
        FUN_0040e3c0(x, y, 0.0f, cardAlpha, 0x18,
                     (u8)((gPersonaTable[(u16)personaId].arcana - 1) * 2));
        frFontDrawTextEffect(x + 0x8a, y + 0x35, 0.0f, (u8)cardAlpha | 0xffffff00U,
                             6, 3, gDatPersonaNames[nameId].text, 0x10, 0x6e);
        FUN_0040e3c0(x, y, 0.0f, cardAlpha, 0x14, 0);
        sprintf(firstLevelText, sFclFusionLevelFormat, (s32)textData->decimal_value);
        FUN_0040eb50(x + 0x157, y + 0x34, 0.0f, cardAlpha, 3, firstLevelText, 1);
        return;
    }
    case 21: {
        s16 alpha;
        const FclDb650TextData *textData;
        s32 personaId;
        s16 nameId;
        s32 cardAlpha;
        if ((work->flags & 0x10000) != 0) {
            return;
        }
        textData = result->text_data;
        alpha = frameAlpha;
        FUN_0040e3c0(x, y + 0x1a, 0.0f, alpha, 0x16, 1);
        FUN_0040e3c0(x, y + 0x1a, 0.0f, alpha, 0x17, 0);

        if (textData == NULL) {
            return;
        }
        personaId = textData->glyph_index;
        if (personaId == 0) {
            return;
        }
        nameId = (s16)personaId;
        cardAlpha = (s16)frameAlpha;
        FUN_0040e3c0(x, y + 0x1a, 0.0f, cardAlpha, 0x18,
                     (gPersonaTable[(u16)personaId].arcana - 1) * 2);
        frFontDrawTextEffect(x + 0x8a, y + 0x4f, 0.0f, (u8)cardAlpha | 0xffffff00U,
                             6, 3, gDatPersonaNames[nameId].text, 0x10, 0x6e);
        FUN_0040e3c0(x, y + 0x1a, 0.0f, cardAlpha, 0x14, 0);
        sprintf(secondLevelText, sFclFusionLevelFormat, (s32)textData->decimal_value);
        FUN_0040eb50(x + 0x157, y + 0x4e, 0.0f, cardAlpha, 3, secondLevelText, 1);
        return;
    }
    default:
        return;
    }
}
#pragma pop
#pragma opt_propagation reset

// FUN_003dc210
void fclCombineList003dc210(s32 unused0, s32 unused1, u32 unused2, void* context)
{
    NmContext* owner = context;
    FclList* work = nmContextManager(owner)->work;

    FUN_003e0680(work->result, fclCombineList003db650, owner);
    work->flags |= 0x10000;
    FUN_003c4e70(owner);
    work->flags &= 0xfffeffff;
    work->flags |= 0x10000;
    FUN_003e0680(work->result, fclCombineList003db650, owner);
    work->flags &= 0xfffeffff;
}

// FUN_003DC2D0
void fclCombineList003dc2d0(s32 x, s32 y, s16 alpha, NmContext *owner, FclTaskLink *link,
                           s32 selected, s32 alternate)
{
    s16 nameFonts[2] = {6, 5};
    s16 numberFonts[2] = {3, 4};
    char text[40];
    DatPersonaWork *persona = link->payload->data.node_data->selection_detail;

    if (persona != NULL) {
        s16 id = persona->id;
        s16 arcana = gPersonaTable[id].arcana;
        sprintf(text, sFclFusionLevelFormat, persona->level);
        if (alternate == 0) {
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 spritePair = (arcana - 1) * 2;
                FUN_0040e3c0(x, y, depth, opacity, 0x25, spritePair + selected);
            }
            {
                s32 textX = x + 0x76;
                s32 textY = y + 0x7e;
                f32 depth = 0.0f;
                u32 color = (u8)alpha | 0xffffff00;
                s8 font = nameFonts[selected];
                frFontDrawTextEffect(textX, textY, depth, color, font, 1, gDatPersonaNames[id].text, 0x10, 0x6e);
            }
            FUN_0040eb50(x + 0x145, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
        } else {
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = ((s16)arcana - 1) * 2 + 1;
                FUN_0040e3c0(x, y, depth, opacity, 0x25, sprite);
            }
            if (selected != 0) {
                s32 textX = x + 0x76;
                s32 textY = y + 0x7e;
                f32 depth = 0.0f;
                u32 color = (u8)alpha | 0xffffff00;
                s8 font = nameFonts[selected];
                frFontDrawTextEffect(textX, textY, depth, color, font, 1, gDatPersonaNames[id].text, 0x10, 0x6e);
                FUN_0040eb50(x + 0x145, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
            } else {
                f32 dimmed = gUnk_007cadd0 * (f32)alpha;
                u32 color = (u8)(s32)dimmed | 0xffffff00;
                frFontDrawTextEffect(x + 0x76, y + 0x7e, 0.0f, color, (s8)nameFonts[0], 1, gDatPersonaNames[id].text, 0x10, 0x6e);
                FUN_0040eb50(x + 0x145, y + 0x7f, 0.0f, (u8)dimmed, numberFonts[0], text, 1);
            }
        }
    } else {
        s32 i;
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x26, 0);
        for (i = 0; i < 8; i++) {
            s32 tileX = x + i * 21;
            f32 depth = 0.0f;
            u8 opacity = alpha;
            FUN_0040e3c0(tileX, y, depth, opacity, 0x27, selected);
        }
        for (i = 0; i < 2; i++) {
            s32 tileX = x + i * 21;
            f32 depth = 0.0f;
            u8 opacity = alpha;
            FUN_0040e3c0(tileX, y, depth, opacity, 0x28, selected);
        }
    }
    if (alternate == 0 && selected == 0) {
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x24, (link->id - 1) * 2);
    } else {
        FUN_0040e3c0(x, y, 0.0f, alpha, 0x24, (link->id - 1) * 2 + 1);
    }
}

/* measured: 003DC700 nd 232 -> 0; stage the font and sprite arguments. */
#pragma push
#pragma opt_propagation off
// FUN_003DC700
void fclCombineList003dc700(s32 x, s32 y, s16 alpha, NmContext *owner, FclTaskLink *link, s32 selected, s32 alternate)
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

    for (; i < work->capacity; i++) {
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
                FUN_0040e3c0(x, rowY, depth, opacity, 0x25, sprite);
            }
            {
                s32 textX = x + 0x76;
                s32 textY = rowY + 0x7e;
                f32 depth = 0.0f;
                s8 font = *nameFont;
                const char *name = gDatPersonaNames[personaId].text;
                frFontDrawTextEffect(textX, textY, depth, color, font, 1, name, 0x10, 0x6e);
            }
            FUN_0040eb50(x + 0x145, rowY + 0x7f, 0.0f, alpha, *numberFont, text, 1);
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 sprite = i * 2;
                sprite += selected;
                FUN_0040e3c0(x, rowY, depth, opacity, 0x24, sprite);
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
                FUN_0040e3c0(x, rowY, depth, opacity, 0x25, sprite);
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
                FUN_0040e3c0(x, rowY, depth, opacity, 0x24, sprite);
            }
        }
    }
}
#pragma pop
#pragma opt_propagation reset

// FUN_003dca10
void fclCombineList003dca10(s32 base_x, s32 base_y, s16 alpha, NmContext* owner,
                             FclTaskLink* source_link, s32 selected_style)
{
    FclTextResourceData* resource_data;
    s32 available_count;

    available_count = (s32)(FUN_00175410() & 0xffff);
    resource_data = (FclTextResourceData*)source_link->payload->data.text_node;

    if (((FclList *)nmContextManager(owner)->work)->capacity == 3) {
        s32 i;

        for (i = 0; i < 0xc; i++) {
            if (i < available_count) {
                if ((resource_data->selection_mask & (1 << i)) != 0) {
                    FUN_0040e3c0(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2a, selected_style);
                } else {
                    FUN_0040e3c0(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2b, selected_style);
                }
            } else {
                FUN_0040e3c0(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2d, 0);
            }
        }
    } else {
        s32 i;

        for (i = 0; i < 0xc; i++) {
            if (i < available_count) {
                if ((resource_data->selection_mask & (1 << i)) != 0) {
                    FUN_0040e3c0(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2a, selected_style);
                } else {
                    FUN_0040e3c0(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2b, selected_style);
                }
            } else {
                FUN_0040e3c0(base_x + i * 0x16, base_y, 0.0f, (byte)alpha, 0x2d, 0);
            }
        }
    }
}

/* measured: 003DCC90 nd 535 -> 0; keep depth, byte opacity, and the sprite strip calculation ordered. */
#pragma push
#pragma opt_propagation off
// FUN_003DCC90
void fclCombineList003dcc90(s32 x, s32 y, s16 alpha, NmContext *unused, FclTaskLink *sourceLink, s32 selected)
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
            FUN_0040e3c0(x, y, depth, opacity, 0x39, sprite);
        }
        frFontDrawTextEffect(x + 0x19c, y + 0x7e, 0.0f, (u8)alpha | 0xffffff00, (s8)nameFonts[selected], 1,
                             gDatPersonaNames[displayId].text, 0x10, 0x6e);
        sprintf(text, sFclFusionLevelFormat, result->level);
        FUN_0040eb50(x + 0x260, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
        return;
    }
    if (data->preview.recipe != NULL) {
        const FclCombineRecipe *recipe = data->preview.recipe;
        DatPersonaWork *persona;
        s16 id;
        s16 arcana;
        u32 flags;

        func_00176680(&preview, recipe->resultId);
        persona = &preview;
        id = preview.id;
        arcana = gPersonaTable[id].arcana;
        {
            f32 depth = 0.0f;
            u8 opacity = alpha;
            s32 sprite = (arcana - 1) * 2;
            sprite += selected;
            FUN_0040e3c0(x, y, depth, opacity, 0x39, sprite);
        }
        flags = data->preview.flags;
        if ((flags & 2) != 0 || (flags & 1) == 0) {
            frFontDrawTextEffect(x + 0x19c, y + 0x7e, 0.0f, (u8)alpha | 0xffffff00, (s8)nameFonts[selected], 1,
                                 gDatPersonaNames[id].text, 0x10, 0x6e);
            sprintf(text, sFclFusionLevelFormat, persona->level);
            FUN_0040eb50(x + 0x260, y + 0x7f, 0.0f, alpha, numberFonts[selected], text, 1);
        } else {
            s32 i;
            for (i = 0; i < 8; i++) {
                FUN_0040e3c0(x + 0x122 + i * 0x15, y, 0.0f, alpha, 0x27, selected);
            }
            for (i = 0; i < 2; i++) {
                FUN_0040e3c0(x + 0x122 + i * 0x15, y, 0.0f, alpha, 0x28, selected);
            }
        }
    }
}
#pragma pop
#pragma opt_propagation reset

/* measured: 003DCFB0 nd 357 -> 0; keep the signed alpha snapshot at each draw group. */
#pragma push
#pragma opt_propagation off
// FUN_003DCFB0
void fclCombineList003dcfb0(FclResultStream *unused, FclDrawResult *result, FclDrawCallbackRecord *record, s32 selected)
{
    s32 x = record->x + result->x_offset;
    s32 y = record->y + result->y_offset;
    s16 alpha = record->alpha * result->alpha_scale / 255;
    FclList *work;

    if (selected == 0) {
        alpha = (s16)((f32)alpha * gFloat0p8);
    }
    work = nmContextManager(record->owner)->work;
    if (work->mode >= 2) {
        s16 opacity = alpha;
        FUN_0040e3c0(x, y, 0.0f, opacity, 0x53, 0);
        FUN_0040e3c0(x, y, 0.0f, opacity, 0x51, 0);
        FUN_0040e3c0(x, y, 0.0f, opacity, 0x52, 0);
        return;
    }
    if ((record->work->flags & 1) != 0) {
        if ((record->flags & 2) != 0) {
            s16 opacity = alpha;
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x31, 0);
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x3d, 0);
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x3e, 0);
        } else {
            s16 opacity = alpha;
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x31, 0);
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x3c, 0);
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x2f, 0);
            FUN_0040e3c0(x, y, 0.0f, opacity, 0x3b, 0);
        }
    } else {
        s16 opacity = alpha;
        FUN_0040e3c0(x, y, 0.0f, opacity, 0x31, 0);
        FUN_0040e3c0(x, y, 0.0f, opacity, 0x2f, 0);
        FUN_0040e3c0(x, y, 0.0f, opacity, 0x30, 0);
    }
}
#pragma pop
#pragma opt_propagation reset
/* measured: 003dd260 opt_loop_invariants on makes case 8's preview->ingredients[i] address base-first (16 -> 15 edits). */
#pragma opt_loop_invariants on
// FUN_003dd260 NONMATCHING
void fclCombineList003dd260(FclResultStream* callback_target, void* payload, void* context)
{
    FclDrawResult* result = payload;
    FclDrawCallbackRecord* record = context;
    // Residual: 15 edits (improved from 32; 344/359 exact; cases 0, 1, 2, 3, 7, 11 and all outer saved regs $s0-$s6 match 100%).
    // Typing `s32 yOffset` (matching MATCH sibling FUN_00406ca0, removing the @cse temp on s16 yOffset) and naming `s32 rowY` in
    // each case-8 arm puts selected=$s0, x=$s1, y=$s2, alpha=$s3, yOffset=$s4, rowY=$s5, preview=$s6. Remaining 15 edits: (1) 5
    // edits on alpha widening at [24:26]/[35:38] (retail keeps s16 alpha in $t2 and widens to $s3 at `if (alpha != 0)`; retyping
    // the 4 single-caller draw helpers to `s32 alpha` keeps all 4 MATCH and closes those 5 edits, but turns widened alpha into a
    // high-vreg CSE temp in $s1, 56 edits); (2) 10 edits in case 8 where `i` ($s2) and `list` ($s0) are swapped (retail i=$s0,
    // list=$s2; `list` ignores decl order across 0..9, direct cast, void*, while, and all opt_* knobs).
    s32 rowY;
    s32 yOffset;
    s16 alpha;
    s32 y;
    FclList* list;
    s16 selected;
    s32 i;
    s32 x;
    s16 alternate;
    FclFusionPreview* preview;

    selected = 0;
    alternate = 0;
    x = record->x + result->x_offset;
    yOffset = result->y_offset;
    y = record->y + yOffset;
    alpha = (s16)(((s32)record->alpha * (s32)result->alpha_scale) / 0xff);
    if ((record->flags & 1) != 0) {
        selected = 1;
    }
    if ((record->flags & 2) != 0) {
        alternate = 1;
    }
    if (alpha != 0) {
        switch (result->mode) {
        case 11:
            if ((record->work->flags & 0x10000) == 0) {
                fclCombineList003dcfb0(callback_target, result, record, selected);
            }
            break;

        case 0:
            if ((record->work->flags & 0x10000) != 0) {
                if (alternate == 0) {
                    FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x22, selected);
                } else {
                    FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x23, selected);
                }
                FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x29, 0);
            } else {
                fclCombineList003dc2d0(x, y, alpha, record->owner, record->candidate,
                                        selected, alternate);
            }
            break;

        case 1:
            if ((record->work->flags & 0x10000) != 0) {
                fclCombineList003dca10(x, y, alpha, record->owner,
                                        record->candidate, selected);
            }
            break;

        case 2:
            if ((record->work->flags & 0x10000) != 0) {
                FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x31, 0);
                FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x3d, 0);
                FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x3e, 0);
            }
            break;

        case 3:
            if ((record->flags & 2) == 0) {
                if ((record->work->flags & 0x10000) != 0) {
                    FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x37, 0);
                    FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x38, selected);
                    FUN_0040e3c0(x, y, 0.0f, (byte)alpha, 0x3a, 0);
                } else {
                    fclCombineList003dcc90(x, y, alpha, record->owner,
                                            record->candidate, selected);
                }
            }
            break;

        case 7:
            if ((record->work->flags & 0x10000) != 0) {
                FUN_0040e3c0(x - 0x145, y, 0.0f, (byte)alpha, 0x37, 0);
                FUN_0040e3c0(x - 0x145, y, 0.0f, (byte)alpha, 0x38, selected);
                FUN_0040e3c0(x - 0x145, y, 0.0f, (byte)alpha, 0x3a, 0);
            } else {
                fclCombineList003dcc90(x - 0x145, y, alpha, record->owner,
                                        record->candidate, selected);
            }
            break;

        case 8:
            if (selected) {
                if ((record->work->flags & 0x10000) != 0) {
                    list = nmContextManager(record->owner)->work;
                    preview = &record->candidate->payload->data.node_data->preview;
                    for (i = 0; i < list->capacity; i++) {
                        if (preview->ingredients[i] != 0) {
                            rowY = yOffset + i * 0x18;
                            FUN_0040e3c0(x + 0x128, rowY, 0.0f, (byte)alpha, 0x22, 0);
                            FUN_0040e3c0(x + 0x128, rowY, 0.0f, (byte)alpha, 0x29, 0);
                        } else {
                            rowY = yOffset + i * 0x18;
                            FUN_0040e3c0(x + 0x128, rowY, 0.0f, (byte)alpha, 0x23, 0);
                            FUN_0040e3c0(x + 0x128, rowY, 0.0f, (byte)alpha, 0x29, 0);
                        }
                    }
                } else {
                    fclCombineList003dc700(x + 0x128, yOffset, alpha,
                                            record->owner, record->candidate, 0, 0);
                }
            }
            break;
        }
    }
}
#pragma opt_loop_invariants reset

/* measured: 003DD800 nd 9 -> 0; materialize the selection-array base before the element index. */
static inline DatPersonaWork *fclCombineLookupSelection(FclList *work, DatPersonaWork *persona)
{
    s32 index;
    K_ASSERT(work != NULL, 0x438);
    if (persona == NULL) {
        return NULL;
    }
    for (index = 0; index < work->used; index++) {
        DatPersonaWork *value = fclCombineList003da3e0(work, index);
        if (value == persona) {
            return persona;
        }
    }
    return NULL;
}

#pragma push
#pragma opt_propagation off
// FUN_003DD800
void fclCombineList003dd800(s32 x, s32 y, u32 alpha, void* context, void* node)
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
    detail = data->selection_detail;
    if (candidate == (FclTaskLink *)owner->list.cursor) {
        record.flags |= 1;
    }
    if (detail == NULL || ((work->flags & 1) != 0 && data->fusion.persona.id == 0) ||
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
    FUN_003e0680(data->callback_target, fclCombineList003dd260, &record);
}
#pragma opt_propagation reset
#pragma pop

// FUN_003dd9e0
s32 fclCombineList003dd9e0(FclList* list)
{
    FclNodeData* data;

    data = ((FclTaskLink *)list->list->list.cursor)->payload->data.node_data;
    list->flags |= 0x20;
    FUN_003c9d00(list->ui, 4);
    FUN_003c9d00(list->ui, 8);
    FUN_003c9e00(list->ui, 0);
    fclMesWindowSetUserData(list->ui, -1);
    fclMisc003c9b00(list->ui, data->selection_detail, 0);
    return 0;
}

// FUN_003dda80
s32 fclCombineList003dda80(FclList* work)
{
    s32 enabled = 0;

    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) != 0 ||
        (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_CIRCLE) != 0) {
        enabled = 1;
        work->flags &= ~0x20;
        FUN_003c9d00(work->ui, 0x10);
    }
    return enabled;
}

// FUN_003ddb00
s32 fclCombineList003ddb00(FclList* list)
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
    if ((list->flags & 0x20) == 0) return 0;

    data = ((FclTaskLink *)list->list->list.cursor)->payload->data.node_data;
    fclMisc003c9b00(list->ui, data->selection_detail, 0);
    return 0;
}

/* measured: retail forms both stat addresses base first (nd 4 -> 0, same 396 bytes). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003ddb90
void fclCombineList003ddb90(FclList* list, FclSelection* selection)
{
    s32 result_choice_index;
    s32 i;
    s32 social_link_index;
    s32 bonus_experience;

    memset(selection, 0, 0xa8);
    selection->flags |= 1;
    selection->state = 0;
    selection->choice_list = list->values;
    result_choice_index = list->capacity;
    selection->result_choice_index = result_choice_index;
    selection->current_choice_index = result_choice_index;
    memcpy(&selection->fusion, &list->fusion, 0x54);
    memcpy(&selection->result_detail, &list->fusion.persona, 0x34);
    for (i = 0; i < 5; i++) {
        selection->result_detail.naturalStats[i] -=
            list->fusion.statGain[i];
    }
    selection->ui = list->ui;
    FUN_003c9d00(selection->ui, 4);
    FUN_003c9d00(selection->ui, 8);
    FUN_003c9e00(selection->ui, 2);
    FUN_003c9e30(selection->ui, (s8)(selection->result_choice_index + 1),
                  (s8)selection->current_choice_index);
    fclMisc003c9b00(selection->ui, &selection->result_detail, &selection->fusion);
    social_link_index = func_0016deb0(gPersonaTable[selection->result_detail.id].arcana);
    if (FUN_0016dba0(social_link_index) != 0) {
        bonus_experience = FUN_003d58c0(social_link_index, selection->result_detail.level);
        selection->bonus_experience = bonus_experience;
        selection->fusion.bonusExperience = bonus_experience;
    }
}
#pragma pop

// FUN_003DDD20
s32 fclCombineList003ddd20(FclSelection *selection)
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
        selection->flags &= ~1;
        FUN_003c9d00(selection->ui, 0x10);
        if ((selection->flags & 2) != 0) {
            selection->flags &= ~2;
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
        if ((selection->fusion.flags & 2) != 0) {
            selection->flags |= 4;
            FUN_003c7430(3);
        } else if (fclCombineMisc003d8230(&selection->fusion, selection->choice_list,
                                               selection->result_choice_index) != 0) {
            selection->flags |= 8;
            FUN_003c7430(4);
        } else if ((selection->fusion.flags & 8) != 0) {
            selection->flags |= 0x10;
            FUN_003c7430(2);
        } else {
            s32 glyph = FUN_003d5dc0(selection->fusion.persona.id);
            FUN_003c7430(glyph);
            FUN_003c74e0(0);
        }
        selection->state = 8;
        /* fall through */
    case 8:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            if ((selection->fusion.flags & 0x10) != 0) {
                selection->flags &= ~0x10;
                selection->state = 4;
            } else if ((selection->flags & 4) != 0) {
                selection->flags &= ~4;
                selection->state = 4;
            } else if ((selection->flags & 8) != 0) {
                selection->flags &= ~8;
                selection->state = 4;
            } else if (nmMesWindowCurrentAnimFlag() == 0) {
                selection->state = 2;
                selection->flags |= 2;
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

// FUN_003de160
s32 fclCombineList003de160(FclSelection* selection)
{
    KwlnTask* ui;
    DatPersonaWork* detail;
    FclCombineResult* fusion;
    u32 flags;
    FclSelectionSnapshot local;
    byte* cleared;
    s32 clear_count;

    ui = selection->ui;
    cleared = local.values;
    clear_count = sizeof(local);
    if (cleared != 0) {
        do {
            *cleared = 0;
            cleared++;
            clear_count--;
        } while (clear_count != 0);
    }
    if ((selection->flags & 1) == 0) return 0;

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
    fclMisc003c9b00(ui, detail, fusion);
    if ((flags & 2) != 0 || (flags & 8) != 0)
        fclMesWindowSetUserData(ui, 0x202020ff);
    else
        fclMesWindowSetUserData(ui, -1);
    return 0;
}

// FUN_003de290
FclList* fclCombineList003de290(FclCombineSlot* input, s32 state, s32 reserved)
{
    NmContext* task;
    FclList* work;
    s32 capacity;

    switch (state) {
    case 2:
        capacity = 4;
        break;
    case 3:
        capacity = 5;
        break;
    case 4:
        capacity = 6;
        break;
    default:
        K_Assert((const char *)"fclCombineList.c", 0x966);
        break;
    }
    task = FUN_003c58f0(0, capacity * 4 + 0x1b0, 0xc, 0x18);
    work = nmContextManager(task)->work;
    work->list = task;
    work->mode = state;
    work->capacity = capacity;
    work->flags = 0;
    work->values = work->embedded_values;
    memcpy(work->slots, input, sizeof(work->slots));
    work->result = FUN_003dfeb0(work);
    FUN_003d9ea0(work);
    FUN_003d8850(work, 0xb, 0);
    FUN_003d8850(work, 7, 0);
    FUN_003d8850(work, 8, 0);
    FUN_003d8850(work, 9, 0);
    FUN_003d8850(work, 0xa, 0);
    FUN_003d8850(work, 0xc, 0);
    FUN_003d8850(work, 0xf, 0);
    FUN_003d8850(work, 0x16, 0);
    FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 6, 0);
    return work;
}

// FUN_003de470
s32 fclCombineList003de470(FclList* work)
{
    s32 selection_state;
    s32 i;
    FclCombineResult validated_input;
    s16 selected_values[0xc];
    FclResourceNode* selection;
    FclResourceData* resource_data;
    NmContext* task = work->list;

    if (FUN_003c6270(task) == 3) {
        if ((work->flags & 0x10) != 0) return 1;
        FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 6, 1);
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
        FUN_003d8850(work, 0xb, 1);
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
            fclCombineList003deb20(work);
            FUN_003d6ae0(&work->fusion, work->mode,
                         work->values);
            FUN_003d8850(work, 7, 1);
            FUN_003d8850(work, 8, 1);
            FUN_003d8850(work, 9, 1);
            FUN_003d8850(work, 0xa, 1);
            FUN_003d8850(work, 0xc, 1);
            FUN_003d8850(work, 0xf, 1);
            FUN_003d8850(work, 0x16, 1);
        } else if (FUN_003c6c80(task) != 0) {
            sdkSndStartStream(0, 0, 0, 2);
            FUN_003c6f50(task);
            work->state = 2;
            FUN_003d8850(work, 7, 1);
            FUN_003d8850(work, 8, 1);
            FUN_003d8850(work, 9, 1);
            FUN_003d8850(work, 0xa, 1);
            FUN_003d8850(work, 0xc, 1);
            FUN_003d8850(work, 0xf, 1);
            FUN_003d8850(work, 0x16, 1);
        }
        break;

    case 4:
        if (FUN_003dff30(work->result) != 0) {
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 6, 1);
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 9, 0);
            work->state = 5;
            fclCombineList003ddb90(work, &work->selection);
        } else {
            break;
        }
    case 5:
        selection_state = fclCombineList003ddd20(&work->selection);
        switch (selection_state) {
        case 1:
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 9, 1);
            if (FUN_003d6c90(2) != 0) {
                memset(selected_values, 0, sizeof(selected_values));
                for (i = 0; i < work->capacity; i++) {
                    K_ASSERT(work->values[i] != 0, 0x9c4);
                    selected_values[i] = work->values[i]->id;
                }
                if (FUN_003d6f80(&validated_input, &work->fusion, selected_values) != 0) {
                    work->flags |= 0x40;
                    memcpy(&work->fusion, &validated_input, sizeof(work->fusion));
                }
            }
            FUN_003d72f0(&work->fusion.persona);
            FUN_003c6f10(task);
            FUN_003c6f50(task);
            work->state = 2;
            work->flags |= 0x10;
            break;

        case 2:
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 6, 0);
            FUN_003d06d0(FUN_003c5460(FUN_003d02e0()), 9, 1);
            work->state = 3;
            K_ASSERT(work != 0, 0x408);
            work->used--;
            work->values[work->used] = 0;
            FUN_003c6ee0(task);
            FUN_003d8850(work, 0xb, 0);
            FUN_003d8850(work, 7, 0);
            FUN_003d8850(work, 8, 0);
            FUN_003d8850(work, 9, 0);
            FUN_003d8850(work, 0xa, 0);
            FUN_003d8850(work, 0xc, 0);
            FUN_003d8850(work, 0xf, 0);
            FUN_003d8850(work, 0x16, 0);
        }
        break;
    }
    return 0;
}

// FUN_003deb20
void fclCombineList003deb20(FclList* work)
{
    FclResourceData* data = ((FclResourceNode *)work->list->list.cursor)->meta->data;
    s32 i;
    s32 used;

    for (used = 0, i = 0; i < work->capacity; used++, i++) {
        /* Retail forms the source slot address base first (E.5). */
        DatPersonaWork** value = &data->selection_values[i];
        work->values[i] = *value;
    }
    work->used = used;
}

// FUN_003deb80
void fclCombineList003deb80(s32 unused0, s32 unused1, u32 unused2, void* context)
{
    NmContext* owner = context;
    FclList* work = nmContextManager(owner)->work;

    FUN_003e0680(work->result, fclCombineList003db650, owner);
    work->flags |= 0x10000;
    FUN_003c4e70(owner);
    work->flags &= 0xfffeffff;
}

// FUN_003dec00
void fclCombineList003dec00(s32 arg0, s32 arg1, u32 arg2, void* context, void* nodeArg)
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
    data.callback_arg0 = arg0;
    data.callback_arg1 = arg1;
    data.callback_arg2 = arg2;
    data.work = work;
    data.resource_data = resource_data;
    data.owner = owner;
    data.node = node;
    FUN_003e0680(resource_data->callback_target, fclCombineList003dd260, &data);
}

// FUN_003decd0
FclNodeListContext* fclCombineList003decd0(NmContext *owner)
{
    NmContext* created;
    FclNodeListContext* proxy;

    K_ASSERT(owner != 0, 0xa3e);
    created = FUN_003c44d0(0x14, 0, 0, FUN_003df4a0);
    proxy = created->work;
    proxy->list = created;
    proxy->owner = owner;
    return proxy;
}

// FUN_003ded40
void fclCombineList003ded40(FclNodeListContext* proxy)
{
    if (proxy != 0) FUN_003c45f0(proxy->list);
}

// FUN_003ded70
void fclCombineList003ded70(FclNodeListContext* proxy)
{
    FUN_003c4e70(proxy->list);
}

/* The list allocator puts each node's work immediately after the NmNode.
 * Animation result lists allocate FclAnimationNode work there, not NmObject. */
static inline FclAnimationNode *fclAnimationPayload(NmNode *link)
{
    return link->obj;
}

// FUN_003deda0
void fclCombineList003deda0(FclNodeListContext* context)
{
    NmContext* list;
    NmNode* primary_node;
    NmNode* secondary_node;
    FclAnimationNode* payload;
    FclAnimationNode* selected;

    if (context == 0) return;
    list = context->list;
    selected = FUN_003dfac0(context);
    if (selected == 0) return;

    primary_node = list->list.head;
    while (primary_node != 0) {
        if (primary_node == selected->link) break;
        payload = fclAnimationPayload(primary_node);
        FUN_003dfae0(context, payload);
        primary_node = primary_node->next;
    }

    secondary_node = list->list.tail;
    while (secondary_node != 0) {
        if (secondary_node == selected->link) break;
        payload = fclAnimationPayload(secondary_node);
        FUN_003dfae0(context, payload);
        secondary_node = secondary_node->prev;
    }

    if (selected->link != 0) {
        payload = fclAnimationPayload(selected->link);
        FUN_003dfae0(context, payload);
    }
}

// FUN_003dee80
FclAnimationNode* fclCombineList003dee80(FclNodeListContext* context, s32 value, s32 preset,
                                          s32 source_value, s32 direction, s32 duration)
{
    FclAnimationNode* payload;

    payload = fclCombineList003df090(context, 0);
    fclCombineList003df220(payload, value, preset, source_value, direction, duration);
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
s32 fclCombineList003def80(FclNodeListContext* context)
{
    NmNode* node;
    FclAnimationNode* selected;
    node = context->list->list.head;
    selected = FUN_003dfac0(context);
    if (selected == 0)
        return 0;
    while (node != 0) {
        FclAnimationNode* payload = fclAnimationPayload(node);
        if ((payload->flags & 4) != 0) {
            s32 direction = selected->current_z;

            fclCombineList003df220(payload, payload->value, 1, payload->source_value,
                                    direction, 0);
        }
        node = node->next;
    }
    return 1;
}

// FUN_003df010
s32 fclCombineList003df010(FclNodeListContext* context)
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
FclAnimationNode* fclCombineList003df090(FclNodeListContext* context,
                                          s32 extraSize)
{
    NmNode* link;
    FclAnimationNode* payload;

    link = FUN_003c4910(context->list, context->list->list.count + 1,
                         extraSize + 0x38);
    payload = fclAnimationPayload(link);
    payload->link = link;
    if (extraSize != 0) payload->value_storage = &payload->inline_storage;
    payload->field_0c = 0;
    payload->flags |= 4;
    return payload;
}

// FUN_003df100
FclAnimationNode* fclCombineList003df100(FclAnimationNode* node,
                                          FclAnimationResultRecord* result)
{
    node->source_value = result->value;
    if (result->field08 == -0x8000) node->target_x = node->current_x;
    else node->current_x = node->target_x = result->field08;
    if (result->field0a == -0x8000) node->target_y = node->current_y;
    else node->current_y = node->target_y = result->field0a;
    if (result->field0c != -0x8000) node->interpolated_x = result->field0c;
    if (result->field0e != -0x8000) node->interpolated_y = result->field0e;
    if (result->field10 == -0x8000) node->target_z = node->current_z;
    else node->current_z = node->target_z = result->field10;
    if (result->field12 != -0x8000) node->requested_z = result->field12;
    if (result->field14 == -0x8000) node->target_w = node->current_w;
    else node->current_w = node->target_w = result->field14;
    if (result->field16 != -0x8000) node->endpoint_w = result->field16;
    node->duration = result->field18;
    node->divisor = result->field1a;
    return node;
}

// FUN_003DF220
void fclCombineList003df220(FclAnimationNode *node, s32 value, s32 preset,
                            s32 source_value, s32 direction, s32 duration)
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
        node->target_x = 320;
        node->current_y = 504;
        node->target_y = 504;
        node->current_w = 0;
        node->target_w = 0;
        node->endpoint_w = 255;
        node->requested_z = direction;
        node->target_z = direction;
        node->current_z = direction;
        node->divisor = 10;
        radians = gDegToRad * (f32)node->requested_z;
        x = 464.0f * cosf(radians);
        y = 464.0f * sinf(radians);
        node->interpolated_x = (s16)(320.0f + x);
        node->interpolated_y = (s16)(504.0f - y);
        break;
    }
    case 1: {
        f32 radians;
        f32 x;
        f32 y;

        node->target_x = node->current_x;
        node->target_y = node->current_y;
        node->target_w = node->current_w;
        node->endpoint_w = 0;
        node->target_z = node->current_z;
        node->requested_z = direction;
        node->divisor = 10;
        radians = gDegToRad * (f32)node->requested_z;
        x = 464.0f * cosf(radians);
        y = 464.0f * sinf(radians);
        node->interpolated_x = (s16)(320.0f + x);
        node->interpolated_y = (s16)(504.0f - y);
        node->flags |= 2;
        break;
    }
    }
    node->source_value = source_value;
    node->duration = duration;
    node->value = value;
    node->field_0c = 1;
    node->flags &= ~4;
}

// HARVESTED 3D-42FF





















// FUN_003DF4A0
u32 FUN_003df4a0(void* context, void* nodeArg)
{
    NmNode * link = nodeArg;
    FclAnimationNode *node = fclAnimationPayload(link);
    switch (node->field_0c) {
    case 1:
        if (--node->duration <= 0) {
            node->duration = 0;
            if ((node->flags & 2) != 0) {
                node->field_0c = 3;
            } else {
                node->field_0c = 2;
            }
        }
        break;
    case 2:
        node->field_0c = 4;
        node->elapsed = 0;
        /* fall through */
    case 4: {
        s16 start;
        f32 step;
        f32 displacement;

        node->elapsed++;
        start = node->target_x;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->divisor);
        displacement = (f32)(node->interpolated_x - start);
        node->current_x = (s16)((f32)start + displacement * step);
        start = node->target_y;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->divisor);
        displacement = (f32)(node->interpolated_y - start);
        node->current_y = (s16)((f32)start + displacement * step);
        start = node->target_z;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->divisor);
        displacement = (f32)(node->requested_z - start);
        node->current_z = (s16)((f32)start + displacement * step);
        node->current_w = node->target_w + (node->elapsed * (node->endpoint_w - node->target_w)) / node->divisor;
        if (node->elapsed >= node->divisor) {
            node->current_x = node->interpolated_x;
            node->current_y = node->interpolated_y;
            node->current_z = node->requested_z;
            node->current_w = node->endpoint_w;
            node->elapsed = 0;
            node->field_0c = 6;
            node->flags |= 4;
        }
        break;
    }
    case 3:
        node->field_0c = 5;
        node->elapsed = 0;
        /* fall through */
    case 5: {
        s16 start;
        s16 angle;
        f32 step;
        f32 displacement;
        f32 radians;
        f32 x;
        f32 y;

        node->elapsed++;
        start = node->target_z;
        step = sinf(gHalfPi * (f32)node->elapsed / (f32)node->divisor);
        displacement = (f32)(node->requested_z - start);
        node->current_z = (s16)((f32)start + displacement * step);
        angle = node->current_z;
        radians = gDegToRad * (f32)angle;
        x = 464.0f * cosf(radians);
        y = 464.0f * sinf(radians);
        node->current_x = (s16)(x + 320.0f);
        node->current_y = (s16)(504.0f - y);
        node->current_w = node->target_w + (node->elapsed * (node->endpoint_w - node->target_w)) / node->divisor;
        if (node->elapsed >= node->divisor) {
            node->current_x = node->interpolated_x;
            node->current_y = node->interpolated_y;
            node->current_z = node->requested_z;
            node->current_w = node->endpoint_w;
            node->elapsed = 0;
            node->field_0c = 6;
            node->flags |= 4;
        }
        break;
    }
    case 0:
    case 6:
        break;
    }
    return 0;
}

// FUN_003DFAC0
FclAnimationNode *FUN_003dfac0(FclNodeListContext *context)
{
    NmNode *entry = context->owner->list.cursor;
    FclShopListMeta *meta = entry->obj;
    FclAnimationNode **animation = meta->data;

    return *animation;
}

static inline void fclCombineDrawNativeSprite(s32 x, s32 y, s32 angle, s16 alpha,
                                              s32 sprite, s32 style, s32 originX, s32 originY)
{
    u8 opacity = alpha;
    f32 depth = 0.0f;
    f32 rotation = angle;
    f32 nativeScale = 1.0f;
    FUN_0040e3f0(x, y, depth, opacity, sprite, style, originX, originY, rotation, nativeScale, nativeScale);
}

// FUN_003DFAE0
void FUN_003dfae0(FclNodeListContext *context, FclAnimationNode *node)
{
    f32 scale = 1.0f;
    s32 source;
    s32 x;
    s32 y;
    s32 selected;
    s16 alpha;
    s32 angle;

    selected = 0;
    source = node->source_value;
    /* This animation stores the owning menu node in its value word. */
    if (context->owner->list.cursor == (NmNode *)node->value) {
        selected = 1;
        scale = 1.48f;
    }
    x = node->current_x;
    y = node->current_y;
    alpha = node->current_w;
    angle = -(node->current_z - 90);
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
                FUN_0040e3f0((s32)(x + rotatedX), (s32)(y + rotatedY), depth, alpha,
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
FclResultStream* FUN_003dfeb0(void* work)
{
    NmContext* task;
    FclResultStream* stream;

    task = FUN_003c44d0(8, 0, 0, FUN_003df4a0);
    stream = task->work;
    stream->list = task;
    stream->work = work;
    return stream;
}

// FUN_003DFF00
void FUN_003dff00(FclResultStream* stream)
{
    if (stream != 0) {
        FUN_003c45f0(stream->list);
    }
}

// FUN_003DFF30
u32 FUN_003dff30(FclResultStream* stream)
{
    NmNode* link;

    for (link = stream->list->list.head; link != 0; link = link->next) {
        if ((fclAnimationPayload(link)->flags & 4) == 0) {
            return 0;
        }
    }
    return 1;
}

static inline FclAnimationNode* fclResultFindNode(NmContext* list, s32 value)
{
    NmNode* link;

    for (link = list->list.head; link != NULL; link = link->next) {
        FclAnimationNode* node = fclAnimationPayload(link);
        if (node->source_value == value) {
            return node;
        }
    }
    return NULL;
}

// FUN_003DFF80
FclAnimationNode* FUN_003dff80(FclResultStream* stream, s32 value)
{
    return fclResultFindNode(stream->list, value);
}

// FUN_003DFFC0
FclAnimationNode *FUN_003dffc0(FclResultStream *stream, s32 value, u32 extraSize)
{
    NmContext *list;
    NmNode *link;
    FclAnimationNode *node;

    list = stream->list;
    node = fclResultFindNode(list, value);
    if (node == 0) {
        link = FUN_003c4910(list, list->list.count + 1,
                                          extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0) {
            node->value_storage = &node->inline_storage;
        }
        node->field_0c = 0;
        node->flags |= 4;
    }
    node->field_0c = 1;
    node->flags &= ~4;
    return node;
}

// FUN_003E0080
void FUN_003e0080(FclAnimationResultRecord* out, s32 row, s32 column, s32 flags)
{
    FclAnimationResultRecord presets[22][2] = {
        {
            { row, 0, -60, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, flags, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, flags, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, flags, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -60, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 60, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, flags, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, flags, 8 },
            { row, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0, flags, 1 },
            { row, 0, 0, 0, 0, 0, 0, 0, 0xff, 0, flags, 18 }
        },
        {
            { row, 0, 0x12c, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, flags, 10 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 4 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, flags, 4 },
            { row, 0, 0, 0, 0, 0, 0, 0, 0xff, 0, flags, 8 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 52, -300, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 52, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 4 }
        },
        {
            { row, 52, -300, 0, 0, 0, 0, 0, 0, 0xff, flags, 14 },
            { row, 52, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 4 }
        }
    };

    memcpy(out, &presets[row][column], sizeof(*out));
}

// FUN_003E0260
FclAnimationNode* FUN_003e0260(FclResultStream* stream, s32 row, s32 column, s32 flags)
{
    FclAnimationResultRecord result;
    s32 extraSize;
    FclAnimationNode* node;
    NmNode* link;

    FUN_003e0080(&result, row, column, flags);
    extraSize = result.extraSize;
    node = FUN_003dff80(stream, row);
    if (node == 0) {
        link = FUN_003c4910(stream->list, stream->list->list.count + 1,
                            extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0)
            node->value_storage = &node->inline_storage;
        node->field_0c = 0;
        node->flags |= 4;
    }
    node->field_0c = 1;
    node->flags &= 0xfffffffb;
    fclCombineList003df100(node, &result);
    return node;
}

// FUN_003E0330
FclAnimationNode* FUN_003e0330(FclResultStream* stream, s32 row, s32 column, s32 duration)
{
    FclAnimationResultRecord result;
    FclAnimationResultRecord presets[8][2] = {
        {
            { row, 0, 0, -32768, 0, 0, 0, 0, -32768, 0xff, duration, 10 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0, duration, 1 },
            { row, 0, 0, 0, 0, 0, 0, 0, 0xff, 0, duration, 4 }
        },
        {
            { row, 0, -300, 0, 0, 0, 0, 0, 0, 0xff, duration, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, duration, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, duration, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        },
        {
            { row, 0, -600, 0, 0, 0, 0, 0, 0, 0xff, duration, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        },
        {
            { row, 0, 0x258, 0, 0, 0, 0, 0, 0, 0xff, duration, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, duration, 14 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, duration, 10 }
        }
    };
    s32 extraSize;
    FclAnimationNode* node;
    NmNode* link;

    memcpy(&result, &presets[row][column], sizeof(result));
    extraSize = result.extraSize;
    node = FUN_003dff80(stream, row);
    if (node == 0) {
        link = FUN_003c4910(stream->list, stream->list->list.count + 1,
                            extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0)
            node->value_storage = &node->inline_storage;
        node->field_0c = 0;
        node->flags |= 4;
    }
    node->field_0c = 1;
    node->flags &= 0xfffffffb;
    fclCombineList003df100(node, &result);
    return node;
}

// FUN_003E04E0
FclAnimationNode* FUN_003e04e0(FclResultStream* stream, s32 row, s32 column, u16 flags)
{
    FclAnimationResultRecord result;
    FclAnimationResultRecord presets[4][2] = {
        {
            { row, 0, 0x190, 0, 0, 0, 0, 0, 0xff, 0xff, flags, 6 },
            { row, 0, -32768, 0, 0x190, 0, 0, 0, -32768, 0, flags, 10 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, flags, 6 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 4 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, flags, 6 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 4 }
        },
        {
            { row, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, flags, 6 },
            { row, 0, 0, 0, 0, 0, 0, 0, -32768, 0, flags, 4 }
        }
    };
    s32 extraSize;
    FclAnimationNode* node;
    NmNode* link;

    memcpy(&result, &presets[row][column], sizeof(result));
    extraSize = result.extraSize;
    node = FUN_003dff80(stream, row);
    if (node == 0) {
        link = FUN_003c4910(stream->list, stream->list->list.count + 1,
                            extraSize + 0x38);
        node = fclAnimationPayload(link);
        node->link = link;
        if (extraSize != 0)
            node->value_storage = &node->inline_storage;
        node->field_0c = 0;
        node->flags |= 4;
    }
    node->field_0c = 1;
    node->flags &= 0xfffffffb;
    fclCombineList003df100(node, &result);
    return node;
}

// FUN_003E0650
u32 FUN_003e0650(FclResultStream* stream)
{
    FUN_003c4e70(stream->list);
    return 0;
}

// FUN_003E0680
void FUN_003e0680(FclResultStream* stream, FclResultCallback callback, void* context)
{
    NmNode* link;

    for (link = stream->list->list.head; link != 0; link = link->next) {
        callback(stream, fclAnimationPayload(link), context);
    }
}

// FUN_003E0700
void FUN_003e0700(s32 mode)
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
        FUN_003e0780(mode);
        break;
    }
}

// FUN_003E0780
void FUN_003e0780(u32 mode)
{
    FclShopMain* main;
    KwlnTask* task;

    FUN_003e0950(mode);
    main = FUN_003c5460(gFclShopContext);
    task = kwlnTaskCreate(NULL, fclShopTaskName, 10, FUN_003e0830, NULL, NULL);
    main->task = task;
    task = kwlnTaskCreate(task, "fclShopDraw", 0x18b6, fclCombineListUpdateShopDrawTask, NULL, NULL);
    kwlnTaskCreate(task, "fclShopDraw2", 0x106f, fclCombineListUpdateShopDraw2Task, NULL, NULL);
}

// FUN_003E0830
void* FUN_003e0830(KwlnTask *task)
{
    if (FUN_003e0bc0() != 0) {
        return KWLNTASK_STOP;
    }
    return 0;
}

// FUN_003E0870
void* fclCombineListUpdateShopDrawTask(KwlnTask *task)
{
    FclShopMain* main = (FclShopMain*)FUN_003c5460(gFclShopContext);

    FUN_003e6d40();
    main->flags |= 0x20;
    FUN_003e0680(main->result, FUN_003e6400, 0);
    main->flags &= 0xffffffdf;
    return 0;
}

// FUN_003E08E0
void* fclCombineListUpdateShopDraw2Task(KwlnTask *task)
{
    FclShopMain* main = (FclShopMain*)FUN_003c5460(gFclShopContext);

    FUN_003e0680(main->result, FUN_003e6400, 0);
    return 0;
}

// FUN_003E0920


u32 FUN_003e0920(void)



{

  return FUN_003e0bb0();

}

// FUN_003E0940
NmContext *FUN_003e0940(void)
{
    return gFclShopContext;

}

/* measured: default nd 16 -> nd 0 with opt_common_subs off. */
#pragma push
#pragma opt_common_subs off
// FUN_003E0950
void FUN_003e0950(s32 mode)
{
    FclShopMain* main;

    if (gFclShopContext != 0) {
        return;
    }
    gFclShopContext = FUN_003c5180(FUN_003e6e80, 0x9c);
    main = (FclShopMain*)FUN_003c5460(gFclShopContext);
    main->mode = mode;
    main->result = FUN_003dfeb0(main);
    main->state = 1;
    printf("[%s:%d]", "fclShop.c", 0x1a9);
    printf("SHOP TYPE%d\n", mode);
    H_Dbprt_FmtLog("SHOP TYPE%d\n", mode);
}
#pragma pop
#pragma opt_common_subs reset

/* opt_loop_invariants on hoists the request-slot base, giving retail's base + i*8 + 0x60 order; measured: off nd58 -> on nd0. */
#pragma opt_loop_invariants on
// FUN_003E0A10
void FUN_003e0a10(s32 unused0)
{
    FclShopMain* main;
    s32 i;

    main = (FclShopMain*)FUN_003c5460();
    if (datGetFlag(0x121f) == 1) {
        datSetFlag(0x1407, 0);
    }
    FUN_0040e360();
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
            if (main->requests[i].handle != 0) {
                H_Cdvd_Destroy(main->requests[i].handle);
                main->requests[i].handle = 0;
                main->requests[i].data = NULL;
            }
        }
    }
    FUN_003dff00(main->result);
}
#pragma opt_loop_invariants reset



// FUN_003E0B70
void FUN_003e0b70(void)
{
    if (gFclShopContext != 0) {
        FUN_003e0a10((s32)gFclShopContext);
        FUN_003c5220(gFclShopContext);
    }
    gFclShopContext = 0;
}

// FUN_003E0BB0


u32 FUN_003e0bb0(void)



{

  return gFclShopContext != 0;

}

// FUN_003E0BC0
u32 FUN_003e0bc0(void)
{
    if (FUN_003c5490(gFclShopContext) != 0) {
        FUN_003e0a10((s32)gFclShopContext);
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
    FclResultStream *stream = shop->result; \
    s16 delay = (DELAY); \
    s32 value = (ID); \
    FclShopResultPresets presets = FCL_SHOP_MOTION_TABLE; \
    memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION))

#define FCL_SHOP_APPLY_MOTION(ID, SIDE, DELAY, MOTION) \
    do { \
        FCL_SHOP_READ_MOTION(ID, SIDE, DELAY, MOTION); \
        fclCombineList003df100(FUN_003dffc0(stream, (ID), (MOTION).extraSize), &(MOTION)); \
    } while (0)

// FUN_003E0C20
void FUN_003e0c20(FclShopMain *shop, u32 slot, u32 phase)
{
    /* Selected records stay live for the node update, independently of the
     * full local preset table in each phase arm. */
    FclAnimationResultRecord motion0Start, motion0End;
    FclAnimationResultRecord motion1Start, motion1End;
    FclAnimationResultRecord motion2Start, motion2End, motion2EndNow;
    FclAnimationResultRecord motion3Start, motion3End, motion3EndNow;
    FclAnimationResultRecord motion4Start, motion4End;
    FclAnimationResultRecord motion5Start, motion5End;
    FclAnimationResultRecord motion6Start, motion6End;
    FclAnimationResultRecord motion7Start, motion7End;
    FclAnimationResultRecord motion8Start, motion8End;
    FclAnimationResultRecord motion9Start, motion9End;
    FclAnimationResultRecord motion10Start, motion10End;
    FclAnimationResultRecord motion11Start, motion11End;
    FclAnimationResultRecord motion12Start, motion12End;
    FclAnimationResultRecord motion13Start, motion13End;
    FclAnimationResultRecord motion14Start, motion14End;
    FclAnimationResultRecord motion15Start, motion15End;
    FclAnimationResultRecord motion16Start, motion16End;
    FclAnimationResultRecord motion17Start, motion17End;

    switch (slot) {
    case 0:
        if (shop->mode == 3) {
            return;
        }
        if (phase == 0) {
            FclAnimationNode *node;
            FCL_SHOP_READ_MOTION(0, 0, 0, motion0Start);
            node = FUN_003dffc0(stream, 0, motion0Start.extraSize);
            FUN_003c4820(&stream->list->list, node->link);
            FUN_003c4710(&stream->list->list, NULL, node->link);
            fclCombineList003df100(node, &motion0Start);
            return;
        }
        if (phase == 1) {
            FclAnimationNode *node;
            FCL_SHOP_READ_MOTION(0, 1, 0, motion0End);
            node = FUN_003dffc0(stream, 0, motion0End.extraSize);
            FUN_003c4820(&stream->list->list, node->link);
            FUN_003c4710(&stream->list->list, NULL, node->link);
            fclCombineList003df100(node, &motion0End);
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
            FclAnimationNode *node = FUN_003dff80(shop->result, 17);
            ((FclNodeValueStorage *)node->value_storage)->values[0] |= 2;
            return;
        }
        if (phase == 4) {
            FclAnimationNode *node = FUN_003dff80(shop->result, 17);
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
            FUN_0040e3f0(particle->x, particle->y, 0.0f, (u8)(0.15f * (f32)particle->alpha),
                         0xf7, 0, 0, 0, (f32)particle->angle, 1.0f, 1.0f);
        }
        particle->timer--;
        if (particle->timer == 0) {
            set->count--;
        }
    }
}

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

// FUN_003E6400
void FUN_003e6400(FclResultStream* unused, void* payload, void* context)
{
    FclParticleDraw * draw = payload;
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
    x = draw->x;
    y = draw->y;
    alpha = draw->alpha;
    switch (draw->mode) {
    case 0:
        if ((shop->flags & 0x20) == 0) {
            FclShopMain *owner = FUN_003c5460(gFclShopContext);
            if (owner->mode != 8) {
                FUN_0040e3f0(x, y, 100.0f, (u8)(s16)alpha, 2, 0, 0, 0, 0.0f, 5.0f, 3.5f);
            } else {
                f32 zoom = 2.5f;
                FUN_0040e3f0(x, y, 100.0f, (u8)(s16)alpha, 0x9c, 0, 0, 0, 0.0f, zoom, zoom);
            }
        }
        break;
    case 1:
        if ((shop->flags & 0x20) == 0) {
            FUN_0040e3c0(x, y, 0.0f, (u8)alpha, 0xa6, 0);
        }
        break;
    case 2:
        if ((shop->flags & 0x20) != 0) {
            s64 opacity = (s16)alpha;
            char money[32];
            FUN_0040e3c0(x, y, 0.0f, (u8)opacity, 0x6f, 0);
            FUN_0040e3c0(x, y, 0.0f, (u8)opacity, 0x70, 0);
            FUN_0040e3c0(x, y, 0.0f, (u8)opacity, 0x71, 0);
            sprintf(money, sFclShopBackdropNumber, FUN_003eed50());
            FUN_0040eb50(x + 0x24f, y + 0x19, 0.0f, (u8)opacity, 3, money, 9);
        }
        break;
    case 3:
        if ((shop->flags & 0x20) != 0) {
            s64 opacity = (s16)alpha;
            char money[32];
            FUN_0040e3c0(x, y, 0.0f, (u8)opacity, 0x72, 0);
            FUN_0040e3c0(x, y, 0.0f, (u8)opacity, 0x73, 0);
            FUN_0040e3c0(x, y, 0.0f, (u8)opacity, 0x74, 0);
            FUN_0040e3c0(x, y - 1, 0.0f, (u8)opacity, 0x70, 0);
            FUN_0040e3c0(x, y - 1, 0.0f, (u8)opacity, 0x71, 0);
            sprintf(money, sFclShopBackdropNumber, FUN_003eed50());
            FUN_0040eb50(x + 0x24f, y + 0x18, 0.0f, (u8)opacity, 3, money, 9);
        }
        break;
    case 4:
    case 6:
    case 7:
    case 11:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 5:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            u32 mode = FUN_003e6dc0();
            switch (mode) {
            case 0:
            case 1:
                FUN_0040e3c0(x + 0x156, y + 0x199, 0.0f, (u8)alpha, sprites[2], 0);
                FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
                FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
                break;
            default:
                FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
                FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
            }
        }
        break;
    case 8:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x192, y + 0x199, 0.0f, (u8)alpha, sprites[2], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 9:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x1f2, y + 0x184, 0.0f, (u8)alpha, sprites[2], 0);
            FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 10:
        if ((shop->flags & 0x20) != 0) {
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, buttons[FUN_003e6dc0()].sprites[1], 0);
        }
        break;
    case 12:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 13:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[4], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 14:
        if ((shop->flags & 0x20) != 0) {
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, buttons[FUN_003e6dc0()].sprites[1], 0);
        }
        break;
    case 15:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 16:
        if ((shop->flags & 0x20) != 0) {
            s32 *sprites = buttons[FUN_003e6dc0()].sprites;
            FUN_0040e3c0(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[5], 0);
            FUN_0040e3c0(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case 17:
        FUN_003e6130(draw);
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


u32 FUN_003e6d40(void)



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




















































































/* Measured: opt_loop_invariants on gives FUN_003ef2b0 nd989/obj1724; reset gives nd995/obj1728. */
#undef FUN_0040e3c0

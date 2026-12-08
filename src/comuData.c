#include "rw/rwcore.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "comuData.h"
#include "nmCmdList.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#include "Kosaka/k_assert.h"
extern u8 * comuDataGetNextMeetingDayString(u32 arg0, u32 arg1);



typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#endif
/* One 4-byte row per social link: the link type byte comuDataGetLinkType returns, then the resource id comuDataGetLinkResourceId returns. */
typedef struct ComuLinkTypeRow
{
    s8 type;
    u8 unk_01;
    u16 resourceId;
} ComuLinkTypeRow;
extern ComuLinkTypeRow gComuLinkTypeTable[];
extern u8 * PTR_DAT_006a38e8[];
extern u8 * PTR_DAT_007cd6ec;
extern u8 * PTR_s_Susano_o_006a3ca0[];
extern u8 * PTR_s_next_Friday_006a3bf4[];
extern u8 * PTR_s_next_Monday_006a3be4[];
extern u8 * PTR_s_next_Saturday_006a3bf8[];
extern u8 * PTR_s_next_Sunday_006a3be0[];
extern u8 * PTR_s_next_Thursday_006a3bf0[];
extern u8 * PTR_s_next_Tuesday_006a3be8[];
extern u8 * PTR_s_next_Wednesday_006a3bec[];
extern u8 * PTR_s_tomorrow_006a3bfc[];

static const char* daysStrings[CALENDAR_DAY_MAX] =
{
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

// 006a3ca0 (ultimate social link personas)
static const char* ultSLPersonasStrings[22] = 
{
    "Susano-o", "Surt", "Scathach",
    "Alilat", "Odin", "Kohryu",
    "Cybele", "Thor", "Melchizedek",
    "Arahabaki", "Norn", "Siegfried",
    "Attis", "Thanatos", "Yurlungur",
    "Beelzebub", "Chi You", "Helel",
    "Sandalphon", "Asura", "Messiah",
    "Metatron"
};

// 006a3b40: the five sales pitches of the TV shopping show (ComuDayEvent.pitchIdx 1..5)
static const char* sDayEventPitches[6] = 
{
    "\x81\xd1\x81\xf0\x82\x99\x81\x85\x80\xf7", // slot 0: ten bytes that are not text
    "A perfect gift to capture a woman's heart!",
    "This'll make you much stronger!",
    "Provides excellent protection!",
    "Functional and fashionable!",
    "Guaranteed to make your friends jealous!"
};



/* Region 0x390000-0x3CFFFF recovered prototypes */
const char* comuDataGetWeekdayName(u32 month, u32 day);
const char* comuDataGetDayEventPitch(s32 pitchIdx);

/* Region call-cast macros */
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
void nmListDestroyContext();

const char* ComuData_GetUltSLPersonasString(u32 idx)
{
    idx--;
    K_ASSERT(idx > 0 && idx < ARRAY_SIZE(ultSLPersonasStrings) - 1, 198);

    return ultSLPersonasStrings[idx];
}
// FUN_003C4040
u8 * comuDataGetLinkPairEntry(int secondLink,int firstLink)
{
  u8 **row;

  if (FUN_00172a50((s16)secondLink) == 0) {
    K_Assert("comuData.c", 0x30);
  }
  if (FUN_00172a50((s16)firstLink) == 0) {
    K_Assert("comuData.c", 0x32);
  }
  row = &PTR_DAT_006a38e8[firstLink * 6];
  return row[secondLink];
}

// FUN_003C40F0


s8 comuDataGetLinkType(int socialLink)



{

  return gComuLinkTypeTable[socialLink].type;

}



// FUN_003C4110


u16 comuDataGetLinkResourceId(int socialLink)



{

  return gComuLinkTypeTable[socialLink].resourceId;

}
/* Name ('Sunday' .. 'Saturday') of the weekday of the given calendar date. */
// FUN_003c4130
const char* comuDataGetWeekdayName(u32 month, u32 day)
{
    const char* dayString;
    u32 currentDay;

    currentDay = clndGetDaysSinceStartFromDate(month, day);
    currentDay = clndGetWeekDay(currentDay);

    switch(currentDay)
    {
        case CALENDAR_DAY_SUNDAY:
            dayString = daysStrings[CALENDAR_DAY_SUNDAY];
            break;
        case CALENDAR_DAY_MONDAY:
            dayString = daysStrings[CALENDAR_DAY_MONDAY];
            break;
        case CALENDAR_DAY_TUESDAY:
            dayString = daysStrings[CALENDAR_DAY_TUESDAY];
            break;
        case CALENDAR_DAY_WEDNESDAY:
            dayString = daysStrings[CALENDAR_DAY_WEDNESDAY];
            break;
        case CALENDAR_DAY_THURSDAY:
            dayString = daysStrings[CALENDAR_DAY_THURSDAY];
            break;
        case CALENDAR_DAY_FRIDAY:
            dayString = daysStrings[CALENDAR_DAY_FRIDAY];
            break;
        case CALENDAR_DAY_SATURDAY:
            dayString = daysStrings[CALENDAR_DAY_SATURDAY];
            break;
        default:
            K_ASSERT(false, 136);
            dayString = NULL;
    }

    return dayString;
}
// FUN_003c4210
const char* comuDataGetDayEventPitch(s32 pitchIdx)
{
    K_ASSERT(pitchIdx < 6, 147);

    return sDayEventPitches[pitchIdx];
}
/* Text for the day of a meeting: the 'tomorrow' string when the date is tomorrow, otherwise 'next <weekday>' for that date. */
// FUN_003C4270
u8 * comuDataGetNextMeetingDayString(u32 arg0, u32 arg1)
{
    int targetDay;
    short currentDay;
    u8 *dayString;
    u32 weekday;

    targetDay = clndGetDaysSinceStartFromDate(arg0, arg1);
    currentDay = datGetDaysSinceApr5();
    if (targetDay == currentDay + 1) {
        return PTR_s_tomorrow_006a3bfc[0];
    }
    weekday = clndGetWeekDay(targetDay);
    switch (weekday) {
    case CALENDAR_DAY_SUNDAY:
        dayString = PTR_s_next_Sunday_006a3be0[0];
        break;
    case CALENDAR_DAY_MONDAY:
        dayString = PTR_s_next_Monday_006a3be4[0];
        break;
    case CALENDAR_DAY_TUESDAY:
        dayString = PTR_s_next_Tuesday_006a3be8[0];
        break;
    case CALENDAR_DAY_WEDNESDAY:
        dayString = PTR_s_next_Wednesday_006a3bec[0];
        break;
    case CALENDAR_DAY_THURSDAY:
        dayString = PTR_s_next_Thursday_006a3bf0[0];
        break;
    case CALENDAR_DAY_FRIDAY:
        dayString = PTR_s_next_Friday_006a3bf4[0];
        break;
    case CALENDAR_DAY_SATURDAY:
        dayString = PTR_s_next_Saturday_006a3bf8[0];
        break;
    default:
        K_Assert("comuData.c", 0xba);
        dayString = PTR_s_next_Sunday_006a3be0[0];
    }
    return dayString;
}
// FUN_003C4390


u8 * comuDataGetUltimatePersonaName(int socialLink)
{
  int index;

  index = socialLink - 1;

  if ((0x15 < index) || (index < 0)) {

    K_Assert("comuData.c",0xc6);

  }

  return PTR_s_Susano_o_006a3ca0[index];


}
// FUN_003C43F0


u8 * FUN_003c43f0(void)



{

  return PTR_DAT_007cd6ec;

}

// FUN_003C4400
u32 FUN_003c4400(void* context, void* node)
{
    return 0;
}

// FUN_003C4410
u32 FUN_003c4410(void* context, void* node)
{
    return 0;
}

// FUN_003C4420
u32 FUN_003c4420(void* context, void* node)
{
    return 0;
}





/* Region 0x390000-0x3CFFFF recovered prototypes */

/* Region call-cast macros */

// FUN_003C4430
NmNode* nmListAllocNode(u32 workSize)
{
    u32 size;
    NmNode* node;

    size = workSize + 0x18;
    node = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    if (node == NULL) {
        K_Assert("nmlist.c", 0x60);
    }
    memset(node, 0, size);
    if (workSize != 0) {
        node->obj = node + 1;
    }
    node->allocSize = size;
    return node;
}
/* Allocates an NmContext (list + three node callbacks + a workSize-byte work area). */
// FUN_003C44D0
NmContext* nmListAllocContext(u32 workSize, NmNodeCallback onCreate, NmNodeCallback onDestroy, NmNodeCallback onCheck)
{
    u32 size;
    NmContext* ctx;

    size = workSize + 0x28;
    ctx = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    if (ctx == NULL) {
        K_Assert("nmlist.c", 0x37);
    }
    memset(ctx, 0, size);
    if (workSize != 0) {
        ctx->work = ctx + 1;
    }
    ctx->workSize = workSize;
    if (onCreate != NULL) {
        ctx->onCreate = onCreate;
    } else {
        ctx->onCreate = FUN_003c4400;
    }
    if (onDestroy != NULL) {
        ctx->onDestroy = onDestroy;
    } else {
        ctx->onDestroy = FUN_003c4410;
    }
    if (onCheck != NULL) {
        ctx->onCheck = onCheck;
    } else {
        ctx->onCheck = FUN_003c4420;
    }
    return ctx;
}
// FUN_003C45F0
void nmListDestroyContext(NmContext* ctx)
{
    nmListClear(ctx, &ctx->list);
    if (ctx == NULL) {
        return;
    }
    memset(ctx, 0, ctx->workSize);
    RwFree(ctx);
}
// FUN_003C4650
NmNode* FUN_003c4650(NmContext* ctx, u32 id, u32 workSize)
{
    u32 size;
    NmNode* node;

    size = workSize + 0x18;
    node = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    if (node == NULL) {
        K_Assert("nmlist.c", 0x60);
    }
    memset(node, 0, size);
    if (workSize != 0) {
        node->obj = node + 1;
    }
    node->allocSize = size;
    if (id == 0) {
        node->id = (u32)node;
    } else {
        node->id = id;
    }
    return node;
}
/* Links a node into an NmList after the given node (at the head when after is NULL). */
// FUN_003C4710
void nmListInsertAfter(NmList* list, NmNode* after, NmNode* node)
{
    if (list == NULL) {
        K_Assert("nmlist.c", 0x115);
    }
    list->count++;
    if (node != NULL) {
        node->next = NULL;
        node->prev = NULL;
        if (after == NULL) {
            if (list->head != NULL) {
                node->prev = NULL;
                node->next = list->head;
                list->head->prev = node;
            }
            list->head = node;
            if (list->tail == NULL) {
                list->tail = node;
            }
        } else if (after->next != NULL) {
            node->prev = after;
            node->next = after->next;
            after->next = node;
            node->next->prev = node;
        } else {
            node->prev = after;
            node->next = NULL;
            after->next = node;
            list->tail = node;
        }
        if (list->cursor == NULL) {
            list->cursor = node;
        }
    }
}
/* Unlinks a node from an NmList and returns the node that took its place in the walk. */
// FUN_003C4820
NmNode* nmListUnlinkNode(NmList* list, NmNode* node)
{
    NmNode* result;
    NmNode* next;

    if (list == NULL) {
        K_Assert("nmlist.c", 0x149);
    }
    if (node == NULL) {
        K_Assert("nmlist.c", 0x14a);
    }
    list->count--;
    result = node->prev;
    if (result == NULL) {
        result = node->next;
        if (result == NULL) {
            if (list->head == node) {
                list->tail = NULL;
                list->head = NULL;
            }
            result = NULL;
        } else {
            result->prev = NULL;
            list->head = result;
        }
    } else {
        next = node->next;
        if (next == NULL) {
            result->next = NULL;
            list->tail = result;
        } else {
            result->next = next;
            next->prev = result;
            result = result->next;
        }
    }
    node->prev = NULL;
    node->next = NULL;
    return result;
}
// FUN_003C4910
NmNode* nmListAppendNewNode(NmContext* ctx, u32 id, u32 workSize)
{
    NmNode* node;

    if (ctx == NULL) {
        K_Assert("nmlist.c", 0x17d);
    }
    node = nmListAllocNode(workSize);
    if (id == 0) {
        node->id = (u32)node;
    } else {
        node->id = id;
    }
    if (node == NULL) {
        K_Assert("nmlist.c", 0x180);
    }
    nmListInsertAfter(&ctx->list, ctx->list.tail, node);
    ctx->onCreate(ctx, node);
    return node;
}
// FUN_003C49E0
NmNode* nmListRemoveAndFreeNode(NmContext* ctx, NmList* list, NmNode* node)
{
    NmNode* next;

    next = nmListUnlinkNode(list, node);
    if (node == list->cursor) {
        list->cursor = next;
    }
    ctx->onDestroy(ctx, node);
    if (node != NULL) {
        memset(node, 0, node->allocSize);
        RwFree(node);
    }
    return next;
}

// FUN_003C4A90
void nmListClear(NmContext* ctx, NmList* list)
{
    NmNode* node;
    NmNode* next;

    if (ctx != NULL && list != NULL) {
        node = list->head;
        while (node != NULL) {
            next = node->next;
            ctx->onDestroy(ctx, node);
            if (node != NULL) {
                memset(node, 0, node->allocSize);
                RwFree(node);
            }
            node = next;
        }
        list->count = 0;
        list->cursor = NULL;
        list->tail = NULL;
        list->head = NULL;
    }
}
// FUN_003C4B50
NmNode* nmListFindNodeById(NmContext* ctx, NmList* list, u32 id)
{
    NmNode* node;

    if (ctx == NULL) {
        K_Assert("nmlist.c", 0x1c7);
    }
    if (list == NULL) {
        K_Assert("nmlist.c", 0x1c8);
    }
    for (node = list->head; node != NULL; node = node->next) {
        if (node->id == id) {
            return node;
        }
    }
    return NULL;
}
// FUN_003C4BF0
NmNode* FUN_003c4bf0(NmContext* ctx, NmList* list, s32 key)
{
    NmNode* node;

    if (ctx == NULL || list == NULL) {
        K_Assert("nmlist.c", 0x1f7);
    }
    for (node = list->head; node != NULL; node = node->next) {
        if (node->key == key) {
            return node;
        }
    }
    return NULL;
}
/* Moves the list's cursor one node forward (wraps once from the tail to the head); returns the new cursor node or NULL. */
// FUN_003C4C80
NmNode* FUN_003c4c80(NmContext* ctx, NmList* list)
{
    NmNode* next;
    NmNode* result;

    if (ctx == NULL) {
        result = NULL;
    } else if (list == NULL) {
        result = NULL;
    } else if (list->cursor == NULL) {
        result = NULL;
    } else {
        next = list->cursor->next;
        if (next != NULL) {
            list->cursor = next;
        } else {
            if ((list->flags & 2) == 0) {
                list->cursor = list->head;
            } else {
                return NULL;
            }
        }
        list->flags |= 2;
        result = list->cursor;
    }
    return result;
}
/* Moves the list's cursor one node back (wraps once from the head to the tail). */
// FUN_003C4D20
NmNode* FUN_003c4d20(NmContext* ctx, NmList* list)
{
    NmNode* prev;
    NmNode* result;

    if (ctx == NULL) {
        result = NULL;
    } else if (list == NULL) {
        result = NULL;
    } else if (list->cursor == NULL) {
        result = NULL;
    } else {
        prev = list->cursor->prev;
        if (prev != NULL) {
            list->cursor = prev;
        } else {
            if ((list->flags & 2) == 0) {
                list->cursor = list->tail;
            } else {
                return NULL;
            }
        }
        list->flags |= 2;
        result = list->cursor;
    }
    return result;
}
// FUN_003C4DC0
void FUN_003c4dc0(NmContext* ctx, NmList* list)
{
    if (list != NULL) {
        list->flags &= ~2;
    }
}
// FUN_003C4DE0
u32 FUN_003c4de0(NmContext* ctx, NmList* list, NmNode* cursor)
{
    list->cursor = cursor;
    return 0;
}
// FUN_003C4DF0
NmNode* FUN_003c4df0(NmContext* ctx, NmList* list, s32 index)
{
    NmNode* node;
    s32 position;

    position = 0;
    if (index == -1) {
        return list->tail;
    }
    node = list->head;
    while (node != NULL) {
        if (position == index) {
            list->cursor = node;
            return node;
        }
        node = node->next;
        position++;
    }
    return NULL;
}
// FUN_003C4E50
NmNode* FUN_003c4e50(NmContext* ctx, NmList* list)
{
    return list->cursor = list->head;
}
// FUN_003C4E60
NmNode* FUN_003c4e60(NmContext* ctx, NmList* list)
{
    return list->cursor = list->tail;
}
// FUN_003C4E70
u32 nmListRemoveCheckedNodes(NmContext* ctx)
{
    NmNode* node;
    NmNode* next;

    node = ctx->list.head;
    while (node != NULL) {
        if (ctx->onCheck(ctx, node) != 0) {
            next = nmListUnlinkNode(&ctx->list, node);
            if (node == ctx->list.cursor) {
                ctx->list.cursor = next;
            }
            ctx->onDestroy(ctx, node);
            FUN_003c4f30(node);
            node = next;
        } else {
            node = node->next;
        }
    }
    return 0;
}
// FUN_003C4F30
void FUN_003c4f30(NmNode* node)
{
    if (node != NULL) {
        memset(node, 0, node->allocSize);
        RwFree(node);
    }
}
// FUN_003C4F80
s32 FUN_003c4f80(const char* name)
{
    s32 sum;
    s32 i;

    sum = 0;
    for (i = 0; name[i] != '\0'; i++) {
        sum += name[i];
    }
    return sum;
}
// FUN_003C4FC0
void nmListSort(NmContext* ctx, NmCompareFunc compare, s32 reserved)
{
    NmNode* node;
    NmNode** nodes;
    s32 count;

    count = 0;
    node = ctx->list.head;
    if (node != NULL) {
        nodes = RwMalloc(ctx->list.count << 2, rwMEMHINTDUR_GLOBAL);
        for (; node != NULL; node = node->next) {
            nodes[count] = node;
            count++;
        }
        qsort(nodes, count, 4, compare);
        FUN_003c50b0(ctx, nodes, count);
        ctx->list.cursor = ctx->list.head;
        RwFree(nodes);
    }
}

// FUN_003C50B0
s32 FUN_003c50b0(NmContext* ctx, NmNode** nodes, s32 count)
{
    s32 index;

    if (nodes == NULL || count == 0) {
        return 0;
    }
    if (&ctx->list != NULL) {
        memset(&ctx->list, 0, 0x10);
    }
    for (index = 0; index < count; index++) {
        nmListInsertAfter(&ctx->list, ctx->list.tail, nodes[index]);
    }
    return index;
}
// FUN_003C5170
int FUN_003c5170(void)
{
    return 0;
}
// FUN_003C5180
NmContext* FUN_003c5180(NmHandlerCallback handler, s32 extraSize)
{
    NmContext* ctx;
    NmSeqWork* work;

    ctx = nmListAllocContext(extraSize + 0x30, FUN_003c57e0, FUN_003c5810, (NmNodeCallback)FUN_003c5840);
    work = ctx->work;
    if (handler == NULL) {
        work->handler = FUN_003c5210;
    } else {
        work->handler = handler;
    }
    if (extraSize != 0) {
        work->extra = work + 1;
    }
    return ctx;
}
// FUN_003C5210
u32 FUN_003c5210(void* context)
{
    return 0;
}
// FUN_003C5220


void FUN_003c5220(NmContext* ctx)
{
  nmListDestroyContext(ctx);
}

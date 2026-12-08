#ifndef EVENT_FCL_FCLSHOPTYPES_H
#define EVENT_FCL_FCLSHOPTYPES_H

#include "Event/Fcl/fclShopFlowTypes.h"
#include "Event/Fcl/fclShopStock.h"

#include "type.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Main/Battle/Data/datEquipment.h"

#define FCL_SHOP_COUNT 9
#define FCL_SHOP_MAX_SOCIAL_LEVEL 10

/* Two-halfword rows of the shop level table. */
typedef struct FclShopPairRow {
    s16 first;      /* 0x00 */
    s16 second;     /* 0x02 */
} FclShopPairRow;

/* Item record shown by the shop lists (0x1c bytes). */
typedef struct FclShopItem {
    s16 id;             /* 0x00 */
    s16 slot;           /* 0x02. Equipment slot the item sits in */
    u32 attrs;          /* 0x04. Sort key, category and availability bits, see FUN_003f1a10 */
    u8 kind;            /* 0x08 */
    u8 effect;          /* 0x09 */
    s16 count;          /* 0x0a. Quantity owned */
    s32 price;          /* 0x0c */
    s16 stat[5];        /* 0x10 */
    u8 unk_1a[2];       /* 0x1a */
} FclShopItem;          /* 0x1c */

/* Data of one row of the shop item list: flags followed by the item record. */
typedef struct FclShopListNode {
    u32 flags;          /* 0x00. 0x80 marks a row that was dropped from the list */
    FclShopItem item;   /* 0x04 */
} FclShopListNode;

typedef struct FclShopListMeta {
    u8 unk_00[4];           /* 0x00 */
    NmContext *task;        /* 0x04 */
    FclResultStream *result; /* 0x08. Result stream */
    s32 index;              /* 0x0c. Row position, compared with the first visible row */
    u8 unk_10[0xc];         /* 0x10 */
    void *data;             /* 0x1c. Row data, layout depends on the menu */
} FclShopListMeta;

/* A row of a shop list is an nm node (0x18 bytes); the row record is not a second struct.  The
   shop reads the node's object (0x14, an NmObject) through FclShopListMeta below, which names
   key[1] as `result`, key[2] as `index` and params[1] as the row payload. */
typedef NmNode FclShopListLink;

/* The shop names the sequence records its own way: the list owner is the nm sequence context
   and its container is that context's manager.  NmContext/NmManager carry the shop-side field
   names (link/selected/linkCount and head/frame/style/columns/cursorX/visibleCount/work), so a
   shop function takes NmContext* and reads the same object. */
typedef NmContext FclShopListOwner;
typedef NmManager FclShopContainer;

/* Handle pair kept by a menu: its task and its result stream. */
/* Meta of the cursor marker the title menu adds next to a row (0x14 bytes). */
typedef struct FclShopMarker {
    u8 unk_00[4];       /* 0x00 */
    s16 x;              /* 0x04 */
    s16 y;              /* 0x06 */
    s16 id;             /* 0x08 */
    u8 unk_0a[2];       /* 0x0a */
    u16 mode;           /* 0x0c */
    u16 flag;           /* 0x0e */
    u32 value;          /* 0x10 */
} FclShopMarker;

/* Work of the persona slot menu (0xc bytes). */
typedef struct FclShopSlotMenuWork {
    u32 flags;          /* 0x00. Bit 1: slots listed from the compendium */
    u8 unk_04[4];       /* 0x04 */
    FclResultStream *list;  /* 0x08 */
} FclShopSlotMenuWork;

/* Work of one row of the persona slot menu (0xc bytes). */
typedef struct FclShopSlotMenuItem {
    u32 flags;          /* 0x00. Bit 8 draws the marker sprites */
    s16 slot;           /* 0x04 */
    s16 state;          /* 0x06. 1-4 once the slot state is known */
    FclResultStream *list;  /* 0x08 */
} FclShopSlotMenuItem;

typedef struct FclShopHandles {
    FclShopListOwner *owner;    /* 0x00 */
    FclShopListOwner *helper;   /* 0x04 */
    s32 mode;                   /* 0x08. Menu the handles were built for */
} FclShopHandles;

/* Leading keys of a member node in the equipment list. */
typedef struct FclShopPartyMember {
    u32 pcId;
    NmContext *list;
    FclResultStream *result;
} FclShopPartyMember;

typedef struct FclShopPartyList {
    NmContext *owner;
    s32 mode;
    FclResultStream *result;
} FclShopPartyList;

FclShopPartyList *FUN_003fd820(s32 mode);
void FUN_003fd8a0(FclShopPartyList *party);
void FUN_003fd8e0(FclShopPartyList *party);
u32 FUN_003fd990(FclShopPartyList *party);
u32 FUN_003fdf80(FclShopPartyList *party);
u32 FUN_003fd730(s32 pcId, FclShopListMeta *member);

typedef struct FclShopTitleLayout FclShopTitleLayout;
typedef struct KwlnTask KwlnTask;

/* Work of the title menu task. */
typedef struct FclShopTitleWork {
    u32 flags;          /* 0x00. 1: running */
    s32 frame;         /* 0x04 */
    FclShopListOwner *listTask; /* 0x08 */
    KwlnTask *task;    /* 0x0c. Title drawing task */
    FclShopTitleLayout *layout; /* 0x10 */
    s32 track;         /* 0x14 */
    s32 target;        /* 0x18. Pending title phase */
    s32 mode;           /* 0x1c. Shop mode the title depicts */
} FclShopTitleWork;     /* 0x20 */

/* Node work for the title/box menu, shared by the shop and fusion screen. */
typedef struct FclTitleNodeWork {
    s32 result;               /* 0x00 */
    u32 flags;                /* 0x04 */
    FclShopTitleWork *title;   /* 0x08 */
} FclTitleNodeWork;

/* Pair of a result stream and a task. */
typedef struct FclShopResultTask {
    u32 flags;          /* 0x00 */
    s32 mode;           /* 0x04 */
    FclResultStream *result; /* 0x08. Result stream */
    NmContext *task;    /* 0x0c. List that presents the results */
} FclShopResultTask;

void FUN_003d9820(FclShopResultTask *task, u32 index, u32 mode);
void FUN_0040c490(FclShopResultTask *task);
void FUN_0040c520(FclShopResultTask *task);
void FUN_0040c5b0(FclShopResultTask *task);
void FUN_0040c650(FclShopResultTask *task);
void FUN_0040c6a0(FclShopResultTask *task);

typedef char FclShopResultTaskSizeCheck[(sizeof(FclShopResultTask) == 0x10) ? 1 : -1];

/* Node work for the menu that returns a result in both the shop and fusion screen. */
typedef struct FclResultNodeWork {
    s32 result;               /* 0x00 */
    u32 flags;                /* 0x04 */
    FclShopResultTask *task;   /* 0x08 */
} FclResultNodeWork;

/* Constructors and consumers of the shop node's owned contexts. */
NmContext *FUN_003f33d0(s32 mode, u32 flags);
void FUN_003f3dc0(NmContext *owner, NmContext *nmlist);
u32 FUN_003f3e60(NmContext *owner, NmContext *nmlist);
NmContext *FUN_003f9e30(s32 mode);
NmContext *FUN_003fe3e0(s32 menuId);
NmContext *FUN_003fe850(u16 title, FclShopItem *item);
NmContext *FUN_003fef30(s32 title, s32 alt);
void FUN_003ffe00(FclShopHandles *handles);
FclShopHandles *FUN_003ffe60(s32 mode);
void FUN_004003a0(FclShopHandles *handles);
u32 FUN_004003f0(FclShopHandles *handles);
u32 FUN_00400690(FclShopHandles *handles);
FclShopTitleWork *FUN_00400d60(void);
void FUN_00400e30(FclShopTitleWork *work);
void FUN_00400e90(FclShopTitleWork *work);
void FUN_00401170(FclShopTitleWork *work);
void FUN_00401420(FclShopTitleWork *work, FclShopTitleLayout *layout);
u32 FUN_004014e0(FclShopTitleWork *work);
void FUN_004015a0(FclShopTitleWork *work, s32 target);
u32 FUN_004015e0(FclShopTitleWork *work);
NmContext *FUN_00405ac0(s32 shopMode, s32 mode);
void FUN_0040c310(FclShopResultTask *work);
FclShopResultTask *FUN_0040c6f0(s32 mode);
void FUN_0040c9a0(FclShopResultTask *work);
u32 FUN_0040ca00(FclShopResultTask *work);
void FUN_0040cad0(FclShopResultTask *work);
void FUN_0040a200(NmContext *ctx);
u32 FUN_0040a490(NmContext *ctx);
void FUN_00405d60(NmContext *ctx);
s32 FUN_004032f0(u32 slot);
u32 FUN_00405970(NmContext *ctx, NmNode *link);
void FUN_0040b840(NmContext *ctx);
void FUN_0040a6d0(NmContext *ctx, s32 mode);
u32 FUN_0040a2b0(NmContext *ctx);
u32 FUN_00405e30(NmContext *ctx);
u32 FUN_003fee40(NmContext *ctx);
u32 FUN_003ff570(NmContext *ctx);
u32 FUN_003fa1b0(NmContext *ctx);
u32 FUN_003fa190(NmContext *ctx);
u32 FUN_003fa0d0(NmContext *ctx);
u32 FUN_003f2d60(NmContext *ctx);
u32 FUN_003f3f00(NmContext *ctx);


typedef union FclShopSlotValue { /* tagged: kind */
    u32 word;
    struct FclShopSlotItem {
        u16 id;     /* 0x00 */
        s16 category : 4;
        s16 effect : 8;
        s16 reserved : 4;
    } item;
    struct FclShopSlotPersona {
        s16 id;     /* 0x00. Compendium index or persona id, 0 for any hero persona */
        s16 limit;  /* 0x02. Level (bits 8) or skill id (bits 0x10) */
    } persona;
} FclShopSlotValue;

/* What a slot gives out (0x20 bytes). */
typedef struct FclShopReward {
    u8 unk_00[4];           /* 0x00 */
    u16 bits;               /* 0x04 */
    u8 kind;                /* 0x06. 0 items, 2 persona, 3 money */
    u8 count;               /* 0x07 */
    FclShopSlotValue value; /* 0x08 */
    u32 unk_0c;             /* 0x0c */
    s16 stat[8];            /* 0x10 */
} FclShopReward;            /* 0x20 */

/* What a slot needs before it can be bought (0x10 bytes). */
typedef struct FclShopRequirement {
    u32 flags;              /* 0x00. 2: needs a compendium persona */
    u16 flagIdA;            /* 0x04 */
    u16 flagIdB;            /* 0x06 */
    u16 bits;               /* 0x08. 8 level check, 0x10 skill check */
    u8 kind;                /* 0x0a */
    u8 count;               /* 0x0b */
    FclShopSlotValue value; /* 0x0c */
} FclShopRequirement;       /* 0x10 */

/* One entry of the slot table (0x40 bytes): when it is offered, what it needs and what it gives. */
typedef struct FclShopSlot {
    u8 unk_00[4];                       /* 0x00 */
    u16 requiredFlags[2];               /* 0x04 */
    FclShopAvailability availability;   /* 0x08 */
    FclShopRequirement req;             /* 0x10 */
    FclShopReward reward;               /* 0x20 */
} FclShopSlot;

/* Range of ids a shop never offers; a zero upper bound means the single id `lo`. */
typedef struct FclShopIdRange {
    u16 lo;     /* 0x00 */
    u16 hi;     /* 0x02 */
} FclShopIdRange;

/* Cursor transition state: bit 0 running, bit 2 pending restart. */
/* A bought item next to the one it replaces in the party (0x98 bytes). */
typedef struct FclShopComparison {
    s16 state;              /* 0x00 */
    u8 unk_02[2];           /* 0x02 */
    u32 flags;              /* 0x04 */
    s32 timer;              /* 0x08 */
    u8 unk_0c[0x44];        /* 0x0c */
    FclShopItem equipped;   /* 0x50 */
    FclShopItem bought;     /* 0x6c */
    u8 backgroundParams[0x0c]; /* 0x88. Passed to the comparison backdrop draw. */
    s16 alpha;              /* 0x94 */
} FclShopComparison;        /* 0x98 */

void FUN_003fbf10(FclShopComparison *comparison);
u32 FUN_003fbf20(FclShopComparison *comparison);
void FUN_003fbe70(FclShopComparison *comparison, FclShopItem *bought);
u32 FUN_003fc980(FclShopComparison *comparison);

/* Context handed to a row draw callback (0x18 bytes). */
typedef struct FclShopDrawRecord {
    s32 x;                      /* 0x00 */
    s32 y;                      /* 0x04 */
    u16 alpha;                  /* 0x08 */
    s16 flags;                  /* 0x0a. 1: row is selected */
    FclShopListOwner *owner;    /* 0x0c */
    FclShopListLink *link;      /* 0x10 */
    u32 unk_14;                 /* 0x14 */
} FclShopDrawRecord;            /* 0x18 */

/* Inclusive key range (6 bytes). */
typedef struct FclShopRange {
    u8 lo;              /* 0x00 */
    u8 hi;              /* 0x01 */
    u16 stat0;          /* 0x02 */
    u16 stat1;          /* 0x04 */
} FclShopRange;

typedef struct FclShopRangeTable {
    FclShopRange *entry;    /* 0x00 */
    u32 count;              /* 0x04 */
} FclShopRangeTable;

/* Row of a table keyed by item slot (6 bytes). */
typedef struct FclShopSlotRow {
    u16 slot;           /* 0x00 */
    u8 stat0;           /* 0x02 */
    u8 stat1;           /* 0x03 */
    u8 effect;          /* 0x04 */
    u8 unk_05;          /* 0x05 */
} FclShopSlotRow;

/* Skill-card tables read through small data, each a row pointer and a row count. */
/* Skill a persona always teaches (4 bytes). */
typedef struct FclShopPersonaSkill {
    u16 persona;        /* 0x00 */
    u16 skill;          /* 0x02 */
} FclShopPersonaSkill;

/* Key a card item is listed under (4 bytes). */
typedef struct FclShopItemKey {
    s16 item;           /* 0x00 */
    u16 key;            /* 0x02 */
} FclShopItemKey;

/* Skill a key teaches to a persona whose strongest stats overlap `affinity` (16 bytes). */
typedef struct FclShopKeyRule {
    u32 affinity;       /* 0x00. Bits of the stat mask FUN_004016d0 builds */
    u16 key;            /* 0x04 */
    u16 skill;          /* 0x06 */
    FclShopRangeTable ranges; /* 0x08 */
} FclShopKeyRule;

/* An item id and the quantity of it a row asks for (4 bytes). */
typedef struct FclShopMaterial {
    s16 id;             /* 0x00 */
    s16 count;          /* 0x02 */
} FclShopMaterial;

/* Row data of the item cost list: up to two materials. */
typedef struct FclShopMaterialNode {
    u8 unk_00[0x14];            /* 0x00 */
    FclShopMaterial material[2]; /* 0x14 */
} FclShopMaterialNode;

/* Calendar record filled by datGetShopDelivery (0x20 bytes). */
typedef struct FclShopCalendar {
    s16 flags;          /* 0x00. 1: a date range is set */
    s8 month;           /* 0x02 */
    s8 day;             /* 0x03 */
    u16 unk_04[14];     /* 0x04 */
} FclShopCalendar;

int FUN_00401600(FclShopTitleWork* work, KwlnTask* maestro, s32 phase);
u32 H_Maestro_00111cb0(KwlnTask *task);

u32 FUN_00402480(FclShopCalendar *calendar);
u32 FUN_00403970(s16 personaId);
s32 FUN_003f0ac0(s32 shopIndex);
s32 FUN_00403410(s16 slot);
void FUN_00403340(s32 slot);
KwlnTask *FUN_003a2090(KwlnTask* parent, s32 eventNo, s32 kind, u16 arg);

/* Source row of the item database that FUN_00402400 turns into a shop item. */
typedef struct FclShopItemSource {
    s16 tradeFlags;    /* 0x00 */
    s8 month;          /* 0x02 */
    s8 day;            /* 0x03 */
    DatEquipment equipment; /* 0x04. The item database record func_001828d0 fills */
    s32 price;          /* 0x18 */
} FclShopItemSource;
typedef char FclShopItemSourceSizeCheck[(sizeof(FclShopItemSource) == 0x1c) ? 1 : -1];

u32 FUN_00401de0(FclShopItemSource *source, FclShopItem *item, DatPersonaWork *persona);

/* Entry of the persona list that datFindRequestSlot returns. */
typedef struct FclShopPersonaRef {
    s16 id;     /* 0x00 */
    s16 level;  /* 0x02 */
} FclShopPersonaRef;

/* Weighted pick table row (8 bytes): result and the roll range it covers. */
typedef struct FclShopWeightRow {
    u32 result;     /* 0x00 */
    u32 limit;      /* 0x04 */
} FclShopWeightRow;

/* Skill record referenced by a skill list row. */
typedef struct FclShopSkillInfo {
    u8 unk_00[2];       /* 0x00 */
    u16 index;          /* 0x02. Skill table index */
    u8 cost;            /* 0x04 */
} FclShopSkillInfo;

/* Data of one row of the skill list. */
typedef struct FclShopSkillNode {
    u32 flags;                  /* 0x00. 0x10 dim, 0x40 current */
    u8 unk_04[0x10];            /* 0x04 */
    DatPersonaWork *persona;    /* 0x14 */
    union {
        u32 elementBits;        /* 0x18. Written as a word by the persona list, read as a byte by the row draw */
        struct {
            u8 element;         /* 0x18 */
            u8 unk_19[3];       /* 0x19 */
        };
    };
    s16 amount;                 /* 0x1c */
} FclShopSkillNode;

struct FclShopTitleRow;
struct FclShopTitleEvent;

/* Behaviour of a title menu row: callback to run in one phase. */
typedef struct FclShopTitleDef {
    u32 (*advance)();   /* 0x00 */
    u32 (*callback)();  /* 0x04 */
    s32 extraSize;      /* 0x08. Bytes of payload the row needs after it */
    u32 flags;          /* 0x0c. Maestro loop/transition controls */
    u32 (*update)();    /* 0x10. Per-row step run before the menu closes */
    s32 phase;          /* 0x14 */
    const char* maestroPath; /* 0x18. Optional animation file */
} FclShopTitleDef;      /* 0x1c */

/* Layout of the title menu: one def per row. */
typedef struct FclShopTitleEvent {
    s32 frame;
    s16 row;
    s16 operation;
} FclShopTitleEvent;

typedef struct FclShopTitleTrack {
    FclShopTitleEvent* events;
    s32 count;
} FclShopTitleTrack;

struct FclShopTitleLayout {
    FclShopTitleTrack* tracks; /* 0x00 */
    s32 trackCount;            /* 0x04 */
    FclShopTitleDef *def;      /* 0x08 */
    s32 count;                 /* 0x0c */
};

/* Row of the title menu list. */
typedef struct FclShopTitleRow {
    u32 flags;                  /* 0x00. 1: row is active */
    s32 frame;                  /* 0x04 */
    FclShopTitleDef *def;       /* 0x08 */
    void *extra;                /* 0x0c. Payload that follows the row, if its def has one */
} FclShopTitleRow;

/* 24 item ids copied to the stack before a search. */
typedef struct FclShopIdTable24 {
    s16 id[24];
} FclShopIdTable24;

/* Data of one row of a skill picker list: flags and the skill record. */
typedef struct FclShopSkillPickNode {
    u32 flags;                  /* 0x00 */
    FclShopSkillInfo *info;     /* 0x04 */
} FclShopSkillPickNode;

/* Work of the skill list menu. */
typedef struct FclShopListWork {
    u32 flags;          /* 0x00 */
    s16 unk_04;         /* 0x04 */
    s16 mode;           /* 0x06. -2/-3 skill rows, -5 detail rows */
    u8 unk_08[0x20];    /* 0x08 */
    s16 originX;        /* 0x28 */
    s16 originY;        /* 0x2a */
} FclShopListWork;

/* Consumable definition of the item database. */
typedef struct FclShopConsumableDef {
    u32 categoryMask;   /* 0x00 */
    u32 unk_04;         /* 0x04 */
    u32 unk_08;         /* 0x08 */
    u32 price;          /* 0x0c */
} FclShopConsumableDef;

typedef struct FclShopPanelPose {
    s16 x;
    s16 y;
    u8 unk_04[8];
    s16 alpha;
} FclShopPanelPose;

/* Work of the sliding panel menus: offsets of the panel pieces animated per frame. */
typedef struct FclShopSlideWork {
    u8 unk_00[6];           /* 0x00 */
    s16 mode;               /* 0x06 */
    u8 unk_08[0x20];        /* 0x08 */
    FclShopPanelPose pose;  /* 0x28 */
    u8 unk_36[2];           /* 0x36 */
    s16 panelX;             /* 0x38 */
    s16 panelY;             /* 0x3a */
    u8 unk_3c[8];           /* 0x3c */
    s16 panelAlpha;         /* 0x44 */
    u8 unk_46[2];           /* 0x46 */
    s16 tiltOffsetX;        /* 0x48 */
    s16 tilt;               /* 0x4a */
    u8 unk_4c[4];           /* 0x4c */
    f32 scale;              /* 0x50 */
    s16 scaleAlpha;         /* 0x54 */
} FclShopSlideWork;

/* Stage row keyed by an inclusive range (0x2e bytes). */
typedef struct FclShopStageRow {
    u8 lo;              /* 0x00 */
    u8 hi;              /* 0x01 */
    u16 effect[22];     /* 0x02. Indexed by arcana - 1 */
} FclShopStageRow;

/* Entry kinds a main menu is built from, in row order (zero padded to eight). */
typedef struct FclShopMenuPreset {
    s8 kinds[8];
} FclShopMenuPreset;

/* Row data of the main menu list: availability flag and entry kind. */
typedef struct FclShopMenuNode {
    u32 flags;      /* 0x00. 1: entry is greyed out */
    u32 kind;       /* 0x04 */
} FclShopMenuNode;

/* Eight item ids copied to the stack. */
typedef struct FclShopItemIds8 {
    u16 id[8];
} FclShopItemIds8;

/* Row data of the slot list: purchase state of one slot. */
typedef struct FclShopSlotNode {
    u32 flags;      /* 0x00. 0x10 state known, 0x100 not yet seen */
    s16 slot;       /* 0x04 */
    s16 state;      /* 0x06. 0 locked, 1 can buy, 2 not offered, 3 owned */
} FclShopSlotNode;

/* Quantity picker of the buy menu: flag 8 when at the maximum, flag 0x10 when at the minimum. */
typedef struct FclShopQuantity {
    u32 flags;          /* 0x00. 1 active, 2 buying, 4 selling */
    s16 state;          /* 0x04. Picker phase */
    s16 frame;          /* 0x06. Slide or fade counter */
    s32 value;          /* 0x08 */
    FclShopItem item;   /* 0x0c. Selected item and its unit price */
    u8 unk_28[2];       /* 0x28 */
    s16 alpha;          /* 0x2a. Panel opacity */
    s16 upAlpha;        /* 0x2c. Increase-arrow opacity */
    s16 downAlpha;      /* 0x2e. Decrease-arrow opacity */
} FclShopQuantity;

typedef struct FclShopQuantityPanel {
    FclShopQuantity quantity;
    s16 x;             /* 0x30. Animated offset */
    s16 y;             /* 0x32 */
} FclShopQuantityPanel;

u32 FUN_003fbc00(FclShopQuantityPanel *panel);

typedef char FclShopQuantitySizeCheck[(sizeof(FclShopQuantity) == 0x30) ? 1 : -1];
typedef char FclShopQuantityPanelSizeCheck[(sizeof(FclShopQuantityPanel) == 0x34) ? 1 : -1];

void fclShopMisc003fb290(FclShopQuantity *quantity, FclShopItem *item);
void FUN_003fb0c0(FclShopQuantity *quantity, u32 selling);
int FUN_003fb6b0(FclShopQuantityPanel *panel);
u32 FUN_003f1830(FclShopItem *item, s32 amount);
u32 FUN_003f9b20(NmContext *ctx, NmNode *selected);

/* Data of one fading row of a list (0x10 bytes); rows that finish fading are removed from the list. */
typedef struct FclShopFadeRow {
    u8 unk_00[4];       /* 0x00 */
    s16 first;          /* 0x04. Passed to the fade check */
    s16 second;         /* 0x06 */
    s16 count;          /* 0x08 */
    s16 elapsed;        /* 0x0a */
    s16 duration;       /* 0x0c */
    s16 mode;           /* 0x0e */
    u16 frame;          /* 0x10 */
} FclShopFadeRow;

/* Sprite record handed to a sprite-list callback; position and alpha of one drawn element. */
typedef struct FclShopSpriteNode {
    u8 unk_00[0x10];    /* 0x00 */
    s32 type;           /* 0x10 */
    s16 x;              /* 0x14 */
    s16 y;              /* 0x16 */
    u8 unk_18[0x0e];    /* 0x18 */
    s16 alpha;          /* 0x26 */
} FclShopSpriteNode;

/* Parameters FUN_0040b630 hands to its sprite-list callbacks. */
typedef struct FclShopDrawData {
    u32 x;                          /* 0x00 */
    u32 y;                          /* 0x04 */
    u16 alpha;                      /* 0x08 */
    u8 unk_0a[2];                   /* 0x0a */
    FclShopListOwner *owner;        /* 0x0c */
    FclShopListLink *selected;      /* 0x10. Only set for the second list */
} FclShopDrawData;

/* Work behind a draw task's container: flags and the two sprite lists it draws. */
typedef struct FclShopDrawWork {
    u32 flags;          /* 0x00. 4: drawing the current frame */
    s32 mode;           /* 0x04. -8 for the bag tab */
    KwlnTask *personaPanel; /* 0x08 */
    KwlnTask *effect;       /* 0x0c */
    s32 panelState;        /* 0x10 */
    u8 unk_14[4];         /* 0x14 */
    s32 cursorLocked;     /* 0x18 */
    FclResultStream *spriteList; /* 0x1c */
    FclResultStream *selectList; /* 0x20 */
    u32 unk_24;         /* 0x24 */
} FclShopDrawWork;

NmContext *FUN_00409f50(s32 shopMode, s32 mode);
u32 FUN_0040b910(NmContext *ctx);

/* Row of a list whose rows appear once both of their story flags are set (0x10 bytes). */
typedef struct FclShopGatedRow {
    s32 flagA;          /* 0x00. 0 for none */
    s32 flagB;          /* 0x04. 0 for none */
    const char *name;   /* 0x08 */
    u32 messageId;      /* 0x0c */
} FclShopGatedRow;

typedef struct FclShopGatedList {
    FclShopGatedRow *row;   /* 0x00 */
    s32 count;              /* 0x04 */
} FclShopGatedList;

/* Data of one list row built from a FclShopGatedRow. */
typedef struct FclShopGatedNode {
    u32 flags;              /* 0x00 */
    FclShopGatedRow *row;   /* 0x04 */
    FclResultStream *result; /* 0x08 */
} FclShopGatedNode;

/* Record of the equipment database; the layout depends on the category datGetItemRecord reports. */
typedef union FclShopDbRecord {
    u32 word[8];
    u16 half[16];
} FclShopDbRecord;

/* Row of a table of items a shop can offer (0x0e bytes). */
typedef struct FclShopOfferRow {
    s16 id;             /* 0x00. Item id, 0 for none */
    s16 unk_02;         /* 0x02 */
    s16 flagId;         /* 0x04. Story flag that must be set, 0 for none */
    s16 data[4];        /* 0x06. Copied into the list row; data[1] is zero for a disabled row */
} FclShopOfferRow;

typedef struct FclShopOfferList {
    FclShopOfferRow *row;   /* 0x00 */
    s32 count;              /* 0x04 */
} FclShopOfferList;

/* Meta of a list row that starts with its screen position. */
typedef struct FclShopPosMeta {
    s32 x;              /* 0x00 */
    s32 y;              /* 0x04 */
    FclResultStream *result; /* 0x08. Result stream */
} FclShopPosMeta;

#endif

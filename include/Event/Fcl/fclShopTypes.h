#ifndef EVENT_FCL_FCLSHOPTYPES_H
#define EVENT_FCL_FCLSHOPTYPES_H

#include "Event/Fcl/fclShopFlowTypes.h"
#include "Event/Fcl/fclShopStock.h"

#include "type.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/datSocialLink.h"

#define FCL_SHOP_COUNT 9
#define FCL_SHOP_MAX_SOCIAL_LEVEL SOCIAL_LINK_MAX_LEVEL /* the shop's own name for the maximum social link rank */

/* Two-halfword rows of the shop level table. */
typedef struct FclShopPairRow {
    s16 first;      /* 0x00 */
    s16 second;     /* 0x02 */
} FclShopPairRow;

/* Item record shown by the shop lists (0x1c bytes). */
typedef struct FclShopItem {
    s16 id;             /* 0x00 */
    s16 slot;           /* 0x02. Equipment slot the item sits in */
    u32 attrs;          /* 0x04. Sort key, category and availability bits, see fclShopPackItemAttrs */
    u8 kind;            /* 0x08 */
    u8 effect;          /* 0x09 */
    s16 count;          /* 0x0a. Quantity owned */
    s32 price;          /* 0x0c */
    s16 stat[5];        /* 0x10 */
    u8 pad_1a[2];       /* 0x1a */
} FclShopItem;          /* 0x1c */

/* Data of one row of the shop item list: flags followed by the item record. */
typedef struct FclShopListNode {
    u32 flags;          /* 0x00. 0x80: NEW badge */
    FclShopItem item;   /* 0x04 */
} FclShopListNode;

typedef struct FclShopListMeta {
    u8 pad_00[4];           /* 0x00 */
    NmContext *task;        /* 0x04 */
    FclPanelStream *result; /* 0x08. Result stream */
    s32 index;              /* 0x0c. Row position, compared with the first visible row */
    u8 pad_10[0xc];         /* 0x10 */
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
    u8 pad_00[4];       /* 0x00 */
    s16 x;              /* 0x04 */
    s16 y;              /* 0x06 */
    s16 id;             /* 0x08 */
    u8 pad_0a[2];       /* 0x0a */
    u16 mode;           /* 0x0c */
    u16 flag;           /* 0x0e */
    u32 value;          /* 0x10 */
} FclShopMarker;

/* Work of the persona slot menu (0xc bytes). */
typedef struct FclShopSlotMenuWork {
    u32 flags;          /* 0x00. Bit 1: slots listed from the compendium */
    u8 pad_04[4];       /* 0x04 */
    FclPanelStream *list;  /* 0x08 */
} FclShopSlotMenuWork;

/* Work of one row of the persona slot menu (0xc bytes). */
typedef struct FclShopSlotMenuItem {
    u32 flags;          /* 0x00. Bit 8 draws the marker sprites */
    s16 slot;           /* 0x04 */
    s16 state;          /* 0x06. 1-4 once the slot state is known */
    FclPanelStream *list;  /* 0x08 */
} FclShopSlotMenuItem;

/* The shop's top menu (fclShopMenuCreate, created by the ROOT node): the list and the helper list of its flash echo markers. */
typedef struct FclShopMenu {
    FclShopListOwner *owner;    /* 0x00. The menu list */
    FclShopListOwner *helper;   /* 0x04. Flash echo markers drawn over it */
    s32 mode;                   /* 0x08. Shop mode the menu was built for */
} FclShopMenu;

/* Leading keys of a member node in the equipment list. */
typedef struct FclShopPartyMember {
    u32 pcId;
    NmContext *list;
    FclPanelStream *result;
} FclShopPartyMember;

typedef struct FclShopPartyList {
    NmContext *owner;
    s32 mode;
    FclPanelStream *result;
} FclShopPartyList;

FclShopPartyList *fclShopPartyListCreate(s32 mode);
void fclShopPartyListDestroy(FclShopPartyList *party);
void fclShopPartyListShow(FclShopPartyList *party);
u32 fclShopPartyListUpdate(FclShopPartyList *party);
u32 fclShopPartyListDraw(FclShopPartyList *party);
u32 fclShopRefreshMemberEquipmentRows(s32 pcId, FclShopListMeta *member);

typedef struct FclShopBgLayout FclShopBgLayout;
typedef struct KwlnTask KwlnTask;

/* Work of the shop background manager (fclShopMiscBgManagerCreate): the layer list and the three draw tasks fclShopDrawBGLow / HighLow / HighTop. */
typedef struct FclShopBgManager {
    u32 flags;          /* 0x00. 1: running */
    s32 frame;         /* 0x04 */
    FclShopListOwner *listTask; /* 0x08 */
    KwlnTask *task;    /* 0x0c. Root of the draw tasks */
    FclShopBgLayout *layout; /* 0x10 */
    s32 track;         /* 0x14 */
    s32 target;        /* 0x18. Track to switch to (-1 none) */
    s32 mode;           /* 0x1c. Shop mode the title depicts */
} FclShopBgManager;     /* 0x20 */

/* Node work for the title/box menu, shared by the shop and fusion screen. */
typedef struct FclTitleNodeWork {
    s32 result;               /* 0x00 */
    u32 flags;                /* 0x04 */
    FclShopBgManager *title;   /* 0x08 */
} FclTitleNodeWork;

/* Row menu (fclRowMenuCreate): a list of gated rows and the panel stream that draws them. mode 0..2 picks the row set; the creators
 * are the facility combine screen (0), the HELP node (1) and the ROOT node (2). */
typedef struct FclRowMenu {
    u32 flags;          /* 0x00 */
    s32 mode;           /* 0x04 */
    FclPanelStream *result; /* 0x08. Result stream */
    NmContext *task;    /* 0x0c. List that presents the results */
} FclRowMenu;

void fclRowMenuPlayPanel(FclRowMenu *menu, u32 index, u32 mode);
void fclRowMenuPlayEnterPanels(FclRowMenu *work);
void fclRowMenuPlayLeavePanels(FclRowMenu *work);
void fclRowMenuPlayHelpLeavePanels(FclRowMenu *work);
void fclRowMenuPlayTopicSelectedPanels(FclRowMenu *work);
void fclRowMenuPlayTopicDonePanels(FclRowMenu *work);

typedef char FclRowMenuSizeCheck[(sizeof(FclRowMenu) == 0x10) ? 1 : -1];

/* Node work for the menu that returns a result in both the shop and fusion screen. */
typedef struct FclResultNodeWork {
    s32 result;               /* 0x00 */
    u32 flags;                /* 0x04 */
    FclRowMenu *task;   /* 0x08 */
} FclResultNodeWork;

/* Constructors and consumers of the shop node's owned contexts. */
NmContext *fclShopCreateBuyListOrCheckNewRows(s32 shopMode, u32 flags);
void fclShopMarkNewRows(NmContext *owner, NmContext *nmlist);
u32 fclShopConsumeMatchesUntilNewRow(NmContext *owner, NmContext *nmlist);
NmContext *fclShopCreateSellList(s32 mode);
NmContext *fclShopCreateWeaponFusionBaseList(s32 menuId);
NmContext *fclShopCreateFusionPersonaList(u16 title, FclShopItem *item);
NmContext *fclShopCreateTradeList(s32 title, s32 alt);
void fclShopMenuRefresh(FclShopMenu *handles);
FclShopMenu *fclShopMenuCreate(s32 mode);
void fclShopMenuDestroy(FclShopMenu *handles);
u32 fclShopMenuUpdate(FclShopMenu *handles);
u32 fclShopMenuDraw(FclShopMenu *handles);
FclShopBgManager *fclShopMiscBgManagerCreate(void);
void fclShopMiscBgManagerDestroy(FclShopBgManager *work);
void fclShopMiscBgManagerUpdate(FclShopBgManager *work);
void fclShopMiscBgManagerDrawPhase3(FclShopBgManager *work);
void fclShopMiscBgManagerSetLayout(FclShopBgManager *work, FclShopBgLayout *layout);
u32 fclShopMiscBgManagerRunSetup(FclShopBgManager *work);
void fclShopMiscBgManagerSetTarget(FclShopBgManager *work, s32 target);
u32 fclShopMiscBgManagerIsDispatchingEvents(FclShopBgManager *work);
NmContext *fclShopCreateRequestList(s32 shopMode, s32 mode);
void fclRowMenuUpdateRowStates(FclRowMenu *work);
FclRowMenu *fclRowMenuCreate(s32 mode);
void fclRowMenuDestroy(FclRowMenu *work);
u32 fclRowMenuUpdate(FclRowMenu *work);
void fclRowMenuDraw(FclRowMenu *work);
void fclShopBookListDestroy(NmContext *ctx);
u32 fclShopBookRegistListUpdate(NmContext *owner);
void fclShopRequestListDestroy(NmContext *owner);
s32 fclShopAcceptRequest(u32 requestId);
u32 fclShopRefreshRequestRow(NmContext *ctx, NmNode *link);
void fclShopBookListOpenDetail(NmContext *ctx);
void fclShopBookListSetSortMode(NmContext *ctx, s32 mode);
u32 fclShopBookListUpdate(NmContext *ctx);
u32 fclShopRequestListUpdate(NmContext *ctx);
u32 fclShopRefreshOfferRows(NmContext *owner);
u32 fclShopTradeListStep(NmContext *ctx);
u32 fclShopListShowCursor(NmContext *ctx);
u32 fclShopListHideCursor(NmContext *ctx);
u32 fclShopSellListStep(NmContext *ctx);
u32 fclShopRefreshRowStates(NmContext *ctx);
u32 fclShopBuyListStep(NmContext *ctx);


typedef union FclShopSlotValue { /* tagged: kind */
    u32 word;
    struct FclShopSlotItem {
        u16 id;     /* 0x00 */
        s16 rankIndex : 4;  /* bits 24..27 of the packed item: the rank (name-column) index datGetItemName subscripts and datGetEquipmentRank is compared with; any rank substitutes 2. Item view only: the actual category is computed separately, and reward generation uses this nibble for RNG gating, not as a rolled rank */
        s16 effect : 8;
        s16 pad_bit12 : 4;
    } item;
    struct FclShopSlotPersona {
        s16 id;     /* 0x00. Compendium index or persona id, 0 for any hero persona */
        s16 limit;  /* 0x02. Level (bits 8) or skill id (bits 0x10) */
    } persona;
} FclShopSlotValue;

/* What a slot gives out (0x20 bytes). */
typedef struct FclShopReward {
    u8 unused00[4];           /* 0x00 */
    u16 bits;               /* 0x04 */
    u8 kind;                /* 0x06. 0 items, 2 persona, 3 money */
    u8 count;               /* 0x07 */
    FclShopSlotValue value; /* 0x08 */
    u32 feeBase;            /* 0x0c. Fee base of the request: the Cancel list charges half of it (request 55: 18,000 -> 9,000 yen) */
    s16 stat[8];            /* 0x10. [0/1] help title/description, [2/3] feedback/reward messages, [4] read after removal, [5] printed number and sort key, [6] stars. */
} FclShopReward;            /* 0x20 */

/* Elizabeth request requirement (0x10 bytes). Bit 0 of flags gates consumption, not eligibility. */
typedef struct FclShopRequirement {
    u32 flags;              /* 0x00. 2: needs a compendium persona */
    u16 acceptedFlagId;            /* 0x04 */
    u16 flagIdB;            /* 0x06 */
    u16 bits;               /* 0x08. 8 level check, 0x10 skill check */
    u8 kind;                /* 0x0a. 0 items owned/consumed, 1 defeat an enemy (value.item.id = char id), 2 Persona, 3 money, 4 story flag */
    u8 count;               /* 0x0b */
    FclShopSlotValue value; /* 0x0c */
} FclShopRequirement;       /* 0x10 */

/* One entry of the slot table (0x40 bytes): when it is offered, what it needs and what it gives. */
typedef struct FclShopSlot {
    u8 pad_00[4];                       /* 0x00 */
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
    u8 pad_02[2];           /* 0x02 */
    u32 flags;              /* 0x04 */
    s32 timer;              /* 0x08 */
    u8 pad_0c[0x44];        /* 0x0c */
    FclShopItem equipped;   /* 0x50 */
    FclShopItem bought;     /* 0x6c */
    u8 backgroundParams[0x0c]; /* 0x88. Passed to the comparison backdrop draw. */
    s16 alpha;              /* 0x94 */
} FclShopComparison;        /* 0x98 */

void fclShopComparisonClose(FclShopComparison *comparison);
u32 fclShopComparisonUpdate(FclShopComparison *comparison);
void fclShopComparisonStart(FclShopComparison *comparison, FclShopItem *bought);
u32 fclShopComparisonDraw(FclShopComparison *comparison);

/* Context handed to a row draw callback (0x18 bytes). */
typedef struct FclShopDrawRecord {
    s32 x;                      /* 0x00 */
    s32 y;                      /* 0x04 */
    u16 alpha;                  /* 0x08 */
    s16 flags;                  /* 0x0a. 1: row is selected */
    FclShopListOwner *owner;    /* 0x0c */
    FclShopListLink *link;      /* 0x10 */
    u32 pad_14;                 /* 0x14 */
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

/* Row of a table keyed by Persona ID (6 bytes; nine rows at 6ad190, including keys 146 and 169): the Fool branch retrieves its overrides by Persona ID. */
typedef struct FclShopSlotRow {
    u16 personaId;           /* 0x00 */
    u8 stat0;           /* 0x02 */
    u8 stat1;           /* 0x03 */
    u8 effect;          /* 0x04 */
    u8 pad_05;          /* 0x05 */
} FclShopSlotRow;

/* Fusion-weapon tables read through small data, each a row pointer and a row count. */
/* Weapon a Persona yields in the weapon fusion (4 bytes; sixteen rows at 6ad1d0, e.g. Persona 57 -> weapon 12 Balmung, 166 -> weapon 55 Lucifer's Blade; weaponId
 * resolves through the weapon table 5dddc0 + 20 * id + 8). Not a skill. */
typedef struct FclShopPersonaWeapon {
    u16 persona;        /* 0x00 */
    u16 weaponId;          /* 0x02 */
} FclShopPersonaWeapon;

/* Key a fusion input weapon ID is mapped to, a Nihil key (4 bytes); `item` is the input weapon ID. */
typedef struct FclShopItemKey {
    s16 item;           /* 0x00 */
    u16 key;            /* 0x02 */
} FclShopItemKey;

/* Fusion weapon a key yields for a Persona whose strongest stats overlap `affinity` (16 bytes; 25 rows at 6ace30 whose weapon IDs match the 24 reverse mappings
 * at 6acce0, one output repeated). */
typedef struct FclShopKeyRule {
    u32 affinity;       /* 0x00. Bits of the stat mask fclShopGetPersonaStatMask builds */
    u16 key;            /* 0x04 */
    u16 weaponId;          /* 0x06 */
    FclShopRangeTable ranges; /* 0x08 */
} FclShopKeyRule;

/* An item id and the quantity of it a row asks for (4 bytes). */
typedef struct FclShopMaterial {
    s16 id;             /* 0x00 */
    s16 count;          /* 0x02 */
} FclShopMaterial;

/* Row data of the item cost list: up to two materials. */
typedef struct FclShopMaterialNode {
    u8 pad_00[0x14];            /* 0x00 */
    FclShopMaterial material[2]; /* 0x14 */
} FclShopMaterialNode;

/* Calendar record filled by datGetShopDelivery (0x20 bytes). */
typedef struct FclShopCalendar {
    s16 flags;          /* 0x00. 1: a date range is set */
    s8 month;           /* 0x02 */
    s8 day;             /* 0x03 */
    u16 pad_04[14];     /* 0x04 */
} FclShopCalendar;

int fclShopMiscBgManagerControlMaestro(FclShopBgManager* work, KwlnTask* maestro, s32 phase);
u32 H_Maestro_IsNotDrawingOrNearEnd(KwlnTask *hmaestroTask);

u32 fclShopGetPendingDeliveryState(FclShopCalendar *calendar);
u32 fclShopRequestRequirementMet(s16 requestId);
s32 fclShopPickTalkMessage(s32 shopIndex);
s32 fclShopGetRequestDeadlineState(s16 slot);
void fclShopCancelRequest(s32 requestId);
KwlnTask *evtCardEffectCreateTask(KwlnTask* parent, s32 eventNo, s32 kind, u16 actorId);

/* Source row of the item database that fclShopMakeItemFromSource turns into a shop item. */
typedef struct FclShopItemSource {
    s16 tradeFlags;    /* 0x00 */
    s8 month;          /* 0x02 */
    s8 day;            /* 0x03 */
    DatEquipment equipment; /* 0x04. The item database record datCreateEquipmentRolled fills */
    s32 price;          /* 0x18 */
} FclShopItemSource;
typedef char FclShopItemSourceSizeCheck[(sizeof(FclShopItemSource) == 0x1c) ? 1 : -1];

u32 fclShopBuildWeaponFusionResult(FclShopItemSource *source, FclShopItem *item, DatPersonaWork *persona);

/* Record of an accepted request (what datFindRequestSlot / datGetRequestSlotValue return; same 4 bytes and member names as DatRequestSlot of g_data.h). */
typedef struct FclShopRequestRecord {
    s16 requestId;     /* 0x00. Request id (index of gFclShopSlots) */
    s16 progress;  /* 0x02. Progress: for a defeat requirement (kind 1) the number of defeats so far */
} FclShopRequestRecord;

/* Weighted pick table row (8 bytes): result and the roll range it covers. */
typedef struct FclShopWeightRow {
    u32 result;     /* 0x00 */
    u32 limit;      /* 0x04 */
} FclShopWeightRow;

/* Alias view of a Persona row referenced by a row of the Persona picker list: the Persona ID halfword at 0x02 and the level byte at 0x04 (matching
 * datPersonaTypes.h); the price of the real row is at 0x08. */
typedef struct FclShopSkillInfo {
    u8 pad_00[2];       /* 0x00 */
    u16 personaId;          /* 0x02. Skill table index */
    u8 level;            /* 0x04 */
} FclShopSkillInfo;

/* Data of one row of the weapon fusion result list: the word at 0x18 is the item attribute word packed from the result item (its low byte selects the icon frame
 * pair, frame 2 * low byte + row), the halfword at 0x1c is the result item ID (zero dims the candidate). */
typedef struct FclShopSkillNode {
    u32 flags;                  /* 0x00. 0x10 dim, 0x40 current */
    u8 pad_04[0x10];            /* 0x04 */
    DatPersonaWork *persona;    /* 0x14 */
    union {
        u32 resultItemAttrs;        /* 0x18. Written as a word by the persona list, read as a byte by the row draw */
        struct {
            u8 resultIconIndex;         /* 0x18 */
            u8 pad_19[3];       /* 0x19 */
        };
    };
    s16 resultItemId;                 /* 0x1c */
} FclShopSkillNode;

struct FclShopBgLayer;
struct FclShopBgEvent;

/* Definition of one background layer of the shop BG manager: its callbacks, payload size and the draw task phase that renders it. */
typedef struct FclShopBgLayerDef {
    u32 (*advance)();   /* 0x00 */
    u32 (*draw)();      /* 0x04. Hands the layer to the draw task of its phase */
    s32 extraSize;      /* 0x08. Bytes of payload the layer needs after it */
    u32 flags;          /* 0x0c. Maestro loop/transition controls */
    u32 (*setup)();     /* 0x10. Only the Maestro layers set it; the manager calls it until it returns non-zero */
    s32 drawPhase;      /* 0x14. 0 low, 1 Maestro row, 2 HighLow, 3 node draw, 4 HighTop */
    const char* maestroPath; /* 0x18. Optional animation file */
} FclShopBgLayerDef;      /* 0x1c */

/* One event of a layout track: the layer `row` is started or stopped when the track frame reaches `frame`. */
typedef struct FclShopBgEvent {
    s32 frame;
    s16 row;
    s16 operation;
} FclShopBgEvent;

typedef struct FclShopBgTrack {
    FclShopBgEvent* events;
    s32 count;
} FclShopBgTrack;

struct FclShopBgLayout {
    FclShopBgTrack* tracks; /* 0x00 */
    s32 trackCount;            /* 0x04 */
    FclShopBgLayerDef *def;      /* 0x08 */
    s32 count;                 /* 0x0c */
};

/* Live state of one layer of the BG manager. */
typedef struct FclShopBgLayer {
    u32 flags;                  /* 0x00. 1: row is active */
    s32 frame;                  /* 0x04 */
    FclShopBgLayerDef *def;       /* 0x08 */
    void *extra;                /* 0x0c. Payload that follows the row, if its def has one */
} FclShopBgLayer;

/* 24 item ids copied to the stack before a search. */
typedef struct FclShopIdTable24 {
    s16 id[24];
} FclShopIdTable24;

/* Data of one row of the Persona picker list: flags and the Persona record. */
typedef struct FclShopSkillPickNode {
    u32 flags;                  /* 0x00 */
    FclShopSkillInfo *persona;     /* 0x04 */
} FclShopSkillPickNode;

/* View of the shared 0x58-byte shop list work area (nmCmdListCreate). Mask 1 in flags, set by
 * fclShopListHideCursor and cleared by fclShopListShowCursor, suppresses the cursor sprite while SHOWN and
 * the selected look in fclShopDrawListRow. The fading cursor sprite ignores it. In FclShopSlideWork,
 * listKind (+6) is mode and originX/Y (+0x28) start pose. Pharmacy BUY and SELL fade in over 20 frames and
 * out over 10. For fadeFrame f = 1..4, panelX = -160 + 40 * f; rows stagger separately. */
typedef struct FclShopListWork {
    u32 flags;          /* 0x00 */
    s16 shopMode;         /* 0x04. Shop mode (stored by the list creators, indexes the sprite tables) */
    s16 listKind;           /* 0x06. Shop mode (>= 0) for the buy lists, -1 equipment/sell, -2/-3 trade, -4 fusion base, -5 fusion Persona */
    u8 pad_08[0x20];    /* 0x08 */
    s16 originX;        /* 0x28 */
    s16 originY;        /* 0x2a */
} FclShopListWork;

/* Consumable definition of the item database. */
typedef struct FclShopConsumableDef {
    u32 categoryMask;   /* 0x00 */
    u32 useClass;         /* 0x04 */
    u32 skillId;         /* 0x08 */
    u32 price;          /* 0x0c */
} FclShopConsumableDef;

typedef struct FclShopPanelPose {
    s16 x;
    s16 y;
    u8 pad_04[8];
    s16 alpha;
} FclShopPanelPose;

/* Work of the sliding panel menus: offsets of the panel pieces animated per frame. */
typedef struct FclShopSlideWork {
    u8 pad_00[6];           /* 0x00 */
    s16 mode;               /* 0x06 */
    u8 pad_08[0x20];        /* 0x08 */
    FclShopPanelPose pose;  /* 0x28 */
    u8 pad_36[2];           /* 0x36 */
    s16 panelX;             /* 0x38 */
    s16 panelY;             /* 0x3a */
    u8 pad_3c[8];           /* 0x3c */
    s16 panelAlpha;         /* 0x44 */
    u8 pad_46[2];           /* 0x46 */
    s16 tiltOffsetX;        /* 0x48 */
    s16 tilt;               /* 0x4a */
    u8 pad_4c[4];           /* 0x4c */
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
    s16 requestId;       /* 0x04 */
    s16 state;      /* 0x06. 0 locked, 1 can buy, 2 not offered, 3 owned */
} FclShopSlotNode;

/* Quantity picker of the buy menu: flag 8 when at the maximum, flag 0x10 when at the minimum. */
typedef struct FclShopQuantity {
    u32 flags;          /* 0x00. 1 active, 2 buying, 4 selling */
    s16 state;          /* 0x04. Picker phase */
    s16 frame;          /* 0x06. Slide or fade counter */
    s32 value;          /* 0x08 */
    FclShopItem item;   /* 0x0c. Selected item and its unit price */
    u8 pad_28[2];       /* 0x28 */
    s16 alpha;          /* 0x2a. Panel opacity */
    s16 upAlpha;        /* 0x2c. Increase-arrow opacity */
    s16 downAlpha;      /* 0x2e. Decrease-arrow opacity */
} FclShopQuantity;

typedef struct FclShopQuantityPanel {
    FclShopQuantity quantity;
    s16 x;             /* 0x30. Animated offset */
    s16 y;             /* 0x32 */
} FclShopQuantityPanel;

u32 fclShopQuantityPanelDraw(FclShopQuantityPanel *panel);

typedef char FclShopQuantitySizeCheck[(sizeof(FclShopQuantity) == 0x30) ? 1 : -1];
typedef char FclShopQuantityPanelSizeCheck[(sizeof(FclShopQuantityPanel) == 0x34) ? 1 : -1];

void fclShopQuantitySetItem(FclShopQuantity *quantity, FclShopItem *item);
void fclShopQuantityOpen(FclShopQuantity *quantity, u32 selling);
int fclShopQuantityPanelUpdate(FclShopQuantityPanel *panel);
u32 fclShopRemoveItem(FclShopItem *item, s32 amount);
u32 fclShopRefreshSellRow(NmContext *ctx, NmNode *selected);

/* Data of one fading row of a list (0x10 bytes); rows that finish fading are removed from the list. */
typedef struct FclShopFadeRow {
    u8 pad_00[4];       /* 0x00 */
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
    u8 pad_00[0x10];    /* 0x00 */
    s32 type;           /* 0x10 */
    s16 x;              /* 0x14 */
    s16 y;              /* 0x16 */
    u8 pad_18[0x0e];    /* 0x18 */
    s16 alpha;          /* 0x26 */
} FclShopSpriteNode;

/* Parameters fclShopBookListDrawPanel hands to its sprite-list callbacks. */
typedef struct FclShopDrawData {
    u32 x;                          /* 0x00 */
    u32 y;                          /* 0x04 */
    u16 alpha;                      /* 0x08 */
    u8 pad_0a[2];                   /* 0x0a */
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
    u8 pad_14[4];         /* 0x14 */
    s32 cursorLocked;     /* 0x18 */
    FclPanelStream *spriteList; /* 0x1c */
    FclPanelStream *selectList; /* 0x20 */
    u32 unused24; // 0x24. Only fclShopCreateBookList stores the compendium completion percent here, nothing reads it (the count text calls datGetCompendiumCompletionPercent again)
} FclShopDrawWork;

NmContext *fclShopCreateBookList(s32 shopMode, s32 mode);
u32 fclShopBookListUpdateDetail(NmContext *ctx);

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
    FclPanelStream *result; /* 0x08 */
} FclShopGatedNode;

/* Record of the equipment database; the layout depends on the category datGetItemRecord reports. */
typedef union FclShopDbRecord {
    u32 word[8];
    u16 half[16];
} FclShopDbRecord;

/* Row of a table of items a shop can offer (0x0e bytes). */
typedef struct FclShopOfferRow {
    s16 id;             /* 0x00. Item id, 0 for none */
    s16 unused02;         /* 0x02 */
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
    FclPanelStream *result; /* 0x08. Result stream */
} FclShopPosMeta;

#endif

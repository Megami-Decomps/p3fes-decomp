#ifndef EVENT_FCL_FCLCOMBINETYPES_H
#define EVENT_FCL_FCLCOMBINETYPES_H

#include "type.h"
#include "nmSequence.h"
#include "Event/Fcl/fclCombineEffect.h"
#include "Event/Fcl/fclCombineIds.h"

typedef struct KwlnTask KwlnTask;
#include "Main/Battle/Data/datPersonaTypes.h"

typedef struct FclPanelStream FclPanelStream;
typedef struct KwlnTask KwlnTask;

/* The node list a panel stream owns and the stream itself (a list and the work of the owner that created it). */
struct FclPanelStream {
    NmContext* list;                  /* 0x000 */
    void* work;                         /* 0x004. Opaque owner work */
};

// Head of the work area the fusion nodes start with
typedef struct FclCombineWork {
    s32 result;  /* 0x00 */
    u32 flags;   /* 0x04 */
    s32 unused0008;  /* 0x08 */
    s32 pad_0c;  /* 0x0c */
    s32 pad_10;  /* 0x10 */
    s32 pad_14;  /* 0x14 */
} FclCombineWork;

// The same head as the LOAD node of the fusion screen sees it (fclCombineLoadNodeInit / fclCombineLoadNodeUpdate)
typedef struct FclCombineLoadWork {
    u8 pad_00[4];
    s32 phase;            /* 0x04. 0 starts a request, 1 polls it */
    s32 unused08;         /* 0x08. Only fclCombineLoadNodeInit zeroes it, nothing reads it */
    s32 step;             /* 0x0c. Index into sFclCombineLoadSteps */
} FclCombineLoadWork;

// Work of the fusion list's top-level node.
typedef struct FclCombineArc FclCombineArc;

typedef struct FclCombineRootListWork {
    s32 result;           /* 0x00 */
    u32 flags;            /* 0x04 */
    NmContext *list;      /* 0x08 */
    s32 pad_0c;           /* 0x0c */
    FclCombineArc *arc; /* 0x10 */
    FclPanelStream *resultStream; /* 0x14 */
} FclCombineRootListWork;

// Reference to the current list entry: the work of the RootList node
typedef struct FclListRef {
    FclCombineRootListWork* item; /* 0x00 */
} FclListRef;

/* Starts the fade-out of the large card of the highlighted menu entry (fclCombine.c). */
void fclCombineRootListFadeOutCard(FclCombineRootListWork* item, s32 choiceIndex, s32 slotIndex);

// Entry of the deck the fusion screen is working on
typedef DatPersonaWork FclCombineEntry;

// Work area of the fusion node that keeps a large state block
typedef struct FclList FclList;

typedef struct FclCombineSpreadWork {
    u32 flags;                         /* 0x000. FCL_SESSION_* */
    u32 state;                         /* 0x004. FclCombineSpreadState */
    s32 spread;                        /* 0x008. FclCombineSpread */
    u8 pad_0c[0x390];                  /* 0x00c */
    FclList *deck;                     /* 0x39c */
    DatPersonaWork resultPersona;            /* 0x3a0 */
    struct HCdvd *brpBaseRequest;       /* 0x3d4 */
    void *brpBaseData;                  /* 0x3d8 */
    s32 bonusExp;                      /* 0x3dc */
    s32 initialBonusExp;               /* 0x3e0 */
    s32 initialExp;                    /* 0x3e4 */
    s32 targetExp;                     /* 0x3e8 */
    s32 expFrame;                      /* 0x3ec */
    s32 expStep;                       /* 0x3f0 */
    KwlnTask *effectTask;              /* 0x3f4 */
    FclCombineSummary summary;         /* 0x3f8 */
} FclCombineSpreadWork;

typedef char FclCombineSpreadWorkSizeCheck[sizeof(FclCombineSpreadWork) == 0x410 ? 1 : -1];

// Work area of the fusion list node
typedef struct FclCombineRootWork {
    s32 result;        /* 0x00 */
    u32 flags;         /* 0x04 */
    FclListRef* list;  /* 0x08 */
} FclCombineRootWork;

// Slot of the fusion screen's persona table (12 slots, 0xc bytes each)
typedef struct FclCombineSlot {
    u32 flags;                    /* 0x00 */
    FclCombineEntry* persona;     /* 0x04 */
    struct DatPersonaTableEntry* table;  /* 0x08 */
} FclCombineSlot;

// Work area of the fusion screen task (0xe0 bytes, created with nmSeqAllocContext)
typedef struct FclCombineMain {
    u32 flags;        /* 0x00. FCL_COMBINE_MAIN_*: 0x1 the EXP award / level-up pages are running (set in SPREAD state 30), 0x2 set by the draw task while it draws the front panels */
    u8 pad_04[4];     /* 0x04 */
    s32 state;        /* 0x08. FclCombineState */
    s32 spread;       /* 0x0c. FclCombineSpread: the chosen fusion kind */
    s32 selectedSpreadEntry; /* 0x10. One-based selection in the spread menu */
    NmNode *nodes[6]; /* 0x14. Child nodes, indexed by FclCombineNodeKind minus one */
    FclCombineSlot slots[12]; /* 0x2c. Available personas */
    struct HCdvd *packageRequest; /* 0xbc */
    void *package;               /* 0xc0 */
    struct HCdvd *messageRequest; /* 0xc4 */
    struct BmdHeader *message; /* 0xc8 */
    KwlnTask *mainTask; /* 0xcc. First of the three child tasks */
    KwlnTask *personaPanel; /* 0xd0 */
    FclPanelStream *panelStream; /* 0xd4 */
    struct HCdvd *brpBaseRequest;  /* 0xd8 */
    void *brpBaseData;             /* 0xdc */
} FclCombineMain;

typedef char FclCombineMainSizeMustBeE0[sizeof(FclCombineMain) == 0xe0 ? 1 : -1];

void fclCombinePlayScreenPanel(FclCombineMain *bank, s32 preset, s32 phase);
void fclCombineLoadNodeStart(FclCombineMain *owner);
s32 fclCombineLoadNodeTakeResult(FclCombineMain *owner);
NmNode *fclCombineRootNodeStart(FclCombineMain *owner);
s32 fclCombineRootNodeTakeResult(FclCombineMain *owner);
NmNode *fclCombineSpreadNodeStart(FclCombineMain *owner, s32 spread);
s32 fclCombineSpreadNodeTakeResult(FclCombineMain *owner);
NmNode *fclCombineHelpNodeStart(FclCombineMain *owner);
s32 fclCombineHelpNodeTakeResult(FclCombineMain *owner);
s32 fclCombineFillStockSlots(FclCombineSlot *slots);
s16 datFindSocialLinkByArcana(s16 arcana);
s8 FUN_0016dba0(s16 socialLink);
s32 fclCombineCalcSocialLinkBonusExp(s32 socialLink, s32 level);
u8* fclCombineGetSocialLinkName(s32 socialLink);
u32 fclCombineGetTrianglePartnerMask(FclCombineSlot *slots, s32 indexB, s32 indexC);
u32 fclCombineHasUnlockedRecipe(FclCombineSlot *slots, s32 spread);
u32 fclCombineHasCompleteRecipe(FclCombineSlot *slots, s32 spread);
const char *fclCombineGetSpreadName(s32 spread);
char* fclCombineGetSkillRankMap(void);

// Slot of the bank manager's table (0x14 bytes)
typedef struct FclBankSlot {
    s16 flags;       /* 0x00. 1 used, 2 request pending, 4 ready, 8 done, 0x20 shares an owner */
    s16 state;       /* 0x02 */
    u32 info;        /* 0x04. High half: owner */
    s16 id;          /* 0x08 */
    u8 pad_0a[6];    /* 0x0a */
    s16 fadeFrame;   /* 0x10 */
    u8 pad_12[2];    /* 0x12 */
} FclBankSlot;

typedef struct FclBankTable {
    struct KwlnTask* task;    /* 0x00 the bank manager task (fmGslContBootInitMessageSystems stores it) */
    FclBankSlot slots[3];     /* 0x04 */
} FclBankTable;

/* The bank list context (007ce680, nmListAllocContext(0x40)): its work is the FclBankTable, the nodes of its list carry the loading banks. */
extern NmContext* gFclBankManager;
static inline FclBankTable* fclBankTable(NmContext* manager)
{
    return manager->work;
}

// Row of the story-flag rules for fusion results (8 bytes)
typedef struct FclCombineRule {
    u32 flagId;   /* 0x00 */
    s16 personaId;       /* 0x04. Persona the rule applies to */
    s16 bits;     /* 0x06. 1: flag must be set, 2: flag unlocks the persona */
} FclCombineRule;

// Recipes of one fusion kind
// Row of a fusion recipe table (0x20 bytes)
typedef struct FclRecipeIngredient {
    s16 id : 10;
    s16 pad_bit10 : 4;
    s16 category : 1;
    s16 required : 1;
} FclRecipeIngredient;

typedef struct FclRecipeRequirements {
    u8 unused00[4];
    FclRecipeIngredient entries[8];
} FclRecipeRequirements;

typedef struct FclCombineRecipe {
    u16 resultId;                       /* 0x00. 0 for an unused row */
    u8 pad_02[2];                       /* 0x02 */
    FclRecipeRequirements requirements; /* 0x04 */
    u16 skills[4];                      /* 0x18. Result bonus skills */
} FclCombineRecipe;

typedef char FclCombineRecipeSize[(sizeof(FclCombineRecipe) == 0x20) ? 1 : -1];

typedef struct FclRecipeSet {
    FclCombineRecipe* recipes; /* 0x00 */
    s32 count;                 /* 0x04 */
} FclRecipeSet;

// Ingredients matched for one recipe (0x28 bytes)
typedef struct FclCombineMatch {
    u32 flags;                    /* 0x00 */
    FclCombineRecipe* recipe;     /* 0x04 */
    FclCombineEntry* personas[8]; /* 0x08 */
} FclCombineMatch;

// Persona produced by a fusion plus what it inherited from the ingredients (0x54 bytes)
typedef struct FclCombineResult {
    u32 flags;                              /* 0x00. FCL_RESULT_*: 0x2 level above the hero's, 0x4 special-recipe result (0x8 / 0x10 are tested but never set) */
    DatPersonaWork persona;                 /* 0x04 */
    u8 statGain[PERSONA_STAT_MAX];          /* 0x38. Natural stat points over the fusion's base persona */
    u16 inherited[PERSONA_MAX_SKILLS];      /* 0x3e. Skills the persona has beyond the base persona, 0 for none */
    u8 pad4e[2];                            /* 0x4e */
    s32 bonusExperience;                    /* 0x50 */
} FclCombineResult;

// Fusion record handed to the result checks
u32 fclCombineMakeAccidentPersona(FclCombineResult *output,FclCombineResult *base,void *party);
u32 fclCombineMakeWildCard(FclCombineResult* result, FclCombineResult* base, u16* partyIds);
u32 fclCombineCommitResult(FclCombineResult* result, DatPersonaWork** inputs, s32 count);

// Work behind a fusion list item (0x8c bytes)
typedef struct FclCombineItemWork {
    u32 pad_00;       /* 0x00 */
    u32 partnerMask;        /* 0x04 */
    /* Stock reference or null on ingredient rows. An incomplete recipe row can instead point to its own
     * preview at +0x10. Shared offsets do not make the entire node views interchangeable. */
    void* persona;     /* 0x08 */
    u8 pad_0c[4];     /* 0x0c */
    DatPersonaWork resultPreview; /* 0x10. Filled by fclCombineFuse */ // Provisional name: it overlaps the persona of the fusion node data so it may be a plain copy of that record and not a separate preview object
    u8 pad_44[0x1c];  /* 0x44 */
    FclPanelStream *panels; /* 0x60 */
    FclCombineMatch match; /* 0x64 */
} FclCombineItemWork;

typedef struct Model Model;

// Head of the work area of the bank manager's task
typedef struct FclBankTaskWork {
    u8 pad_00[0x18]; /* 0x00 */
    Model* child;    /* 0x18. The model the task streams in, 0 for none */
} FclBankTaskWork;

/* Fusion-list work object (defined in fclCombineMisc.c). Declared here because fclRowMenuPlayPanel,
 * the fusion-list dispatcher, takes one and the shop list code calls it. */
/* Panel stream of a fusion list (defined in fclCombineList.c); fclPanelStreamForEach walks it. */

/* Row of the persona/skill table at 0x007ce420 (0x0e bytes). The byte at +0x02 is read under four
 * names across the Fcl code: arcana and variant_count for the persona table, draw_variant for the
 * fusion list draw and element for the shop skill list - one byte, one union. */
/* Glyph record of the text tables (0x11 bytes): the shop BG manager advances a pointer to one of
 * these by whole records, fclCombineList indexes an array of pointers to them. */
struct FclGlyphSet {
    u8 glyphs[0x11];                      /* 0x000 */
};
typedef struct FclGlyphSet FclGlyphSet;

/* Work of the fusion selection list: the constructors and dispatcher share this record. */
typedef struct FclSelection FclSelection;
typedef struct FclTaskLink FclTaskLink;
typedef struct FclNodeMeta FclNodeMeta;
typedef struct FclNodeData FclNodeData;
typedef struct FclResourceNode FclResourceNode;
typedef struct FclPanelNode FclPanelNode;
typedef struct FclNodeValueStorage FclNodeValueStorage;

struct FclSelection {
    u32 flags;                            /* 0x000. FCL_CONFIRM_* */
    u32 state;                            /* 0x004 */
    u8 pad08[4];                        /* 0x008 */
    s32 current_choice_index;             /* 0x00c */
    DatPersonaWork** choice_list;        /* 0x010 */
    s32 result_choice_index;              /* 0x014 */
    FclCombineResult fusion;               /* 0x018 */
    DatPersonaWork result_detail;        /* 0x06c */
    KwlnTask* statusPanel;                        /* 0x0a0 */
    s32 bonus_experience;                 /* 0x0a4 */
};

typedef char FclSelectionSizeMustBeA8[
    sizeof(FclSelection) == 0xa8 ? 1 : -1
];
typedef char DatPersonaWorkSizeMustBe34[
    sizeof(DatPersonaWork) == 0x34 ? 1 : -1
];
typedef char FclCombineResultSizeMustBe54[
    sizeof(FclCombineResult) == 0x54 ? 1 : -1
];

/* Ingredient picker: picked points into embedded_values, one stock pointer per required ingredient.
 * The active confirmation screen (confirm) borrows picked and copies the current result. */
struct FclList {
    u32 flags;                         /* 0x000. FCL_LIST_* */
    s32 spread;                          /* 0x004. FclCombineSpread */
    s16 state;                         /* 0x008 */
    u16 state_pad;                     /* 0x00a */
    s32 ingredientCount;                      /* 0x00c */
    s32 pickedCount;                          /* 0x010 */
    NmContext* list;                    /* 0x014 */
    DatPersonaWork** picked;             /* 0x018 */ // Provisional name: picked is the plural of a pointer array so it names the content and the pointer may also hold the embedded values
    FclCombineResult fusion;               /* 0x01c */
    KwlnTask* statusPanel;                        /* 0x070 */
    FclSelection confirm;               /* 0x074 */ // Provisional name: the name depends on the FclSelection type being the confirm sub screen and not a generic selection
    FclCombineSlot slots[12];                /* 0x11c */
    FclPanelStream* panels;              /* 0x1ac */
    DatPersonaWork* embedded_values[1];  /* 0x1b0 */
};
typedef char FclListSizeMustBe1B4[
    sizeof(FclList) == 0x1b4 ? 1 : -1
];

typedef struct FclTextResourceNode FclTextResourceNode;
struct FclTaskLink {
    s32 id;
    u8 prefix[8];
    FclTaskLink* secondary_next;         /* 0x00c */
    FclTaskLink* next;                   /* 0x010 */
    FclNodeMeta* payload;               /* 0x014 */
    u8 suffix[8];
    FclTaskLink* tail_next;              /* 0x020 */
};


typedef union FclNodeMetaPayload FclNodeMetaPayload;
union FclNodeMetaPayload {
    FclNodeData* node_data;
    FclTextResourceNode* text_node;
};

struct FclNodeMeta {
    u8 pad_00[0xc];
    u32 index;                            /* 0x00c */
    u8 pad_10[0xc];
    FclNodeMetaPayload data;               /* 0x01c */
};

typedef struct FclFusionPreview {
    u32 flags;                     /* 0x00 */
    FclCombineRecipe *recipe;       /* 0x04 */
    DatPersonaWork *ingredients[1]; /* 0x08. Trailing slots, allocated by list capacity */
} FclFusionPreview;

struct FclNodeData {
    s32 value;                              /* 0x000 */
    u32 partnerMask;                        /* 0x004 */
    DatPersonaWork* persona;      /* 0x008 */
    FclCombineResult fusion;                 /* 0x00c */
    FclPanelStream* panels;       /* 0x060 */
    FclFusionPreview preview;               /* 0x064 */
};


/* The payload area of a panel-stream node.  What is in it belongs to the list that owns the node: the shop list keeps
 * a flag word here (this view), the fusion result panels two halfword counters (YFusionPosePayload, y_misc.c), and the
 * combine list copies 0x34-byte records in. */
struct FclNodeValueStorage {
    s32 values[1];                      /* 0x000 */
};

struct FclPanelNode {
    s32 value;                          /* 0x000 */
    NmNode* link;                       /* 0x004 */
    u32 flags;                          /* 0x008 */
    u32 phase;                       /* 0x00c. FclPanelNodePhase */
    s32 panelId;                   /* 0x010 */
    s16 current_x;                      /* 0x014 */
    s16 current_y;                      /* 0x016 */
    s16 startX;                       /* 0x018 */
    s16 startY;                       /* 0x01a */
    s16 endX;                 /* 0x01c */
    s16 endY;                 /* 0x01e */
    s16 angle;                      /* 0x020 */
    s16 startAngle;                       /* 0x022 */
    s16 endAngle;                    /* 0x024 */
    s16 alpha;                      /* 0x026 */
    s16 startAlpha;                       /* 0x028 */
    s16 endAlpha;                     /* 0x02a */
    s16 delay;                       /* 0x02c */
    u16 elapsed;                        /* 0x02e */
    u16 moveFrames;                        /* 0x030 */
    u8 pad32[2];                      /* 0x032 */
    void* value_storage;                /* 0x034 the payload, cast per owning list; points at inline_storage */
    FclNodeValueStorage inline_storage; /* 0x038 */
};

/* One motion record for a node in the panel stream; extraSize is the payload byte count. */
typedef struct FclPanelMotion {
    s32 panelId;                          /* 0x000 */
    s32 extraSize;     /* 0x004 */
    s16 x;                        /* 0x008 */
    s16 y;                        /* 0x00a */
    s16 endX;                        /* 0x00c */
    s16 endY;                        /* 0x00e */
    s16 angle;                        /* 0x010 */
    s16 endAngle;                        /* 0x012 */
    s16 alpha;                        /* 0x014 */
    s16 endAlpha;                        /* 0x016 */
    s16 delay;                        /* 0x018 */
    u16 moveFrames;                        /* 0x01a */
} FclPanelMotion;

typedef char FclPanelMotionSizeCheck[(sizeof(FclPanelMotion) == 0x1c) ? 1 : -1];

FclPanelNode *fclPanelStreamStartPanel(FclPanelStream *stream, s32 panelId, u32 extraSize);
FclPanelNode *fclPanelStreamApplyRecord(FclPanelNode *node, FclPanelMotion *record);

void fclCombineListPlayPanelGroup(FclList *work, u32 group, u32 mode);
void fclCombineListBuildIngredientRows(FclList *work);
void fclCombineListBuildRecipeRows(FclList *work);
/* The visitor of fclPanelStreamForEach: called once per node of the panel stream with the node's payload and the caller's context. */
typedef void (*FclResultCallback)(FclPanelStream* stream, void* payload, void* context);
void fclPanelStreamForEach(FclPanelStream* stream, FclResultCallback callback, void* context);

/* The NmContext of the fusion screen; fclCombineCreateContext creates it and its FclCombineMain is read through it. */
extern NmContext *gFclCombineContext; // 007ce684
extern char gFclBankAssertFormat[8]; // 007cd728. "[%s:%d]", the format of the failed-assert reports of fclBankManager
extern NmContext *gFclShopContext; // 007ce688. The facility shop's context: the parent of every shop window

#endif

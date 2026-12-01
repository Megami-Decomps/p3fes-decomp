#ifndef EVENT_FCL_FCLCOMBINETYPES_H
#define EVENT_FCL_FCLCOMBINETYPES_H

#include "type.h"
#include "nmSequence.h"
#include "Event/Fcl/fclCombineEffect.h"

typedef struct KwlnTask KwlnTask;
#include "Main/Battle/Data/datPersonaTypes.h"

typedef struct FclResultStream FclResultStream;
typedef struct KwlnTask KwlnTask;

/* The result-node list a stream owns and the stream itself (a list and the work of the owner that created it). */
typedef struct FclNodeList FclNodeList;
struct FclNodeList {
    u8 pad00[4];                      /* 0x000 */
    NmList nodes;                     /* 0x004. Intrusive result-node list */
};
struct FclResultStream {
    FclNodeList* list;                  /* 0x000 */
    void* work;                         /* 0x004. Opaque owner work */
};

// Head of the work area the fusion nodes start with
typedef struct FclCombineWork {
    s32 result;  /* 0x00 */
    u32 flags;   /* 0x04 */
    s32 unk_08;  /* 0x08 */
    s32 unk_0c;  /* 0x0c */
    s32 unk_10;  /* 0x10 */
    s32 unk_14;  /* 0x14 */
} FclCombineWork;

// Work of the fusion list's top-level node.
typedef struct FclNodeListContext FclNodeListContext;

typedef struct FclCombineMainListWork {
    s32 result;           /* 0x00 */
    u32 flags;            /* 0x04 */
    NmContext *list;      /* 0x08 */
    s32 unk_0c;           /* 0x0c */
    FclNodeListContext *animation; /* 0x10 */
    FclResultStream *resultStream; /* 0x14 */
} FclCombineMainListWork;

// Entry of the fusion list screen
typedef struct FclListItem {
    u8 unk_00[4];   /* 0x00 */
    u32 flags;      /* 0x04 */
    NmContext* task; /* 0x08. List context */
    s32 unk_0c;     /* 0x0c */
    FclNodeListContext *animation; /* 0x10 */
} FclListItem;

// Reference to the current list entry
typedef struct FclListRef {
    FclListItem* item; /* 0x00 */
} FclListRef;

// Entry of the deck the fusion screen is working on
typedef DatPersonaWork FclCombineEntry;

// Work area of the fusion node that keeps a large state block
typedef struct FclList FclList;

typedef struct FclCombineBigWork {
    u32 flags;                         /* 0x000 */
    u32 state;                         /* 0x004 */
    s32 spread;                        /* 0x008 */
    u8 unk_0c[0x390];                  /* 0x00c */
    FclList *deck;                     /* 0x39c */
    DatPersonaWork persona;            /* 0x3a0 */
    struct HCdvd *resultRequest;       /* 0x3d4 */
    void *resultData;                  /* 0x3d8 */
    s32 bonusExp;                      /* 0x3dc */
    s32 initialBonusExp;               /* 0x3e0 */
    s32 initialExp;                    /* 0x3e4 */
    s32 targetExp;                     /* 0x3e8 */
    s32 expFrame;                      /* 0x3ec */
    s32 expStep;                       /* 0x3f0 */
    KwlnTask *effectTask;              /* 0x3f4 */
    FclCombineSummary summary;         /* 0x3f8 */
} FclCombineBigWork;

typedef char FclCombineBigWorkSizeCheck[sizeof(FclCombineBigWork) == 0x410 ? 1 : -1];

// Work area of the fusion list node
typedef struct FclCombineListWork {
    s32 result;        /* 0x00 */
    u32 flags;         /* 0x04 */
    FclListRef* list;  /* 0x08 */
} FclCombineListWork;

// Work area of the fusion bank screen task (0xe0 bytes, created with FUN_003c5180)
// Slot of the fusion screen's persona table (12 slots, 0xc bytes each)
typedef struct FclCombineSlot {
    u32 flags;                    /* 0x00 */
    FclCombineEntry* persona;     /* 0x04 */
    struct DatPersonaTableEntry* table;  /* 0x08 */
} FclCombineSlot;

typedef struct FclBankWork {
    u32 flags;        /* 0x00. Bit 1: the bank list is running */
    u8 unk_04[4];     /* 0x04 */
    s32 state;        /* 0x08. Phase of the fusion screen */
    s32 spread;       /* 0x0c. Chosen fusion mode */
    s32 selectedSpreadEntry; /* 0x10. One-based selection in the spread menu */
    NmNode *nodes[6]; /* 0x14. Child nodes, indexed by kind minus one */
    FclCombineSlot slots[12]; /* 0x2c. Available personas */
    struct HCdvd *packageRequest; /* 0xbc */
    void *package;               /* 0xc0 */
    struct HCdvd *messageRequest; /* 0xc4 */
    struct BmdHeader *message; /* 0xc8 */
    KwlnTask *listTask; /* 0xcc. First of the three child tasks */
    KwlnTask *personaPanel; /* 0xd0 */
    FclResultStream *list; /* 0xd4 */
    struct HCdvd *resultRequest;  /* 0xd8 */
    void *resultData;             /* 0xdc */
} FclBankWork;

typedef char FclBankWorkSizeMustBeE0[sizeof(FclBankWork) == 0xe0 ? 1 : -1];

void FUN_003d06d0(FclBankWork *bank, s32 preset, s32 phase);
void FUN_003d25c0(FclBankWork *owner);
s32 fclCombine003d2640(FclBankWork *owner);
NmNode *FUN_003d2c10(FclBankWork *owner);
s32 fclCombine003d2ce0(FclBankWork *owner);
NmNode *FUN_003d3b70(FclBankWork *owner, s32 spread);
s32 fclCombine003d3c20(FclBankWork *owner);
NmNode *FUN_003d4de0(FclBankWork *owner);
s32 fclCombine003d4e90(FclBankWork *owner);
s32 FUN_003d5cd0(FclCombineSlot *slots);
s16 func_0016deb0(s16 arcana);
s8 FUN_0016dba0(s16 index);
s32 FUN_003d58c0(s32 socialLink, s32 level);
u8* fclCombineMisc003d58a0(s32 socialLink);
u32 FUN_003d8370(FclCombineSlot *slots, s32 indexB, s32 indexC);
u32 FUN_003d84c0(FclCombineSlot *slots, s32 spread);
u32 FUN_003d8630(FclCombineSlot *slots, s32 spread);
const char *fclCombineMisc003d5850(s32 spreadCount);
char* fclCombineMisc003d5c90(void);

// Slot of the bank manager's table (0x14 bytes)
typedef struct FclBankSlot {
    s16 flags;       /* 0x00. 1 used, 2 request pending, 4 ready, 8 done, 0x20 shares an owner */
    s16 state;       /* 0x02 */
    u32 info;        /* 0x04. High half: owner */
    s16 id;          /* 0x08 */
    u8 unk_0a[6];    /* 0x0a */
    s16 fadeFrame;   /* 0x10 */
    u8 unk_12[2];    /* 0x12 */
} FclBankSlot;

typedef struct FclBankTable {
    struct KwlnTask* task;    /* 0x00 the bank manager task (func_003b4ee0 stores it) */
    FclBankSlot slots[3];     /* 0x04 */
} FclBankTable;

typedef struct FclBankNode FclBankNode;
struct FclBankNode {
    u8 unk_00[0x10];   /* 0x00 */
    FclBankNode* next; /* 0x10 */
    void *item;        /* 0x14 */
};

typedef struct FclBankManager {
    u8 unk_00[4];          /* 0x00 */
    FclBankNode* nodes;    /* 0x04 */
    u8 unk_08[8];          /* 0x08 */
    s32 unk_10;            /* 0x10. Word FUN_003d3050 stores from the fused node */
    u8 unk_14[0x10];       /* 0x14 */
    FclBankTable* table;   /* 0x24 */
} FclBankManager;

// Row of the story-flag rules for fusion results (8 bytes)
typedef struct FclCombineRule {
    u32 flagId;   /* 0x00 */
    s16 id;       /* 0x04. Persona the rule applies to */
    s16 bits;     /* 0x06. 1: flag must be set, 2: flag unlocks the persona */
} FclCombineRule;

// Recipes of one fusion kind
// Row of a fusion recipe table (0x20 bytes)
typedef struct FclRecipeIngredient {
    s16 id : 10;
    s16 reserved : 4;
    s16 category : 1;
    s16 required : 1;
} FclRecipeIngredient;

typedef struct FclRecipeRequirements {
    u8 unk_00[4];
    FclRecipeIngredient entries[8];
} FclRecipeRequirements;

typedef struct FclCombineRecipe {
    u16 resultId;                       /* 0x00. 0 for an unused row */
    u8 unk_02[2];                       /* 0x02 */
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
    u32 flags;                              /* 0x00. 2: level above the player's, 4: skill-inheriting fusion */
    DatPersonaWork persona;                 /* 0x04 */
    u8 statGain[PERSONA_STAT_MAX];          /* 0x38. Natural stat points over the fusion's base persona */
    u16 inherited[PERSONA_MAX_SKILLS];      /* 0x3e. Skills the persona has beyond the base persona, 0 for none */
    u8 pad4e[2];                            /* 0x4e */
    s32 bonusExperience;                    /* 0x50 */
} FclCombineResult;

// Fusion record handed to the result checks
u32 FUN_003d6f80(FclCombineResult *output,FclCombineResult *base,void *party);
u32 FUN_003d71d0(FclCombineResult* result, FclCombineResult* base, u16* partyIds);
u32 FUN_003d8080(FclCombineResult* result, DatPersonaWork** inputs, s32 count);

// Work behind a fusion list item (0x8c bytes)
typedef struct FclCombineItemWork {
    u32 unk_00;       /* 0x00 */
    u32 state;        /* 0x04 */
    void* record;     /* 0x08 */
    u8 unk_0c[4];     /* 0x0c */
    DatPersonaWork recordData; /* 0x10. Filled by FUN_003d6910 */
    u8 unk_44[0x1c];  /* 0x44 */
    FclResultStream *list; /* 0x60 */
    FclCombineMatch match; /* 0x64 */
} FclCombineItemWork;

typedef struct Model Model;

// Head of the work area of the bank manager's task
typedef struct FclBankTaskWork {
    u8 unk_00[0x18]; /* 0x00 */
    Model* child;    /* 0x18. The model the task streams in, 0 for none */
} FclBankTaskWork;

/* Fusion-list work object (defined in fclCombineMisc.c). Declared here because FUN_003d9820,
 * the fusion-list dispatcher, takes one and the shop list code calls it. */
/* Result stream of a fusion list (defined in fclCombineList.c); FUN_003e0680 walks it. */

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
typedef struct FclAnimationNode FclAnimationNode;
typedef struct FclNodeValueStorage FclNodeValueStorage;

struct FclSelection {
    u32 flags;                            /* 0x000 */
    u32 state;                            /* 0x004 */
    u8 pad08[4];                        /* 0x008 */
    s32 current_choice_index;             /* 0x00c */
    DatPersonaWork** choice_list;        /* 0x010 */
    s32 result_choice_index;              /* 0x014 */
    FclCombineResult fusion;               /* 0x018 */
    DatPersonaWork result_detail;        /* 0x06c */
    KwlnTask* ui;                        /* 0x0a0 */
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

struct FclList {
    u32 flags;                         /* 0x000 */
    s32 mode;                          /* 0x004 */
    s16 state;                         /* 0x008 */
    u16 state_pad;                     /* 0x00a */
    s32 capacity;                      /* 0x00c */
    s32 used;                          /* 0x010 */
    NmContext* list;                    /* 0x014 */
    DatPersonaWork** values;             /* 0x018 */
    FclCombineResult fusion;               /* 0x01c */
    KwlnTask* ui;                        /* 0x070 */
    FclSelection selection;               /* 0x074 */
    FclCombineSlot slots[12];                /* 0x11c */
    FclResultStream* result;              /* 0x1ac */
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
    u8 unk_00[0xc];
    u32 index;                            /* 0x00c */
    u8 unk_10[0xc];
    FclNodeMetaPayload data;               /* 0x01c */
};

typedef struct FclFusionPreview {
    u32 flags;                     /* 0x00 */
    FclCombineRecipe *recipe;       /* 0x04 */
    DatPersonaWork *ingredients[1]; /* 0x08. Trailing slots, allocated by list capacity */
} FclFusionPreview;

struct FclNodeData {
    s32 value;                              /* 0x000 */
    FclNodeData* record;                    /* 0x004 */
    DatPersonaWork* selection_detail;      /* 0x008 */
    FclCombineResult fusion;                 /* 0x00c */
    FclResultStream* callback_target;       /* 0x060 */
    FclFusionPreview preview;               /* 0x064 */
};


/* The payload area of a result-stream node.  What is in it belongs to the list that owns the node: the shop list keeps
 * a flag word here (this view), the fusion result panels two halfword counters (YFusionPosePayload, y_misc.c), and the
 * combine list copies 0x34-byte records in. */
struct FclNodeValueStorage {
    s32 values[1];                      /* 0x000 */
};

struct FclAnimationNode {
    s32 value;                          /* 0x000 */
    NmNode* link;                       /* 0x004 */
    u32 flags;                          /* 0x008 */
    u32 field_0c;                       /* 0x00c */
    s32 source_value;                   /* 0x010 */
    s16 current_x;                      /* 0x014 */
    s16 current_y;                      /* 0x016 */
    s16 target_x;                       /* 0x018 */
    s16 target_y;                       /* 0x01a */
    s16 interpolated_x;                 /* 0x01c */
    s16 interpolated_y;                 /* 0x01e */
    s16 current_z;                      /* 0x020 */
    s16 target_z;                       /* 0x022 */
    s16 requested_z;                    /* 0x024 */
    s16 current_w;                      /* 0x026 */
    s16 target_w;                       /* 0x028 */
    s16 endpoint_w;                     /* 0x02a */
    s16 duration;                       /* 0x02c */
    u16 elapsed;                        /* 0x02e */
    u16 divisor;                        /* 0x030 */
    u8 pad32[2];                      /* 0x032 */
    void* value_storage;                /* 0x034 the payload, cast per owning list; points at inline_storage */
    FclNodeValueStorage inline_storage; /* 0x038 */
};

/* One preset for a node in the result stream; extraSize is the payload byte count. */
typedef struct FclAnimationResultRecord {
    s32 value;                          /* 0x000 */
    s32 extraSize;     /* 0x004 */
    s16 field08;                        /* 0x008 */
    s16 field0a;                        /* 0x00a */
    s16 field0c;                        /* 0x00c */
    s16 field0e;                        /* 0x00e */
    s16 field10;                        /* 0x010 */
    s16 field12;                        /* 0x012 */
    s16 field14;                        /* 0x014 */
    s16 field16;                        /* 0x016 */
    s16 field18;                        /* 0x018 */
    u16 field1a;                        /* 0x01a */
} FclAnimationResultRecord;

typedef char FclAnimationResultRecordSizeCheck[(sizeof(FclAnimationResultRecord) == 0x1c) ? 1 : -1];

FclAnimationNode *FUN_003dffc0(FclResultStream *stream, s32 value, u32 extraSize);
FclAnimationNode *fclCombineList003df100(FclAnimationNode *node, FclAnimationResultRecord *result);

void FUN_003d8850(FclList *work, u32 command, u32 mode);
void FUN_003d9cc0(FclList *work);
void FUN_003d9ea0(FclList *work);
/* The visitor of FUN_003e0680: called once per node of the result stream with the node's payload and the caller's context. */
typedef void (*FclResultCallback)(FclResultStream* stream, void* payload, void* context);
void FUN_003e0680(FclResultStream* stream, FclResultCallback callback, void* context);

/* The NmContext of the bank (fusion) screen; fclBankManager.c creates it and its FclBankWork is read through it. */
extern NmContext *gFclBankContext; // 007ce684
extern char gFclBankAssertFormat[8]; // 007cd728. "[%s:%d]", the format of the failed-assert reports of fclBankManager
extern NmContext *gFclShopContext; // 007ce688. The facility shop's context: the parent of every shop window

#endif

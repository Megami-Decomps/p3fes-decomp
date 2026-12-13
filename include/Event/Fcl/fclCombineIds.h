#ifndef EVENT_FCL_FCLCOMBINEIDS_H
#define EVENT_FCL_FCLCOMBINEIDS_H

/* Ids and states of the Velvet Room fusion screen (fclBankManager.c, fclCombine.c, fclCombineList.c, fclCombineMisc.c).
 *
 * Names and evidence: the w2-fclcomb enum proposals and their independent review (docs/notes/recovery-inventory-51.md).
 * Message ids are record indices of msg_combine.bmd (FACILITY/FCL_COMBINE.PAK on the disc): the argument of
 * nmMesWindowRequestCurrentMessage / nmMesWindowQueueCurrentChoice is the record index. Only the fusion units use this table; the other facilities and the
 * camp open their own message files with the same calls, so their literals are not these ids.
 * Confidence (review): high unless a row says otherwise. The names say what the code does with the value; a value that
 * no code path produces is named from the retail record or from the dead branch that tests it and says so. */

typedef enum FclCombineMessage {
    FCL_COMBINE_MSG_SELECT_YES_NO = 0,       /* the Yes / No choice shown with the Social Link prompt (nmMesWindowQueueCurrentChoice(0)) */
    FCL_COMBINE_MSG_COMU_NONE = 2,           /* medium: record is not Latin text in the US disc; opened for result flag 8, which no unit sets */
    FCL_COMBINE_MSG_LEVEL_TOO_HIGH = 3,      /* "not at a high enough level": fclCombineConfirmUpdate, result flag FCL_RESULT_ABOVE_LEVEL */
    FCL_COMBINE_MSG_ALREADY_OWNED = 4,       /* "you already have that Persona": fclCombineIsResultOwned */
    FCL_COMBINE_MSG_HEART_ITEM_ALT = 5,      /* medium: second Heart Item line (not Latin text), opened when persona flag 8 is clear, which the roll never leaves */
    FCL_COMBINE_MSG_HEART_ITEM = 6,          /* "this Persona seems to be holding something": persona flag 8 set after the Heart Item roll */
    FCL_COMBINE_MSG_LINK_INFUSES = 7,        /* "<arcana> Social Link infuses <persona> with power" (strings: link, persona, EXP) */
    FCL_COMBINE_MSG_EXP_RECEIVED = 8,        /* "<persona> received <n> EXP": session state 23, which no state of the flow enters */
    FCL_COMBINE_MSG_ABOUT_TO_LEVEL_UP = 9,   /* "<persona> is about to level up" */
    FCL_COMBINE_MSG_LINK_NOT_ESTABLISHED = 10, /* the link is the Persona's source of power but is not established yet */
    FCL_COMBINE_MSG_PERSONA_EMERGED = 11,    /* "the Persona <name> has emerged from the sea of your soul" */
    FCL_COMBINE_MSG_INTERESTING_COMBINATION = 12, /* a special recipe is complete in the stock (fclCombineHasCompleteRecipe) */
    FCL_COMBINE_MSG_SPREAD_PREVIEW = 13,     /* "if you perform a <spread> fusion, the following will result" (string 0: fclCombineGetSpreadPreviewNameOrNull) */
    FCL_COMBINE_MSG_ACCIDENT = 14,           /* "it did not turn out as we expected": session flag FCL_SESSION_ACCIDENT */
    FCL_COMBINE_MSG_WILD_CARD = 15,          /* "this is a Wild Card": session flag FCL_SESSION_WILD_CARD, which only a recipe picker forwards and no accident roll reaches */
    FCL_COMBINE_MSG_HEART_ITEM_FIRST = 16,   /* the one-time Heart Item explanation, guarded by FLG_FUSION_HEART_ITEM_EXPLAINED */
    FCL_COMBINE_MSG_TALK_HEADER = 17,        /* low: record label msg_COMBINE_TALK000; no unit refers to it */
    FCL_COMBINE_MSG_GREETING = 18,           /* medium: greeting records 18..20 are picked by fclShopPickGreetingMessage(7) from shop line data, not read in the units */
    FCL_COMBINE_MSG_GREETING_BEFORE_FULL_MOON = 19, /* medium: "the moon is almost full" */
    FCL_COMBINE_MSG_GREETING_FULL_MOON = 20, /* medium: "tonight we have a full moon" */
    FCL_COMBINE_MSG_ARRIVAL_FIRST = 21,      /* records 21..58 (msg_combine_MESSAGE000..037): the line a new Persona speaks, sFclCombineArrivalMessageIds (006a5630) */
    FCL_COMBINE_MSG_ARRIVAL_LAST = 58,
    FCL_COMBINE_MSG_HELP_0 = 59,             /* records 59..67: the nine TALK topics, rows 'Fusion basics' .. 'Item bearing' of the list at 006a5150 (messageId 0x3b..0x43) */
    FCL_COMBINE_MSG_HELP_1 = 60,
    FCL_COMBINE_MSG_HELP_2 = 61,
    FCL_COMBINE_MSG_HELP_3 = 62,
    FCL_COMBINE_MSG_HELP_4 = 63,
    FCL_COMBINE_MSG_HELP_5 = 64,
    FCL_COMBINE_MSG_HELP_6 = 65,
    FCL_COMBINE_MSG_HELP_7 = 66,
    FCL_COMBINE_MSG_HELP_8 = 67,
    FCL_COMBINE_MSG_LINK_PROMPT_LV1 = 68,    /* records 68..77: "the corresponding Social Link is at level N, is this Persona acceptable?" (fclCombineGetSocialLinkPromptMessage) */
    FCL_COMBINE_MSG_LINK_PROMPT_LV2 = 69,
    FCL_COMBINE_MSG_LINK_PROMPT_LV3 = 70,
    FCL_COMBINE_MSG_LINK_PROMPT_LV4 = 71,
    FCL_COMBINE_MSG_LINK_PROMPT_LV5 = 72,
    FCL_COMBINE_MSG_LINK_PROMPT_LV6 = 73,
    FCL_COMBINE_MSG_LINK_PROMPT_LV7 = 74,
    FCL_COMBINE_MSG_LINK_PROMPT_LV8 = 75,
    FCL_COMBINE_MSG_LINK_PROMPT_LV9 = 76,
    FCL_COMBINE_MSG_LINK_PROMPT_LV10 = 77,
    FCL_COMBINE_MSG_LINK_PROMPT_NONE = 78    /* "you have yet to establish a Social Link that corresponds to this Persona" */
} FclCombineMessage;

/* Both eligibility scans read these masks from FclCombineRule.bits. */
#define FCL_COMBINE_RULE_COUNT 67
#define FCL_RULE_REQUIRE_FLAG 1
#define FCL_RULE_UNLOCK_IF_SET 2

#define FCL_INHERIT_FALLBACK_COLUMN 18 /* also a direct skill attribute */
#define FCL_INHERIT_WEIGHT_SCALE 10

/* Fusion kind: the ingredient count is spread + 2 (FclList::ingredientCount 2..6, counts[] = {2, 3, 4, 5, 6} in fclCombineFuse,
 * sFclRecipeSets[spread]). The retail labels of the menu are NORMAL, TRIPLE, CROSS, PENTAGON, HEXAGON. */
typedef enum FclCombineSpread {
    FCL_SPREAD_NORMAL = 0,   /* Normal Spread: 2 Personas */
    FCL_SPREAD_TRIANGLE = 1, /* Triangle Spread: 3 Personas (retail label TRIPLE) */
    FCL_SPREAD_CROSS = 2,    /* Cross Spread: 4 Personas */
    FCL_SPREAD_PENTAGON = 3, /* Pentagon Spread: 5 Personas */
    FCL_SPREAD_HEXAGON = 4,  /* Hexagon Spread: 6 Personas */
    FCL_SPREAD_COUNT = 5     /* sFclRecipeSets[5]; K_Assert(spread >= 5) in fclCombineFuseSpecial */
} FclCombineSpread;

/* Result of the ROOT menu (fclCombineRootListNodeInit's retail labels NORMAL, TRIPLE, CROSS, PENTAGON, HEXAGON, TALK, EXIT):
 * the entry id minus 1 (the command-list item id is value + 1). Values 0..4 are also the FclCombineSpread of the entry. */
typedef enum FclCombineMenuEntry {
    FCL_MENU_NORMAL = 0,
    FCL_MENU_TRIPLE = 1,
    FCL_MENU_CROSS = 2,
    FCL_MENU_PENTAGON = 3,
    FCL_MENU_HEXAGON = 4,
    FCL_MENU_TALK = 5, /* opens the HELP node (fusion screen state 16) */
    FCL_MENU_EXIT = 6  /* ends the screen (state 2) */
} FclCombineMenuEntry;

/* Return values of fclCombineFuseNormal / fclCombineFuseTriangle / fclCombineFuse. */
typedef enum FclCombineFuseResult {
    FCL_FUSE_NONE = 0,    /* impossible / no result */
    FCL_FUSE_ORDINARY = 1, /* the arcana table's result */
    FCL_FUSE_SPECIAL = 2   /* a special recipe matched */
} FclCombineFuseResult;

/* Kind of a child node of the fusion screen: the id argument of nmSeqCreateNode(gFclCombineContext, id, ...); FclCombineMain::nodes[id - 1]. */
typedef enum FclCombineNodeKind {
    FCL_NODE_ROOT = 1,   /* the menu */
    FCL_NODE_SPREAD = 2, /* one fusion session */
    FCL_NODE_HELP = 4,   /* the TALK topics */
    FCL_NODE_TITLE = 5,  /* medium: never created by the fusion screen (fclCombineSetTitleBgLayout reads nodes[4]) */
    FCL_NODE_LOAD = 6    /* loads the screen's files */
} FclCombineNodeKind;

/* Column of the panel preset tables (006a43e0, 006a6b20 and the 22- / 8- / 4-panel tables read by fclCombineListStartPanel,
 * fclCombinePlayScreenPanel, fclCombineListPlayPanelGroup): the record that starts a panel's motion and the one that ends it. */
typedef enum FclPanelPhase {
    FCL_PANEL_ENTER = 0,
    FCL_PANEL_EXIT = 1
} FclPanelPhase;

/* FclPanelNode::phase, the switch of fclPanelStreamStepNode. */
typedef enum FclPanelNodePhase {
    FCL_PANEL_PHASE_NEW = 0,          /* fresh node */
    FCL_PANEL_PHASE_DELAY = 1,        /* start delay counting down */
    FCL_PANEL_PHASE_LINEAR_START = 2, /* begin a straight move */
    FCL_PANEL_PHASE_ARC_START = 3,    /* begin a move along the arc */
    FCL_PANEL_PHASE_LINEAR = 4,       /* straight move running */
    FCL_PANEL_PHASE_ARC = 5,          /* move along the arc running */
    FCL_PANEL_PHASE_DONE = 6          /* reached the end values (flag 4 set) */
} FclPanelNodePhase;

/* Bits of FclList::flags (the ingredient / recipe picker). Meaning: medium (read from the code of the three units). */
#define FCL_LIST_LAST_OPEN 0x1       /* only the last ingredient is still open: rows carry a previewed result, rows with none cannot be picked */
#define FCL_LIST_PREVIEWED 0x8       /* the previews were computed once */
#define FCL_LIST_CONFIRMED 0x10      /* the player confirmed; the picker returns 1 when it settles */
#define FCL_LIST_DETAIL_OPEN 0x20    /* the Persona detail panel is open */
#define FCL_LIST_ACCIDENT 0x40       /* an accident replaced the result */
#define FCL_LIST_WILD_CARD 0x80      /* the accident was a Wild Card */
#define FCL_LIST_DRAW_FRONT 0x10000  /* second draw pass of the list callbacks (set only while drawing) */

/* Bits of FclSelection::flags (the Yes / No confirmation after a pick). Medium. */
#define FCL_CONFIRM_ACTIVE 0x1       /* sub-screen active (cleared when it finishes) */
#define FCL_CONFIRM_ACCEPTED 0x2     /* Yes was chosen */
#define FCL_CONFIRM_LEVEL_NOTICE 0x4 /* the level-too-high message was shown */
#define FCL_CONFIRM_OWNED_NOTICE 0x8 /* the already-owned message was shown */

/* Bits of FclCombineMain::flags (the fusion screen). Medium; named FCL_COMBINE_MAIN_* because the screen's work is FclCombineMain. */
#define FCL_COMBINE_MAIN_LEVELUP_ACTIVE 0x1 /* the EXP award / level-up pages run (session state 30 sets it): the per-frame nmMesWindowUpdateCurrentWithFrameClose is skipped */
#define FCL_COMBINE_MAIN_DRAW_FRONT 0x2     /* set by the fclCombineDraw task while it draws panel modes 2-9 */

/* Bits of FclCombineResult::flags. Medium. Bits 0x8 / 0x10 are tested by the confirm code but no unit sets them. */
#define FCL_RESULT_ABOVE_LEVEL 0x2 /* the result's level is above the hero's (message FCL_COMBINE_MSG_LEVEL_TOO_HIGH) */
#define FCL_RESULT_SPECIAL 0x4     /* special-recipe result */

/* Bits of FclCombineSpreadWork::flags (one fusion session). Medium. */
#define FCL_SESSION_ACCIDENT 0x2 /* the picker's result was replaced by an accident (message 14; summary flag 1) */
#define FCL_SESSION_WILD_CARD 0x4 /* a Wild Card (message 15): set only for recipe pickers, where no accident roll can fire */

#define FCL_EXP_SEGMENT_TICKS 45
#define FCL_EXP_MIN_STEP      45 /* EXP, not ticks */

/* FclCombineSpreadWork::state, the state machine of fclCombineSpreadNodeUpdate (one fusion session: pick, effect, result
 * dialogue, Social Link bonus, level-up pages). Medium throughout (read from the code). States 23 and 24 are never entered:
 * state 22 goes straight to 27. A *_WAIT state is the second half of the state before it (the code falls through from the
 * first into it) and waits for the message window or the effect script. */
typedef enum FclCombineSpreadState {
    FCL_SPREAD_STATE_HIDE_FIELD = 1,           /* hide the field, create the ingredient picker (spreads 0-1 -> 3) or the recipe picker (2-4 -> 5) */
    FCL_SPREAD_STATE_END = 2,                  /* destroy the effect task, show the field, finish the node */
    FCL_SPREAD_STATE_INGREDIENT_PICK_START = 3, /* falls into the next state */
    FCL_SPREAD_STATE_INGREDIENT_PICK = 4,      /* run fclCombineListUpdateIngredientList: 1 -> commit the fusion, state 7; 2 -> state 2 */
    FCL_SPREAD_STATE_RECIPE_PICK_START = 5,    /* falls into the next state */
    FCL_SPREAD_STATE_RECIPE_PICK = 6,          /* run fclCombineListUpdateRecipeList */
    FCL_SPREAD_STATE_EFFECT_START = 7,         /* fade out, create the fusion effect task, play effect scripts 0, 2 (accident), 1 */
    FCL_SPREAD_STATE_EFFECT_WAIT = 8,          /* wait for the effect script; accident -> 9, else 11 */
    FCL_SPREAD_STATE_ACCIDENT_MESSAGE = 9,     /* message 14 or 15 */
    FCL_SPREAD_STATE_ACCIDENT_MESSAGE_WAIT = 10, /* wait for the message window */
    FCL_SPREAD_STATE_HEART_ITEM_CHECK = 11,    /* persona flag 4 -> 12, else 16 */
    FCL_SPREAD_STATE_HEART_ITEM_MESSAGE = 12,  /* message 6 (persona flag 8) or 5 */
    FCL_SPREAD_STATE_HEART_ITEM_MESSAGE_WAIT = 13, /* first time (FLG_FUSION_HEART_ITEM_EXPLAINED clear) -> 14, else 16 */
    FCL_SPREAD_STATE_HEART_ITEM_FIRST_MESSAGE = 14, /* message 16 */
    FCL_SPREAD_STATE_HEART_ITEM_FIRST_MESSAGE_WAIT = 15, /* sets FLG_FUSION_HEART_ITEM_EXPLAINED */
    FCL_SPREAD_STATE_ARRIVAL_MESSAGE = 16,     /* the Persona's arrival line (strings: Social Link name, Persona name) */
    FCL_SPREAD_STATE_ARRIVAL_MESSAGE_WAIT = 17, /* wait for the message window */
    FCL_SPREAD_STATE_LINK_CHECK = 18,          /* Social Link of the arcana established: bonus EXP -> 19, else 25 */
    FCL_SPREAD_STATE_LINK_INFUSES_MESSAGE = 19, /* message 7 */
    FCL_SPREAD_STATE_LINK_INFUSES_MESSAGE_WAIT = 20, /* wait for the message window */
    FCL_SPREAD_STATE_EFFECT_LINK_START = 21,   /* effect script 3 */
    FCL_SPREAD_STATE_EFFECT_LINK_WAIT = 22,    /* -> 27 */
    FCL_SPREAD_STATE_EXP_RECEIVED_MESSAGE = 23, /* message 8; no code path enters 23 or 24 */
    FCL_SPREAD_STATE_EXP_RECEIVED_MESSAGE_WAIT = 24, /* level-up threshold check -> 27 or 32 */
    FCL_SPREAD_STATE_LINK_MISSING_MESSAGE = 25, /* message 10 */
    FCL_SPREAD_STATE_LINK_MISSING_MESSAGE_WAIT = 26, /* -> 32 */
    FCL_SPREAD_STATE_LEVEL_UP_MESSAGE = 27,    /* message 9 */
    FCL_SPREAD_STATE_LEVEL_UP_MESSAGE_WAIT = 28, /* then prepare the status panel and the brp base data */
    FCL_SPREAD_STATE_EXP_ANIM_START = 29,      /* target EXP, step */
    FCL_SPREAD_STATE_EXP_ANIM = 30,            /* per-frame EXP gain (Cross skips it); a level-up -> 31, done -> 32 */
    FCL_SPREAD_STATE_LEVEL_UP_SCENE = 31,      /* wait for the level-up pages, -> 29 */
    FCL_SPREAD_STATE_FADE_OUT = 32,            /* white fade out */
    FCL_SPREAD_STATE_FADE_IN = 33,             /* white fade in */
    FCL_SPREAD_STATE_EFFECT_REVEAL_START = 34, /* effect script 4 */
    FCL_SPREAD_STATE_EFFECT_REVEAL_WAIT = 35,  /* wait for the effect script */
    FCL_SPREAD_STATE_EMERGED_MESSAGE = 36,     /* message 11 (string 0: Persona name) */
    FCL_SPREAD_STATE_EMERGED_MESSAGE_WAIT = 37, /* wait for the message window */
    FCL_SPREAD_STATE_EFFECT_END_START = 38,    /* effect script 5 */
    FCL_SPREAD_STATE_EFFECT_END_WAIT = 39      /* -> 2, selectedSpreadEntry = 0 */
} FclCombineSpreadState;

/* FclCombineMain::state, the state machine of fclCombineUpdateSequence (the whole screen). High, except 14 and 15, which nothing sets
 * (the old talk-message path was replaced by the HELP node). No ordinary edge into 14 was found, but 15 has a writer: state 14 stores 15 before
 * its message is selected and falls through on success (fclBankManager.c); that write is not observed reachability. */
typedef enum FclCombineState {
    FCL_COMBINE_STATE_INIT = 1,
    FCL_COMBINE_STATE_FINISH = 2,                /* returns 1: the nm sequence finishes */
    FCL_COMBINE_STATE_LOAD_START = 3,            /* create the LOAD node, fall into 4 */
    FCL_COMBINE_STATE_LOAD_WAIT = 4,             /* fclCombineLoadNodeTakeResult != -1 -> 5 */
    FCL_COMBINE_STATE_OPEN_MESSAGES = 5,         /* nmMesWindowOpenCurrent(message) */
    FCL_COMBINE_STATE_GREETING = 6,              /* message 12 (a special recipe is complete) or the greeting of fclShopPickGreetingMessage(7) */
    FCL_COMBINE_STATE_GREETING_WAIT = 7,         /* wait for the message window */
    FCL_COMBINE_STATE_ROOT_START = 8,            /* create the ROOT node */
    FCL_COMBINE_STATE_ROOT_WAIT = 9,             /* switch on the chosen menu entry */
    FCL_COMBINE_STATE_SPREAD_PREVIEW_MESSAGE = 10, /* message 13 with the spread name */
    FCL_COMBINE_STATE_SPREAD_PREVIEW_WAIT = 11,  /* wait for the message window */
    FCL_COMBINE_STATE_SPREAD_START = 12,         /* create the SPREAD node */
    FCL_COMBINE_STATE_SPREAD_WAIT = 13,          /* back to 8 */
    FCL_COMBINE_STATE_UNUSED_14 = 14,            /* medium: no ordinary edge into it found (TALK routes to HELP) */
    FCL_COMBINE_STATE_UNUSED_15 = 15,            /* medium: written by state 14 before its message is selected; reachability not observed */
    FCL_COMBINE_STATE_HELP_START = 16,           /* create the HELP node */
    FCL_COMBINE_STATE_HELP_WAIT = 17             /* back to 8 */
} FclCombineState;

typedef enum FclCandidateFlags
{
    FCL_CANDIDATE_HIGHLIGHTED = 0x1,
    FCL_CANDIDATE_UNAVAILABLE = 0x2
} FclCandidateFlags;

typedef enum FclCmbEffState
{
    FCLCMBEFF_STATE_WAIT_SCRIPT  = 2,
    FCLCMBEFF_STATE_START_SCRIPT = 3,
    FCLCMBEFF_STATE_RUN_SCRIPT   = 4
} FclCmbEffState;

typedef enum FclCmbTransformFlags
{
    FCLCMBEFF_TRANSFORM_COMBINE_MASK    = 0x3,
    FCLCMBEFF_TRANSFORM_SCREEN_POSITION = 0x4
} FclCmbTransformFlags;

typedef enum FclConfirmState
{
    FCL_CONFIRM_STATE_FINISH       = 2,
    FCL_CONFIRM_STATE_INPUT        = 4,
    FCL_CONFIRM_STATE_START_PROMPT = 5,
    FCL_CONFIRM_STATE_WAIT_PRIOR_MESSAGE = 6,
    FCL_CONFIRM_STATE_PROMPT       = 7,
    FCL_CONFIRM_STATE_WAIT_PROMPT  = 8
} FclConfirmState;

typedef enum FclFusionPreset
{
    FCL_FUSION_PRESET_ROOT        = 4,
    FCL_FUSION_PRESET_INGREDIENTS = 5,
    FCL_FUSION_PRESET_RECIPES     = 6,
    FCL_FUSION_PRESET_HELP        = 7,
    FCL_FUSION_PRESET_DETAIL      = 8,
    FCL_FUSION_PRESET_CONFIRM     = 9,
    FCL_FUSION_PRESET_ROOT_PAIR   = 10
} FclFusionPreset;

typedef enum FclMatchFlags
{
    FCL_MATCH_INCOMPLETE = 0x1
} FclMatchFlags;

/* A panel created in place can already be settled. */
typedef enum FclPanelFlags
{
    FCL_PANEL_FLAG_ARC     = 0x2,
    FCL_PANEL_FLAG_SETTLED = 0x4
} FclPanelFlags;

typedef enum FclPickerGroup
{
    FCL_PICKER_GROUP_ROW_GLOW             = 2,
    FCL_PICKER_GROUP_RESULT               = 3,
    FCL_PICKER_GROUP_RECIPE_RESULT        = 7,
    FCL_PICKER_GROUP_RECIPE_INGREDIENTS   = 8,
    FCL_PICKER_GROUP_ROW_FRAME            = 11,
    FCL_PICKER_GROUP_CURRENT_PICK         = 22,
    FCL_PICKER_GROUP_PREVIOUS_PICK        = 23,
    FCL_PICKER_GROUP_NEXT_PICK            = 24,
    FCL_PICKER_GROUP_ADD_PICKED_CARD      = 25,
    FCL_PICKER_GROUP_CARD_COUNT_MINUS_ONE = 26,
    FCL_PICKER_GROUP_NEXT_CARD            = 27,
    FCL_PICKER_GROUP_ALL_PICKED_CARDS     = 28
} FclPickerGroup;

typedef enum FclPickerPanel
{
    FCL_PICKER_PANEL_INGREDIENT_FRAME      = 4,
    FCL_PICKER_PANEL_ROW_COUNT             = 5,
    FCL_PICKER_PANEL_RESULT_FRAME          = 6,
    FCL_PICKER_PANEL_RECIPE_RESULT_FRAME   = 9,
    FCL_PICKER_PANEL_RECIPE_MATERIAL_FRAME = 10,
    FCL_PICKER_PANEL_ROW_FRAME             = 11,
    FCL_PICKER_PANEL_HERO_LEVEL            = 12,
    FCL_PICKER_PANEL_CAPACITY              = 13,
    FCL_PICKER_PANEL_CAPACITY_ZOOM         = 14,
    FCL_PICKER_PANEL_SPREAD                = 15,
    FCL_PICKER_PANEL_PRE_PICK              = 16,
    FCL_PICKER_PANEL_ONE_PICKED            = 17,
    FCL_PICKER_PANEL_TWO_PICKED            = 18,
    FCL_PICKER_PANEL_RECIPE_PICK           = 19,
    FCL_PICKER_PANEL_FIRST_CARD            = 20,
    FCL_PICKER_PANEL_SECOND_CARD           = 21
} FclPickerPanel;

typedef enum FclPickerState
{
    FCL_PICKER_CLOSING       = 2,
    FCL_PICKER_SELECT        = 3,
    FCL_PICKER_ENTER_CONFIRM = 4,
    FCL_PICKER_CONFIRM       = 5,
    FCL_PICKER_ENTER_DETAIL  = 6,
    FCL_PICKER_DETAIL        = 7
} FclPickerState;

typedef enum FclRowPanel
{
    FCL_ROW_PANEL_TOPIC_FRAME       = 2,
    FCL_ROW_PANEL_TOPIC_TITLE       = 3,
    FCL_ROW_PANEL_MENU_BACKDROP     = 4,
    FCL_ROW_PANEL_VELVET_ROOM_TITLE = 5,
    FCL_ROW_PANEL_CALENDAR          = 6,
    FCL_ROW_PANEL_SCROLLBAR         = 7
} FclRowPanel;

/* Model selectors in the scene arms of FclCmbEffKey, not general command IDs. */
typedef enum FclSceneSubkind
{
    FCLCMBEFF_SCENE_NPC_MODEL     = 2,
    FCLCMBEFF_SCENE_PERSONA_MODEL = 3
} FclSceneSubkind;

/* The root pair preset plays these two panels together. */
typedef enum FclFusionPanel
{
    FCL_FUSION_PANEL_TITLE        = 2,
    FCL_FUSION_PANEL_COMMAND_HELP = 3
} FclFusionPanel;

/* Per-row stream modes, distinct from the main picker panels. */
typedef enum FclPickerRow
{
    FCL_PICKER_ROW_GLOW               = 2,
    FCL_PICKER_ROW_RESULT             = 3,
    FCL_PICKER_ROW_RECIPE_RESULT      = 7,
    FCL_PICKER_ROW_RECIPE_INGREDIENTS = 8
} FclPickerRow;

#define FCL_CMB_SCRIPT_ACCIDENT 2
#define FCL_CMB_SCRIPT_LINK     3
#define FCL_CMB_SCRIPT_REVEAL   4
#define FCL_CMB_SCRIPT_END      5

#endif

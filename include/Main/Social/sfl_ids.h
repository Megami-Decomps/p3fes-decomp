#ifndef MAIN_SOCIAL_SFL_IDS_H
#define MAIN_SOCIAL_SFL_IDS_H

/* Type and state words of the Shuffle Time screen (sfl_card.c, sfl_panel.c, sfl_ground.c, sfl_result.c, sfl_root.c, br_root.c).
 * Names: the w3-social enum proposals and their review (docs/notes/recovery-inventory-51.md). The card types are the retail debug
 * strings; the states and modes are named after the function that starts them. Confidence in each comment (high / medium / low). */

/* Type of a card of the result list and of a card node (SflResultEntryHeader::type, SflCardNode.header.type). High: the retail
 * debug strings sfl_root.c prints for each value ("card type persona" / "card type sarcana" / "card type white") and the three
 * constructors sflCardAddPersonaNode / sflCardAddSuitNode / sflCardAddBlankNode that store them. */
typedef enum SflCardType
{
    SFL_CARD_PERSONA = 0, /* a Persona card (the Persona id) */
    SFL_CARD_SUIT = 1,    /* a Minor Arcana card (SflSuit, rank); the retail string says "sarcana" */
    SFL_CARD_BLANK = 2,   /* the blank card: br_root treats it as the card that loses the pending rewards */
} SflCardType;

/* SflCardWork::state (sflCardUpdate's two switches). Each value is stored by one starter function; the names say what it starts. */
typedef enum SflCardState
{
    SFL_CARD_STATE_IDLE = 0,   /* bpTexPrepareNodes sets 0 */
    SFL_CARD_STATE_REVEAL = 1, /* medium: sflCardStartReturnAnim: a 12-frame half turn of the selected card */
    SFL_CARD_STATE_SKIP = 2,   /* medium: sflCardSkipShuffle */
    SFL_CARD_STATE_INTRO = 3,  /* medium: sflCardStartIntro */
    SFL_CARD_STATE_EXIT = 4,   /* low: sflCardStartExit resets the timer and sets list flag 0x800 */
    SFL_CARD_STATE_SPIN = 5,   /* medium: sflCardStartShuffleSpin: a 90-frame spin of the whole layout towards a random shuffle target */
} SflCardState;

/* SflPanelWork::mode: the starters of sfl_panel.c. */
typedef enum SflPanelMode
{
    SFL_PANEL_MODE_OPENING = 0,        /* The card-count label over the opening camera dolly. */
    SFL_PANEL_MODE_DOUBLE_UP_GLOW = 1, /* The first Double Up flash, seen with the Double Up ribbons. */
    SFL_PANEL_MODE_LAST_CHANCE_GLOW = 2, /* The flash when the retry prompt and Last Chance ribbons appear. */
    SFL_PANEL_MODE_IDLE = 3,    /* low: set on activation; the update has no case for it */
} SflPanelMode;

/* SflGroundWork::mode: assigned by the ground animation starters and read by its update/draw code. */
typedef enum SflGroundMode
{
    SFL_GROUND_MODE_NONE = 0,     /* sflGroundInit */
    SFL_GROUND_MODE_BANNERS = 1,            /* The opening "SHUFFLE TIME!!" banners. */
    SFL_GROUND_MODE_FLASH = 2,              /* The flash as the first cards fade in. */
    SFL_GROUND_MODE_DOUBLE_UP_RIBBONS = 3,  /* "DOUBLE UP!!" banner and scrolling strips on the first double. */
    SFL_GROUND_MODE_LAST_CHANCE_RIBBONS = 4, /* "LAST CHANCE!!" banner for retrying a failed doubled pick. */
    SFL_GROUND_MODE_BACKDROP = 5,  /* low: the brp_birth backdrop: grid and particles only */
} SflGroundMode;

/* Shuffle Time bank battle/shuffle/sfl_base.bin (51 rows; retail labels SFL_SHOW_AFTER_* / SFLRET_*, truncated to 24 bytes in the file) */
typedef enum SflMessage
{
    SFL_MSG_SHOW_AFTER_SARCANA = 0x0,
    SFL_MSG_SHOW_AFTER_PERSONA = 0x1,
    SFL_MSG_SHOW_AFTER_PERSONAIN = 0x2,
    SFL_MSG_SHOW_AFTER_PERSONAIG = 0x3,
    SFL_MSG_SHOW_AFTER_WHITE = 0x4,
    SFL_MSG_SHOW_LASTCHK = 0x5,
    SFL_MSG_DOUBLE = 0x6,
    SFL_MSG_DOUBLE_TUTORIAL = 0x7,
    SFL_MSG_YN = 0x8,
    SFL_MSG_GETCARDPERSONA = 0x9,
    SFL_MSG_GETCARD_ARCANA_GET_ITEM = 0xa,
    SFL_MSG_GETCARD_ARCANA_GET_ITEMS = 0xb,
    SFL_MSG_GETCARD_ARCANA_GET_MONEY = 0xc,
    SFL_MSG_GETCARD_ARCANA_WAND_STRENGTH = 0xd,
    SFL_MSG_RMPERSONA = 0xe,
    SFL_MSG_RMPERSONA2 = 0xf,
    SFL_MSG_GETPERSONA = 0x10,
    SFL_MSG_UPPARAM0 = 0x11,
    SFL_MSG_UPPARAM1 = 0x12,
    SFL_MSG_UPPARAM2 = 0x13,
    SFL_MSG_UPPARAM3 = 0x14,
    SFL_MSG_UPPARAM4 = 0x15,
    SFL_MSG_UPPARAM50 = 0x16,
    SFL_MSG_UPPARAM51 = 0x17,
    SFL_MSG_UPPARAM6_COURAGE = 0x18,
    SFL_MSG_UPPARAM7_CHARM = 0x19,
    SFL_MSG_UPPARAM8_ACADEMICS = 0x1a,
    SFL_MSG_UPPARAM61_COURAGE_LEVEL = 0x1b,
    SFL_MSG_UPPARAM71_CHARM_LEVEL = 0x1c,
    SFL_MSG_UPPARAM81_ACADEMICS_LEVEL = 0x1d,
    SFL_MSG_UPPARAM9 = 0x1e,
    SFL_MSG_CUREHP = 0x1f,
    SFL_MSG_CUREHPALL = 0x20,
    SFL_MSG_CUREMP = 0x21,
    SFL_MSG_CUREMPALL = 0x22,
    SFL_MSG_CUREBAT = 0x23,
    SFL_MSG_CUREBATALL = 0x24,
    SFL_MSG_CUREBREAK = 0x25,
    SFL_MSG_CUREBATC = 0x26,
    SFL_MSG_CUREBATCALL = 0x27,
    SFL_MSG_ADDSTAT_FINE = 0x28,
    SFL_MSG_ADDSTATALL_FINE = 0x29,
    SFL_MSG_ADDSTAT_GROOVE = 0x2a,
    SFL_MSG_ADDSTATALL_GROOVE = 0x2b,
    SFL_MSG_NOEFFECT = 0x2c,
    SFL_MSG_PERSONAOVER = 0x2d,
    SFL_MSG_PERSONRMCHK = 0x2e,
    SFL_MSG_PERSONRM = 0x2f,
    SFL_MSG_PERSONRM_YN = 0x30,
    SFL_MSG_PERSONEQUIP = 0x31,
    SFL_MSG_CURSE = 0x32
} SflMessage;

/* File indices in SFL_BASE.BIN, distinct from raster indices (file 12 supplies raster 4). */
typedef enum SflBaseFile
{
    SFL_BASE_FILE_TIME15   = 2,
    SFL_BASE_FILE_SYSMSG   = 3,
    SFL_BASE_FILE_TIME07   = 4,
    SFL_BASE_FILE_NO_1     = 5,
    SFL_BASE_FILE_NO_2     = 6,
    SFL_BASE_FILE_NO_3     = 7,
    SFL_BASE_FILE_NO_4     = 8,
    SFL_BASE_FILE_NO_5     = 9,
    SFL_BASE_FILE_NO_6     = 10,
    SFL_BASE_FILE_GC_BASIC = 11,
    SFL_BASE_FILE_TIME06   = 12,
    SFL_BASE_FILE_CURSE01  = 13,
    SFL_BASE_FILE_JYU02_01 = 14
} SflBaseFile;

typedef enum SflBaseRaster
{
    SFL_BASE_RASTER_CURSOR_HIGHLIGHT = 2,
    SFL_BASE_RASTER_FLASH            = 3,
    SFL_BASE_RASTER_CURSOR_MAIN      = 4
} SflBaseRaster;

/* STREAMS_PENDING clears when all requests finish. STREAMS_REQUESTED survives until release. */
typedef enum SflCardFlags
{
    SFL_CARD_FLAG_RENDER_ACTIVE          = 0x1,
    SFL_CARD_FLAG_FACE_DOWN_PHASE        = 0x2,
    SFL_CARD_FLAG_SELECTING              = 0x4,
    SFL_CARD_FLAG_SELECTION_CONFIRMED    = 0x8,
    SFL_CARD_FLAG_SHUFFLING              = 0x10,
    SFL_CARD_FLAG_WAIT_DIRECTION_RELEASE = 0x20,
    SFL_CARD_FLAG_BUSY                   = 0x40,
    SFL_CARD_FLAG_SKIPPING               = 0x80,
    SFL_CARD_FLAG_INTRO                  = 0x100,
    SFL_CARD_FLAG_STREAMS_PENDING        = 0x200,
    SFL_CARD_FLAG_STREAMS_REQUESTED      = 0x400,
    SFL_CARD_FLAG_EXIT                   = 0x800,
    SFL_CARD_FLAG_LAST_CHANCE_SPIN       = 0x1000,
    SFL_CARD_FLAG_SILENT_REVEAL          = 0x2000
} SflCardFlags;

typedef enum SflCardNodeFlags
{
    SFL_NODE_LEVEL_LOCKED     = 0x1,
    SFL_NODE_STACK_CHILD      = 0x2,
    SFL_NODE_ALLOCATED        = 0x4,
    SFL_NODE_STACK_NODE       = 0x8,
    SFL_NODE_STACK_FORMING    = 0x10,
    SFL_NODE_MOTION_PENDING   = 0x20,
    SFL_NODE_SHUFFLE_OFFSET   = 0x40,
    SFL_NODE_CURSED           = 0x80,
    SFL_NODE_POSE_INITIALIZED = 0x100,
    SFL_NODE_TIMED_ANIMATION  = 0x200,
    SFL_NODE_RANGE_CARD_MARK  = 0x400
} SflCardNodeFlags;

/* Cup choices. The other suits reuse option numbers with unrelated meanings. */
typedef enum SflCupOption
{
    SFL_CUP_HERO_SP           = 2,
    SFL_CUP_PARTY_SP          = 3,
    SFL_CUP_CURE_HERO_POISON  = 4,
    SFL_CUP_CURE_PARTY_POISON = 5,
    SFL_CUP_CUREBREAK_MESSAGE = 6,
    SFL_CUP_HERO_NORMAL       = 7,
    SFL_CUP_PARTY_NORMAL      = 8,
    SFL_CUP_HERO_GOOD         = 9,
    SFL_CUP_PARTY_GOOD        = 10,
    SFL_CUP_HERO_GREAT        = 11,
    SFL_CUP_PARTY_GREAT       = 12
} SflCupOption;

typedef enum SflEffectFile
{
    SFL_EFFECT_FILE_TIME09 = 2,
    SFL_EFFECT_FILE_TIME11 = 3,
    SFL_EFFECT_FILE_TIME12 = 4,
    SFL_EFFECT_FILE_TIME13 = 5
} SflEffectFile;

typedef enum SflGroundFlags
{
    SFL_GROUND_FLAG_BANNERS         = 0x1,
    SFL_GROUND_FLAG_DOUBLE_UP       = 0x2,
    SFL_GROUND_FLAG_FLASH           = 0x4,
    SFL_GROUND_FLAG_HIDE_STRIPS_1_4 = 0x8,
    SFL_GROUND_FLAG_HIDE_STRIPS_2_5 = 0x10,
    SFL_GROUND_FLAG_LAST_CHANCE     = 0x20
} SflGroundFlags;

typedef enum SflGroundParticleFlags
{
    SFL_PARTICLE_ACTIVE = 0x1
} SflGroundParticleFlags;

typedef enum SflGroundRaster
{
    SFL_GROUND_RASTER_CURSOR_PARTICLES = 2
} SflGroundRaster;

typedef enum SflLoadedFlags
{
    SFL_LOADED_GROUND         = 0x1,
    SFL_LOADED_BASE           = 0x2,
    SFL_LOADED_EFFECT         = 0x4,
    SFL_LOADED_TUTORIAL       = 0x8,
    SFL_LOADED_PERSONA_CHANGE = 0x10
} SflLoadedFlags;

typedef enum SflPanelFlags
{
    SFL_PANEL_FLAG_ACTIVE        = 0x1,
    SFL_PANEL_FLAG_ANIMATING     = 0x2,
    SFL_PANEL_FLAG_AWAITING_PICK = 0x8 /* Set at selection start, cleared on confirmation. */
} SflPanelFlags;

typedef enum SflPersonaFlags
{
    SFL_PERSONA_ACTIVE   = 0x1,
    SFL_PERSONA_LOADING  = 0x2,
    SFL_PERSONA_ENTERING = 0x4,
    SFL_PERSONA_EXITING  = 0x8
} SflPersonaFlags;

typedef enum SflPselEntryFlags
{
    SFL_PSEL_ENTRY_REMOVED         = 0x1,
    SFL_PSEL_ENTRY_INCOMING        = 0x2,
    SFL_PSEL_ENTRY_EQUIPPED_NOTICE = 0x4
} SflPselEntryFlags;

typedef enum SflPselFlags
{
    SFL_PSEL_OPEN           = 0x1,
    SFL_PSEL_LIST_FADING    = 0x4,
    SFL_PSEL_PREVIEW_OPEN   = 0x8,
    SFL_PSEL_PREVIEW_FADING = 0x10,
    SFL_PSEL_RUNNING        = 0x20
} SflPselFlags;

typedef enum SflPselOverlayFlags
{
    SFL_PSEL_OVERLAY_OPEN      = 0x1,
    SFL_PSEL_OVERLAY_ANIMATING = 0x2
} SflPselOverlayFlags;

/* The text and row refreshes can be requested independently. */
typedef enum SflPselRefresh
{
    SFL_PSEL_REFRESH_TEXT          = 0x1,
    SFL_PSEL_REFRESH_ROWS          = 0x2,
    SFL_PSEL_REFRESH_TEXT_AND_ROWS = (SFL_PSEL_REFRESH_TEXT | SFL_PSEL_REFRESH_ROWS)
} SflPselRefresh;

typedef enum SflPselState
{
    SFL_PSEL_STATE_REMOVE_CHOICE      = 2,
    SFL_PSEL_STATE_REMOVED_MESSAGE    = 3,
    SFL_PSEL_STATE_EQUIPPED_MESSAGE   = 4,
    SFL_PSEL_STATE_WAIT_OVERLAY_CLOSE = 6
} SflPselState;

typedef enum SflPselSubstate
{
    SFL_PSEL_SUB_WAIT_PERSONA_EXIT = 2,
    SFL_PSEL_SUB_RETURN_DELAY = 0x3, // Provisional name: The cancel path was not observed in a trace
    SFL_PSEL_SUB_RETURN_RESET = 0x4, // Provisional name: The cancel path was not observed in a trace
} SflPselSubstate;

typedef enum SflRequestFlags
{
    SFL_REQUEST_BASE           = 0x1,
    SFL_REQUEST_GROUND         = 0x2,
    SFL_REQUEST_EFFECT         = 0x4,
    SFL_REQUEST_TUTORIAL       = 0x8,
    SFL_REQUEST_PERSONA_CHANGE = 0x10
} SflRequestFlags;

typedef enum SflResultFlags
{
    SFL_RESULT_FLAG_ACTIVE                  = 0x1,
    SFL_RESULT_FLAG_DEFER_FIRST_UPDATE      = 0x2,
    SFL_RESULT_FLAG_HAS_PERSONAS            = 0x8,
    SFL_RESULT_FLAG_STOCK_OVERFLOW          = 0x10,
    SFL_RESULT_FLAG_HAS_NON_PERSONAS        = 0x20,
    SFL_RESULT_FLAG_LAST_ENTRY_REACHED      = 0x40,
    SFL_RESULT_FLAG_CARD_TEXTURES_REQUESTED = 0x80,
    SFL_RESULT_FLAG_FADE1_ACTIVE            = 0x100,
    SFL_RESULT_FLAG_FADE2_ACTIVE            = 0x200,
    SFL_RESULT_FLAG_ENTRIES_PREPARED        = 0x400,
    SFL_RESULT_FLAG_CUP_EFFECT              = 0x800
} SflResultFlags;

typedef enum SflRewardKind
{
    SFL_REWARD_ITEM_STACK        = 2,
    SFL_REWARD_MONEY             = 3,
    SFL_REWARD_STRENGTH          = 4,
    SFL_REWARD_AGILITY           = 5,
    SFL_REWARD_ENDURANCE         = 6,
    SFL_REWARD_MAGIC             = 7,
    SFL_REWARD_LUCK              = 8,
    SFL_REWARD_RANDOM_STATS      = 9,
    SFL_REWARD_ACADEMICS         = 10,
    SFL_REWARD_CHARM             = 11,
    SFL_REWARD_COURAGE           = 12,
    SFL_REWARD_EXP_PERCENT       = 13,
    SFL_REWARD_HERO_HP           = 14,
    SFL_REWARD_PARTY_HP          = 15,
    SFL_REWARD_HERO_SP           = 16,
    SFL_REWARD_PARTY_SP          = 17,
    SFL_REWARD_CURE_HERO_POISON  = 18,
    SFL_REWARD_CURE_PARTY_POISON = 19,
    SFL_REWARD_CUREBREAK_MESSAGE = 20,
    SFL_REWARD_HERO_NORMAL       = 21,
    SFL_REWARD_PARTY_NORMAL      = 22,
    SFL_REWARD_HERO_GOOD         = 23,
    SFL_REWARD_PARTY_GOOD        = 24,
    SFL_REWARD_HERO_GREAT        = 25,
    SFL_REWARD_PARTY_GREAT       = 26,
    SFL_REWARD_NO_EFFECT         = 27
} SflRewardKind;

typedef enum SflRewardState
{
    SFL_REWARD_STATE_PERSONA_CARDS      = 2,
    SFL_REWARD_STATE_WAIT_PERSONA_PACKS = 3,
    SFL_REWARD_STATE_PERSONA_SELECTION  = 4,
    SFL_REWARD_STATE_DISMISSED_MESSAGE  = 5,
    SFL_REWARD_STATE_OBTAINED_MESSAGE   = 6,
    SFL_REWARD_STATE_SUIT_CARDS         = 7,
    SFL_REWARD_STATE_REWARD_SCRIPT      = 8
} SflRewardState;

typedef enum SflScriptFlags
{
    SFL_SCRIPT_FLAG_RUNNING      = 0x1,
    SFL_SCRIPT_FLAG_WAIT_STARTED = 0x2
} SflScriptFlags;

typedef enum SflScriptOpcode
{
    SFL_SCRIPT_WAIT             = 2,
    SFL_SCRIPT_CLOSE            = 3,
    SFL_SCRIPT_OPEN             = 4,
    SFL_SCRIPT_WAIT_FOR_ACTIONS = 5,
    SFL_SCRIPT_START_ACTIONS    = 6,
    SFL_SCRIPT_SET_CARD_VALUE   = 7,
    SFL_SCRIPT_SHUFFLE          = 8
} SflScriptOpcode;

typedef enum SflCountFlags
{
    SFL_COUNT_ACTIVE             = 0x1,
    SFL_COUNT_FADE_OUT_REQUESTED = 0x2
} SflCountFlags;

/* Wand option indices. Cup uses a different table. */
typedef enum SflWandOption
{
    SFL_WAND_OPTION_CHARM     = 2,
    SFL_WAND_OPTION_COURAGE   = 3,
    SFL_WAND_OPTION_ACADEMICS = 4,
    SFL_WAND_OPTION_EXP       = 5
} SflWandOption;

#endif

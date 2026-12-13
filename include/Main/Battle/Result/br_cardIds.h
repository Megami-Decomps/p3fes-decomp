#ifndef BR_CARD_IDS_H
#define BR_CARD_IDS_H

/* Shuffle task states identified by the r2 shuffle traces and brRootUpdateShuffleRootTask. */
typedef enum BrCardState
{
    BR_CARD_STATE_NONE = 0,
    BR_CARD_STATE_CREATED = 1,
    BR_CARD_STATE_LOADED = 2,
    BR_CARD_STATE_WAIT_SHUFFLE_INPUT = 3, /* the shuffle input wait, reached with or without the tutorial (its update builds the shuffle commands through sflRoot and moves on to state 7) */
    BR_CARD_STATE_TUTORIAL = 4,
    BR_CARD_STATE_TUTORIAL_MESSAGE = 0x5,
    BR_CARD_STATE_TUTORIAL_POPUP = 0x6,
    BR_CARD_STATE_WAIT_CARD_READY = 0x7,
    BR_CARD_STATE_RUN_SHUFFLE = 0x8,
    BR_CARD_STATE_WAIT_SKIP = 0x9,
    BR_CARD_STATE_PICK_CARD = 0xb,
    BR_CARD_STATE_START_LAST_CHANCE = 0xd,
    BR_CARD_STATE_WAIT_LAST_CHANCE_MESSAGE = 0xe,
    BR_CARD_STATE_LAST_CHANCE_CHOICE = 0xf,
    BR_CARD_STATE_WAIT_LAST_CHANCE_SPIN = 0x10,
    BR_CARD_STATE_CARD_PICKED = 0x11,
    BR_CARD_STATE_START_DOUBLE_UP = 0x12,
    BR_CARD_STATE_SHOW_DOUBLE_MESSAGE = 0x13,
    BR_CARD_STATE_WAIT_DOUBLE_MESSAGE = 0x14,
    BR_CARD_STATE_DOUBLE_CHOICE = 0x15,
    BR_CARD_STATE_REWARD = 0x16,
    BR_CARD_STATE_REWARD_DONE = 0x17,
    BR_CARD_STATE_CURSE_WARNING = 0x18,
    BR_CARD_STATE_START_SELECTION = 0xa,
    BR_CARD_STATE_WAIT_RESHUFFLE_EXIT = 0x19,
} BrCardState;

/* BrCardWork.flags: the r2 shuffle traces record loading, fading and the card-pick window. */
#define BR_CARD_FLAG_ACTIVE 0x0001u
#define BR_CARD_FLAG_SHUFFLING 0x0020u
#define BR_CARD_FLAG_PICKED_MESSAGE 0x0040u
#define BR_CARD_FLAG_GROUND_ARCHIVE_PENDING 0x0080u /* sfl_ground.bin was requested and has not loaded yet (sflRootIsGroundArchivePending); consumed by br_root */
#define BR_CARD_FLAG_GROUND_BANNERS_PENDING 0x0100u /* the six ground banners and background are being set up (sflRootStartGroundBanners); cleared on phase completion, not a card fade */
#define BR_CARD_FLAG_DOUBLE_DRAW 0x0200u
#define BR_CARD_FLAG_SHORTEN_REAPER 0x1000u

typedef enum BrCardFlag
{
    BR_CARD_FLAG_FIRST_UPDATE = 0x2,
} BrCardFlag;

/* Battle-result task states observed in the r2 visit trace (not the shuffle task). */
typedef enum BrRootState
{
    BR_ROOT_STATE_WAIT_INTRO_REQUEST = 0, /* waits for the intro request and the assets */
    BR_ROOT_STATE_WAIT_INTRO_ANIMATION = 1, /* the banners or slide IN run until BR_ROOT_FLAG_INTRO_PENDING clears */
    BR_ROOT_STATE_WAIT_BEGIN_RESULT = 0x2,
    BR_ROOT_STATE_WAIT_SHUFFLE_AND_BASE_ARCHIVE = 3,
    BR_ROOT_STATE_WAIT_FIELD_PACKS = 0x4,
    BR_ROOT_STATE_REQUEST_HERO_ARCHIVE = 0x5,
    BR_ROOT_STATE_WAIT_REWARD_PANEL_SLIDE = 6,
    BR_ROOT_STATE_REWARD_PHASE = 7,
    BR_ROOT_STATE_HERO_LEVEL_UP = 0x8,
    BR_ROOT_STATE_FUUKA_SKILLS = 0x9,
    BR_ROOT_STATE_PERSONA_LEVEL_UP = 0xc,
    BR_ROOT_STATE_FINISHED = 0xd,
} BrRootState;

/* BrRootWork.subState38, the support skill sequence. */
typedef enum BrFuukaPhase
{
    BR_FUUKA_PHASE_ADVANCE_SKILL = 2,
    BR_FUUKA_PHASE_WAIT_APPLY = 3,
    BR_FUUKA_PHASE_WAIT_PANEL_SLIDE = 4
} BrFuukaPhase;

typedef enum BrHeroFlag
{
    BR_HERO_FLAG_ACTIVE = 0x1,
    BR_HERO_FLAG_POISONED = 0x2
} BrHeroFlag;

/* BrRootWork.phase during the hero level-up sequence. */
typedef enum BrHeroPhase
{
    BR_HERO_PHASE_SHOW_STOCK_CAPACITY = 2,
    BR_HERO_PHASE_WAIT_STOCK_MESSAGE = 3,
    BR_HERO_PHASE_WAIT_FADE_OUT = 4
} BrHeroPhase;

typedef enum BrPanelFlag
{
    BR_PANEL_FLAG_ACTIVE = 0x1,
    BR_PANEL_FLAG_SLIDING = 0x2,
    BR_PANEL_FLAG_HAS_ITEMS = 0x4,
    BR_PANEL_FLAG_EXP_BONUS = 0x8
} BrPanelFlag;

#define BR_PANEL_SLIDE_OUT 2

typedef enum BrResReady
{
    BR_RES_READY_BASE_TEXTURE_0 = 0x1,
    BR_RES_READY_BASE_TEXTURE_1 = 0x2,
    BR_RES_READY_LEVEL_BUFFERS = 0x4,
    BR_RES_READY_LVH = 0x10,
    BR_RES_READY_LEVEL_DATA = 0x20,
    BR_RES_READY_LEVEL_ICONS = 0x40
} BrResReady;

typedef enum BrResRequest
{
    BR_RES_REQUEST_BASE = 0x1,
    BR_RES_REQUEST_LEVEL = 0x2,
    BR_RES_REQUEST_LVH = 0x4
} BrResRequest;

typedef enum BrRootFlag
{
    BR_ROOT_FLAG_ACTIVE = 0x1,
    BR_ROOT_FLAG_SHUFFLE = 0x2,
    BR_ROOT_FLAG_FUUKA_SKILLS = 0x4,
    BR_ROOT_FLAG_HERO_LEVEL_UP = 0x8,
    BR_ROOT_FLAG_PERSONA_LEVEL_UP = 0x20,
    BR_ROOT_FLAG_INTRO_PENDING = 0x2000, /* the intro was requested (brRootRequestIntro) and its animation has not finished; the battle FadeOut state and the loss-path fade are separate */
    BR_ROOT_FLAG_SHUFFLE_RESULT_STARTED = 0x8000, /* the Shuffle branch of brRootBeginResult started (camera init and archive request); gates cleanup and polling until teardown; the card task itself already runs for the loads and banners */
    BR_ROOT_FLAG_EXPERIENCE_APPLIED = 0x20000,
    BR_ROOT_FLAG_STOCK_EXPANDED = 0x40000,
    BR_ROOT_FLAG_LEVEL_PANEL_CREATED = 0x100000,
    BR_ROOT_FLAG_REWARD_PANEL_SHOWN = 0x200000,
    BR_ROOT_FLAG_DEFER_STATE_ONCE = 0x40,
    BR_ROOT_FLAG_PERSONA_BACKDROP = 0x10000,
    BR_ROOT_FLAG_LEVEL_ENTRANCE_STARTED = 0x80000,
    BR_ROOT_FLAG_PANEL_DRAW_TASK_1 = 0x400000,
} BrRootFlag;

/* BrRootWork requestFlags and completedFlags, distinct from BrRes.loadMask. */
typedef enum BrRootResource
{
    BR_ROOT_RES_SHUFFLE_GROUND = 0x1,
    BR_ROOT_RES_BASE = 0x2,
    BR_ROOT_RES_LEVEL = 0x4
} BrRootResource;

/* Local result mask while building the Shuffle Time card list. */
typedef enum SflBuildFlag
{
    SFL_BUILD_FIRST_PERSONA_SLOT = 0x1,
    SFL_BUILD_SECOND_PERSONA_SLOT = 0x2,
    SFL_BUILD_CURSE_ENABLED = 0x4,
    SFL_BUILD_CURSE_ASSIGNED = 0x8,
    SFL_BUILD_HAS_LEVEL_ELIGIBLE = 0x10
} SflBuildFlag;

#define BR_PERSONA_FLAG_HAS_STATUS_TASK 0x1

typedef enum BrPersonaPhase
{
    BR_PERSONA_PHASE_OPEN_PERSONA = 3,
    BR_PERSONA_PHASE_WAIT_PORTRAIT = 4,
    BR_PERSONA_PHASE_START_LEVEL_MESSAGE = 5,
    BR_PERSONA_PHASE_WAIT_SEQUENCE = 6,
    BR_PERSONA_PHASE_WAIT_FADE_OUT = 0x2,
    BR_PERSONA_PHASE_WAIT_CLOSE_FADE = 0x7,
} BrPersonaPhase;

typedef enum BrpBirthFlag
{
    BRP_BIRTH_FLAG_TRANSITIONING = 0x1,
    BRP_BIRTH_FLAG_LOADING = 0x2,
    BRP_BIRTH_FLAG_MODEL_START_ATTEMPTED = 0x4, // Latched after calling psModelStartAnim, not proof the model is ready.
    BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED = 0x8,
    BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_0 = 0x10, // The slot is in objects[], not the archive index.
    BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_2 = 0x40,
    BRP_BIRTH_FLAG_HAS_MODEL_TASK = 0x80,
    BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_3 = 0x100,
    BRP_BIRTH_FLAG_HAS_EFFECT_1 = 0x20,
} BrpBirthFlag;

typedef enum BrpBirthState
{
    BRP_BIRTH_STATE_HOLD_CARD_TRANSPARENT = 2,
    BRP_BIRTH_STATE_FADE_CARD_IN = 3,
    BRP_BIRTH_STATE_TURN_CARD = 4,
    BRP_BIRTH_STATE_WAIT_PERSONA_EFFECT = 5,
    BRP_BIRTH_STATE_FADE_CARD_OUT = 6,
    BRP_BIRTH_STATE_WAIT_COMBINE_MESSAGES = 10,
    BRP_BIRTH_STATE_HOLD_RESULT = 0x7,
    BRP_BIRTH_STATE_EXIT = 0x8,
    BRP_BIRTH_STATE_ARRIVAL_MESSAGE = 0xb,
} BrpBirthState;

typedef enum BrpParamFlag
{
    BRP_PARAM_FLAG_ACTIVE = 0x1,
    BRP_PARAM_FLAG_HAS_LABEL = 0x2,
    BRP_PARAM_FLAG_STAT_GAIN_FADE = 0x4,
    BRP_PARAM_FLAG_SHOW_STAT_GAINS = 0x8,
    BRP_PARAM_FLAG_SKILL_TIMER = 0x10,
    BRP_PARAM_FLAG_SKILL_CURSOR = 0x20,
    BRP_PARAM_FLAG_HIDDEN = 0x40,
} BrpParamFlag;

typedef enum BrItemFlag
{
    BR_ITEM_FLAG_ACTIVE = 0x1,
    BR_ITEM_FLAG_TRANSITIONING = 0x2,
} BrItemFlag;

typedef enum BrLastLevelPhase
{
    BR_LAST_LEVEL_HERO = 0x2,
    BR_LAST_LEVEL_PERSONA = 0x3,
} BrLastLevelPhase;

typedef enum SflBuildPersonaFlag
{
    SFL_BUILD_PERSONA_LEVEL_LOCKED = 0x1,
    SFL_BUILD_PERSONA_RANGE_CARD = 0x2,
} SflBuildPersonaFlag;

typedef enum SflShufflePick
{
    SFL_PICK_OPEN_GROUP = 0x2,
    SFL_PICK_SHUFFLE = 0x3,
} SflShufflePick;

#endif

#ifndef BR_CARD_IDS_H
#define BR_CARD_IDS_H

/* Shuffle task states identified by the r2 shuffle traces and brRootUpdateShuffleRootTask. */
typedef enum BrCardState
{
    BR_CARD_STATE_NONE = 0,
    BR_CARD_STATE_CREATED = 1,
    BR_CARD_STATE_LOADED = 2,
    BR_CARD_STATE_NO_TUTORIAL = 3,
    BR_CARD_STATE_TUTORIAL = 4, // Provisional name: the tutorial archive is requested here, but the tutorial branch was not traced.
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
    BR_CARD_STATE_REWARD_DONE = 0x17, // Provisional name: the trace reaches this between the reward and the reset; the exact boundary is not established.
    BR_CARD_STATE_CURSE_WARNING = 0x18,
    BR_CARD_STATE_DELAY_SELECTION = 0xa, // Provisional name: Observed skip path bypasses delay; reshuffle acceptance not captured.
    BR_CARD_STATE_WAIT_RESHUFFLE_EXIT = 0x19, // Provisional name: Observed skip path bypasses delay; reshuffle acceptance not captured.
} BrCardState;

/* BrCardWork.flags: the r2 shuffle traces record loading, fading and the card-pick window. */
#define BR_CARD_FLAG_ACTIVE 0x0001u
#define BR_CARD_FLAG_SHUFFLING 0x0020u // Provisional name: the meaning is inferred from the start and pick timings.
#define BR_CARD_FLAG_PICKED_MESSAGE 0x0040u
#define BR_CARD_FLAG_LOADING 0x0080u
#define BR_CARD_FLAG_FADING_OUT 0x0100u
#define BR_CARD_FLAG_DOUBLE_DRAW 0x0200u
#define BR_CARD_FLAG_SHORTEN_REAPER 0x1000u // Provisional name: sflRootEndShuffle sets FLG_FIELD_SHORTEN_REAPER_LIMIT, but the card that triggered it was not identified.

typedef enum BrCardFlag
{
    BR_CARD_FLAG_FIRST_UPDATE = 0x2, // Provisional name: Potential one-update hold only; not sampled set.
} BrCardFlag;

/* Battle-result task states observed in the r2 visit trace (not the shuffle task). */
typedef enum BrRootState
{
    BR_ROOT_STATE_WAIT_FADE_OUT = 0,
    BR_ROOT_STATE_PANEL_SLIDE = 1,
    BR_ROOT_STATE_WAIT_BEGIN_RESULT = 0x2,
    BR_ROOT_STATE_ARCHIVES = 3, // Provisional name: the case waits for brResIsBaseArchiveLoading; the full scope of this state was not traced.
    BR_ROOT_STATE_WAIT_FIELD_PACKS = 0x4,
    BR_ROOT_STATE_REQUEST_HERO_ARCHIVE = 0x5,
    BR_ROOT_STATE_REWARD_SHOWN = 6, // Provisional name: the trace enters this with brPanelSetRewards and brPanelStartSlideIn; the display boundary is uncertain.
    BR_ROOT_STATE_REWARD_PHASE = 7, // Provisional name: the dispatcher advances several reward states; the scope of this one is uncertain.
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
    BR_ROOT_FLAG_FADE_OUT_PENDING = 0x2000,
    BR_ROOT_FLAG_HAS_CARD_TASK = 0x8000,
    BR_ROOT_FLAG_EXPERIENCE_APPLIED = 0x20000,
    BR_ROOT_FLAG_STOCK_EXPANDED = 0x40000,
    BR_ROOT_FLAG_LEVEL_PANEL_CREATED = 0x100000,
    BR_ROOT_FLAG_REWARD_PANEL_SHOWN = 0x200000,
    BR_ROOT_FLAG_DEFER_STATE_ONCE = 0x40, // Provisional name: The early return is after subsystem updates; its timing relative to the two tasks is not traced.
    BR_ROOT_FLAG_PERSONA_BACKDROP = 0x10000, // Provisional name: The backdrop appears on the persona path but its exact draw scope is unclear.
    BR_ROOT_FLAG_LEVEL_ENTRANCE_STARTED = 0x80000, // Provisional name: The entrance latch is near an animation start; whether it marks the entire transition is unknown.
    BR_ROOT_FLAG_PANEL_DRAW_TASK_1 = 0x400000, // Provisional name: The observed branch chooses draw task, but its ordering relative to the level-up display is unverified.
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
    BR_PERSONA_PHASE_WAIT_FADE_OUT = 0x2, // Provisional name: Handlers identify phases; exact fade semantics and repeated start not observed.
    BR_PERSONA_PHASE_WAIT_CLOSE_FADE = 0x7, // Provisional name: Handlers identify phases; exact fade semantics and repeated start not observed.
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
    BRP_BIRTH_FLAG_HAS_EFFECT_1 = 0x20, // Provisional name: Object indices certain but effect visuals and ready-bit lifetime unobserved.
} BrpBirthFlag;

typedef enum BrpBirthState
{
    BRP_BIRTH_STATE_HOLD_CARD_TRANSPARENT = 2,
    BRP_BIRTH_STATE_FADE_CARD_IN = 3,
    BRP_BIRTH_STATE_TURN_CARD = 4,
    BRP_BIRTH_STATE_WAIT_PERSONA_EFFECT = 5,
    BRP_BIRTH_STATE_FADE_CARD_OUT = 6,
    BRP_BIRTH_STATE_WAIT_COMBINE_MESSAGES = 10,
    BRP_BIRTH_STATE_HOLD_RESULT = 0x7, // Provisional name: Visual names from opacity and angle; not traced with actual effects.
    BRP_BIRTH_STATE_EXIT = 0x8, // Provisional name: Visual names from opacity and angle; not traced with actual effects.
    BRP_BIRTH_STATE_ARRIVAL_MESSAGE = 0xb, // Provisional name: Visual names from opacity and angle; not traced with actual effects.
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
    BR_ITEM_FLAG_ACTIVE = 0x1, // Provisional name: Exact background vs entire panel scope unknown.
    BR_ITEM_FLAG_TRANSITIONING = 0x2, // Provisional name: Exact background vs entire panel scope unknown.
} BrItemFlag;

typedef enum BrLastLevelPhase
{
    BR_LAST_LEVEL_HERO = 0x2, // Provisional name: Priority implies last rather than next; fade sequence unobserved.
    BR_LAST_LEVEL_PERSONA = 0x3, // Provisional name: Priority implies last rather than next; fade sequence unobserved.
} BrLastLevelPhase;

typedef enum SflBuildPersonaFlag
{
    SFL_BUILD_PERSONA_LEVEL_LOCKED = 0x1, // Provisional name: Transition marker meaning on special card not traced.
    SFL_BUILD_PERSONA_TRANSITION_PENDING = 0x2, // Provisional name: Transition marker meaning on special card not traced.
} SflBuildPersonaFlag;

typedef enum SflShufflePick
{
    SFL_PICK_OPEN_GROUP = 0x2, // Provisional name: Names follow queued command; not script opcodes.
    SFL_PICK_SHUFFLE = 0x3, // Provisional name: Names follow queued command; not script opcodes.
} SflShufflePick;

#endif

#ifndef CAMP_CAMPIDS_H
#define CAMP_CAMPIDS_H

/* The shared callback sentinel is distinct from the transitionComplete field. */
typedef enum CampAnimationPhase
{
    CAMP_ANIM_DONE = 999
} CampAnimationPhase;

typedef enum CampCommuLoadState
{
    CAMP_COMMU_LOAD_WAIT_SPRITE_PACKS    = 2,
    CAMP_COMMU_LOAD_REQUEST_CARD_ARCHIVE = 3,
    CAMP_COMMU_LOAD_WAIT_CARD_ARCHIVE    = 4,
    CAMP_COMMU_LOAD_WAIT_CARD_TEXTURES   = 5,
    CAMP_COMMU_LOAD_READY                = 9
} CampCommuLoadState;

typedef enum CampCommuState
{
    CAMP_COMMU_REQUEST_LIST        = 2,
    CAMP_COMMU_WAIT_LIST           = 3,
    CAMP_COMMU_LIST_ENTRANCE       = 4,
    CAMP_COMMU_LIST_INPUT          = 5,
    CAMP_COMMU_CLEAR_CARD_TEXTURES = 6,
    CAMP_COMMU_RESET_PORTRAIT      = 7,
    CAMP_COMMU_REQUEST_DETAIL      = 8,
    CAMP_COMMU_WAIT_DETAIL         = 9,
    CAMP_COMMU_DETAIL              = 11
} CampCommuState;

typedef enum CampEquipmentSwapState
{
    CAMP_SWAP_FADE_IN      = 2,
    CAMP_SWAP_FIRST_LIST   = 3,
    CAMP_SWAP_SECOND_LIST  = 4,
    CAMP_SWAP_WAIT_MESSAGE = 5,
    CAMP_SWAP_FADE_OUT     = 6,
    CAMP_SWAP_STOP         = 7
} CampEquipmentSwapState;

typedef enum CampHeroStatusPanelState
{
    CAMP_HERO_STATUS_PANEL_ACTIVE          = 2,
    CAMP_HERO_STATUS_PANEL_FADE_OUT        = 3,
    CAMP_HERO_STATUS_PANEL_WAIT_TRANSITION = 4,
    CAMP_HERO_STATUS_PANEL_EXIT_ANIMATION  = 5
} CampHeroStatusPanelState;

typedef enum CampItemDiscardState
{
    CAMP_DISCARD_FADE_IN      = 2,
    CAMP_DISCARD_LIST_INPUT   = 3,
    CAMP_DISCARD_WAIT_CHOICE  = 4,
    CAMP_DISCARD_WAIT_MESSAGE = 5,
    CAMP_DISCARD_FADE_OUT     = 6,
    CAMP_DISCARD_STOP         = 7
} CampItemDiscardState;

typedef enum CampMemberBlendCommand
{
    CAMP_MEMBER_CMD_PERSONA         = 2,
    CAMP_MEMBER_CMD_FADE_SOURCE     = 3,
    CAMP_MEMBER_CMD_EQUIPMENT_TRADE = 4
} CampMemberBlendCommand;

typedef enum CampMemberBlendMode
{
    CAMP_MEMBER_BLEND_NAKAMA09    = 2,
    CAMP_MEMBER_BLEND_EQU_TRADE01 = 3
} CampMemberBlendMode;

typedef enum CampMemberBlendState
{
    CAMP_MEMBER_BLEND_CREATE_TARGET  = 3,
    CAMP_MEMBER_BLEND_WAIT_INIT      = 4,
    CAMP_MEMBER_BLEND_WAIT_ANIMATION = 5,
    CAMP_MEMBER_BLEND_FADE_SOURCE    = 6,
    CAMP_MEMBER_BLEND_RESTORE_SOURCE = 7
} CampMemberBlendState;

typedef enum CampMemberPersonaState
{
    CAMP_MEMBER_PERSONA_ACTIVE          = 2,
    CAMP_MEMBER_PERSONA_FADE_OUT        = 3,
    CAMP_MEMBER_PERSONA_START_SLIDE_OUT = 4,
    CAMP_MEMBER_PERSONA_SLIDE_OUT       = 5
} CampMemberPersonaState;

typedef enum CampMemberRootState
{
    CAMP_MEMBER_ROOT_POLL_CHILD      = 2,
    CAMP_MEMBER_ROOT_SWITCH_PAGE     = 3,
    CAMP_MEMBER_ROOT_WAIT_CHILD_EXIT = 5,
    CAMP_MEMBER_ROOT_CHANGE_MEMBER   = 6
} CampMemberRootState;

typedef enum CampMemberStatusState
{
    CAMP_MEMBER_STATUS_OPEN_LIST       = 2,
    CAMP_MEMBER_STATUS_LIST_INPUT      = 3,
    CAMP_MEMBER_STATUS_START_FADE_OUT  = 4,
    CAMP_MEMBER_STATUS_FADE_OUT        = 5,
    CAMP_MEMBER_STATUS_START_SLIDE_OUT = 6,
    CAMP_MEMBER_STATUS_SLIDE_OUT       = 7,
    CAMP_MEMBER_STATUS_COMMAND_READY   = 8,
    CAMP_MEMBER_STATUS_OPEN_EQUIPMENT  = 9,
    CAMP_MEMBER_STATUS_WAIT_EQUIPMENT  = 10,
    CAMP_MEMBER_STATUS_EQUIPMENT_INPUT = 11,
    CAMP_MEMBER_STATUS_RETURN_LIST     = 12,
    CAMP_MEMBER_STATUS_WAIT_RETURN     = 13
} CampMemberStatusState;

/* CampMenuWork.state drives the transition. The animation callback has its own substate below. */
typedef enum CampMenuTransition
{
    CAMP_MENU_RUN_OPEN_ROOT                  = 2,
    CAMP_MENU_START_OPEN_STATUS              = 3,
    CAMP_MENU_RUN_OPEN_STATUS                = 4,
    CAMP_MENU_START_TASK_STOP                = 5,
    CAMP_MENU_RUN_TASK_STOP                  = 6,
    CAMP_MENU_START_OPEN_STATUS_PERSONA      = 7,
    CAMP_MENU_RUN_OPEN_STATUS_PERSONA        = 8,
    CAMP_MENU_START_BACK_TO_STATUS           = 9,
    CAMP_MENU_RUN_BACK_TO_STATUS             = 10,
    CAMP_MENU_START_RETURN_ROOT              = 11,
    CAMP_MENU_RUN_RETURN_ROOT                = 12,
    CAMP_MENU_START_CLOSE                    = 13,
    CAMP_MENU_RUN_CLOSE                      = 14,
    CAMP_MENU_START_OPEN_ITEM_TABS           = 15,
    CAMP_MENU_RUN_OPEN_ITEM_TABS             = 16,
    CAMP_MENU_START_OPEN_ITEM_TARGETS        = 17,
    CAMP_MENU_RUN_OPEN_ITEM_TARGETS          = 18,
    CAMP_MENU_START_BACK_TO_ITEMS            = 19,
    CAMP_MENU_RUN_BACK_TO_ITEMS              = 20,
    CAMP_MENU_START_ITEMS_TO_EQUIPMENT       = 21,
    CAMP_MENU_RUN_ITEMS_TO_EQUIPMENT         = 22,
    CAMP_MENU_START_EQUIPMENT_TO_ITEMS       = 23,
    CAMP_MENU_RUN_EQUIPMENT_TO_ITEMS         = 24,
    CAMP_MENU_START_ITEMS_TO_KEY_ITEMS       = 25,
    CAMP_MENU_RUN_ITEMS_TO_KEY_ITEMS         = 26,
    CAMP_MENU_START_EQUIPMENT_TO_KEY_ITEMS   = 27,
    CAMP_MENU_RUN_EQUIPMENT_TO_KEY_ITEMS     = 28,
    CAMP_MENU_START_KEY_ITEMS_TO_ITEMS       = 29,
    CAMP_MENU_RUN_KEY_ITEMS_TO_ITEMS         = 30,
    CAMP_MENU_START_KEY_ITEMS_TO_EQUIPMENT   = 31,
    CAMP_MENU_RUN_KEY_ITEMS_TO_EQUIPMENT     = 32,
    CAMP_MENU_START_OPEN_SOCIAL_LIST         = 33,
    CAMP_MENU_RUN_OPEN_SOCIAL_LIST           = 34,
    CAMP_MENU_START_OPEN_SOCIAL_DETAIL       = 35,
    CAMP_MENU_RUN_OPEN_SOCIAL_DETAIL         = 36,
    CAMP_MENU_START_BACK_TO_SOCIAL_LIST      = 37,
    CAMP_MENU_RUN_BACK_TO_SOCIAL_LIST        = 38,
    CAMP_MENU_START_OPEN_SKILL_LIST          = 39,
    CAMP_MENU_RUN_OPEN_SKILL_LIST            = 40,
    CAMP_MENU_START_OPEN_SKILL_TARGETS       = 41,
    CAMP_MENU_RUN_OPEN_SKILL_TARGETS         = 42,
    CAMP_MENU_START_BACK_TO_SKILL_LIST       = 43,
    CAMP_MENU_RUN_BACK_TO_SKILL_LIST         = 44,
    CAMP_MENU_START_OPEN_EQUIP_ANIMATION     = 45,
    CAMP_MENU_RUN_OPEN_EQUIP_ANIMATION       = 46,
    CAMP_MENU_START_OPEN_EQUIP_ITEMS         = 47,
    CAMP_MENU_RUN_OPEN_EQUIP_ITEMS           = 48,
    CAMP_MENU_START_BACK_TO_EQUIP_CATEGORIES = 49,
    CAMP_MENU_RUN_BACK_TO_EQUIP_CATEGORIES   = 50,
    CAMP_MENU_START_OPEN_PERSONA_ANIMATION   = 51,
    CAMP_MENU_RUN_OPEN_PERSONA_ANIMATION     = 52,
    CAMP_MENU_START_OPEN_PERSONA_DETAIL      = 53,
    CAMP_MENU_RUN_OPEN_PERSONA_DETAIL        = 54,
    CAMP_MENU_START_BACK_TO_PERSONA_LIST     = 55,
    CAMP_MENU_RUN_BACK_TO_PERSONA_LIST       = 56,
    CAMP_MENU_START_OPEN_SYSTEM              = 57,
    CAMP_MENU_RUN_OPEN_SYSTEM                = 58
} CampMenuTransition;

typedef enum CampPcPanelState
{
    CAMP_PC_PANEL_ENTER                = 2,
    CAMP_PC_PANEL_START_SHOW           = 3,
    CAMP_PC_PANEL_SHOW                 = 4,
    CAMP_PC_PANEL_START_SLIDE_OUT_LEFT = 5,
    CAMP_PC_PANEL_SLIDE_OUT_LEFT       = 6,
    CAMP_PC_PANEL_START_SLIDE_IN_LEFT  = 7,
    CAMP_PC_PANEL_SLIDE_IN_LEFT        = 8,
    CAMP_PC_PANEL_START_FADE_IN        = 9,
    CAMP_PC_PANEL_FADE_IN              = 10,
    CAMP_PC_PANEL_START_FADE_OUT       = 11,
    CAMP_PC_PANEL_FADE_OUT             = 12,
    CAMP_PC_PANEL_START_EXIT_RIGHT     = 13,
    CAMP_PC_PANEL_EXIT_RIGHT           = 14
} CampPcPanelState;

typedef enum CampPersonaDisplayState
{
    CAMP_PERSONA_DISPLAY_WAIT_PARSE = 2,
    CAMP_PERSONA_DISPLAY_READY      = 3
} CampPersonaDisplayState;

typedef enum CampPersonaPanelState
{
    CAMP_PERSONA_PANEL_ENTER                  = 2,
    CAMP_PERSONA_PANEL_START_FADE_IN          = 3,
    CAMP_PERSONA_PANEL_FADE_IN                = 4,
    CAMP_PERSONA_PANEL_START_FADE_OUT         = 5,
    CAMP_PERSONA_PANEL_FADE_OUT               = 6,
    CAMP_PERSONA_PANEL_START_EXIT_RIGHT       = 7,
    CAMP_PERSONA_PANEL_EXIT_RIGHT             = 8,
    CAMP_PERSONA_PANEL_START_DETAIL_IN        = 9,
    CAMP_PERSONA_PANEL_DETAIL_IN              = 10,
    CAMP_PERSONA_PANEL_START_DETAIL_OUT       = 11,
    CAMP_PERSONA_PANEL_DETAIL_OUT             = 12,
    CAMP_PERSONA_PANEL_START_RETURN_CROSSFADE = 13,
    CAMP_PERSONA_PANEL_RETURN_CROSSFADE       = 14
} CampPersonaPanelState;

typedef enum CampPersonaTextureState
{
    CAMP_PERSONA_TEXTURE_WAIT_PARSE = 2,
    CAMP_PERSONA_TEXTURE_FINISHED      = 3
} CampPersonaTextureState;

typedef enum CampRootCommand
{
    CAMP_ROOT_CMD_CLOSE   = -2,
    CAMP_ROOT_CMD_PERSONA = 2,
    CAMP_ROOT_CMD_EQUIP   = 3,
    CAMP_ROOT_CMD_STATUS  = 4,
    CAMP_ROOT_CMD_SOCIAL  = 5,
    CAMP_ROOT_CMD_SYSTEM  = 6
} CampRootCommand;

typedef enum CampRootDrawState
{
    CAMP_ROOT_DRAW_REQUEST_ROOT     = 2,
    CAMP_ROOT_DRAW_WAIT_TRANSITION  = 3,
    CAMP_ROOT_DRAW_ENTRY_EFFECT     = 4,
    CAMP_ROOT_DRAW_ENTRY_TRANSITION = 5,
    CAMP_ROOT_DRAW_INPUT            = 6,
    CAMP_ROOT_DRAW_FADE_OUT         = 7,
    CAMP_ROOT_DRAW_FAST_FADE_OUT    = 8,
    CAMP_ROOT_DRAW_FINISH           = 9,
    CAMP_ROOT_DRAW_HOLD_COMMAND     = 10
} CampRootDrawState;

typedef enum CampSkillState
{
    CAMP_SKILL_WAIT_ARCHIVE    = 2,
    CAMP_SKILL_WAIT_SPRITES    = 3,
    CAMP_SKILL_REQUEST_LIST    = 4,
    CAMP_SKILL_LIST_ENTRANCE   = 5,
    CAMP_SKILL_LIST_INPUT      = 6,
    CAMP_SKILL_LIST_EXIT       = 7,
    CAMP_SKILL_REQUEST_TARGETS = 8,
    CAMP_SKILL_TARGET_INPUT    = 9,
    CAMP_SKILL_RETURN_LIST     = 10
} CampSkillState;

typedef enum CampSpriteSetupState
{
    CAMP_SPRITE_SETUP_READY = 3
} CampSpriteSetupState;

typedef enum CampStatusPartsState
{
    CAMP_STATUS_PARTS_REQUEST_STATUS = 2,
    CAMP_STATUS_PARTS_WAIT_STATUS    = 3,
    CAMP_STATUS_PARTS_ACTIVE         = 4,
    CAMP_STATUS_PARTS_REQUEST_ROOT   = 5,
    CAMP_STATUS_PARTS_FADE_OUT       = 6,
    CAMP_STATUS_PARTS_WAIT_DETAIL    = 7,
    CAMP_STATUS_PARTS_SLIDE_OUT      = 8
} CampStatusPartsState;

typedef enum CampTaskState
{
    CAMP_TASK_PREPARE_ROOT   = 2,
    CAMP_TASK_ROOT_COMMAND   = 3,
    CAMP_TASK_WAIT_ROOT_EXIT = 4,
    CAMP_TASK_START_EQUIP    = 5,
    CAMP_TASK_WAIT_EQUIP     = 6,
    CAMP_TASK_START_STATUS   = 9,
    CAMP_TASK_WAIT_STATUS    = 10,
    CAMP_TASK_START_PERSONA  = 11,
    CAMP_TASK_WAIT_PERSONA   = 12,
    CAMP_TASK_START_SOCIAL   = 13,
    CAMP_TASK_WAIT_SOCIAL    = 14,
    CAMP_TASK_START_SYSTEM   = 15,
    CAMP_TASK_WAIT_SYSTEM    = 16,
    CAMP_TASK_START_ITEM     = 17,
    CAMP_TASK_WAIT_ITEM      = 18,
    CAMP_TASK_START_SKILL    = 19,
    CAMP_TASK_WAIT_SKILL     = 20
} CampTaskState;

/* Callback-local substates. Timed and animation-end callbacks can finish at 2; entry callbacks create a task there instead. */
typedef enum CampAnimationCallbackPhase
{
    CAMP_ANIM_TIMED_FINISH = 2,
    CAMP_ANIM_WAIT_END     = 2
} CampAnimationCallbackPhase;

typedef enum CampEntryPhase
{
    CAMP_ANIM_ENTRY_CREATE       = 2,
    CAMP_ANIM_ENTRY_WAIT_INIT    = 3,
    CAMP_ANIM_ENTRY_TIMED_FINISH = 4,
    CAMP_ANIM_ENTRY_WAIT_END     = 4
} CampEntryPhase;

/* These blend cases set alpha on child 2 and can fall through in a single update. */
typedef enum CampBlendPhase
{
    CAMP_ANIM_BLEND_TO_40   = 2,
    CAMP_ANIM_BLEND_TO_20   = 3,
    CAMP_ANIM_BLEND_TO_ZERO = 4
} CampBlendPhase;

/* Rows of the Config page (CampSystemMenuWork::configRow): rows 0..6 index optionValues[] and the seven FLG_OPT_* flags; the row after
 * them is the CONFIRM branch of the page. */
typedef enum CampConfigRow
{
    CAMP_CONFIG_ROW_AUTO_ADVANCE = 2,
    CAMP_CONFIG_ROW_BATTLE_WHEEL_DIRECTION = 5,
    CAMP_CONFIG_ROW_CONFIRM      = 7
} CampConfigRow;

/* Message indices in gCampSystemMessageBmd, not global message IDs. */
typedef enum CampSystemMessage
{
    CAMP_SYSTEM_MSG_CANNOT_DISMISS_EQUIPPED_PERSONA = 2,
    CAMP_SYSTEM_MSG_EQUIP_PERSONA                   = 3,
    CAMP_SYSTEM_MSG_NOTHING_TO_GIVE                 = 4,
    CAMP_SYSTEM_MSG_DISCARD_ITEM                    = 5,
    CAMP_SYSTEM_MSG_CANNOT_DISCARD_EQUIPPED_ITEM    = 6,
    CAMP_SYSTEM_MSG_RETURN_TO_TITLE                 = 7
} CampSystemMessage;

#define CAMP_STATUS_RENDER_STEADY 2

/* Hero equipment slots, excluding overflow. */
#define CAMP_EQUIPMENT_SLOT_CAPACITY 0x12c

#endif

#ifndef FCLROUND2IDS_H
#define FCLROUND2IDS_H

/* The low byte of a fusion effect item/request key; the high byte is a subtype or index. */
typedef enum FclCmbEffItemKind {
    FCLCMBEFF_ITEM_EFFECT        = 1,
    FCLCMBEFF_ITEM_MESH          = 2,
    FCLCMBEFF_ITEM_MODEL         = 3,
    FCLCMBEFF_ITEM_PANEL_SET     = 4,
    FCLCMBEFF_ITEM_CARD_RESOURCE = 5, // Provisional name: the object participates in gcResInit, but its exact resource ownership is unclear
    FCLCMBEFF_ITEM_PANEL         = 6,
    FCLCMBEFF_ITEM_SCENE         = 0x40
} FclCmbEffItemKind;

/* Fusion script handler indices in the dispatch table of fclCmbEffRunScript. */
typedef enum FclCmbEffCmdId {
    FCLCMBEFF_CMD_SET_ITEM_FLAGS      = 1,
    FCLCMBEFF_CMD_START_ITEM          = 2, // Provisional name: the same handler starts effects, fades meshes and controls psModel visibility
    FCLCMBEFF_CMD_SET_POSITION        = 3,
    FCLCMBEFF_CMD_SET_ROTATION        = 4,
    FCLCMBEFF_CMD_SET_FOV             = 5,
    FCLCMBEFF_CMD_MOVE                = 6,
    FCLCMBEFF_CMD_ROTATE              = 7,
    FCLCMBEFF_CMD_PLAY_ANIMATION      = 8,
    FCLCMBEFF_CMD_SET_MODEL_ICON      = 9, // Provisional name: only the accident script uses this handler, and the icon was not observed
    FCLCMBEFF_CMD_PLACE_RESULT_MODEL  = 10, // Provisional name: unused by retail scripts; placement is inferred from the transforms
    FCLCMBEFF_CMD_PLAY_RESULT_ANIM    = 11, // Provisional name: the result model animation is read from code but was not observed
    FCLCMBEFF_CMD_PLAY_SOUND          = 12,
    FCLCMBEFF_CMD_FADE                = 13,
    FCLCMBEFF_CMD_ABORT               = 14, // Provisional name: unused by retail scripts; the abort behavior is inferred from the pool flag
    FCLCMBEFF_CMD_FINISH              = 15,
    FCLCMBEFF_CMD_FINISH_WHEN_IDLE    = 16, // Provisional name: inferred waiting behavior, not observed at runtime
    FCLCMBEFF_CMD_LOAD_SCENE_CAMERA   = 17,
    FCLCMBEFF_CMD_FADE_PSMODEL        = 18,
    FCLCMBEFF_CMD_TILT_PANEL_RING     = 19,
    FCLCMBEFF_CMD_PLAY_ANIM_BY_SPREAD = 20,
    FCLCMBEFF_CMD_TILT_PANELS         = 21,
    FCLCMBEFF_CMD_REVEAL_PANELS       = 22,
    FCLCMBEFF_CMD_SPIN_OUT_PANELS     = 23,
    FCLCMBEFF_CMD_GATHER_PANELS       = 24,
    FCLCMBEFF_CMD_HIDE_PANELS         = 25,
    FCLCMBEFF_CMD_PLAY_SPREAD_EFFECT  = 26,
    FCLCMBEFF_CMD_MUSIC_AND_SKIP      = 27,
    FCLCMBEFF_CMD_DEBUG_FREE_CAMERA   = 28 // Unused by retail scripts.
} FclCmbEffCmdId;

/* FclCmbEffItem, FclCmbEffPool and FclCmbEffWork have separate flag words. */
#define FCLCMBEFF_ITEM_VISIBLE  0x01
#define FCLCMBEFF_PASS_MAIN     0x02
#define FCLCMBEFF_PASS_3D       0x04
#define FCLCMBEFF_PASS_2D_LOW   0x08
#define FCLCMBEFF_PASS_SP       0x10
#define FCLCMBEFF_POOL_FINISHED 0x01
#define FCLCMBEFF_POOL_ABORT    0x02
#define FCLCMBEFF_WORK_PLAYING  0x01
#define FCLCMBEFF_WORK_LOADING  0x02
#define FCLCMBEFF_WORK_RUNNING  0x04

/* Label list indices of fclRowMenuCreate. */
typedef enum FclRowMenuMode {
    FCL_ROW_MENU_VELVET_TOPICS    = 0,
    FCL_ROW_MENU_ELIZABETH_TOPICS = 1,
    FCL_ROW_MENU_ELIZABETH_MENU   = 2
} FclRowMenuMode;

/* Shop load schedule and script facility mode indices. Mode 7 does not start the shop sequence. */
typedef enum FclShopMode {
    FCL_SHOP_POLICE_BOX   = 0,
    FCL_SHOP_BE_BLUE_V    = 1,
    FCL_SHOP_PHARMACY     = 2,
    FCL_SHOP_SCHOOL_STORE = 3,
    FCL_SHOP_ANTIQUES     = 4,
    FCL_SHOP_SOUVENIR     = 5, // Provisional name: pack label only; the shop was not visited in the probe routes
    FCL_SHOP_LOT          = 6, // Provisional name: pack label only; the shop was not visited in the probe routes
    FCL_SHOP_VELVET_ROOM  = 7, // Provisional name: this script mode delegates to the fusion sequence; the broader facility scope is unverified
    FCL_SHOP_ELIZABETH    = 8
} FclShopMode;

/* nmSeqCreateNode ids on gFclShopContext. FclShopMain.nodes is indexed by id minus one. */
typedef enum FclShopNodeKind {
    FCL_SHOP_NODE_ROOT       = 1,
    FCL_SHOP_NODE_BUY        = 2,
    FCL_SHOP_NODE_SELL       = 3,
    FCL_SHOP_NODE_TALK       = 4,
    FCL_SHOP_NODE_TRADE      = 6,
    FCL_SHOP_NODE_ARMSCOMBINE = 7,
    FCL_SHOP_NODE_QUEST      = 8,
    FCL_SHOP_NODE_QUESTCANCEL = 9,
    FCL_SHOP_NODE_BOOK       = 10,
    FCL_SHOP_NODE_BOOKREGIST = 11,
    FCL_SHOP_NODE_HELP       = 12,
    FCL_SHOP_NODE_BG         = 13,
    FCL_SHOP_NODE_MONEY      = 14,
    FCL_SHOP_NODE_SUBTITLE   = 15,
    FCL_SHOP_NODE_LOAD       = 16
} FclShopNodeKind;

/* Category from datGetItemRecord or the category nibble of FclShopItem.attrs. */
typedef enum FclShopItemCategory {
    FCL_SHOP_CAT_WEAPON    = 0,
    FCL_SHOP_CAT_ARMOR     = 1,
    FCL_SHOP_CAT_FOOTWEAR  = 2,
    FCL_SHOP_CAT_ACCESSORY = 3,
    FCL_SHOP_CAT_ITEM      = 4
} FclShopItemCategory;

/* Packed FclShopItem.attrs, built by fclShopPackItemAttrs. */
#define FCL_SHOP_ATTR_KIND_MASK     0x00ff // Provisional name: the low byte is used as an icon and a sort key; its full subtype mapping is unknown
#define FCL_SHOP_ATTR_CATEGORY_MASK 0x0f00 // Provisional name: equipment categories are mapped; the non-equipment subtypes are not fully decoded
#define FCL_SHOP_ATTR_EQUIPMENT     0x1000 // Provisional name: the threshold includes equipment-like records; not all category-mask bits are decoded
#define FCL_SHOP_ATTR_UPPER_KIND    0x2000 // Provisional name: set for database bits 8..15; the use of this marker is unclear
#define FCL_SHOP_ATTR_NON_EQUIPMENT 0x4000 // Provisional name: set outside the equipment-like threshold; not all represented record types are known

/* FclShopListNode.flags. The similar FclShopSlotNode flag 0x100 is not part of this word's naming. */
#define FCL_SHOP_ROW_HIGHLIGHT     0x01 // Provisional name: enables the alternate drawing style; not all uses are selection highlights
#define FCL_SHOP_ROW_ON_SALE       0x02 // Provisional name: denotes sale styling; behavior outside the buy list was not observed
#define FCL_SHOP_ROW_SALE_30       0x04 // Provisional name: rate read from the pricing logic; sale tag not independently observed
#define FCL_SHOP_ROW_SALE_50       0x08 // Provisional name: rate read from the pricing logic; sale tag not independently observed
#define FCL_SHOP_ROW_DIM           0x10 // Provisional name: indicates dim rendering and can gate eligibility; exact scope varies by list
#define FCL_SHOP_ROW_LIMIT_REACHED 0x20 // Provisional name: set on a stock limit path; all causes of the marker are not confirmed
#define FCL_SHOP_ROW_CURRENT       0x40 // Provisional name: marks a current equipment row; not all setters were observed
#define FCL_SHOP_ROW_NEW           0x80

/* FclBankSlot.flags. fclBankManagerGetShownInfo queries the shown bit; debug output names CLOSE and END. */
#define FCL_BANK_USED         0x001
#define FCL_BANK_PENDING      0x002
#define FCL_BANK_READY        0x004 // Provisional name: marks the post-request state; not every transition into it was traced
#define FCL_BANK_SHOWN        0x008 // Provisional name: queried as shown, but can persist during a close transition
#define FCL_BANK_SHARED_OWNER 0x020 // Provisional name: used in owner-sharing logic; which callers rely on it is not fully traced
#define FCL_BANK_CHANNEL1      0x100 // Provisional name: separates the two variants; exact mapping outside the shown-info query is unclear
#define FCL_BANK_CLOSE         0x400
#define FCL_BANK_END           0x800

/* COMSE group 0, fourth stream argument. Names describe triggers, not the audio itself. */
typedef enum NmUiSound {
    NMUI_SOUND_CURSOR                       = 0,
    NMUI_SOUND_CONFIRM                      = 1,
    NMUI_SOUND_CANCEL                       = 2,
    NMUI_SOUND_CUE_3                        = 3, /* Compare an audio capture of the party list and the other cue-3 callers before naming the sound. */
    NMUI_SOUND_CLOSE                        = 4,
    NMUI_SOUND_PAGE                         = 5,
    NMUI_SOUND_SHOP_REWARD_TRADE_OR_BALANCE = 6,
    NMUI_SOUND_ERROR                        = 8
} NmUiSound;

/* COMSE group 0: names describe the equipment and fusion triggers only. */
#define NMUI_SOUND_EQUIP            7
#define NMUI_SOUND_FUSION_EXP_START 10

/* These loader schedules agree on 1..3 and 7, but their phase switches disagree on 4..6. */
typedef enum FclCombineLoadAsset {
    FCL_LOAD_PSSTATUS     = 1,
    FCL_LOAD_SPRITE_PACK  = 2,
    FCL_LOAD_MESSAGE_FILE = 3,
    FCL_LOAD_SCENE        = 4,
    FCL_LOAD_TITLE_BG     = 5,
    FCL_LOAD_BRP_BASE     = 6,
    FCL_LOAD_PACKAGE      = 7
} FclCombineLoadAsset;

typedef enum FclShopLoadAsset {
    FCL_SHOP_LOAD_PSSTATUS         = 1,
    FCL_SHOP_LOAD_SPRITE_PACK      = 2,
    FCL_SHOP_LOAD_MESSAGE_FILE     = 3,
    FCL_SHOP_LOAD_MESSAGE_WINDOW   = 4,
    FCL_SHOP_LOAD_SCENE            = 5,
    FCL_SHOP_LOAD_BG_LAYOUT        = 6,
    FCL_SHOP_LOAD_PACKAGE          = 7
} FclShopLoadAsset;

/* Count separators before aligning the glyph run about x. */
#define FCL_NUMBER_ALIGN_RIGHT     0x1
#define FCL_NUMBER_ALIGN_CENTER    0x2
#define FCL_NUMBER_GROUP_THOUSANDS 0x8

/* Additional FclBankSlot.flags bits, independent of FclBankState. */
typedef enum FclBankFlags
{
    FCL_BANK_FADING = 0x10,
    FCL_BANK_OPEN   = 0x200,
    FCL_BANK_KILL   = 0x1000
} FclBankFlags;

typedef enum FclBankState
{
    FCL_BANK_STATE_FADE_IN        = 2,
    FCL_BANK_STATE_SHOWN          = 3,
    FCL_BANK_STATE_START_FADE_OUT = 4,
    FCL_BANK_STATE_FADE_OUT       = 5
} FclBankState;

typedef enum FclHelpState
{
    FCL_HELP_ENTER        = 2,
    FCL_HELP_WAIT_MENU    = 3,
    FCL_HELP_SELECT       = 4,
    FCL_HELP_WAIT_TOPIC   = 5,
    FCL_HELP_WAIT_MESSAGE = 6
} FclHelpState;

typedef enum FclRewardKind
{
    FCL_REWARD_PERSONA = 2,
    FCL_REWARD_MONEY   = 3
} FclRewardKind;

/* Alternate digit sets use the second glyph range. */
#define FCL_DIGITS_02B     2
#define FCL_DIGITS_02A_ALT 3
#define FCL_DIGITS_02B_ALT 4

#endif

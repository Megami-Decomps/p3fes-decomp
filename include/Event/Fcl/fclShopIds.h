#ifndef EVENT_FCL_FCLSHOPIDS_H
#define EVENT_FCL_FCLSHOPIDS_H

typedef enum FclQuantityFlags
{
    FCL_QUANTITY_ACTIVE = 1,
    FCL_QUANTITY_BUYING = 2,
    FCL_QUANTITY_SELLING = 4,
    FCL_QUANTITY_AT_MAX = 8,
    FCL_QUANTITY_AT_MIN = 0x10,
    FCL_QUANTITY_ACCEPTED = 0x400,
    FCL_QUANTITY_CANCELLED = 0x800
} FclQuantityFlags;

typedef enum FclAntiqueFrame
{
    FCL_ANTIQUE_FRAME_FUSION_BASE     = 2,
    FCL_ANTIQUE_FRAME_FUSION_PERSONAS = 3,
    FCL_ANTIQUE_FRAME_DEFAULT         = 4
} FclAntiqueFrame;

typedef enum FclAntiqueOptions
{
    FCL_ANTIQUE_INCLUDE_FUSION = 0x2
} FclAntiqueOptions;

typedef enum FclArmsPhase
{
    FCL_ARMS_SELECT_BASE           = 2,
    FCL_ARMS_SHOW_EQUIPPED_WEAPON  = 3,
    FCL_ARMS_WAIT_EQUIPPED_WEAPON  = 4,
    FCL_ARMS_ENTER_PERSONAS        = 5,
    FCL_ARMS_SELECT_PERSONA        = 6,
    FCL_ARMS_ENTER_STATUS          = 7,
    FCL_ARMS_STATUS                = 8,
    FCL_ARMS_SHOW_EQUIPPED_PERSONA = 9,
    FCL_ARMS_WAIT_EQUIPPED_PERSONA = 10,
    FCL_ARMS_WAIT_PREVIEW          = 11,
    FCL_ARMS_PREVIEW               = 12,
    FCL_ARMS_ASK_FUSION            = 13,
    FCL_ARMS_FUSION_CHOICE         = 14,
    FCL_ARMS_SHOW_DELIVERY         = 15,
    FCL_ARMS_WAIT_DELIVERY         = 16,
    FCL_ARMS_CONSUME_INPUTS        = 17
} FclArmsPhase;

typedef enum FclBookDetail
{
    FCL_DETAIL_CHECK_SUMMON  = 5,
    FCL_DETAIL_SUMMON_CHOICE = 6,
    FCL_DETAIL_WAIT_ERROR    = 7,
    FCL_DETAIL_SHOW_SUMMONED = 8,
    FCL_DETAIL_WAIT_SUMMONED = 9,
    FCL_DETAIL_CLOSE         = 10
} FclBookDetail;

typedef enum FclBookFlags
{
    FCL_BOOK_FLAG_DETAIL_OPEN     = 0x1,
    FCL_BOOK_FLAG_ARCANA_SORT     = 0x2,
    FCL_BOOK_FLAG_FIRST_DRAW_PASS = 0x4
} FclBookFlags;

typedef enum FclBookMode
{
    FCL_BOOK_MODE_SUMMON   = -8,
    FCL_BOOK_MODE_REGISTER = -9
} FclBookMode;

typedef enum FclBookPhase
{
    FCL_BOOK_SELECT      = 2,
    FCL_BOOK_OPEN_DETAIL = 3,
    FCL_BOOK_DETAIL      = 4
} FclBookPhase;

typedef enum FclBookSprite
{
    FCL_BOOK_SPRITE_ROW_CURSOR        = 2,
    FCL_BOOK_SPRITE_REGISTRATION_RATE = 3,
    FCL_BOOK_SPRITE_ARCANA_SORT       = 4,
    FCL_BOOK_SPRITE_LEVEL_SORT        = 5,
    FCL_BOOK_SPRITE_LIST_LEFT         = 6,
    FCL_BOOK_SPRITE_LIST_RIGHT        = 7,
    FCL_BOOK_SPRITE_BROWSE_TITLE      = 8,
    FCL_BOOK_SPRITE_REGISTER_TITLE    = 9,
    FCL_BOOK_SPRITE_REGISTER_ALL      = 10,
    FCL_BOOK_SPRITE_DESCRIPTION_FRAME = 11,
    FCL_BOOK_SPRITE_ARCANA_AND_NAME   = 12,
    FCL_BOOK_SPRITE_SCROLLBAR         = 13
} FclBookSprite;

typedef enum FclBuyOptions
{
    FCL_BUY_OPTION_WEAPONS        = 0x1,
    FCL_BUY_OPTION_ARMOR          = 0x2,
    FCL_BUY_OPTION_CHECK_NEW_ROWS = 0x4
} FclBuyOptions;

typedef enum FclBuyPhase
{
    FCL_BUY_SELECT              = 2,
    FCL_BUY_BEGIN_QUANTITY      = 3,
    FCL_BUY_QUANTITY            = 4,
    FCL_BUY_SHOW_EQUIP_FULL     = 5,
    FCL_BUY_WAIT_EQUIP_FULL     = 6,
    FCL_BUY_SHOW_ROW_LIMIT      = 7,
    FCL_BUY_WAIT_ROW_LIMIT      = 8,
    FCL_BUY_ASK_PURCHASE        = 9,
    FCL_BUY_PURCHASE_CHOICE     = 10,
    FCL_BUY_ENTER_PARTY         = 11,
    FCL_BUY_PARTY               = 12,
    FCL_BUY_ASK_EQUIP           = 13,
    FCL_BUY_EQUIP_CHOICE        = 14,
    FCL_BUY_SHOW_EQUIPPED       = 15,
    FCL_BUY_WAIT_EQUIPPED       = 16,
    FCL_BUY_SHOW_AFTER_PURCHASE = 17,
    FCL_BUY_WAIT_AFTER_PURCHASE = 18,
    FCL_BUY_SHOW_RANK           = 19,
    FCL_BUY_WAIT_RANK           = 20,
    FCL_BUY_CHECK_RANK          = 21
} FclBuyPhase;

typedef enum FclCompareState
{
    FCL_COMPARE_FADE_IN        = 2,
    FCL_COMPARE_START_FADE_OUT = 3,
    FCL_COMPARE_FADE_OUT       = 4,
    FCL_COMPARE_SHOWN          = 5
} FclCompareState;

typedef enum FclComparisonFlags
{
    FCL_COMPARISON_ACTIVE = 0x1
} FclComparisonFlags;

typedef enum FclDateKind
{
    FCL_DATE_DAYS_FROM_START = 2
} FclDateKind;

typedef enum FclEquipMatch
{
    FCL_EQUIP_MATCH_RANK_INDEX_CEILING = 0x1, /* Reject equipped rank indices above the packed index. */
    FCL_EQUIP_MATCH_IGNORE_EXACT_RANK  = 0x2,
    FCL_EQUIP_MATCH_IGNORE_EFFECT      = 0x4,
    FCL_EQUIP_MATCH_INCLUDE_EQUIPPED   = 0x8
} FclEquipMatch;

typedef enum FclEquipReward
{
    FCL_EQUIP_REWARD_EXTRA_RNG_DRAW       = 0x1,
    FCL_EQUIP_REWARD_BYPASS_ZERO_RNG_GATE = 0x2, /* With EXTRA_RNG_DRAW, draw even for a zero rank nibble. */
    FCL_EQUIP_REWARD_KEEP_ROLLED_EFFECT   = 0x4
} FclEquipReward;

typedef enum FclFormatSlot
{
    FCL_FORMAT_SLOT_PERSONA = 2,
    FCL_FORMAT_SLOT_NUMBER  = 3,
    FCL_FORMAT_SLOT_EMPTY   = 4
} FclFormatSlot;

typedef enum FclLineFlags
{
    FCL_LINE_ELIZABETH_ZERO_LINK_ONLY = 0x1, /* Elizabeth line set. */
    FCL_LINE_CONSUME_FLAG             = 0x2,
    FCL_LINE_POLICE_ZERO_LINK_ONLY    = 0x4 /* Police line set. */
} FclLineFlags;

typedef enum FclListRowMode
{
    FCL_LIST_ROW_SELECTED          = 0x1,
    FCL_LIST_ROW_HIDE_PRICE_COLUMN = 0x2,
    FCL_LIST_ROW_IGNORE_DIM        = 0x4
} FclListRowMode;

typedef enum FclListWorkFlags
{
    FCL_LIST_WORK_CURSOR_HIDDEN    = 0x1,
    FCL_LIST_WORK_DISCOUNT_APPLIED = 0x2
} FclListWorkFlags;

typedef enum FclMarkerMotion
{
    FCL_MARKER_ON_CLOSE = 5,
    FCL_MARKER_ON_MOVE  = 7
} FclMarkerMotion;

typedef enum FclMenuRowFlags
{
    FCL_MENU_ROW_UNAVAILABLE = 0x1
} FclMenuRowFlags;

#define FCL_MONEY_CMD_SLIDE_IN_SECOND  2
#define FCL_MONEY_CMD_SLIDE_OUT_SECOND 3

/* Slide phases of the money panels (ramped for ten ticks each): the first moves the balance panel along X, the second the balance-with-price panel and also pushes the
 * single balance aside; the panels are drawn fully opaque. The CMD values are the command numbers, the flag values the phase bits. */
typedef enum FclMoneyFadeFlags
{
    FCL_MONEY_SLIDE_IN_FIRST   = 0x1,
    FCL_MONEY_SLIDE_OUT_FIRST  = 0x2,
    FCL_MONEY_SLIDE_IN_SECOND  = 0x4,
    FCL_MONEY_SLIDE_OUT_SECOND = 0x8
} FclMoneyFadeFlags;

/* Packed icon and category codes, not the class bits in the item table. */
typedef enum FclPackedKind
{
    FCL_PACKED_SWORD_1H    = 0x1,
    FCL_PACKED_BOW         = 0x2,
    FCL_PACKED_SPEAR       = 0x3,
    FCL_PACKED_AXE         = 0x4,
    FCL_PACKED_FIST        = 0x5,
    FCL_PACKED_GUN         = 0x6,
    FCL_PACKED_ARMOR       = 0x109,
    FCL_PACKED_FOOTWEAR    = 0x20a,
    FCL_PACKED_ACCESSORY   = 0x30b,
    FCL_PACKED_NORMAL_ITEM = 0x40d,
    FCL_PACKED_KEY_ITEM    = 0x40e
} FclPackedKind;

typedef enum FclPersonaStatMask
{
    FCL_PERSONA_STAT_MASK_MAGIC     = 0x2,
    FCL_PERSONA_STAT_MASK_ENDURANCE = 0x4,
    FCL_PERSONA_STAT_MASK_AGILITY   = 0x8,
    FCL_PERSONA_STAT_MASK_LUCK      = 0x10
} FclPersonaStatMask;

typedef enum FclRegisterPhase
{
    FCL_REGISTER_SELECT          = 2,
    FCL_REGISTER_WAIT_PREVIEW    = 3,
    FCL_REGISTER_PREVIEW         = 4,
    FCL_REGISTER_ASK_ONE         = 5,
    FCL_REGISTER_CHOOSE_ONE      = 6,
    FCL_REGISTER_SHOW_REGISTERED = 7,
    FCL_REGISTER_WAIT_REGISTERED = 8,
    FCL_REGISTER_SHOW_LIST_EMPTY = 9,
    FCL_REGISTER_WAIT_LIST_EMPTY = 10,
    FCL_REGISTER_ASK_ALL         = 11,
    FCL_REGISTER_CHOOSE_ALL      = 12,
    FCL_REGISTER_SHOW_ALL_DONE   = 13,
    FCL_REGISTER_WAIT_ALL_DONE   = 14
} FclRegisterPhase;

typedef enum FclRequestMessageSlot
{
    FCL_REQUEST_SLOT_REQUIREMENT_ITEM     = 2,
    FCL_REQUEST_SLOT_REQUIREMENT_NAME_COLUMN = 3, /* the name-column (rank) index of the required item, 2 for any rank */
    FCL_REQUEST_SLOT_REWARD_ITEM_ID       = 7,
    FCL_REQUEST_SLOT_REWARD_NAME_COLUMN   = 8
} FclRequestMessageSlot;

/* Additional FclRequestMessageSlot indices. */
#define FCL_REQUEST_SLOT_REWARD_NAME  5
#define FCL_REQUEST_SLOT_REWARD_COUNT 6
#define FCL_REQUEST_SLOT_FEE_BASE     9
#define FCL_REQUEST_SLOT_END_MONTH    10
#define FCL_REQUEST_SLOT_END_DAY      11
#define FCL_REQUEST_SLOT_SORT_KEY     12

typedef enum FclRequestPanel
{
    FCL_REQUEST_PANEL_LIST_HEADER  = 2,
    FCL_REQUEST_PANEL_DETAIL       = 3,
    FCL_REQUEST_PANEL_CALENDAR     = 4,
    FCL_REQUEST_PANEL_LIST_VARIANT = 5,
    FCL_REQUEST_PANEL_BACKGROUND   = 6,
    FCL_REQUEST_PANEL_SCROLLBAR    = 7
} FclRequestPanel;

typedef enum FclRequestState
{
    FCL_REQUEST_UNAVAILABLE = 2,
    FCL_REQUEST_DONE        = 3
} FclRequestState;

typedef enum FclRequirementKind
{
    FCL_REQUIREMENT_PERSONA    = 2,
    FCL_REQUIREMENT_MONEY      = 3,
    FCL_REQUIREMENT_EVENT_FLAG = 4
} FclRequirementKind;

typedef enum FclScreenPanel
{
    FCL_PANEL_MONEY            = 2,
    FCL_PANEL_SUMMON_MONEY     = 3,
    FCL_PANEL_ROOT             = 4,
    FCL_PANEL_ITEM_LIST        = 5,
    FCL_PANEL_SELL             = 6,
    FCL_PANEL_TRADE            = 7,
    FCL_PANEL_PARTY            = 8,
    FCL_PANEL_FUSION_PERSONAS  = 9,
    FCL_PANEL_FUSION_STATUS    = 10,
    FCL_PANEL_FUSION_PREVIEW   = 11,
    FCL_PANEL_BOOK_LIST        = 12,
    FCL_PANEL_BOOK_MODEL       = 13,
    FCL_PANEL_BOOK_INFO        = 14,
    FCL_PANEL_REGISTER_LIST    = 15,
    FCL_PANEL_REGISTER_PREVIEW = 16,
    FCL_PANEL_PARTICLES        = 17
} FclScreenPanel;

typedef enum FclSellPhase
{
    FCL_SELL_SELECT             = 2,
    FCL_SELL_SHOW_CURRENT_ERROR = 3,
    FCL_SELL_WAIT_CURRENT_ERROR = 4,
    FCL_SELL_BEGIN_QUANTITY     = 5,
    FCL_SELL_QUANTITY           = 6,
    FCL_SELL_ASK_SALE           = 7,
    FCL_SELL_SALE_CHOICE        = 8
} FclSellPhase;

typedef enum FclShopAction
{
    FCL_SHOP_ACTION_SELL             = 2,
    FCL_SHOP_ACTION_TALK_OR_HELP     = 3,
    FCL_SHOP_ACTION_LEAVE            = 4,
    FCL_SHOP_ACTION_BUY_WEAPONS      = 5,
    FCL_SHOP_ACTION_BUY_ARMOR        = 6,
    FCL_SHOP_ACTION_ARMS_COMBINE     = 7,
    FCL_SHOP_ACTION_TRADE_ITEMS      = 8,
    FCL_SHOP_ACTION_TRADE_CARDS      = 9,
    FCL_SHOP_ACTION_REQUEST          = 10,
    FCL_SHOP_ACTION_CANCEL_REQUEST   = 11,
    FCL_SHOP_ACTION_COMPENDIUM       = 12,
    FCL_SHOP_ACTION_REGISTER_PERSONA = 13
} FclShopAction;

typedef enum FclShopDrawFlags
{
    FCL_DRAW_ROW_SELECTED = 0x1
} FclShopDrawFlags;

typedef enum FclShopMainFlags
{
    FCL_SHOP_MAIN_RANK_UP_PENDING    = 0x1,
    FCL_SHOP_MAIN_REQUEST_BATCH      = 0x2,
    FCL_SHOP_MAIN_STOCK_OFFER        = 0x4,
    FCL_SHOP_MAIN_EXPIRED_HANDLED    = 0x8,
    FCL_SHOP_MAIN_REPORT_INTRO_SHOWN = 0x10,
    FCL_SHOP_MAIN_PANEL_DRAW_PASS    = 0x20
} FclShopMainFlags;

typedef enum FclShopMotionPhase
{
    FCL_PANEL_MOTION_END_NOW = 2
} FclShopMotionPhase;

/* Result word of a shop node. The subtitle callback uses a separate mask at the same offset. */
typedef enum FclShopNodeFlags
{
    FCL_SHOP_NODE_FINISHED         = 0x1,
    FCL_SHOP_NODE_WAITING          = 0x2,
    FCL_SHOP_NODE_CLOSE_COMPARISON = 0x4,
    FCL_SHOP_NODE_REPORT_ONE       = 0x8
} FclShopNodeFlags;

typedef enum FclShopSeqFlags
{
    FCL_SHOP_SEQ_SUPPRESS_DRAW = 0x2
} FclShopSeqFlags;

/* The main dispatch states double as inputs to fclShopBuyNodeInit, not the option bits of the list it creates. */
typedef enum FclShopState
{
    FCL_SHOP_STATE_EXIT_FADE                    = 2,
    FCL_SHOP_STATE_WAIT_EXIT_FADE               = 3,
    FCL_SHOP_STATE_START_LOAD                   = 4,
    FCL_SHOP_STATE_WAIT_LOAD                    = 5,
    FCL_SHOP_STATE_OPEN_WINDOWS                 = 6,
    FCL_SHOP_STATE_WAIT_INTRO_MESSAGE           = 7,
    FCL_SHOP_STATE_WAIT_INTRO_FRAME_CLOSE       = 8,
    FCL_SHOP_STATE_GREET                        = 9,
    FCL_SHOP_STATE_WAIT_GREETING                = 10,
    FCL_SHOP_STATE_SHOW_STOCK_OFFER             = 11,
    FCL_SHOP_STATE_WAIT_STOCK_OFFER             = 12,
    FCL_SHOP_STATE_CHECK_PENDING                = 13,
    FCL_SHOP_STATE_START_EXPIRED_INTRO          = 14,
    FCL_SHOP_STATE_WAIT_EXPIRED_INTRO           = 15,
    FCL_SHOP_STATE_SHOW_DEADLINE_REMINDER       = 16,
    FCL_SHOP_STATE_WAIT_DEADLINE_REMINDER       = 17,
    FCL_SHOP_STATE_START_REPORT_INTRO           = 18,
    FCL_SHOP_STATE_WAIT_REPORT_INTRO            = 19,
    FCL_SHOP_STATE_SHOW_REQUEST_FEEDBACK        = 20,
    FCL_SHOP_STATE_WAIT_REQUEST_FEEDBACK        = 21,
    FCL_SHOP_STATE_CHECK_REQUIREMENT_AND_REWARD = 22,
    FCL_SHOP_STATE_WAIT_BEFORE_DEFERRAL         = 23,
    FCL_SHOP_STATE_WAIT_REWARD_CHOICE           = 24,
    FCL_SHOP_STATE_WAIT_REWARD_INTRO            = 25,
    FCL_SHOP_STATE_SHOW_REWARD_RECEIPT          = 26,
    FCL_SHOP_STATE_WAIT_REWARD_RECEIPT          = 27,
    FCL_SHOP_STATE_COMMIT_REWARD                = 28,
    FCL_SHOP_STATE_SHOW_DEFERRAL                = 29,
    FCL_SHOP_STATE_WAIT_DEFERRAL                = 30,
    FCL_SHOP_STATE_END_REQUEST_BATCH            = 31,
    FCL_SHOP_STATE_WAIT_BATCH_END               = 32,
    FCL_SHOP_STATE_START_DELIVERY               = 33,
    FCL_SHOP_STATE_WAIT_DELIVERY_INTRO          = 34,
    FCL_SHOP_STATE_CHECK_EQUIPMENT_SPACE        = 35,
    FCL_SHOP_STATE_WAIT_DELIVERY_FULL           = 36,
    FCL_SHOP_STATE_RECEIVE_EQUIPMENT            = 37,
    FCL_SHOP_STATE_WAIT_RECEIPT                 = 38,
    FCL_SHOP_STATE_REFRESH_STOCK                = 39,
    FCL_SHOP_STATE_SHOW_STOCK_REFRESH           = 40,
    FCL_SHOP_STATE_WAIT_STOCK_REFRESH           = 41,
    FCL_SHOP_STATE_DISPATCH_ROOT                = 42,
    FCL_SHOP_STATE_POLL_ROOT                    = 43,
    FCL_SHOP_STATE_START_BUY_DEFAULT            = 44,
    FCL_SHOP_STATE_START_BUY_WEAPONS            = 45,
    FCL_SHOP_STATE_START_BUY_ARMOR              = 46,
    FCL_SHOP_STATE_POLL_BUY                     = 47,
    FCL_SHOP_STATE_START_SELL                   = 48,
    FCL_SHOP_STATE_POLL_SELL                    = 49,
    FCL_SHOP_STATE_START_HELP                   = 50,
    FCL_SHOP_STATE_POLL_HELP                    = 51,
    FCL_SHOP_STATE_START_TALK                   = 52,
    FCL_SHOP_STATE_POLL_TALK                    = 53,
    FCL_SHOP_STATE_BEGIN_EXIT                   = 54,
    FCL_SHOP_STATE_REQUEST_EXIT_FADE            = 55,
    FCL_SHOP_STATE_ADVANCE_LINK                 = 56,
    FCL_SHOP_STATE_WAIT_RANK_MESSAGE            = 57,
    FCL_SHOP_STATE_START_RANK_CARD              = 58,
    FCL_SHOP_STATE_WAIT_RANK_CARD               = 59,
    FCL_SHOP_STATE_SHOW_RANK_FOLLOWUP           = 60,
    FCL_SHOP_STATE_WAIT_RANK_FOLLOWUP           = 61,
    FCL_SHOP_STATE_RESUME_AFTER_RANK            = 62,
    FCL_SHOP_STATE_START_ARMS_COMBINE           = 63,
    FCL_SHOP_STATE_POLL_ARMS_COMBINE            = 64,
    FCL_SHOP_STATE_SHOW_DELIVERY_DATE           = 65,
    FCL_SHOP_STATE_WAIT_DELIVERY_DATE           = 66,
    FCL_SHOP_STATE_SHOW_NO_MATERIALS            = 67,
    FCL_SHOP_STATE_WAIT_NO_MATERIALS            = 68,
    FCL_SHOP_STATE_START_TRADE_DEFAULT          = 69,
    FCL_SHOP_STATE_POLL_TRADE_DEFAULT           = 70,
    FCL_SHOP_STATE_START_TRADE_ALT              = 71,
    FCL_SHOP_STATE_POLL_TRADE_ALT               = 72,
    FCL_SHOP_STATE_START_QUEST                  = 73,
    FCL_SHOP_STATE_POLL_QUEST                   = 74,
    FCL_SHOP_STATE_START_QUEST_CANCEL           = 75,
    FCL_SHOP_STATE_POLL_QUEST_CANCEL            = 76,
    FCL_SHOP_STATE_START_BOOK                   = 77,
    FCL_SHOP_STATE_POLL_BOOK                    = 78,
    FCL_SHOP_STATE_START_BOOK_REGIST            = 79,
    FCL_SHOP_STATE_POLL_BOOK_REGIST             = 80
} FclShopState;

typedef enum FclSlotMenuFlags
{
    FCL_SLOT_MENU_ROW_PASS      = 0x1,
    FCL_SLOT_MENU_ACCEPTED_LIST = 0x2
} FclSlotMenuFlags;

/* Negative list selectors, not item category bits. */
typedef enum FclSpecialList
{
    FCL_SPECIAL_LIST_TRADE_DEFAULT   = -2,
    FCL_SPECIAL_LIST_TRADE_ALTERNATE = -3,
    FCL_SPECIAL_LIST_FUSION_BASE     = -4,
    FCL_SPECIAL_LIST_FUSION_PERSONAS = -5
} FclSpecialList;

typedef enum FclStockEntryFlags
{
    FCL_STOCK_ENTRY_SALE    = 0x1,
    FCL_STOCK_ENTRY_SALE_30 = 0x2,
    FCL_STOCK_ENTRY_SALE_50 = 0x4,
    FCL_STOCK_ENTRY_LIMITED = 0x8
} FclStockEntryFlags;

typedef enum FclTradeFlags
{
    FCL_TRADE_DELIVERY_PRESENT = 0x1, /* Set before checking the delivery date. */
    FCL_TRADE_TWO_DAY_DELIVERY = 0x2
} FclTradeFlags;

/* Shared list states. Trade, request acceptance and cancellation use different prompt sequences in between. */
typedef enum FclTradeListPhase
{
    FCL_TRADE_LIST_SELECT          = 2,
    FCL_TRADE_LIST_CHECK_REMAINING = 9
} FclTradeListPhase;

typedef enum FclTradePhase
{
    FCL_TRADE_SHOW_LIMIT = 3,
    FCL_TRADE_WAIT_LIMIT = 4,
    FCL_TRADE_SHOW_OFFER = 5,
    FCL_TRADE_WAIT_OFFER = 6
} FclTradePhase;

typedef enum FclQuestPhase
{
    FCL_QUEST_SHOW_ACCEPT        = 3,
    FCL_QUEST_WAIT_ACCEPT        = 4,
    FCL_QUEST_SHOW_DEADLINE      = 5,
    FCL_QUEST_WAIT_DEADLINE      = 6,
    FCL_QUEST_SHOW_REQUEST_LIMIT = 7,
    FCL_QUEST_WAIT_REQUEST_LIMIT = 8
} FclQuestPhase;

typedef enum FclQuestCancelPhase
{
    FCL_QUESTCANCEL_SHOW_FEE               = 3,
    FCL_QUESTCANCEL_WAIT_FEE               = 4,
    FCL_QUESTCANCEL_SHOW_CANCEL            = 5,
    FCL_QUESTCANCEL_WAIT_CANCEL            = 6,
    FCL_QUESTCANCEL_SHOW_DEADLINE_REMINDER = 7,
    FCL_QUESTCANCEL_WAIT_DEADLINE_REMINDER = 8
} FclQuestCancelPhase;

/* Combination of the buy and fusion options in the antique menu. */
#define FCL_ANTIQUE_PRESET_FUSION_AND_BUY 3

/* Book animation groups. A group may start several sprite streams. */
typedef enum FclBookPanelGroup
{
    FCL_BOOK_GROUP_ROW_CURSOR        = 2,
    FCL_BOOK_GROUP_DESCRIPTION_FRAME = 11,
    FCL_BOOK_GROUP_ARCANA_AND_NAME   = 12,
    FCL_BOOK_GROUP_SCROLL            = 13,
    FCL_BOOK_GROUP_LIST_CONTENT      = 14,
    FCL_BOOK_GROUP_BROWSE_CONTROLS   = 15,
    FCL_BOOK_GROUP_REGISTER_CONTROLS = 16
} FclBookPanelGroup;

/* Trade requirements: full inventory or insufficient materials. */
#define FCL_OFFER_ROW_UNAVAILABLE 0x10

#define FCL_PARTY_PANEL_EQUIPMENT_FRAMES 3

/* Purchase-message tiers, tested from largest to smallest. */
typedef enum FclTierFlags
{
    FCL_TIER_FLAG_FAVORITE_SMALL  = 0x4,
    FCL_TIER_FLAG_FAVORITE_MIDDLE = 0x8,
    FCL_TIER_FLAG_FAVORITE_LARGE  = 0x10
} FclTierFlags;

#endif

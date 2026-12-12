#ifndef EVENT_FCL_FCLSHOPBGIDS_H
#define EVENT_FCL_FCLSHOPBGIDS_H

typedef enum FclAntiqueBackdropOp
{
    FCL_ANTIQUE_BACKDROP_ROOT_IN         = 5,
    FCL_ANTIQUE_BACKDROP_FUSION_PICK_IN  = 6,
    FCL_ANTIQUE_BACKDROP_TRADE_IN        = 7,
    FCL_ANTIQUE_BACKDROP_PREVIEW_IN      = 8,
    FCL_ANTIQUE_BACKDROP_BUY_IN          = 9,
    FCL_ANTIQUE_BACKDROP_ROOT_OUT        = 10,
    FCL_ANTIQUE_BACKDROP_FUSION_PICK_OUT = 11,
    FCL_ANTIQUE_BACKDROP_TRADE_OUT       = 12,
    FCL_ANTIQUE_BACKDROP_PREVIEW_OUT     = 13,
    FCL_ANTIQUE_BACKDROP_BUY_OUT         = 14
} FclAntiqueBackdropOp;

typedef enum FclAntiqueOperation
{
    FCL_ANTIQUE_DECOR_ENTER_BASE          = 23,
    FCL_ANTIQUE_DECOR_LEAVE_BASE          = 24,
    FCL_ANTIQUE_DECOR_ENTER_PERSONAS      = 25,
    FCL_ANTIQUE_DECOR_LEAVE_PERSONAS      = 26,
    FCL_ANTIQUE_DECOR_ENTER_PREVIEW       = 27,
    FCL_ANTIQUE_DECOR_LEAVE_PREVIEW       = 28,
    FCL_ANTIQUE_DECOR_ENTER_BUY           = 29,
    FCL_ANTIQUE_DECOR_LEAVE_BUY           = 30,
    FCL_ANTIQUE_DECOR_ENTER_TRADE_DEFAULT = 31,
    FCL_ANTIQUE_DECOR_LEAVE_TRADE_DEFAULT = 32,
    FCL_ANTIQUE_DECOR_ENTER_TRADE_ALT     = 33,
    FCL_ANTIQUE_DECOR_LEAVE_TRADE_ALT     = 34
} FclAntiqueOperation;

typedef enum FclBackgroundTarget
{
    FCL_BG_TARGET_ENTER_BUY           = 2,
    FCL_BG_TARGET_ENTER_SELL          = 3,
    FCL_BG_TARGET_LEAVE_BUY           = 4,
    FCL_BG_TARGET_LEAVE_SELL          = 5,
    FCL_BG_TARGET_ENTER_TRADE_DEFAULT = 6,
    FCL_BG_TARGET_ENTER_TRADE_ALT     = 7,
    FCL_BG_TARGET_LEAVE_TRADE_DEFAULT = 8,
    FCL_BG_TARGET_LEAVE_TRADE_ALT     = 9,
    FCL_BG_TARGET_ENTER_FUSION        = 10,
    FCL_BG_TARGET_BASE_TO_PERSONA     = 11,
    FCL_BG_TARGET_PERSONA_TO_PREVIEW  = 12,
    FCL_BG_TARGET_LEAVE_FUSION        = 13,
    FCL_BG_TARGET_PERSONA_TO_BASE     = 14,
    FCL_BG_TARGET_PREVIEW_TO_PERSONA  = 15,
    FCL_BG_TARGET_SUBMIT_DELIVERY     = 16,
    FCL_BG_TARGET_SHOW_STATUS         = 17,
    FCL_BG_TARGET_HIDE_STATUS         = 18
} FclBackgroundTarget;

/* Operations common to background layers. The layer callback decides what later operation numbers do. */
typedef enum FclBgEventOp
{
    FCL_BG_OP_DEACTIVATE = 2,
    FCL_BG_OP_EXIT       = 4
} FclBgEventOp;

typedef enum FclBgLayerFlags
{
    FCL_BG_LAYER_ACTIVE     = 0x1,
    FCL_BG_LAYER_ACTIVATION_LATCH = 0x2, // Provisional name: The bit may clear before the fade ends
    FCL_BG_LAYER_SETUP_DONE = 0x4
} FclBgLayerFlags;

typedef enum FclBgManagerFlags
{
    FCL_BG_MANAGER_ACTIVE          = 0x1,
    FCL_BG_MANAGER_DISPATCH_EVENTS = 0x2,
    FCL_BG_MANAGER_TARGET_PENDING  = 0x4
} FclBgManagerFlags;

typedef enum FclBgPhase
{
    FCL_BG_PHASE_HIGH_LOW = 2,
    FCL_BG_PHASE_NODE     = 3,
    FCL_BG_PHASE_HIGH_TOP = 4
} FclBgPhase;

typedef enum FclIconFlags
{
    FCL_ICON_FADE_IN  = 0x1,
    FCL_ICON_FADE_OUT = 0x2,
    FCL_ICON_WAITING  = 0x4,
    FCL_ICON_FINISH   = 0x8
} FclIconFlags;

typedef enum FclMaestroOperation
{
    FCL_MAESTRO_OP_DEACTIVATE      = 2,
    FCL_MAESTRO_OP_FADE_IN         = 3,
    FCL_MAESTRO_OP_FADE_OUT        = 4,
    FCL_MAESTRO_OP_HIDE_AND_REWIND = 36
} FclMaestroOperation;

typedef enum FclMaestroOptions
{
    FCL_MAESTRO_OPT_OVERRIDE      = 0x1,
    FCL_MAESTRO_OPT_LOOP          = 0x2,
    FCL_MAESTRO_OPT_NO_DELTA_TIME = 0x4,
    FCL_MAESTRO_OPT_NO_HOLD       = 0x8,
    FCL_MAESTRO_OPT_NO_REWIND     = 0x10
} FclMaestroOptions;

typedef enum FclMaestroTransitionFlags
{
    FCL_MAESTRO_FADE_IN  = 0x1,
    FCL_MAESTRO_FADE_OUT = 0x2
} FclMaestroTransitionFlags;

typedef enum FclSubtitleCue
{
    FCL_SUBTITLE_BUY_LIST             = 2,
    FCL_SUBTITLE_BUY_QUANTITY         = 3,
    FCL_SUBTITLE_SELL_LIST            = 4,
    FCL_SUBTITLE_SELL_QUANTITY        = 5,
    FCL_SUBTITLE_BUY_SLIDE            = 6,
    FCL_SUBTITLE_BUY_FADE             = 7,
    FCL_SUBTITLE_SELL_SLIDE           = 8,
    FCL_SUBTITLE_SELL_FADE            = 9,
    FCL_SUBTITLE_TRADE_DEFAULT_START  = 10,
    FCL_SUBTITLE_TRADE_DEFAULT_END    = 11,
    FCL_SUBTITLE_TRADE_ALT_START      = 12,
    FCL_SUBTITLE_TRADE_ALT_END        = 13,
    FCL_SUBTITLE_FUSION_BASE_START    = 14,
    FCL_SUBTITLE_FUSION_BASE_END      = 15,
    FCL_SUBTITLE_FUSION_PERSONA_START = 16,
    FCL_SUBTITLE_FUSION_PERSONA_END   = 17
} FclSubtitleCue;

/* Pending subtitle transitions, not the cue indices. */
typedef enum FclSubtitleFlags
{
    FCL_SUBTITLE_FLAG_ROOT_START           = 0x1,
    FCL_SUBTITLE_FLAG_ROOT_END             = 0x2,
    FCL_SUBTITLE_FLAG_BUY_LIST             = 0x4,
    FCL_SUBTITLE_FLAG_BUY_QUANTITY         = 0x8,
    FCL_SUBTITLE_FLAG_SELL_LIST            = 0x10,
    FCL_SUBTITLE_FLAG_SELL_QUANTITY        = 0x20,
    FCL_SUBTITLE_FLAG_BUY_SLIDE            = 0x40,
    FCL_SUBTITLE_FLAG_BUY_FADE             = 0x80,
    FCL_SUBTITLE_FLAG_SELL_SLIDE           = 0x100,
    FCL_SUBTITLE_FLAG_SELL_FADE            = 0x200,
    FCL_SUBTITLE_FLAG_TRADE_DEFAULT_START  = 0x400,
    FCL_SUBTITLE_FLAG_TRADE_DEFAULT_END    = 0x800,
    FCL_SUBTITLE_FLAG_TRADE_ALT_START      = 0x1000,
    FCL_SUBTITLE_FLAG_TRADE_ALT_END        = 0x2000,
    FCL_SUBTITLE_FLAG_FUSION_BASE_START    = 0x4000,
    FCL_SUBTITLE_FLAG_FUSION_BASE_END      = 0x8000,
    FCL_SUBTITLE_FLAG_FUSION_PERSONA_START = 0x10000,
    FCL_SUBTITLE_FLAG_FUSION_PERSONA_END   = 0x20000
} FclSubtitleFlags;

typedef enum FclTitleSlideFlags
{
    FCL_SLIDE_FADE_FORWARD = 0x1,
    FCL_SLIDE_VISIBLE      = 0x2
} FclTitleSlideFlags;

typedef enum FclDiscOp
{
    FCL_DISC_QUADRANTS_ROOT = 5,
    FCL_DISC_QUADRANTS_BUY  = 6,
    FCL_DISC_QUADRANTS_SELL = 7
} FclDiscOp;

typedef enum FclBeadRingOp
{
    FCL_BEAD_RING_BUY  = 5,
    FCL_BEAD_RING_SELL = 6
} FclBeadRingOp;

typedef enum FclSchoolKanjiOp
{
    FCL_SCHOOL_KANJI_BUY_IN  = 5,
    FCL_SCHOOL_KANJI_BUY_OUT = 10
} FclSchoolKanjiOp;

/* Background list ID used to synchronize the accessory ring. */
#define FCL_ACCESSORY_RING_FRAME_SOURCE 4

#endif

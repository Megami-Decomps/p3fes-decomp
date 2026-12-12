#ifndef BP_ROOT_IDS_H
#define BP_ROOT_IDS_H

/* BpRootWork.flags: r2 wheel and target-selection traces. */
#define BP_ROOT_FLAG_COMMAND_INPUT 0x00000004u
#define BP_ROOT_FLAG_COMMAND_DECIDED 0x00000008u
#define BP_ROOT_FLAG_BIT_04 0x00000010u // Need a draw trace of bausDraw during the R1 view; the captured view shows no panel.
#define BP_ROOT_FLAG_SELECTION_REQUESTED 0x00000200u
#define BP_ROOT_FLAG_TARGET_SELECTION 0x00010000u
#define BP_ROOT_FLAG_BIT_17 0x00020000u // Need a BpRootWork flag trace of a banner shown while the target display is active.

/* BcmPanel.flags2: one bit selects the active union layout; not BcmWork.flags. */
#define BCM_PANEL_LIST_ITEM 0x01u
#define BCM_PANEL_LIST_SKILL 0x02u
#define BCM_PANEL_LIST_OPERATION 0x04u
#define BCM_PANEL_LIST_PERSONA 0x08u

/* Party panel lifetime and selection. */
typedef enum BppMainFlag
{
    BPP_MAIN_FLAG_HAS_SELECTED_UNIT = 0x1,
    BPP_MAIN_FLAG_ENTRIES_CREATED = 0x2,
    BPP_MAIN_FLAG_DETAIL_ACTIVE = 0x4,
    BPP_MAIN_FLAG_ENABLED = 0x80,
} BppMainFlag;

/* BppMainWork.flags: bppMainUpdate slides out when any of these bits is set. */
#define BPP_MAIN_FLAG_HIDE_FOR_COMMAND 0x10u // Provisional name: the r2 R1 trace ties this to the order view, not to command choice.
#define BPP_MAIN_FLAG_HIDE_FOR_ANALYZE 0x20u // Provisional name: the setter/clearer indicate Analyze, but the pair did not run in the traces.
#define BPP_MAIN_FLAG_HIDE_FOR_ACTION 0x40u

#define BCM_OPERATION_DISPLAY_SUPPORT 2

typedef enum BcmOverlayKind
{
    BCM_OVERLAY_CONFIRMED_SKILL = 3,
    BCM_OVERLAY_CONFIRMED_ITEM = 4
} BcmOverlayKind;

typedef enum BcmPanelFlag
{
    BCM_PANEL_FLAG_BUILT = 0x1,
    BCM_PANEL_FLAG_TAB_TRANSITION = 0x2,
    BCM_PANEL_FLAG_DRAW_OPERATION_TAIL = 0x4,
    BCM_PANEL_FLAG_OVERLAY_ANIMATING = 0x8,
    BCM_PANEL_FLAG_HIDE_RUSH_HINT = 0x10,
} BcmPanelFlag;

typedef enum BcmPanelMode
{
    BCM_PANEL_MODE_CURSOR_UP = 2,
    BCM_PANEL_MODE_TAB_TRANSITION = 3,
    BCM_PANEL_MODE_OVERLAY_OPEN = 4,
    BCM_PANEL_MODE_OVERLAY_CLOSE = 5,
    BCM_PANEL_MODE_CURSOR_RESET = 0x8, // Provisional name: Reset/overlay animation boundaries not independently traced.
} BcmPanelMode;

/* curTab and prevTab select one tab, not a combination of BCM_PANEL_LIST bits. */
typedef enum BcmPanelTab
{
    BCM_TAB_SKILL = 2,
    BCM_TAB_OPERATION = 3,
    BCM_TAB_PERSONA = 4
} BcmPanelTab;

#define BCM_WHEEL_ITEM_ENABLED 0x1

typedef enum BpDialogFlag
{
    BP_DIALOG_FLAG_OPEN = 0x1,
    BP_DIALOG_FLAG_ANSWERED = 0x2,
    BP_DIALOG_FLAG_HAS_TEXTS = 0x4,
    BP_DIALOG_FLAG_CLOSING = 0x8,
    BP_DIALOG_FLAG_INPUT_READY = 0x10
} BpDialogFlag;

/* Options passed from the battle formation to the hit popup. */
typedef enum BpEffectOption
{
    BP_EFFECT_CRITICAL = 0x1,
    BP_EFFECT_WEAK = 0x2,
    BP_EFFECT_MISS_GLYPH = 0x4,
    BP_EFFECT_BLOCK_GLYPH = 0x8,
    BP_EFFECT_HP_DELTA = 0x10,
    BP_EFFECT_SP_DELTA = 0x20,
    BP_EFFECT_DOWN_GLYPH = 0x40,
    BP_EFFECT_ALL_CANDIDATES_SKILL = 0x80, // Skill targeting kind 1 or 2; not the number of hits.
} BpEffectOption;

#define BP_PALETTE_FLAG_HAS_COLORS 0x1

/* BpResWork.destroyFlags records resources that can be released. */
typedef enum BpResourceReady
{
    BP_RES_READY_PANEL = 0x1,
    BP_RES_READY_PARTY_SLOT_0 = 0x10,
    BP_RES_READY_PARTY_SLOT_1 = 0x20,
    BP_RES_READY_PARTY_SLOT_2 = 0x40,
    BP_RES_READY_TMX = 0x80,
    BP_RES_READY_TUTORIAL = 0x100
} BpResourceReady;

/* BpResWork.requestFlags groups the party textures with their panel. */
typedef enum BpResourceRequest
{
    BP_RES_REQUEST_PANEL = 0x1,
    BP_RES_REQUEST_TMX = 0x2,
    BP_RES_REQUEST_TUTORIAL = 0x4
} BpResourceRequest;

typedef enum BpRootFlag
{
    BP_ROOT_FLAG_ANALYZE_OPEN = 0x100,
    BP_ROOT_FLAG_LOADING_RESOURCES = 0x400,
    BP_ROOT_FLAG_FUSION_SPELL_MESSAGE = 0x1000,
    BP_ROOT_FLAG_ANALYZE_REQUESTED = 0x2000,
    BP_ROOT_FLAG_INTRO_CONFIGURED = 0x4000,
    BP_ROOT_FLAG_WAIT_INTRO_EFFECT = 0x8000,
} BpRootFlag;

typedef enum BpRushFlag
{
    BP_RUSH_FLAG_ACTIVE = 0x1,
    BP_RUSH_FLAG_HIDE = 0x10,
    BP_RUSH_FLAG_SECONDARY_HIDE = 0x20,
    BP_RUSH_FLAG_SHOW_SPINNER = 0x40
} BpRushFlag;

typedef enum BpTutorialType
{
    BP_TUTORIAL_TARTARUS_3 = 2,
    BP_TUTORIAL_TARTARUS_4 = 3
} BpTutorialType;

#define BPE_FLAG_ACTIVE 0x1u

typedef enum BseFlag
{
    BSE_FLAG_SELECTION_PENDING = 0x1,
    BSE_FLAG_CANCELLED = 0x2
} BseFlag;

typedef enum BcmWheelDrawMask
{
    BCM_WHEEL_DRAW_SLOT_A = 0x1,
    BCM_WHEEL_DRAW_SLOT_B = 0x2,
} BcmWheelDrawMask;

typedef enum BpPersonaFlag
{
    BP_PERSONA_FLAG_HAS_STATUS_TASK = 0x1,
    BP_PERSONA_FLAG_STATUS_CHECK_PENDING = 0x2,
} BpPersonaFlag;

/* Logical edges after the frame flips. */
typedef enum BpQuadEdge
{
    BP_QUAD_EDGE_BOTTOM = 2,
    BP_QUAD_EDGE_TOP_RIGHT = 4,
    BP_QUAD_EDGE_LEFT = 0x3, // Provisional name: Color-defined orientation, mode 6 UV contradicts bottom-left. Never correct the mapping.
    BP_QUAD_EDGE_BOTTOM_RIGHT = 0x5, // Provisional name: Color-defined orientation, mode 6 UV contradicts bottom-left. Never correct the mapping.
    BP_QUAD_EDGE_BOTTOM_LEFT_COLOR_TOP_RIGHT_UV = 0x6, // Provisional name: Color-defined orientation, mode 6 UV contradicts bottom-left. Never correct the mapping.
    BP_QUAD_EDGE_TOP_LEFT = 0x7, // Provisional name: Color-defined orientation, mode 6 UV contradicts bottom-left. Never correct the mapping.
} BpQuadEdge;

typedef enum BausRowFlag
{
    BAUS_ROW_FLAG_PROJECTION_FAILED = 0x1, // Provisional name: Visible projection failure only inferred from return and skip.
} BausRowFlag;

typedef enum BpTutorialStep
{
    BP_TUT_STEP_CLOSE_FINAL_MESSAGE = 0x2, // Provisional name: Transition names describe handlers only; no tutorial progress trace.
    BP_TUT_STEP_CLOSE_BEFORE_POPUP = 0x3, // Provisional name: Transition names describe handlers only; no tutorial progress trace.
    BP_TUT_STEP_WAIT_CUT_IN_FOR_POPUP = 0x4, // Provisional name: Transition names describe handlers only; no tutorial progress trace.
    BP_TUT_STEP_CLOSE_POPUP = 0x5, // Provisional name: Transition names describe handlers only; no tutorial progress trace.
    BP_TUT_STEP_WAIT_NEXT_CUT_IN = 0x6, // Provisional name: Transition names describe handlers only; no tutorial progress trace.
    BP_TUT_STEP_WAIT_CUT_IN_END = 0x7, // Provisional name: Transition names describe handlers only; no tutorial progress trace.
} BpTutorialStep;

typedef enum OpTitleFlag
{
    OP_TITLE_FLAG_ACTIVE = 0x1, // Provisional name: opTitleIsReady might report a busy transition rather than readiness.
    OP_TITLE_FLAG_TRANSITION_ACTIVE = 0x4, // Provisional name: opTitleIsReady might report a busy transition rather than readiness.
} OpTitleFlag;

#endif

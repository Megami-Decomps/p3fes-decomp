#ifndef BCM_IDS_H
#define BCM_IDS_H

/* r2 wheel, skill, tactics and support traces of BcmWork.state. */
typedef enum BcmMenuState
{
    BCM_STATE_WHEEL = 0,
    BCM_STATE_SKILL_LIST = 1,
    BCM_STATE_ITEM_LIST = 2,
    BCM_STATE_PERSONA_LIST = 3,
    BCM_STATE_OPERATION_LIST = 4,
    BCM_STATE_TACTICS_LIST = 5,
    BCM_STATE_SUPPORT_LIST = 6,
    BCM_STATE_FUSION_SPELL_MESSAGE = 9, // Provisional name: bcmStartFusionSpellMessage sets this state, but the window lifetime was not traced on BcmWork.
    BCM_STATE_TACTICS_TUTORIAL = 10, // Provisional name: bcmStartTacticsTutorial and bpTutIsActive identify the window; no trace of this tutorial phase.
    BCM_STATE_BASIC_TUTORIAL = 11, // Provisional name: bcmStartBasicTutorial and bpTutaIsActive identify the window; no trace of this tutorial phase.
} BcmMenuState;

/* Wheel position, not a BtlCommandId or an availableCommands bit. */
typedef enum BcmWheelEntry
{
    BCM_WHEEL_ATTACK = 0,
    BCM_WHEEL_SKILL = 1,
    BCM_WHEEL_ITEM = 2,
    BCM_WHEEL_OPERATION = 3, // Provisional name: the retail debug string says OPERATION, but the menu label says Tactics.
    BCM_WHEEL_PERSONA = 4,
    BCM_WHEEL_ESCAPE = 5,
    BCM_WHEEL_WAIT = 6,
} BcmWheelEntry;

/* bcmBuildOperationRows creates the header, member and support rows. */
typedef enum BcmActionRowType
{
    BCM_ROW_ALL_MEMBERS = 0,
    BCM_ROW_MEMBER = 1,
    BCM_ROW_SUPPORT = 2,
} BcmActionRowType;

#define BCM_SKILL_ROW_FUSION_SPELL 0x2
#define BCM_SKILL_ROW_UNUSABLE 0x1 // Provisional name: Confirm is blocked, but whether the panel bit always means unusable rather than another display restriction is unresolved.

#define BCM_ACTION_ROW_TACTIC_ASSIGNED 0x1
#define BCM_ACTION_ROW_ORGIA_LOCKED 0x2 // Provisional name: Orgia suppresses input here but the lifetime of this row lock outside the list is unknown.

/* bcmCreateSupportList stores these kinds before building the overlay. */
typedef enum BcmSupportRow
{
    BCM_SUPPORT_ANALYZE = 0,
    BCM_SUPPORT_REQUEST_HELP = 1, // Provisional name: the Request Help confirm path was not exercised in the support trace.
    BCM_SUPPORT_ROW_2 = 2, // Need a supportKind 1 fixture with SKILL_ORACLE and a trace of selecting this row.
} BcmSupportRow;

/* BcmWork.flags: r2 command-wheel, list, support and shortcut traces. */
#define BCM_FLAG_INPUT_LOCKED 0x00000001u
#define BCM_FLAG_SKILL_LIST 0x00000002u
#define BCM_FLAG_ITEM_LIST 0x00000004u
#define BCM_FLAG_PERSONA_LIST 0x00000008u
#define BCM_FLAG_OPERATION_LIST 0x00000010u
#define BCM_FLAG_COMMAND_DECIDED 0x00000020u
#define BCM_FLAG_REFRESHED 0x00000040u // Provisional name: the refresh lifetime is inferred from the update clear and route timing.
#define BCM_FLAG_NO_SKILL_USABLE 0x00000080u // Provisional name: the unavailable-skill path was not traced with the flag set.
#define BCM_FLAG_NO_ITEM_USABLE 0x00000100u // Provisional name: the unavailable-item path was not traced with the flag set.
#define BCM_FLAG_NO_OPERATION_ROWS 0x00000200u // Provisional name: the empty operation list was not traced with the flag set.
#define BCM_FLAG_NO_PERSONA_SWITCH 0x00000400u // Provisional name: the no-switch path was not traced with the flag set.
#define BCM_FLAG_TACTICS_LIST 0x00001000u
#define BCM_FLAG_SUPPORT_LIST 0x00002000u
#define BCM_FLAG_ANALYZE_MESSAGE 0x00004000u // Provisional name: may encode Analyze unavailability rather than the lifetime of its message.
#define BCM_FLAG_OWNED_RESOURCE 0x00800000u
#define BCM_FLAG_ALL_OUT_REQUESTED 0x02000000u
#define BCM_FLAG_WAIT_REQUESTED 0x04000000u
#define BCM_FLAG_SUPPORT_SHORTCUT 0x80000000u
#define BCM_FLAG_PANEL_FADE_OUT_REQUEST 0x08000000u // Provisional name: the request/hold distinction comes from the setters; bcmUpdate treats the bits alike.
#define BCM_FLAG_PANEL_FADE_OUT_HOLD 0x10000000u // Provisional name: the request/hold distinction comes from the setters; bcmUpdate treats the bits alike.
#define BCM_FLAG_SUSPENDED 0x20000000u

/* snd_benc/panel/bp_all.bin +0x71200 (18 rows BR_OPECMD_*) */
typedef enum BcmSupportMessage
{
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_ASK_KIND0 = 0x0,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_YES_NO_KIND0 = 0x1,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_DONE_KIND0 = 0x2,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_ASK_KIND1 = 0x3,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_YES_NO_KIND1 = 0x4,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_DONE_KIND1 = 0x5,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_ASK_EMPRESS_EMPEROR = 0x6,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_YES_NO_EMPRESS_EMPEROR = 0x7,
    BCM_SUPPORT_MSG_ANALYZE_CANCEL_DONE_EMPRESS_EMPEROR = 0x8,
    BCM_SUPPORT_MSG_HELP_CANCEL_ASK = 0x9,
    BCM_SUPPORT_MSG_HELP_CANCEL_YES_NO = 0xa,
    BCM_SUPPORT_MSG_HELP_CANCEL_DONE = 0xb,
    BCM_SUPPORT_MSG_CALL_CANCEL_ASK = 0xc,
    BCM_SUPPORT_MSG_CALL_CANCEL_YES_NO = 0xd,
    BCM_SUPPORT_MSG_CALL_CANCEL_DONE = 0xe,
    BCM_SUPPORT_MSG_ORACLE_CANCEL_ASK = 0xf,
    BCM_SUPPORT_MSG_ORACLE_CANCEL_YES_NO = 0x10,
    BCM_SUPPORT_MSG_ORACLE_CANCEL_DONE = 0x11
} BcmSupportMessage;

/* availableCommands uses its own ordering; these are not the panelFlags bits. */
typedef enum BcmAvailableCommand
{
    BCM_AVAILABLE_SKILL = 0x1,
    BCM_AVAILABLE_ITEM = 0x2,
    BCM_AVAILABLE_OPERATION = 0x4,
    BCM_AVAILABLE_PERSONA = 0x8,
    BCM_AVAILABLE_ESCAPE = 0x10,
    BCM_AVAILABLE_ATTACK = 0x20,
    BCM_AVAILABLE_WAIT = 0x40
} BcmAvailableCommand;

/* Resources queued for destruction by bcmUpdate. */
typedef enum BcmDestroy
{
    BCM_DESTROY_SKILL_LIST = 0x1,
    BCM_DESTROY_COMMAND_RESOURCES = 0x2,
    BCM_DESTROY_OPERATION_LIST = 0x4
} BcmDestroy;

/* panelFlags disables commands on the wheel. */
typedef enum BcmDisabledCommand
{
    BCM_DISABLE_ATTACK = 0x1,
    BCM_DISABLE_SKILL = 0x2,
    BCM_DISABLE_ITEM = 0x4,
    BCM_DISABLE_PERSONA = 0x8,
    BCM_DISABLE_ESCAPE = 0x10,
    BCM_DISABLE_WAIT = 0x20,
    BCM_DISABLE_OPERATION = 0x40
} BcmDisabledCommand;

typedef enum BcmFlag
{
    BCM_FLAG_ORACLE_REQUESTED = 0x8000,
    BCM_FLAG_HELP_REQUESTED = 0x10000,
    BCM_FLAG_ANALYZE_TIMER_AT_OPEN = 0x20000,
    BCM_FLAG_ORACLE_TIMER_AT_OPEN = 0x40000,
    BCM_FLAG_HELP_TIMER_AT_OPEN = 0x80000,
    BCM_FLAG_ORACLE_USED = 0x100000,
    BCM_FLAG_HELP_BLOCKED = 0x200000
} BcmFlag;

/* Local refresh mask in bcmUpdate. */
typedef enum BcmRefresh
{
    BCM_REFRESH_WHEEL = 0x1,
    BCM_REFRESH_SKILL = 0x2,
    BCM_REFRESH_ITEM = 0x4,
    BCM_REFRESH_PERSONA = 0x8,
    BCM_REFRESH_OPERATION = 0x10,
    BCM_REFRESH_TACTICS = 0x20,
    BCM_REFRESH_SUPPORT = 0x40
} BcmRefresh;

#define BCM_SUPPORT_KIND_NONE 2

/* BcmWork.supportSubState, separate from the outer menu state. */
typedef enum BcmSupportState
{
    BCM_SUPPORT_STATE_WAIT_ANALYZE = 2,
    BCM_SUPPORT_STATE_ANALYZE_CANCEL_CHOICE = 3,
    BCM_SUPPORT_STATE_ANALYZE_CANCEL_DONE = 4,
    BCM_SUPPORT_STATE_HELP_CANCEL_CHOICE = 5,
    BCM_SUPPORT_STATE_HELP_CANCEL_DONE = 6,
    BCM_SUPPORT_STATE_ORACLE_CANCEL_CHOICE = 7,
    BCM_SUPPORT_STATE_ORACLE_CANCEL_DONE = 8,
    BCM_SUPPORT_STATE_WAIT_OVERLAY_CLOSE = 9
} BcmSupportState;

typedef enum BcmTutorialFlag
{
    BCM_TUTORIAL_FUSION_SPELL = 0x1,
    BCM_TUTORIAL_TACTICS = 0x2,
    BCM_TUTORIAL_BASIC = 0x4
} BcmTutorialFlag;

#endif

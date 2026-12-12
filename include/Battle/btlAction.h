#ifndef BTLACTION_H
#define BTLACTION_H

#include "Battle/btlTarget.h"
#include "Battle/btlActionHitFlags.h"
#include "rw/std/stddef.h"
typedef struct BtlUnit BtlUnit;

// 28 bytes
typedef struct BtlCommandRecord
{
    u8 hitSpacing;    // 0x00. Frames between the hits of one attack, 0 = the default of 1 (btlCommandGetHitSpacing)
    u8 pad_01;
    u16 flags;        // 0x02. See BtlCommandFlag
    u32 lightColor;   // 0x04. Packed RGBA; alpha in the high byte, zero when unused
    u32 fieldColorA;  // 0x08. Replaces the field ambient color while set
    u32 fieldColorB;  // 0x0c
    u32 charColorA;   // 0x10
    u32 charColorB;   // 0x14
    s32 charTint;     // 0x18
} BtlCommandRecord;

// BtlCommandRecord.flags
typedef enum
{
    BTL_COMMAND_FLAG_PAIRED_PLACEMENT_2 = 0x1, // Enables movement and paired placement category 2 for physical skills.
    BTL_COMMAND_FLAG_PHYSICAL_PLACEMENT_0 = 0x200, // Physical skills select placement category 0 even when unpaired.
    BTL_COMMAND_FLAG_SELECT_CAST_ANIM_24 = 0x400, // Select logical animation 24 instead of 25 during the fusion cast.
    BTL_COMMAND_FLAG_FIXED_CAMERA = 0x4000, // The command is shot from a fixed camera (btlCameraCommandHasFlag4000; the camera scripts of Megidola / Megidolaon / Morning Star / Die for Me switch on it)
    BTL_COMMAND_FLAG_CONTACT_WAIT_FORMATION = 0x4, // Provisional name: Contact wait timing versus formation attachment not confirmed.
    BTL_COMMAND_FLAG_NO_CAMERA_SIDE_VIEW = 0x10, // Provisional name: Side-view helper names are provisional (name_sources.txt:9996-97); polarity certain, precise shot uncertain.
    BTL_COMMAND_FLAG_PREFER_CAMERA_SIDE_VIEW = 0x20, // Provisional name: Shot label rests on provisional camera helpers.
    BTL_COMMAND_FLAG_SKIP_SKILL_CAMERA = 0x40, // Provisional name: May skip a subset only; endpoints unclear.
    BTL_COMMAND_FLAG_SKIP_RECITE_ANIMATION = 0x100, // Provisional name: May be specific to enemy Death.
    BTL_COMMAND_FLAG_ALLY_CAST_CAMERA = 0x1000, // Provisional name: Purpose may be fusion-specific.
    BTL_COMMAND_FLAG_CHAIN_HIT_FORMATION = 0x2000, // Provisional name: Not known which prior packet is intended at every hit.
} BtlCommandFlag;

/* How long one hit of an attack animation lasts and how long the next waits (two entries per row: first and later hits). */
typedef struct BtlAttackTiming
{
    s16 duration; // 0x00. -1 when the animation's own length is used
    s8 delay;     // 0x02. Frames before the next hit's animation, -1 for the default
    u8 pad_0003;
} BtlAttackTiming;
/* Attack timing rows per held-weapon type (0x007ce4c4) and per party member, indexed by charId - 2 (0x007ce4c8). */
extern BtlAttackTiming (*gBtlWeaponAttackTimings)[2];
extern BtlAttackTiming (*gBtlPartyAttackTimings)[2];

u32 btlCommandGetPlacementCategory(BtlUnit* persona, BtlUnit* unit, s16 commandId, s32 paired);
u32 btlCommandIsMovement(BtlUnit* unit, s16 commandId, s32 allowMove);

// BtlAction.flags: btlOrderUpdate starts queued actions and btlOrderFinishAction clears the bit.
typedef enum
{
    BTLACTION_FLAG_UPDATE_ENABLED = 0x1, // btlActionEnableUpdate / btlActionDisableUpdate
    BTLACTION_FLAG_INTERRUPT = 0x4, // Provisional name: This bit marks the queued action list; not all of its users are confirmed interrupts.
    BTLACTION_FLAG_ROUNDUP_READY = 0x8, // The all-out attack can be offered at the end of the turn (btlActionUpdateStateReady sets it when a target is knocked down or stumbles)
    BTLACTION_FLAG_STAY_HOME = 0x10, // The actor attacks from its place: btlActionInitStateMoveTarget sets it when the target is already within reach
    BTLACTION_FLAG_ESCAPED = 0x20,   // The unit escaped (btlActionUpdateStateEscape); btlCheckBattleEnd skips the action
    BTLACTION_FLAG_COMBO_ATTACK = 0x4000, // A combo attack (camera state ATTACKCOMB), set while Battle.flags allows combo attacks
} BtlActionFlag;

// BtlAction.activeFlags
typedef enum
{
    BTLACTION_ACTIVE_HAS_UNIT = 0x1,   // The action owns a unit (btlActionSetUnit sets it, btlActionUpdateStateExit clears it); every action-list scan tests it first
    BTLACTION_ACTIVE_FINISHED = 0x2,   // btlActionUpdateStateExit ends with it: btlActionUpdateAll can unlink the action
    BTLACTION_ACTIVE_IN_BATTLE = 0x8,  // The unit is in the turn order: btlActionCreateWithUnit sets it, an escape or a boss scene that removes the unit clears it
    BTLACTION_ACTIVE_HAS_PERSONA = 0x10, // The unit has its persona unit (btlUnitInitPersona ran): the skill state picks the persona cast from it
    BTLACTION_ACTIVE_ENEMIES_LEFT_QUERIED = 0x40, // Provisional name: May be shared more generally with One More voice requests.
} BtlActionActiveFlag;

typedef enum
{
    BTLACTION_STATE_NON,
    BTLACTION_STATE_STANDBY,
    BTLACTION_STATE_START,
    BTLACTION_STATE_STARTHOME,
    BTLACTION_STATE_CHANGEFORMA,
    BTLACTION_STATE_COMMAND,
    BTLACTION_STATE_TARGET,
    BTLACTION_STATE_ANALYZE,
    BTLACTION_STATE_AI,
    BTLACTION_STATE_AUTO,
    BTLACTION_STATE_SUPPORT,
    BTLACTION_STATE_BAD,
    BTLACTION_STATE_READY,
    BTLACTION_STATE_MOVETARGET,
    BTLACTION_STATE_MOVEHOME,
    BTLACTION_STATE_ATTACK,
    BTLACTION_STATE_SKILL,
    BTLACTION_STATE_REINFORCE,
    BTLACTION_STATE_SUMMON,
    BTLACTION_STATE_ASSIST,
    BTLACTION_STATE_EVENT,
    BTLACTION_STATE_ERROR,
    BTLACTION_STATE_ENDURE,
    BTLACTION_STATE_WAIT,
    BTLACTION_STATE_PERSONA,
    BTLACTION_STATE_BADDMG,
    BTLACTION_STATE_ESCAPEMES,
    BTLACTION_STATE_ESCAPE,
    BTLACTION_STATE_ROUNDUPMES,
    BTLACTION_STATE_ROUNDUP,
    BTLACTION_STATE_PACKET,
    BTLACTION_STATE_END,
    BTLACTION_STATE_ENDHOME,
    BTLACTION_STATE_DEAD,
    BTLACTION_STATE_EXIT,
    BTLACTION_STATE_TEST
} BtlActionState;

/* Bits in the turn timer mask, not BtlActionState values. */
#define BTL_TURN_TIMER_ASSIST  2
#define BTL_TURN_TIMER_ANALYZE 4

typedef struct BtlAction BtlAction;
struct KwlnTask;

// Current action of the running AI script (P4: scrGetAiState). The twins and the hand-written callers all treat the result as a pointer.

// First action in the list (newest first) of the unit with this character id on one of `sideMask`'s sides whose status
// `statusMask` leaves usable; bit 0x80000 of `statusMask` also requires the unit alive.
BtlAction* btlActionFindByCharIdAndStatus(u16 charId, u32 sideMask, u32 statusMask);

// 64 bytes at BtlAction+0x88. Collection clears entries, count, selected and flags, but not targetUid or the tail.
typedef struct BtlTargetSelection
{
    BtlAction* entries[12]; // 0x00
    u64 targetUid;          // 0x30. Uid of the selected action, 0 when none
    u16 count;              // 0x38
    u16 selected;           // 0x3a. Index of the entry whose uid is targetUid
    u8 flags;               // 0x3c. Bit 0 is set on collection and when physical or virtual directional input changes the selection.
    u8 unkData1[0x03];
} BtlTargetSelection;

// 1200 bytes
/* Passed by address to btlTargetClearWork. The 32 result rows follow this header. */
typedef struct BtlActionResolution
{
    u8 resultCount;          // 0x00. Stored result rows, not target count or weapon strikes
    u8 hitClass;               // 0x01 // Provisional name: hit class versus number of strikes: one reader uses it as the strike loop bound, and resultCount already holds the number of results so the two must not be confused
    u8 resultFlags;          // 0x02
    u8 unkData3b[0x01];
    u16 hitOutcome;          // 0x04. Outcome of the hit test (datCalcRollHitOutcome), stored by btlTargetCalcActionResults: 1 hit, 4 miss, 0x100 block, 0x200 repel, 0x400 absorb (btlTargetCalcActionResults also tests 2, which datCalcRollHitOutcome does not return)
    u16 hitKind;             // 0x06. Kind of the hit (datCalcRollHitKind), stored by btlTargetCalcActionResults: 1 plain, 2 critical, 4 hit on the target's affinity bit 0x8000000, 8 weapon double strike, 0x10 on the repel branch; 2 and 4 knock the target down (datCalcCheckKnockDown)
    u32 targetSurvived;              // 0x08. Set for exact DEAD status or a negative lethal-hit guard return, not proof of survival // Provisional name: it is set on two result paths of btlTargetCalcActionResults and the exact condition is read, not traced
    s32 repelled;            // 0x0c. 1 on the TARGET's action when it repelled the hit (outcome 0x200): btlTargetCalcActionResults then rerolls the hit against the attacker
    u32 unusableReason;              // 0x10 // Provisional name: runev2 fa1-* and btlTargetCalcActionResults hooks: +0xd8 was 0 in every one of ~160 calls and watcher samples; no unusable skill was chosen in any route
    s16 messageId;           // 0x14. Banner selector: command text, result or failure row, or skill name (base 0x1000)
    s16 voiceEventId;        // 0x16. BtlSoundEvent for the action, or -1
} BtlActionResolution;
typedef char BtlActionResolutionSize[sizeof(BtlActionResolution) == 0x18 ? 1 : -1];

struct BtlAction
{
    u64 uid;                 // 0x00
    u32 id;                  // 0x08
    u16 currState;           // 0x0c. See enum 'BtlActionState'
    u16 pendingState;        // 0x0e. See enum 'BtlActionState'
    u16 oldState;            // 0x10
    u16 pendingStateTimer;   // 0x12
    u16 state;              // 0x14
    s16 queuedState;         // 0x16. State the action is switched to when the order reaches it in STANDBY (btlOrderUpdate): REINFORCE, ASSIST or ANALYZE queued by the battle timers (btlActionUpdateTurnTimers), ROUNDUP queued by btlActionUpdateStateRoundUpMes
    u16 flags;              // 0x18. See BtlActionFlag
    u16 activeFlags;              // 0x1a. See BtlActionActiveFlag // Provisional name: 'active' names a multi-purpose flag word whose bits mean different things, so the name is generic rather than precise
    u32 stateTimer;          // 0x1c
    u32 turnCount;           // 0x20. Turns the unit has finished (btlActionUpdateStateEnd increments it); the AI conditions TURN and TURN_O compare it, SENSEI needs 0
    s32 idleWeaponAnimTimer; // 0x24
    u8 oneMoreCount;         // 0x28
    u8 rageTurnsLeft;               // 0x29 // Provisional name: runev2 fa1-*: 0 in all ~270 logged samples while oneMoreCount (+0x28) moved 0 / 1 / 2 / 3: no unit was raged in any route
    s32 pad_002c;              // 0x2c
    BtlUnit* unit;           // 0x30
    u16 idleTurnCount;      // 0x34. Alternates the idle sidestep direction
    u16 rand;                // 0x36
    BtlTarget target;        // 0x38
    BtlTargetSelection selection; // 0x88
    BtlActionResolution resolution; // 0xc8
    BtlTargetResult results[32]; // 0xe0
    u16 skillId;             // 0x460
    u8 badStatusTurns[0x18]; // 0x462. Turns each bad status has lasted, saturating at 0xff
    u8 unkData3f[0x0a];
    union /* tagged: state */
    {
        BtlAction* roundUpLead;  // Selected party action for the all-out attack.
        u32 movedAwayFromHome;  // 0x484
        u32 analyzeStep;        // 0x484. Analyze state substep
        u32 passiveSkillsFlags; // 0x484. See 'PASSIVESKILL_FLAG_*'
        u16 commandTimer;       // 0x484. Frames left in the command state
    };
    u32 stateStep;             // 0x488 // Provisional name: the word serves four states (Command, Bad, EscapeMes, RoundUpMes); runev2 watched it over 6 routes: only 0 and 1 occur and 1 always follows 0 inside one state (UpdateBad 0 -> 1 at flips 1976 / 1977, UpdateRoundUpMes 0 -> 1 at 2838 / 2850), the Command state never reaches 1; the EscapeMes phases never ran (only UpdateEscape), so the generic 'step' may still hide per-state meanings
    union
    {
        u32 roundUpPromptDone;         // 0x48c
        s16 escapeTimer;     // 0x48c. Frames before the escape message advances, -1 once it fired
    };
    s16 roundUpTimer;        // 0x490
    u8 unkData4[0x02];
    BtlAction* roundUpTarget; // 0x494. Party action handed to the all-out attack.
    u32 roundUpNoSurvivors;             // 0x498. Nonzero when no selected target is still active // Provisional name: runev2 fa1-*: 0 in all 4 all-out attacks (skill ids 0x141 in 3, 0x140 in 1; never the 0x14b+n 'L' variant that a 1 selects), InitRoundUp never ran in the relent run; BtlAction.resolution.targetSurvived (itself provisional) feeds it
    u16 stateAfterEvt;       // 0x49c
    u32 (*evtFunc)(void);    // 0x4a0
    BtlAction* next;         // 0x4a4
    BtlAction* prev;         // 0x4a8
    s32 pad_04ac;             // 0x4ac
};
typedef char BtlActionResolutionLayout[offsetof(BtlAction, resolution) == 0xC8 &&
    offsetof(BtlAction, resolution.messageId) == 0xDC && offsetof(BtlAction, results) == 0xE0 ? 1 : -1];

#define BTLACTION_ACTIVE_REWARDED 0x20

#define BTLACTION_FLAG_COMMAND_DECIDED 0x2 // Provisional name: No isolated test proving a decision rather than pending readiness.
#define BTLACTION_FLAG_SUPPRESS_CUT_IN_VOICE 0x40 // Provisional name: Not just first summon, preset can suppress without playback.
#define BTLACTION_FLAG_SKIP_TURN 0x8000 // Provisional name: No other writers observed outside retreat.
#define BTLACTION_FLAG_ESCAPE_CANCELLED 0x80
#define BTLACTION_FLAG_ASSIST_READY 0x100
#define BTLACTION_FLAG_RESET_LOOKAT_ON_END 0x200
#define BTLACTION_FLAG_PERSONA_COMMAND_ENABLED 0x400

/* Skip this action slot in a condition row. */
#define BTLAI_CONDITION_ACTION_SKIP 8

typedef enum BtlAnalyzeStep
{
    BTL_ANALYZE_STEP_WAIT_OPEN = 2,
    BTL_ANALYZE_STEP_WAIT_DISMISS = 3,
    BTL_ANALYZE_STEP_REQUEST_SOUND = 4,
    BTL_ANALYZE_STEP_WAIT_CLOSE = 5,
    BTL_ANALYZE_STEP_FINISH = 6
} BtlAnalyzeStep;

/* EFFECT.TBL command flags used when scheduling formation packets. */
#define BTL_COMMAND_FLAG_DELAY_REPEL_PACKETS 0x8
#define BTL_COMMAND_FLAG_BIND_FORMATION_TO_ACTION 0x80

/* Conditions occupy the high byte; the low 24 bits are their argument. */
// 20 bytes
typedef struct BtlAiConditionRow
{
    u32 conditions[3]; // 0x00
    u8 actions[8];     // 0x0c
} BtlAiConditionRow;

/* Five weighted commands per table, eight bytes each. */
// 8 bytes
typedef struct BtlAiWeightedCommand
{
    u8 weight;          // 0x00
    u8 pad_0001;
    u16 command;        // 0x02
    u32 targetCondition; // 0x04
} BtlAiWeightedCommand;

/* One AI record per character: a four-byte header, two condition rows, then three
 * weighted command tables (record stride 0xA4). */
// 164 bytes
typedef struct BtlAiRecord
{
    u16 unused0000; // 0x00. AICALC.TBL block 15 (336 records of 0xa4): the u16 at +0 is 0 in all of them; the code reads the procedure and the tables
    u16 procedure;                          // 0x02
    BtlAiConditionRow conditionRows[2];     // 0x04
    BtlAiWeightedCommand commands[3][5];    // 0x2c
} BtlAiRecord;

u16 btlAICommandPickTableAction(BtlAction* action);
s32 btlAICommandPickSkillOfElement(BtlAction* action, BtlAction* target, s32 element, s32 flag);
BtlAiWeightedCommand* btlAISelectWeightedEntry(BtlAction* action, u16 group);

u32 btlActionIdleWeaponAnim(BtlAction* action);
void btlActionFlushPendingResets(BtlAction* action);
BtlAction* btlActionCreate();
void btlActionSetState(BtlAction* action, u16 btlState);
void btlActionSetStateWithDelay(BtlAction* action, u16 btlState, u16 delay);
void btlActionSetUnit(BtlAction* action, BtlUnit* unit);
void btlActionEnableUpdate(BtlAction* action);
void btlActionUpdateAll();
void btlActionDestroyAll();
BtlAction* btlActionFindByUnit(BtlUnit* unit);
/* ForSkill accepts a null selection to query the skill kind, not a count. CollectUnits needs the
 * full destination even when action is null: it writes selected and flags at +0x3a and +0x3c. */
u16 btlTargetSelectionCollectForSkill(BtlAction* action, BtlTargetSelection* selection, u16 skillId, s32 swapSides);
void btlTargetSelectionCollectUnits(BtlAction* action, BtlTargetSelection* selection, u8 sideFlags, u8 filterFlags, u32 statusMask);

BtlAction* btlActionFindById(u32 id);

/* BTL.CVM battle/EFFECT.TBL section 0 (descriptor 0x693088): 464 rows of 28 bytes by skill ID, not BED index. */
extern BtlCommandRecord* gBtlCommandRecords;

#endif
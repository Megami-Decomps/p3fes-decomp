#ifndef BTLEFFECT_H
#define BTLEFFECT_H

#include "Battle/btlAIPickTable.h"
#include "Utils.h"
#include "Battle/btlFormation.h"
#include "Battle/btlUnit.h"
#include "Battle/btlAction.h"
#include "Battle/btlPacket.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datCalc.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"

/* Cursor state of the battle list menus; menus chain through parent/child. */
typedef struct FormationMenuState FormationMenuState;
struct FormationMenuState {
  s16 x;
  s16 y;
  s16 firstEntry;
  s16 selectedEntry;
  s16 widthUnits;
  s16 visibleEntries;
  s16 entryCount;
  u8 pad_0e[2];
  void (*onOpen)(FormationMenuState* menu);   // 0x10
  u32 (*onInput)(FormationMenuState* menu, BtlAction* action); // 0x14
  void (*onDraw)(FormationMenuState* menu, u32 a, u32 b, BtlAction* action); // 0x18
  u8 pad_1c[4];
  FormationMenuState* parent;                 // 0x20
  FormationMenuState* child;                  // 0x24
};

typedef enum BtlDpadDir
{
    BTL_DPAD_UP = 2,
    BTL_DPAD_DOWN = 3
} BtlDpadDir;

/* The command calculator returns its task state, not the selected BtlCommandId. */
typedef enum BtlMenuState
{
    BTL_CMD_CALC_TARGET = 3,
    BTL_CMD_CALC_READY = 5,
    BTL_MENU_RESUME_LIST = 6, /* resume command input on the next frame */
    BTL_CMD_CALC_ANALYZE = 7,
    BTL_CMD_CALC_AUTO = 8
} BtlMenuState;

/* Work of the battle command menu task. */
typedef struct BtlMenuTask
{
    u16 state;                 // 0x00. See BtlMenuState
    u8 pad_02[2];
    BtlAction* action;         // 0x04
    FormationMenuState* menu;  // 0x08
    FormationMenuState* current; // 0x0c
    KwlnTask* task;             // 0x10
} BtlMenuTask;

/* Fixed pool of effect nodes (0x30 of them) handed out by btlEffectAllocPool. */
typedef struct BtlEffectPool
{
    BtlEffectNode* node[0x30]; // 0x00
    u32 usedMask;             // 0xc0. The mask is only 32 bits even though the loops visit 48 slots.
    u8 pad_c4[4];
} BtlEffectPool;
typedef char BtlEffectPool_size_must_be_0xc8[sizeof(BtlEffectPool) == 0xc8 ? 1 : -1];

/* BtlEffectHandle.flags */
typedef enum
{
    BTLEFFECT_HANDLE_REBUILD = 0x1 /* The node has to be rebuilt (btlEffectHandleSetFormationId sets it, btlEffectHandleRefresh tests it) */
} BtlEffectHandleFlag;

/* Packet ids of the message module (module 5) */
typedef enum
{
    BTLMESSAGE_PACKET_UNITCOUNTER = 0x500,
    BTLMESSAGE_PACKET_HPRATIO = 0x501,
    BTLMESSAGE_PACKET_SKILLNAME = 0x504,
    BTLMESSAGE_PACKET_TEXT = 0x505,
    BTLMESSAGE_PACKET_CAST = 0x506,
    BTLMESSAGE_PACKET_COMMANDNAME = 0x507,
    BTLMESSAGE_PACKET_BATTLEPANELLOAD = 0x508,
    BTLMESSAGE_PACKET_HITPOPUP = 0x50a,
    BTLMESSAGE_PACKET_FUSIONSPELL = 0x50b,
    BTLMESSAGE_PACKET_FINISHEFFECT = 0x50c,
    BTLMESSAGE_PACKET_HIDE_PARTY_PANELS = 0x50d,
} BtlMessagePacket;

/* The `options` argument of btlAICommandAnySideUnitMatches (a bit mask) */
typedef enum
{
    BTLAI_MATCH_REQUIRE_DOWN = 0x1,  /* the candidate must be DOWN */
    BTLAI_MATCH_CHECK_BARRIER = 0x2, /* skip units whose Tetrakarn / Makarakarn is up against the selector's element */
    BTLAI_MATCH_SKIP_UNKNOWN = 0x4,  /* skip enemies whose weakness is not analysed */
    BTLAI_MATCH_ACCEPT_UNKNOWN = 0x8 /* an enemy with an unknown weakness counts as a match at once */
} BtlAiMatchOption;

/* Owner side of one effect: the node it drives plus the formation placement. */
typedef struct BtlEffectHandle
{
    u8 flags;             // 0x00. See BtlEffectHandleFlag
    u8 pad_01[3];
    BtlUnit* owner;            // 0x04
    BtlEffectNode* node;  // 0x08
    struct BtlFormationState* placement; // 0x0c
    s16 formationId;      // 0x10. -1 when none
    u8 pad_12[2];
    u32 color;            // 0x14
} BtlEffectHandle;

/* Argument block of the message-colour packet handler. */
typedef struct BtlEffectMessageWork
{
    u8 color[4]; // 0x00
    s16 size;    // 0x04
} BtlEffectMessageWork;

/* Work of the gauge-refresh command: which gauge of which unit, and a signed delta. */
typedef struct BtlGaugeWork
{
    BtlUnit* unit; // 0x00
    u8 kind;       // 0x04. 0 hp, 1 sp
    u8 pad_05;
    s16 delta;     // 0x06
} BtlGaugeWork;

/* Work of the name-plate message commands. */
typedef struct BtlMessageWork
{
    BtlUnit* unit;  // 0x00. The updaters do not use it.
    u16 id;        // 0x04
    u8 pad_06[2];
    u32 frame;     // 0x08
} BtlMessageWork;

/* Work of the skill announcement command. */
typedef struct BtlCastMessageWork
{
    BtlUnit* unit; // 0x00
    u32 skill;     // 0x04
    u32 frame;     // 0x08
} BtlCastMessageWork;

/* Work of packet 0x50a, with the action result payload at +0x08. */
typedef struct BtlFormation050aWork
{
    BtlUnit* attacker;        // 0x00
    BtlUnit* target;          // 0x04
    union {
        u8 payload[0x1c];    // 0x08
        struct {
            s32 value0;
            s32 value1;
            u32 resultFlags;
            u32 resultDetail;
            u32 resultValue;
            u32 pad_001c[2];
        };
    };
    s32 skillId;              // 0x24. -1 if no skill is attached to the result
    u16 attackFlags;          // 0x28
    u16 reactionFlags;        // 0x2a
    u16 resultIndex;          // 0x2c. Zero-based index within the popup sequence
    u16 resultCount;          // 0x2e. Total for popup timing, not necessarily the number of hits
    u32 enabled;              // 0x30
} BtlFormation050aWork;

/* The selection the action gathered (BtlAction::selection, +0x88). */
static inline BtlTargetSelection* btlActionSelection(BtlAction* action)
{
    return &action->selection;
}

/* Per-action filter used when listing target candidates. */
typedef u32 (*FormationPredicate)(BtlAction* unit, u32 selector);

/* Entry of the battle command tables: runs a command for an action, 0 when it declines. */

/* Prototypes of the battle effect routines defined in btlEffect.c. */

void btlEffectDrawAll(void);
void btlEffectReleaseNode(BtlEffectNode* node);
/* The crossfade slot every battle caller starts (btlEffectCreateCrossfadePacket(mode) -> mdlEffectStartCrossfade(slot)). */
#define BTL_CROSSFADE_SLOT 8
BtlPacket* btlEffectCreateCrossfadePacket(u16 mode);
BtlPacket* btlFormationDispatchPacketNew(BtlUnit* first, BtlUnit* second, BtlUnit* third);
void btlEffectReleaseAllNodes(void);
void btlEffectReleaseFormationSlots(void);
BtlEffectPool* btlEffectAllocPool(void);
void btlEffectFreePool(BtlEffectPool* pool);
BtlEffectNode* btlEffectAllocEntry(BtlEffectPool* pool);
u32 btlEffectFreeEntry(BtlEffectPool* pool, BtlEffectNode* entry);
void btlEffectDestroyHandle(BtlEffectHandle* handle);
void btlEffectHandleRefresh(BtlEffectHandle* handle);
u32 btlEffectGetSlotIdFromMask(s32 mask);
void btlEffectBadStatusToColor(s32 mask, RwRGBA* color);
void btlEffectInitLoadPacket(void* workData);
u32 btlEffectUpdateLoadPacket(void* workData);
void btlEffectLoadShadowFormations(void);
u32 btlEffectUpdateFadeOutPacket(void* arg);
void bpRootShowActionNameBanner(const char* text);
void btlEffectShowSkillCastMessage(BtlUnit* unit, u32 skill);
void btlEffectInitUnitGauges(BtlUnit* unit, BtlUnitGauge* gauges);
u32 btlPacketUpdateUnitCounter(void* workData);
u32 btlPacketUpdateHpRatio(void* workData);
u32 btlEffectUpdateSkillNameMessagePacket(void* workData);
u32 btlEffectUpdateItemNamePacket(void* workData);
u32 btlEffectUpdateCommandNameMessagePacket(void* workData);
u32 btlEffectUpdateCastMessagePacket(void* workData);
BtlPacket* btlFormationCreate050aPacket(BtlUnit* attacker, BtlUnit* target, s32 skillId, u16 attackFlags, u16 reactionFlags, u16 resultIndex, u16 resultCount, const void* payload);
u32 btlEffectUpdateFusionSpellMessagePacket(void* workData);
BtlPacket* btlEffectCreateFusionSpellMessagePacket(void);
u16 btlEffectListMenuCollectSkills(BtlAction* actor, u16* output);
u32 btlEffectListMenuAttackOnInput(u32 unused, BtlAction* action);
u32 btlEffectListMenuEscapeOnInput(u32 unused, BtlAction* action);
u32 btlEffectListMenuWaitOnInput(u32 unused, BtlAction* action);
void btlEffectListMenuSkillOnOpen(FormationMenuState* menu);
u32 btlEffectListMenuSkillOnInput(FormationMenuState* menu, BtlAction* action);
u32 btlEffectListMenuItemOnInput(FormationMenuState* menu, BtlAction* action);
u16 btlEffectGetBattleCommandCalcState(void);
u32 btlEffectListMenuRootOnInput(FormationMenuState* menu);
void btlEffectReturnToCommandInput(void);
void* btlEffectUpdateBattleCommandDrawTask(KwlnTask* task);
void btlEffectDestroyBattleCommandCalcTask(KwlnTask* task);
void btlEffectResumeAfterTargetConfirm(BtlAction* action);
void btlEffectShowBlockedMessage(u16 id);
s32 btlCond_MYMP(BtlAction* action, s32 percent);
s32 btlCond_MYLV_O(BtlAction* action, u32 level);
s32 btlCond_ENBAD_ALL(BtlAction* action, u32 status);
u32 btlCond_FRID(BtlAction* action, u32 charId);
u32 btlCond_ENID(BtlAction* action, u32 charId);
u32 btlCond_FRHOJO(BtlAction* action, u32 status);
u32 btlCond_ENHOJO(BtlAction* action, u32 status);
u32 btlCond_ESCAPE(BtlAction* action, s32 unused);
void btlEffectDrawAllUnitHpGauges(void);
BtlPacket* btlEffectCreateShowPartyPanelsPacket(void);
u32 btlEffectUpdateBattlePanelLoadPacket(void* workData);
void btlBoss1B0PickLeastUsedPc(BtlAction* action);
u32 btlBoss1B0GetPersonaId(void);
u32 btlAICommandScriptGetAffinityRowId(void);
u32 btlAICommandScriptQueueBoss1A4Char115SceneAndWait(void);
u32 btlAICommandScriptQueueBoss1A4SceneB(void);
u32 btlAICommandScriptGetWeaponElement(void);
u32 btlAICommandScriptGetBossPersonaId(void);
u32 btlAICommandScriptSetBossPersonaChangeAction(void);
u32 btlAICommandScriptSwitchAffinity(void);
u32 btlAICommandScriptSetKnockdownAllowed(void);
u32 btlAICommandScriptSetStumbleAllowed(void);
u32 btlAICommandScriptGetEffectiveSkillElement(void);
u32 btlAICommandActorQueryMyHojo(void);
u32 btlAICommandScriptWeaponWouldKill(void);
u32 btlAICommandScriptGetActionIdBySideAndCharId(void);
u32 btlAICommandScriptPickLowestHpEc(void);
u32 btlAICommandScriptPickLowestHpPc(void);
u32 btlAICommandScriptSetBossSpecialAction(void);
u32 btlAICommandScriptQueryBossActionReady(void);
u32 btlAICommandScriptSetSummonAction(void);
u32 btlAICommandScriptSetSummonAction2(void);
u32 btlAICommandScriptFindLowestHpWeakActionId(void);
u32 btlAICommandScriptFindLowestHpWeakStActionId(void);
u32 btlAICommandScriptFindLowestHpWeakDwActionId(void);
u32 btlAICommandScriptFindLowestHpNomalActionId(void);
u32 btlAICommandScriptFindLowestHpNomalStActionId(void);
u32 btlAICommandScriptFindLowestHpNomalDwActionId(void);
u32 btlAICommandScriptCountHealthyNomalUnits(void);
u32 btlAICommandScriptFindRandomAilmentFreeNomalActionId(void);
u32 btlAICommandScriptFindHighestLevelNonNomalIgnoringKarnActionId(void);
u32 btlAICommandScriptFindNomalActionIdByLevelAndHp(void);
u32 btlAICommandScriptFindActionIdViaWeakSelection(void);
u32 btlAICommandScriptSetSummonSkillAction(void);
u32 btlAICommandScriptFindLowestHpEcActionIdPreferAttackable(void);
void btlTargetSelectionStepWithDpad(BtlAction* action, BtlTargetSelection* selection);
void btlTargetSelectionSaveUid(BtlTargetSelection* selection, const BtlAction* target);
BtlAction* btlTargetSelectionFindActionByUid(BtlTargetSelection* selection);
u32 btlTargetSelectionSelectByUid(BtlTargetSelection* selection);
#include "Battle/btlEffectTarget.h"
u32 btlAICommandScriptFindSelectedOrRandomEcActionId(void);
u32 btlAICommandScriptFindHeadSelectedOrRandomEcActionId(void);
u16 btlCondCollectSideUnits(BtlAction* action, u32 selector, u32 excluded, u8 sideFlags, u32 rejected, FormationPredicate predicate, BtlAction** out);

// Fills `action->target` with the actions of `action->selection` (or one of them) that pass `predicate`. `options` bit 0x20 collects the
// opposing side into the selection; without it the selection is the skill's, and a nonzero skill kind copies the whole selection and
// returns 1 before any filter runs. Otherwise 0x1/0x2/0x10 add the down / known-weakness / attack-against-candidate requirements,
// 0x4 keeps every match (else one random match), and 0x8 returns 0 instead of falling back to btlAICommandPickAi when none qualifies.
// Returns 1 once a target is set.
u32 btlAICommandSelectCandidates(BtlAction* action, u32 selector, u32 excludedFlags, u16 options, s32 rejectedResult, FormationPredicate predicate);
u32 btlAICommandScriptFindAllyWithoutHojoActionId(void);
u32 btlAICommandScriptFindOppWithoutHojoActionId(void);
u32 btlAICommandSideIdQueryMyHojo(void);
u32 btlAICommandScriptQueryInUpcomingOrderBeforeHead(void);
u32 btlAICommandScriptFindElementTargetIsWeakTo(void);
s32 btlCond_FRALLHP(BtlAction* action, s32 percent);
u32 btlCond_MYHREC(BtlAction* action, u32 unused);
s32 btlCond_FRCNT(BtlAction* action, u32 conditionValue);
u32 btlAICommandScriptFindHighestLevelOppActionId(void);
u32 btlAICommandScriptPickAppointFromHead(void);
void btlEffectCreateNoop(void);
void btlEffectInitNoop(void);
void btlEffectUpdateNoop(void);
void btlEffectDrawNoop(void);
void btlEffectHandleSetFormationId(BtlEffectHandle* handle, s16 value);
s16 btlEffectHandleGetFormationId(BtlEffectHandle* handle);
/* Old-style on purpose, split between its two sides: btlUnitUpdateAll passes the unit's RwRGBA draw colour by value (an unaligned word
 * load, lwr/lwl at 0x0028739c), while the definition at 0x002bbf80 masks register $a1 as a u32 (it matches only with a u32 parameter;
 * an RwRGBA parameter is spilled and measures 3 to 5 instructions off). No prototype contradicts either side. */
void btlEffectHandleSetAlphaColor();
BtlPacket* btlEffectCreateFadeOutPacket(const RwRGBA* color, u16 fadeMode);
void btlEffectDrawQuad2D(f32 x, f32 y, f32 width, f32 height, f32 textureX, f32 textureY, u32 color, const RwRaster* raster);
void btlEffectDrawUnitHpGauge(BtlUnit* unit, f32 offsetX, f32 offsetY, u32 color, BtlUnitGauge* gauge);
void btlTargetSelectionChooseDefault(BtlAction* action, BtlTargetSelection* selection);
void btlEffectResetEntry(u16 *node);
u32 btlEffectUpdateCrossfadePacket(void* workData);
void btlPacketInitUnitCounter(void* context);
void btlPacketDestroyUnitCounter(void* packetWork);
void btlEffectListMenuRootOnDraw(FormationMenuState* menu, s16 offsetX, s16 offsetY);
void btlEffectListMenuSkillOnDraw(FormationMenuState* menu, s16 offsetX, s16 offsetY, BtlAction* action);
void btlEffectDestroyBattleCommandCalcTaskByName(void);
void btlTargetSelectionCopySavedUid(BtlTargetSelection* destination, const BtlTargetSelection* source);
s32 btlCond_FRHP(BtlAction* action, u32 conditionValue);
s32 btlCond_ENHP(BtlAction *action, u32 conditionValue);
s32 btlCond_ENHP_O(BtlAction *action, u32 conditionValue);
u32 btlCond_MYBAD(BtlAction* action, u32 selector);
s32 btlCond_FRBAD(BtlAction* action, u32 conditionValue);
s32 btlCond_ENBAD(BtlAction *action, u32 conditionValue);
s32 btlCond_SENSEI(BtlAction* action);
s32 btlCond_FRHANSYA(BtlAction* action, u32 conditionValue);
s32 btlCond_ENHANSYA(BtlAction *action, u32 conditionValue);
s32 btlCond_FRKYUSYU(BtlAction* action, u32 conditionValue);
s32 btlCond_ENKYUSYU(BtlAction *action, u32 conditionValue);
s32 btlCond_FRMUKOU(BtlAction* action, u32 conditionValue);
s32 btlCond_ENMUKOU(BtlAction *action, u32 conditionValue);
s32 btlCond_FRWEAK(BtlAction* action, u32 conditionValue);
s32 btlCond_ENWEAK(BtlAction *action, u32 conditionValue);
s32 btlCond_FRUSEATTR(BtlAction* action, u32 conditionValue);
s32 btlCond_ENUSEATTR(BtlAction *action, u32 conditionValue);
s32 btlCond_FRUSESKIL(BtlAction* action, u32 conditionValue);
s32 btlCond_ENUSESKIL(BtlAction *action, u32 conditionValue);
s32 btlCond_FRGROUP(BtlAction* action, u32 conditionValue);
s32 btlCond_ENGROUP(BtlAction *action, u32 conditionValue);
u32 btlCond_MORE(BtlAction* action);
s32 btlCond_FRHANSYA_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENHANSYA_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_FRKYUSYU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENKYUSYU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_FRMUKOU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENMUKOU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_FRWEAK_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENWEAK_ST(BtlAction *action, u32 conditionValue);
void btlEffectDestroyNoop(void);
u32 btlAICommandAnySideUnitMatches(BtlAction* action, u32 selector, u32 sideMaskArg, u32 excludedStatus, u16 optionsArg, FormationPredicate predicate);
u32 btlFormationUpdate050aPacket(void *data);
void btlEffectListMenuItemOnDraw(FormationMenuState* menu, s16 offsetX, s16 offsetY);
void* btlEffectUpdateBattleCommandCalcTask(KwlnTask* task);
void btlEffectShowBlockedMessageAttack(void);
void btlEffectShowBlockedMessageEscape(void);
void btlEffectShowBlockedMessageSkill(void);
void btlEffectShowBlockedMessageItem(void);
void btlEffectShowBlockedMessagePersona(void);
void btlEffectShowBlockedMessageWait(void);
u32 btlEffectUpdateShowPartyPanelsPacket(void* workData);
u32 btlEffectUpdateHidePartyPanelsPacket(void* workData);
void btlTimeLimitSetPaused(s32 mode);
u32 btlCondUnitHpAtLeastPercent(BtlAction* action, u32 percent);
u32 btlCond_SUMMON(void);
u32 btlCond_MYGROUP(BtlAction* action, u32 selector);
u8* btlFormationCreateDefaultPacket(void);
KwlnTask* btlEffectCreateBattleCommandCalcTask(BtlAction *action);
BtlAction* btlTargetSelectionCurrentAction(BtlTargetSelection* selection);
// Bit per unit genus among the selection's candidate actions
u32 btlEffectCollectGenusMask(BtlTargetSelection* selection);

void btlEffectPoolClearFlag200(BtlEffectPool* pool);

u32 btlCond_MYHANSYA(BtlAction* action, u32 slot);

u32 btlCond_MYKYUSYU(BtlAction* action, u32 slot);

u32 btlCond_MYMUKOU(BtlAction* action, u32 slot);

u32 btlCond_MYWEAK(BtlAction* action, u32 slot);

u32 btlTimeLimitGetSeconds(void);

#endif

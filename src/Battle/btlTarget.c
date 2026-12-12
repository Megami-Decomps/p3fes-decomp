#include "Battle/btlAIPickTable.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Battle/btlSkillData.h"
#include "Battle/btlMessageIds.h"
#include "Battle/btlTarget.h"
#include "Battle/btlTargetGeometry.h"
#include "include_asm.h"
#include "rw/rtquat.h"
#include "Script/scrScriptProcess.h"
#include "Script/scr.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/btlPacket.h"
#include "Battle/btlAction.h"
#include "Battle/battle.h"
#include "Battle/btlUnit.h"
#include "Battle/btlVoice.h"
#include "Battle/btlBoss.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "h_cdvd.h"
#include "Kosaka/k_assert.h"
#include "libm.h"
#include "temporary.h"
#include "Script/scrTraceCode.h"
#include "Main/Battle/Panel/bp_root.h"
#include "h_snd.h"
#include "Battle/btlAIScript.h"
#include "Battle/btlAICommand.h"
#include "Battle/btlCallsCommon.h"
#include "rw/std/stdlib.h"
#include "Battle/btlBossElizabeth.h"
#include "GameIds/skillIds.h"
#include "Battle/btlCamera.h"
#include "GameIds/itemIds.h"
#include "GameIds/personaIds.h"
#include "GameIds/aiConditionIds.h"
#include "GameIds/hitIds.h"
#include "GameIds/aiPickIds.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "g_flags.h"
#include "Main/Battle/Data/datBuffIds.h"
#include "Battle/btlStartInfo.h"

typedef s32 (*BtlTargetEffectFn)(BtlAction*, s32, s32, s32);
extern u8* gBtlShuffleChances;
/* Private helper; every caller is in this file. */
static s32 btlTargetCrossSign(const float *first, const float *second, const float *point);
typedef u8 undefined1;
typedef u8 byte;
typedef void (*code)();
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef u8 bool;
#ifndef false
#define false 0
#endif

/* One 12-byte directory entry of the preload archive. */
#include "Battle/btlFormation.h"
#include "Battle/btlFade.h"
typedef u8 undefined1;
typedef u8 bool;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef struct BtlFormationState {
  u8 padding[0x630];
  u16 flags;
  u16 counter;
  u32 value;
} BtlFormationState;
typedef struct BtlFormationWork {
  u32 state;
  u32 list;
  u32 argument5;
  u8 padding0c[4];
  s32 sentinel;
  u8 random;
  u8 padding15[3];
  u32 argument3;
  u32 argument4;
  u8 padding20[0x34];
  u16 count;
  u16 padding56;
  u32 items;
} BtlFormationWork;
#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
typedef struct FormationUpdateResult {
  u32 flags;
  s32 state;
  u16 value0;
  u16 value1;
  u16 value2;
  u16 value3;
  u32 value4;
} FormationUpdateResult;
/* Four 16-byte camera keyframe points edited by the script commands (0x00957140 .. 0x0095717f). */
typedef struct BtlTargetCameraPoint
{
    RwV3d position;
    u32 pad0C;
} BtlTargetCameraPoint;
extern BtlTargetCameraPoint gBtlTargetCameraPoints[4];
typedef u32 (*FormationPredicate)(int unit,u32 selector);
typedef struct FormationLoadWork {
  BtlFormationState* state;
  u32 request;
  u32 source;
  u16 flags;
  u16 padding;
} FormationLoadWork;
#include "Battle/btlEfficacy.h"
#include "Main/Battle/Data/datUnit.h"
#include "Battle/btlTargetTwinTypes.h"
#include "h_pad.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
enum
{
    BTL_EFFICACY_ENEMY_GENUS_MASK = 1 << UNIT_GENUS_EC,
    BTL_EFFICACY_NO_RESULT = -1,
    BTL_EFFICACY_ONE_TO_FOUR_ENEMY_COUNT_END = 5,
    BTL_EFFICACY_TWO_TO_FIVE_ENEMY_COUNT_START = 2,
    BTL_EFFICACY_TWO_TO_FIVE_ENEMY_COUNT_END = 6,
    BTL_EFFICACY_ONE_TO_FOUR_RESULT_BASE = 0x6C,
    BTL_EFFICACY_TWO_TO_FIVE_RESULT_BASE = 0x72
};

static inline void btlTargetWorldToTile(s16* outX, s16* outZ, const RwV3d* position)
{
    s32 x = (s32)(position->x + 1750.0f);
    s32 z = (s32)(position->z + 1750.0f);
    s16 tileX = (s16)(x / 0x19);
    s16 tileZ = (s16)(z / 0x19);
    if (x % 0x19 > 0x0C) tileX++;
    if (z % 0x19 > 0x0C) tileZ++;
    if (outX != NULL) *outX = tileX;
    if (outZ != NULL) *outZ = tileZ;
}




typedef struct BtlTargetScriptWork
{
    BtlAction* action;
    s32 procedureIndex;
    u32 started;
    ScrHeader* script;
} BtlTargetScriptWork;



// FUN_002d0b90
u32 btlScrCmdQueueMoonlessGownApplyScene(void)
{
  BtlAction* action = NULL;
  action = scrGetUserData();
  action->target.commandId = BTL_COMMAND_WAIT_08;
  btlBoss1ACQueueSceneA(action);
  return 1;
}
// FUN_002d0bd0
u32 btlScrCmdQueueMoonlessGownClearScene(void)
{
  BtlAction* action = NULL;
  action = scrGetUserData();
  action->target.commandId = BTL_COMMAND_WAIT_08;
  btlBoss1ACQueueSceneB(action);
  return 1;
}

/* Removing this loses btlTargetGetGenusMask (MATCH nd0 -> MISMATCH nd28) - measured W161. */
// FUN_002D0C10
u32 btlScrCmdGetTurnsSinceMoonlessGownMark(void)
{
    BtlAction *action;
    s32 value;

    action = scrGetUserData();
    value = btlBoss1ACGetTurnsSinceMark(action);
    scrSetIntReturnVal(value);
    return 1;
}
// FUN_002d0c50

u32 btlScrCmdFirstEnemyHasBuff(void)

{
  u32 result = 0;
  
  result = btlBoss1ACFirstEnemyHasBuff0B();
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002d0c80

u32 btlScrCmdQueueNyxScene(void)

{
  btlBoss1ADQueueScene(gBtl->actionList.head);
  return 1;
}

// FUN_002d0cb0
u32 btlScrCmdGetEncounterFlag20(void)
{
  scrSetIntReturnVal((gEncountTbl[gBtl->startInfo.enmUnits->encountId].flags & BTLENCOUNT_FLAG_20) != 0);
  return 1;
}

// FUN_002d0d00

u32 btlScrCmdSetCameraStateCommand(void)

{
  BtlPacket* value = 0;
  
  btlActionFlushPendingResets(gBtl->actionList.head);
  value = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,BTLFORMATION_RESET_LOW_12);
  btlPacketRegister(value,0);
  value = btlCameraCreateSetStatePacket(gBtl->actionList.head,BTLCAMERA_STATE_COMMAND);
  btlPacketRegister(value,0);
  return 1;
}

// FUN_002d0d70

u32 btlScrCmdSetCameraStateAll(void)

{
  BtlPacket* value = 0;
  
  btlActionFlushPendingResets(gBtl->actionList.head);
  value = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,BTLFORMATION_RESET_LOW_12);
  btlPacketRegister(value,0);
  value = btlCameraCreateSetStatePacket(gBtl->actionList.head,BTLCAMERA_STATE_ALL);
  btlPacketRegister(value,0);
  return 1;
}
/* Script command 434. */
/* Read camera position and target from six script floats. Flush pending resets, then queue a both-sides formation
 * reset and a camera packet with identical start and end poses. Return 1 without waiting. */
// FUN_002d0de0
u32 btlScrCmdMoveCameraToPoints(void)
{
  RwV3d start;
  RwV3d startCopy;
  RwV3d end;
  RwV3d endCopy;
  BtlPacket* packet;

  btlActionFlushPendingResets(gBtl->actionList.head);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,BTLFORMATION_RESET_LOW_12);
  btlPacketRegister(packet,0);

  start.x = scrGetFloatPara(0);
  start.y = scrGetFloatPara(1);
  start.z = scrGetFloatPara(2);
  end.x = scrGetFloatPara(3);
  end.y = scrGetFloatPara(4);
  end.z = scrGetFloatPara(5);
  startCopy = start;
  endCopy = end;
  packet = btlCameraCreateMoveToPacket(gBtl->actionList.head,
                                       &start,&end,&startCopy,&endCopy,1.0f);
  btlPacketRegister(packet,0);
  return 1;
}


// FUN_002d0ef0

u32 btlScrCmdSetCameraPointsFirst(void)
{
  gBtlTargetCameraPoints[3].position.x = scrGetFloatPara(0);
  gBtlTargetCameraPoints[3].position.y = scrGetFloatPara(1);
  gBtlTargetCameraPoints[3].position.z = scrGetFloatPara(2);
  gBtlTargetCameraPoints[1].position.x = scrGetFloatPara(3);
  gBtlTargetCameraPoints[1].position.y = scrGetFloatPara(4);
  gBtlTargetCameraPoints[1].position.z = scrGetFloatPara(5);
  return 1;
}


// FUN_002d0f90

u32 btlScrCmdSetCameraPointsSecond(void)
{
  gBtlTargetCameraPoints[2].position.x = scrGetFloatPara(0);
  gBtlTargetCameraPoints[2].position.y = scrGetFloatPara(1);
  gBtlTargetCameraPoints[2].position.z = scrGetFloatPara(2);
  gBtlTargetCameraPoints[0].position.x = scrGetFloatPara(3);
  gBtlTargetCameraPoints[0].position.y = scrGetFloatPara(4);
  gBtlTargetCameraPoints[0].position.z = scrGetFloatPara(5);
  return 1;
}


// FUN_002d1030

u32 btlScrCmdMoveCameraToStoredPoints(void)
{
  BtlPacket* packet;
  s32 duration;

  btlActionFlushPendingResets(gBtl->actionList.head);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,BTLFORMATION_RESET_LOW_12);
  btlPacketRegister(packet,0);
  duration = scrGetIntPara(0);
  packet = btlCameraCreateMoveToPacket(gBtl->actionList.head,
                                       &gBtlTargetCameraPoints[3].position,&gBtlTargetCameraPoints[1].position,
                                       &gBtlTargetCameraPoints[2].position,&gBtlTargetCameraPoints[0].position,
                                       (f32)duration / 30.0f);
  btlPacketRegister(packet,0);
  return 1;
}


// FUN_002D10F0
u32 btlTargetScriptEnqueue(void)
{
  u32 selector;
  u32 value;
  BtlPacket* packet;
  selector = scrGetIntPara(0);
  value = scrGetIntPara(1);
  packet = btlTargetCreateEmptyPacket();
  packet->preUpdateDelay = value;
  btlPacketRegister(packet,1);
  packet = btlTargetCreateSimplePacket(BTLSOUND_EVENT_DIRECT_RECORD,selector);
  packet->preUpdateDelay = value;
  btlPacketRegister(packet,1);
  return 1;
}

// FUN_002D1180
u32 btlTargetScriptEnqueueS32(void)
{
  u32 value;
  BtlPacket* packet;
  value = scrGetIntPara(0);
  packet = btlTargetCreateEmptyPacket();
  packet->preUpdateDelay = value;
  btlPacketRegister(packet,1);
  return 1;
}


// Provisional name: runev2 (bt2-fnight / bt1-fnight, guardian boss script): btlScrCmdEnableRushToggle at flip 2874 set gBtl->flags bit 0x4000 (785877f -> 785c77f) and returned 1, after btlTargetCanToggleRush(0) -> 1; that bit 0x4000 is the Rush toggle rests on the bpRush names (the spinner on screen was not captured); the command's argument is unused
// FUN_002d11d0

u32 btlScrCmdEnableRushToggle(void)

{
  s32 result = 0;
  
  result = btlTargetCanToggleRush();
  if (result == 1) {
    gBtl->flags = gBtl->flags | BTL_FLAG_RUSH_TOGGLE_ENABLED;
  }
  return 1;
}

// Provisional name: runev2 (bt2-fnight / bt1-fnight, guardian boss script): btlScrCmdDisableRushToggle at flip 2837 cleared gBtl->flags bit 0x4000 (785c77f -> 785877f) and returned 1 after btlTargetCanToggleRush(0) -> 1; the 'Rush' meaning of bit 0x4000 rests on the bpRush names (spinner not captured)
// FUN_002d1210

u32 btlScrCmdDisableRushToggle(void)

{
  s32 result = 0;
  
  result = btlTargetCanToggleRush();
  if (result == 1) {
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_RUSH_TOGGLE_ENABLED;
    btlTargetStopRush();
  }
  return 1;
}
// FUN_002d1260

u32 btlScrCmdShowPartyPanels(void)

{
  s32 result = 0;
  
  bpRootShowPartyPanelsAfterAction();
  result = btlTargetCanToggleRush();
  if (result == 1) {
    bpRootClearRushSecondaryHideRequest();
  }
  return 1;
}

// FUN_002d12a0

u32 btlScrCmdHidePartyPanels(void)

{
  s32 result = 0;
  
  bpRootHidePartyPanelsForAction();
  result = btlTargetCanToggleRush();
  if (result == 1) {
    bpRootRequestRushSecondaryHide();
  }
  return 1;
}

// Provisional name: 'IsPlayingActionUnit': genus argument 0 party / 1 enemy / else any read from the body; callers' scripts not decoded
// FUN_002D12E0
s32 btlScrCmdIsPlayingActionUnit(void) {
    u8 *action = (u8 *)btlOrderGetActionPlaying();
    u32 a = scrGetIntPara(0) & 0xFFFF;
    u32 unitId = scrGetIntPara(1) & 0xFFFF;
    u32 matches = 1;
    switch (a & 0xFFFF) {
    case 0:
        if ((((BtlAction *)action))->unit->genus != UNIT_GENUS_PC)
            matches = 0;
        break;
    case 1:
        if ((((BtlAction *)action))->unit->genus != UNIT_GENUS_EC)
            matches = 0;
        break;
    default:
        break;
    }
    if (matches == 1 && (((BtlAction *)action))->unit->charId != (unitId & 0xFFFF))
        matches = 0;
    scrSetIntReturnVal(matches != 0);
    return 1;
}

// FUN_002D13C0
u32 btlTargetAIPickAction(void)
{
  BtlAction *action;
  BtlAiWeightedCommand *entry;
  u16 selector;
  u32 actionWord;
  s32 result;
  action = scrGetUserData();
  selector = btlAICommandPickTableAction(action);
  entry = btlAISelectWeightedEntry(action,selector);
  btlAICommandSetCommandFromWord(action,&action->target,entry->command);
  actionWord = entry->targetCondition;
  result = gBtlAiPickTable[(actionWord & 0xff000000) >> 24].callback(action,actionWord & 0xffffff);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(action,0);
  }
  return 1;
}

// FUN_002D1490
s32 btlScrCmd_AI_RND(void) {
    s32 value;

    value = scrGetIntPara(0);
    value = datCalcRand(value);
    scrSetIntReturnVal(value);
    return 1;
}

// FUN_002d14d0
u32 btlScrCmdGetScriptVar(void)
{
  u32 index;
  index = scrGetIntPara(0);
  scrSetIntReturnVal(gBtl->scriptVars[index]);
  return 1;
}


/* Declaration notes: these raw FUN/LAB/DAT symbols are retained where no canonical
 * target-module API has been established.  btlPacketCreate is btlPacketCreate;
 * FUN_00300580/FUN_0030b5a0/FUN_0030b5e0/datCalcHasSkill are datCalc status/dead,
 * low-HP, and skill queries; datCalcGetLevel/datCalcGetHp/datCalcGetMaxHp are the
 * datCalc level/HP/max-HP queries.  FUN_00174800/datPersonaGetHeroPersona map to the
 * persona getters, FUN_0016c4f0/FUN_0016c5f0/FUN_0016c970/datGetPhysicalCondition/
 * FUN_0016dd60/FUN_0017b170 map to datGetHp/datGetMaxHp/
 * datGetBadStatusNoDown/datGetPhysicalCondition/datGetPartyId/datGetTotalBtl.
 * gBtl is the battle-work base (gBtl/gBtl alias); gBtlEnemyDataTable
 * is the enemy-data table (gBtlEnemyDataTable alias).  Retail ABI arguments omitted by
 * Ghidra are explicit in btlEfficacyGetResultIndexOnCommandIdle: party slot, persona pc-id, and random-list
 * count.  btlEfficacyGetResultIndexOnBattleStart uses the retail slti/xori inversion (difference >= 4). */
/* Narrow ABI aliases used by btlTargetUpdateCommandCostPacket; the raw declarations above serve
 * other decompiler-style callers in this translation unit. */

// FUN_002d1510
u32 btlScrCmdSetScriptVar(void)
{
  u32 index = 0;
  u32 value = 0;
  index = scrGetIntPara(0);
  value = scrGetIntPara(1);
  gBtl->scriptVars[index] = value;
  return 1;
}

// FUN_002d1560
u32 btlScrCmd_NO_OP(void)
{
  return 1;
}

// FUN_002d1570
void btlTargetInit(BtlTarget* target)
{
    memset(target, 0, sizeof(BtlTarget));
}

/* Partial reset: leave target pointers, history and procedure fields alone. btlTargetInit clears the whole
 * record. */
// FUN_002d15a0
void btlTargetReset(BtlTarget* target)
{
    target->targetedCount = 0;
    target->specificId = 0;
    target->itemId = 0;
    target->commandId = BTL_COMMAND_NONE;

    memset(target->summonIds, 0, sizeof(target->summonIds));
}


// FUN_002d15e0
void btlTargetSavePair(BtlTarget* target)
{
    target->oldCommandId = target->commandId;
    target->oldSpecificId = target->specificId;
}

#pragma opt_loop_invariants on
// FUN_002d1600
u16 btlTargetGetGenusMask(BtlTarget* target)
{
    u16 mask = 0;
    u16 i = 0;
    u16 bit = 1;
    s32 count = target->targetedCount;

    for (; i < count; i++) {
        mask |= bit << target->targetedActions[i]->unit->genus;
    }
    return mask;
}
#pragma opt_loop_invariants off
typedef struct BtlStatusChoice {
    u8 weight;
    u16 command;
    u32 condition; // High byte selects a callback; low 24 bits are its argument.
} BtlStatusChoice;
extern const BtlStatusChoice sBtlCharmChoices[4][5];
extern const BtlStatusChoice sBtlFearChoices[2][5];
extern BtlStatusChoice sBtlRageChoice;
extern BtlStatusChoice sBtlFreezeChoice;
extern BtlStatusChoice sBtlShockChoice;
extern BtlStatusChoice sBtlOverheatChoice;
extern u8 (*const sBtlFriendlyCountQuery)(BtlAction* action, u32 conditionValue);
/* Measured: btlTargetPickBadStatusCommand nd 219 -> 0 with lifetimes and loop invariants. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_002D1660
void btlTargetPickBadStatusCommand(BtlAction* action, BtlTarget* target, u32 statusMask)
{
    const BtlStatusChoice* selected;
    const BtlStatusChoice (*table)[5];
    u16 row;

    target->targetedCount = 0;
    target->specificId = 0;
    target->itemId = 0;
    target->commandId = BTL_COMMAND_NONE;
    memset(target->summonIds, 0, sizeof(target->summonIds));
    table = NULL;
    selected = NULL;
    switch (statusMask & UNIT_BADSTATUS_STATUS_MASK) {
    case UNIT_BADSTATUS_CHARM: {
        s32 canUseCharmAction = gBtlAiConditionTable[BTLAI_COND_MYHREC].test(action, 0);
        s32 hasAnotherAlly = !sBtlFriendlyCountQuery(action, 1);
        if (canUseCharmAction == 1 && hasAnotherAlly == 1) {
            row = 0;
        } else if (canUseCharmAction == 1 && hasAnotherAlly == 0) {
            row = 1;
        } else if (canUseCharmAction == 0 && hasAnotherAlly == 1) {
            row = 2;
        } else if (canUseCharmAction == 0 && hasAnotherAlly == 0) {
            row = 3;
        }
        table = sBtlCharmChoices;
        break;
    }
    case UNIT_BADSTATUS_FEAR: {
        BtlUnit* unit = action->unit;
        if (unit->genus == UNIT_GENUS_PC && unit->charId == 1) {
            row = 1;
        } else {
            row = gBtlAiConditionTable[BTLAI_COND_ESCAPE].test(action, 0) != 1;
        }
        table = sBtlFearChoices;
        break;
    }
    case UNIT_BADSTATUS_RAGE:
        selected = &sBtlRageChoice;
        break;
    case UNIT_BADSTATUS_FREEZE:
        selected = &sBtlFreezeChoice;
        break;
    case UNIT_BADSTATUS_SHOCK:
        selected = &sBtlShockChoice;
        break;
    case UNIT_BADSTATUS_OVERHEAT:
        selected = &sBtlOverheatChoice;
        break;
    }
    if (table != NULL) {
        u16 i;
        u16 total;
        const BtlStatusChoice* choices;
        u16 roll;
        total = 0;
        i = 0;
        choices = table[row];
        for (; i < 5; i++) {
            total += choices[i].weight;
        }
        selected = NULL;
        roll = (u16)datCalcRand(total);
        total = 0;
        for (i = 0; i < 5; i++) {
            const BtlStatusChoice* choice = &choices[i];
            s32 weight = choice->weight;
            total += weight;
            if (roll <= total && weight > 0) {
                selected = choice;
                break;
            }
        }
    }
    /* The caller supplies a supported status; each weighted row has a positive weight. */
    btlAICommandSetCommandFromWord(action, target, selected->command);
    if (gBtlAiPickTable[(selected->condition & 0xff000000) >> 24].callback(action, selected->condition & 0xffffff) == 0) {
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    }
}
#pragma pop
#pragma opt_loop_invariants off



// FUN_002d19b0
void btlTargetStartRush(void)
{
    if ((gBtl->flags & BTL_FLAG_AUTO_BATTLE) == 0) {
        gBtl->flags |= BTL_FLAG_AUTO_BATTLE;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0x0F, 0, NMUI_SOUND_CUE_3);
        bpRootShowRushSpinner();
    }
}

// FUN_002d1a10
void btlTargetStopRush(void)
{
    if ((gBtl->flags & BTL_FLAG_AUTO_BATTLE) != 0) {
        gBtl->flags &= ~(u32)BTL_FLAG_AUTO_BATTLE;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0x0F, 0, NMUI_SOUND_CLOSE);
        bpRootHideRushSpinner();
    }
}

// FUN_002d1a70
s32 btlTargetCanToggleRush(void)
{
    if ((gBtl->flags & BTL_FLAG_ENDING) != 0) {
        return 0;
    }
    return btlBossAllowsRush() != 0;
}

/* The input arms test the current mode; the transition then checks whether it needs to change. */
static inline void btlTargetSetRushMode(u32* flags, u32 currentMode, u32 enabled)
{
    if (enabled) {
        if (currentMode == 0) {
            *flags |= BTL_FLAG_AUTO_BATTLE;
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0x0f, 0, NMUI_SOUND_CUE_3);
            bpRootShowRushSpinner();
        }
    } else {
        if (currentMode != 0) {
            *flags &= ~(u32)BTL_FLAG_AUTO_BATTLE;
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0x0f, 0, NMUI_SOUND_CLOSE);
            bpRootHideRushSpinner();
        }
    }
}

/* Per flip: while Rush is allowed and armed (Battle flag 0x4000), Triangle turns Rush mode on (Battle flag 0x2000) and
 * Triangle or Circle turns it off. */
// FUN_002d1ac0
void btlTargetUpdateRushToggle(void)
{
    u32 canToggle;
    u32 flagsValue;
    u32 mode;
    u32* flags;

    if ((gBtl->flags & BTL_FLAG_ENDING) != 0) {
        canToggle = 0;
    } else if (btlBossAllowsRush() == 0) {
        canToggle = 0;
    } else {
        canToggle = 1;
    }
    if (canToggle == 0)
        return;
    flags = &gBtl->flags;
    flagsValue = *flags;
    if ((flagsValue & 0x4000) == 0)
        return;
    mode = flagsValue & BTL_FLAG_AUTO_BATTLE;
    if (mode != 0) {
        if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE) != 0) ||
            ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_TRIANGLE) != 0) ||
            ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) ||
            ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE) != 0)) {
            btlTargetSetRushMode(flags, mode, 0);
        }
    } else {
        if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE) != 0) ||
            ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_TRIANGLE) != 0)) {
            btlTargetSetRushMode(flags, mode, 1);
        }
    }
}

/* Update of the packet that runs an AI script procedure for an action: starts the procedure once, then waits until its
 * task ends. */
// FUN_002d1c20
u32 btlTargetSpawnActionProc(void* data)
{
    BtlTargetScriptWork* work = (BtlTargetScriptWork*)data;
    BtlTarget* target;
    KwlnTask* task;
    u32 result;

    if (work->started == 0)
    {
        btlAICommandStartScriptProcedure(work->action, &work->action->target,
                     work->script, work->procedureIndex);
        work->action->target.procedureActive = 1;
        work->started = 1;
    }
    else
    {
        target = &work->action->target;
        if (target->procedureActive == 0)
        {
            result = 1;
        }
        else
        {
            task = target->procedureTask;
            if (task == NULL)
            {
                result = 1;
            }
            else
            {
                result = kwlnTaskExists(task);
                if (result == 0)
                {
                    target->procedureActive = 0;
                    target->procedureTask = NULL;
                    result = 1;
                }
                else
                {
                    result = 0;
                }
            }
        }
        if (result != 0)
        {
            return 1;
        }
    }
    return 0;
}


// FUN_002d1d00
BtlPacket* btlTargetCreateSpawnActionProcPacket(BtlAction* action, u16 mode,
                         const char* procedureName)
{
    BtlPacket* packet = btlPacketCreate(BTLTARGET_PACKET_SPAWNACTIONPROC, 0x10);
    BtlTargetScriptWork* work;

    packet->flags &= ~(BTLPACKET_FLAG_AUTO_DESTROY | BTLPACKET_FLAG_10);
    packet->updateFunc = btlTargetSpawnActionProc;
    work = (BtlTargetScriptWork*)packet->workData;
    switch (mode)
    {
        case 1:
            work->script = gBtlPcAiScript;
            break;
        case 2:
            work->script = gBtlEcAiScript;
            break;
    }
    work->action = action;
    work->procedureIndex = scrFindPrcdIdxByName(work->script, procedureName);
    work->started = 0;
    return packet;
}

// FUN_002d1de0
void btlTargetBlendVectors(RtQuat* rotation, const RwV3d* from, const RwV3d* to)
{
    f32 deltaX;
    f32 deltaZ;
    f32 angle;

    deltaX = to->x - from->x;
    deltaZ = to->z - from->z;
    angle = 0.0f;
    if (deltaX != 0.0f || deltaZ != 0.0f) {
        angle = 57.29578f * atan2f(deltaX, deltaZ);
    }
    RtQuatRotate(rotation, &gBtlAxisY, angle, rwCOMBINEREPLACE);
}

// FUN_002d1e70
f32 btlTargetGetPointDistance(const RwV3d* from, const RwV3d* to)
{
    RwV3d delta;
    delta.x = from->x - to->x;
    delta.y = from->y - to->y;
    delta.z = from->z - to->z;
    return RwV3dLength(&delta);
}
// FUN_002d1ed0
f32 btlTargetGetHorizontalDistance(const RwV3d* from, const RwV3d* to)
{
    RwV3d delta;
    delta.x = from->x - to->x;
    delta.y = from->y - to->y;
    delta.z = from->z - to->z;
    delta.y = 0.0f;
    return RwV3dLength(&delta);
}


// FUN_002d1f30
f32 btlTargetQuatAngle(const RtQuat* left, const RtQuat* right)
{
    f32 dot = left->imag.x * right->imag.x + left->imag.y * right->imag.y +
              left->imag.z * right->imag.z;
    dot += left->real * right->real;

    if (dot < 0.0f)
    {
        dot = left->imag.x * -right->imag.x + left->imag.y * -right->imag.y +
              left->imag.z * -right->imag.z;
        dot += left->real * -right->real;
    }
    return acosf(dot) * 2.0f;
}

/* Distance of a point from the line through a and b; the foot of the perpendicular is written to projected when given. */
// FUN_002d1fd0
f32 btlTargetPointLineDistance(RwV2d* a, RwV2d* b, RwV2d* point, RwV2d* projected)
{
    f32 result;
    RwV2d axis;
    f32 distance;
    RwV2d* pointAlias;
    f32 axisY;
    f32 dx;
    f32 dy;

    axis.x = a->x - b->x;
    axis.y = a->y - b->y;
    RwV2dNormalize(&axis, &axis);
    dx = point->x - a->x;
    axisY = axis.y;
    distance = a->y;
    pointAlias = point;
    dy = point->y - distance;
    result = dx * axisY + dy * -axis.x;
    distance = result;
    if (projected != NULL) {
        projected->x = pointAlias->x - distance * axisY;
        projected->y = point->y - distance * -axis.x;
    }
    return fabsf(distance);
}

/* Projects a world point with the main camera's view matrix; returns 1 when it lies between the near and far plane
 * and its projected x/y stay within one screen around the 640x448 area (writes the screen position to `screen`), else
 * 0. */
// FUN_002d20a0
u32 btlTargetFindInRange(const RwV3d* projected, RwV2d* screen)
{
    RwCamera* camera;
    RwV3d cameraPoint;
    const RwMatrix* matrix;
    f32 nearPlane;
    f32 farPlane;
    f32 x;
    f32 y;
    matrix = &kwlnGetMainCamera()->viewMatrix;
    RwV3dTransformPoint(&cameraPoint, projected, matrix);
    camera = kwlnGetMainCamera();
    nearPlane = camera->nearPlane;
    camera = kwlnGetMainCamera();
    farPlane = camera->farPlane;
    if ((cameraPoint.z <= nearPlane) || !(cameraPoint.z < farPlane))
    {
        return 0;
    }
    x = (cameraPoint.x / cameraPoint.z) * 640.0f;
    y = (cameraPoint.y / cameraPoint.z) * 448.0f;
    if ((x < -640.0f) || !(x <= 1280.0f) ||
        (y < -448.0f) || !(y <= 896.0f))
    {
        return 0;
    }
    screen->x = x;
    screen->y = y;
    return 1;
}

/* Interval state advanced by btlTargetSmoothStep (btlCamera and btlFormation keep one per curve). */
typedef struct BtlTargetSpring
{
    f32 span;       // 0x00
    f32 remaining;  // 0x04
    f32 rate;       // 0x08
    f32 slope;      // 0x0c
    f32 result;     // 0x10
} BtlTargetSpring;
/* Measured: propagation sinks the remaining-interval read below the slope and result reads (nd 6). */
#pragma push
#pragma opt_propagation off
/* Advance a spring-like ease by the step 'value': accelerates, then decelerates over its span and returns the progress
 * (1.0 when done). */
// FUN_002d21e0
f32 btlTargetSmoothStep(f32 value, f32* motion)
{
    BtlTargetSpring* spring = (BtlTargetSpring*)motion;
    f32 current;
    f32 remaining;
    f32 slope;
    f32 result;
    current = spring->remaining;
    slope = spring->slope;
    result = spring->result;
    remaining = current - value;
    if (remaining <= 0.0f)
    {
        return 1.0f;
    }
    if (remaining < spring->span * 0.5f)
    {
        slope = slope - spring->rate * value;
    }
    else
    {
        slope = spring->rate * value + slope;
    }
    result = slope * value + result;
    spring->remaining = remaining;
    spring->slope = slope;
    spring->result = result;
    return result;
}
#pragma pop

// FUN_002d2280
void btlTargetPositionToCell(s16* outX, s16* outZ, RwV3d* position)
{
    s32 x = (s32)(position->x + 1750.0f);
    s32 z = (s32)(position->z + 1750.0f);
    s16 tileX = (s16)(x / 0x19);
    s16 tileZ = (s16)(z / 0x19);
    if (x % 0x19 > 0x0C) tileX++;
    if (z % 0x19 > 0x0C) tileZ++;
    if (outX != NULL) *outX = tileX;
    if (outZ != NULL) *outZ = tileZ;
}

#pragma push
#pragma opt_propagation off
/* Fill a unit obstacle's four corner points from its tile and radius. */
// FUN_002d2340
void btlTargetSetUnitObstacleCorners(BtlUnit* unit, s16 tileX, s16 tileZ, f32 distance)
{
    s16 tiles;
    s16 span;
    s16 topTile;
    s16 bottomTile;
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
    tiles = (s32)distance / 0x19;
    if ((s32)distance % 0x19 != 0)
        tiles++;
    tileX -= tiles;
    tileZ -= tiles;
    left = (f32)(tileX * 0x19 - 0x6d6);
    right = (f32)(tileZ * 0x19 - 0x6d6);
    span = tiles * 2;
    topTile = tileX + span;
    bottomTile = tileZ + span;
    top = (f32)(topTile * 0x19 - 0x6d6);
    bottom = (f32)(bottomTile * 0x19 - 0x6d6);
    unit->obstacle.corners[0].corner.x = left;
    unit->obstacle.corners[0].corner.y = right;
    unit->obstacle.corners[1].corner.x = top;
    unit->obstacle.corners[1].corner.y = right;
    unit->obstacle.corners[2].corner.x = top;
    unit->obstacle.corners[2].corner.y = bottom;
    unit->obstacle.corners[3].corner.x = left;
    unit->obstacle.corners[3].corner.y = bottom;
}
#pragma pop

/* True when `point` lies within `tolerance` of the segment a-b: projects the point onto the segment's axis and tests
 * the projection against the end points. */
// FUN_002d2470
s32 btlTargetNearSegment(const f32* a, const f32* b, const f32* point, f32 tolerance)
{
    RwV2d axis;
    f32 projected[2];
    f32 dy;
    f32 dx;
    f32 axisX;
    f32 axisY;
    axis.x = a[0] - b[0];
    axis.y = a[1] - b[1];
    RwV2dNormalize(&axis, &axis);
    dx = point[0] - a[0];
    dy = point[1] - a[1];
    axisX = -axis.x;
    axisY = axis.y;
    dy = dy * axisX;
    dx = dx * axisY + dy;
    projected[0] = point[0] - dx * axisY;
    projected[1] = point[1] - dx * axisX;
    if (((a[0] < projected[0] || b[0] > projected[0]) &&
         (a[0] > projected[0] || b[0] < projected[0])) ||
        ((a[1] < projected[1] || b[1] > projected[1]) &&
         (a[1] > projected[1] || b[1] < projected[1]))) {
        return 0;
    }
    return fabsf(dx) < tolerance;
}

/* Measured nd 30 -> 0: hoist the loop-invariant geometry constants. */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: runev2 bt1-visit flip 3159: inside btlTargetFindRoute both link predicates are called with route-node pairs and results 0 and 1 both occur (40 distinct calls each); no obstacle geometry was logged against the results, so the distinction from btlTargetIsCornerLinkBlocked rests on the argument order
// FUN_002D25C0
s32 btlTargetIsLinkBlocked(const BtlTargetNode* first, const BtlTargetNode* second)
{
    BtlTargetObstacle* obstacle;
    s32 blocked;
    s32 edgeIndex;
    const f32* nextCorner;
    s32 cornerIndex;
    RwV2d delta;

    blocked = 0;
    for (obstacle = gBtl->obstacleList;
         obstacle != NULL && blocked == 0;
         obstacle = obstacle->next) {
        /* Check links attached to the active path points first. */
        for (edgeIndex = 0; edgeIndex < 4; edgeIndex++) {
            const f32* pointX;
            const f32* pointZ;
            const f32* next;
            const f32* corner;
            s32 firstSide;
            s32 secondSide;
            s32 intersects;
            BtlTargetNode* edge;

            if (obstacle->corners[edgeIndex].active <= 0.0f) {
                continue;
            }
            edge = &obstacle->corners[edgeIndex];
            if (edge == first || edge == second) {
                continue;
            }
            pointX = &obstacle->corners[edgeIndex].pos.x;
            delta.x = *pointX - first->pos.x;
            pointZ = &obstacle->corners[edgeIndex].pos.y;
            delta.y = *pointZ - first->pos.y;
            if (RwV2dLength(&delta) < 1.0f) {
                continue;
            }
            delta.x = *pointX - second->pos.x;
            delta.y = *pointZ - second->pos.y;
            if (RwV2dLength(&delta) < 1.0f) {
                continue;
            }
            next = &obstacle->corners[edgeIndex].nextCorner->corner.x;
            corner = &obstacle->corners[edgeIndex].corner.x;
            firstSide = btlTargetCrossSign(corner, next, &first->pos.x);
            secondSide = btlTargetCrossSign(corner, next, &second->pos.x);
            if (firstSide != secondSide) {
                s32 cornerSide = btlTargetCrossSign(&first->pos.x, &second->pos.x, &edge->corner.x);
                s32 linkedSide = btlTargetCrossSign(&first->pos.x, &second->pos.x, next);
                if (cornerSide != linkedSide) {
                    intersects = 1;
                } else {
                    intersects = 0;
                }
            } else {
                intersects = 0;
            }
            if (intersects != 0) {
                blocked = 1;
                break;
            }
        }
        if (blocked != 0) {
            continue;
        }
        if ((obstacle->corners[0].corner.x < first->pos.x) &&
            (obstacle->corners[0].corner.y < first->pos.y) &&
            !(obstacle->corners[2].corner.x <= first->pos.x) &&
            !(obstacle->corners[2].corner.y <= first->pos.y)) {
            continue;
        }
        if ((obstacle->corners[0].corner.x < second->pos.x) &&
            (obstacle->corners[0].corner.y < second->pos.y) &&
            !(obstacle->corners[2].corner.x <= second->pos.x) &&
            !(obstacle->corners[2].corner.y <= second->pos.y)) {
            continue;
        }
        /* Neither endpoint is inside the bounds; test the quad edges. */
        for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
            s32 wrap = (cornerIndex + 1) & 3;
            const f32* corner;
            s32 firstSide;
            s32 secondSide;
            s32 intersects;

            nextCorner = &obstacle->corners[wrap].corner.x;
            corner = &obstacle->corners[cornerIndex].corner.x;
            firstSide = btlTargetCrossSign(corner, nextCorner, &first->pos.x);
            secondSide = btlTargetCrossSign(corner, nextCorner, &second->pos.x);
            if (firstSide != secondSide) {
                firstSide = btlTargetCrossSign(&first->pos.x, &second->pos.x, corner);
                secondSide = btlTargetCrossSign(&first->pos.x, &second->pos.x, nextCorner);
                if (firstSide != secondSide) {
                    intersects = 1;
                } else {
                    intersects = 0;
                }
            } else {
                intersects = 0;
            }
            if (intersects != 0) {
                blocked = 1;
                break;
            }
        }
    }
    return blocked;
}
#pragma pop

// FUN_002D2990
static s32 btlTargetCrossSign(const float *first, const float *second, const float *point)
{
    float cross = (second[0] - first[0]) * (point[1] - first[1]) -
                  (second[1] - first[1]) * (point[0] - first[0]);
    if (cross > 0.0f)
    {
        return 1;
    }
    return -(cross < 0.0f);
}

/* True when the segment first-second (inflated by `margin`) crosses any obstacle quad: obstacles that contain an end
 * point are skipped, then the four quad edges are tested. */
// FUN_002D2A00
int btlTargetSegmentHitsObstacle(float *first, float *second, float margin)
{
    BtlTargetObstacle *obstacle;
    s32 i;

    for (obstacle = gBtl->obstacleList;
         obstacle != NULL;
         obstacle = obstacle->next) {
        if ((obstacle->corners[0].corner.x < first[0]) &&
            (obstacle->corners[0].corner.y < first[1]) &&
            !(obstacle->corners[2].corner.x <= first[0]) &&
            !(obstacle->corners[2].corner.y <= first[1])) {
            continue;
        }
        if ((obstacle->corners[0].corner.x < second[0]) &&
            (obstacle->corners[0].corner.y < second[1]) &&
            !(obstacle->corners[2].corner.x <= second[0]) &&
            !(obstacle->corners[2].corner.y <= second[1])) {
            continue;
        }
        for (i = 0; i < 4; i++) {
            s32 wrap = (i + 1) & 3;
            float *next = (float *)&obstacle->corners[wrap];
            float *edge = (float *)&obstacle->corners[i];
            s32 intersects;
            s32 firstSide = btlTargetCrossSign(edge, next, first);
            s32 secondSide = btlTargetCrossSign(edge, next, second);

            if (firstSide != secondSide) {
                firstSide = btlTargetCrossSign(first, second, edge);
                secondSide = btlTargetCrossSign(first, second, next);
                if (firstSide != secondSide) {
                    intersects = 1;
                } else {
                    intersects = 0;
                }
            } else {
                intersects = 0;
            }
            if (intersects != 0) {
                return 1;
            }
            if (btlTargetNearSegment(first, second, edge, margin) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

int btlTargetCheckSide(const BtlTargetNode* first, const BtlTargetNode* second, const BtlTargetNode* point);

/* Both passes use the same pair of side-of-edge tests. */
static inline s32 btlTargetEdgesIntersect(const BtlTargetNode* edge, const BtlTargetNode* next,
                                          const BtlTargetNode* first, const BtlTargetNode* second)
{
    s32 nearSide = btlTargetCheckSide(edge, next, first);
    s32 farSide = btlTargetCheckSide(edge, next, second);
    if (nearSide != farSide)
    {
        nearSide = btlTargetCheckSide(first, second, edge);
        farSide = btlTargetCheckSide(first, second, next);
        if (nearSide != farSide)
            return 1;
        return 0;
    }
    return 0;
}

// Provisional name: runev2 bt1-visit flip 3159: called next to btlTargetIsLinkBlocked inside btlTargetFindRoute with (corner node, candidate) pairs, results 0 and 1 both occur; the distinction from the plain link test rests on the argument order only
// FUN_002d2c10
s32 btlTargetIsCornerLinkBlocked(const BtlTargetNode* first, const BtlTargetNode* second)
{
    const BtlTargetObstacle* obstacle;
    s32 i;

    if (second->nextCorner == first)
        return 1;

    /* Test the polygon boundary before following the live corner links. */
    for (obstacle = gBtl->obstacleList; obstacle != NULL; obstacle = obstacle->next)
    {
        for (i = 0; i < 4; ++i)
        {
            s32 nextIndex = (i + 1) & 3;
            const BtlTargetNode* edge = &obstacle->corners[i];
            const BtlTargetNode* next;
            if (edge == first || edge == second)
                continue;
            next = &obstacle->corners[nextIndex];
            if (next == first || next == second)
                continue;
            if (btlTargetEdgesIntersect(edge, next, first, second))
                return 1;
        }
    }

    {
        const BtlTargetNode* next;
        const BtlTargetNode* corner;
        const BtlTargetObstacle* group;
        s32 j;
        for (group = gBtl->obstacleList; group != NULL; group = group->next)
        {
            for (j = 0; j < 4; ++j)
            {
                corner = &group->corners[j];
                if (corner == first)
                    return 0;
                if (group->corners[j].active <= 0.0f)
                    continue;
                next = group->corners[j].nextCorner;
                if (next != NULL && btlTargetEdgesIntersect(corner, next, first, second))
                    return 1;
            }
        }
    }
    return 0;
}

// FUN_002D2EE0
int btlTargetCheckSide(const BtlTargetNode* first, const BtlTargetNode* second, const BtlTargetNode* point)
{
    int side;
    float cross;
    cross = (second->corner.x - first->corner.x) * (point->corner.y - first->corner.y) -
            (second->corner.y - first->corner.y) * (point->corner.x - first->corner.x);
    if (cross >= 0.0f)
    {
        side = 1;
    }
    else
    {
        side = -(cross < 0.0f);
    }
    return side;
}

/* Navigation neighbor nodes are 0x130 bytes; obstacle groups hold four after an 8-byte header. */
typedef struct BtlTargetNeighborNode {
    u8 pad00[8];
    f32 x;           /* 0x08 */
    f32 z;           /* 0x0c */
    f32 nextCornerWord;
    f32 active;      /* 0x14 */
    f32 clearance;   /* 0x18 */
    u8 pad1c[0x130 - 0x1c];
} BtlTargetNeighborNode;
typedef struct BtlTargetNeighborGroup {
    u8 pad00[8];
    BtlTargetNeighborNode nodes[4];
    u8 pad4c8[4];
    struct BtlTargetNeighborGroup *next;  /* 0x4cc */
} BtlTargetNeighborGroup;
typedef struct BtlTargetNeighborWorld {
    u8 pad00[0x2d0];
    BtlTargetNeighborNode nodes[4];
} BtlTargetNeighborWorld;
/* Route node: position at +8, search costs and list links, neighbor pointers at +0x30 and their
 * planar distances at +0xb0. */
typedef BtlTargetNode BtlTargetRouteNode;
// measured: btlTargetCollectNodeNeighbors nd 12 -> 0 with loop invariants enabled.
#pragma push
#pragma opt_loop_invariants on
/* Fills a route node's neighbour list for the route search: every active obstacle corner with enough clearance whose
 * link to the node is not blocked (btlTargetIsLinkBlocked), then the party nodes and the start / goal nodes. */
// FUN_002D2F50
u32 btlTargetCollectNodeNeighbors(BtlTargetNode *node, float threshold)
{
    RwV2d linkedDelta;
    RwV2d fixedDelta;
    RwV2d startDelta;
    RwV2d goalDelta;
    f32 distance;
    BtlTargetObstacle *obstacle;
    s32 count;
    u16 index;
    BtlTargetNode *neighbor;

    count = 0;
    obstacle = gBtl->obstacleList;
    while (obstacle != 0) {
        for (index = 0; index < 4; index++) {
            neighbor = &obstacle->corners[index];
            if (neighbor == node)
                continue;
            if (obstacle->corners[index].active <= 0.0f)
                continue;
            if (obstacle->corners[index].clearance < threshold)
                continue;
            if (btlTargetIsLinkBlocked(node, neighbor) != 0)
                continue;
            linkedDelta.x = node->pos.x - obstacle->corners[index].pos.x;
            linkedDelta.y = node->pos.y - obstacle->corners[index].pos.y;
            distance = RwV2dLength(&linkedDelta);
            node->distances[(u16)count] = distance;
            node->neighbors[(u16)count] = neighbor;
            count = (u16)(count + 1);
        }
        obstacle = obstacle->next;
    }
    for (index = 0; index < 4; index++) {
        if (&gBtl->partyNodes[index] == node)
            continue;
        if (gBtl->partyNodes[index].active <= 0.0f)
            continue;
        if (btlTargetIsLinkBlocked(node, &gBtl->partyNodes[index]) != 0)
            continue;
        {
            BtlTargetNode *candidate = &gBtl->partyNodes[index];
            fixedDelta.x = node->pos.x - candidate->pos.x;
            fixedDelta.y = node->pos.y - candidate->pos.y;
        }
        distance = RwV2dLength(&fixedDelta);
        node->distances[(u16)count] = distance;
        node->neighbors[(u16)count] = &gBtl->partyNodes[index];
        count = (u16)(count + 1);
    }
    if (&gBtl->routeStart != node && btlTargetIsLinkBlocked(node, &gBtl->routeStart) == 0) {
        startDelta.x = node->pos.x - gBtl->routeStart.pos.x;
        startDelta.y = node->pos.y - gBtl->routeStart.pos.y;
        distance = RwV2dLength(&startDelta);
        node->distances[(u16)count] = distance;
        node->neighbors[(u16)count] = &gBtl->routeStart;
        count = (u16)(count + 1);
    }
    if (&gBtl->routeGoal != node && btlTargetIsLinkBlocked(node, &gBtl->routeGoal) == 0) {
        goalDelta.x = node->pos.x - gBtl->routeGoal.pos.x;
        goalDelta.y = node->pos.y - gBtl->routeGoal.pos.y;
        distance = RwV2dLength(&goalDelta);
        node->distances[(u16)count] = distance;
        node->neighbors[(u16)count] = &gBtl->routeGoal;
        count = (u16)(count + 1);
    }
    node->neighbors[(u16)count] = 0;
    return count;
}
#pragma pop

/* One corner of the grid extent the obstacles span, in tiles. */
typedef struct BtlTargetTile
{
    s16 x;
    s16 z;
} BtlTargetTile;

/* The four diagonal unit vectors (-+0.7071, -+0.7071) a corner of an obstacle faces, one per corner. */
extern RwV2d gBtlObstacleCornerDirs[4];

/* Builds the navigation graph for a mover of RADIUS: seats the four party nodes at the corners of the grid the obstacles span, links every
 * obstacle corner and party node to its nearest visible corner facing it, then lists the neighbours of every usable node. */
/* measured: btlTargetBuildRouteGraph nd 2054 -> 29 with opt_loop_invariants on, 29 -> 0 with opt_lifetimes on and the counters and cursors shared across the loops
 * (`i` for the corner and party-link loops, `obstacle` for the extent scan and the obstacle loop, `best` for the nearest distance of both link passes):
 * a variable with several webs is numbered after the shared temporaries (matching-levers F.10/F.14), which puts the obstacle loop's index
 * before its group-address temporary and the party pass's nearest distance above the corner re-read as retail has it; separate locals stay
 * single webs numbered with the declared locals. The stack layout and the corner pair copied through the stack (RwV2d assigned from the
 * node) equal retail. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Build the route graph (corner/party/start/goal neighbours) for one route request of the given unit radius. */
// FUN_002D32B0
void btlTargetBuildRouteGraph(f32 radius)
{
    RwV2d corner;
    RwV2d dir;
    RwV2d delta;
    RwV2d bestDir;
    RwV2d partyCorner;
    BtlTargetTile extent[4];
    f32 extentRadius[4];
    BtlTargetObstacle* obstacle;
    s32 partyIndex;
    BtlTargetNode* partyNearest;
    s32 i;
    BtlTargetNode* node;
    f32 nearestRadius;
    s16 x;
    BtlTargetObstacle* linkScan;
    BtlTargetObstacle* other;
    f32 best;
    BtlTargetNode* candidate;
    f32 nearestX;
    s32 j;
    BtlTargetObstacle* partyScan;
    f32 half;
    BtlTargetNode* nearest;
    f32 nearestZ;
    f32 distance;
    s32 linkIndex;
    s32 partySlot;
    s16 n;
    s16 z;
    f32 partyDistance;
    s32 first;

    first = 0;
    for (obstacle = gBtl->obstacleList; obstacle != NULL; obstacle = obstacle->next)
    {
        if (first == 0)
        {
            extent[0].x = extent[1].x = extent[2].x = extent[3].x = obstacle->tileX;
            extent[0].z = extent[1].z = extent[2].z = extent[3].z = obstacle->tileZ;
            extentRadius[0] = extentRadius[1] = extentRadius[2] = extentRadius[3] = obstacle->radius;
            first = 1;
        }
        else
        {
            x = obstacle->tileX;
            z = obstacle->tileZ;
            if (extent[0].x >= x && extent[0].z >= z)
            {
                extent[0].x = x;
                extent[0].z = z;
                extentRadius[0] = obstacle->radius;
            }
            if (extent[1].x <= x && extent[1].z >= z)
            {
                extent[1].x = x;
                extent[1].z = z;
                extentRadius[1] = obstacle->radius;
            }
            if (extent[2].x <= x && extent[2].z <= z)
            {
                extent[2].x = x;
                extent[2].z = z;
                extentRadius[2] = obstacle->radius;
            }
            if (extent[3].x >= x && extent[3].z <= z)
            {
                extent[3].x = x;
                extent[3].z = z;
                extentRadius[3] = obstacle->radius;
            }
        }
    }

    for (i = 0; i < 4; i++)
    {
        f32 reach = 500.0f + extentRadius[i];
        n = (s32)reach / 25;
        if ((s32)reach % 25 != 0)
        {
            n -= -1;
        }
        switch (i)
        {
        case 0:
            x = extent[i].x - n;
            z = extent[i].z - n;
            if (x < 0)
            {
                x = 0;
            }
            if (z < 0)
            {
                z = 0;
            }
            break;
        case 1:
            x = n + extent[i].x;
            z = extent[i].z - n;
            if (z < 0)
            {
                z = 0;
            }
            break;
        case 2:
            x = n + extent[i].x;
            z = n + extent[i].z;
            break;
        case 3:
            x = extent[i].x - n;
            z = n + extent[i].z;
            if (x < 0)
            {
                x = 0;
            }
            break;
        }
        gBtl->partyNodes[i].corner.x = x * 0x19 - 0x6d6;
        gBtl->partyNodes[i].corner.y = z * 0x19 - 0x6d6;
    }

    for (obstacle = gBtl->obstacleList; obstacle != NULL; obstacle = obstacle->next)
    {
        for (i = 0; i < 4; i++)
        {
            nearest = NULL;
            best = 7000;
            corner = obstacle->corners[i].corner;
            for (other = gBtl->obstacleList; other != NULL; other = other->next)
            {
                if (obstacle != other)
                {
                    for (j = 0; j < 4; j++)
                    {
                        delta.x = other->corners[j].corner.x - corner.x;
                        delta.y = other->corners[j].corner.y - corner.y;
                        distance = RwV2dNormalize(&dir, &delta);
                        if (!(dir.x * gBtlObstacleCornerDirs[i].x + dir.y * gBtlObstacleCornerDirs[i].y <= -0.7f) && distance < best)
                        {
                            candidate = &other->corners[j];
                            if (btlTargetIsCornerLinkBlocked(&obstacle->corners[i], candidate) == 0)
                            {
                                bestDir = dir;
                                nearest = candidate;
                                best = distance;
                                nearestX = other->tileX * 0x19 - 0x6d6;
                                nearestZ = other->tileZ * 0x19 - 0x6d6;
                                nearestRadius = other->radius;
                            }
                        }
                    }
                }
            }
            for (j = 0; j < 4; j++)
            {
                delta.x = gBtl->partyNodes[j].corner.x - corner.x;
                delta.y = gBtl->partyNodes[j].corner.y - corner.y;
                distance = RwV2dNormalize(&dir, &delta);
                if (!(dir.x * gBtlObstacleCornerDirs[i].x + dir.y * gBtlObstacleCornerDirs[i].y <= -0.7f) && distance < best &&
                    btlTargetIsCornerLinkBlocked(&obstacle->corners[i], &gBtl->partyNodes[j]) == 0)
                {
                    bestDir = dir;
                    nearest = &gBtl->partyNodes[j];
                    best = distance;
                    nearestX = gBtl->partyNodes[j].corner.x;
                    nearestZ = gBtl->partyNodes[j].corner.y;
                    nearestRadius = 0.0f;
                }
            }
            if (nearest != NULL)
            {
                half = 0.5f * best;
                bestDir.x *= half;
                bestDir.y *= half;
                obstacle->corners[i].pos.x = corner.x + bestDir.x;
                obstacle->corners[i].pos.y = corner.y + bestDir.y;
                obstacle->corners[i].nextCorner = nearest;
                obstacle->corners[i].active = best;
                delta.x = obstacle->tileX * 0x19 - 0x6d6;
                delta.y = obstacle->tileZ * 0x19 - 0x6d6;
                delta.x = delta.x - nearestX;
                delta.y = delta.y - nearestZ;
                obstacle->corners[i].clearance = RwV2dLength(&delta) - (obstacle->radius + nearestRadius);
            }
            else
            {
                obstacle->corners[i].active = -1.0f;
            }
        }
    }

    for (partyIndex = 0; partyIndex < 4; partyIndex++)
    {
        partyNearest = NULL;
        best = 7000;
        partyCorner = gBtl->partyNodes[partyIndex].corner;
        for (partyScan = gBtl->obstacleList; partyScan != NULL; partyScan = partyScan->next)
        {
            for (partySlot = 0; partySlot < 4; partySlot++)
            {
                delta.x = partyScan->corners[partySlot].corner.x - partyCorner.x;
                delta.y = partyScan->corners[partySlot].corner.y - partyCorner.y;
                partyDistance = RwV2dLength(&delta);
                if (partyDistance < best)
                {
                    RwV2dNormalize(&bestDir, &delta);
                    partyNearest = &partyScan->corners[partySlot];
                    best = partyDistance;
                }
            }
        }
        if (partyNearest != NULL)
        {
            if (partyNearest->nextCorner != &gBtl->partyNodes[partyIndex])
            {
                half = 0.5f * best;
                bestDir.x *= half;
                bestDir.y *= half;
                gBtl->partyNodes[partyIndex].pos.x = partyCorner.x + bestDir.x;
                gBtl->partyNodes[partyIndex].pos.y = partyCorner.y + bestDir.y;
                gBtl->partyNodes[partyIndex].nextCorner = partyNearest;
                gBtl->partyNodes[partyIndex].active = best;
                gBtl->partyNodes[partyIndex].clearance = 500.0f;
            }
            else
            {
                gBtl->partyNodes[partyIndex].active = -1.0f;
            }
        }
        else
        {
            gBtl->partyNodes[partyIndex].active = -1.0f;
        }
    }

    for (linkScan = gBtl->obstacleList; linkScan != NULL; linkScan = linkScan->next)
    {
        for (linkIndex = 0; linkIndex < 4; linkIndex++)
        {
            node = &linkScan->corners[linkIndex];
            if (!(linkScan->corners[linkIndex].active <= 0.0f) && !(node->clearance < radius))
            {
                btlTargetCollectNodeNeighbors(node, radius);
            }
            else
            {
                node->neighbors[0] = NULL;
            }
        }
    }
    for (i = 0; i < 4; i++)
    {
        node = &gBtl->partyNodes[i];
        if (!(gBtl->partyNodes[i].active <= 0.0f))
        {
            btlTargetCollectNodeNeighbors(node, radius);
        }
        else
        {
            node->neighbors[0] = NULL;
        }
    }
    btlTargetCollectNodeNeighbors(&gBtl->routeStart, radius);
    btlTargetCollectNodeNeighbors(&gBtl->routeGoal, radius);
}
#pragma pop

// FUN_002d3d70
void btlTargetResetRouteSearch(void)
{
    gBtl->obstacleList = 0;
    gBtl->routeStart.active = -1.0f;
    gBtl->routeGoal.active = -1.0f;
    gBtl->partyNodes[0].corner.x = -1750.0f;
    gBtl->partyNodes[0].corner.y = -1750.0f;
    gBtl->partyNodes[1].corner.x = -1750.0f;
    gBtl->partyNodes[1].corner.y = 1750.0f;
    gBtl->partyNodes[2].corner.x = 1750.0f;
    gBtl->partyNodes[2].corner.y = -1750.0f;
    gBtl->partyNodes[3].corner.x = 1750.0f;
    gBtl->partyNodes[3].corner.y = 1750.0f;
}

/* Registers a unit as an obstacle: converts its sphere centre to a tile, builds its corner points
 * (btlTargetSetUnitObstacleCorners) from tile and radius, stores tile and radius in unit->obstacle and optionally
 * returns the tile centre. */
// FUN_002d3e00
void btlTargetAddUnitObstacle(BtlUnit* unit, RwV3d* outPos)
{
    RwV3d center;
    f32 radius;
    s16 tileX;
    s16 tileZ;
    btlUnitGetSphereWorldCenter(unit, &center);
    radius = unit->sphereRadius * unit->scale;
    btlTargetWorldToTile(&tileX, &tileZ, &center);
    btlTargetSetUnitObstacleCorners(unit, tileX, tileZ, radius);
    if (outPos != NULL)
    {
        outPos->x = tileX * 0x19 - 0x6d6;
        outPos->y = 0.0f;
        outPos->z = tileZ * 0x19 - 0x6d6;
    }
    unit->obstacle.tileX = tileX;
    unit->obstacle.tileZ = tileZ;
    unit->obstacle.radius = radius;
    unit->flags3 |= BTLUNIT_FLAG3_OBSTACLE;
    unit->obstacle.prev = NULL;
    if (gBtl->obstacleList != NULL)
    {
        gBtl->obstacleList->prev = &unit->obstacle;
        unit->obstacle.next = gBtl->obstacleList;
    }
    else
    {
        unit->obstacle.next = NULL;
    }
    gBtl->obstacleList = &unit->obstacle;
}

// Retail VA range: 0x002d9aa0-0x002d9b1f (128 bytes)
// FUN_002d3fe0
void btlTargetRemoveUnitObstacle(BtlUnit* unit)
{
    BtlTargetObstacle* next;
    BtlTargetObstacle* prev;
    if ((unit->flags3 & BTLUNIT_FLAG3_OBSTACLE) == 0)
    {
        return;
    }
    unit->flags3 &= ~BTLUNIT_FLAG3_OBSTACLE;
    next = unit->obstacle.next;
    if (next != NULL)
    {
        next->prev = unit->obstacle.prev;
    }
    prev = unit->obstacle.prev;
    if (prev != NULL)
    {
        prev->next = unit->obstacle.next;
    }
    else
    {
        gBtl->obstacleList = unit->obstacle.next;
    }
}

/* Re-registers a unit's obstacle when its tile or radius changed (only for units with flags3 bit 4); returns 1 when
 * it updated. */
// FUN_002d4040
u32 btlTargetRefreshUnitObstacle(BtlUnit* unit)
{
    RwV3d center;
    f32 radius;
    s16 tileX;
    s16 tileZ;
    if ((unit->flags3 & BTLUNIT_FLAG3_OBSTACLE) == 0)
    {
        return 0;
    }
    btlUnitGetSphereWorldCenter(unit, &center);
    radius = unit->sphereRadius * unit->scale;
    btlTargetWorldToTile(&tileX, &tileZ, &center);
    if (unit->obstacle.tileX != tileX ||
        unit->obstacle.tileZ != tileZ ||
        unit->obstacle.radius != radius)
    {
        btlTargetSetUnitObstacleCorners(unit, tileX, tileZ, radius);
        unit->obstacle.tileX = tileX;
        unit->obstacle.tileZ = tileZ;
        unit->obstacle.radius = radius;
        return 1;
    }
    return 0;
}

/* With three or more anchors, each span contributes its start and three points blended from its neighbours with
 * four-point interpolation weights. */
/* measured: btlTargetBuildSmoothedRoute structural distance 58 -> 9 (register-blind edit count) with opt_loop_invariants on, which hoists the address of
 * the last point and the first point's z out of the curve loop; 9 -> 0 with the goal node in its own local (`goal`, the Persona 4 twin's shape):
 * the copy `node = goal` at the head of the thinning loop is in the else arm while the jumps are chained, so the branch to that arm is not
 * threaded into the loop test and retail's separate `b` stays; the copy itself is coalesced away afterwards. `count` and `j` are declared in
 * the order that gives them `$s2` and `$s3`. The pooled 0.35 is retail's `0x3EB33334` (`0.35000002f`), one ulp above `0.35f`. */
#pragma push
#pragma opt_loop_invariants on
/* Test shortcuts at half radius and write points in start-to-goal order, keeping just the endpoints for a clear
 * path. Return 1 on success or 0 without changing the route if fewer than two anchors remain. */
// FUN_002D41C0
u32 btlTargetBuildSmoothedRoute(BtlTargetRoute* route, f32 radius)
{
    RwV2d prevPoint;
    RwV2d tmp;
    RwV2d anchor;
    RwV2d span;
    RwV2d units[2];
    RwV2d legs[2];
    RwV2d window[4];
    RwV2d path[128];
    BtlTargetNode* goal;
    BtlTargetNode* node;
    BtlTargetNode* far;
    f32 half;
    f32 dot;
    f32 lengthNext;
    f32 lengthPrev;
    s32 j;
    s32 count;
    s32 out;

    count = 0;
    goal = &gBtl->routeGoal;
    half = 0.5f * radius;
    if (btlTargetSegmentHitsObstacle(&gBtl->routeStart.pos.x, &gBtl->routeGoal.pos.x, half) == 0)
    {
        path[0] = gBtl->routeGoal.pos;
        path[1] = gBtl->routeStart.pos;
        count = 2;
    }
    else
    {
        node = goal;
        while (node != NULL)
        {
            if (count > 0)
            {
                far = node;
                while (node != NULL)
                {
                    if (btlTargetSegmentHitsObstacle(&anchor.x, &node->pos.x, half) != 0)
                    {
                        break;
                    }
                    far = node;
                    node = node->parent;
                }
                node = far;
                anchor = far->pos;
            }
            else
            {
                anchor = node->pos;
            }
            legs[0] = legs[1];
            legs[1].x = anchor.x - prevPoint.x;
            legs[1].y = anchor.y - prevPoint.y;
            dot = legs[0].x * legs[1].x + legs[0].y * legs[1].y;
            if (count > 1 && dot <= 0.173648f)
            {
                lengthNext = RwV2dNormalize(&units[0], &legs[1]);
                lengthPrev = RwV2dNormalize(&units[1], &legs[0]);
                if (lengthNext < 250.0f && lengthPrev < 250.0f)
                {
                    count--;
                }
                else
                {
                    tmp.x = units[0].x * (0.35000002f * lengthNext);
                    tmp.y = units[0].y * (0.35000002f * lengthNext);
                    tmp.x = tmp.x + path[count - 1].x;
                    tmp.y = tmp.y + path[count - 1].y;
                    path[count] = tmp;
                    tmp.x = units[1].x * (0.65f * lengthPrev);
                    tmp.y = units[1].y * (0.65f * lengthPrev);
                    tmp.x = tmp.x + path[count - 2].x;
                    tmp.y = tmp.y + path[count - 2].y;
                    path[count - 1] = tmp;
                    count++;
                }
                path[count] = anchor;
                count++;
            }
            else
            {
                path[count] = anchor;
                count++;
            }
            prevPoint = path[count - 1];
            node = node->parent;
        }
    }
    if (count < 2)
    {
        return 0;
    }
    if (count < 3)
    {
        route->points[0] = path[1];
        route->points[1] = path[0];
        route->count = 2;
    }
    else
    {
        out = 0;
        j = count - 1;
        do
        {
            if (j + 1 >= count)
            {
                window[0] = path[count - 1];
            }
            else
            {
                window[0] = path[j + 1];
            }
            window[1] = path[j];
            if (j - 1 < 0)
            {
                span.x = path[0].x - window[1].x;
                span.y = path[0].y - window[1].y;
                RwV2dNormalize(&span, &span);
                span.x = span.x * 300.0f;
                span.y = span.y * 300.0f;
                span.x = span.x + path[0].x;
                span.y = span.y + path[0].y;
                window[2] = span;
            }
            else
            {
                window[2] = path[j - 1];
            }
            if (j - 2 < 0)
            {
                span.x = path[0].x - window[1].x;
                span.y = path[0].y - window[1].y;
                RwV2dNormalize(&span, &span);
                span.x = span.x * 500.0f;
                span.y = span.y * 500.0f;
                span.x = span.x + path[0].x;
                span.y = span.y + path[0].y;
                window[3] = span;
            }
            else
            {
                window[3] = path[j - 2];
            }
            route->points[out] = path[j];
            tmp.x = -0.0703125f * window[0].x + 0.8671875f * window[1].x + 0.2265625f * window[2].x + -0.0234375f * window[3].x;
            tmp.y = -0.0703125f * window[0].y + 0.8671875f * window[1].y + 0.2265625f * window[2].y + -0.0234375f * window[3].y;
            route->points[out + 1] = tmp;
            tmp.x = -0.0625f * window[0].x + 0.5625f * window[1].x + 0.5625f * window[2].x + -0.0625f * window[3].x;
            tmp.y = -0.0625f * window[0].y + 0.5625f * window[1].y + 0.5625f * window[2].y + -0.0625f * window[3].y;
            route->points[out + 2] = tmp;
            tmp.x = -0.0234375f * window[0].x + 0.226563f * window[1].x + 0.8671875f * window[2].x + -0.0703125f * window[3].x;
            tmp.y = -0.0234375f * window[0].y + 0.226563f * window[1].y + 0.8671875f * window[2].y + -0.0703125f * window[3].y;
            route->points[out + 3] = tmp;
            out += 4;
            j--;
        } while (j > 0);
        route->points[out] = path[0];
        route->count = out + 1;
    }
    return 1;
}
#pragma pop

// Retail VA range: 0x002d9ca0-0x002d9d5f (192 bytes)
// FUN_002D4800
void btlTargetResetWork(BtlTargetRoute* route)
{
    route->count = 0;
    route->cursor = 0;
}

// Retail VA range: 0x002d9d60-0x002d9d6f (16 bytes)
// FUN_002d4810
void* btlTargetPopBestOpenNode(void)
{
    f32 bestDistance = 350000.0f;
    BtlTargetNode* node;
    BtlTargetNode* current;
    BtlTargetNode* best;
    BtlTargetNode* prev;
    BtlTargetNode** head = &gBtl->openList;
    current = *head;
    node = current;
    while (node != NULL)
    {
        f32 distance = node->f;
        if (bestDistance > distance)
        {
            best = node;
            bestDistance = distance;
        }
        node = node->openNext;
    }
    prev = NULL;
    while (current != NULL)
    {
        if (current == best)
        {
            break;
        }
        prev = current;
        current = current->openNext;
    }
    if (current != NULL)
    {
        if (prev != NULL)
        {
            prev->openNext = current->openNext;
        }
        else
        {
            *head = current->openNext;
        }
    }
    return best;
}


/* Test whether the route node is linked into the open search list. */
static inline s32 btlTargetRouteInOpenList(BtlTargetRouteNode *scan, BtlTargetRouteNode *node)
{
    for (; scan != NULL; scan = scan->openNext) {
        if (scan == node) {
            return 1;
        }
    }
    return 0;
}
/* Test whether the route node is linked into the closed search list. */
static inline s32 btlTargetRouteInClosedList(BtlTargetRouteNode *scan, BtlTargetRouteNode *node)
{
    for (; scan != NULL; scan = scan->closedNext) {
        if (scan == node) {
            return 1;
        }
    }
    return 0;
}
/* Edge arrays are read with a byte-stride index. */
/* NONMATCHING (nd 14, 4 edits): node->neighbors[index] subscripts emit index + base where retail emits base + index
 * (commutative addu); the Battle global reloads match once a local battle pointer is reloaded at the retail sites. */
/* measured: default nd 14 -> nd 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Find a walking route between two points around the unit obstacles (route status 2 found, 3 none). */
// FUN_002D48C0
u32 btlTargetFindRoute(BtlTargetRoute* route, const RwV2d* start, const RwV2d* end, f32 radius)
{
    RwV2d startDelta;
    RwV2d goalDelta;
    Battle *battle;
    BtlTargetNode *node;
    f32 x;
    f32 z;
    f32 cost;
    u16 index;
    s32 found;
    s32 inOpen;
    s32 inClosed;

    route->status = 1;
    if (btlTargetSegmentHitsObstacle((f32 *)start, (f32 *)end, 0.5f * radius) == 0) {
        x = start->x;
        z = start->y;
        route->points[0].x = x;
        route->points[0].y = z;
        x = end->x;
        z = end->y;
        route->points[1].x = x;
        route->points[1].y = z;
        route->count = 2;
        route->status = 2;
        return 1;
    }
    route->count = 0;
    battle = gBtl;
    x = start->x;
    z = start->y;
    battle->routeStart.pos.x = x;
    battle->routeStart.pos.y = z;
    x = end->x;
    z = end->y;
    battle->routeGoal.pos.x = x;
    battle->routeGoal.pos.y = z;
    btlTargetBuildRouteGraph(radius);
    battle = gBtl;
    if (battle->routeStart.neighbors[0] == NULL || battle->routeGoal.neighbors[0] == NULL) {
        route->status = 3;
        return 0;
    }
    battle->openList = NULL;
    gBtl->closedList = NULL;
    gBtl->routeStart.g = 0.0f;
    battle = gBtl;
    startDelta.x = battle->routeStart.pos.x - battle->routeGoal.pos.x;
    startDelta.y = battle->routeStart.pos.y - battle->routeGoal.pos.y;
    gBtl->routeStart.f = RwV2dLength(&startDelta);
    gBtl->routeStart.parent = NULL;
    battle = gBtl;
    battle->routeStart.openNext = battle->openList;
    battle = gBtl;
    battle->openList = &battle->routeStart;
    found = 0;
    while (gBtl->openList != NULL) {
        node = (BtlTargetNode *)btlTargetPopBestOpenNode();
        if (node == &gBtl->routeGoal) {
            found = 1;
            break;
        }
        for (index = 0; node->neighbors[index] != NULL; index++) {
            cost = node->g + node->distances[index];
            battle = gBtl;
            inOpen = btlTargetRouteInOpenList(battle->openList, node->neighbors[index]);
            inClosed = btlTargetRouteInClosedList(battle->closedList, node->neighbors[index]);
            if ((inOpen != 0 || inClosed != 0) && node->g <= cost) {
                continue;
            }
            node->neighbors[index]->g = cost;
            node->neighbors[index]->f = cost;
            battle = gBtl;
            goalDelta.x = node->neighbors[index]->pos.x - battle->routeGoal.pos.x;
            goalDelta.y = node->neighbors[index]->pos.y - battle->routeGoal.pos.y;
            node->neighbors[index]->f += RwV2dLength(&goalDelta);
            node->neighbors[index]->parent = node;
            if (inClosed != 0) {
                BtlTargetNode **head;
                BtlTargetNode *scanNode;
                BtlTargetNode *prevNode;
                BtlTargetNode *removed;

                removed = node->neighbors[index];
                prevNode = NULL;
                head = &gBtl->closedList;
                for (scanNode = *head; scanNode != NULL; scanNode = scanNode->closedNext) {
                    if (scanNode == removed) {
                        break;
                    }
                    prevNode = scanNode;
                }
                if (scanNode != NULL) {
                    if (prevNode != NULL) {
                        prevNode->closedNext = scanNode->closedNext;
                    } else {
                        *head = scanNode->closedNext;
                    }
                }
            }
            if (inOpen == 0) {
                node->neighbors[index]->openNext = gBtl->openList;
                gBtl->openList = node->neighbors[index];
            }
        }
        node->closedNext = gBtl->closedList;
        gBtl->closedList = node;
    }
    if (found != 0) {
        btlTargetBuildSmoothedRoute(route, radius);
        route->status = 2;
    } else {
        route->status = 3;
    }
    return found;
}
#pragma pop

// FUN_002d4cc0
u32 btlCommandGetHitSpacing(u16 index)
{
    u32 value = gBtlCommandRecords[index].hitSpacing;

    if (value == 0)
    {
        return 1;
    }
    return value;
}

/* Average level (at least 1) of the party/enemy units picked by the genus mask whose datUnit lacks the given bad
 * status. */
// FUN_002d4cf0
u16 btlTargetGetAverageLevel(u16 mask, u32 badStatus)
{
    BtlAction* node;
    u32 total;
    u16 count;
    u32 targetMask;
    u16 average;
    total = 0;
    count = 0;
    node = gBtl->actionList.tail;
    targetMask = mask;
    for (; node != NULL;
         node = node->prev)
    {
        BtlUnit* unit;
        if ((node->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
        {
            continue;
        }
        unit = node->unit;
        if ((targetMask & (1u << unit->genus)) == 0)
        {
            continue;
        }
        if (badStatus != 0 &&
            datCalcChkBadStatus(unit->datUnit, badStatus) != 0)
        {
            continue;
        }
        total = (u16)(total + datCalcGetLevel(unit->datUnit));
        count++;
    }
    if (count == 0)
    {
        return 1;
    }
    average = (u16)((s32)(u16)total / (s32)(u16)count);
    if (average == 0)
    {
        return 1;
    }
    return average;
}

/* Count the units of the genus mask that do not have the given bad status. */
// FUN_002d4e10
u16 btlTargetCountUnitsWithoutBadStatus(u16 mask, u32 badStatus)
{
    u32 status;
    BtlAction* node;
    u16 count;
    u32 targetMask;
    status = badStatus;
    count = 0;
    node = gBtl->actionList.tail;
    targetMask = mask;
    for (; node != NULL;
         node = node->prev)
    {
        BtlUnit* unit;
        u16 flags = node->activeFlags;
        if ((flags & 1) == 0)
        {
            continue;
        }
        if ((flags & 8) == 0)
        {
            continue;
        }
        unit = node->unit;
        if ((targetMask & (1u << unit->genus)) == 0)
        {
            continue;
        }
        if (datCalcChkBadStatus(unit->datUnit, status) != 0)
        {
            continue;
        }
        count++;
    }
    return count;
}

/* Rolls whether the 'shuffle time' chance triggers for the action: Tartarus tutorial 3 always, Tartarus tutorial 4
 * only while the hero owns no Fortuna persona; otherwise never when nobody has been killed yet (gBtl->killCount == 0)
 * or the encounter row has flag 2, always when it has flag 4 or the action is the head action, else a percentage
 * built from gBtlShuffleChances (one entry by min(killCount, 9), one by min(weaknessKillCount, 6)) rolled with
 * datCalcRand(100). */
// FUN_002d4ed0
u32 btlTargetRollShuffleTime(BtlAction* action)
{
    BtlEncountTable* encount;
    u16 encountId;
    u16 chance;
    encountId = gBtl->startInfo.enmUnits->encountId;
    encount = &gEncountTbl[encountId];
    switch (encountId)
    {
    case BTLENCOUNT_TARTARUS_TUTORIAL_3:
        return 1;
    case BTLENCOUNT_TARTARUS_TUTORIAL_4:
        {
            s32 count = datPersonaCountHeroPersonas() & 0xffff;
            s32 i;
            for (i = 0; i < count; i++)
            {
                DatPersonaWork* persona = datPersonaGetHeroPersona(i);
                if (persona->id == PERSONA_FORTUNA)
                {
                    break;
                }
            }
            if (i == count)
            {
                return 1;
            }
            return 0;
        }
    }
    {
        u16 startValue = gBtl->killCount;
        u16 index;
        if (startValue == 0)
        {
            return 0;
        }
        if ((encount->flags & BTLENCOUNT_FLAG_NO_SHUFFLE_TIME) != 0)
        {
            return 0;
        }
        if ((encount->flags & BTLENCOUNT_FLAG_FORCE_SHUFFLE_TIME) != 0)
        {
            return 1;
        }
        if (gBtl->actionList.head == action)
        {
            return 1;
        }
        chance = 0;
        if (startValue > 0)
        {
            index = startValue - 1;
            if (index >= 9)
            {
                index = 8;
            }
            chance += gBtlShuffleChances[index];
        }
    }
    {
        u16 startValue = gBtl->weaknessKillCount;
        u16 index;
        if (startValue > 0)
        {
            index = startValue - 1;
            if (index >= 6)
            {
                index = 5;
            }
            chance += gBtlShuffleChances[index + 9];
        }
    }
    if (datCalcRand(DATCALC_RAND_PERCENT) < chance)
    {
        return 1;
    }
    return 0;
}

/* Scoped propagation preserves the halfword probability and roll staging (nd 232 -> 0). */
#pragma push
#pragma opt_propagation off
/* Decide which side takes the first turn of a battle. */
// FUN_002d50c0
u16 btlTargetGetOpeningSide(void)
{
    Battle* battle;
    BtlUnit* unit;
    u32 encountFlags;
    u16 startFlags;
    u32 partyLevel;
    u32 enemyLevel;
    s32 hasOpeningSkill;

    if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_REAPER && datGetFlag(FLG_DIFFICULTY_HARD) != 0) {
        return 2;
    }
    hasOpeningSkill = 0;
    battle = gBtl;
    encountFlags = gEncountTbl[battle->startInfo.enmUnits->encountId].flags;
    if (encountFlags & BTLENCOUNT_FLAG_NO_OPENING_SIDE) {
        return 0;
    }
    if (encountFlags & BTLENCOUNT_FLAG_ENEMY_FIRST) {
        return 2;
    }
    if (encountFlags & BTLENCOUNT_FLAG_PARTY_FIRST) {
        return 1;
    }
    if (battle->startInfo.openingFlags & BTL_OPENING_EXISTING_SKIRMISH) {
        return 0;
    }
    for (unit = battle->unitLists[UNIT_GENUS_PC].tail; unit != NULL; unit = unit->prev) {
        DatUnit* data = unit->datUnit;
        if (data != NULL && datCalcHasSkill(data, SKILL_ALERTNESS) != 0) {
            hasOpeningSkill = 1;
            break;
        }
    }
    partyLevel = btlTargetGetAverageLevel(1, 0);
    enemyLevel = btlTargetGetAverageLevel(2, 0);
    startFlags = gBtl->startInfo.openingFlags;
    if (startFlags & 1) {
        u16 chance = 20.0f * ((f32)partyLevel / (f32)enemyLevel);
        if (hasOpeningSkill) {
            chance = 0.5f * (f32)chance;
        }
        if (datGetFlag(FLG_DIFFICULTY_HARD) != 0) {
            return 2;
        }
        return datCalcRand(DATCALC_RAND_PERCENT) < chance ? 0 : 2;
    }
    if (startFlags & 2) {
        if (datGetFlag(FLG_DIFFICULTY_HARD) != 0 && !(gBtl->startInfo.openingFlags & BTL_OPENING_ENEMY_WILL_NOT_ENGAGE)) {
            u16 chance = 20.0f * ((f32)enemyLevel / (f32)partyLevel);
            u32 roll = datCalcRand(DATCALC_RAND_PERCENT);
            return chance < roll ? 0 : 2;
        }
        return 0;
    }
    return 1;
}
#pragma pop

// FUN_002d5550
u32 btlGetEncountId(void)
{
    return gBtl->startInfo.enmUnits->encountId;
}

/* Caveats:
 * - gBtl, (-0.7f), and gBtlObstacleCornerDirs are raw retail globals; no stable named API was established.
 * - FUN_002d2470, btlTargetIsLinkBlocked, and FUN_004C6B20 are raw helper declarations; FUN_004C6B20 is the retail 2-D normalize helper.
 */
// FUN_002D5570
s32 btlSkillRollRandomVariant(s32 command)
{
    s16 result;
    if (command < 0x110 || command > 0x130)
    {
        return -1;
    }
    result = -1;
    switch (command)
    {
    case SKILL_TRICKSTER:
        if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < 5)
        {
            result = SKILL_TRICKSTER_122;
        }
        break;
    case SKILL_SUMMER_DREAM_115:
        switch (datCalcRand(8))
        {
            case 0: return SKILL_SUMMER_DREAM;
            case 1: return SKILL_SUMMER_DREAM_101;
            case 2: return SKILL_SUMMER_DREAM_102;
            case 3: return SKILL_SUMMER_DREAM_103;
            case 4: return SKILL_SUMMER_DREAM_104;
            case 5: return SKILL_SUMMER_DREAM_105;
            case 6: return SKILL_SUMMER_DREAM_106;
            case 7: return SKILL_SUMMER_DREAM_109;
        }
        break;
    default:
        break;
    }
    return result;
}

/* Select a result row in MSG #4, or zero (including ordinary Agi). Rows can share text and a selector does
 * not guarantee display; the action banner may take priority. */
// Provisional name: 'ResultMessageId': skill id -> message id switch; the message text of the ids is not decoded
// FUN_002d56a0
u32 btlSkillGetResultMessageId(s32 first)
{
    switch (first)
    {
        case SKILL_TARUKAJA:
        case SKILL_MATARUKAJA:  return BTLMSG_RESULT_MATARUKAJA;
        case SKILL_SUKUKAJA:
        case SKILL_MASUKUKAJA:  return BTLMSG_RESULT_MASUKUKAJA;
        case SKILL_RAKUKAJA:
        case SKILL_MARAKUKAJA:  return BTLMSG_RESULT_MARAKUKAJA;
        case SKILL_DEKAJA:  return BTLMSG_RESULT_DEKAJA;
        case SKILL_TARUNDA:
        case SKILL_MATARUNDA:  return BTLMSG_RESULT_MATARUNDA;
        case SKILL_SUKUNDA:
        case SKILL_MASUKUNDA:  return BTLMSG_RESULT_MASUKUNDA;
        case SKILL_RAKUNDA:
        case SKILL_MARAKUNDA:  return BTLMSG_RESULT_MARAKUNDA;
        case SKILL_DEKUNDA:  return BTLMSG_RESULT_DEKUNDA;
        case SKILL_REBELLION:  return BTLMSG_RESULT_REBELLION;
        case SKILL_REVOLUTION:  return BTLMSG_RESULT_REVOLUTION;
        case SKILL_POWER_CHARGE:  return BTLMSG_RESULT_POWER_CHARGE;
        case SKILL_MIND_CHARGE:  return BTLMSG_RESULT_MIND_CHARGE;
        case SKILL_FOUL_BREATH:
        case SKILL_STAGNANT_AIR:  return BTLMSG_RESULT_STAGNANT_AIR;
        case SKILL_INFINITY: return BTLMSG_RESULT_INFINITY;
        case SKILL_VALHALLA: return BTLMSG_RESULT_VALHALLA;
        case SKILL_CADENZA: return BTLMSG_RESULT_CADENZA;
        case SKILL_FIRE_BREAK:  return BTLMSG_RESULT_FIRE_BREAK;
        case SKILL_ICE_BREAK:  return BTLMSG_RESULT_ICE_BREAK;
        case SKILL_WIND_BREAK:  return BTLMSG_RESULT_WIND_BREAK;
        case SKILL_ELEC_BREAK:  return BTLMSG_RESULT_ELEC_BREAK;
        case SKILL_SUMMER_DREAM: return BTLMSG_RESULT_SUMMER_DREAM;
        case SKILL_SUMMER_DREAM_101: return BTLMSG_RESULT_SUMMER_DREAM_101;
        case SKILL_SUMMER_DREAM_102: return BTLMSG_RESULT_SUMMER_DREAM_102;
        case SKILL_SUMMER_DREAM_103: return BTLMSG_RESULT_SUMMER_DREAM_103;
        case SKILL_SUMMER_DREAM_104: return BTLMSG_RESULT_SUMMER_DREAM_104;
        case SKILL_SUMMER_DREAM_105: return BTLMSG_RESULT_SUMMER_DREAM_105;
        case SKILL_SUMMER_DREAM_106: return BTLMSG_RESULT_SUMMER_DREAM_106;
        case SKILL_SUMMER_DREAM_107: return BTLMSG_RESULT_SUMMER_DREAM_107;
        case SKILL_SUMMER_DREAM_108: return BTLMSG_RESULT_SUMMER_DREAM_108;
        case SKILL_SUMMER_DREAM_109: return BTLMSG_RESULT_SUMMER_DREAM_109;
        case SKILL_SUMMER_DREAM_10A: return BTLMSG_RESULT_SUMMER_DREAM_10A;
        case SKILL_SUMMER_DREAM_10B: return BTLMSG_RESULT_SUMMER_DREAM_10B;
        case SKILL_SUMMER_DREAM_10C: return BTLMSG_RESULT_SUMMER_DREAM_10C;
        case SKILL_SUMMER_DREAM_10D: return BTLMSG_RESULT_SUMMER_DREAM_10D;
        case SKILL_SUMMER_DREAM_10E: return BTLMSG_RESULT_SUMMER_DREAM_10E;
        case SKILL_RAKTAPAKSHA: return BTLMSG_RESULT_RAKTAPAKSHA;
        case SKILL_TRICKSTER_122: return BTLMSG_RESULT_TRICKSTER_122;
        case SKILL_ARMED_AND_READY: return BTLMSG_RESULT_ARMED_AND_READY;
        case SKILL_PARADIGM_SHIFT: return BTLMSG_RESULT_PARADIGM_SHIFT;
        case SKILL_MOONLESS_GOWN:
        case SKILL_MOONLESS_GOWN_067:  return BTLMSG_RESULT_MOONLESS_GOWN_067;
        case SKILL_ORACLE_147: return BTLMSG_RESULT_ORACLE_147;
        case SKILL_ORACLE_148: return BTLMSG_RESULT_ORACLE_148;
        case SKILL_ORACLE_149: return BTLMSG_RESULT_ORACLE_149;
        case SKILL_ORACLE_14A: return BTLMSG_RESULT_ORACLE_14A;
        case SKILL_ORACLE_14B: return BTLMSG_RESULT_ORACLE_14B;
        default:    return 0;
    }
}

// FUN_002D5B50
s32 btlSkillGetOracleSoundRecordEventId(s32 command)
{
    s32 result;
    switch (command)
    {
    case SKILL_ORACLE_147:
    case SKILL_ORACLE_148:
    case SKILL_ORACLE_149:
    case SKILL_ORACLE_14A:
        result = BTLSOUND_EVENT_ORACLE_A;
        break;
    case SKILL_ORACLE_14B:
        result = BTLSOUND_EVENT_ORACLE_B;
        break;
    default:
        result = -1;
        break;
    }
    return result;
}

// FUN_002d5bc0
s32 btlSkillPickRandomOracle(void)
{
    return (s32)datCalcRand(5) + 0x147;
}

// FUN_002d5bf0
u32 btlTargetIsAnswerLeader(BtlUnit* unit)
{
    if (datGetScenarioMode() == 0)
    {
        return 0;
    }
    if (unit->datUnit == NULL)
    {
        return 0;
    }
    if (unit->datUnit->id != 1)
    {
        return 0;
    }
    return unit->genus == UNIT_GENUS_PC;
}

// FUN_002d5c70
u32 btlTargetIsAnswerMetis(BtlUnit* unit)
{
    if (datGetScenarioMode() == 0)
    {
        return 0;
    }
    if (unit->datUnit == NULL)
    {
        return 0;
    }
    if (unit->datUnit->id != PC_SHINJIRO_OR_METIS)
    {
        return 0;
    }
    return unit->genus == UNIT_GENUS_PC;
}

/* True for a party unit (party ids 2 and 4) that wears ARMOR_HIGH_CUT_ARMOR. */
// FUN_002D5CF0
u32 btlTargetIsHighCutArmorWearer(BtlUnit* unit)
{
    s16 equipmentIdx;
    u16 equipmentType;
    s16 equipmentId;
    if (unit->genus != UNIT_GENUS_PC)
    {
        return 0;
    }
    if (unit->datUnit == NULL)
    {
        return 0;
    }
    equipmentType = unit->datUnit->id;
    switch (equipmentType)
    {
        case 2:
        case 4:
            equipmentIdx = datGetEquipmentIdx((s16)equipmentType, EQUIPMENT_TYPE_ARMOR);
            equipmentId = datGetEquipmentId((s16)unit->datUnit->id, equipmentIdx);
            if (equipmentId == ARMOR_HIGH_CUT_ARMOR)
            {
                return 1;
            }
            break;
        default:
            break;
    }
    return 0;
}

/* 0x1c bytes. The view of the BtlAction fields from resultCount (0xC8) that btlTargetClearWork gets (&action->resultCount): messageCode at 0x14
 * is BtlAction.messageId. btlTargetResultReset clears BtlTargetResult-shaped blocks (the same 0x1c bytes) and uses that type. */
typedef struct BtlActionResolution
{
    u8 resultCount;     // 0x00
    u8 unk_01;
    u8 unk_02;
    u8 pad_03;
    u16 unk_04;
    u16 unk_06;
    u32 unk_08;
    s32 unk_0c;
    u32 unk_10;
    u16 messageCode;    // 0x14
    u8 unk_16[3];       // 0x16
    s8 unk_19;          // 0x19. -1 after the clear
    u8 unk_1a[2];       // 0x1a
} BtlActionResolution;
typedef char BtlActionResolution_size_must_be_0x1c[sizeof(BtlActionResolution) == 0x1c ? 1 : -1];

// FUN_002d5dc0
void btlTargetResultReset(BtlTargetResult* record)
{
    memset(record, 0, sizeof(*record));
    record->damageType = -1;
}

// FUN_002D5E00
void btlTargetClearWork(void* work)
{
    BtlActionResolution* record = work;

    record->messageCode = 0;
}

#pragma opt_loop_invariants on
/* True when any result of any target of the action carries the stumble flag (BtlTargetResult.flags bit 4: the
 * attacker stumbles after missing). */
// FUN_002d5e10
u32 btlActionAnyTargetResultHasStumble(BtlAction* action)
{
    BtlAction* target;
    s32 targetCount;
    s32 resultCount;
    s32 targetIndex;
    s32 resultIndex;
    targetIndex = 0;
    targetCount = action->target.targetedCount;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        target = action->target.targetedActions[(u16)targetIndex];
        resultIndex = 0;
        resultCount = target->resultCount;
        for (; (u16)resultIndex < resultCount;
             resultIndex = (u16)(resultIndex + 1))
        {
            BtlTargetResult* result = &target->results[(u32)resultIndex & 0xffff];
            if ((result->flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES) != 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetResultHasDownStatus (MATCH nd0 -> MISMATCH nd66) - measured W161. */
#pragma opt_loop_invariants on
/* True when any result of any target of the action carries the DOWN status bit (0x100000). */
// FUN_002d5eb0
u32 btlActionAnyTargetResultHasDownStatus(BtlAction* action)
{
    BtlAction* target;
    s32 targetCount;
    s32 resultCount;
    u32 statusMask;
    s32 targetIndex;
    s32 resultIndex;
    targetIndex = 0;
    targetCount = action->target.targetedCount;
    statusMask = 0x100000;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        target = action->target.targetedActions[(u16)targetIndex];
        resultIndex = 0;
        resultCount = target->resultCount;
        for (; (u16)resultIndex < resultCount;
             resultIndex = (u16)(resultIndex + 1))
        {
            BtlTargetResult* result = &target->results[(u32)resultIndex & 0xffff];
            if ((result->statusFlags & statusMask) != 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetRepelled (MATCH nd0 -> MISMATCH nd1) - measured W161. */
#pragma opt_loop_invariants on
// FUN_002d5f50
u32 btlActionAnyTargetRepelled(BtlAction* action)
{
    s32 targetIndex = 0;
    s32 targetCount = action->target.targetedCount;
    while ((u16)targetIndex < targetCount)
    {
        BtlAction* target = action->target.targetedActions[(u16)targetIndex];
        if (target->repelled != 0)
        {
            return 1;
        }
        targetIndex = (u16)(targetIndex + 1);
    }
    return 0;
}

#pragma opt_loop_invariants off

/* Removing this loses btlActionHealsOtherSameSide (MATCH nd0 -> MISMATCH nd156) - measured W161. */
#pragma opt_loop_invariants on
/* False if any other target has another genus; true when a target result heals (hpDelta > 0) or removes a status;
 * used for the hero's heal voice lines. */
// FUN_002D5FB0
s32 btlActionHealsOtherSameSide(BtlAction* action)
{
    BtlAction* target;
    s32 resultCount;
    s32 resultIndex;
    s32 result = false;
    s32 targetIndex = 0;
    s32 targetCount = action->target.targetedCount;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        target = action->target.targetedActions[(u16)targetIndex];
        if (target != action)
        {
            if (action->unit->genus != target->unit->genus)
            {
                return 0;
            }
            if (result == 0)
            {
                resultIndex = 0;
                resultCount = target->resultCount;
                for (; (u16)resultIndex < resultCount;
                     resultIndex = (u16)(resultIndex + 1))
                {
                    if (target->results[(u16)resultIndex].hpDelta > 0)
                    {
                        result = true;
                    }
                    if (target->results[(u16)resultIndex].otherStatusFlags != 0)
                    {
                        result = true;
                    }
                }
            }
        }
    }
    return result;
}

#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetRevived (MATCH nd0 -> MISMATCH nd66) - measured W161. */
#pragma opt_loop_invariants on
/* Does any target result of the action carry the DEAD bit (0x80000) in its other-status flags, i.e. does the action
 * revive a target. */
// FUN_002d6090
u32 btlActionAnyTargetRevived(BtlAction* action)
{
    BtlAction* target;
    s32 targetCount;
    s32 resultCount;
    u32 statusMask;
    s32 targetIndex;
    s32 resultIndex;
    targetIndex = 0;
    targetCount = action->target.targetedCount;
    statusMask = 0x80000;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        target = action->target.targetedActions[(u16)targetIndex];
        resultIndex = 0;
        resultCount = target->resultCount;
        for (; (u16)resultIndex < resultCount;
             resultIndex = (u16)(resultIndex + 1))
        {
            BtlTargetResult* result = &target->results[(u32)resultIndex & 0xffff];
            if ((result->otherStatusFlags & statusMask) != 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

#pragma opt_loop_invariants off

/* Removing this loses btlActionDamagesUnblocked (MATCH nd0 -> MISMATCH nd159) - measured W161. */
#pragma opt_loop_invariants on
/* Does the action damage a target without any repel, nullify or absorb among its targets. */
// FUN_002d6130
s32 btlActionDamagesUnblocked(BtlAction* action)
{
    BtlAction* target;
    s32 resultCount;
    s32 resultIndex;
    s32 result = 0;
    s32 targetIndex = 0;
    s32 targetCount = action->target.targetedCount;
    s32 one = 1;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        target = action->target.targetedActions[(u16)targetIndex];
        if (target->repelled != 0)
        {
            return 0;
        }
        if ((target->hitOutcome & (BTL_HIT_OUTCOME_NULL | BTL_HIT_OUTCOME_ABSORB)) != 0)
        {
            return 0;
        }
        if (result == 0)
        {
            resultCount = target->resultCount;
            resultIndex = 0;
            for (; (u16)resultIndex < resultCount;
                 resultIndex = (u16)(resultIndex + 1))
            {
                BtlTargetResult* resultData =
                    &target->results[(u32)resultIndex & 0xffff];
                if (resultData->hpDelta < 0)
                {
                    result = one;
                    break;
                }
            }
        }
    }
    return result;
}

#pragma opt_loop_invariants off

// FUN_002D6210
u32 btlActionAnyTargetNullifiedAbsorbedOrRepelled(BtlAction* action)
{
    BtlAction* target;
    s32 targetCount;
    s32 targetIndex;
    targetIndex = 0;
    targetCount = action->target.targetedCount;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        BtlAction** slot = &action->target.targetedActions[(u16)targetIndex]; /* element address as a value: base-first addu, matching-levers E.5 */
        target = *slot;
        if (target->repelled != 0)
        {
            return 1;
        }
        if ((target->hitOutcome & (BTL_HIT_OUTCOME_NULL | BTL_HIT_OUTCOME_ABSORB)) != 0)
        {
            return 1;
        }
    }
    return 0;
}

// FUN_002d6290
u32 btlActionHasNoTargetClass(BtlAction* action)
{
    s16 specificId = action->target.specificId;
    return btlTargetSelectionCollectForSkill(action, NULL, specificId, 0) == 0;
}

// FUN_002D62D0
u32 btlActionTargetsMultipleOwnSide(BtlAction* action)
{
    s32 genus = action->unit->genus;
    s32 targetCount = action->target.targetedCount;
    s32 targetIndex;
    if (targetCount < 2)
    {
        return 0;
    }
    targetIndex = 0;
    genus = (u8)genus;
    for (; (u16)targetIndex < targetCount;
         targetIndex = (u16)(targetIndex + 1))
    {
        BtlAction** slot = &action->target.targetedActions[(u16)targetIndex]; /* element address as a value: base-first addu, matching-levers E.5 */
        BtlAction* target = *slot;
        if ((target->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && target->unit->genus != genus)
        {
            return 0;
        }
    }
    return 1;
}

/* Removing this loses btlActionAnyTargetResultHasStumble (MATCH nd0 -> MISMATCH nd1) - measured W161. */
// FUN_002d6370
u32 btlSkillIsPhysical(s16 skillId)
{
    s32 id = skillId;
    return gBtlSkillTable[id].damageClass == BTL_SKILL_DAMAGE_PHYSICAL;
}
// FUN_002d63b0
u32 btlCommandIsMovement(BtlUnit* unit, s16 commandId, s32 third)
{
    s32 id = (s32)commandId;
    u8 commandType;
    s32 result;

    commandType = gBtlSkillTable[id].damageClass;
    if (commandType != 1)
    {
        result = 0;
    }
    else
    {
        result = 1;
        if (third == 0 ||
            ((gBtlCharRecords[unit->charId].flags & 0x10) != 0) ||
            ((gBtlCommandRecords[id].flags & BTL_COMMAND_FLAG_PAIRED_PLACEMENT_2) == 0))
        {
            result = 0;
        }
    }
    return result;
}
/* Chooses the hit-reaction animation id for one result: 8 when the status flags down the target (0x100000), 2 for
 * damage or status 0x80000, 10 when the other-status flags down it, -2 for other status changes, -1 otherwise; then
 * overridden by the hit outcome (2 or 4: 0x16 or -4 by unit flag 0x80), the result's stumble flag (bit 4: 0x16 or
 * -3), the fifth argument (0x12 or 2 by unit flag 0x20) and the revive-while-dead case (0x13). hitKind is not read. */
// FUN_002d6460
s32 btlTargetGetHitReactionAnimId(BtlAction* action, BtlTargetResult* hit, u16 outcome,
                 u16 hitKind, s32 fifth)
{
    s32 result = -1;
    u32 flags = hit->statusFlags;
    u32 mode;

    if (flags != 0 || (hit->baseValue & 0x3c02aaU) != 0)
    {
        result = -2;
    }

    if ((flags & 0x100000U) != 0)
    {
        result = 8;
    }
    else if (hit->hpDelta < 0 || (flags & 0x80000U) != 0)
    {
        result = 2;
    }
    else if ((hit->otherStatusFlags & 0x100000U) != 0)
    {
        result = 10;
    }
    mode = outcome & 0xffff;

    switch (mode)
    {
    case 4:
    case 2:
        result = (s8)((action->unit->flags3 & (u32)BTLUNIT_FLAG3_USE_REACTION_22) != 0 ? 0x16 : -4);
        break;
    default:
        break;
    }
    if ((hit->flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES) != 0)
    {
        result = (s8)((action->unit->flags3 & (u32)BTLUNIT_FLAG3_USE_REACTION_22) != 0 ? 0x16 : -3);
    }
    if (fifth != 0)
    {
        result = (s8)((action->unit->flags3 & BTLUNIT_FLAG3_DEAD_POSE) != 0 ? 0x12 : 2);
    }
    if (((hit->otherStatusFlags & 0x80000U) != 0) &&
        datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DEAD) != 0 &&
        (action->unit->flags3 & (u32)BTLUNIT_FLAG3_USE_REVIVE_ANIM_19) != 0)
    {
        result = 0x13;
    }
    return result;
}
/* Unprototyped here: retail's call at 002d7510 sets a second argument register that btlSkillGetUnusableMessageId never reads; btlAction.c calls it with one.
 * The extra register is not a second selector. */
extern u32 btlSkillGetUnusableMessageId();

/* measured: btlTargetCalcActionResults opt_loop_invariants on 221 -> 0 (retail hoists flags | 2 and the scaled skill index out of the target loop and
 * three invariants out of the hit loop); opt_lifetimes on 216 -> 0 (the target loop reuses the search loop's index and the two deltas
 * are rescaled in place: retail homes those three below the hoisted temporaries, the slots of second live ranges). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Save the incoming skill ID. Only a rolled replacement changes specificId and invokes PickAi here. After the
 * usability checks, move the first self target to the end of a multi-target list. Weapons start with one row
 * and a strike class selecting the HP rate; other skills roll the row count with class one. Repel and certain
 * outcomes force both to one without recalculating the rate. A lethal hit can shorten the stored count. */
// FUN_002d6620
void btlTargetCalcActionResults(BtlAction* action)
{
    BtlAction* recipientAction;
    DatUnit* targetUnit;
    u32 statusFlags;
    s32 totalDamage;
    u32 baseValue;
    u16 successCount;
    s16 passiveTrigger;
    u8 hitIndex;
    u8 hitCount;
    u8 hitClass;
    u8 resultFlags;
    s32 knockedDown;
    s32 stumbles;
    s32 hpDelta;
    s32 spDelta;
    u32 otherStatusFlags;
    u32 flags;
    DatUnit* user;
    u32 dead;
    DatUnit* recipient;
    BtlAction* target;
    s32 replacementSkillId;
    u16 hitKind;
    u8 weaponType;
    u16 message;
    u16 skillId;
    u16 outcome;
    s32 isAllOut;
    s8 element;
    u16 index;
    s16 text;
    f32 rate;
    f32 spRate;

    passiveTrigger = 0;
    flags = 0;
    skillId = action->target.specificId;
    action->target.originalSpecificId = skillId;
    replacementSkillId = btlSkillRollRandomVariant(skillId);
    if (replacementSkillId != -1)
    {
        skillId = replacementSkillId;
        action->target.specificId = replacementSkillId;
        btlAICommandPickAi(action, 0);
    }
    if (action->target.commandId == BTL_COMMAND_ITEM)
    {
        flags |= BTL_HIT_CALC_ITEM;
    }
    isAllOut = gBtlSkillTable[skillId].effectKind == BTL_SKILL_EFFECT_ALL_OUT;
    user = action->unit->datUnit;
    user->passiveTrigger = 0;
    if (action->target.commandId == BTL_COMMAND_ITEM && action->target.itemId > 0)
    {
        flags |= BTL_HIT_CALC_ITEM;
    }
    element = datCalcGetSkillAttribute(user, skillId);
    action->resultCount = 0;
    action->hitOutcome = 0;
    action->targetSurvived = 0;
    action->repelled = 0;
    action->resultFlags = 0;
    action->hitClass = 0;
    action->unusableReason = 0;
    action->messageId = 0;
    action->voiceEventId = -1;
    if (!(flags & BTL_HIT_CALC_ITEM) && datCalcIsWeaponSkill(skillId) == 0)
    {
        /* Cost failures 1/2 map to banners by genus. The DIZZY override is EC-only here;
         * unusableReason is a stop flag, not the banner index. */
        switch (datCalcGetSkillUsability(user, skillId))
        {
        case 1:
            action->unusableReason = 1;
            action->messageId = action->unit->genus == UNIT_GENUS_PC ? BTLMSG_LOW_HP_PC : BTLMSG_LOW_HP_EC;
            break;
        case 2:
            action->unusableReason = 1;
            action->messageId = action->unit->genus == UNIT_GENUS_PC ? BTLMSG_LOW_SP_PC : BTLMSG_LOW_SP_EC;
            break;
        }
        if (action->unit->genus == UNIT_GENUS_EC && datCalcChkBadStatus(user, UNIT_BADSTATUS_DIZZY) != 0)
        {
            action->unusableReason = 1;
            action->messageId = action->unit->genus == UNIT_GENUS_PC ? BTLMSG_PANIC_ERROR_PC : BTLMSG_PANIC_ERROR_EC;
        }
    }
    if (action->unusableReason == 1)
    {
        action->resultFlags = 0;
        return;
    }
    if (action->target.targetedCount > 1)
    {
        index = 0;
        while (index < action->target.targetedCount)
        {
            if (action->target.targetedActions[index] == action)
            {
                break;
            }
            index++;
        }
        if (index != action->target.targetedCount)
        {
            for (; index < action->target.targetedCount - 1; index++)
            {
                action->target.targetedActions[index] = action->target.targetedActions[index + 1];
            }
            action->target.targetedActions[index] = action;
        }
    }
    resultFlags = 0;
    successCount = 0;
    for (index = 0; index < action->target.targetedCount; index++)
    {
        target = action->target.targetedActions[index];
        recipientAction = target;
        targetUnit = target->unit->datUnit;
        totalDamage = 0;
        rate = 1.0f;
        spRate = 1.0f;
        targetUnit->passiveTrigger = 0;
        target->resultCount = 0;
        target->hitOutcome = 0;
        target->targetSurvived = 0;
        target->repelled = 0;
        target->resultFlags = 0;
        target->hitClass = 0;
        target->unusableReason = 0;
        target->messageId = 0;
        target->voiceEventId = -1;
        outcome = datCalcRollHitOutcome(user, targetUnit, skillId, flags);
        if (outcome == BTL_HIT_OUTCOME_REPEL)
        {
            recipientAction = action;
            recipient = user;
            outcome = datCalcRollHitOutcome(user, user, skillId, flags | BTL_HIT_CALC_REPELLED);
            switch (outcome)
            {
            case BTL_HIT_OUTCOME_REPEL:
                outcome = BTL_HIT_OUTCOME_NULL;
                break;
            case 2:
            case BTL_HIT_OUTCOME_MISS:
                outcome = BTL_HIT_OUTCOME_HIT;
                break;
            }
            target->repelled = 1;
        }
        else
        {
            recipient = targetUnit;
        }
        if (target->repelled == 0)
        {
            hitKind = datCalcRollHitKind(user, recipient, skillId, outcome, flags);
        }
        else if (datCalcGetBuffLevel(targetUnit, DAT_BUFF_MOONLESS_GOWN) > 0)
        {
            hitKind = BTL_HIT_KIND_REPEL;
        }
        else
        {
            hitKind = BTL_HIT_KIND_PLAIN;
        }
        if (datCalcIsWeaponSkill(skillId) != 0)
        {
            hitCount = 1;
            weaponType = datCalcGetHeldWeaponType(action->unit->datUnit);
            hitClass = datCalcGetWeaponHitCountForKind(user, hitKind);
            rate = (f32)gBtlWeaponTable->hitRates[weaponType][hitClass - 1] / 100.0f;
        }
        else
        {
            hitCount = datCalcRollHitCount(user, skillId, hitKind);
            hitClass = 1;
        }
        if (target->repelled != 0)
        {
            hitCount = 1;
            hitClass = hitCount;
        }
        else
        {
            switch (outcome)
            {
            case BTL_HIT_OUTCOME_REPEL:
            case BTL_HIT_OUTCOME_ABSORB:
            case 2:
            case BTL_HIT_OUTCOME_MISS:
            case BTL_HIT_OUTCOME_NULL:
                hitCount = 1;
                hitClass = hitCount;
                break;
            }
        }
        if (target->repelled == 0)
        {
            knockedDown = datCalcCheckKnockDown(user, recipient, skillId, outcome, hitKind, flags);
            stumbles = datCalcRollStumbleOnMiss(user, targetUnit, skillId, outcome, hitKind, flags);
            if (knockedDown != 1 && stumbles != 1)
            {
                knockedDown = btlBossOverrideHitResult(action, target, skillId, outcome, hitKind, flags);
            }
        }
        else
        {
            knockedDown = 0;
            stumbles = 0;
        }
        statusFlags = datCalcRollInflictedBadStatus(skillId, user, recipient, outcome, hitKind, flags);
        otherStatusFlags = datCalcRollCureBadStatus(skillId, user, recipient, outcome, hitKind, flags);
        if (gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_INFLICT && (gBtlSkillTable[skillId].badStatusMask & UNIT_BADSTATUS_DEAD) != 0 &&
            (statusFlags & UNIT_BADSTATUS_DEAD) == 0)
        {
            knockedDown = 0;
        }
        /* Strip Freeze and Shock on reflection or matching enemy bits. The subsequent DEAD test is exact
         * equality. */
        if (target->repelled != 0 || (user->flags & UNIT_FLAG_ENEMY) == (recipient->flags & UNIT_FLAG_ENEMY))
        {
            statusFlags &= ~(UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK);
        }
        if (statusFlags == UNIT_BADSTATUS_DEAD)
        {
            target->targetSurvived = 1;
        }
        if (outcome == BTL_HIT_OUTCOME_HIT && target->repelled == 0 && (u16)btlSkillGetUnusableReasonSelfBuffed(target, skillId, flags) == 0)
        {
            baseValue = gBtlSkillTable[skillId].buffMask;
        }
        else
        {
            baseValue = 0;
        }
        target->hitOutcome = outcome;
        target->hitKind = hitKind;
        if (target->repelled == 1 || (outcome & (BTL_HIT_OUTCOME_NULL | BTL_HIT_OUTCOME_ABSORB)) != 0)
        {
            btlAnalyzeMarkElementKnown(action, target, skillId);
        }
        for (hitIndex = 0; hitIndex < hitCount; hitIndex++)
        {
            target->results[hitIndex].flags = 0;
            target->results[hitIndex].drainHp = 0;
            target->results[hitIndex].drainSp = 0;
            hpDelta = datCalcCalcDamage(skillId, user, recipient, 1, outcome, hitKind, flags, DAT_DAMAGE_CHANNEL_HP);
            spDelta = datCalcCalcDamage(skillId, user, recipient, 1, outcome, hitKind, flags, DAT_DAMAGE_CHANNEL_SP);
            hpDelta = (s32)((f32)hpDelta * rate);
            spDelta = (s32)((f32)spDelta * spRate);
            target->results[hitIndex].statusFlags = statusFlags;
            target->results[hitIndex].otherStatusFlags = otherStatusFlags;
            switch (gBtlSkillTable[skillId].effectKind)
            {
            case BTL_SKILL_EFFECT_DRAIN_FORMULA:
            case BTL_SKILL_EFFECT_DRAIN_FIXED:
                target->results[hitIndex].drainHp = abs(hpDelta);
                break;
            }
            switch (gBtlSkillTable[skillId].spEffectKind)
            {
            case BTL_SKILL_EFFECT_DRAIN_FORMULA:
            case BTL_SKILL_EFFECT_DRAIN_FIXED:
                target->results[hitIndex].drainSp = abs(spDelta);
                break;
            }
            target->results[hitIndex].baseValue = baseValue;
            target->results[hitIndex].damageType = element;
            target->results[hitIndex].hpDelta = hpDelta;
            target->results[hitIndex].spDelta = spDelta;
            totalDamage += hpDelta;
            switch (gBtlSkillTable[skillId].specialRule)
            {
            case BTL_SKILL_RULE_TRAFURI:
                target->results[hitIndex].flags |= BTL_RESULT_FLAG_TRAFURI;
                break;
            case BTL_SKILL_RULE_GIGA_SPARK:
                target->results[hitIndex].flags |= BTL_RESULT_FLAG_GIGA_SPARK;
                break;
            }
            switch (skillId)
            {
            case SKILL_PRIMAL_DARKNESS:
            case SKILL_PRIMAL_DARKNESS_127:
            case SKILL_PRIMAL_DARKNESS_128:
                target->results[hitIndex].flags |= BTL_RESULT_FLAG_PRIMAL_DARKNESS;
                break;
            case SKILL_DARK_EMBRACE:
                target->results[hitIndex].flags |= BTL_RESULT_FLAG_DARK_EMBRACE;
                break;
            }
            if ((gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_NO_HP_CHECK) != 0)
            {
                target->results[hitIndex].flags |= BTL_RESULT_FLAG_NO_HP_CHECK_SKILL;
            }
            if (isAllOut)
            {
                target->results[hitIndex].flags |= BTL_RESULT_FLAG_ALL_OUT;
            }
            dead = datCalcIsDead(recipient, totalDamage) ||
                   ((statusFlags & UNIT_BADSTATUS_DEAD) && !(otherStatusFlags & UNIT_BADSTATUS_DEAD));
            if (hitIndex + 1 == hitCount || dead)
            {
                if (knockedDown != 0)
                {
                    target->results[hitIndex].statusFlags |= UNIT_BADSTATUS_DOWN;
                }
                else if (((totalDamage < 0 || outcome == BTL_HIT_OUTCOME_NULL || outcome == BTL_HIT_OUTCOME_ABSORB) &&
                          datCalcChkBadStatus(recipient, UNIT_BADSTATUS_DOWN) != 0) ||
                         (target->repelled == 1 && datCalcChkBadStatus(targetUnit, UNIT_BADSTATUS_DOWN) != 0))
                {
                    target->results[hitIndex].flags |= BTL_RESULT_FLAG_CLEAR_DOWN;
                    if (target->repelled == 1 || outcome == BTL_HIT_OUTCOME_NULL || outcome == BTL_HIT_OUTCOME_ABSORB)
                    {
                        target->results[hitIndex].flags |= BTL_RESULT_FLAG_ANIMATE_CLEAR_DOWN;
                    }
                }
                if (stumbles != 0)
                {
                    target->results[hitIndex].flags |= BTL_RESULT_FLAG_ATTACKER_STUMBLES;
                }
                /* Action summary mask 0x02 marks a non-HIT, repel or stumble == 1. Otherwise count a
                 * knockdown toward successCount. */
                if (outcome != BTL_HIT_OUTCOME_HIT || target->repelled == 1 || stumbles == 1)
                {
                    resultFlags |= 2;
                }
                else if (knockedDown != 0)
                {
                    successCount++;
                }
            }
            /* Even on repel, results stay on the selected target; the death test is for the recipient.
             * A nonnegative guard return (including zero) goes to target->skillId and sets ENDURE. A negative
             * return sets targetSurvived. Either way this is the last hit in the list. */
            if (dead)
            {
                text = datCalcRollInstantKillGuard(recipientAction->unit->datUnit, skillId);
                if (text >= 0)
                {
                    target->skillId = text;
                    target->results[hitIndex].flags |= BTL_RESULT_FLAG_ENDURE;
                    target->results[hitIndex].reactionAnimId = btlTargetGetHitReactionAnimId(recipientAction, &target->results[hitIndex], outcome, hitKind, 0);
                }
                else
                {
                    target->results[hitIndex].reactionAnimId = btlTargetGetHitReactionAnimId(recipientAction, &target->results[hitIndex], outcome, hitKind, 1);
                    target->targetSurvived = 1;
                    if (action == recipientAction)
                    {
                        target->results[hitIndex].drainHp = 0;
                    }
                }
                hitCount = hitIndex + 1;
                break;
            }
            target->results[hitIndex].reactionAnimId = btlTargetGetHitReactionAnimId(recipientAction, &target->results[hitIndex], outcome, hitKind, 0);
        }
        if (user->passiveTrigger != 0)
        {
            passiveTrigger = user->passiveTrigger;
        }
        else if (targetUnit->passiveTrigger != 0)
        {
            passiveTrigger = targetUnit->passiveTrigger;
        }
        text = btlSkillGetResultMessageId(skillId);
        if (text != 0)
        {
            target->messageId = text;
        }
        else if (passiveTrigger != 0)
        {
            target->messageId = passiveTrigger;
        }
        target->resultCount = hitCount;
        target->hitClass = hitClass;
    }
    /* Set action summary mask 0x01 when counted knockdowns equal the target count. */
    if (action->target.targetedCount == successCount)
    {
        resultFlags |= 1;
    }
    if (action->voiceEventId == -1)
    {
        action->voiceEventId = btlSkillGetOracleSoundRecordEventId(skillId);
    }
    message = btlSkillGetUnusableReasonTargetsBuffed(action, skillId, flags);
    if (message != 0 && action->unusableReason != 1)
    {
        action->messageId = btlSkillGetUnusableMessageId(message, action->unusableReason);
    }
    action->resultFlags = resultFlags;
}
#pragma pop
/* W415: swapped mutually exclusive low-HP branch layout; final call census matches retail (nd 374 -> 373, object 1100/1104). */
/* Retail initializes the target-loop result state before dispatch.
 * Keep these aggregate values live across each target's slot loop.
 * The original reconstruction left successfulTargets/finalFlags indeterminate.
 * Retail also selects the nonnegative HP path before the negative callback.
 * This source follows that state transition order intentionally.
 */
/* Required existing declarations/notes:
 * - gBtl is the battle-global base; gBtlSkillTable is the 0x2c-byte
 *   attack/effect table, gBtlEnemyDataTable is the 0x3e-byte character table, and
 *   gBtlWeaponTable is the weapon-type x three-column scale table.
 * - btlTargetGetHitReactionAnimId is the preceding target-slot helper.  All other raw FUN_/DAT_
 *   names above remain unnamed because no canonical public API was established.
 */

/* measured: default nd 17 -> nd 0 with opt_propagation off. */



/* Residual: retail places the second==1 result block between the case 0 block and the default block; structured control flow puts it after the switch (nd 2, branch targets only). */
/* Required symbol/type notes:
 * - The canonical TU must provide gBtl (Battle work base), gEncountTbl
 *   (the 0x1c-byte effect-flag table base), and gBtlSoundEventSelectors, an array of
 *   four-argument effect callbacks returning signed 64-bit values.
 * - Existing headers provide BtlAction/BtlTarget/BtlUnit, datCalcRand,
 *   datCalcChkBadStatus, datCalcIsDead, datGetFlag, datGetScenarioMode, and
 *   btlUnitFindFromId. If the TU keeps raw retail aliases instead, map these
 *   to FUN_002FFBC0, FUN_00300580, FUN_0030B5A0, FUN_0016F190,
 *   FUN_0017D800, and FUN_00289030 respectively.
 * - Unresolved retail helpers required by these bodies are btlTargetGetGenusMask,
 *   datCalcIsDiaOrMediaSkill, btlSoundArmRecordRequest, btlSoundStopRecord, btlGetPreloadTarget, btlSetPreloadTarget,
 *   datUnitIsGenusDefeated, btlGetEncountId, itfMesRecordCount, fclMiscSetBmdSource,
 *   fclMiscQueueRequest, fclMiscGetRecordCount, btlOrderContainsAction2, btlOrderAppendAction2,
 *   btlActionCreateWithUnit, bpRootRebuildPartyPanels, and the recursive btlSoundRequestRecord/btlActionArmTurnTimer.
 * - btlActionArmTurnTimer intentionally leaves threshold unchanged when both 0x140
 *   and 0x141 are clear, matching retail's uninitialized saved-register path;
 *   normal retail call paths select one of those flags.
 */

/* Removing this loses btlSupportClearBadStatusTurns (MATCH nd0 -> MISMATCH nd52) - measured W161. */


/* Removing this loses btlSoundReset (MATCH nd0 -> MISMATCH nd64) - measured W161. */


/* Retail formation reference recovery, retained NONMATCHING until codegen cleanup. */




/* Target forward declarations. */
// Typed alias for callers that consume the helper's full 16-bit result.
// The caller passes two 32-bit resource identifiers.



























/* W322 probe: btlFormationGetEntryRotation with opt_common_subs off improved normalized_diff 389 -> 372 (object 680/688). */












































































/* Removing this loses btlEffectListMenuCollectSkills (MATCH nd0 -> MISMATCH nd119) - measured W161. */

/* W322 probe: btlEffectListMenuHandleInput with opt_loop_invariants on improved normalized_diff 431 -> 373 (object 796/816). */










































/* W322 probe: btlTargetSelectionCollectUnits with opt_loop_invariants on improved normalized_diff 479 -> 446 (object 688/688). */

/* W322 probe: btlTargetSelectionStepWithDpad with opt_loop_invariants on improved normalized_diff 1574 -> 1570 (object 1988/2064). */





/* Removing this loses btlTargetSelectionSelectByUid (MATCH nd0 -> MISMATCH nd12) - measured W161. */
/* Removing this loses FUN_002c09f0 (MATCH nd0 -> MISMATCH nd50) - measured W161. */










/* Removing this loses FUN_002c1490 (MATCH nd0 -> MISMATCH nd44) - measured W161. */
/* Removing this loses btlCond_ENHP_O (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses FUN_002c15e0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */


/* Removing this loses FUN_002c16a0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */



/* Removing this loses FUN_002c17b0 (MATCH nd0 -> MISMATCH nd86) - measured W161. */
/* Removing this loses btlCond_ENBAD_ALL (MATCH nd0 -> MISMATCH nd153) - measured W161. */

/* Removing this loses btlCond_ENID (MATCH nd0 -> MISMATCH nd124) - measured W161. */

/* Removing this loses btlCond_ENHOJO (MATCH nd0 -> MISMATCH nd135) - measured W161. */








/* Removing this loses btlCond_ENHANSYA (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENKYUSYU (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENMUKOU (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENWEAK (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENUSEATTR (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENUSESKIL (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENGROUP (MATCH nd0 -> MISMATCH nd44) - measured W161. */





/* Removing this loses btlCond_ENHANSYA_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENKYUSYU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENMUKOU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENWEAK_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENALLHP (MATCH nd0 -> MISMATCH nd175) - measured W161. */

/* Removing this loses FUN_002c2be0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses btlCond_ENWEAK_ST_PAI (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses FUN_002c2ca0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */


/* W322 probe: btlAICommandNomalCheck with opt_loop_invariants on improved normalized_diff 178 -> 158 (object 540/544). */


/* Removing this loses FUN_002c3150 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses btlCond_ENNOMAL_ST (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses FUN_002c3210 (MATCH nd0 -> MISMATCH nd43) - measured W161. */



/* Removing this loses btlCond_ENOVERLV (MATCH nd0 -> MISMATCH nd148) - measured W161. */



/* W322 probe: btlAICommandPickAi with opt_loop_invariants on improved normalized_diff 817 -> 808 (object 1056/1136). */





































/* W322 probe: btlAICommandPickSkillClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 48 (object 484/496). */

/* W322 probe: btlAICommandPickItemClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 56 (object 492/496). */

/* W322 probe: btlAICommandPickSkillClosestToFullHeal with opt_loop_invariants on improved normalized_diff 239 -> 19 (object 460/464). */

/* W322 probe: btlAICommandPickItemClosestToFullHeal with opt_common_subs off improved normalized_diff 288 -> 210 (object 472/480). */

/* W322 probe: btlAICommandPickAttackSkill with opt_loop_invariants on improved normalized_diff 534 -> 533 (object 840/848). */




/* W322 probe: btlAICommandPickItemOfElement with opt_common_subs off improved normalized_diff 457 -> 456 (object 664/720). */

/* W322 rerun probe: btlAICommandPickTargetByInjury with opt_loop_invariants on improved normalized_diff 191 -> 125 (object 1068/1072). */



















































































/* Removing this loses FUN_002ca480 (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyMp (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyLvO (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses FUN_002ca7b0 (MATCH nd0 -> MISMATCH nd202) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHojo (MATCH nd0 -> MISMATCH nd113) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHansya (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyKyusyu (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyMukou (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyWeak (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyUseAttr (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyUseSkil (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses FUN_002cb030 (MATCH nd0 -> MISMATCH nd89) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHrec (MATCH nd0 -> MISMATCH nd89) - measured W161. */

































































/* Removing this loses FUN_002cdad0 (MATCH nd0 -> MISMATCH nd74) - measured W161. */







/* Removing this loses FUN_002cde60 (MATCH nd0 -> MISMATCH nd42) - measured W161. */


















/* Removing this loses btlAICommandScriptFindHighestLevelOppUnitId (MATCH nd0 -> MISMATCH nd263) - measured W161. */




















/* W322 probe: btlAICommandScriptFindLowestHpPcInRangeUnitId with opt_loop_invariants on improved normalized_diff 190 -> 188 (object 472/480). */










/* W419 negative: moved btlActionGetReinforcementRosterState partySlot before the other u16 locals; nd7 -> 15 at object 456/464 (rate .015351 -> .032895). */
/* W421 classification: baseline verify nd7 at 456/464 (rate 0.015351).
 * These are saved-register role differences, not a commutative swap:
 * +220 ours move $s1,$zero versus retail move $s0,$zero; +232 move
 * $a0,$s0 versus move $a0,$s1; +356 addiu $v0,$s1,1 versus addiu
 * $v0,$s0,1; +360 andi $s1,$v0,0xffff versus andi $s0,$v0,0xffff;
 * +364 andi $s0,$s1,0xffff versus andi $s1,$s0,0xffff; +368 slti
 * $v0,$s0,4 versus slti $v0,$s1,4; +396 bne $s0,$v0 versus bne
 * $s1,$v0.  Scope reorder measured nd16 at 456/464 (rate 0.035088);
 * party-first declaration measured nd15 at 456/464 (rate 0.032895);
 * unit-first variant measured nd118 at 432/464 (rate 0.273148). */
/* W422 split probes: second/first-loop while and party-index alias forms held nd7 at 456/464; first-call pointer alias nd282 at 448/464, shortened missingCount lifetime nd28 at 456/464, early party init nd305 at 456/464, dual-counter typed split nd80 at 448/464. All reverted. */
#pragma opt_loop_invariants reset

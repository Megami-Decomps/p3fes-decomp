#include "Battle/btlEffect.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "Battle/btlFormation.h"
#include "Battle/btlAction.h"
#include "Battle/btlFade.h"
#include "Battle/btlUnit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/battle.h"
#include "Battle/btlVoice.h"
#include "Battle/btlBoss.h"
#include "Script/scrTraceCode.h"
#include "Battle/btlEffectTwinTypes.h"
#include "h_pad.h"
#include "dds3Process.h"
#include "Script/scrScriptProcess.h"
#include "Battle/btlAIScript.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "Battle/btlAICommand.h"
#include "libc.h"
#include "GameIds/elementIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "GameIds/aiConditionIds.h"
#include "GameIds/aiPickIds.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "GameIds/aiActionWords.h"
#include "Battle/btlSkillData.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datBuffIds.h"
/* Old-style on purpose: the skill-slot count is the constant 8 (datCalc.c defines it with no parameter) and retail's call sites here still pass the
 * unit's DatUnit*, which a prototype rejects. */
extern u32 datCalcGetUnitSkillSlotCount();
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */












/* Retail formation reference recovery, retained NONMATCHING until codegen cleanup. */
typedef u8 bool;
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
extern void itfMesMngSetVariableText(s32 windowIndex, s32 slot, const char* text);
typedef struct FormationUpdateResult {
  u32 flags;
  s32 state;
  u16 value0;
  u16 value1;
  u16 value2;
  u16 value3;
  u32 value4;
} FormationUpdateResult;
#pragma ali08860
extern s32 gBtlAiInjuryRankWeights[];
extern BtlAction* func_0029a210(u32 id);
typedef char BtlAiWeightedCommand_size_8[sizeof(BtlAiWeightedCommand) == 8 ? 1 : -1];
extern BtlAiWeightedCommand gBtlAiDefaultCommand;
extern BtlAiRecord* gBtlAiRecords;


/* Target forward declarations. */
/* Work of the formation dispatch packet: the three arguments handed on to mdlEffectSetSelectedUnitsTriple. */
typedef struct BtlFormationDispatchWork {
    u32 first;
    u32 second;
    u32 third;
} BtlFormationDispatchWork;

extern void btlTargetSelectionCollectUnits(BtlAction *action,BtlTargetSelection *selection,u32 sideFlags,u32 filterFlags,u32 statusMask);
extern u16 btlTargetSelectionCollectForSkill(BtlAction* action, BtlTargetSelection* selection, u16 skillId, s32 swapSides);
// Typed alias for callers that consume the helper's full 16-bit result.
extern u32 btlCond_MYHP(BtlAction* action, u32 percent);
extern s32 btlAICommandNomalCheck(BtlAction* action, s16 element, s32 flag);
extern u32 btlCond_MYHOJO(BtlAction* action, u32 selector);
extern s32 btlAICommandPickSkillOfElement(u32 action, u32 target, short element, int flag);

























/* W322 probe: btlFormationGetEntryRotation with opt_common_subs off improved normalized_diff 389 -> 372 (object 680/688). */




typedef struct FormationLoadWork {
  BtlFormationState* state;
  u32 request;
  u32 source;
  u16 flags;
  u16 padding;
} FormationLoadWork;












/* W357 measured btlEffectDrawAll: opt_propagation off nd224/480B -> nd222/480B; window 480B. */
#pragma opt_propagation off
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */




#pragma opt_propagation on

#pragma push
#pragma opt_propagation off
/* Residual: the first loop is exact. In the second loop retail keeps index * 4 in a saved register across the
 * formation callback (the raw `state + offset + 0xc24` form of the original) and numbers the registers
 * the other way round (index in $s1, offset in $s0); `slot = &effectFormations[index]` re-derives it.
 * Needs a typed spelling that holds a scaled element offset. */
#pragma pop

#pragma push
#pragma opt_propagation off
// measured: opt_loop_invariants on restores base-first formation slot addresses, nd 8 -> 0.
#pragma opt_loop_invariants on
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
#pragma opt_propagation off
#pragma pop

/* BtlCore2 W419 negative: DAT_00960088 array-alias spelling was byte-identical (nd508, 784B); cached DAT_00960090/a4 absolute pointers worsened nd508->511 and grew 784->804B over the 784B window. */
/* W357 measured btlEffectDrawUnitHpGauge: opt_lifetimes on nd332/592B -> nd130/584B; window 592B. */
#pragma opt_lifetimes on
static inline f32 btlEffectAddFloatFirst(f32 left, f32 right)
{
  return left + right;
}

#pragma opt_lifetimes off
/* Removing this loses btlEffectListMenuCollectSkills (MATCH nd0 -> MISMATCH nd119) - measured W161. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
#pragma opt_lifetimes off
#pragma opt_loop_invariants off

/* W416 triage: retail offset 0x240 has a 0x10 extension pair already present at ours 0x230; layout-only, no width edit retained. */
/* W322 probe: btlEffectListMenuHandleInput with opt_loop_invariants on improved normalized_diff 431 -> 373 (object 796/816). */
#pragma opt_loop_invariants on
/* W357 measured btlEffectListMenuHandleInput: opt_lifetimes on stacked with existing opt_loop_invariants on, nd373/796B -> nd360/796B; window 816B. */
#pragma opt_lifetimes on
#pragma opt_lifetimes off
#pragma opt_loop_invariants off

/* W416 triage: retail offsets 0xD0/0xD4 and ours 0xC8/0xCC use the same 0x10 extension; s16-parameter probe nd272/object500 exceeded the 496-byte window (single-parameter nd343/object496), reverted. */
/* W357 measured btlEffectListMenuRootOnDraw: opt_propagation off nd299/492B -> nd298/492B; window 496B. */
#pragma opt_propagation off
#pragma opt_propagation on
/* W357 measured btlEffectListMenuSkillOnDraw: opt_propagation off nd415/684B -> nd402/684B; window 688B. */
#pragma opt_propagation off
#pragma opt_propagation reset

/* W416 shape probe: update.state if/else chain converted to ascending switch cases; nd550/object892 -> nd537/object900, window912. */
/* W415: inverted both mutually exclusive helper branches; each isolated inversion kept nd 230, final call census matches retail (object 588/608). */
/* BtlCore2 W419 negative: inverting either bf3f0 helper branch kept nd230 (588/608B); retain baseline. */
/* Candidate list of the target selection (P3 layout): entry pointers, then counters. */
/* NONMATCHING (nd 327): retail reaches one shared store block from two places with fewer live values (frame 0xb0, 172
 * instructions); the selected-flag form needs frame 0xc0 and 180 instructions. */
/* W322 probe: btlTargetSelectionStepWithDpad with opt_loop_invariants on improved normalized_diff 1574 -> 1570 (object 1988/2064). */
#pragma opt_loop_invariants on
/* W357 measured btlTargetSelectionStepWithDpad: opt_lifetimes on stacked with existing opt_loop_invariants on, nd1570/1988B -> nd1565/1988B; window 2064B. */
#pragma opt_lifetimes on
/* BtlCore2 W419 negative: absolute aliases for c0070 DAT_007e095{2,4,8,a} worsened nd1565->1604 and grew 1988->2028B (window2064); per-symbol probes also worsened nd1577-1588. */
#pragma opt_lifetimes off
#pragma opt_loop_invariants off

/* Removing this loses btlTargetSelectionSelectByUid (MATCH nd0 -> MISMATCH nd12) - measured W161. */
/* Removing this loses FUN_002c09f0 (MATCH nd0 -> MISMATCH nd50) - measured W161. */
#pragma opt_common_subs on

#pragma opt_loop_invariants off

/* W357 measured btlTargetSelectionChooseDefault: opt_lifetimes on nd574/824B -> nd572/824B; window 880B. */
#pragma opt_lifetimes on
#pragma opt_lifetimes off

#pragma push
/* Removing this loses FUN_002c1490 (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENHP_O (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002c15e0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop


#pragma push
/* Removing this loses FUN_002c16a0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop


#pragma push
/* Removing this loses FUN_002c17b0 (MATCH nd0 -> MISMATCH nd86) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENBAD_ALL (MATCH nd0 -> MISMATCH nd153) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENID (MATCH nd0 -> MISMATCH nd124) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENHOJO (MATCH nd0 -> MISMATCH nd135) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENHANSYA (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENKYUSYU (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENMUKOU (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENWEAK (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENUSEATTR (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENUSESKIL (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENGROUP (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENHANSYA_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENKYUSYU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENMUKOU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENWEAK_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENALLHP (MATCH nd0 -> MISMATCH nd175) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

/* measured: btlAICommandPickItemOfElement nd 411 -> 0 (retail hoists the (s16) conversions of the persona id out of the slot loop) */
#pragma push
#pragma opt_loop_invariants on
/* Choose an item of the given element for a party unit to use on the target, or -1. */
// FUN_002c6300
s32 btlAICommandPickItemOfElement(BtlAction* action, BtlAction* target, s16 category, s32 mode)
{
    BtlUnit* unit;
    u16 candidates[12];
    u16 personaId;
    u16 slot;
    u16 count;
    u16 skillId;
    u16 skillIndex;
    s32 skillCategory;
    s32 result;

    if (category == 0x10)
    {
        result = btlAICommandPickRecoveryItem(action, target, category, mode);
    }
    else
    {
        count = 0;
        unit = action->unit;
        if (unit->genus != UNIT_GENUS_PC)
        {
            result = -1;
        }
        else
        {
            personaId = unit->datUnit->id;
            if (personaId == 1 || personaId >= 11)
            {
                result = -1;
            }
            else
            {
                for (slot = 0; slot < 12; slot++)
                {
                    skillId = datGetItemSlotId(personaId, slot);
                    if (skillId > 4000 && skillId < 0x1080)
                    {
                        skillIndex = datCalcGetSkillCardSkillId(skillId);
                        if (skillIndex > 0 && skillIndex < 0x1d0)
                        {
                            skillCategory = datCalcGetSkillAttribute(unit->datUnit, skillIndex);
                            if (skillCategory == category && datGetItemSlotValue(personaId, slot) > 0)
                            {
                                result = btlAICommandNomalCheck(target, skillCategory, 1);
                                if (result != 0)
                                {
                                    candidates[count++] = skillId;
                                }
                            }
                        }
                    }
                }
                if (count > 0)
                {
                    switch (mode)
                    {
                    case 0:
                        result = btlAICommandPickItemClosestToKill(action, target, candidates, count, 0);
                        if (result < 0)
                        {
                            result = btlAICommandPickItemClosestToKill(action, target, candidates, count, 1);
                        }
                        break;
                    case 1:
                        result = btlAICommandPickItemClosestToKill(action, target, candidates, count, 1);
                        if (result < 0)
                        {
                            result = btlAICommandPickItemClosestToKill(action, target, candidates, count, 0);
                        }
                        break;
                    default:
                        result = btlAICommandPickItemClosestToKill(action, target, candidates, count, 0xffff);
                        break;
                    }
                }
                else
                {
                    result = -1;
                }
            }
        }
    }
    return result;
}
#pragma pop
#pragma opt_common_subs reset

/* W322 rerun probe: btlAICommandPickTargetByInjury with opt_loop_invariants on improved normalized_diff 191 -> 125 (object 1068/1072). */
#pragma opt_loop_invariants on
/* W357 measured btlAICommandPickTargetByInjury: opt_lifetimes on stacked with existing opt_loop_invariants on, nd125/1068B -> nd118/1068B; window 1072B. */
#pragma opt_lifetimes on
/* Choose one target from the current selection, weighted toward the most injured / afflicted units. */
// FUN_002C65D0
BtlAction *btlAICommandPickTargetByInjury(BtlAction *action)
{
    s16 scores[16];
    s16 below;
    s16 above;
    u16 maxHp;
    u16 hp;
    BtlAction *entry;
    BtlAction *swap;
    u32 status;
    u32 swapped;
    u32 index;
    u32 pick;
    u32 sum;
    u32 slot;
    s16 *score;
    s32 total;

    if (action->selection.count == 1) {
        return action->selection.entries[0];
    }
    total = 0;
    for (index = 0; index < action->selection.count; index++) {
        total = total + gBtlAiInjuryRankWeights[index];
        entry = action->selection.entries[index];
        score = scores + index;
        *score = 0;
        maxHp = datCalcGetMaxHp(entry->unit->datUnit);
        hp = datCalcGetHp(entry->unit->datUnit);
        *score = *score + (s16)(s32)(100.0f - ((f32)hp / (f32)maxHp) * 100.0f);
        status = datCalcGetBadStatusNoDown(entry->unit->datUnit);
        switch (status) {
        case UNIT_BADSTATUS_DISTRESS:
            *score = (s16)(s32)btlEffectAddFloatFirst((f32)(s32)*score, 20.0f);
            break;
        case UNIT_BADSTATUS_DIZZY:
            *score = (s16)(s32)btlEffectAddFloatFirst((f32)(s32)*score, 30.0f);
            break;
        case UNIT_BADSTATUS_FEAR:
            *score = (s16)(s32)btlEffectAddFloatFirst((f32)(s32)*score, 50.0f);
            break;
        case UNIT_BADSTATUS_RAGE:
            *score = (s16)(s32)btlEffectAddFloatFirst((f32)(s32)*score, 30.0f);
            break;
        case UNIT_BADSTATUS_FREEZE:
            *score = (s16)(s32)btlEffectAddFloatFirst((f32)(s32)*score, 20.0f);
            break;
        case UNIT_BADSTATUS_SHOCK:
            *score = (s16)(s32)btlEffectAddFloatFirst((f32)(s32)*score, 20.0f);
            break;
        }
    }
    do {
        swapped = false;
        for (index = 0; index < action->selection.count - 1; index++) {
            above = scores[index + 1];
            below = scores[index];
            if (below < above) {
                swap = action->selection.entries[index];
                action->selection.entries[index] = action->selection.entries[index + 1];
                action->selection.entries[index + 1] = swap;
                scores[index] = above;
                scores[index + 1] = below;
                swapped = true;
            }
        }
    } while (swapped);
    sum = 0;
    pick = datCalcRand(total);
    for (slot = 0; slot < action->selection.count; slot++) {
        sum = sum + gBtlAiInjuryRankWeights[slot];
        if (pick < sum) {
            return action->selection.entries[slot];
        }
    }
    return NULL;
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants off

/* Decode an AI command word (table action or script constant). WAIT_MESSAGE stores the low 12 bits then
 * falls through to WAIT. SPECIAL_ITEM picks Dia/Media (possibly 0) then falls through to SKILL. KEEP leaves
 * fields unchanged. WAIT_08 and WAIT_0B dispatch WAIT; _08 suppresses the poison transition, not the test.
 * ESCAPE_0C bypasses the nonhero PC message branch. */
// FUN_002c6a00
void btlAICommandSetCommandFromWord(BtlAction *action, BtlTarget *target, u16 command)
{
    u16 value;
    u16 dispatch;
    u32 category;

    category = command & BTLAI_ACTION_CATEGORY_MASK;
    if (category == BTLAI_ACTION_CATEGORY_SPECIAL) {
        dispatch = command;
    } else {
        dispatch = category;
    }
    switch (dispatch) {
    case BTLAI_ACTION_ATTACK:
        target->commandId = BTL_COMMAND_ATTACK;
        value = datCalcGetAttackSkillId(action->unit->datUnit);
        target->specificId = value;
        break;
    case BTLAI_ACTION_SUMMON:
        target->commandId = BTL_COMMAND_SUMMON;
        target->specificId = SKILL_SUMMON_155;
        target->summonIds[0] = command & ~BTLAI_ACTION_CATEGORY_MASK;
        break;
    case BTLAI_ACTION_WAIT_MESSAGE:
        action->messageId = command & ~BTLAI_ACTION_CATEGORY_MASK;
    case BTLAI_ACTION_WAIT:
        target->commandId = BTL_COMMAND_WAIT;
        break;
    case BTLAI_ACTION_WAIT_08:
        target->commandId = BTL_COMMAND_WAIT_08;
        break;
    case BTLAI_ACTION_KEEP:
        break;
    case BTLAI_ACTION_WAIT_0B:
        target->commandId = BTL_COMMAND_WAIT_0B;
        break;
    case BTLAI_ACTION_ESCAPE:
        target->commandId = BTL_COMMAND_ESCAPE;
        break;
    case BTLAI_ACTION_ESCAPE_0C:
        target->commandId = BTL_COMMAND_ESCAPE_0C;
        break;
    case BTLAI_ACTION_SPECIAL_ITEM:
        command = datCalcPickRandomDiaOrMediaSkill(action->unit->datUnit);
    default:
        target->commandId = BTL_COMMAND_SKILL;
        target->specificId = command;
        break;
    }
}


/* Evaluate two rows of three conditions and return the first eligible action selector. */
// FUN_002C6BA0
u16 btlAICommandPickTableAction(BtlAction* action)
{
  BtlAiRecord* base;
  BtlAiConditionRow* row;
  s32 rowIndex;
  s32 conditionIndex;
  u32 packedCondition;
  u32 conditionKind;
  u32 conditionValue;
  s32 conditionResult;
  u32 conditionResults[3];

  base = &gBtlAiRecords[action->unit->charId];
  rowIndex = 0;
  while ((u16)rowIndex < 2) {
    row = &base->conditionRows[rowIndex & 0xFFFF];
    conditionIndex = 0;
    while ((u16)conditionIndex < 3) {
      packedCondition = (s32)row->conditions[conditionIndex & 0xFFFF];
      conditionKind = (packedCondition & 0xFF000000) >> 24;
      conditionValue = packedCondition & 0xFFFFFF;
      if (conditionKind == 0)
        conditionResult = 0;
      else
        conditionResult = gBtlAiConditionTable[conditionKind].test(action, conditionValue);
      conditionResults[conditionIndex & 0xFFFF] = conditionResult;
      conditionIndex = (conditionIndex + 1) & 0xFFFF;
    }
    if (conditionResults[0] && conditionResults[1] && conditionResults[2] && row->actions[0] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[0];
    if (conditionResults[0] && conditionResults[1] && row->actions[1] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[1];
    if (conditionResults[0] && conditionResults[2] && row->actions[2] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[2];
    if (conditionResults[1] && conditionResults[2] && row->actions[3] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[3];
    if (conditionResults[0] && row->actions[4] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[4];
    if (conditionResults[1] && row->actions[5] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[5];
    if (conditionResults[2] && row->actions[6] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[6];
    if (row->actions[7] != BTLAI_CONDITION_ACTION_SKIP)
      return row->actions[7];
    rowIndex = (rowIndex + 1) & 0xFFFF;
  }
  return 0;
}
#pragma opt_loop_invariants off

/* Choose a positive-weight command from the selected five-entry AI table; the random helper takes
 * the summed weights, not the record pointer. */
/* measured: btlAISelectWeightedEntry nd 77 -> 0 (retail hoists record + group * 0x28 out of both
 * loops and keeps the 0x2c table offset in the lbu displacement) */
#pragma push
#pragma opt_loop_invariants on
/* Sum five weights. Zero sum takes the default attack: {100, 0, BTLAI_ACTION_ATTACK, 0} at 0x7cc740.
 * Its first word is 0x80000064; targetCondition at +4 is zero. Otherwise the first positive weight with
 * roll <= cumulative wins. A 65/35 group gives rolls 0..65 and 66..99, not nominal percentages.
 * For bound 100, datCalcRand combines two draws modulo 4096, divides by 41 and may reroll once based on
 * the unsigned comparison with the previous value. */
// FUN_002c6e30
BtlAiWeightedCommand* btlAISelectWeightedEntry(BtlAction* action, u16 group)
{
  BtlAiRecord* record;
  u16 i;
  u16 sum;
  u16 total;
  u16 j;
  s32 random;

  record = &gBtlAiRecords[action->unit->charId];
  sum = 0;
  for (i = 0; i < 5; i++) {
    sum += record->commands[group][i].weight;
  }
  if (sum == 0) {
    return &gBtlAiDefaultCommand;
  }
  random = datCalcRand(sum) & 0xffff;
  total = 0;
  for (j = 0; j < 5; j++) {
    total += record->commands[group][j].weight;
    if (random <= total && record->commands[group][j].weight > 0) {
      return &record->commands[group][j];
    }
  }
  return NULL;
}
#pragma pop

// FUN_002c6f50
u32 btlAICommandStartScriptProcedure(BtlAction* action, BtlTarget* target, ScrHeader* script, s32 procedureId)
{
    BtlUnit* unit;
    KwlnTask* task;
    ScrData* scr;
    const char* name;
    s32 prcdIdx;
    char procedureName[32];

    unit = action->unit;
    if (unit->genus == UNIT_GENUS_PC)
    {
        /* %X prints the tactic as an unsigned byte (retail loads it with lbu) */
        sprintf(procedureName, "AI_PC_%03X_%03X", procedureId, (u8)unit->datUnit->aiTactic);
        prcdIdx = scrFindPrcdIdxByName(script, procedureName);
    }
    else
    {
        prcdIdx = procedureId;
    }
    task = scrCreateTaskFromHeader(gBtl->btlTask->priority - 1, script, prcdIdx);
    scrSetUserData(task, action);
    scr = (ScrData*)dds3GetProcessWorkData(task);
    if (scr->mesHandleIdx >= 0)
    {
        unit = action->unit;
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            name = datPersonaGetBattleName(unit->charId);
            break;
        case UNIT_GENUS_EC:
            name = gDatCharNames[unit->charId].text;
            break;
        }
        itfMesMngSetVariableText(scr->mesHandleIdx, 0, name);
    }
    kwlnTaskAddChild(gBtl->btlTask, task);
    target->procedureTask = task;
    return 1;
}

/* Chooses the unit's action when its AI turn starts: starts the character's AI script procedure when the AI record
 * names one (party units look it up by AI tactic), otherwise evaluates the two condition rows, draws a weighted
 * command and runs its target pick (falling back to the default AI pick).
 * AICALC[_F] #15 holds 336 records of 0xa4 bytes keyed by charId. A positive EC procedure at +2
 * starts #17; zero evaluates weights. PCs use #16 and a tactic name. COMM 117 can re-enter the table.
 * The procedure selector and fallback group occupy disjoint phases. The command is entry->command. */
// FUN_002C70D0
void btlAICommandSetUnitAction(BtlAction *action, BtlTarget *target)
{
    u8 genus;
    u16 charId;
    u16 procedureOrGroup;
    BtlAiRecord *records;
    BtlAiWeightedCommand *entry;
    ScrHeader* data;
    u32 packedTargetCondition;
    u32 result;

    charId = action->unit->charId;
    btlTargetReset(target);
    genus = action->unit->genus;
    switch (genus) {
    case UNIT_GENUS_PC:
        procedureOrGroup = charId;
        data = gBtlPcAiScript;
        break;
    case UNIT_GENUS_EC:
        records = gBtlAiRecords;
        procedureOrGroup = records[charId].procedure;
        data = gBtlEcAiScript;
        break;
    }
    if (procedureOrGroup > 0) {
        btlAICommandStartScriptProcedure(action, target, data, procedureOrGroup);
        target->procedureActive = 1;
    } else {
        procedureOrGroup = btlAICommandPickTableAction(action);
        entry = btlAISelectWeightedEntry(action, procedureOrGroup);
        btlAICommandSetCommandFromWord(action, target, entry->command);
        packedTargetCondition = entry->targetCondition;
        result = gBtlAiPickTable[(packedTargetCondition & 0xff000000) >> 24].callback(action, packedTargetCondition & 0xffffff);
        if (result == 0) {
            gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
        }
    }
}

// FUN_002C7250
u32 btlAICommandHasProcedure(BtlTarget* object)
{
    if (object->procedureActive != 0)
    {
        return 1;
    }
    return (object->procedureTask != 0);
}

// FUN_002C7280
u32 btlAICommandTryReleaseProc(BtlTarget* work)
{
    if (work->procedureActive == 0) {
        return 1;
    }
    if (work->procedureTask == 0) {
        return 1;
    }
    if (kwlnTaskExists(work->procedureTask) == 0) {
        work->procedureActive = 0;
        work->procedureTask = 0;
        return 1;
    }
    return 0;
}

// FUN_002C7300
u32 btlAICommandScriptSetDefaultAction(void)
{
    BtlAction *action;

    action = scrGetUserData();
    btlAICommandSetCommandFromWord(action, &action->target, BTLAI_ACTION_ATTACK);
    return 1;
}

/* COMM 113: zero requests attack, positive decodes the low 16 bits, negative waits. Success does not validate targets. */
// FUN_002c7340

u32 btlAICommandScriptSetActionParam(void)
{
  BtlAction* action;
  s32 selection;

  action = scrGetUserData();
  selection = scrGetIntPara(0);
  if (selection == 0) {
    btlAICommandSetCommandFromWord(action,&action->target,BTLAI_ACTION_ATTACK);
  }
  else if (selection > 0) {
    btlAICommandSetCommandFromWord(action,&action->target,(u16)selection);
  }
  else {
    btlAICommandSetCommandFromWord(action,&action->target,BTLAI_ACTION_WAIT);
  }
  return 1;
}
/* COMM 235: nonnegative values (including zero) supply an item; negative waits. Success does not validate targets. */
// FUN_002C73E0
u32 btlAICommandScriptSetItemAction(void)
{
    BtlAction *action;
    s32 skillId;

    action = scrGetUserData();
    skillId = scrGetIntPara(0);
    if (skillId >= 0) {
        action->target.commandId = BTL_COMMAND_ITEM;
        action->target.itemId = skillId;
        action->target.specificId = datCalcGetSkillCardSkillId((u16)skillId);
    } else {
        btlAICommandSetCommandFromWord(action, &action->target, BTLAI_ACTION_WAIT);
    }
    return 1;
}

// FUN_002C7460
u32 btlAICommandScriptSetAction8001(void)
{
    BtlAction *action;

    action = scrGetUserData();
    btlAICommandSetCommandFromWord(action, &action->target, BTLAI_ACTION_ESCAPE);
    return 1;
}

// FUN_002C74A0
u32 btlAICommandScriptSetAction8002(void)
{
    BtlAction *action;

    action = scrGetUserData();
    btlAICommandSetCommandFromWord(action, &action->target, BTLAI_ACTION_WAIT);
    return 1;
}

// FUN_002C74E0
u32 btlAICommandScriptSetWaitMessage(void)
{
    BtlAction *action;
    u16 value;

    action = scrGetUserData();
    value = scrGetIntPara(0);
    action->messageId = value;
    btlAICommandSetCommandFromWord(action, &action->target, BTLAI_ACTION_WAIT);
    return 1;
}

// FUN_002C7540
u32 btlAICommandScriptSetSummonAction(void)
{
    BtlAction* action;
    s32 result;

    action = scrGetUserData();
    action->target.commandId = BTL_COMMAND_SUMMON;
    action->target.specificId = SKILL_SUMMON_155;
    action->target.summonIds[0] = scrGetIntPara(0);
    result = gBtlAiPickTable[BTLAI_PICK_MYAI].callback(action, 0);
    if (result == 0) {
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    }
    return 1;
}

// FUN_002C75D0
u32 btlAICommandScriptSetSummonAction2(void)
{
    BtlAction* action;
    s32 result;

    action = scrGetUserData();
    action->target.commandId = BTL_COMMAND_SUMMON;
    action->target.specificId = SKILL_SUMMON_155;
    action->target.summonIds[0] = scrGetIntPara(0);
    action->target.summonIds[1] = scrGetIntPara(1);
    result = gBtlAiPickTable[BTLAI_PICK_MYAI].callback(action, 0);
    if (result == 0) {
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    }
    return 1;
}

// FUN_002C7670
u32 btlAICommandScriptSetAction8007(void)
{
    BtlAction *action;

    action = scrGetUserData();
    btlAICommandSetCommandFromWord(action, &action->target, BTLAI_ACTION_WAIT_08);
    return 1;
}

// FUN_002c76b0

u32 btlAICommandScriptQueryMyHp(void)
{
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYHP << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7760

u32 btlAICommandScriptQueryMyMp(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYMP << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7810

u32 btlAICommandScriptQueryFrHp(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRHP << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c78c0

u32 btlAICommandScriptQueryEnHp(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENHP << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7970

u32 btlAICommandScriptQueryEnHpO(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENHP_O << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7a20

u32 btlAICommandScriptQueryMyLvO(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYLV_O << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7ad0

u32 btlAICommandScriptQueryFrLvO(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRLV_O << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7b80

u32 btlAICommandScriptQueryEnLvO(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENLV_O << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7c30

u32 btlAICommandScriptQueryFrCnt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRCNT << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7ce0

u32 btlAICommandScriptQueryEnCnt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENCNT << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7d90

u32 btlAICommandScriptQueryMyBad(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYBAD << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7e40

u32 btlAICommandScriptQueryFrBad(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRBAD << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7ef0

u32 btlAICommandScriptQueryEnBad(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENBAD << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c7fa0

u32 btlAICommandScriptQueryEnBadAll(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENBAD_ALL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8050

u32 btlAICommandScriptQueryFrId(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRID << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8100

u32 btlAICommandScriptQueryEnId(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENID << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c81b0

u32 btlAICommandScriptQueryFrHojo(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRHOJO << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8260

u32 btlAICommandScriptQueryEnHojo(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENHOJO << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002C8310
s32 btlAICommandScriptQueryEscape(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_ESCAPE].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002C8360
s32 btlAICommandScriptQuerySummon(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_SUMMON].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002C83B0
s32 btlAICommandScriptQuerySensei(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_SENSEI].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002c8400

u32 btlAICommandScriptQueryMyHansya(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYHANSYA << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c84b0

u32 btlAICommandScriptQueryMyKyusyu(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYKYUSYU << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8560

u32 btlAICommandScriptQueryMyMukou(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYMUKOU << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8610

u32 btlAICommandScriptQueryMyWeak(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYWEAK << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c86c0

u32 btlAICommandScriptQueryFrHansya(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRHANSYA << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8770

u32 btlAICommandScriptQueryEnHansya(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENHANSYA << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8820

u32 btlAICommandScriptQueryFrKyusyu(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRKYUSYU << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c88d0

u32 btlAICommandScriptQueryEnKyusyu(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENKYUSYU << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8980

u32 btlAICommandScriptQueryFrMukou(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRMUKOU << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8a30

u32 btlAICommandScriptQueryEnMukou(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENMUKOU << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8ae0

u32 btlAICommandScriptQueryFrWeak(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRWEAK << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8b90

u32 btlAICommandScriptQueryEnWeak(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENWEAK << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8c40

u32 btlAICommandScriptQueryMyUseAttr(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYUSEATTR << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8cf0

u32 btlAICommandScriptQueryFrUseAttr(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRUSEATTR << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8da0

u32 btlAICommandScriptQueryEnUseAttr(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENUSEATTR << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8e50

u32 btlAICommandScriptQueryMyUseSkil(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYUSESKIL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8f00

u32 btlAICommandScriptQueryFrUseSkil(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRUSESKIL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c8fb0

u32 btlAICommandScriptQueryEnUseSkil(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENUSESKIL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002C9060
s32 btlAICommandScriptQueryMyGroup(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_MYGROUP].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002C90B0
s32 btlAICommandScriptQueryFrGroup(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_FRGROUP].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002C9100
s32 btlAICommandScriptQueryEnGroup(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_ENGROUP].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002c9150

u32 btlAICommandScriptQueryTurn(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_TURN << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c9200

u32 btlAICommandScriptQueryTurnO(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_TURN_O << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002C92B0
s32 btlAICommandScriptQueryMyHrec(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_MYHREC].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002C9300
s32 btlAICommandScriptQueryMore(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_MORE].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002c9350

u32 btlAICommandScriptQueryFrHansyaSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRHANSYA_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c9400

u32 btlAICommandScriptQueryEnHansyaSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENHANSYA_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c94b0

u32 btlAICommandScriptQueryFrKyusyuSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRKYUSYU_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c9560

u32 btlAICommandScriptQueryEnKyusyuSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENKYUSYU_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c9610

u32 btlAICommandScriptQueryFrMukouSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRMUKOU_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c96c0

u32 btlAICommandScriptQueryEnMukouSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENMUKOU_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c9770

u32 btlAICommandScriptQueryFrWeakSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRWEAK_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002c9820

u32 btlAICommandScriptQueryEnWeakSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENWEAK_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

/* AI script command: the MYHP condition (kind 1) of the same-side unit with the given character id; 0 when there is
 * no such unit. */
// FUN_002C98D0
u32 btlAICommandSideIdQueryMyHp(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYHP << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYMP condition (kind 2) of the same-side unit with the given character id. */
// FUN_002C99C0
u32 btlAICommandSideIdQueryMyMp(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYMP << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYLV_O condition (kind 6) of the same-side unit with the given character id; 0 when there is
 * no such unit. */
// FUN_002C9AB0
u32 btlAICommandSideIdQueryMyLvO(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYLV_O << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYBAD condition (kind 11) of the same-side unit with the given character id; 0 when there is
 * no such unit. */
// FUN_002C9BA0
u32 btlAICommandSideIdQueryMyBad(void)
{
    u16 id;
    BtlAction *unit;
    u32 argument;
    u32 sideMask;
    BtlAction *context;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    argument = (u32)scrGetIntPara(1);
    unit = scrGetUserData();
    sideMask = 1 << unit->unit->genus & 0xffff;
    if ((argument & 0x80000) != 0) {
        id = (u32)scrGetIntPara(0);
        context = btlActionFindByCharIdAndStatus(id, sideMask, 0);
    } else {
        id = (u32)scrGetIntPara(0);
        context = btlActionFindByCharIdAndStatus(id, sideMask, UNIT_BADSTATUS_DEAD);
    }
    if (context != 0) {
        dispatchType = (((argument & 0xffffff) | (BTLAI_COND_MYBAD << 24)) & 0xff000000) >> 24;
        payload = (argument | (BTLAI_COND_MYBAD << 24)) & 0xffffff;
        if (dispatchType == 0)
            dispatchResult = 0;
        else
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: whether the same-side unit with the given character id has the given buff/debuff (MYHOJO test,
 * argument = flag mask). */
// FUN_002C9CE0 MATCHING
u32 btlAICommandSideIdQueryMyHojo(void)
{
    BtlAction* action;
    u16 id;
    BtlAction *context;
    u32 argument;
    s32 result;

    action = scrGetUserData();
    id = scrGetIntPara(0);
    context = btlActionFindByCharIdAndStatus(id, 1 << action->unit->genus & 0xffff, UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        argument = scrGetIntPara(1);
        result = datCalcHasBuffStates(context->unit->datUnit, argument);
        if (result != 0) {
            result = 1;
        } else {
            result = 0;
        }
    } else {
        result = 0;
    }
    scrSetIntReturnVal(result != 0);
    return 1;
}

/* AI script command: the MYHANSYA condition (kind 22) of the same-side unit with the given character id. */
// FUN_002C9DA0
u32 btlAICommandSideIdQueryMyHansya(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYHANSYA << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYKYUSYU condition (kind 23) of the same-side unit with the given character id. */
// FUN_002C9E90
u32 btlAICommandSideIdQueryMyKyusyu(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYKYUSYU << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYMUKOU condition (kind 24) of the same-side unit with the given character id. */
// FUN_002C9F80
u32 btlAICommandSideIdQueryMyMukou(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYMUKOU << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYWEAK condition (kind 25) of the same-side unit with the given character id. */
// FUN_002CA070
u32 btlAICommandSideIdQueryMyWeak(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYWEAK << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYUSEATTR condition (kind 34) of the same-side unit with the given character id. */
// FUN_002CA160
u32 btlAICommandSideIdQueryMyUseAttr(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYUSEATTR << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

/* AI script command: the MYUSESKIL condition (kind 37) of the same-side unit with the given character id; 0 when
 * there is no such unit. */
// FUN_002CA250
u32 btlAICommandSideIdQueryMyUseSkil(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYUSESKIL << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

// FUN_002CA340
s32 btlAICommandSideIdQueryMyGroup(void) {
    BtlAction *action = scrGetUserData();
    BtlAction *targetAction = btlActionFindByCharIdAndStatus((u16)((u32)scrGetIntPara(0) & 0xFFFF), (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD);
    s32 queryResult;
    if (targetAction != 0)
        queryResult = gBtlAiConditionTable[BTLAI_COND_MYGROUP].test(targetAction, 0);
    else
        queryResult = 0;
    scrSetIntReturnVal((s32)(queryResult != 0));
    return 1;
}

// FUN_002CA3E0
s32 btlAICommandSideIdQueryMyHrec(void) {
    BtlAction *action = scrGetUserData();
    BtlAction *targetAction = btlActionFindByCharIdAndStatus((u16)((u32)scrGetIntPara(0) & 0xFFFF), (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD);
    s32 queryResult;
    if (targetAction != 0)
        queryResult = gBtlAiConditionTable[BTLAI_COND_MYHREC].test(targetAction, 0);
    else
        queryResult = 0;
    scrSetIntReturnVal((s32)(queryResult != 0));
    return 1;
}

#pragma push
/* Removing this loses FUN_002ca480 (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYHP (gBtlAiConditionTable[BTLAI_COND_MYHP]) on the living unit of
 * character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and returns the
 * result with scrSetIntReturnVal. */
// FUN_002CA480
u32 btlAICommandOppSideIdQueryMyHp(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYHP << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyMp (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYMP (gBtlAiConditionTable[BTLAI_COND_MYMP]) on the living unit of
 * character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and returns the
 * result with scrSetIntReturnVal. */
// FUN_002CA590
u32 btlAICommandOppSideIdQueryMyMp(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYMP << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyLvO (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYLVO (gBtlAiConditionTable[BTLAI_COND_MYLVO]) on the living unit of
 * character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and returns the
 * result with scrSetIntReturnVal. */
// FUN_002CA6A0
u32 btlAICommandOppSideIdQueryMyLvO(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYLV_O << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses FUN_002ca7b0 (MATCH nd0 -> MISMATCH nd202) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYBAD (gBtlAiConditionTable[BTLAI_COND_MYBAD]) on the living unit of
 * character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and returns the
 * result with scrSetIntReturnVal. */
// FUN_002CA7B0
u32 btlAICommandOppSideIdQueryMyBad(void)
{
    u16 id;
    BtlAction *unit;
    u32 argument;
    u32 sideMask;
    u32 shift;
    BtlAction *context;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    argument = (u32)scrGetIntPara(1);
    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    sideMask = 1 << shift & 0xffff;
    if ((argument & 0x80000) != 0) {
        id = (u32)scrGetIntPara(0);
        context = btlActionFindByCharIdAndStatus(id, sideMask, 0);
    } else {
        id = (u32)scrGetIntPara(0);
        context = btlActionFindByCharIdAndStatus(id, sideMask, UNIT_BADSTATUS_DEAD);
    }
    if (context != 0) {
        dispatchType = (((argument & 0xffffff) | (BTLAI_COND_MYBAD << 24)) & 0xff000000) >> 24;
        payload = (argument | (BTLAI_COND_MYBAD << 24)) & 0xffffff;
        if (dispatchType == 0)
            dispatchResult = 0;
        else
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyHojo (MATCH nd0 -> MISMATCH nd113) - measured W161. */
#pragma opt_rebuildconditionals off
/* AI script command: whether the opposing-side unit with the given character id has the given buff/debuff (MYHOJO
 * test). */
// FUN_002CA900
u32 btlAICommandOppSideIdQueryMyHojo(void)
{
    BtlAction *action;
    u32 shift;
    u16 id;
    BtlAction *target;
    u32 selector;
    u32 result;

    action = scrGetUserData();
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = scrGetIntPara(0);
    target = btlActionFindByCharIdAndStatus(id, 1 << shift & 0xffff, UNIT_BADSTATUS_DEAD);
    if (target != NULL) {
        selector = scrGetIntPara(1);
        if (datCalcHasBuffStates(target->unit->datUnit, selector) != 0) {
            result = 1;
        } else {
            result = 0;
        }
    } else {
        result = 0;
    }
    scrSetIntReturnVal(result != 0);
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyHansya (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYHANSYA (gBtlAiConditionTable[BTLAI_COND_MYHANSYA]) on the living
 * unit of character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and
 * returns the result with scrSetIntReturnVal. */
// FUN_002CA9D0
u32 btlAICommandOppSideIdQueryMyHansya(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYHANSYA << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyKyusyu (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYKYUSYU (gBtlAiConditionTable[BTLAI_COND_MYKYUSYU]) on the living
 * unit of character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and
 * returns the result with scrSetIntReturnVal. */
// FUN_002CAAE0
u32 btlAICommandOppSideIdQueryMyKyusyu(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYKYUSYU << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyMukou (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYMUKOU (gBtlAiConditionTable[BTLAI_COND_MYMUKOU]) on the living unit
 * of character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and returns
 * the result with scrSetIntReturnVal. */
// FUN_002CABF0
u32 btlAICommandOppSideIdQueryMyMukou(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYMUKOU << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyWeak (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYWEAK (gBtlAiConditionTable[BTLAI_COND_MYWEAK]) on the living unit
 * of character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and returns
 * the result with scrSetIntReturnVal. */
// FUN_002CAD00
u32 btlAICommandOppSideIdQueryMyWeak(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYWEAK << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyUseAttr (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYUSEATTR (gBtlAiConditionTable[BTLAI_COND_MYUSEATTR]) on the living
 * unit of character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and
 * returns the result with scrSetIntReturnVal. */
// FUN_002CAE10
u32 btlAICommandOppSideIdQueryMyUseAttr(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYUSEATTR << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyUseSkil (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
/* Script command: tests the retail AI condition MYUSESKIL (gBtlAiConditionTable[BTLAI_COND_MYUSESKIL]) on the living
 * unit of character id param0 on the OPPOSING side of the acting unit, with param1 as the condition argument, and
 * returns the result with scrSetIntReturnVal. */
// FUN_002CAF20
u32 btlAICommandOppSideIdQueryMyUseSkil(void)
{
    BtlAction *unit;
    u16 id;
    u32 shift;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    if (unit->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << shift & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYUSESKIL << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses FUN_002cb030 (MATCH nd0 -> MISMATCH nd89) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002CB030
s32 btlAICommandOppSideIdQueryMyGroup(void) {
    u32 shift;
    BtlAction *targetAction;
    s32 queryResult;
    BtlAction *action;
    action = scrGetUserData();
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    targetAction = btlActionFindByCharIdAndStatus((u16)((u32)scrGetIntPara(0) & 0xFFFF), (u32)((1 << shift) & 0xffff), UNIT_BADSTATUS_DEAD);
    if (targetAction != 0)
        queryResult = gBtlAiConditionTable[BTLAI_COND_MYGROUP].test(targetAction, 0);
    else
        queryResult = 0;
    scrSetIntReturnVal((s32)(queryResult != 0));
    return 1;
}
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyHrec (MATCH nd0 -> MISMATCH nd89) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002CB0E0
s32 btlAICommandOppSideIdQueryMyHrec(void) {
    u32 shift;
    BtlAction *targetAction;
    s32 queryResult;
    BtlAction *action;
    action = scrGetUserData();
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    targetAction = btlActionFindByCharIdAndStatus((u16)((u32)scrGetIntPara(0) & 0xFFFF), (u32)((1 << shift) & 0xffff), UNIT_BADSTATUS_DEAD);
    if (targetAction != 0)
        queryResult = gBtlAiConditionTable[BTLAI_COND_MYHREC].test(targetAction, 0);
    else
        queryResult = 0;
    scrSetIntReturnVal((s32)(queryResult != 0));
    return 1;
}
#pragma pop

// FUN_002CB190
s32 btlAICommandScriptUnitIsIdOnSide(void) {
    BtlAction *action = scrGetUserData();
    u32 a = (u32)scrGetIntPara(0) & 0xFFFF;
    u32 unitId = (u32)scrGetIntPara(1) & 0xFFFF;
    u32 matches = 1;
    switch (a & 0xFFFF) {
    case 0:
        if (action->unit->genus != UNIT_GENUS_PC)
            matches = 0;
        break;
    case 1:
        if (action->unit->genus != UNIT_GENUS_EC)
            matches = 0;
        break;
    default:
        break;
    }
    if (matches == 1 && action->unit->charId != (unitId & 0xFFFF))
        matches = 0;
    scrSetIntReturnVal((s32)(matches != 0));
    return 1;
}

// FUN_002cb270

u32 btlAICommandScriptQueryFrAllHp(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_FRALLHP << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb320

u32 btlAICommandScriptQueryEnAllHp(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENALLHP << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb3d0

u32 btlAICommandScriptQueryMyAbleSkil(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYABLESKIL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb480

u32 btlAICommandScriptQueryEnWeakPai(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENWEAK_PAI << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb530

u32 btlAICommandScriptQueryEnWeakStPai(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENWEAK_ST_PAI << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb5e0

u32 btlAICommandScriptQueryEnWeakDwPai(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENWEAK_DW_PAI << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb690

u32 btlAICommandScriptQueryMyAttrSkil(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYATTRSKIL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb740

u32 btlAICommandScriptQueryMyNomal(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYNOMAL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb7f0

u32 btlAICommandScriptQueryEnNomal(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENNOMAL << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb8a0

u32 btlAICommandScriptQueryEnNomalSt(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENNOMAL_ST << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002cb950

u32 btlAICommandScriptQueryEnNomalDw(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENNOMAL_DW << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002CBA00
s32 btlAICommandScriptQueryAnalyze(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_ANALYZE].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002CBA50
s32 btlAICommandScriptQueryDown(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_DOWN].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002CBAA0
s32 btlAICommandScriptQuerySlip(void) {
    scrSetIntReturnVal((s32)(gBtlAiConditionTable[BTLAI_COND_SLIP].test(scrGetUserData(), 0) != 0));
    return 1;
}

// FUN_002cbaf0

u32 btlAICommandScriptQueryEnOverlv(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_ENOVERLV << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

/* AI script command: MYWEAK (kind 25). */
/* Look up a living combatant by side (0 party, 1 enemy) and character ID. Pass the third argument's low 24 bits to
 * MYWEAK, which tests AFFINITY_WEAK using a signed 16-bit element index. Report false if not found; return 1 to
 * the VM. */
// FUN_002cbba0
u32 btlAICommandSideSwitchIdQueryMyWeak(void)
{
  BtlAction *context;
  u16 side;
  u16 id;
  u32 selector;
  u32 dispatchType;
  u32 payload;
  int result;
  int dispatchResult;

  side = scrGetIntPara(0);
  id = scrGetIntPara(1);
  context = 0;
  switch (side) {
  case 0:
    context = btlActionFindByCharIdAndStatus(id,UNIT_GENUS_MASK_PC,UNIT_BADSTATUS_DEAD);
    break;
  case 1:
    context = btlActionFindByCharIdAndStatus(id,UNIT_GENUS_MASK_EC,UNIT_BADSTATUS_DEAD);
    break;
  }
  if (context != 0) {
    selector = (scrGetIntPara(2) & 0xffffff) | (BTLAI_COND_MYWEAK << 24);
    dispatchType = (selector & 0xff000000) >> 24;
    payload = selector & 0xffffff;
    if (dispatchType == 0) {
      dispatchResult = 0;
    }
    else {
      dispatchResult = gBtlAiConditionTable[dispatchType].test(context,payload);
    }
    result = dispatchResult;
  }
  else {
    result = 0;
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

/* AI script command: whether the unit with the given character id on side 0 (mask 1) or side 1 (mask 2) has the
 * HIT_WEAK or HIT_CRITICAL action flag set. */
// FUN_002CBCD0
u32 btlScriptIsSideUnitHitFlagged(void)
{
    u16 side;
    u16 id;
    BtlAction *target;
    int result;

    side = scrGetIntPara(0);
    id = scrGetIntPara(1);
    target = NULL;
    switch (side) {
    case 0:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_PC, UNIT_BADSTATUS_DEAD);
        break;
    case 1:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
        break;
    }
    if (target != NULL) {
        result = (target->flags & (BTL_ACTION_FLAG_HIT_WEAK | BTL_ACTION_FLAG_HIT_CRITICAL)) != 0;
    } else {
        result = 0;
    }
    scrSetIntReturnVal(result != 0);
    return 1;
}

/* AI script command: whether the unit with the given character id on side 0 or side 1 has the 'landed' hit flag of
 * its action set. */
// FUN_002CBD90
u32 btlScriptIsSideUnitLandedFlagged(void)
{
    u16 side;
    u16 id;
    BtlAction *target;
    int result;

    side = scrGetIntPara(0);
    id = scrGetIntPara(1);
    target = NULL;
    switch (side) {
    case 0:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_PC, UNIT_BADSTATUS_DEAD);
        break;
    case 1:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
        break;
    }
    if (target != NULL) {
        result = (target->flags & (BTL_ACTION_FLAG_HIT_CRITICAL)) != 0;
    } else {
        result = 0;
    }
    scrSetIntReturnVal(result != 0);
    return 1;
}

/* AI script command: whether the unit with the given character id on side 0 or side 1 has the critical hit flag of
 * its action set. */
// FUN_002CBE50
u32 btlScriptIsSideUnitCriticalFlagged(void)
{
    u16 side;
    u16 id;
    BtlAction *target;
    int result;

    side = scrGetIntPara(0);
    id = scrGetIntPara(1);
    target = NULL;
    switch (side) {
    case 0:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_PC, UNIT_BADSTATUS_DEAD);
        break;
    case 1:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
        break;
    }
    if (target != NULL) {
        result = (target->flags & (BTL_ACTION_FLAG_HIT_WEAK)) != 0;
    } else {
        result = 0;
    }
    scrSetIntReturnVal(result != 0);
    return 1;
}

/* AI script command: whether the unit with the given character id on side 0 or side 1 has the down hit flag of its
 * action set. */
// FUN_002CBF10
u32 btlScriptIsSideUnitDownFlagged(void)
{
    u16 side;
    u16 id;
    BtlAction *target;
    int result;

    side = scrGetIntPara(0);
    id = scrGetIntPara(1);
    target = NULL;
    switch (side) {
    case 0:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_PC, UNIT_BADSTATUS_DEAD);
        break;
    case 1:
        target = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
        break;
    }
    if (target != NULL) {
        result = (target->flags & (BTL_ACTION_FLAG_DOWN)) != 0;
    } else {
        result = 0;
    }
    scrSetIntReturnVal(result != 0);
    return 1;
}

/* AI script command: ANALYZE (kind 67). */
/* Read side and character ID as u16. Report the analysis bit for a living enemy on side 1; side 0 (party),
 * unsupported sides and missing units give false. Return 1 to the VM. */
// FUN_002cbfd0
u32 btlAICommandSideSwitchQueryAnalyze(void)
{
  u16 side;
  u16 id;
  BtlAction *context;
  int result;

  side = scrGetIntPara(0);
  id = scrGetIntPara(1);
  context = 0;
  switch (side) {
  case 0:
    context = btlActionFindByCharIdAndStatus(id,UNIT_GENUS_MASK_PC,UNIT_BADSTATUS_DEAD);
    break;
  case 1:
    context = btlActionFindByCharIdAndStatus(id,UNIT_GENUS_MASK_EC,UNIT_BADSTATUS_DEAD);
    break;
  }
  if (context != 0) {
    result = gBtlAiConditionTable[BTLAI_COND_ANALYZE].test(context,0);
  }
  else {
    result = 0;
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

/* AI script command: the MYABLESKIL condition (kind 58) of the same-side unit with the given character id. */
// FUN_002CC0A0
u32 btlAICommandSideIdQueryMyAbleSkil(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYABLESKIL << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

// FUN_002cc190

u32 btlAICommandScriptQueryMyHojo(void) {
  u32 selector;
  u32 dispatchType;
  u32 payload;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_COND_MYHOJO << 24);
  actor = scrGetUserData();
  dispatchType = (selector & 0xff000000) >> 24;
  payload = selector & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

/* AI script command: the MYATTRSKIL condition (kind 62) of the same-side unit with the given character id; 0 when
 * there is no such unit. */
// FUN_002CC240
u32 btlAICommandSideIdQueryMyAttrSkil(void)
{
    BtlAction *unit;
    u16 id;
    BtlAction *context;
    u32 selector;
    u32 dispatchType;
    u32 payload;
    s32 result;
    s32 dispatchResult;

    unit = scrGetUserData();
    id = (u32)scrGetIntPara(0) & 0xFFFF;
    context = btlActionFindByCharIdAndStatus(id, (u32)(1 << unit->unit->genus & 0xffff), UNIT_BADSTATUS_DEAD);
    if (context != 0) {
        selector = ((u32)scrGetIntPara(1) & 0xffffff) | (BTLAI_COND_MYATTRSKIL << 24);
        dispatchType = (selector & 0xff000000) >> 24;
        payload = selector & 0xffffff;
        if (dispatchType == 0) {
            dispatchResult = 0;
        } else {
            dispatchResult = gBtlAiConditionTable[dispatchType].test(context, payload);
        }
        result = dispatchResult;
    } else {
        result = 0;
    }
    scrSetIntReturnVal((s32)(result != 0));
    return 1;
}

// FUN_002CC330
u32 btlAICommandScriptQueryIsInTurnOrder(void)
{
    BtlAction* current;
    u32 found;
    u16 id;
    BtlAction* value;

    current = scrGetUserData();
    found = 0;
    id = 1;
    while (id < 12) {
        value = btlOrderGetActionByIdx(id);
        if (value == NULL || value == gBtl->actionList.head) {
            break;
        }
        if (value == current) {
            found = 1;
            break;
        }
        id++;
    }
    scrSetIntReturnVal(found != 0);
    return 1;
}

// FUN_002CC3E0
s32 btlAICommandScriptRunAi(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002CC450
s32 btlAICommandScriptPickHpMin(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_HPMIN].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002CC4C0
s32 btlAICommandScriptPickLvMin(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_LVMIN].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002CC530
s32 btlAICommandScriptPickMpMax(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_MPMAX].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002cc5a0

u32 btlAICommandScriptPickMyBad(void)
{
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_BAD << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cc650

u32 btlAICommandScriptPickNotMyBad(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTBAD << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cc700

u32 btlAICommandScriptPickId(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_ID << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002CC7B0
s32 btlAICommandScriptPickMine(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_MINE].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002CC820
s32 btlAICommandScriptPickMyAi(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_MYAI].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002cc890

u32 btlAICommandScriptPickMyHansya(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_HANSYA << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cc940

u32 btlAICommandScriptPickMyKyusyu(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_KYUSYU << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cc9f0

u32 btlAICommandScriptPickMyMukou(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_MUKOU << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002ccaa0

u32 btlAICommandScriptPickMyWeak(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_WEAK << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002ccb50

u32 btlAICommandScriptPickNotMyHansya(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTHANSYA << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002ccc00

u32 btlAICommandScriptPickNotMyKyusyu(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTKYUSYU << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cccb0

u32 btlAICommandScriptPickNotMyMukou(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTMUKOU << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002ccd60

u32 btlAICommandScriptPickNotMyWeak(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTWEAK << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002CCE10
s32 btlAICommandScriptPickAppoint(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_APPOINT].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002CCE80
s32 btlAICommandScriptPickMyDown(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_DOWN].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002CCEF0
s32 btlAICommandScriptPickNotMyDown(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_STAND].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002ccf60

u32 btlAICommandScriptPickMyHansyaExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_HANSYA_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd010

u32 btlAICommandScriptPickMyKyusyuExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_KYUSYU_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd0c0

u32 btlAICommandScriptPickMyMukouExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_MUKOU_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd170

u32 btlAICommandScriptPickMyWeakExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_WEAK_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd220

u32 btlAICommandScriptPickNotMyHansyaExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTHANSYA_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd2d0

u32 btlAICommandScriptPickNotMyKyusyuExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTKYUSYU_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd380

u32 btlAICommandScriptPickNotMyMukouExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTMUKOU_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd430

u32 btlAICommandScriptPickNotMyWeakExcludingDown(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTWEAK_ST << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002CD4E0
u32 btlAICommandScriptPickAppointFromHead(void)
{
    BtlAction* actor;
    s32 result;
    BtlTargetSelection* destination;
    BtlTargetSelection* source;

    actor = scrGetUserData();
    if (gBtl->actionList.head != NULL) {
        destination = btlActionSelection(actor);
        source = btlActionSelection(gBtl->actionList.head);
        btlFormationEntryCopySelected(destination, source);
        result = gBtlAiPickTable[BTLAI_PICK_APPOINT].callback(actor, 0);
        if (result == 0) {
            gBtlAiPickTable[BTLAI_PICK_AI].callback(actor, 0);
        }
    }
    return 1;
}

// FUN_002cd570

u32 btlAICommandScriptPickNotId(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTID << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002CD620
s32 btlAICommandScriptPickRnd(void) {
    BtlAction* action = scrGetUserData();
    if (!gBtlAiPickTable[BTLAI_PICK_RND].callback(action, 0))
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    return 1;
}

// FUN_002cd690

u32 btlAICommandScriptPickHojo(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_HOJO << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002cd740

u32 btlAICommandScriptPickNotHojo(void) {
  u32 selector;
  u32 payload;
  u32 dispatchType;
  BtlAction *actor;
  int result;

  selector = (scrGetIntPara(0) & 0xffffff) | (BTLAI_PICK_NOTHOJO << 24);
  actor = scrGetUserData();
  payload = selector & 0xffffff;
  dispatchType = (selector & 0xff000000) >> 24;
  result = gBtlAiPickTable[dispatchType].callback(actor,payload);
  if (result == 0) {
    gBtlAiPickTable[BTLAI_PICK_AI].callback(actor,0);
  }
  return 1;
}

// FUN_002CD7F0
u32 btlAICommandScriptSwitchAffinity(void)
{
    u16 value;
    BtlAction* action;

    action = scrGetUserData();
    value = scrGetIntPara(0);
    if (gBtl->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS) {
        datClearCharIdBit(action->unit->charId);
    }
    datCalcClearBuff(action->unit->datUnit, DAT_BUFF_FIRE_BREAK);
    datCalcClearBuff(action->unit->datUnit, DAT_BUFF_ICE_BREAK);
    datCalcClearBuff(action->unit->datUnit, DAT_BUFF_WIND_BREAK);
    datCalcClearBuff(action->unit->datUnit, DAT_BUFF_ELEC_BREAK);
    action->unit->datUnit->id2 = value;
    return 1;
}

// Provisional name: 'Set': value 0 sets and any other value clears bit 0x10 of DatUnit.flags; the bit's meaning is unknown
// FUN_002CD8C0
u32 btlAICommandScriptSetUnitFlag10(void)
{
    DatUnit* datUnit;
    u16 value;
    BtlAction* action;

    action = scrGetUserData();
    value = scrGetIntPara(0);
    if (value == 0) {
        datUnit = action->unit->datUnit;
        datUnit->flags = datUnit->flags | UNIT_FLAG_NO_KNOCKDOWN;
    } else {
        datUnit = action->unit->datUnit;
        datUnit->flags = datUnit->flags & 0xffef;
    }
    return 1;
}

// Provisional name: 'Set': value 0 sets and any other clears bit 0x20 of DatUnit.flags; the bit's meaning is unknown
// FUN_002CD940
u32 btlAICommandScriptSetUnitFlag20(void)
{
    DatUnit* datUnit;
    u16 value;
    BtlAction* action;

    action = scrGetUserData();
    value = scrGetIntPara(0);
    if (value == 0) {
        datUnit = action->unit->datUnit;
        datUnit->flags = datUnit->flags | UNIT_FLAG_NO_STUMBLE;
    } else {
        datUnit = action->unit->datUnit;
        datUnit->flags = datUnit->flags & 0xffdf;
    }
    return 1;
}

// FUN_002CD9C0
u32 btlAICommandScriptSetCommandOverride(void)
{
    BtlAction *action;

    action = scrGetUserData();
    action->target.rewardPersonaId = scrGetIntPara(0);
    action->target.rewardPersonaChance = scrGetIntPara(1);
    return 1;
}

// Provisional name: 'AffinityId': datUnit->id2 is the row index of the element-affinity table (datCalc.c:3110 iGpffffb724[unit->id2]) and is written by btlAICommandScriptSwitchAffinity; but btlVoice also uses id2 as the voice character id
// FUN_002CDA10
u32 btlAICommandScriptGetAffinityId(void)
{
    BtlAction* action;

    action = scrGetUserData();
    scrSetIntReturnVal(action->unit->datUnit->id2);
    return 1;
}

// FUN_002CDA50
s32 btlScriptGetSameSideUnitValue(void) {
    BtlAction *action = scrGetUserData();
    u32 *r = (u32 *)btlActionFindByCharIdAndStatus((u16)((u32)scrGetIntPara(0) & 0xFFFF), (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD);
    scrSetIntReturnVal((s32)(r != 0 ? ((BtlAction *)r)->turnCount : 0));
    return 1;
}

#pragma push
/* Removing this loses FUN_002cdad0 (MATCH nd0 -> MISMATCH nd74) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002CDAD0
s32 btlScriptGetOppositeSideUnitValue(void) {
    u32 shift;
    u32 *r;
    BtlAction *action;
    action = scrGetUserData();
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    r = (u32 *)btlActionFindByCharIdAndStatus((u16)((u32)scrGetIntPara(0) & 0xFFFF), (u32)((1 << shift) & 0xffff), UNIT_BADSTATUS_DEAD);
    scrSetIntReturnVal((s32)(r != 0 ? ((BtlAction *)r)->turnCount : 0));
    return 1;
}
#pragma pop

// FUN_002CDB70
u32 btlAICommandScriptCountOwnHojo(void)
{
    BtlAction *action;
    u16 count;

    action = scrGetUserData();
    count = btlCondCollectSideUnits(action, scrGetIntPara(0), UNIT_BADSTATUS_DEAD, 1, 0, btlCond_MYHOJO, 0);
    scrSetIntReturnVal(count);
    return 1;
}

// FUN_002CDBE0
u32 btlAICommandScriptCountOwnNotHojo(void)
{
    BtlAction *action;
    u16 count;

    action = scrGetUserData();
    count = btlCondCollectSideUnits(action, scrGetIntPara(0), UNIT_BADSTATUS_DEAD, 1, 1, btlCond_MYHOJO, 0);
    scrSetIntReturnVal(count);
    return 1;
}

// FUN_002CDC50
u32 btlAICommandScriptCountOwnBad(void)
{
    BtlAction *action;
    u16 count;

    action = scrGetUserData();
    count = btlCondCollectSideUnits(action, scrGetIntPara(0), UNIT_BADSTATUS_DEAD, 1, 0, btlCond_MYBAD, 0);
    scrSetIntReturnVal(count);
    return 1;
}

// FUN_002CDCC0
u32 btlAICommandScriptCountOppHojo(void)
{
    BtlAction *action;
    u16 count;

    action = scrGetUserData();
    count = btlCondCollectSideUnits(action, scrGetIntPara(0), UNIT_BADSTATUS_DEAD, BTL_TARGET_SIDE_OPPOSING, 0, btlCond_MYHOJO, 0);
    scrSetIntReturnVal(count);
    return 1;
}

// FUN_002CDD30
u32 btlAICommandScriptCountOppNotHojo(void)
{
    BtlAction *action;
    u16 count;

    action = scrGetUserData();
    count = btlCondCollectSideUnits(action, scrGetIntPara(0), UNIT_BADSTATUS_DEAD, BTL_TARGET_SIDE_OPPOSING, 1, btlCond_MYHOJO, 0);
    scrSetIntReturnVal(count);
    return 1;
}

// FUN_002CDDA0
u32 btlAICommandScriptCountOwnHp(void)
{
    BtlAction *action;
    u16 count;

    action = scrGetUserData();
    count = btlCondCollectSideUnits(action, scrGetIntPara(0), UNIT_BADSTATUS_DEAD, 1, 0, btlCond_MYHP, 0);
    scrSetIntReturnVal(count);
    return 1;
}

// FUN_002CDE10
s32 btlAICommandScriptAverageOwnLevel(void) {
    BtlAction *action;

    action = scrGetUserData();
    scrSetIntReturnVal((s32)(btlTargetGetAverageLevel((1 << (action->unit->genus)) & 0xFFFF, UNIT_BADSTATUS_DEAD) & 0xFFFF));
    return -1;
}

#pragma push
/* Removing this loses FUN_002cde60 (MATCH nd0 -> MISMATCH nd42) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002CDE60
s32 btlAICommandScriptAverageOppLevel(void) {
    u32 shift;
    BtlAction *action;
    action = scrGetUserData();
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    scrSetIntReturnVal((s32)(btlTargetGetAverageLevel((1 << (shift & 0xffff)) & 0xffff, UNIT_BADSTATUS_DEAD) & 0xFFFF));
    return -1;
}
#pragma pop

// Provisional name: 'SkillElement': returns datCalcGetSkillAttribute; whether the attribute is exactly the element enum is read from the callee name
// FUN_002CDED0
u32 btlAICommandScriptGetSkillElement(void)
{
    s16 id;
    s16 result;
    BtlAction* action;

    action = scrGetUserData();
    id = scrGetIntPara(0);
    result = datCalcGetSkillAttribute(action->unit->datUnit, id);
    scrSetIntReturnVal(result);
    return 0xffffffff;
}

/* AI script command: MYHP (kind 1). */
/* Set the script result to whether the actor's HP is at or below the supplied percentage of maximum HP. Use the
 * low 28 bits of a valid action ID and the low 24 percentage bits. Return 1 to the VM. */
// FUN_002cdf40
u32 btlAICommandActorQueryMyHp(void)
{
  u32 actorId;
  u32 rawPayload;
  BtlAction* actor;
  u32 selector;
  u32 dispatchType;
  u32 payload;
  int result;

  actorId = scrGetIntPara(0);
  rawPayload = scrGetIntPara(1);
  actor = func_0029a210(actorId & 0xfffffff);
  selector = rawPayload & 0xffffff;
  selector |= 0x01000000;
  dispatchType = (selector & 0xff000000) >> 24;
  payload = (rawPayload | (BTLAI_COND_MYHP << 24)) & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002CE010
u32 btlAICommandActorQueryMyHojo(void)
{
    BtlAction* actor;
    u32 actorId;
    u32 statusId;
    u32 active;

    actorId = scrGetIntPara(0);
    statusId = scrGetIntPara(1);
    actor = btlActionFindById(actorId & 0xfffffff);
    active = datCalcHasBuffStates(actor->unit->datUnit, statusId) != 0;
    scrSetIntReturnVal(active != 0);
    return 1;
}

// FUN_002CE090
u32 btlAICommandScriptWeaponWouldKill(void)
{
    BtlAction* action;
    BtlAction* actor;
    s32 relation;
    u32 status;
    u32 actorId;

    action = scrGetUserData();
    actorId = scrGetIntPara(0);
    actor = btlActionFindById(actorId & 0xfffffff);
    relation = datCalcCalcDamage(0, action->unit->datUnit, actor->unit->datUnit, 1, 1, 1, 0, DAT_DAMAGE_CHANNEL_HP);
    datCalcClearBuffQueue(action->unit->datUnit);
    datCalcClearBuffQueue(actor->unit->datUnit);
    status = datCalcGetHp(actor->unit->datUnit);
    scrSetIntReturnVal((s32)((status & 0xffff) + relation) <= 0);
    return 1;
}

// FUN_002ce170

u32 btlAICommandScriptHasSkillOfElement(void)

{
  BtlAction* unit;
  u32 actorId;
  u32 actionId;
  BtlAction* target;
  s32 result;

  unit = scrGetUserData();
  actorId = scrGetIntPara(0);
  actionId = scrGetIntPara(1);
  target = func_0029a210(actorId & 0xfffffff);
  result = btlAICommandPickSkillOfElement((u32)unit,(u32)target,(s16)actionId,0);
  scrSetIntReturnVal(result != -1);
  return 1;
}

// FUN_002CE210
s32 btlAICommandScriptHasCommandOfType(void) {
    u32 element;
    u32 targetId;
    BtlAction *action;

    action = scrGetUserData();
    targetId = (u32)scrGetIntPara(0);
    element = (u32)scrGetIntPara(1);
    scrSetIntReturnVal((s32)(~btlAICommandPickItemOfElement(action, btlActionFindById(targetId & 0xFFFFFFF), element, 0) != 0));
    return 1;
}

/* AI script command: MYNOMAL (kind 63). */
/* Use the low 28 bits of a valid action ID and the low 24 bits of the element argument. Report MYNOMAL to the
 * script and return 1 to the VM. Unknown affinities on unanalyzed enemies pass; barriers, counters, null, repel or
 * absorb can fail the test. */
// FUN_002ce2b0
u32 btlAICommandActorQueryMyNomal(void)
{
  u32 actorId;
  u32 rawPayload;
  BtlAction* actor;
  u32 selector;
  u32 dispatchType;
  u32 payload;
  int result;

  actorId = scrGetIntPara(0);
  rawPayload = scrGetIntPara(1);
  actor = func_0029a210(actorId & 0xfffffff);
  selector = rawPayload & 0xffffff;
  selector |= 0x3f000000;
  dispatchType = (selector & 0xff000000) >> 24;
  payload = (rawPayload | (BTLAI_COND_MYNOMAL << 24)) & 0xffffff;
  if (dispatchType == 0) {
    result = 0;
  }
  else {
    result = gBtlAiConditionTable[dispatchType].test(actor,payload);
  }
  scrSetIntReturnVal(result != 0);
  return 1;
}

// FUN_002CE380
u32 btlAICommandSetTarget(void)
{
    BtlAction *action;
    u16 available;
    u32 index;

    action = scrGetUserData();
    available = btlTargetSelectionCollectForSkill(action, NULL, action->target.specificId, 0);
    if (available == 0) {
        index = scrGetIntPara(0);
        action->target.targetedActions[0] = btlActionFindById(index & 0xfffffff);
        action->target.targetedCount = 1;
    } else if (gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0) == 0) {
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    }
    return 1;
}

// Provisional name: 'BySide': side 0/1 mapped to masks 1/2 of btlActionFindByCharIdAndStatus (absolute genus bits); the unit id returned is the action id
// FUN_002CE440
u32 btlAICommandScriptGetUnitIdBySide(void)
{
    u16 side;
    u16 id;
    BtlAction *context;

    side = scrGetIntPara(0);
    id = scrGetIntPara(1);
    context = NULL;
    switch (side) {
    case 0:
        context = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_PC, UNIT_BADSTATUS_DEAD);
        break;
    case 1:
        context = btlActionFindByCharIdAndStatus(id, UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
        break;
    }
    scrSetIntReturnVal(context->id | 0x80000000);
    return 1;
}

// FUN_002CE4E0
u32 btlAICommandScriptPickLowestHpEc(void)
{
    BtlAction* entry;
    BtlAction* selected;
    s32 excluded;
    u16 stat;
    u32 lowestStat;

    selected = NULL;
    lowestStat = 0xfffffff;
    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if (((((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0)) && (entry->unit->genus == UNIT_GENUS_EC)) &&
            ((excluded = datCalcIsDead(entry->unit->datUnit, 0)) == 0)) {
            stat = datCalcGetHp(entry->unit->datUnit);
            if (stat < lowestStat) {
                selected = entry;
                lowestStat = stat;
            }
        }
    }
    scrSetIntReturnVal(selected->id | 0x80000000);
    return 1;
}

/* AI script command: return the unit ID with its high bit set, or -1 if selection fails. On success,
 * targetedCount == 1 uses that target. Otherwise selector & 0x0e uses the injury picker on selection.entries
 * (which it can reorder in place); the other path draws an index into targetedActions. The lists can differ.
 * No null check here. */
// FUN_002CE5C0
u32 btlAICommandScriptFindWeakUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selectedUnit;
    u32 offset;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_WEAK, 0, btlCond_MYWEAK) == 1) {
        if (action->target.targetedCount == 1) {
            scrSetIntReturnVal(action->target.targetedActions[0]->id | 0x80000000);
        } else {
            if ((selector & 0xe) != 0) {
                selectedUnit = btlAICommandPickTargetByInjury(action);
            } else {
                offset = datCalcRand(action->target.targetedCount);
                selectedUnit = action->target.targetedActions[offset];
            }
            scrSetIntReturnVal(selectedUnit->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

// FUN_002CE6C0
u32 btlAICommandPickWeakCandidateGated(void)
{
    BtlAction *action;
    u32 selector;
    u32 offset;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, UNIT_BADSTATUS_DOWN, BTLAI_SELECT_WEAK, 0, btlCond_MYWEAK) == 1) {
        if (action->target.targetedCount == 1) {
            scrSetIntReturnVal(action->target.targetedActions[0]->id | 0x80000000);
        } else {
            offset = datCalcRand(action->target.targetedCount);
            scrSetIntReturnVal(action->target.targetedActions[offset]->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

// FUN_002CE7A0
u32 btlAICommandPickWeakCandidate(void)
{
    BtlAction *action;
    u32 selector;
    u32 offset;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_WEAK_DOWN, 0, btlCond_MYWEAK) == 1) {
        if (action->target.targetedCount == 1) {
            scrSetIntReturnVal(action->target.targetedActions[0]->id | 0x80000000);
        } else {
            offset = datCalcRand(action->target.targetedCount);
            scrSetIntReturnVal(action->target.targetedActions[offset]->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

// FUN_002CE880
u32 btlAICommandPickNormalCandidate(void)
{
    BtlAction *action;
    u32 selector;
    u32 offset;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            scrSetIntReturnVal(action->target.targetedActions[0]->id | 0x80000000);
        } else {
            offset = datCalcRand(action->target.targetedCount);
            scrSetIntReturnVal(action->target.targetedActions[offset]->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

// FUN_002CE960
u32 btlAICommandPickNormalCandidateGated(void)
{
    BtlAction *action;
    u32 selector;
    u32 offset;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, UNIT_BADSTATUS_DOWN, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            scrSetIntReturnVal(action->target.targetedActions[0]->id | 0x80000000);
        } else {
            offset = datCalcRand(action->target.targetedCount);
            scrSetIntReturnVal(action->target.targetedActions[offset]->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

// FUN_002CEA40
u32 btlAICommandPickNormalCandidateAlt(void)
{
    BtlAction *action;
    u32 selector;
    u32 offset;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL_DOWN, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            scrSetIntReturnVal(action->target.targetedActions[0]->id | 0x80000000);
        } else {
            offset = datCalcRand(action->target.targetedCount);
            scrSetIntReturnVal(action->target.targetedActions[offset]->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: return the unit id of a same-side unit that lacks the given buff/debuff. */
// FUN_002CEB20
u32 btlAICommandScriptFindAllyWithoutHojoUnitId(void)
{
    Battle* formation;
    u16 count;
    BtlAction* selected;
    BtlAction* action;
    u32 selector;
    u16 index;
    BtlAction* candidates[12];

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    count = btlCondCollectSideUnits(action, selector, UNIT_BADSTATUS_DEAD, 1, 1, btlCond_MYHOJO, candidates);
    if (count > 0) {
        index = 0;
        formation = gBtl;
        while (index < count) {
            if (formation->actionList.head == candidates[index]) {
                break;
            }
            index++;
        }
        if (index == count) {
            selected = candidates[datCalcRand(count)];
        } else {
            selected = formation->actionList.head;
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: return the unit id of an opposing-side unit that lacks the given buff/debuff. */
// FUN_002CEC30
u32 btlAICommandScriptFindOppWithoutHojoUnitId(void)
{
    BtlAction* action;
    u32 selector;
    u16 count;
    BtlAction* selected;
    u16 index;
    BtlAction** candidate;
    BtlAction* candidates[12];

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    count = btlCondCollectSideUnits(action, selector, UNIT_BADSTATUS_DEAD, BTL_TARGET_SIDE_OPPOSING, 1, btlCond_MYHOJO, candidates);
    if (count > 0) {
        selected = NULL;
        for (index = 0; index < count; index++) {
            candidate = &candidates[index];
            if (datCalcGetLevel((*candidate)->unit->datUnit) > 0) {
                selected = *candidate;
            }
        }
        if (selected == NULL) {
            selected = candidates[datCalcRand(count)];
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

#pragma push
/* Removing this loses btlAICommandScriptFindHighestLevelOppUnitId (MATCH nd0 -> MISMATCH nd263) - measured W161. */
#pragma opt_rebuildconditionals off
static inline u16 btlFormationGetOpposingGenus(BtlAction* action)
{
    u32 side;

    if (action->unit->genus == UNIT_GENUS_PC) {
        side = 1;
    } else {
        side = 0;
    }
    return side;
}
/* AI script command: return the unit id of the highest-level living opposing unit (random among ties). */
// FUN_002CED60
u32 btlAICommandScriptFindHighestLevelOppUnitId(void)
{
    BtlTargetSelection candidates;
    BtlAction* selected[12];
    BtlAction* action;
    u16 desired;
    u32 highest;
    u16 index;
    u16 selectedCount;
    BtlAction* candidate;
    u32 value;
    u32 desiredValue;

    action = scrGetUserData();
    desired = btlFormationGetOpposingGenus(action);
    btlTargetSelectionCollectUnits(action, &candidates, BTL_TARGET_SIDE_OPPOSING, 0, 0);
    highest = 0;
    selectedCount = 0;
    index = 0;
    desiredValue = desired;
    while (index < candidates.count) {
        candidate = candidates.entries[index];
        if (((candidate->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((candidate->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0) &&
            (candidate->unit->genus == desiredValue) &&
            (datCalcIsDead(candidate->unit->datUnit, 0) == 0)) {
            value = datCalcGetLevel(candidate->unit->datUnit);
            if (value == highest) {
                selected[selectedCount] = candidate;
                selectedCount++;
            } else if (highest < value) {
                highest = value;
                selected[0] = candidate;
                selectedCount = 1;
            }
        }
        index++;
    }
    if (selectedCount > 0) {
        value = datCalcRand(selectedCount);
        scrSetIntReturnVal(selected[value]->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}
#pragma pop

/* AI script command: return the unit id of the highest-level unit that takes the given element normally. */
// FUN_002CEF10
u32 btlAICommandScriptFindHighestLevelNomalUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* candidate;
    BtlAction* selected;
    u32 index;
    u32 level;
    u32 highestHp;
    u32 highestLevel;
    u32 hp;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            highestLevel = 0;
            highestHp = 0;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                level = datCalcGetLevel(candidate->unit->datUnit);
                if (level >= highestLevel) {
                    hp = datCalcGetHp(candidate->unit->datUnit);
                    if (highestHp < hp) {
                        selected = candidate;
                        highestHp = hp;
                    }
                    highestLevel = level;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 0xffffffff;
}

/* AI script command: return a random unit id among the units that take the element normally and have no bad status. */
// FUN_002CF070
u32 btlAICommandScriptFindRandomHealthyNomalUnitId(void)
{
    BtlAction* action;
    u32 selector;
    u16 index;
    u16 selectedCount;
    BtlAction* candidate;
    BtlAction** entry;
    BtlAction* selected[12];

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        selectedCount = 0;
        for (index = 0; index < action->target.targetedCount; index++) {
            entry = &action->target.targetedActions[index];
            candidate = *entry;
            if ((datCalcGetBadStatusNoDown(candidate->unit->datUnit) & ~UNIT_BADSTATUS_DOWN) == 0) {
                selected[selectedCount] = candidate;
                selectedCount++;
            }
        }
        if (selectedCount == 0) {
            scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
        } else {
            candidate = selected[datCalcRand(selectedCount)];
            scrSetIntReturnVal(candidate->id | 0x80000000);
        }
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 0xffffffff;
}

/* AI script command: return the unit id of the highest-level unit that nulls, repels or absorbs the given element. */
// FUN_002CF1D0
u32 btlAICommandScriptFindHighestLevelImmuneUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selectedUnit;
    BtlAction* candidate;
    u32 index;
    u32 highestLevel;
    u16 selectedCount;
    u32 level;
    BtlAction* selected[12];
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL, 1, btlAICommandNomalCheckNoGate) == 1) {
        if (action->target.targetedCount == 1) {
            selectedUnit = action->target.targetedActions[0];
        } else {
            selectedCount = 0;
            highestLevel = 0;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                level = datCalcGetLevel(candidate->unit->datUnit);
                if (level >= highestLevel) {
                    if (level == highestLevel) {
                        selected[selectedCount] = candidate;
                        selectedCount++;
                    } else {
                        highestLevel = level;
                        selected[0] = candidate;
                        selectedCount = 1;
                    }
                }
            }
            selectedUnit = selected[datCalcRand(selectedCount)];
        }
        scrSetIntReturnVal(selectedUnit->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 0xffffffff;
}

// FUN_002CF340
u32 btlAICommandScriptCountHealthyNomalUnits(void)
{
    BtlAction* action;
    u16 index;
    u16 count;
    BtlAction** entry;

    action = scrGetUserData();
    if (btlAICommandSelectCandidates(action, scrGetIntPara(0), 0, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        count = 0;
        for (index = 0; index < action->target.targetedCount; index++) {
            entry = &action->target.targetedActions[index];
            if ((datCalcGetBadStatusNoDown((*entry)->unit->datUnit) & ~UNIT_BADSTATUS_DOWN) == 0)
                count++;
        }
        scrSetIntReturnVal(count);
    } else {
        scrSetIntReturnVal(0);
    }
    return 0xffffffff;
}

/* AI script command: return the unit id of the lowest-HP unit weak to the given element (-1 if none). */
// FUN_002CF450
u32 btlAICommandScriptFindLowestHpWeakUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selected;
    BtlAction* candidate;
    u32 index;
    u32 lowestStat;
    u16 stat;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_WEAK, 0, btlCond_MYWEAK) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            lowestStat = 0xfffffff;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                stat = datCalcGetHp(candidate->unit->datUnit);
                if (stat < lowestStat) {
                    selected = candidate;
                    lowestStat = stat;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: as btlAICommandScriptFindLowestHpWeakUnitId (the lowest-HP unit weak to the given element) but only standing (not down)
 * units. */
// FUN_002CF580
u32 btlAICommandScriptFindLowestHpWeakStUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selected;
    BtlAction* candidate;
    u32 index;
    u32 lowestStat;
    u16 stat;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, UNIT_BADSTATUS_DOWN, BTLAI_SELECT_WEAK, 0, btlCond_MYWEAK) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            lowestStat = 0xfffffff;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                stat = datCalcGetHp(candidate->unit->datUnit);
                if (stat < lowestStat) {
                    selected = candidate;
                    lowestStat = stat;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: as btlAICommandScriptFindLowestHpWeakUnitId (the lowest-HP unit weak to the given element) but only units that are down. */
// FUN_002CF6B0
u32 btlAICommandScriptFindLowestHpWeakDwUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selected;
    BtlAction* candidate;
    u32 index;
    u32 lowestStat;
    u16 stat;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_WEAK_DOWN, 0, btlCond_MYWEAK) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            lowestStat = 0xfffffff;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                stat = datCalcGetHp(candidate->unit->datUnit);
                if (stat < lowestStat) {
                    selected = candidate;
                    lowestStat = stat;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

// FUN_002cf7e0

u32 btlAICommandScriptFindSkillOfElement(void)
{
  BtlAction* unit;
  u32 selector;
  u32 actionId;
  u32 mode;
  BtlAction* target;
  s32 result;

  unit = scrGetUserData();
  selector = scrGetIntPara(0);
  actionId = scrGetIntPara(1);
  mode = scrGetIntPara(2);
  target = func_0029a210(selector & 0xfffffff);
  result = btlAICommandPickSkillOfElement((u32)unit,(u32)target,(s16)actionId,mode);
  scrSetIntReturnVal(result);
  return 1;
}

// FUN_002cf890

u32 btlAICommandScriptFindItemOfElement(void)
{
  BtlAction* unit;
  u32 selector;
  u32 actionId;
  u32 mode;
  BtlAction* target;
  s32 result;

  unit = scrGetUserData();
  selector = scrGetIntPara(0);
  actionId = scrGetIntPara(1);
  mode = scrGetIntPara(2);
  target = func_0029a210(selector & 0xfffffff);
  result = btlAICommandPickItemOfElement(unit, target, actionId, mode);
  scrSetIntReturnVal(result);
  return 1;
}

// FUN_002cf940

u32 btlAICommandScriptCollectSkills(void)
{
  BtlAction* unit;
  u32 selector;
  u32 actionId;
  u32 mode;
  BtlAction* target;
  s32 result;

  unit = scrGetUserData();
  selector = scrGetIntPara(0);
  actionId = scrGetIntPara(1);
  mode = scrGetIntPara(2);
  target = func_0029a210(selector & 0xfffffff);
  result = btlAICommandPickAttackSkill(unit,target,actionId,mode);
  scrSetIntReturnVal(result);
  return 1;
}

// FUN_002CF9F0
u32 btlAICommandScriptGetWeaponElement(void)
{
    BtlAction* action;
    s16 result;

    action = scrGetUserData();
    result = datCalcGetSkillAttribute(action->unit->datUnit, 0);
    scrSetIntReturnVal(result);
    return 1;
}

// FUN_002CFA40
u32 btlAICommandScriptPickLowestHpPc(void)
{
    BtlAction* entry;
    BtlAction* selected;
    s32 excluded;
    u16 stat;
    u32 lowestStat;

    selected = NULL;
    lowestStat = 0xfffffff;
    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if (((((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0)) && (entry->unit->genus == UNIT_GENUS_PC)) &&
            ((excluded = datCalcIsDead(entry->unit->datUnit, 0)) == 0)) {
            stat = datCalcGetHp(entry->unit->datUnit);
            if (stat < lowestStat) {
                selected = entry;
                lowestStat = stat;
            }
        }
    }
    scrSetIntReturnVal(selected->id | 0x80000000);
    return 1;
}

/* AI script command: return the unit id of the lowest-HP unit that takes the given element normally (-1 if none). */
// FUN_002CFB20
u32 btlAICommandScriptFindLowestHpNomalUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selected;
    BtlAction* candidate;
    u32 index;
    u32 lowestStat;
    u16 stat;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            lowestStat = 0xfffffff;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                stat = datCalcGetHp(candidate->unit->datUnit);
                if (stat < lowestStat) {
                    selected = candidate;
                    lowestStat = stat;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: as btlAICommandScriptFindLowestHpNomalUnitId (the lowest-HP unit that takes the given element normally) but only standing
 * units. */
// FUN_002CFC50
u32 btlAICommandScriptFindLowestHpNomalStUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selected;
    BtlAction* candidate;
    u32 index;
    u32 lowestStat;
    u16 stat;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, UNIT_BADSTATUS_DOWN, BTLAI_SELECT_NOMAL, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            lowestStat = 0xfffffff;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                stat = datCalcGetHp(candidate->unit->datUnit);
                if (stat < lowestStat) {
                    selected = candidate;
                    lowestStat = stat;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: as btlAICommandScriptFindLowestHpNomalUnitId (the lowest-HP unit that takes the given element normally) but only units that
 * are down. */
// FUN_002CFD80
u32 btlAICommandScriptFindLowestHpNomalDwUnitId(void)
{
    BtlAction* action;
    u32 selector;
    BtlAction* selected;
    BtlAction* candidate;
    u32 index;
    u32 lowestStat;
    u16 stat;
    BtlAction** entry;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    if (btlAICommandSelectCandidates(action, selector, 0, BTLAI_SELECT_NOMAL_DOWN, 0, btlCond_MYNOMAL) == 1) {
        if (action->target.targetedCount == 1) {
            selected = action->target.targetedActions[0];
        } else {
            selected = NULL;
            lowestStat = 0xfffffff;
            for (index = 0; index < action->target.targetedCount; index++) {
                entry = &action->target.targetedActions[index];
                candidate = *entry;
                stat = datCalcGetHp(candidate->unit->datUnit);
                if (stat < lowestStat) {
                    selected = candidate;
                    lowestStat = stat;
                }
            }
        }
        scrSetIntReturnVal(selected->id | 0x80000000);
    } else {
        scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    }
    return 1;
}

/* AI script command: return the unit id of the selected target if it is an enemy unit, else a random living enemy
 * unit. */
// Provisional name: 'SelectedOrRandom': the selected target of the head action vs a random enemy; never ran, read from the body
// FUN_002CFEB0
u32 btlAICommandScriptFindSelectedOrRandomEcUnitId(void)
{
    BtlAction* selected;
    BtlAction* candidate;
    DatUnit* candidateData;
    u16 selectedCount;
    BtlAction* candidates[12];

    selected = btlTargetSelectionFindActionByUid(btlActionSelection(scrGetUserData()));
    if ((selected == NULL) || (selected->unit->genus != UNIT_GENUS_EC)) {
        selectedCount = 0;
        for (candidate = gBtl->actionList.tail; candidate != NULL; candidate = candidate->prev) {
            if (((candidate->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((candidate->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0) &&
                (candidate->unit->genus == UNIT_GENUS_EC)) {
                candidateData = candidate->unit->datUnit;
                if ((candidateData == NULL) || (datCalcIsDead(candidateData, 0) == 0)) {
                    candidates[selectedCount] = candidate;
                    selectedCount++;
                }
            }
        }
        selected = candidates[datCalcRand(selectedCount)];
    }
    scrSetIntReturnVal(selected->id | 0x80000000);
    return 1;
}

/* AI script command: return the first element of the acting unit's weapon/skills that the given unit is weak to (-1
 * if none). */
// FUN_002CFFC0
u32 btlAICommandScriptFindElementTargetIsWeakTo(void)
{
    BtlAction* target;
    BtlAction* actorAction;
    BtlUnit* actor;
    u32 selector;
    u32 count;
    u16* ids;
    u32 i;
    u16 id;
    s16 option;
    u32 flags;

    actorAction = scrGetUserData();
    selector = scrGetIntPara(0);
    target = btlActionFindById(selector & 0xfffffff);
    actor = actorAction->unit;
    option = datCalcGetSkillAttribute(actor->datUnit, 0);
    flags = datCalcGetUnitElementAffinity(target->unit->datUnit, option);
    if ((flags & AFFINITY_WEAK) != 0) {
        scrSetIntReturnVal((s32)option);
        return 1;
    }
    count = (u16)datCalcGetUnitSkillSlotCount(actor->datUnit);
    ids = datCalcGetUnitSkills(actor->datUnit);
    for (i = 0; i < count; i++) {
        id = ids[i];
        if ((id != 0) && (id < 0x1d0)) {
            option = datCalcGetSkillAttribute(actor->datUnit, id);
            flags = datCalcGetUnitElementAffinity(target->unit->datUnit, option);
            if ((flags & AFFINITY_WEAK) != 0) {
                scrSetIntReturnVal((s32)option);
                return 1;
            }
        }
    }
    scrSetIntReturnVal(BTLAI_SEARCH_NOT_FOUND);
    return 1;
}

/* AI script command: as btlAICommandScriptFindSelectedOrRandomEcUnitId (the selected target if it is an enemy unit, else a random living enemy unit)
 * for the current head action's selection. */
// FUN_002D0150
u32 btlAICommandScriptFindHeadSelectedOrRandomEcUnitId(void)
{
    BtlAction* selected;
    BtlAction* candidate;
    DatUnit* candidateData;
    u16 selectedCount;
    BtlAction* candidates[12];

    scrGetUserData();
    selected = btlTargetSelectionFindActionByUid(btlActionSelection(gBtl->actionList.head));
    if ((selected == NULL) || (selected->unit->genus != UNIT_GENUS_EC)) {
        selectedCount = 0;
        for (candidate = gBtl->actionList.tail; candidate != NULL; candidate = candidate->prev) {
            if (((candidate->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((candidate->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0) &&
                (candidate->unit->genus == UNIT_GENUS_EC)) {
                candidateData = candidate->unit->datUnit;
                if ((candidateData == NULL) || (datCalcIsDead(candidateData, 0) == 0)) {
                    candidates[selectedCount] = candidate;
                    selectedCount++;
                }
            }
        }
        selected = candidates[datCalcRand(selectedCount)];
    }
    scrSetIntReturnVal(selected->id | 0x80000000);
    return 1;
}

/* AI script command: return the unit id of the lowest-HP enemy unit the acting unit has an attack for (else the
 * lowest-HP enemy). */
// FUN_002D0270
u32 btlAICommandScriptFindLowestHpEcWithAttackUnitId(void)
{
    BtlAction* context;
    BtlAction* candidate;
    BtlAction* fallbackSelected;
    BtlAction* preferredSelected;
    u32 fallbackLowest;
    u32 preferredLowest;
    BtlUnit* unit;
    u32 hp;

    context = scrGetUserData();
    fallbackSelected = NULL;
    fallbackLowest = 0xfffffff;
    preferredSelected = NULL;
    preferredLowest = fallbackLowest;
    for (candidate = gBtl->actionList.tail; candidate != NULL; candidate = candidate->prev) {
        if (((candidate->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((candidate->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0)) {
            unit = candidate->unit;
            if ((unit->genus == UNIT_GENUS_EC) && (datCalcIsDead(unit->datUnit, 0) == 0)) {
                hp = datCalcGetHp(unit->datUnit) & 0xffff;
                if ((hp < preferredLowest) && (btlAICommandPickAttackSkill(context, candidate, 0, 0) >= 0)) {
                    preferredSelected = candidate;
                    preferredLowest = hp;
                }
                if (hp < fallbackLowest) {
                    fallbackSelected = candidate;
                    fallbackLowest = hp;
                }
            }
        }
    }
    if (preferredSelected != NULL)
        scrSetIntReturnVal(preferredSelected->id | 0x80000000);
    else
        scrSetIntReturnVal(fallbackSelected->id | 0x80000000);
    return 1;
}

/* AI script command: return the unit id of the lowest-HP party unit within an HP range and with the given status (-1
 * if none). */
// Provisional name: 'InRange': the HP range test and the 3 parameters are read from the body only; never ran
// FUN_002D03E0
u32 btlAICommandScriptFindLowestHpPcInRangeUnitId(void)
{
  u32 storedHp;
  u32 maximumHp;
  s32 minimumHp;
  s32 maximumPercent;
  BtlAction* current;
  BtlAction* best;
  u32 hp;
  u32 bestHp;
  s32 statusMask;
  u16 flags;
  DatUnit* unitData;
  s32 allowDead;

  minimumHp = scrGetIntPara(0);
  maximumPercent = scrGetIntPara(1);
  statusMask = scrGetIntPara(2);
  best = NULL;
  bestHp = 0x0FFFFFFF;
  current = gBtl->actionList.tail;
  allowDead = statusMask & UNIT_BADSTATUS_DEAD;
  for (; current != NULL; current = current->prev) {
    flags = current->activeFlags;
    if ((flags & 1) == 0)
      continue;
    if ((flags & 8) == 0)
      continue;
    if (current->unit->genus != UNIT_GENUS_PC)
      continue;
    if ((allowDead == 0) && (datCalcIsDead(current->unit->datUnit, 0) != 0))
      continue;
    hp = datCalcGetHp(current->unit->datUnit) & 0xFFFF;
    if ((u32)minimumHp > hp)
      continue;
    unitData = current->unit->datUnit;
    storedHp = unitData->hp;
    maximumHp = (u32)(datCalcGetMaxHp(unitData) & 0xFFFF);
    if ((u32)storedHp * 0x64 > maximumHp * (u32)maximumPercent)
      continue;
    if ((statusMask != 0) && (datCalcChkBadStatus(current->unit->datUnit, statusMask) == 0))
      continue;
    if (hp >= bestHp)
      continue;
    best = current;
    bestHp = hp;
  }
  if (best != NULL) {
    scrSetIntReturnVal(best->id | 0x80000000);
  } else {
    scrSetIntReturnVal(-1);
  }
  return 1;
}

/* AI script command: use the given summon skill with up to three summon ids. */
// FUN_002D05C0
u32 btlAICommandScriptSetSummonSkillAction(void)
{
    BtlAction* action;
    u16 skillId;
    s32 result;

    action = scrGetUserData();
    action->target.specificId = scrGetIntPara(0);
    skillId = action->target.specificId;
    switch (skillId) {
    case SKILL_SUMMON_132:
    case SKILL_SUMMON:
        action->target.commandId = BTL_COMMAND_WAIT_08;
        btlBoss1A8QueueSummonSceneA(action);
        break;
    case SKILL_SUMMON_133:
        action->target.commandId = BTL_COMMAND_WAIT_08;
        btlBoss1A8QueueSummonSceneB(action);
        break;
    default:
        action->target.commandId = BTL_COMMAND_SUMMON;
        break;
    }
    action->target.summonIds[0] = scrGetIntPara(1);
    action->target.summonIds[1] = scrGetIntPara(2);
    action->target.summonIds[2] = scrGetIntPara(3);
    result = gBtlAiPickTable[BTLAI_PICK_MYAI].callback(action, 0);
    if (result == 0) {
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    }
    return 1;
}

// Provisional name: queues the Chariot + Justice extra-unit (char 0x115) voice scene (the pair btlBossElizabeth.c queues for that unit) and sets commandId WAIT_08; which boss script uses command 329 is unknown and it never ran
// FUN_002D06E0
u32 btlAICommandScriptQueueBoss1A4Char115Scene(void)
{
    BtlAction* action;

    btlBoss1A4QueueChar115Scene();
    action = scrGetUserData();
    action->target.commandId = BTL_COMMAND_WAIT_08;
    return 1;
}

// FUN_002D0720
u32 btlAICommandScriptQueueBoss1A4SceneB(void)
{
    BtlAction* action;

    btlBoss1A4QueueSceneB();
    action = scrGetUserData();
    action->target.commandId = BTL_COMMAND_WAIT_08;
    return 1;
}

/* AI script command: boss-specific action word (0x16b Hermit / 0x126 Erebus) with the script argument, then MYAI
 * pick. */
// Provisional name: per-encounter action word (Hermit 0x1a5: SKILL_CHARGE + btlBoss1A5SetSpecialState(selector); Erebus 0x1b4: SKILL_DARK_EMBRACE + btlBoss1B4SetSpecialState(selector)) then the MYAI pick; what the selector argument and the paired readiness query (QueryBossActionReady) mean is not decoded
// FUN_002D0760
u32 btlAICommandScriptSetBossSpecialAction(void)
{
    BtlAction* action;
    u32 selector;
    u16 encounterId;
    s32 result;

    action = scrGetUserData();
    selector = scrGetIntPara(0);
    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId) {
    case BTLENCOUNT_HERMIT:
        btlAICommandSetCommandFromWord(action, &action->target, SKILL_CHARGE);
        btlBoss1A5SetSpecialState(selector);
        break;
    case BTLENCOUNT_EREBUS:
        btlAICommandSetCommandFromWord(action, &action->target, SKILL_DARK_EMBRACE);
        btlBoss1B4SetSpecialState(selector);
        break;
    }
    result = gBtlAiPickTable[BTLAI_PICK_MYAI].callback(action, 0);
    if (result == 0) {
        gBtlAiPickTable[BTLAI_PICK_AI].callback(action, 0);
    }
    return 1;
}

// FUN_002D0860
u32 btlAICommandScriptQueryBossActionReady(void)
{
    u16 encounterId;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId) {
    case BTLENCOUNT_HERMIT:
        scrSetIntReturnVal(btlBoss1A5GetSpecialState() != 0);
        break;
    case BTLENCOUNT_EREBUS:
        scrSetIntReturnVal(btlBoss1B4GetSpecialState() != 0);
        break;
    }
    return 1;
}

// FUN_002D08E0
u32 btlAICommandScriptSpawnChild(void)
{
    BtlAction *action;
    u32 childKey;
    u32 actionCode;

    action = scrGetUserData();
    childKey = scrGetIntPara(0);
    actionCode = scrGetIntPara(1);
    btlUnitInitPersona(action->unit, childKey);
    btlAICommandSetCommandFromWord(action, &action->target, (u16)actionCode);
    return 1;
}


// Provisional name: 'BossVoiceCueId': returns the 1B0 cue id or 7; the other encounters' value 7 is unexplained
// FUN_002D0970
u32 btlAICommandScriptGetBossVoiceCueId(void)
{
    if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_UNKNOWN_1B0) {
        scrSetIntReturnVal(btlBoss1B0GetVoiceCueId());
    } else {
        scrSetIntReturnVal(7);
    }
    return 1;
}

// Provisional name: 'BossPersonaChange': picks the least-used party unit then commandId 5 (Persona changed); only encounter 0x1b0
// FUN_002D09D0
u32 btlAICommandScriptSetBossPersonaChangeAction(void)
{
    BtlAction* action;

    action = scrGetUserData();
    if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_UNKNOWN_1B0) {
        btlBoss1B0PickLeastUsedPc(action);
    }
    action->target.commandId = BTL_COMMAND_PERSONA_CHANGED;
    return 1;
}



























#pragma opt_loop_invariants reset
#pragma opt_loop_invariants reset

#pragma push
#pragma opt_loop_invariants off
// FUN_002d0a30
u32 btlAIScriptSetAttackSkill(void)
{
  BtlAction* action;
  u32 index = 0;
  u8 flags;
  action = scrGetUserData();
  index = scrGetIntPara(0);
  flags = gBtlSkillTable[index].flags;
  if ((flags & 2) == 0) {
    K_Assert("btlAIScript.c",0x118b);
  }
  action->target.commandId = BTL_COMMAND_ATTACK;
  action->target.specificId = index;
  return 1;
}

// FUN_002d0ac0

u32 btlAICommandScriptQueryBossFlag(void)

{
  u32 result = 0;
  
  result = btlGetBossFlag();
  scrSetIntReturnVal(result != 0);
  return 1;
}





// FUN_002d0af0
u32 btlAICommandScriptSetBossSkillAction(void)
{
  BtlAction* unit;
  s16 selector;
  s32 result;
  unit = scrGetUserData();
  selector = scrGetIntPara(0);
  result = btlBoss1A6QueueAttackScene(unit,selector);
  if (result != 0) {
    unit->target.commandId = BTL_COMMAND_WAIT_08;
    result = gBtlAiPickTable[BTLAI_PICK_MYAI].callback(unit, 0);
    if (result == 0) {
      gBtlAiPickTable[BTLAI_PICK_AI].callback(unit, 0);
    }
  }
  return 1;
}
#pragma pop

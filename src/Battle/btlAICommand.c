#include "Battle/btlEffect.h"
#include "rw/std/stdlib.h"
#include "Battle/btlSkillData.h"
#include "include_asm.h"
#include "Battle/btlFormation.h"
#include "Battle/btlAction.h"
#include "Battle/btlFade.h"
#include "Battle/btlUnit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/battle.h"
#include "Battle/btlVoice.h"
#include "Battle/btlCallsCommon.h"
#include "Main/g_data.h"
#include "Battle/btlBoss.h"
#include "Script/scrTraceCode.h"
#include "Battle/btlEffectTwinTypes.h"
#include "h_pad.h"
#include "Kosaka/k_assert.h"
#include "Battle/btlAICommand.h"
#include "GameIds/elementIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "GameIds/itemIds.h"
#include "GameIds/aiPickIds.h"
#include "GameIds/btlCommandIds.h"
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
typedef struct FormationUpdateResult {
  u32 flags;
  s32 state;
  u16 value0;
  u16 value1;
  u16 value2;
  u16 value3;
  u32 value4;
} FormationUpdateResult;
extern u32 func_003005e0();
extern u32 datCalcHasBuffStates();
#pragma ali08860
typedef s32 (*BtlAiConditionTest)(BtlAction* action, u32 conditionValue);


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
u32 btlCond_MYID(BtlAction* action, u32 conditionValue);
extern u32 btlAICommandNomalCheck(BtlAction* action, s32 element, int flag);
extern u32 btlCond_MYHOJO(BtlAction* action, u32 selector);
typedef struct BtlTargetRank
{
    BtlAction* action;
    f32 ratio;
} BtlTargetRank;
extern u8 gBtlAiCandidateRankWeights[];
// The caller passes two 32-bit resource identifiers.

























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
/* W357 measured btlEffectDrawUnitHpGauge (002bce10): opt_lifetimes on nd332/592B -> nd130/584B; window 592B. */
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


// FUN_002C2B20
s32 btlCond_MYABLESKIL(BtlAction* action, u32 option)
{
    BtlUnit* unit;
    u16 skill;

    skill = option;
    if (skill >= SKILL_COUNT) {
        K_Assert("btlAICommand.c", 0x468);
    }
    unit = action->unit;
    if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
        return 0;
    }
    if (func_003005e0(unit->datUnit, skill) == 0) {
        return 0;
    }
    return datCalcGetSkillUsability(unit->datUnit, skill) == 0;
}
#pragma push
/* Removing this loses FUN_002c2be0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2BE0
s32 btlCond_ENWEAK_PAI(BtlAction *action, u32 value) {
    u32 shift;
    if (((action))->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, value, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, BTLAI_MATCH_CHECK_BARRIER | BTLAI_MATCH_SKIP_UNKNOWN, btlCond_MYWEAK);
}
#pragma pop

#pragma push
/* Removing this loses btlCond_ENWEAK_ST_PAI (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2C40
s32 btlCond_ENWEAK_ST_PAI(BtlAction *action, u32 value) {
    u32 shift;
    if (((action))->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, value, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, BTLAI_MATCH_CHECK_BARRIER | BTLAI_MATCH_SKIP_UNKNOWN, btlCond_MYWEAK);
}
#pragma pop

#pragma push
/* Removing this loses FUN_002c2ca0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2CA0
s32 btlCond_ENWEAK_DW_PAI(BtlAction* action, u32 value)
{
  u32 shift;

  if (action->unit->genus == UNIT_GENUS_PC) {
      shift = 1;
  } else {
      shift = 0;
  }
  return (int)btlAICommandAnySideUnitMatches(action, value, (u32)(1 << (shift & 0xffff) & 0xffff), UNIT_BADSTATUS_DEAD, BTLAI_MATCH_REQUIRE_DOWN | BTLAI_MATCH_CHECK_BARRIER | BTLAI_MATCH_SKIP_UNKNOWN, btlCond_MYWEAK);
}
#pragma pop

/* AI condition MYATTRSKIL: true when the unit's weapon attack or any usable skill has the attribute `option` (checks
 * the weapon attribute first, then each skill the unit can use). */
// FUN_002C2D00
u32 btlCond_MYATTRSKIL(BtlAction* action, u32 option)
{
    BtlUnit* unit;
    s16 current;
    u32 result;
    s32 count;
    u16* skills;
    u16 index;
    u16* entry;
    BtlUnit* other;
    u32 usable;
    u16 skill;

    unit = action->unit;
    current = datCalcGetSkillAttribute(unit->datUnit, 0);
    if (current == option) {
        result = 1;
    } else {
        count = (u16)datCalcGetUnitSkillSlotCount(unit->datUnit);
        skills = datCalcGetUnitSkills(unit->datUnit);
        index = 0;
        count = (u16)count;
        while (index < count) {
            entry = &skills[index];
            if ((*entry != 0) && (*entry < SKILL_ACTIVE_COUNT)) {
                current = datCalcGetSkillAttribute(unit->datUnit, *entry);
                if (current == option) {
                    skill = *entry;
                    if (skill >= SKILL_COUNT) {
                        K_Assert("btlAICommand.c", 0x468);
                    }
                    other = action->unit;
                    if (datCalcChkBadStatus(other->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
                        usable = 0;
                    } else if (func_003005e0(other->datUnit, skill) == 0) {
                        usable = 0;
                    } else if (datCalcGetSkillUsability(other->datUnit, skill) != 0) {
                        usable = 0;
                    } else {
                        usable = 1;
                    }
                    if (usable) {
                        return 1;
                    }
                }
            }
            index++;
        }
        result = 0;
    }
    return result;
}

/* W416 triage: retail offsets 0xF4/0xF8 and ours have the same 0x18 extension pair; layout-only, no width edit retained. */
#pragma push
#pragma opt_loop_invariants on
/* measured: btlAICommandNomalCheck nd 56 -> 0 with loop invariants on (the three skill ids and the limit stay in registers across the scan). */
// FUN_002C2ED0
u32 btlAICommandNomalCheck(BtlAction* action, s32 element, int flag)
{
    BtlUnit* unit;
    s32 elementFlags;
    s32 skillCount;
    u16* skills;
    u16 index;

    unit = action->unit;
    if (unit->genus == UNIT_GENUS_EC && btlAnalyzeIsElementKnown(action, (s16)element) == 0 && datIsCharIdBitSet(unit->charId) == 0) {
        return 1;
    }
    elementFlags = datCalcGetElementBit(element);
    if (flag == 1 && (elementFlags & ELEMENT_MASK_NO_DAMAGE) == 0) {
        if ((elementFlags & ELEMENT_MASK_PHYSICAL) != 0) {
            if ((s8)datCalcGetBuffLevel(unit->datUnit, DAT_BUFF_TETRAKARN) > 0) {
                return 0;
            }
        } else if ((elementFlags & ELEMENT_BIT(ELEMENT_ALMIGHTY)) == 0 && (s8)datCalcGetBuffLevel(unit->datUnit, DAT_BUFF_MAKARAKARN) > 0) {
            return 0;
        }
    }
    if ((elementFlags & ELEMENT_MASK_PHYSICAL) != 0) {
        if (unit->genus == UNIT_GENUS_EC) {
            if ((unit->datUnit->flags & UNIT_FLAG_HAS_COUNTER) != 0) {
                return 0;
            }
        } else {
            skillCount = (u16)datCalcGetUnitSkillSlotCount(unit->datUnit);
            skills = datCalcGetUnitSkills(unit->datUnit);
            index = 0;
            skillCount = (u16)skillCount;
            for (; index < skillCount; index++) {
                switch (skills[index]) {
                case SKILL_COUNTER:
                case SKILL_COUNTERSTRIKE:
                case SKILL_HIGH_COUNTER:
                    return 0;
                }
            }
        }
    }
    return !((datCalcGetUnitElementAffinity(unit->datUnit, element) & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB)) != 0);
}
#pragma pop

// FUN_002C30F0
u32 btlCond_MYNOMAL(BtlAction* action, u32 skillId)
{
    return btlAICommandNomalCheck(action, skillId, 1);
}

// FUN_002C3120
u32 btlAICommandNomalCheckNoGate(BtlAction* action, u32 skillId)
{
    return btlAICommandNomalCheck(action, skillId, 0);
}

#pragma push
/* Removing this loses FUN_002c3150 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C3150
s32 btlCond_ENNOMAL(BtlAction *action, u32 value) {
    u32 shift;
    if (((action))->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, value, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, BTLAI_MATCH_CHECK_BARRIER | BTLAI_MATCH_ACCEPT_UNKNOWN, btlCond_MYNOMAL);
}
#pragma pop

#pragma push
/* Removing this loses btlCond_ENNOMAL_ST (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C31B0
s32 btlCond_ENNOMAL_ST(BtlAction *action, u32 value) {
    u32 shift;
    if (((action))->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, value, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, BTLAI_MATCH_CHECK_BARRIER | BTLAI_MATCH_ACCEPT_UNKNOWN, btlCond_MYNOMAL);
}
#pragma pop

#pragma push
/* Removing this loses FUN_002c3210 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C3210
s32 btlCond_ENNOMAL_DW(BtlAction* action, u32 value)
{
  u32 shift;

  if (action->unit->genus == UNIT_GENUS_PC) {
      shift = 1;
  } else {
      shift = 0;
  }
  return (int)btlAICommandAnySideUnitMatches(action, value, (u32)(1 << (shift & 0xffff) & 0xffff), UNIT_BADSTATUS_DEAD, BTLAI_MATCH_REQUIRE_DOWN | BTLAI_MATCH_CHECK_BARRIER | BTLAI_MATCH_ACCEPT_UNKNOWN, btlCond_MYNOMAL);
}
#pragma pop

// FUN_002C3270
s32 btlCond_ANALYZE(BtlAction* action)
{
  u32 analysisFlag = 0;
  if (action->unit->genus != UNIT_GENUS_EC) {
    return 0;
  }
  analysisFlag = datIsCharIdBitSet(action->unit->charId);
  return analysisFlag != 0;
}

// FUN_002C32C0
u32 btlCond_DOWN(BtlAction* action)
{
    return !(action->unit->datUnit->flags & UNIT_FLAG_NO_KNOCKDOWN);
}

// FUN_002C32E0
u32 btlCond_SLIP(BtlAction* action)
{
    return !(action->unit->datUnit->flags & UNIT_FLAG_NO_STUMBLE);
}

#pragma push
/* Removing this loses btlCond_ENOVERLV (MATCH nd0 -> MISMATCH nd148) - measured W161. */
#pragma opt_rebuildconditionals off
/* AI condition ENOVERLV (kind 70): true when an active unit of the opposing genus is at least `levelGap` levels above
 * the acting unit. */
// FUN_002C3300
u32 btlCond_ENOVERLV(BtlAction *action, u32 levelGap)
{
    u32 shift;
    u32 genus;
    u32 current;
    BtlAction *entry;
    u32 candidate;

    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    genus = (u16)shift;
    current = (u8)datCalcGetLevel(action->unit->datUnit);
    entry = gBtl->actionList.tail;
    genus = (u16)genus;
    while (entry != NULL) {
        if (((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0) && entry->unit->genus == genus) {
            candidate = (u8)datCalcGetLevel(entry->unit->datUnit);
            if (candidate >= current && candidate - current >= levelGap) {
                return 1;
            }
        }
        entry = entry->prev;
    }
    return 0;
}
#pragma pop

// FUN_002c3400

u32 btlCond_MYHOJO(BtlAction* action, u32 selector)
{
  return datCalcHasBuffStates(action->unit->datUnit) != 0;
}

/* Gathers the candidate targets of an AI pick into action->selection: bit 0x20 of `options` collects every unit of
 * side 2, otherwise the targets of the current skill (btlTargetSelectionCollectForSkill); each candidate is then
 * filtered by `predicate`, `excludedFlags` and the other option bits; returns 1 when at least one candidate is left,
 * `rejectedResult` otherwise. */
// FUN_002C3430
u32 btlAICommandSelectCandidates(BtlAction *action, u32 selector, u32 excludedFlags, u16 options, int rejectedResult,
    FormationPredicate predicate)
{
    BtlAction *candidates[12];
    BtlAction *candidate;
    BtlUnit *unit;
    u16 index;
    u16 candidateCount;
    u32 loopFlags;
    u32 requireFlag;
    u32 requireActive;
    u32 requireOrder;
    u16 flags;

    flags = options;
    if ((flags & BTLAI_SELECT_OPPOSING_SIDE) != 0) {
        btlTargetSelectionCollectUnits(action, &action->selection, BTL_TARGET_SIDE_OPPOSING, 0, 0);
    } else if (btlTargetSelectionCollectForSkill(action, &action->selection, action->target.specificId, 0) != 0) {
        u16 initialIndex;

        for (initialIndex = 0; initialIndex < action->selection.count; initialIndex++) {
            BtlAction **entry = &action->selection.entries[initialIndex];

            action->target.targetedActions[initialIndex] = *entry;
        }
        action->target.targetedCount = action->selection.count;
        return 1;
    }

    candidateCount = 0;
    index = 0;
    loopFlags = options;
    requireFlag = loopFlags & BTLAI_SELECT_REQUIRE_DOWN;
    requireActive = loopFlags & BTLAI_SELECT_REQUIRE_KNOWN_WEAKNESS;
    requireOrder = loopFlags & BTLAI_SELECT_REQUIRE_ATTACK_SKILL;
    while (index < action->selection.count) {
        BtlAction **entry = &action->selection.entries[index];

        candidate = *entry;
        if ((candidate->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
            unit = candidate->unit;
            if ((loopFlags == 0 ||
                 ((requireFlag == 0 || datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) != 0) &&
                  (requireActive == 0 || unit->genus != UNIT_GENUS_EC ||
                   btlAnalyzeIsElementKnown(candidate, (s16)selector) != 0 ||
                   datIsCharIdBitSet(unit->charId) != 0) &&
                  (requireOrder == 0 || btlAICommandPickAttackSkill(action, candidate, 0, 0) >= 0))) &&
                datCalcChkBadStatus(unit->datUnit, excludedFlags) == 0 &&
                predicate(candidate, selector) != rejectedResult) {
                candidates[candidateCount] = candidate;
                candidateCount++;
            }
        }
        index++;
    }

    if (candidateCount == 0) {
        if ((flags & BTLAI_SELECT_FAIL_IF_NONE) != 0) {
            return 0;
        }
        return btlAICommandPickAi(action, selector);
    }

    if ((flags & BTLAI_SELECT_ALL_CANDIDATES) == 0) {
        u16 chosenIndex;

        chosenIndex = 0;
        if (candidateCount > 1) {
            chosenIndex = datCalcRand(candidateCount);
        }
        action->target.targetedActions[0] = candidates[chosenIndex];
        action->target.targetedCount = 1;
    } else {
        u16 copyIndex;

        for (copyIndex = 0; copyIndex < candidateCount; copyIndex++) {
            BtlAction **slot = &action->target.targetedActions[copyIndex];

            *slot = candidates[copyIndex];
        }
        action->target.targetedCount = candidateCount;
    }
    return 1;
}

#pragma push
#pragma opt_loop_invariants on
/* measured: btlAICommandPickAi nd 58 -> 19 with loop invariants on, 19 -> 0 with the spelling `(s32)sortCount - 1` and lifetimes on (the sort cursor keeps its own register). */
#pragma opt_lifetimes on
/* A nonzero BtlSkillData.kind copies all entries, even for an empty list. Single-target selection commits a
 * singleton directly. For 2-4 candidates, eligible EC damage against only PCs tries weighted descending
 * HP/maxHP ranks; otherwise draw by count. An empty single-target list can reach datCalcRand(0). */
// FUN_002C3770
u32 btlAICommandPickAi(BtlAction* action, u32 selector)
{
    u16 classification;
    u16 copyIndex;
    s32 candidateCount;
    s32 uniform;
    u16 scanIndex;
    u8 effectKind;
    u16 candidateIndex;
    s32 sortCount;
    BtlAction** entry;
    BtlAction* candidateAction;
    u32 maxHp;
    u32 currentHp;
    BtlTargetRank ranks[12];
    s32 swapped;
    f32 leftRatio;
    BtlAction* leftAction;
    u16 totalWeight;
    u16 weightedIndex;
    u16 randomWeight;
    s32 skillOffset;

    classification = btlTargetSelectionCollectForSkill(action, &action->selection, action->target.specificId, 0);
    if (classification != 0) {
        for (copyIndex = 0; copyIndex < action->selection.count; copyIndex++) {
            action->target.targetedActions[copyIndex] = action->selection.entries[copyIndex];
        }
        action->target.targetedCount = action->selection.count;
        return 1;
    }
    candidateCount = action->selection.count;
    uniform = 1;
    if (candidateCount == 1) {
        action->target.targetedActions[0] = action->selection.entries[0];
        action->target.targetedCount = 1;
    } else {
        if (action->unit->genus == UNIT_GENUS_EC) {
            for (scanIndex = 0; scanIndex < candidateCount; scanIndex++) {
                if (action->selection.entries[scanIndex]->unit->genus != UNIT_GENUS_PC) {
                    break;
                }
            }
            if (scanIndex == candidateCount) {
                uniform = 0;
            }
        }
        skillOffset = action->target.specificId * sizeof(BtlSkillData);
        effectKind = ((BtlSkillData*)(skillOffset + (s32)gBtlSkillTable))->effectKind; /* addu order: typed [id] and the inline id * 0x2c + base sum compile base-first (2 words differ); an offset local first is exact */
        switch (effectKind) {
        case 1:
        case BTL_SKILL_EFFECT_REDUCE_TO_POWER:
        case BTL_SKILL_EFFECT_DAMAGE_FIXED:
        case BTL_SKILL_EFFECT_DAMAGE_PERCENT_CURRENT:
        case BTL_SKILL_EFFECT_DAMAGE_PERCENT_MAX:
        case BTL_SKILL_EFFECT_DRAIN_FORMULA:
        case BTL_SKILL_EFFECT_DRAIN_FIXED:
        case BTL_SKILL_EFFECT_DAMAGE_SPLIT:
        case BTL_SKILL_EFFECT_ALL_OUT:
            break;
        default:
            uniform = 1;
            break;
        }
        if (uniform != 0 || candidateCount > 4) {
            action->target.targetedActions[0] = action->selection.entries[(u16)datCalcRand((u16)candidateCount)];
            action->target.targetedCount = 1;
        } else {
            candidateIndex = 0;
            sortCount = (u16)candidateCount;
            while (candidateIndex < sortCount) {
                entry = &action->selection.entries[candidateIndex];
                candidateAction = *entry;
                maxHp = datCalcGetMaxHp(candidateAction->unit->datUnit);
                currentHp = datCalcGetHp(candidateAction->unit->datUnit);
                ranks[candidateIndex].action = *entry;
                ranks[candidateIndex].ratio = (f32)currentHp / (f32)maxHp;
                candidateIndex++;
            }
            do {
                swapped = 0;
                for (candidateIndex = 0; candidateIndex < (s32)sortCount - 1; candidateIndex++) {
                    if ((leftRatio = ranks[candidateIndex].ratio) < ranks[candidateIndex + 1].ratio) {
                        leftAction = ranks[candidateIndex].action;
                        ranks[candidateIndex].action = ranks[candidateIndex + 1].action;
                        ranks[candidateIndex].ratio = ranks[candidateIndex + 1].ratio;
                        ranks[candidateIndex + 1].action = leftAction;
                        ranks[candidateIndex + 1].ratio = leftRatio;
                        swapped = 1;
                    }
                }
            } while (swapped != 0);
            randomWeight = datCalcRand(DATCALC_RAND_PERCENT);
            totalWeight = 0;
            weightedIndex = 0;
            while (weightedIndex < (u16)candidateCount) {
                totalWeight += gBtlAiCandidateRankWeights[4 * (u16)candidateCount - 4 + weightedIndex];
                if (totalWeight >= randomWeight) {
                    break;
                }
                weightedIndex++;
            }
            if (sortCount != weightedIndex) {
                action->target.targetedActions[0] = ranks[weightedIndex].action;
                action->target.targetedCount = 1;
            } else {
                action->target.targetedActions[0] = ranks[datCalcRand((u16)candidateCount)].action;
                action->target.targetedCount = 1;
            }
        }
    }
    return 1;
}
#pragma pop

// FUN_002c3be0
u32 btlAICommandPickHpMin(BtlAction* action)
{
  BtlAction* selected;
  u16 available;
  u32 candidateIndex;
  u16 copyIndex;
  u32 count;
  u32 lowest;
  u16 stat;

  available = btlTargetSelectionCollectForSkill(action,&action->selection,action->target.specificId,0);
  if (available != 0) {
    copyIndex = 0;
    while (copyIndex < action->selection.count) {
      BtlAction** entry = &action->selection.entries[copyIndex];
      action->target.targetedActions[copyIndex] = *entry;
      copyIndex++;
    }
    action->target.targetedCount = action->selection.count;
    return 1;
  }
  selected = NULL;
  lowest = 0xfffffff;
  candidateIndex = 0;
  count = action->selection.count;
  for (; candidateIndex < count; candidateIndex++) {
    /* Form the entry address as a value; retail adds base before scaled index (E.5). */
    BtlAction** entry = &action->selection.entries[candidateIndex];
    BtlAction* candidate = *entry;
    stat = candidate->unit->datUnit->hp;
    if (stat < lowest) {
      selected = candidate;
      lowest = stat;
    }
  }
  action->target.targetedActions[0] = selected;
  action->target.targetedCount = 1;
  return 1;
}


// FUN_002c3ce0

u32 btlAICommandPickLvMin(BtlAction* action)

{
  u16 result;
  u16 copyIndex;
  BtlAction* unit;
  BtlAction* selected;
  u16 index;
  u16 best;
  u16 score;

  result = btlTargetSelectionCollectForSkill(action,&action->selection,action->target.specificId,0);
  if (result != 0) {
    for (copyIndex = 0; copyIndex < action->selection.count; copyIndex++) {
      /* element address as a pointer value: retail adds base + scaled index (matching-levers E.5) */
      BtlAction** entry = &action->selection.entries[copyIndex];
      action->target.targetedActions[copyIndex] = *entry;
    }
    action->target.targetedCount = action->selection.count;
    return 1;
  }
  selected = NULL;
  best = 0xffff;
  for (index = 0; index < action->selection.count; index++) {
    BtlAction** candidate = &action->selection.entries[index];
    unit = *candidate;
    score = datCalcGetLevel(unit->unit->datUnit);
    if (score < best) {
      selected = unit;
      best = score;
    }
  }
  action->target.targetedActions[0] = selected;
  action->target.targetedCount = 1;
  return 1;
}

/* MPMAX returns zero, allowing the outer dispatcher to try AI. Other pickers differ: HPMIN can commit NULL
 * on an empty scan; reversed selection and random single-target paths can call the RNG with the count unchecked. */
// FUN_002c3e10

u32 btlAICommandPickMpMax(void)

{
  return 0;
}

// FUN_002C3E20
s32 btlAICommandPickMyBad(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYBAD);
}

// FUN_002C3E60
s32 btlAICommandPickNotMyBad(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 1, btlCond_MYBAD);
}

// FUN_002C3EA0
s32 btlAICommandPickId(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYID);
}

// FUN_002C3EE0
u32 btlAICommandPickMine(BtlAction *action)
{
    action->target.targetedActions[0] = action;
    action->target.targetedCount = 1;
    return 1;
}

/* AI pick MYAI: targets a random living same-side unit other than the actor (the actor itself when it is alone). */
// FUN_002C3F00
u32 btlAICommandPickMyAi(BtlAction* action)
{
    BtlAction* entry;
    u16 count;
    BtlAction* candidates[12];

    count = 0;
    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if ((((action != entry) && ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) && ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0)) &&
            ((action->unit->genus == entry->unit->genus &&
              (datCalcChkBadStatus(entry->unit->datUnit, UNIT_BADSTATUS_DEAD) == 0)))) {
            candidates[count] = entry;
            count++;
        }
    }
    if (count == 0) {
        action->target.targetedActions[0] = action;
        action->target.targetedCount = 1;
        return 1;
    } else {
        action->target.targetedActions[0] = candidates[datCalcRand(count)];
        action->target.targetedCount = 1;
        return 1;
    }
}

// FUN_002C4000
s32 btlAICommandPickMyHansya(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYHANSYA);
}

// FUN_002C4040
s32 btlAICommandPickMyKyusyu(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYKYUSYU);
}

// FUN_002C4080
s32 btlAICommandPickMyMukou(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYMUKOU);
}

// FUN_002C40C0
s32 btlAICommandPickMyWeak(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYWEAK);
}

// FUN_002C4100
s32 btlAICommandPickNotMyHansya(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 1, btlCond_MYHANSYA);
}

// FUN_002C4140
s32 btlAICommandPickNotMyKyusyu(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 1, btlCond_MYKYUSYU);
}

// FUN_002C4180
s32 btlAICommandPickNotMyMukou(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 1, btlCond_MYMUKOU);
}

// FUN_002C41C0
s32 btlAICommandPickNotMyWeak(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 1, btlCond_MYWEAK);
}

// FUN_002c4200

u32 btlAICommandPickAiRev(BtlAction* action)

{
  u16 result;
  u16 index;

  result = btlTargetSelectionCollectForSkill(action,&action->selection,action->target.specificId,1);
  if (result != 0) {
    for (index = 0; index < action->selection.count; index++) {
      /* element address as a pointer value: retail adds base + scaled index (matching-levers E.5) */
      BtlAction** entry = &action->selection.entries[index];
      action->target.targetedActions[index] = *entry;
    }
    action->target.targetedCount = action->selection.count;
    return 1;
  }
  index = datCalcRand(action->selection.count);
  action->target.targetedActions[0] = action->selection.entries[index];
  action->target.targetedCount = 1;
  return 1;
}

// FUN_002c42c0

u32 btlAICommandPickAppoint(BtlAction* action,u32 selector)

{
  u16 available;
  u16 index;

  available = btlTargetSelectionCollectForSkill(action,&action->selection,action->target.specificId,0);
  if (available != 0) {
    for (index = 0; index < action->selection.count; index++) {
      /* element address as a pointer value: retail adds base + scaled index (matching-levers E.5) */
      BtlAction** entry = &action->selection.entries[index];
      action->target.targetedActions[index] = *entry;
    }
    action->target.targetedCount = action->selection.count;
    return 1;
  }
  if (btlTargetSelectionSelectByUid(&action->selection) == 0) {
    return btlAICommandPickAi(action, selector);
  }
  action->target.targetedActions[0] = btlFormationCurrentEntry(&action->selection);
  action->target.targetedCount = 1;
  return 1;
}


// FUN_002C43A0
u32 btlAICommandPickMyDown(BtlAction *action)
{
    return btlAICommandSelectCandidates(action, UNIT_BADSTATUS_DOWN, 0, 0, 0, btlCond_MYBAD);
}

// FUN_002C43E0
u32 btlAICommandPickNotMyDown(BtlAction *action)
{
    return btlAICommandSelectCandidates(action, UNIT_BADSTATUS_DOWN, 0, 0, 1, btlCond_MYBAD);
}

// FUN_002C4420
s32 btlAICommandPickMyHansyaExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 0, btlCond_MYHANSYA);
}

// FUN_002C4460
s32 btlAICommandPickMyKyusyuExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 0, btlCond_MYKYUSYU);
}

// FUN_002C44A0
s32 btlAICommandPickMyMukouExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 0, btlCond_MYMUKOU);
}

// FUN_002C44E0
s32 btlAICommandPickMyWeakExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 0, btlCond_MYWEAK);
}

// FUN_002C4520
s32 btlAICommandPickNotMyHansyaExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 1, btlCond_MYHANSYA);
}

// FUN_002C4560
s32 btlAICommandPickNotMyKyusyuExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 1, btlCond_MYKYUSYU);
}

// FUN_002C45A0
s32 btlAICommandPickNotMyMukouExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 1, btlCond_MYMUKOU);
}

// FUN_002C45E0
s32 btlAICommandPickNotMyWeakExcludingDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, UNIT_BADSTATUS_DOWN, 0, 1, btlCond_MYWEAK);
}

// FUN_002C4620
s32 btlAICommandPickMyHansyaRequireDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 1, 0, btlCond_MYHANSYA);
}

// FUN_002C4660
s32 btlAICommandPickMyKyusyuRequireDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 1, 0, btlCond_MYKYUSYU);
}

// FUN_002C46A0
s32 btlAICommandPickMyMukouRequireDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 1, 0, btlCond_MYMUKOU);
}

// FUN_002C46E0
s32 btlAICommandPickMyWeakRequireDown(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 1, 0, btlCond_MYWEAK);
}

// FUN_002C4720
s32 btlAICommandPickNotId(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 1, btlCond_MYID);
}

// FUN_002c4760

u32 btlAICommandPickRnd(BtlAction* action)

{
  u16 result;
  u16 index;

  result = btlTargetSelectionCollectForSkill(action,&action->selection,action->target.specificId,0);
  if (result != 0) {
    for (index = 0; index < action->selection.count; index++) {
      /* element address as a pointer value: retail adds base + scaled index (matching-levers E.5) */
      BtlAction** entry = &action->selection.entries[index];
      action->target.targetedActions[index] = *entry;
    }
    action->target.targetedCount = action->selection.count;
    return 1;
  }
  index = datCalcRand(action->selection.count);
  action->target.targetedActions[0] = action->selection.entries[index];
  action->target.targetedCount = 1;
  return 1;
}

// FUN_002C4820
s32 btlAICommandPickHojo(BtlAction *formation, u32 flags) {
    return (s32)btlAICommandSelectCandidates(formation, flags, 0, 0, 0, btlCond_MYHOJO);
}

// FUN_002C4860
u32 btlAICommandPickNotHojo(BtlAction *action, u32 selector)
{
    return btlAICommandSelectCandidates(action, selector, 0, 0, 1, btlCond_MYHOJO);
}

/* W322 probe: btlAICommandPickSkillClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 48 (object 484/496). */
/* BtlCore2 W419 negative: swapping the bestSkill/bestScore declarations worsened btlAICommandPickSkillClosestToKill nd39->42 (484/496B); retain baseline. */
#pragma opt_loop_invariants on
/* From a list of skill ids returns the one whose simulated damage (datCalcCalcDamage on the target) comes closest to
 * finishing the target without wasted overkill: lethal skills beat non-lethal ones and the smallest overkill wins,
 * otherwise the smallest remaining HP; skills are filtered by BtlSkillData.kind (kindFilter 0 keeps kind 1, 1 keeps
 * kind 0, anything else keeps all); returns -1 when nothing qualifies and clears both units' buff queues afterwards. */
// FUN_002C48A0
u32 btlAICommandPickSkillClosestToKill(BtlAction *self, BtlAction *target, u16 *skills, u16 skillCount, u16 mode)
{
    u32 targetHp;
    s32 bestScore;
    u32 bestSkill;
    u16 index;
    u16 skillId;
    u8 skillTarget;
    s32 score;

    targetHp = datCalcGetHp(target->unit->datUnit);
    bestSkill = 0xffffffff;
    bestScore = 0xffffff;
    for (index = 0; index < skillCount; index++) {
        u16* slot = &skills[index];
        skillId = *slot;
        if (skillId == 0) {
            skillTarget = 0;
        } else {
            skillTarget = gBtlSkillTable[skillId].kind;
        }
        if ((mode != 0 || skillTarget == 1) && (mode != 1 || skillTarget == 0)) {
            score = datCalcCalcDamage(skillId, self->unit->datUnit, target->unit->datUnit, 1, 1, 1, 0, DAT_DAMAGE_CHANNEL_HP);
            score = targetHp + score;
            if (score > 0 && bestScore > 0) {
                if (score < bestScore) {
                    bestSkill = *slot;
                    bestScore = score;
                }
            } else if (score <= 0 && (bestScore > 0 || bestScore < score)) {
                bestSkill = *slot;
                bestScore = score;
            }
        }
    }
    datCalcClearBuffQueue(self->unit->datUnit);
    datCalcClearBuffQueue(target->unit->datUnit);
    return bestSkill;
}
#pragma opt_loop_invariants off

/* W322 probe: btlAICommandPickItemClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 56 (object 492/496). */
#pragma opt_loop_invariants on
/* Item counterpart of btlAICommandPickSkillClosestToKill: maps each item id of the list to its skill
 * (datCalcGetSkillCardSkillId, ids below SKILL_ACTIVE_COUNT), simulates the damage on the target and returns the item
 * whose result is closest to a kill without overkill (-1 when none); same kind filter. */
// FUN_002C4A90
u32 btlAICommandPickItemClosestToKill(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg)
{
    u8 type;
    u32 hp;
    u16 skill;
    s32 relation;
    u16* entry;
    s32 best;
    u32 bestSkill;
    u16 index;
    u16 mode;
    s32 sum;

    hp = datCalcGetHp(target->unit->datUnit);
    bestSkill = 0xffffffff;
    best = 0xffffff;
    index = 0;
    mode = modeArg;
    for (; index < (s32)count; index++) {
        entry = skills + index;
        skill = datCalcGetSkillCardSkillId(*entry);
        if ((skill != 0) && (skill < SKILL_ACTIVE_COUNT)) {
            type = gBtlSkillTable[skill].kind;
            if (((mode != 0) || (type == 1)) && ((mode != 1 || (type == 0)))) {
                relation = datCalcCalcDamage(skill, action->unit->datUnit, target->unit->datUnit, 1, 1, 1, 1, DAT_DAMAGE_CHANNEL_HP);
                sum = hp + relation;
                if ((sum > 0) && (best > 0)) {
                    if (sum < best) {
                        bestSkill = (u32)*entry;
                        best = sum;
                    }
                } else if ((sum <= 0) && ((best > 0) || (best < sum))) {
                    bestSkill = (u32)*entry;
                    best = sum;
                }
            }
        }
    }
    datCalcClearBuffQueue(action->unit->datUnit);
    datCalcClearBuffQueue(target->unit->datUnit);
    return bestSkill;
}
#pragma opt_loop_invariants off

/* W322 probe: btlAICommandPickSkillClosestToFullHeal with opt_loop_invariants on improved normalized_diff 239 -> 19 (object 460/464). */
#pragma opt_loop_invariants on
/* W357 measured btlAICommandPickSkillClosestToFullHeal: opt_propagation off stacked with existing opt_loop_invariants on, nd19/460B -> nd10/460B; window 464B. */
#pragma opt_propagation off
/* From a list of healing skill ids returns the one whose simulated heal (datCalcCalcDamage) leaves the target's HP
 * closest to its maximum (smallest |maxHp - (hp + effect)|); same kind filter as the kill pickers; -1 when none;
 * clears both buff queues. */
// FUN_002C4C80
u32 btlAICommandPickSkillClosestToFullHeal(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg)
{
    u8 type;
    u16 id;
    u32 hp;
    u32 maxHp;
    s32 relation;
    s32 distance;
    s32 best;
    u32 bestSkill;
    u16 index;
    s32 limit;
    s32 mode;

    hp = datCalcGetHp(target->unit->datUnit);
    maxHp = datCalcGetMaxHp(target->unit->datUnit);
    bestSkill = 0xffffffff;
    best = 0xffffff;
    index = 0;
    mode = modeArg;
    limit = count;
    for (; index < limit; index++) {
        id = skills[index];
        if (id != 0 && id < 0x1d0) {
            type = gBtlSkillTable[id].kind;
            if ((mode != 0 || type == 1) && (mode != 1 || type == 0)) {
                relation = datCalcCalcDamage(id, action->unit->datUnit, target->unit->datUnit, 1, 1, 1, 0, DAT_DAMAGE_CHANNEL_HP);
                distance = abs((maxHp) - (hp + relation));
                if (distance < best) {
                    bestSkill = skills[index];
                    best = distance;
                }
            }
        }
    }
    datCalcClearBuffQueue(action->unit->datUnit);
    datCalcClearBuffQueue(target->unit->datUnit);
    return bestSkill;
}
#pragma opt_propagation on
#pragma opt_loop_invariants off

#pragma push
#pragma opt_loop_invariants on
/* measured: btlAICommandPickItemClosestToFullHeal nd 181 -> 0 with loop invariants on (the loop keeps the skill pointer and the two HP terms in saved registers). */
// FUN_002C4E50
u32 btlAICommandPickItemClosestToFullHeal(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg)
{
    u8 type;
    u16 id;
    u16* entry;
    u32 hp;
    u32 maxHp;
    s32 relation;
    s32 distance;
    s32 best;
    u32 bestSkill;
    u16 index;

    hp = datCalcGetHp(target->unit->datUnit);
    maxHp = datCalcGetMaxHp(target->unit->datUnit);
    bestSkill = 0xffffffff;
    best = 0xffffff;
    for (index = 0; index < count; index++) {
        entry = skills + index;
        id = datCalcGetSkillCardSkillId(*entry);
        if (id != 0 && id < 0x1d0) {
            type = gBtlSkillTable[id].kind;
            if ((modeArg != 0 || type == 1) && (modeArg != 1 || type == 0)) {
                relation = datCalcCalcDamage(id, action->unit->datUnit, target->unit->datUnit, 1, 1, 1, 1, DAT_DAMAGE_CHANNEL_HP);
                distance = abs((maxHp) - (hp + relation));
                if (distance < best) {
                    bestSkill = *entry;
                    best = distance;
                }
            }
        }
    }
    datCalcClearBuffQueue(action->unit->datUnit);
    datCalcClearBuffQueue(target->unit->datUnit);
    return bestSkill;
}
#pragma pop

/* Choose the attack (weapon or damaging skill) the acting unit should use on the target, or -1 when none works. */
// FUN_002C5030
s32 btlAICommandPickAttackSkill(BtlAction* action, BtlAction* target, s32 mode, s32 flag)
{
    u16 candidates[8];
    u16 index;
    u16 count;
    BtlUnit* unit;
    s32 skillCount;
    u16* skills;
    u16* entry;
    BtlUnit* other;
    u32 usable;
    u16 skill;
    s64 element;
    s32 elementFlags;
    s32 result;

    count = 0;
    unit = action->unit;
    if (btlAICommandNomalCheck(target, datCalcGetSkillAttribute(unit->datUnit, 0), 1)) {
        candidates[0] = 0;
        count++;
    }
    skillCount = (u16)datCalcGetUnitSkillSlotCount(unit->datUnit);
    skills = datCalcGetUnitSkills(unit->datUnit);
    index = 0;
    skillCount = (u16)skillCount;
    for (; index < skillCount; index++) {
        entry = &skills[index];
        if (*entry == 0 || *entry >= SKILL_ACTIVE_COUNT) {
            continue;
        }
        element = datCalcGetSkillAttribute(unit->datUnit, *entry);
        elementFlags = datCalcGetElementBit(element);
        if (flag == 0) {
            if ((elementFlags & ELEMENT_MASK_DAMAGE) == 0) {
                continue;
            }
        } else if ((elementFlags & ELEMENT_MASK_DAMAGE) == 0 || (elementFlags & ELEMENT_MASK_PHYSICAL) != 0) {
            continue;
        }
        skill = *entry;
        if (skill >= SKILL_COUNT) {
            K_Assert("btlAICommand.c", 0x468);
        }
        other = action->unit;
        if (datCalcChkBadStatus(other->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
            usable = 0;
        } else if (datCalcHasSkill(other->datUnit, skill) == 0) {
            usable = 0;
        } else if (datCalcGetSkillUsability(other->datUnit, skill) != 0) {
            usable = 0;
        } else {
            usable = 1;
        }
        if (usable && btlAICommandNomalCheck(target, (s16)element, 1)) {
            candidates[count] = *entry;
            count++;
        }
    }
    if (count > 0) {
        switch (mode) {
        case 0:
            result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 0);
            if (result < 0) {
                result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 1);
            }
            break;
        case 1:
            result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 1);
            if (result < 0) {
                result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 0);
            }
            break;
        default:
            result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 0xffff);
            break;
        }
        return result;
    }
    return -1;
}

/* Chooses a recovery skill for the target: Recarm/Samarecarm if the target is dead,
 * Dia/Media/Diarama/Mediarama/Diarahan/Mediarahan/Salvation (via btlAICommandPickSkillClosestToFullHeal) if its HP is
 * at most 60 percent or below maximum, Patra/Me Patra if it has distress/dizzy/fear; otherwise a random candidate; -1
 * when the unit has no usable skill of that kind. */
// FUN_002C5380
s32 btlAICommandPickRecoverySkill(BtlAction* action, BtlAction* target, s32 element, s32 flag)
{
    BtlUnit* unit;
    u16 candidates[8];
    u16* skills;
    u16 skillCount;
    u16 count;
    s16 kind;
    u32 targetHp;
    u32 maxHp;
    s32 currentHp;
    s32 result;

    kind = -1;
    count = 0;
    unit = action->unit;
    skillCount = datCalcGetUnitSkillSlotCount(unit->datUnit);
    skills = datCalcGetUnitSkills(unit->datUnit);
    if (datCalcIsDead(target->unit->datUnit, 0) != 0) {
        kind = 0;
    } else {
        targetHp = target->unit->datUnit->hp;
        maxHp = datCalcGetMaxHp(target->unit->datUnit);
        if (targetHp * 100 <= maxHp * 60) {
            kind = 1;
        } else if (datCalcChkBadStatus(target->unit->datUnit, UNIT_BADSTATUS_DISTRESS | UNIT_BADSTATUS_DIZZY | UNIT_BADSTATUS_FEAR) != 0) {
            kind = 2;
        } else {
            currentHp = datCalcGetHp(target->unit->datUnit);
            if (currentHp < datCalcGetMaxHp(target->unit->datUnit)) {
                kind = 1;
            }
        }
    }
    switch (kind) {
    case 0: {
        BtlUnit* other;
        u32 usable;
        s32 command;
        u16 i;
        u16 skill;
        u16* entry;
        s32 limit;

        i = 0;
        limit = skillCount;
        while (i < limit) {
            entry = skills + i;
            command = *entry;
            if (command != 0 && command < SKILL_ACTIVE_COUNT) {
                switch (command) {
                case SKILL_RECARM:
                case SKILL_SAMARECARM:
                    skill = command;
                    if (skill >= SKILL_COUNT) {
                        K_Assert("btlAICommand.c", 0x468);
                    }
                    other = action->unit;
                    if (datCalcChkBadStatus(other->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
                        usable = 0;
                    } else if (datCalcHasSkill(other->datUnit, skill) == 0) {
                        usable = 0;
                    } else if (datCalcGetSkillUsability(other->datUnit, skill) != 0) {
                        usable = 0;
                    } else {
                        usable = 1;
                    }
                    if (usable) {
                        candidates[count] = *entry;
                            count++;
                    }
                    break;
                }
            }
            i++;
        }
        break;
    }
    case 1: {
        BtlUnit* other;
        u32 usable;
        u16 skill;
        s32 command;
        u16 i;
        u16* entry;
        s32 limit;

        i = 0;
        limit = skillCount;
        while (i < limit) {
            entry = skills + i;
            command = *entry;
            if (command != 0 && command < SKILL_ACTIVE_COUNT) {
                switch (command) {
                case SKILL_DIA:
                case SKILL_DIARAMA:
                case SKILL_DIARAHAN:
                case SKILL_MEDIA:
                case SKILL_MEDIARAMA:
                case SKILL_MEDIARAHAN:
                case SKILL_SALVATION:
                    skill = command;
                    if (skill >= SKILL_COUNT) {
                        K_Assert("btlAICommand.c", 0x468);
                    }
                    other = action->unit;
                    if (datCalcChkBadStatus(other->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
                        usable = 0;
                    } else if (datCalcHasSkill(other->datUnit, skill) == 0) {
                        usable = 0;
                    } else if (datCalcGetSkillUsability(other->datUnit, skill) != 0) {
                        usable = 0;
                    } else {
                        usable = 1;
                    }
                    if (usable) {
                        candidates[count] = *entry;
                            count++;
                    }
                    break;
                }
            }
            i++;
        }
        if (count > 0) {
            switch (flag) {
            case 0:
                result = btlAICommandPickSkillClosestToFullHeal(action, target, candidates, count, 0);
                if (result < 0) {
                    result = btlAICommandPickSkillClosestToFullHeal(action, target, candidates, count, 1);
                }
                break;
            case 1:
                result = btlAICommandPickSkillClosestToFullHeal(action, target, candidates, count, 1);
                if (result < 0) {
                    result = btlAICommandPickSkillClosestToFullHeal(action, target, candidates, count, 0);
                }
                break;
            default:
                result = btlAICommandPickSkillClosestToFullHeal(action, target, candidates, count, 0xffff);
                break;
            }
            return result;
        }
        break;
    }
    case 2: {
        BtlUnit* other;
        u32 usable;
        u16 skill;
        s32 command;
        u16 i;
        u16* entry;
        s32 limit;

        i = 0;
        limit = skillCount;
        while (i < limit) {
            entry = skills + i;
            command = *entry;
            if (command != 0 && command < SKILL_ACTIVE_COUNT) {
                switch (command) {
                case SKILL_PATRA:
                case SKILL_ME_PATRA:
                    skill = command;
                    if (skill >= SKILL_COUNT) {
                        K_Assert("btlAICommand.c", 0x468);
                    }
                    other = action->unit;
                    if (datCalcChkBadStatus(other->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
                        usable = 0;
                    } else if (datCalcHasSkill(other->datUnit, skill) == 0) {
                        usable = 0;
                    } else if (datCalcGetSkillUsability(other->datUnit, skill) != 0) {
                        usable = 0;
                    } else {
                        usable = 1;
                    }
                    if (usable) {
                        candidates[count] = *entry;
                            count++;
                    }
                    break;
                }
            }
            i++;
        }
        break;
    }
    }
    if (count > 0) {
        return candidates[datCalcRand(count)];
    }
    return -1;
}

/* measured: btlAICommandPickRecoveryItem nd 1090 -> 0 with opt_loop_invariants on (hoists the (s16) conversions of the persona id and the slot out of the three slot loops) and opt_lifetimes on, the three loops sharing one counter: with a counter per loop the id and the state exchange $s1/$s2 (29 edits). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Choose the recovery item (revive, heal or cure) a party unit should use on the target, or -1. */
// FUN_002C59D0
s32 btlAICommandPickRecoveryItem(BtlAction* action, BtlAction* target, s16 category, s32 mode)
{
    s32 result;
    s16 state;
    u32 hp;
    u32 maxHp;
    u16 itemId;
    u16 count;
    u16 slot;
    u16 personaId;
    DatUnit* datUnit;
    BtlUnit* unit;
    u16 candidates[16];

    state = -1;
    count = 0;
    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC) {
        return -1;
    }
    personaId = unit->datUnit->id;
    if (personaId == 1 || personaId >= 11) {
        return -1;
    }
    if (datCalcIsDead(target->unit->datUnit, 0) != 0) {
        state = 0;
    } else {
        datUnit = target->unit->datUnit;
        hp = datUnit->hp;
        maxHp = datCalcGetMaxHp(datUnit) & 0xffff;
        if (hp * 100 <= maxHp * 60) {
            state = 1;
        } else if (datCalcChkBadStatus(target->unit->datUnit, UNIT_BADSTATUS_STATUS_MASK) != 0) {
            state = 2;
        } else if ((datCalcGetHp(target->unit->datUnit) & 0xffff) < (datCalcGetMaxHp(target->unit->datUnit) & 0xffff)) {
            state = 1;
        }
    }
    switch (state) {
    case 0:
        for (slot = 0; slot < 12; slot++) {
            itemId = datGetItemSlotId(personaId, slot);
            if (itemId > ITEM_FIRST && itemId < ITEM_END) {
                switch (itemId) {
                case ITEM_REVIVAL_BEAD:
                case ITEM_BALM_OF_LIFE:
                    if (datGetItemSlotValue(personaId, slot) > 0) {
                        candidates[count] = itemId;
                            count++;
                    }
                    break;
                }
            }
        }
        break;
    case 1:
        for (slot = 0; slot < 12; slot++) {
            itemId = datGetItemSlotId(personaId, slot);
            if (itemId > ITEM_FIRST && itemId < ITEM_END) {
                switch (itemId) {
                case ITEM_MEDICINE:
                case ITEM_MEDICAL_POWDER:
                case 0xfa3:
                    if (datGetItemSlotValue(personaId, slot) > 0) {
                        candidates[count] = itemId;
                            count++;
                    }
                    break;
                }
            }
        }
        if (count > 0) {
            switch (mode) {
            case 0:
                result = btlAICommandPickItemClosestToFullHeal(action, target, candidates, count, 0);
                if (result < 0) {
                    result = btlAICommandPickItemClosestToFullHeal(action, target, candidates, count, 1);
                }
                break;
            case 1:
                result = btlAICommandPickItemClosestToFullHeal(action, target, candidates, count, 1);
                if (result < 0) {
                    result = btlAICommandPickItemClosestToFullHeal(action, target, candidates, count, 0);
                }
                break;
            default:
                result = btlAICommandPickItemClosestToFullHeal(action, target, candidates, count, 0xffff);
                break;
            }
            return result;
        }
        break;
    case 2:
        for (slot = 0; slot < 12; slot++) {
            itemId = datGetItemSlotId(personaId, slot);
            if (itemId > ITEM_FIRST && itemId < ITEM_END && datGetItemSlotValue(personaId, slot) > 0) {
                switch (itemId) {
                case ITEM_DIS_POISON:
                    if (datCalcChkBadStatus(target->unit->datUnit, UNIT_BADSTATUS_POISON) != 0) {
                        candidates[count] = itemId;
                        count++;
                    }
                    break;
                case ITEM_DIS_RAGE:
                    if (datCalcChkBadStatus(target->unit->datUnit, UNIT_BADSTATUS_RAGE) != 0) {
                        candidates[count] = itemId;
                        count++;
                    }
                    break;
                case ITEM_DIS_CHARM:
                    if (datCalcChkBadStatus(target->unit->datUnit, UNIT_BADSTATUS_CHARM) != 0) {
                        candidates[count] = itemId;
                        count++;
                    }
                    break;
                case ITEM_ME_PATRA_GEM:
                    if (datCalcChkBadStatus(target->unit->datUnit, UNIT_BADSTATUS_DISTRESS | UNIT_BADSTATUS_DIZZY | UNIT_BADSTATUS_FEAR) != 0) {
                        candidates[count] = itemId;
                        count++;
                    }
                    break;
                }
            }
        }
        break;
    }
    if (count > 0) {
        return candidates[datCalcRand(count)];
    }
    return -1;
}
#pragma pop

/* Chooses a skill of the wanted element (0x10 forwards to btlAICommandPickRecoverySkill): candidate 0 is the plain
 * weapon attack when its element matches, plus every usable skill whose element equals the wanted one and the target
 * is not immune to; the choice is btlAICommandPickSkillClosestToKill; -1 when no candidate. */
// FUN_002C5FC0
s32 btlAICommandPickSkillOfElement(BtlAction* action, BtlAction* target, s32 element, s32 flag)
{
    u16 candidates[8];
    u16 index;
    u16 count;
    BtlUnit* unit;
    s32 skillCount;
    u16* skills;
    u16* entry;
    BtlUnit* other;
    u32 usable;
    u16 skill;
    s64 wanted;
    s32 current;
    s32 result;

    wanted = (s16)element;
    if (wanted == 0x10) {
        return btlAICommandPickRecoverySkill(action, target, element, flag);
    }
    count = 0;
    unit = action->unit;
    current = datCalcGetSkillAttribute(unit->datUnit, 0);
    if (current == wanted && btlAICommandNomalCheck(target, current, 1)) {
        candidates[0] = 0;
        count++;
    }
    skillCount = (u16)datCalcGetUnitSkillSlotCount(unit->datUnit);
    skills = datCalcGetUnitSkills(unit->datUnit);
    index = 0;
    skillCount = (u16)skillCount;
    for (; index < skillCount; index++) {
        entry = &skills[index];
        if (*entry == 0 || *entry >= SKILL_ACTIVE_COUNT) {
            continue;
        }
        current = datCalcGetSkillAttribute(unit->datUnit, *entry);
        if (current != wanted) {
            continue;
        }
        skill = *entry;
        if (skill >= SKILL_COUNT) {
            K_Assert("btlAICommand.c", 0x468);
        }
        other = action->unit;
        if (datCalcChkBadStatus(other->datUnit, UNIT_BADSTATUS_NO_SKILLS) != 0) {
            usable = 0;
        } else if (datCalcHasSkill(other->datUnit, skill) == 0) {
            usable = 0;
        } else if (datCalcGetSkillUsability(other->datUnit, skill) != 0) {
            usable = 0;
        } else {
            usable = 1;
        }
        if (usable && btlAICommandNomalCheck(target, (s16)current, 1)) {
            candidates[count] = *entry;
            count++;
        }
    }
    if (count > 0) {
        switch (flag) {
        case 0:
            result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 0);
            if (result < 0) {
                result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 1);
            }
            break;
        case 1:
            result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 1);
            if (result < 0) {
                result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 0);
            }
            break;
        default:
            result = btlAICommandPickSkillClosestToKill(action, target, candidates, count, 0xffff);
            break;
        }
    } else {
        result = -1;
    }
    return result;
}

/* W415: corrected the param_3 comparison to emit the required helper; call census now matches retail (nd 456 -> 454, object 720/720). */
#pragma opt_common_subs reset

#pragma opt_loop_invariants reset

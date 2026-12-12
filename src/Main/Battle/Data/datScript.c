#include "Main/Battle/Data/datScript.h"
#include "Main/Battle/Data/datCalcInit.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Script/scrTraceCode.h"

#include "Main/Battle/Data/datUnit.h"
#include "Battle/btlSkillData.h"
#include "Battle/battle.h"
#include "GameIds/skillIds.h"
#include "g_flags.h"

/* The command being evaluated: both units, its skill id and parameter, the result, and the result flag. */
typedef struct DatScriptContext
{
    DatUnit* source;   // 0x00. Source unit
    DatUnit* target;   // 0x04. Target unit
    s32 result;        // 0x08
    u16 skillId;       // 0x0c
    u8 pad_0e[2];      // 0x0e
    s32 parameter;     // 0x10
    u16 flags;         // 0x14. Bit 0: a result was published
    u8 pad_16[2];      // 0x16
} DatScriptContext;

typedef char DatScriptContext_size_must_be_0x18[sizeof(DatScriptContext) == 0x18 ? 1 : -1];

extern DatScriptContext gDatScriptCtx; // 00957190
/* AICALC #0: term 23 uses the second 63-entry slice outside battle (all ones in the US banks); term 33 always
 * takes the first. The #4 clamp can select 20, but only indices 0..19 are in the payload. See
 * docs/bindings.md. */
extern f32* gDatScriptLevelDiffScale; // level difference scaling, indexed by difference + 0x1f (or + 0x5e)
extern f32* gDatScriptDamageStepScale; // damage step scaling, indexed by step + 6
extern s16* gDatScriptTierPower10; // power by magic tier, ten entries
extern s16* gDatScriptTierPower21; // AICALC #4: 20 s16 magic-tier values in both banks. The clamp permits index 20, outside the payload.
u32 datCalcGetUnitAffinity(DatUnit* unit, s16 elementIndex);
s16 datCalcBadStatusFlagToElement(s16 kind, s32 elementMask);
/* Old-style split, as in btlAICommand.c and btlEffect.c: this unit is compiled without datCalc.h and sees the
 * unit-state getters as returning a full word. Retail widens their results here with no andi (eight call sites for the
 * level, HP, maximum HP and SP getters; the stat getter is read the same way), whereas datCalc.h gives the narrow
 * u8/u16 types that every other caller and the definitions need: widening them in the shared header regresses 32
 * MATCH tuples (btlAIScript, btlAICommand, btlMain, g_data's getters and datCalc's own definitions). The skill-element
 * query takes a halfword skill id (callee parameter width decides argument load order: retail reads the unit
 * before the id). These local return views are not a shared ABI prescription. */
extern u32 datCalcGetLevel();
extern u32 datCalcGetHp();
extern u32 datCalcGetMaxHp();
extern u32 datCalcGetMaxSp();
extern u32 datCalcGetTotalStat();
u32 datCalcGetPhysicalAttackStat(DatUnit* unit, u8 which);
u32 datCalcGetDefenseEquipmentStat(DatUnit* unit, u8 which);
s32 datCalcGetSkillAttribute(DatUnit* unit, u16 skillId);
#include "Main/g_data.h"
#include "Graphics/Effect/effMisc.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
typedef struct DatCalcEquipmentEffect
{
    u8 pad_00[0x1c];
    u32 skillId;
    u8 tradeValue[4];
} DatCalcEquipmentEffect;
extern void scrSetFloatReturnVal(float retVal);






// Provisional name: it is never set in this build so current script is the meaning of the reader and not an observed value
static ScrData* sDatScriptCurrent; // never set: no writer in the whole retail binary, only datScriptIsCurrent reads it

/* Set the formula context and invoke the handler in the 17-entry Normal, Easy or Hard table chosen by the difficulty flags.
 * The handler must publish a result. Hard is checked after Easy.
 * Evaluates formula number `handler` (physical/magic damage, heal, hit rate, critical, escape, ailment recovery,
 * all-out damage, ailment rate) for a skill, source and target: stores skillId/source/target/parameter in gDatScriptCtx,
 * clears the result flag and calls entry `handler` (asserts handler < 0x11) of gDatFormulaTableEasy (0x69aae0, the Easy
 * formulas, datCalcFormula*Easy) when datGetFlag(FLG_DIFFICULTY_EASY) (0x1311), else of gDatFormulaTableHard (0x69ab30, the
 * Hard formulas, datCalcFormula*Hard) when datGetFlag(FLG_DIFFICULTY_HARD) (0x1319), else of gDatFormulaTableNormal
 * (0x69aa90, the Normal formulas). */
// FUN_0030fc40
s32 datScriptRunFormula(u32 handler, DatUnit* source, DatUnit* target, u16 skillId, u32 parameter)
{
    gDatScriptCtx.skillId = skillId;
    gDatScriptCtx.source = source;
    gDatScriptCtx.target = target;
    gDatScriptCtx.parameter = parameter;
    gDatScriptCtx.flags &= 0xfffe;
    if (datGetFlag(FLG_DIFFICULTY_EASY) == 1)
    {
        K_ASSERT(handler < 0x11, 0x8b);
        gDatFormulaTableEasy[handler]();
    }
    else if (datGetFlag(FLG_DIFFICULTY_HARD) == 1)
    {
        K_ASSERT(handler < 0x11, 0x90);
        gDatFormulaTableHard[handler]();
    }
    else
    {
        K_ASSERT(handler < 0x11, 0x93);
        gDatFormulaTableNormal[handler]();
    }
    K_ASSERT(gDatScriptCtx.flags & 1, 0x9b);
    return gDatScriptCtx.result;
}


// FUN_0030fdc0
u32 datScriptReturnFloatZeroCommand(void)

{
  scrSetFloatReturnVal(0.0f);
  return 1;
}


/* Evaluate a DatScriptTerm against the active formula context. The term selects the
 * interpretation of parameter; the EVASION and DEFENSE terms read boots and armor, respectively. */
// FUN_0030FDF0
f32 datScriptEvalTerm(u32 term, s32 parameter)
{
    f32 result;
    DatUnit* unit;
    s32 affinityPercent;
    s16 element;
    BtlSkillData* skill;

    switch (term) {
    case DATSCRIPT_TERM_SOURCE_LEVEL:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xBE);
        result = (f32)(u32)datCalcGetLevel(gDatScriptCtx.source);
        break;
    case DATSCRIPT_TERM_TARGET_LEVEL:
        K_ASSERT(gDatScriptCtx.target != NULL, 0xC2);
        result = (f32)(u32)datCalcGetLevel(gDatScriptCtx.target);
        break;
    case DATSCRIPT_TERM_SOURCE_HP:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xC6);
        result = (f32)(u32)datCalcGetHp(gDatScriptCtx.source);
        break;
    case DATSCRIPT_TERM_TARGET_HP:
        K_ASSERT(gDatScriptCtx.target != NULL, 0xCA);
        result = (f32)(u32)datCalcGetHp(gDatScriptCtx.target);
        break;
    case DATSCRIPT_TERM_SOURCE_MAX_HP:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xCE);
        result = (f32)(u32)datCalcGetMaxHp(gDatScriptCtx.source);
        break;
    case DATSCRIPT_TERM_TARGET_MAX_HP:
        K_ASSERT(gDatScriptCtx.target != NULL, 0xD2);
        result = (f32)(u32)datCalcGetMaxHp(gDatScriptCtx.target);
        break;
    case DATSCRIPT_TERM_SOURCE_SP:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xD6);
        result = (f32)(u32)gDatScriptCtx.source->sp;
        break;
    case DATSCRIPT_TERM_TARGET_SP:
        K_ASSERT(gDatScriptCtx.target != NULL, 0xDA);
        result = (f32)(u32)gDatScriptCtx.target->sp;
        break;
    case DATSCRIPT_TERM_SOURCE_MAX_SP:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xDE);
        result = (f32)(u32)datCalcGetMaxSp(gDatScriptCtx.source);
        break;
    case DATSCRIPT_TERM_TARGET_MAX_SP:
        K_ASSERT(gDatScriptCtx.target != NULL, 0xE2);
        result = (f32)(u32)datCalcGetMaxSp(gDatScriptCtx.target);
        break;
    case DATSCRIPT_TERM_SOURCE_SKILL_ELEMENT_AFFINITY:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xE6);
        result = (f32)(u32)(datCalcGetUnitAffinity(gDatScriptCtx.source, (s16)datCalcGetSkillAttribute(gDatScriptCtx.source, gDatScriptCtx.skillId)) & 0xFFFF) /
                 100.0f;
        break;
    case DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY:
        K_ASSERT(gDatScriptCtx.source != NULL, 0xEC);
        K_ASSERT(gDatScriptCtx.target != NULL, 0xED);
        result = (f32)(u32)(datCalcGetUnitAffinity(gDatScriptCtx.target, (s16)datCalcGetSkillAttribute(gDatScriptCtx.source, gDatScriptCtx.skillId)) & 0xFFFF) /
                 100.0f;
        break;
    case DATSCRIPT_TERM_SOURCE_ELEMENT_RATE:
    case DATSCRIPT_TERM_TARGET_ELEMENT_RATE:
        if (term == DATSCRIPT_TERM_SOURCE_ELEMENT_RATE) {
            unit = gDatScriptCtx.source;
        } else {
            unit = gDatScriptCtx.target;
        }
        element = (s16)datCalcBadStatusFlagToElement((s16)gDatScriptCtx.skillId, gDatScriptCtx.parameter);
        K_ASSERT(element < 0x13, 0xFC);
        switch (element) {
        case -1:
        case 0x10:
        case 0x11:
            affinityPercent = 0x64;
            break;
        default:
            affinityPercent = datCalcGetUnitAffinity(unit, element);
            break;
        }
        result = (f32)(u32)(affinityPercent & 0xFFFF) / 100.0f;
        break;
    case DATSCRIPT_TERM_SOURCE_STAT:
        K_ASSERT(parameter < 5, 0x110);
        K_ASSERT(gDatScriptCtx.source != NULL, 0x111);
        result = (f32)(u32)datCalcGetTotalStat(gDatScriptCtx.source, parameter & 0xFFFF);
        break;
    case DATSCRIPT_TERM_TARGET_STAT:
        K_ASSERT(parameter < 5, 0x11A);
        K_ASSERT(gDatScriptCtx.target != NULL, 0x11B);
        result = (f32)(u32)datCalcGetTotalStat(gDatScriptCtx.target, parameter & 0xFFFF);
        break;
    case DATSCRIPT_TERM_SKILL_HIT_RATE:
        K_ASSERT(gDatScriptCtx.skillId < SKILL_ACTIVE_COUNT, 0x11F);
        skill = &gBtlSkillTable[gDatScriptCtx.skillId];
        if (skill->flags & BTL_SKILL_FLAG_WEAPON) {
            K_ASSERT(gDatScriptCtx.source != NULL, 0x122);
            result = (f32)(u32)datCalcGetPhysicalAttackStat(gDatScriptCtx.source, 1);
        } else {
            result = (f32)(u32)skill->hitRate;
        }
        break;
    case DATSCRIPT_TERM_SKILL_STATUS_RATE:
        K_ASSERT(gDatScriptCtx.skillId < SKILL_ACTIVE_COUNT, 0x129);
        result = (f32)(u32)gBtlSkillTable[gDatScriptCtx.skillId].statusRate;
        break;
    /* Term 19 uses physical attack for weapons or ALL_OUT. Otherwise the context parameter, not the term
     * argument, selects HP power (1) or SP power (2); other values assert. Term 21 reads the separate +0x26 column.
     * Normal magic damage uses terms 14, 19, 13, 12, 23 and 25; a non-PC source also uses target defense. */
    case DATSCRIPT_TERM_SKILL_POWER:
        K_ASSERT(gDatScriptCtx.skillId < SKILL_ACTIVE_COUNT, 0x12D);
        skill = &gBtlSkillTable[gDatScriptCtx.skillId];
        if ((skill->flags & BTL_SKILL_FLAG_WEAPON) || (skill->effectKind == BTL_SKILL_EFFECT_ALL_OUT)) {
            K_ASSERT(gDatScriptCtx.source != NULL, 0x131);
            result = (f32)(u32)datCalcGetPhysicalAttackStat(gDatScriptCtx.source, 0);
        } else if (gDatScriptCtx.parameter == 1) {
            result = (f32)skill->power;
        } else if (gDatScriptCtx.parameter == 2) {
            result = (f32)skill->spPower;
        } else {
            K_ASSERT(0, 0x13C);
        }
        break;
    case DATSCRIPT_TERM_SKILL_CRIT_RATE:
        K_ASSERT(gDatScriptCtx.skillId < SKILL_ACTIVE_COUNT, 0x141);
        result = (f32)(u32)gBtlSkillTable[gDatScriptCtx.skillId].critRate;
        break;
    case DATSCRIPT_TERM_SKILL_RAW_COLUMN:
        K_ASSERT(gDatScriptCtx.skillId < SKILL_ACTIVE_COUNT, 0x145);
        result = (f32)(u32)gBtlSkillTable[gDatScriptCtx.skillId].formulaConstant;
        break;
    case DATSCRIPT_TERM_CONSTANT_31000:
        result = 31000.0f;
        break;
    case DATSCRIPT_TERM_LEVEL_DIFF_SCALE: {
        s16 sourceLevel;
        s16 targetLevel;
        s16 diff;
        K_ASSERT(gDatScriptCtx.source != NULL, 0x14C);
        K_ASSERT(gDatScriptCtx.target != NULL, 0x14D);
        sourceLevel = datCalcGetLevel(gDatScriptCtx.source) & 0xFF;
        targetLevel = datCalcGetLevel(gDatScriptCtx.target) & 0xFF;
        diff = sourceLevel - targetLevel;
        if (diff < -0x1F) {
            diff = -0x1F;
        } else if (diff > 0x1F) {
            diff = 0x1F;
        }
        if (gBtl != NULL) {
            result = gDatScriptLevelDiffScale[(s16)(diff + 0x1F)];
        } else {
            result = gDatScriptLevelDiffScale[(s16)(diff + 0x5E)];
        }
        break;
    }
    case DATSCRIPT_TERM_LEVEL_STEP_SCALE: {
        s16 sourceLevel;
        s16 targetLevel;
        s16 step;
        K_ASSERT(gDatScriptCtx.source != NULL, 0x172);
        K_ASSERT(gDatScriptCtx.target != NULL, 0x173);
        sourceLevel = datCalcGetLevel(gDatScriptCtx.source) & 0xFF;
        targetLevel = datCalcGetLevel(gDatScriptCtx.target) & 0xFF;
        if (targetLevel < sourceLevel) {
            step = (sourceLevel - targetLevel) - 1;
        } else {
            step = (sourceLevel - targetLevel) + 1;
        }
        step /= 3;
        if (step < -6) {
            step = -6;
        } else if (step > 6) {
            step = 6;
        }
        result = gDatScriptDamageStepScale[step + 6];
        break;
    }
    case DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER: {
        s16 tier;
        K_ASSERT(gDatScriptCtx.source != NULL, 0x185);
        tier = (s16)(datCalcGetTotalStat(gDatScriptCtx.source, 1) & 0xFF) / 10;
        if (tier > 9) {
            tier = 9;
        }
        result = (f32)gDatScriptTierPower10[tier];
        break;
    }
    case DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER: {
        s16 tier;
        K_ASSERT(gDatScriptCtx.source != NULL, 0x18D);
        tier = (s16)(datCalcGetTotalStat(gDatScriptCtx.source, 1) & 0xFF) / 5;
        if (tier > 0x14) {
            tier = 0x14;
        }
        result = (f32)gDatScriptTierPower21[tier];
        break;
    }
    case DATSCRIPT_TERM_ROUND_UP_COUNT_PLUS_1:
        result = (f32)(gBtl->roundUpCount + 1);
        break;
    case DATSCRIPT_TERM_PREVIOUS_RESULT:
        result = (f32)gDatScriptCtx.result;
        break;
    case DATSCRIPT_TERM_SOURCE_EVASION:
        K_ASSERT(gDatScriptCtx.source != NULL, 0x19B);
        result = (f32)(u32)datCalcGetDefenseEquipmentStat(gDatScriptCtx.source, 0);
        break;
    case DATSCRIPT_TERM_SOURCE_DEFENSE:
        K_ASSERT(gDatScriptCtx.source != NULL, 0x19F);
        result = (f32)(u32)datCalcGetDefenseEquipmentStat(gDatScriptCtx.source, 1);
        break;
    case DATSCRIPT_TERM_TARGET_EVASION:
        K_ASSERT(gDatScriptCtx.target != NULL, 0x1A3);
        result = (f32)(u32)datCalcGetDefenseEquipmentStat(gDatScriptCtx.target, 0);
        break;
    case DATSCRIPT_TERM_TARGET_DEFENSE:
        K_ASSERT(gDatScriptCtx.target != NULL, 0x1A7);
        result = (f32)(u32)datCalcGetDefenseEquipmentStat(gDatScriptCtx.target, 1);
        break;
    case DATSCRIPT_TERM_LEVEL_DIFF_SCALE_BATTLE: {
        s16 sourceLevel;
        s16 targetLevel;
        s16 diff;
        K_ASSERT(gDatScriptCtx.source != NULL, 0x1AB);
        K_ASSERT(gDatScriptCtx.target != NULL, 0x1AC);
        sourceLevel = datCalcGetLevel(gDatScriptCtx.source) & 0xFF;
        targetLevel = datCalcGetLevel(gDatScriptCtx.target) & 0xFF;
        diff = sourceLevel - targetLevel;
        if (diff < -0x1F) {
            diff = -0x1F;
        } else if (diff > 0x1F) {
            diff = 0x1F;
        }
        result = gDatScriptLevelDiffScale[diff + 0x1F];
        break;
    }
    case DATSCRIPT_TERM_ESCAPE_ATTEMPTS:
        result = (f32)(u32)gBtl->escapeAttempts;
        break;
    default:
        K_ASSERT(0, 0x1CB);
        break;
    }
    return result;
}

/* ---- Straggler recovery: 0x311190-0x3112E0 ---- */
/* Removing this loses datScriptSetCalculationResult (MATCH nd0 -> MISMATCH nd16) - measured W161. */
// FUN_00311180
u32 datScriptNoOpCommand(void)
{
  return 1;
}
#pragma opt_common_subs reset
#pragma optimization_level 1
// FUN_00311190
void datScriptSetCalculationResult(s32 value)
{
    gDatScriptCtx.flags |= 1;
    gDatScriptCtx.result = value;
}

#pragma optimization_level 2

// FUN_003111C0
u32 datScriptReturnTrueCommand(void)

{
  scrSetIntReturnVal(1);
  return 1;
}



















/* W323 measured: opt_loop_invariants on nd116 -> 93, object 280/288; reset nd116, object 284/288. */

















































































/* W389 classification: register-colouring floor; baseline nd18/object324/336. Six singles and all 15 knob pairs were neutral; declaration-order swap stayed nd18. */





























/* W323 measured: opt_common_subs off nd1570 -> 1489, object 2252/2256; reset nd1570. */















/* W367 measured: opt_lifetimes on nd6788 -> 6786, object 10264/10304; baseline object 10264/10304. */





#pragma opt_lifetimes reset
/* W367 measured: opt_lifetimes on nd1103 -> 1066, object 1708/1712; baseline object 1712/1712. */





#pragma opt_lifetimes reset
/* W367 measured: opt_lifetimes on nd1919 -> 1916, object 4928/5008; baseline object 4928/5008. */





















































































/* W323 measured: opt_common_subs off nd152 -> 147, object 236/288; reset nd152. */
#pragma opt_common_subs on











































































/* W323 measured: opt_common_subs off nd166 -> 139, object 392/416; reset nd166. */

























/* W323 measured: opt_loop_invariants on nd407 -> 404, object 716/736; reset nd407. */

















































































































































































































































































// FUN_003111f0
u32 datScriptIsSourcePc(void)
{
    K_ASSERT(gDatScriptCtx.source != NULL, 0x205);
    return !(gDatScriptCtx.source->flags & UNIT_FLAG_ENEMY);
}
#pragma opt_common_subs reset





// Provisional name: that flag bit 2 of the skill table row is the 'weapon' (physical) bit, ran in 133 flips as the formulas' test, never compared with a displayed skill
// FUN_00311250
u32 datScriptIsWeaponSkill(void)
{
    K_ASSERT(gDatScriptCtx.skillId < SKILL_ACTIVE_COUNT, 0x222);
    return (gBtlSkillTable[gDatScriptCtx.skillId].flags & BTL_SKILL_FLAG_WEAPON) != 0;
}





 
// FUN_003112c0
u8 datScriptIsCurrent(ScrData* scr)
{
    return sDatScriptCurrent == scr;
}

// Recovered sibling: datScriptEvalTerm's Ghidra window ran to 0x00311190, but its own
// `jr $ra` is at 0x0031116c followed by four padding nops. A separate 16-byte
// function begins at 0x00311180 (addiu $v0, $zero, 1 / jr $ra / nop / nop) and is
// reached only through a raw pointer stored at ELF file offset 0x6b94b8, never by
// a direct jal, which is why Ghidra never split it out.
// FUN_003112E0
u32 datScriptRestorePartyCommand(void)

{
  datCalcInitializeCharacters();
  return 1;
}

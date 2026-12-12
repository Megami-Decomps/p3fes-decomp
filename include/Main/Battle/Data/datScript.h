#ifndef DATSCRIPT_H
#define DATSCRIPT_H

#include "Utils.h"

typedef struct ScrData ScrData;
typedef struct DatUnit DatUnit;

/* Selectors of datScriptEvalTerm; the second argument is interpreted by the selected term.
 * datCalcGetDefenseEquipmentStat reads boots evasion for selector 0 and armor defense for 1. */
typedef enum DatScriptTerm {
    DATSCRIPT_TERM_SOURCE_LEVEL = 1,
    DATSCRIPT_TERM_TARGET_LEVEL = 2,
    DATSCRIPT_TERM_SOURCE_HP = 3,
    DATSCRIPT_TERM_TARGET_HP = 4,
    DATSCRIPT_TERM_SOURCE_MAX_HP = 5,
    DATSCRIPT_TERM_TARGET_MAX_HP = 6,
    DATSCRIPT_TERM_SOURCE_SP = 7,
    DATSCRIPT_TERM_TARGET_SP = 8,
    DATSCRIPT_TERM_SOURCE_MAX_SP = 9,
    DATSCRIPT_TERM_TARGET_MAX_SP = 10,
    DATSCRIPT_TERM_SOURCE_SKILL_ELEMENT_AFFINITY = 11, // Provisional name: the formula returns only the affinity rate, not its class bits.
    DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY = 12, // Provisional name: the formula returns only the affinity rate, not its class bits.
    DATSCRIPT_TERM_SOURCE_STAT = 13,
    DATSCRIPT_TERM_TARGET_STAT = 14,
    DATSCRIPT_TERM_SOURCE_ELEMENT_RATE = 15, // Provisional name: the element is derived from the skill and its status-mask parameter.
    DATSCRIPT_TERM_TARGET_ELEMENT_RATE = 16, // Provisional name: the element is derived from the skill and its status-mask parameter.
    DATSCRIPT_TERM_SKILL_HIT_RATE = 17,
    DATSCRIPT_TERM_SKILL_STATUS_RATE = 18,
    DATSCRIPT_TERM_SKILL_POWER = 19,
    DATSCRIPT_TERM_SKILL_CRIT_RATE = 20,
    DATSCRIPT_TERM_SKILL_RAW_COLUMN = 21, // Provisional name: the purpose of the skill table's column at 0x26 is unknown.
    DATSCRIPT_TERM_CONSTANT_31000 = 22,
    DATSCRIPT_TERM_LEVEL_DIFF_SCALE = 23, // Provisional name: the alternate table segment outside battle is not identified.
    DATSCRIPT_TERM_LEVEL_STEP_SCALE = 24, // Provisional name: the name describes the stepped level lookup, not its intended balance role.
    DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER = 25, // Provisional name: whether this lookup's output represents power outside the observed formula is unknown.
    DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER = 26, // Provisional name: whether this lookup's output represents power outside the observed formula is unknown.
    DATSCRIPT_TERM_ROUND_UP_COUNT_PLUS_1 = 27, // Provisional name: the count and offset are known, but not the intended formula role.
    DATSCRIPT_TERM_PREVIOUS_RESULT = 28,
    DATSCRIPT_TERM_SOURCE_EVASION = 29,
    DATSCRIPT_TERM_SOURCE_DEFENSE = 30,
    DATSCRIPT_TERM_TARGET_EVASION = 31,
    DATSCRIPT_TERM_TARGET_DEFENSE = 32,
    DATSCRIPT_TERM_LEVEL_DIFF_SCALE_BATTLE = 33, // Provisional name: this always takes the battle table segment; an in-battle-only usage contract is not established.
    DATSCRIPT_TERM_ESCAPE_ATTEMPTS = 34,
} DatScriptTerm;

u8 datScriptIsCurrent(ScrData* scr); 
u32 datScriptIsWeaponSkill(void);
/* The `handler` argument of datScriptRunFormula: the formula slot of the three tables (slot 0 = the no-op formula). Slots not named here are called with plain
 * numbers. The recovery slots are the cure rolls of btlActionRollBadStatusCures: slot 8 + the bit index of the ailment (charm bit 0 .. shock bit 6). */
typedef enum
{
    DATFORMULA_PHYSICAL = 1, /* both physical healing and physical damage */
    DATFORMULA_MAGIC_DAMAGE = 0x2,
    DATFORMULA_MAGIC_HEALING = 0x3,
    DATFORMULA_HIT_RATE = 4,         /* datCalcRollHitOutcome */
    DATFORMULA_CRITICAL = 5,         /* datCalcRollHitKind */
    DATFORMULA_ESCAPE = 7,           /* datCalcRollEscape */
    DATFORMULA_RECOVER_CHARM = 8,
    DATFORMULA_RECOVER_DISTRESS = 9,
    DATFORMULA_RECOVER_DIZZY = 0xa,
    DATFORMULA_RECOVER_FEAR = 0xb,
    DATFORMULA_RECOVER_RAGE = 0xc,
    DATFORMULA_RECOVER_FREEZE = 0xd,
    DATFORMULA_RECOVER_SHOCK = 0xe,
    DATFORMULA_ALL_OUT_DAMAGE = 0xf,
    DATFORMULA_AILMENT_RATE = 0x10,
} DatFormulaId;

/* Runs calculation script `handler` for a command of `source` on `target` and returns its published result. */
s32 datScriptRunFormula(u32 handler, DatUnit* source, DatUnit* target, u16 skillId, u32 parameter);

/* The three tables of 17 formula handlers datScriptRunFormula picks from (slot 0 = no result published, slots 1..16 the formulas):
 * Normal (0x69aa90), Easy (0x69aae0, FLG_DIFFICULTY_EASY) and Hard (0x69ab30, FLG_DIFFICULTY_HARD). */
extern void (*gDatFormulaTableNormal[])(void);
extern void (*gDatFormulaTableEasy[])(void);
extern void (*gDatFormulaTableHard[])(void);

u32 datScriptIsSourcePc(void);

#endif
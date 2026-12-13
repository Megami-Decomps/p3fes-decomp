#ifndef BTLSKILLDATA_H
#define BTLSKILLDATA_H

#include "Utils.h"

typedef enum BtlSkillKind
{
    BTL_SKILL_KIND_ALL_CANDIDATES_1 = 0x1,
    BTL_SKILL_KIND_ALL_CANDIDATES_2 = 0x2,
} BtlSkillKind;

/* BtlSkillData::costType (retail skill table: the physical skills cost HP, the spells SP). */
typedef enum
{
    BTL_SKILL_COST_NONE,
    BTL_SKILL_COST_HP,
    BTL_SKILL_COST_SP
} BtlSkillCost;

/* BtlSkillData::type (the table: 0 for damage and support skills, 1 for the skills that inflict their badStatusMask -- Bufu line: Freeze,
 * Zio line: Shock, the ailment spells --, 2 for the cures (Patra, Salvation), 3 for the ones that inflict one bit of the mask at random). */
typedef enum
{
    BTL_SKILL_TYPE_NONE,
    BTL_SKILL_TYPE_INFLICT,
    BTL_SKILL_TYPE_CURE,
    BTL_SKILL_TYPE_INFLICT_ONE_OF
} BtlSkillType;

/* BtlSkillData::damageClass: the damage class. datCalcCalcDamage reads the attack and defence terms of the user and target from it (1: attack 0,
 * defence 3, clears the user's 0x80000 buff = Power Charge; 2: attack 1, clears 0x100000 = Mind Charge); in the table the weapon skills are 1
 * and the spells 2. */
typedef enum
{
    BTL_SKILL_DAMAGE_PHYSICAL = 1,
    BTL_SKILL_DAMAGE_MAGIC = 2
} BtlSkillDamageClass;

/* BtlSkillData::effectKind / spEffectKind: how datCalcCalcDamage turns `power` into the HP (or SP) change, read from its switch. */
typedef enum
{
    BTL_SKILL_EFFECT_NONE,
    BTL_SKILL_EFFECT_DAMAGE_FORMULA,         /* 1: damage from the attack / defence terms */
    BTL_SKILL_EFFECT_HEAL_FORMULA,           /* 2: heal from the same terms (Dia line) */
    BTL_SKILL_EFFECT_REDUCE_TO_POWER,        /* 3: leaves the target at `power` */
    BTL_SKILL_EFFECT_DAMAGE_FIXED,           /* 4: `power` */
    BTL_SKILL_EFFECT_HEAL_FIXED,             /* 5: `power` */
    BTL_SKILL_EFFECT_DAMAGE_50,              /* 6: 50 */
    BTL_SKILL_EFFECT_HEAL_50,                /* 7: 50 */
    BTL_SKILL_EFFECT_DAMAGE_PERCENT_CURRENT, /* 8: power % of the current HP */
    BTL_SKILL_EFFECT_HEAL_PERCENT_CURRENT,   /* 9 */
    BTL_SKILL_EFFECT_DAMAGE_PERCENT_MAX,     /* 10: power % of the maximum */
    BTL_SKILL_EFFECT_HEAL_PERCENT_MAX,       /* 11 */
    BTL_SKILL_EFFECT_DRAIN_FORMULA,          /* 12: formula damage, at most the target's current value (Life / Spirit Drain) */
    BTL_SKILL_EFFECT_DRAIN_FIXED,            /* 13: `power`, at most the current value */
    BTL_SKILL_EFFECT_DAMAGE_SPLIT,           /* 14: formula damage divided by the hit count */
    BTL_SKILL_EFFECT_HEAL_RANDOM,            /* 15: a random amount below `power` */
    BTL_SKILL_EFFECT_ALL_OUT                 /* 16: the All-Out attacks (retail table: All-Out 2/3/4 and their L versions) */
} BtlSkillEffect;

/* BtlSkillData::flags */
typedef enum
{
    BTL_SKILL_FLAG_USER_HP_SACRIFICE = 0x1,    /* An HP-cost skill stays usable when the user's HP equals its cost (datCalcGetSkillUsability allows the equality, not an underpayment); the queued self result then reduces a PC to 1 HP and otherwise marks the user DEAD. Skill IDs 0x28, 0x5f, 0xec, 0x135, 0x157 carry it; only 0x157 costs HP */
    BTL_SKILL_FLAG_WEAPON = 0x2,         /* Physical: the user swings its weapon and moves to the target (datCalcIsWeaponSkill); 16 of 464 rows */
    BTL_SKILL_FLAG_SP_COST_IS_PERCENT = 0x10, /* SP cost only: costRate is a percent of the maximum SP when set, else a flat amount; an HP cost always uses costRate as a percent (datCalcGetSkillCost) */
    BTL_SKILL_FLAG_CHECK_USEFUL = 0x8,   /* Enables the usefulness checks that can REJECT a command (btlSkillGetUnusableReasonCommand, btlSkillGetUnusableReasonTargets, btlSkillGetTargetBuffReason, btlSkillGetAllTargetsBuffReason in btlVoice.c: no target left, buffs already active, no effect); with the bit clear all four return 0 and nothing is refused on those grounds. It does not make a skill usable: the battle skill list takes a skill by flags2 mask 2 (btlEffect.c), the HP/SP cost check is datCalcGetSkillUsability, and setting the bit on a skill leads to the error banner of btlAction.c's command check, never to permission to use it */
    BTL_SKILL_FLAG_SUPPRESS_MISS_GLYPH = 0x20,
} BtlSkillFlag;

/* BtlSkillData::targetKind: the sides btlTargetSelectionCollectUnits collects (a bit mask; 1 = own side, 2 = opposing side, 3 = both, 4 = persona units). */
typedef enum
{
    BTL_TARGET_SIDE_OWN = 0x1,
    BTL_TARGET_SIDE_OPPOSING = 0x2,
    BTL_TARGET_SIDE_PERSONA = 0x4
} BtlTargetSide;

/* BtlSkillData::targetFilterFlags: the filter bits of btlTargetSelectionCollectUnits (a bit mask). */
typedef enum
{
    BTL_TARGET_FILTER_SELF_ONLY = 0x1,     /* only the actor itself (Power Charge, Mind Charge, Dark Embrace, Paradigm Shift) */
    BTL_TARGET_FILTER_EXCLUDE_SELF = 0x2,  /* skip the actor */
    BTL_TARGET_FILTER_INCLUDE_DEAD = 0x4,  /* dead units count */
    BTL_TARGET_FILTER_DOWNED_ONLY = 0x8    /* only units that are DOWN */
} BtlTargetFilter;

/* SKILL #1: 0x2c bytes per skill ID (see docs/bindings.md). The battle skill list tests flags2 mask 2 for
 * inclusion, separately from usability. Column +0x26 supplies term 21 to formula slot 6. */
typedef struct BtlSkillData
{
    u8 flags;       // 0x00. Bit mask of BtlSkillFlag: 0x1 HP sacrifice, 0x2 physical (the user swings its weapon and moves to the target), 0x8 enables the usefulness checks (CHECK_USEFUL: it does not mean 'usable in battle'), 0x10 SP cost is a percent, 0x20 suppress the miss glyph
    u8 flags2;      // 0x01
    u8 damageClass; // 0x02. Damage class: 1 is physical; necessary but not sufficient for btlSkillAllowsPersonaApproach (character bit 0x10 and the command bit are tested separately)
    u8 costType;    // 0x03. 1 = costs HP, 2 = costs SP
    u16 costRate;   // 0x04 percent of max HP, or of max SP when BTL_SKILL_FLAG_SP_COST_IS_PERCENT is set; the flat SP cost when it is clear
    u16 costBase;   // 0x06 flat amount added to the percentage
    u8 kind;        // 0x08
    u8 targetKind;  // 0x09. Bit mask of BtlTargetSide
    u8 targetFilterFlags; // 0x0a. Bit mask of BtlTargetFilter
    u8 pad_000b;
    /* Passed as statusMask to btlTargetSelectionCollectUnits. Except for SELF_ONLY, Persona-side collection and
     * DOWNED_ONLY, a nonzero mask requires a bad status other than DOWN and excludes units with any masked bit.
     * This is not a BED ID: btlEffectFormatSkillBedPath takes the skill ID, and effectKind (+0x11) selects the
     * HP calculation. */
    u16 targetStatusExclusionMask;   // 0x0c
    u8 hitRate;     // 0x0e. Percent: 100 or more skips the hit roll once datCalcRollHitOutcome's eligibility checks (fear, resistance, exclusions) pass; it does not guarantee the outcome, damage term 17 for non-physical skills
    u8 minHits;     // 0x0f. Nonweapon hits: return minHits when minHits >= maxHits; otherwise draw in [minHits, maxHits).
    u8 maxHits;     // 0x10. Exclusive upper bound for that draw. Weapons take a separate path (datCalcRollHitCount).
    u8 effectKind;  // 0x11. HP effect kind of datCalcCalcDamage (5 heal, 9 heal % of current, 0xb heal % of max, 4/8/10/13 fixed damage kinds, 1/12/14 formula damage)
    s16 power;      // 0x12. HP power of datCalcCalcDamage
    u8 spEffectKind; // 0x14. SP effect kind of datCalcCalcDamage
    u8 pad_0015;
    s16 spPower;    // 0x16. SP power of datCalcCalcDamage
    u8 type;        // 0x18
    u8 statusRate;  // 0x19. Base chance in percent of the bad status the skill inflicts: 100 or more skips the formula roll after the resistance checks, otherwise datScriptRunFormula's formula decides (datCalcRollBadStatus; damage-formula term 18)
    u8 pad_001a[2];
    u32 badStatusMask; // 0x1c. Bad-status set as UNIT_BADSTATUS_* bits (low 24 bits): inflicted by type 1 skills (type 3 picks one bit at random), cured by type 2 skills; a type 1 skill with the DEAD bit is an instant-death skill (btlTargetCalcActionResults, datCalcCanKnockDown)
    u32 buffMask; // 0x20. The buff mask of the skill: DAT_BUFFMASK_* bits (up / down pairs per stat, the special buffs, clear buffs / debuffs; Main/Battle/Data/datBuffIds.h), tested by datCalcAddBuffLevelsByMask / datCalcHasBuffStates
    u8 specialRule; // 0x24. Special rule selector the damage / voice / action code switches on (disc decode: 1 Ghastly Wail, 2 Getsu-ei, 3 Zan-ei, 4 Vorpal Blade family, 5 Weary Thrust family, 6 Trafuri, 7 Heartbreaker, 8 Cruel Attack / Vile Assault, 9 Giga Spark, 10 Great Seal; 0 = none)
    u8 critRate;    // 0x25. Percent chance of a critical: exactly 100 sets the threshold to 100 (the roll is still drawn in datCalc), after datCalcRollHitKind's exclusions; it does not guarantee a critical, damage term 20
    u8 formulaTerm21;      // 0x26. Damage term 21 reads it
    u8 pad_0027;    // 0x27. 0 in all 464 rows of SKILL.TBL and SKILL_F.TBL
    u16 damageFloor; // 0x28. Lower bound of the damage work value in datCalcCalcDamage
    u8 pad_002a[2];
} BtlSkillData;

/* The skill/item table (0x007ce3f8, a gp global). */
extern BtlSkillData* gBtlSkillTable;

/* The per-weapon table (0x007ce484, a gp global pointer): the hit-rate percent per held-weapon type and hit class (btlTargetCalcActionResults divides the
 * entry by 100), then the hit animation id per weapon type and hit (btlAction). Both halves are eight rows of three u8 columns. */
typedef struct BtlWeaponTable
{
    u8 hitRates[8][3];  // 0x00
    u8 animation[8][3]; // 0x18
} BtlWeaponTable;
extern BtlWeaponTable* gBtlWeaponTable;

/* BtlSkillData.specialRule (SKILL.TBL +0x24; 0 = none) */
#define BTL_SKILL_RULE_GHASTLY_WAIL 0x1
#define BTL_SKILL_RULE_GETSU_EI 0x2
#define BTL_SKILL_RULE_ZAN_EI 0x3
#define BTL_SKILL_RULE_VORPAL_BLADE 0x4
#define BTL_SKILL_RULE_WEARY_THRUST 0x5
#define BTL_SKILL_RULE_TRAFURI 0x6
#define BTL_SKILL_RULE_HEARTBREAKER 0x7
#define BTL_SKILL_RULE_CRUEL_ATTACK 0x8
#define BTL_SKILL_RULE_GIGA_SPARK 0x9
#define BTL_SKILL_RULE_GREAT_SEAL 0xa

#endif

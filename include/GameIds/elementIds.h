#ifndef GAMEIDS_ELEMENTIDS_H
#define GAMEIDS_ELEMENTIDS_H

/* Element ids and affinity flags of the battle data.
 *
 * Element id: the attribute column of a skill (gDatSkillAttrTable[skillId].attr, datCalcGetSkillAttribute) and the column of an
 * affinity query (datCalcGetUnitAffinity(unit, element): K_Assert(element < 0x13); the enemy table gDatEnemyAffinityRows has 0x10 columns per
 * enemy). The order is read from retail's own data:
 *   - the passive skills 0x1d0.. come as Resist/Null/Repel/Absorb per element and datCalcGetUnitAffinity maps them to
 *     the element columns 0 (Slash), 1 (Strike), 2 (Pierce), 3 (Fire), 4 (Ice), 5 (Elec), 6 (Wind), 8 (Light), 9 (Dark);
 *   - column 7 is the one Masakados (skill 0x1fb, "nullify everything but") skips: Almighty;
 *   - columns 10..15 take the ailment passives: Null Charm 0x1f2 (10), Null Poison 0x1f9 (11), Null Distress 0x1f3 (12),
 *     Null Panic 0x1f4 (13), Null Fear 0x1f5 (14), Null Rage 0x1f6 (15); datCalcBadStatusFlagToElement maps the status bits of a skill's
 *     badStatusMask onto the same columns (Charm 1 -> 10, Poison 0x80 -> 11, Distress 2 -> 12, Dizzy/Panic 4 -> 13,
 *     Fear 8 -> 14, Rage 0x10 -> 15, Freeze -> Ice, Shock -> Elec, death 0x80000 -> Dark);
 *   - the attribute column of the retail skill table (SKILL.TBL) holds 16 for the healing skills (Dia, Media, Patra...),
 *     17 for the buffs and debuffs (Tarukaja, Sukunda...), 18 for the rest (Summon, Traesto, Arcana Shift...) and 0xff for
 *     the unused rows; datCalcGetUnitAffinity answers 100 for 16..18 without looking at any table. */
typedef enum ElementId
{
    ELEMENT_NONE = -1,   /* datCalcGetUnitAffinity answers 0 */
    ELEMENT_SLASH = 0,
    ELEMENT_STRIKE = 1,
    ELEMENT_PIERCE = 2,
    ELEMENT_FIRE = 3,
    ELEMENT_ICE = 4,
    ELEMENT_ELEC = 5,
    ELEMENT_WIND = 6,
    ELEMENT_ALMIGHTY = 7,
    ELEMENT_LIGHT = 8,
    ELEMENT_DARK = 9,
    ELEMENT_CHARM = 10,
    ELEMENT_POISON = 11,
    ELEMENT_DISTRESS = 12,
    ELEMENT_PANIC = 13,
    ELEMENT_FEAR = 14,
    ELEMENT_RAGE = 15,
    ELEMENT_HEAL = 16,
    ELEMENT_SUPPORT = 17,
    ELEMENT_OTHER = 18,
    ELEMENT_COUNT = 0x13,           /* K_Assert(element < 0x13) in datCalcGetUnitAffinity */
    ELEMENT_AFFINITY_COLUMNS = 0x10 /* columns per enemy row of the affinity table (DatAffinityRow::element) */
} ElementId;

/* One bit per element, as datCalcGetElementBit(element) returns it: 1 << (element + 1), so ELEMENT_NONE is bit 0 and Slash bit 1. The hit test
 * (datCalcRollHitOutcome), the AI skill-attribute conditions and btlEffect's cast code test these masks. */
#define ELEMENT_BIT(element) (1 << ((element) + 1))
#define ELEMENT_MASK_PHYSICAL  (ELEMENT_BIT(ELEMENT_SLASH) | ELEMENT_BIT(ELEMENT_STRIKE) | ELEMENT_BIT(ELEMENT_PIERCE)) /* 0x0e */
#define ELEMENT_MASK_NO_DAMAGE (ELEMENT_BIT(ELEMENT_NONE) | ELEMENT_BIT(ELEMENT_HEAL) | ELEMENT_BIT(ELEMENT_SUPPORT) | ELEMENT_BIT(ELEMENT_OTHER)) /* 0xe0001: no element, healing, support, other */
#define ELEMENT_MASK_DAMAGE    (ELEMENT_MASK_PHYSICAL | ELEMENT_BIT(ELEMENT_FIRE) | ELEMENT_BIT(ELEMENT_ICE) | ELEMENT_BIT(ELEMENT_ELEC) | \
                                ELEMENT_BIT(ELEMENT_WIND) | ELEMENT_BIT(ELEMENT_ALMIGHTY)) /* 0x1fe: Slash .. Almighty (Light and Dark are the instant-kill skills) */

/* Affinity word returned by datCalcGetUnitAffinity / datPersonaGetAffinityByPcId / datCalcGetUnitElementAffinity: the damage rate in percent in the low 16 bits and
 * the class flags in the top byte. The enemy table stores the class byte at +1 of each column and the rate/5 at +0 (the unpack multiplies the low byte
 * by five before any default: a nonzero encoded rate is kept as it is, and only a ZERO rate takes the class default below; the hard-mode weak rate
 * needs both FLG_DIFFICULTY_HARD and a caller that allows it, datPersona.c passes 0 and so never scales). The
 * names are the AI condition names of the retail condition table: MYMUKOU (null), MYHANSYA (repel), MYKYUSYU (absorb),
 * MYWEAK (weak) read exactly these bits (btlEffect.c btlCond_MY*), and the camp status screen picks its icon frame in the
 * order absorb, repel, null, resist, weak. */
#define AFFINITY_RATE_MASK 0x0000ffff
#define AFFINITY_NULL      0x01000000 /* MYMUKOU */
#define AFFINITY_REPEL     0x02000000 /* MYHANSYA */
#define AFFINITY_ABSORB    0x04000000 /* MYKYUSYU */
#define AFFINITY_WEAK      0x08000000 /* MYWEAK: default rate 125 when the encoded rate is zero (150 with flag 0x1319 on a hard-mode unpack); an encoded rate is kept: UNIT.TBL has weak entries of 75 and 10 */
#define AFFINITY_RESIST    0x10000000 /* default rate 50 when the encoded rate is zero; an encoded rate is kept */
#define AFFINITY_UNK_29    0x20000000 /* set on 25 enemy columns, all with an encoded rate (21 x 100, 2 x 50, 2 x 150); the zero-rate default treats it like null/repel/absorb (100). No further class meaning is claimed */

/* Damage rate in percent in the low 16 bits of an affinity word (datCalcUnpackAffinity / datCalcGetUnitAffinity): resist 50, neutral 100, weak 125, and 150 once flag 0x1319 is set. */
#define AFFINITY_RATE_RESIST    0x32
#define AFFINITY_RATE_NEUTRAL   0x64
#define AFFINITY_RATE_WEAK      0x7d
#define AFFINITY_RATE_WEAK_HARD 0x96

#endif

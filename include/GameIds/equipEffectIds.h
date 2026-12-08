#ifndef GAMEIDS_EQUIPEFFECTIDS_H
#define GAMEIDS_EQUIPEFFECTIDS_H

/* Equipment effect ids (DatEquipment::effect, the `effect` argument of datCalcCountEquipmentWithEffect and
 * datCalcUnitHasEquipmentEffect). Only the ids the battle code gives away are named, each with its evidence:
 *   - HP / SP up: datCalcGetMaxHp / datCalcGetMaxSp add `count * N` per piece of equipment with the effect;
 *   - the effects that stand in for a passive skill: the same condition reads `datCalcHasSkill(unit, SKILL_X) ||
 *     <effect count>` (datCalc.c hit/damage code, btlMain.c's auto-buffs). The id order matches the skill order.
 * The rest (the race killers 0x24..0x30 / 0x90..0xa9, the ailment adds 0x31..0x42, the resists 0x49..0x63) are described by the
 * add-effect help text and stay numbers. */
typedef enum EquipEffectId
{
    EQUIP_EFFECT_HP_UP_10 = 0x1a,
    EQUIP_EFFECT_HP_UP_20 = 0x1b,
    EQUIP_EFFECT_HP_UP_30 = 0x1c,
    EQUIP_EFFECT_HP_UP_40 = 0x1d,
    EQUIP_EFFECT_HP_UP_50 = 0x1e,
    EQUIP_EFFECT_SP_UP_10 = 0x1f,
    EQUIP_EFFECT_SP_UP_20 = 0x20,
    EQUIP_EFFECT_SP_UP_30 = 0x21,
    EQUIP_EFFECT_SP_UP_40 = 0x22,
    EQUIP_EFFECT_SP_UP_50 = 0x23,
    EQUIP_EFFECT_HP_UP_100 = 0x8e,
    EQUIP_EFFECT_SP_UP_100 = 0x8f,
    EQUIP_EFFECT_FIRE_BOOST = 0xad,       /* = SKILL_FIRE_BOOST */
    EQUIP_EFFECT_ICE_BOOST = 0xae,        /* = SKILL_ICE_BOOST */
    EQUIP_EFFECT_ELEC_BOOST = 0xaf,       /* = SKILL_ELEC_BOOST */
    EQUIP_EFFECT_WIND_BOOST = 0xb0,       /* = SKILL_WIND_BOOST */
    EQUIP_EFFECT_COUNTER = 0xb1,          /* = SKILL_COUNTER */
    EQUIP_EFFECT_COUNTERSTRIKE = 0xb2,    /* = SKILL_COUNTERSTRIKE */
    EQUIP_EFFECT_HIGH_COUNTER = 0xb3,     /* = SKILL_HIGH_COUNTER */
    EQUIP_EFFECT_AUTO_TARUKAJA = 0xb4,    /* = SKILL_AUTO_TARUKAJA */
    EQUIP_EFFECT_AUTO_RAKUKAJA = 0xb5,    /* = SKILL_AUTO_RAKUKAJA */
    EQUIP_EFFECT_AUTO_SUKUKAJA = 0xb6,    /* = SKILL_AUTO_SUKUKAJA */
    EQUIP_EFFECT_RESIST_CHARM = 0xb7,     /* = SKILL_RESIST_CHARM */
    EQUIP_EFFECT_RESIST_DISTRESS = 0xb8,  /* = SKILL_RESIST_DISTRESS */
    EQUIP_EFFECT_RESIST_PANIC = 0xb9,     /* = SKILL_RESIST_PANIC */
    EQUIP_EFFECT_RESIST_FEAR = 0xba,      /* = SKILL_RESIST_FEAR */
    EQUIP_EFFECT_RESIST_RAGE = 0xbb,      /* = SKILL_RESIST_RAGE */
    EQUIP_EFFECT_RESIST_POISON = 0xbc     /* = SKILL_RESIST_POISON */
} EquipEffectId;

#endif

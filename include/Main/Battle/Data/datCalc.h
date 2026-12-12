#ifndef DATCALC_H
#define DATCALC_H

#include "type.h"
#include "Main/Battle/Data/datCalcAffinity.h"
#include "Main/Battle/Data/datCalcInit.h"

#define DATCALC_RAND_PERCENT 100

#define PASSIVESKILL_FLAG_REGENERATE1   (1 << 0) // 0x01
#define PASSIVESKILL_FLAG_REGENERATE2   (1 << 1) // 0x02
#define PASSIVESKILL_FLAG_REGENERATE3   (1 << 2) // 0x04
#define PASSIVESKILL_FLAG_INVIGORATE1   (1 << 3) // 0x08
#define PASSIVESKILL_FLAG_INVIGORATE2   (1 << 4) // 0x10
#define PASSIVESKILL_FLAG_INVIGORATE3   (1 << 5) // 0x20
#define PASSIVESKILL_FLAG_SPRINGOFLIFE1 (1 << 6) // 0x40. Junpei
#define PASSIVESKILL_FLAG_SPRINGOFLIFE2 (1 << 7) // 0x80. Chidori

typedef struct DatUnit DatUnit;
void datCalcAdvanceBuffTurns(DatUnit* unit);

// Weapon table entry returned by datGetWeaponRecord (0x28 bytes).
typedef struct DatCalcWeapon
{
    u8 pad_00[4];   // 0x00
    u32 category;   // 0x04
    u8 pad_08[0x16]; // 0x08
    u16 attr;       // 0x1e
    u8 pad_20[8];   // 0x20
} DatCalcWeapon;

typedef char DatCalcWeaponSizeCheck[(sizeof(DatCalcWeapon) == 0x28) ? 1 : -1];

// Skill card/item table entry returned by datGetSkillCardRecord (0x1c bytes).
typedef struct DatCalcSkillCard
{
    /* Low three bytes of the shop's u32 category mask (FclShopConsumableDef.categoryMask), nonzero in all
     * 224 ITEMTBL.BIN rows. itemType is its top byte, zero in those rows. */
    u8 pad_00[3];   // 0x00
    u8 itemType;    // 0x03. The item type the battle panel reads (bp_root panelDataType)
    u32 useClass;   // 0x04. Use class (ITEMTBL.BIN): 0 healing, 1 battle gem / sutra / magatama, 2 camp-only, 3 unusable
    u32 skillId;    // 0x08. Shared skill row, not a name match: Journey ITEM_MEDICINE (4001) uses skill 400, not SKILL_MEDICINE (401).
    u32 price;      // 0x0c. Price (the shop reads it as FclShopConsumableDef.price)
    u16 tierFlags;     // 0x10 // Provisional name: tier is our own word for those bits and no row of ITEMTBL.BIN or AEGIS_ITEMTBL.BIN has any of them set
    u16 unused12;   // 0x12. No code reads it (0 in 192 rows, 1 in 32)
    u32 unused14;   // 0x14. No code reads it (4 in 136 rows, 0 in 82)
    s32 tradeValue; // 0x18. Value the trade-in shops read (fclShopTradePrice), 0 in all 224 rows
} DatCalcSkillCard;

typedef char DatCalcSkillCardSizeCheck[(sizeof(DatCalcSkillCard) == 0x1c) ? 1 : -1];

// 007cdfcc. The table for ids 4000 and up that datParseItemTblFile points into the loaded table blob
extern DatCalcSkillCard* gDatSkillCardTable;

// Skill attribute table entry at gDatSkillAttrTable (2 bytes).
typedef struct DatCalcSkillAttr
{
    s8 attr;        // 0x00
    s8 useClass;    // 0x01. Use class: code only tests == 2 (passive skills: the camp skill pickers skip it, datGetSkillIconIndex gives icon 0xc); 0, 1 (34 fusion-linked rows) and -1 (unused ids) rest on the SKILL.TBL block alone (lb at 0x0017b4c4 and 0x0017d378)
} DatCalcSkillAttr;

typedef char DatCalcSkillAttrSizeCheck[(sizeof(DatCalcSkillAttr) == 2) ? 1 : -1];

// 007ce3f4. One record per skill id; the pointer is set by code outside the recovered functions
extern DatCalcSkillAttr* gDatSkillAttrTable;

u32 datCalcRand(u32 max);

u8 datCalcGetLevel(DatUnit* unit);
u16 datCalcGetHp(DatUnit* unit);
u16 datCalcGetSp(DatUnit* unit);
void datCalcSetHp(DatUnit* unit, u16 hp);
void datCalcSetSp(DatUnit* unit, u16 sp);
u16 datCalcGetMaxHp(DatUnit* unit);
u16 datCalcGetMaxSp(DatUnit* unit);
u32 datCalcSetBadStatus(DatUnit* unit, u32 badStatus);
u32 datCalcGetBadStatus(DatUnit* unit);
u32 datCalcGetUnitPhysicalCondition(DatUnit* unit);
u32 datCalcGetBadStatusNoDown(DatUnit* unit);
u32 datCalcClearBadStatus(DatUnit* unit, u32 badStatus);
u32 datCalcChkBadStatus(DatUnit* unit, u32 badStatus);
u32 datCalcHasSkill(DatUnit* unit, u16 skillId);
u16 datCalcCountEquipmentWithEffectById(u16 pcId, u16 effect);
u16 datCalcCountEquipmentWithEffect(DatUnit* unit, u16 effect);
u32 datCalcGetPassiveSkillFlags(DatUnit* unit);
u32 datCalcGetHeldWeaponType(DatUnit* unit);
s32 datCalcIsDead(const DatUnit* unit, s32 hpDelta);
u32 datCalcIsLowHp(DatUnit* unit);
u32 datCalcIsWeaponSkill(u16 skillId);
u32 datCalcHasBarrierAgainstSkill(DatUnit* unit, u16 skillId);
u32 datCalcUnpackAffinity(u16 applyHardMode, u16 packedWord);
s16 datCalcGetSkillAttribute(DatUnit* unit, u16 skillId);
u16* datCalcGetUnitSkills(DatUnit* unit);
const char* datCalcGetSkillName(u16 skillId);
/* Skill name table: one 19-byte name per skill ID. datCalcGetSkillName indexes it with an asserted ID below 0x270; the Camp skill
 * lists and the message manager read it directly. */
extern const char (*gSkillNameTable)[0x13];
/* 6 bytes. One row of the two-persona recipe table at gDatFusionSpellRecipes (the fusion spells, skill IDs 0x110..0x130). */
typedef struct DatCalcRecipeRow
{
    u16 result; // 0x00
    u16 first;  // 0x02
    u16 second; // 0x04
} DatCalcRecipeRow;
extern DatCalcRecipeRow* gDatFusionSpellRecipes; // 007ce3fc. Not const, measured: a const pointee costs btlVoiceInitMixRaidPacket 16 edit words
const DatCalcRecipeRow* datCalcGetFusionSpellRecipe(u16 skillId);
u32 datCalcCanKnockDown(DatUnit* attacker, DatUnit* target, u16 skillId, u16 flags, u16 mode);
u32 datCalcCheckKnockDown(DatUnit* attacker, DatUnit* target, u16 skillId, u16 outcome, u16 hitKind, u32 options);
/* Skill result pipeline of the battle target code (btlTargetCalcActionResults). Retail's caller sets one argument register more than the
 * definitions of datCalcRollHitKind, datCalcCheckKnockDown and datCalcRollStumbleOnMiss read (the extra ones are named `options` / `hitKind`). */
u32 datCalcGetSkillCost(DatUnit* unit, u16 skillId);
u16 datCalcGetSkillCostType(DatUnit* unit, u16 skillId);
u32 datCalcGetSkillUsability(DatUnit* unit, u16 skillId);
u32 datCalcPreviewSkillEffect(u16 skillId, DatUnit* attacker, DatUnit* target, u32 mode, u32* outPhys, u32* outMagic, u32* outSpecial);
u8 datCalcGetWeaponHitCountForKind(DatUnit* unit, u16 effect);
s32 datCalcRollHitOutcome(DatUnit* source, DatUnit* target, u16 skillId, s32 options);
s32 datCalcRollHitKind(DatUnit* source, DatUnit* target, u16 skillId, u16 outcome, u32 options);
u32 datCalcRollStumbleOnMiss(DatUnit* attacker, DatUnit* target, u16 skillId, u16 outcome, u16 hitKind, u32 options);
u32 datCalcRollInflictedBadStatus(u16 skillId, DatUnit* attackerUnit, DatUnit* targetUnit, u16 outcome, u16 hitKind, u32 options);
s16 datCalcRollInstantKillGuard(DatUnit* unit, u16 skillId);
u8 datCalcRollHitCount(DatUnit* unit, u16 skillId, u16 effect);
u32 datCalcRollCureBadStatus(u16 skillId, DatUnit* attacker, DatUnit* target, u16 mode, u16 hitKind, u32 options);
u32 datCalcApplySkillOutsideBattle(u16 skillId, DatUnit* user, DatUnit* target, u32 extra);
u32 datCalcWouldSkillHaveEffect(u16 skillId, DatUnit* user, DatUnit* target, u32 extra);

s32 datCalcIsSkillUsableInCamp(u16 skillId);
s32 datCalcCalcDamage(u16 skillId, DatUnit* source, DatUnit* target, u16 hitCount, u16 outcome, u16 hitKind, s32 options, u8 channel);
void datCalcClearBuffQueue(DatUnit* unit);
s32 datCalcGetElementBit(s16 badStatus);
u32 datCalcIsDiaOrMediaSkill(u16 skillId);
u16 datCalcPickRandomDiaOrMediaSkill(DatUnit* unit);
s32 datCalcAddHp(DatUnit *unit, s32 hpDelta);
s32 datCalcAddSp(DatUnit *unit, s32 spDelta);
u8 datCalcGetWeaponAttackVariant(DatUnit* unit);
u32 datCalcEnemyHasTableFlag(DatUnit* unit);
void datCalcApplyBuffClearQueue(DatUnit* unit);
s8 datCalcFindExpiredBuff(DatUnit* unit);
void datCalcClearAllBuffs(DatUnit* unit);
u8 datCalcGetWeaponHitCount(DatUnit* unit);
u32 datCalcGetEnemyExperience(DatUnit* unit);
u16 datCalcRollEnemySpoils(DatUnit* unit, s32* outFlag);
void datCalcAddBuffLevelsByMask(DatUnit* unit, u32 mask, s8 delta);
s32 datCalcIsFusionSpell(u16 skillId);
u16 datCalcGetAttackSkillId(DatUnit* unit);
void datCalcClearBuff(DatUnit* unit, u32 buffIndex);
u16 datCalcGetSkillCardSkillId(u16 itemId);
u32 datCalcHasBuffStates(DatUnit* unit, u32 flags);

u32 datCalcUnitHasItem(DatUnit* unit, s16 itemId);

const DatCalcRecipeRow* datCalcGetAvailableFusionSpell(void);

u32 datCalcRollEscape(DatUnit* unit);

const char* datCalcGetArcanaName(u8 index);

/* datCalcCalcDamage options; the item path supplies this bit, but not every caller passes item flags. */
#define DAT_DAMAGE_SKIP_MODIFIERS 0x1
#define DAT_DAMAGE_REPEL_KIND_VALUE 500

/* The channel argument of datCalcCalcDamage: 1 computes the HP damage (power / effectKind / hp), 2 the SP damage (spPower / spEffectKind / sp). */
#define DAT_DAMAGE_CHANNEL_HP 0x1
#define DAT_DAMAGE_CHANNEL_SP 0x2

/* datCalcWouldSkillHaveEffect: the result word is 0xffff when the skill would do nothing at all. */
#define DAT_NOEFFECT_HP 0x1 // Provisional name: The callers only test the combined result
#define DAT_NOEFFECT_SP 0x2 // Provisional name: The callers only test the combined result
#define DAT_NOEFFECT_STATUS 0x4 // Provisional name: The callers only test the combined result
#define DAT_NOEFFECT_ALL 0xffff

#endif
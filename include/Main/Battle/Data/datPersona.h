#ifndef DATPERSONA_H
#define DATPERSONA_H

#include "Utils.h"

#include "Main/Battle/Data/datPersonaTypes.h"


// 0x26e bytes (622 bytes): gDatPersonaPartyLearnTable entry (party/scenario persona)
typedef struct DatPersonaPartyLearnTable
{
    u16 pcId;                           // 0x00. Party member (2..10). The experience curve is gDatPartyExpCurves[pcId - 2] (nine curves for pc 2..10: Mitsuru, pc 4, uses curve 2), not the row pcId (datPersonaGetExpForLevel)
    u8 unused02[0x02];                    // 0x02
    DatPersonaLearnEntry skills[0x20];  // 0x04
    u8 statGrowth[98][PERSONA_STAT_MAX]; // 0x84. Stat points gained at each level from 2 to 99
} DatPersonaPartyLearnTable;

typedef char DatPersonaPartyLearnTable_size_must_be_0x26e[sizeof(DatPersonaPartyLearnTable) == 0x26e ? 1 : -1];

/* Shared backing table pointer: one DatPersonaPartyLearnTable row per party / scenario persona (ids 0xc0..0xdf); BrDataPartyLearnTable is the same type. */
extern DatPersonaPartyLearnTable* gDatPersonaPartyLearnTable;

/* Experience needed for levels 2..99 of the party personas: nine curves of 98 entries. */
typedef u32 DatPersonaExpCurve[98];
extern DatPersonaExpCurve* gDatPartyExpCurves;

/* 0x20 bytes: the packed affinity words of one persona kind, one per element (gDatPersonaAffinityRows is indexed by DatPersonaWork.id; datCalcUnpackAffinity unpacks a word). */
typedef struct DatPersonaAffinityRow
{
    u16 elements[0x10];
} DatPersonaAffinityRow;

extern DatPersonaAffinityRow* gDatPersonaAffinityRows;

u8 datPersonaGetLevel(DatPersonaWork* persona);
u8 datPersonaGetLevelByPcId(u16 pcId);
u32 datPersonaGetExp(DatPersonaWork* persona);
u32 datPersonaGetExpForNextLevel(DatPersonaWork* persona);
u32 datPersonaCanLevelUp(DatPersonaWork* persona);
void datPersonaRollLevelUps(DatPersonaWork* persona, DatPersonaLevelUpResult* levelUps);
void datPersonaApplyLevelUps(DatPersonaWork* persona, DatPersonaLevelUpResult* levelUps);
u16* datPersonaGetSkills(DatPersonaWork* persona);
u16* datPersonaGetSkillsByPcId(u16 pcId);
u8 datPersonaGetNaturalStatByPcId(u16 pcId, u16 statId);
u8 datPersonaGetHeroPersonaStatWithEquipment(u16 heroPersonaIdx, u16 statId);
u8 datPersonaGetStatWithEquipmentByPcId(u16 pcId, u16 statId);
u8 datPersonaGetTotalStat(DatPersonaWork* persona, u16 statId);
u16 datPersonaGetEquippedHeroPersonaId(void);
u8 datPersonaGetStatWithEquipment(DatPersonaWork* persona, u16 statId);
u8 datPersonaGetNaturalStat(DatPersonaWork* persona, u16 statId);
s8 datPersonaGetBonusStat(DatPersonaWork* persona, u16 statId);
void datPersonaSetBonusStatByPcId(u16 pcId, u16 statId, u8 amount);
void datPersonaAddToBonusStatByPcId(u16 pcId, u16 statId, s8 amount);
s8 datPersonaGetStat3(DatPersonaWork* persona, u16 statId);
u16 datPersonaAddToNaturalStat(DatPersonaWork* persona, u16 statId, s8 amount);
u16 datPersonaAddToNaturalStatHeroPersona(u16 heroPersonaIdx, u16 statId, s8 amount);
u32 datPersonaSetPcPersona(u16 mode, u16 personaId);

s32 datPersonaHeroPersonaValid(s16 heroPersonaIdx);
DatPersonaWork* datPersonaGetHeroPersona(s16 heroPersonaIdx);
void datPersonaClearHeroPersonas(void);
DatPersonaWork* datPersonaAddHeroPersona(u16 personaId);
void datPersonaEquipHeroPersonaById(u16 personaId);

void datPersonaAddExp(DatPersonaWork* persona, s32 exp);
void datPersonaMoveValidSkillsOnTop(DatPersonaWork* persona);
u8 datPersonaSetSkill(DatPersonaWork* persona, u16 skillId);
u8 datPersonaResetSkill(DatPersonaWork* persona, u16 skillId);
s32 datPersonaFindSkillIdx(DatPersonaWork* persona, u16 skillId);
u32 datPersonaCountValidSkills(DatPersonaWork* persona);
u16 datPersonaCountHeroPersonas(void);
u16 datPersonaGetHeroStockCapacity(void);
s32 datPersonaIsPartyPersona(DatPersonaWork* persona);
s32 datPersonaRemoveHeroPersonaById(u16 personaId);
const char* datPersonaGetFamilyName(s16 pcId);
const char* datPersonaGetGivenName(s16 pcId);
void datSetHeroNameParts(const char* first, const char* second);
const char* datPersonaGetName(u16 personaId);
const char* datPersonaGetFullName(s16 pcId);
const char* datPersonaGetBattleName(s16 pcId);
u8 datPersonaGetArcana(s32 personaId);
s32 datPersonaGetAffinityByPcId(u16 pcId, s32 elementIdx);
s32 datPersonaCopyEvolutionBonusToStats3(DatPersonaWork* persona, DatPersonaWork* source);
void datBuildPersonaDisplayName(void);
void datPersonaInit(DatPersonaWork* persona, u16 personaId);
s16 datPersonaGetEquippedHeroPersonaSlot(void);

void datPersonaSetStockCapacityTier(u32 mode);

u32 datPersonaGetHeartItemState(DatPersonaWork* persona);

s32 datPersonaGetLevelLearnedSkillOrder(u16 personaId, u16 skillId);

#endif
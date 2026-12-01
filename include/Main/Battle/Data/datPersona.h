#ifndef DATPERSONA_H
#define DATPERSONA_H

#include "Utils.h"

#include "Main/Battle/Data/datPersonaTypes.h"


// 0x26e bytes (622 bytes): gDatPersonaPartyLearnTable entry (party/scenario persona)
typedef struct DatPersonaPartyLearnTable
{
    u16 pcId;                           // 0x00. Party member (2..10), also the row of the experience table
    u8 unk_02[0x02];                    // 0x02
    DatPersonaLearnEntry skills[0x20];  // 0x04
    u8 statGrowth[98][PERSONA_STAT_MAX]; // 0x84. Stat points gained at each level from 2 to 99
} DatPersonaPartyLearnTable;

typedef char DatPersonaPartyLearnTable_size_must_be_0x26e[sizeof(DatPersonaPartyLearnTable) == 0x26e ? 1 : -1];

/* Shared backing table pointer; its consumers currently use two equivalent record types. */
extern void* gDatPersonaPartyLearnTable;

/* Experience needed for levels 2..99 of the party personas: nine curves of 98 entries. */
typedef u32 DatPersonaExpCurve[98];
extern DatPersonaExpCurve* gDatPartyExpCurves;

// 0x28 bytes (40 bytes): result buffer filled by func_00175ce0
typedef struct DatPersonaInitBonus
{
    u8 bonusLevel;                          // 0x00
    u8 unk_01[0x21];                        // 0x01
    u8 bonusNaturalStats[PERSONA_STAT_MAX]; // 0x22
    u8 unk_27;                              // 0x27
} DatPersonaInitBonus;

typedef char DatPersonaInitBonus_size_must_be_0x28[sizeof(DatPersonaInitBonus) == 0x28 ? 1 : -1];

/* 0x20 bytes: the skill ids of one persona kind (gDatPersonaSkillRows is indexed by DatPersonaWork.id). */
typedef struct DatPersonaSkillRow
{
    u16 skills[0x10];
} DatPersonaSkillRow;

extern DatPersonaSkillRow* gDatPersonaSkillRows;

u8 datPersonaGetLevel(DatPersonaWork* persona);
u8 datPersonaGetLevelByPcId(u16 pcId);
u32 datPersonaGetNextExp(DatPersonaWork* persona);
u32 datPersona00173340(DatPersonaWork* persona);
u32 datPersonaCanLevelUp(DatPersonaWork* persona);
void func_00175ce0(DatPersonaWork* persona, DatPersonaInitBonus* result);
void func_00176100(DatPersonaWork* persona, DatPersonaInitBonus* result);
u16* datPersonaGetSkills(DatPersonaWork* persona);
u16* datPersonaGetSkillsByPcId(u16 pcId);
u8 datPersonaGetTotalStat(DatPersonaWork* persona, u16 statId);
u8 FUN_00173660(DatPersonaWork* persona, u16 statId);
u8 datPersonaGetNaturalStat(DatPersonaWork* persona, u16 statId);
s8 datPersonaGetBonusStat(DatPersonaWork* persona, u16 statId);
void datPersonaSetBonusStatByPcId(u16 pcId, u16 statId, u8 amount);
void datPersonaAddToBonusStatByPcId(u16 pcId, u16 statId, s8 amount);
s8 datPersonaGetStat3(DatPersonaWork* persona, u16 statId);
u16 datPersonaAddToNaturalStat(DatPersonaWork* persona, u16 statId, s8 amount);
u16 datPersonaAddToNaturalStatHeroPersona(u16 heroPersonaIdx, u16 statId, s8 amount);

s32 datPersonaHeroPersonaValid(s16 heroPersonaIdx);
DatPersonaWork* datPersonaGetHeroPersona(s16 heroPersonaIdx);
void datPersonaClearHeroPersonas(void);
DatPersonaWork* FUN_00174e20(u16 personaId);
void FUN_00175130(u16 personaId);

void datPersonaAddExp(DatPersonaWork* persona, s32 exp);
void datPersonaMoveValidSkillsOnTop(DatPersonaWork* persona);
u8 datPersonaSetSkill(DatPersonaWork* persona, u16 skillId);
u8 datPersonaResetSkill(DatPersonaWork* persona, u16 skillId);
s32 datPersonaFindSkillIdx(DatPersonaWork* persona, u16 skillId);
u32 datPersonaCountValidSkills(DatPersonaWork* persona);
u16 FUN_001756f0(void);
u16 FUN_00175410(void);
s32 FUN_00175ca0(DatPersonaWork* persona);
s32 FUN_00174b40(u16 personaId);
const char* func_00177670(s16 pcId);
const char* func_00177790(s16 pcId);
void datSetHeroNameParts(const char* first, const char* second);
const char* datPersonaGetRow(s32 personaId);
const char* func_001775a0(s16 pcId);
const char* func_001778b0(s16 pcId);
u8 FUN_00173280(s32 personaId);
s32 FUN_00173460(u16 pcId, s32 skillIdx);
s32 FUN_00176d10(DatPersonaWork* persona, DatPersonaWork* source);
void datBuildPersonaDisplayName(void);
void func_00176680(DatPersonaWork* persona, u16 personaId);
s16 FUN_00175360(void);

void func_001754a0(u32 mode);

u32 FUN_00176600(DatPersonaWork* persona);

#endif
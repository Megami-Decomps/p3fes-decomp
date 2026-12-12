#ifndef BR_DATA_H
#define BR_DATA_H

#include "Utils.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersona.h"

// 0x26e bytes (622 bytes): the same record as DatPersonaPartyLearnTable (gDatPersonaPartyLearnTable's rows)
typedef DatPersonaPartyLearnTable BrDataPartyLearnTable;

// 10 bytes. One party member's equipment IDs at a given level.
typedef struct BrDataEquipmentPreset
{
    u8 level;    // 0x00
    u8 pad_0001;   // 0x01
    u16 equipmentIds[4]; // 0x02: weapon, armor, boots, accessory
} BrDataEquipmentPreset;

typedef char BrDataEquipmentPreset_size_must_be_0x0a[sizeof(BrDataEquipmentPreset) == 0x0a ? 1 : -1];

// 4 bytes
typedef struct BrDataArcanaRangeEntry
{
    u8 minVal; // 0x00
    u8 maxVal; // 0x01
    u16 data;  // 0x02
} BrDataArcanaRangeEntry;

typedef char BrDataArcanaRangeEntry_size_must_be_4[sizeof(BrDataArcanaRangeEntry) == 4 ? 1 : -1];

void brDataFindEquipmentPresetRange(const BrDataEquipmentPreset* entries, s32 lowerBound, s32 range,
                   s32* firstIndex, s32* indexCount);
void brDataFindLearnRange(DatPersonaLearnEntry* entries, s32 capacity, s32 lowerBound,
                   s32 range, s32* firstIndex, s32* indexCount);

extern const BrDataEquipmentPreset* sYukariEquipmentPresets;
extern const BrDataEquipmentPreset* sAigisEquipmentPresets;
extern const BrDataEquipmentPreset* sMitsuruEquipmentPresets;
extern const BrDataEquipmentPreset* sJunpeiEquipmentPresets;
extern const BrDataEquipmentPreset* sAkihikoEquipmentPresets;
extern const BrDataEquipmentPreset* sKenEquipmentPresets;
extern const BrDataEquipmentPreset* sShinjiroOrMetisEquipmentPresets;
extern const BrDataEquipmentPreset* sKoromaruEquipmentPresets;

u16 brDataChooseShiftPersona(s16 personaId);
void brDataGetUpcomingSkills(DatPersonaWork* persona, u16* output, s32* outputCount);
u32 brDataGetNextSkillLevel(DatPersonaWork* persona);
u32 brDataApplyFieldAutoAttack(DatUnit* unit, DatUnit* target);
void brDataGiveHeroPersonaStartExp(void);
s32 brDataAdjustExperience(s32 start, s32 end, s32 amount, s32 category, s32 scaleMode);
s32 brDataAdjustPersonaExperience(s32 personaLevel, s32 enemyLevel, s32 amount, u16 growthSkill, s32 category, s32 scaleMode);
s32 brDataCountGiftItemPool(u16 id);
BrDataArcanaRangeEntry* brDataGetGiftItemPoolEntry(u16 id, s32 index);

u32 brDataHasUpcomingSkill(DatPersonaWork* persona);

#endif

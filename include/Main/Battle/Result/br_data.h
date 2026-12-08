#ifndef BR_DATA_H
#define BR_DATA_H

#include "Utils.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "Main/Battle/Data/datCalc.h"

// 0x26e bytes (622 bytes)
typedef struct BrDataPartyLearnTable
{
    u8 unk_00[0x04];                    // 0x00
    DatPersonaLearnEntry skills[0x20]; // 0x04
    u8 unk_84[0x1ea];                   // 0x84
} BrDataPartyLearnTable;

typedef char BrDataPartyLearnTable_size_must_be_0x26e[sizeof(BrDataPartyLearnTable) == 0x26e ? 1 : -1];

// 10 bytes. One party member's equipment IDs at a given level.
typedef struct BrDataEquipmentPreset
{
    u8 level;    // 0x00
    u8 unk_01;   // 0x01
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

void func_001fb3f0(const BrDataEquipmentPreset* entries, s32 lowerBound, s32 range,
                   s32* firstIndex, s32* indexCount);
void func_001fb4b0(DatPersonaLearnEntry* entries, s32 capacity, s32 lowerBound,
                   s32 range, s32* firstIndex, s32* indexCount);

extern const BrDataEquipmentPreset* sYukariEquipmentPresets;
extern const BrDataEquipmentPreset* sAigisEquipmentPresets;
extern const BrDataEquipmentPreset* sMitsuruEquipmentPresets;
extern const BrDataEquipmentPreset* sJunpeiEquipmentPresets;
extern const BrDataEquipmentPreset* sAkihikoEquipmentPresets;
extern const BrDataEquipmentPreset* sKenEquipmentPresets;
extern const BrDataEquipmentPreset* sShinjiroOrMetisEquipmentPresets;
extern const BrDataEquipmentPreset* sKoromaruEquipmentPresets;

u16 func_001fb560(s16 personaId);
void func_001fb1f0(DatPersonaWork* persona, u16* output, s32* outputCount);
u32 func_001fc3c0(DatPersonaWork* persona);
u32 func_001fc590(DatUnit* unit, DatUnit* target);
void func_001fc1f0(void);
s32 brDataAdjustExperience(s32 start, s32 end, s32 amount, s32 category, s32 scaleMode);
s32 func_001fbfa0(s32 personaLevel, s32 enemyLevel, s32 amount, u16 growthSkill, s32 category, s32 scaleMode);
s32 func_001fbca0(u16 id);
BrDataArcanaRangeEntry* func_001fbd50(u16 id, s32 index);

u32 func_001fc230(DatPersonaWork* persona);

#endif

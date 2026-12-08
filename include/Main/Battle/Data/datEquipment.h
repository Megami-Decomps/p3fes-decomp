#ifndef DAT_EQUIPMENT_H
#define DAT_EQUIPMENT_H

#include "type.h"

// 20 bytes
typedef struct DatEquipment
{
    u16 id;          // 0x00
    u16 unk_02;      // 0x02
    u32 type;        // 0x04
    u8 rank;         // 0x08. Quality band of the rolled instance (datRollStatPercent scales the stats by it)
    u8 effect;       // 0x09
    u16 attack;      // 0x0a. Weapons
    u16 accuracy;    // 0x0c. Weapons
    u16 defense;     // 0x0e. Armor
    u16 evasion;     // 0x10. Footwear
    u8 unk_12[2];    // 0x12
} DatEquipment;

u32 func_00182c50(s16 id, DatEquipment* out);
u32 func_001830c0(const DatEquipment* record);
u32 func_001831e0(s16 pcId, s16 slot, const DatEquipment* record);

#endif

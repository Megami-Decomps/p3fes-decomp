#ifndef GAMEIDS_EQUIPTYPES_H
#define GAMEIDS_EQUIPTYPES_H

/* Equipment slot types (datGetEquipmentIdx's `equipmentType`) and weapon classes (datCalcGetHeldWeaponType). Moved out of g_data.h. */
typedef enum
{
    EQUIPMENT_TYPE_WEAPON,
    EQUIPMENT_TYPE_ARMOR,
    EQUIPMENT_TYPE_BOOTS,
    EQUIPMENT_TYPE_ACCESSORY
} EquimentTypes;


typedef enum
{
    WEAPON_TYPE_1H_SWORD,
    WEAPON_TYPE_2H_SWORD,
    WEAPON_TYPE_AXE,
    WEAPON_TYPE_FIST,
    WEAPON_TYPE_SPEAR,
    WEAPON_TYPE_KNIFE,
    WEAPON_TYPE_BOW,
    WEAPON_TYPE_GUN
} WeaponTypes;

#endif

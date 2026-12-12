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

/* DatCalcWeapon.category: one bit per weapon class; the same bit << 8 is the fused copy (retail help text: A basic fused katana / rapier / club / spear / longbow / rifle / kunai). Not the WeaponTypes order. Class names follow datCalcGetHeldWeaponType (0x1 -> WEAPON_TYPE_2H_SWORD ...). */
#define WEAPON_CATEGORY_2H_SWORD 0x1
#define WEAPON_CATEGORY_1H_SWORD 0x2
#define WEAPON_CATEGORY_BOW 0x4
#define WEAPON_CATEGORY_SPEAR 0x8
#define WEAPON_CATEGORY_AXE 0x10
#define WEAPON_CATEGORY_FIST 0x20
#define WEAPON_CATEGORY_GUN 0x40
#define WEAPON_CATEGORY_KNIFE 0x80
#define WEAPON_CATEGORY_FUSED_2H_SWORD 0x100
#define WEAPON_CATEGORY_FUSED_1H_SWORD 0x200
#define WEAPON_CATEGORY_FUSED_BOW 0x400
#define WEAPON_CATEGORY_FUSED_SPEAR 0x800
#define WEAPON_CATEGORY_FUSED_AXE 0x1000
#define WEAPON_CATEGORY_FUSED_FIST 0x2000
#define WEAPON_CATEGORY_FUSED_GUN 0x4000
#define WEAPON_CATEGORY_FUSED_KNIFE 0x8000

/* Item-table classes above the normal and fused weapon bits. */
typedef enum ItemClassMask
{
    ITEM_CLASS_ARMOR       = 0x10000,
    ITEM_CLASS_FOOTWEAR    = 0x20000,
    ITEM_CLASS_ACCESSORY   = 0x40000,
    ITEM_CLASS_NORMAL_ITEM = 0x80000,
    ITEM_CLASS_KEY_ITEM    = 0x100000
} ItemClassMask;

typedef enum WeaponClassMask
{
    WEAPON_CATEGORY_FUSED_MASK = 0xff00
} WeaponClassMask;

#endif

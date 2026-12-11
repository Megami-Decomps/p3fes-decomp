#ifndef PCID_H
#define PCID_H

#define IS_HERO(pcId) ((pcId) == PC_HERO)

typedef enum
{
    PC_NONE,
    PC_HERO,
    PC_YUKARI,
    PC_AIGIS,
    PC_MITSURU,
    PC_JUNPEI,
    PC_FUUKA,
    PC_AKIHIKO,
    PC_KEN,
    PC_SHINJIRO_OR_METIS, // Shinjiro if playing The Journey, Metis if The Answer
    PC_KOROMARU,
    PC_MAX
} PcId;

/* pcId argument of the equipment and item-count accessors (datGetEquipment*, datSetEquipment*, datCountEquipments, datGetItemCount / datSetItemCount): -1 is the shared stock, a PcId the member's
 * equipped pieces, and BASE + PcId the member's alternate (collected) records: pcId >= 0x100 selects gPcs[pcId - 0x100].altEquipments and its equipPairs. The nine sets are named; expression sites
 * (pcId + 0x100 in y_misc.c, _h_camp_fr_status.c) write PC_ALT_EQUIPMENT_BASE + pcId. */
typedef enum PcAltEquipmentId
{
    PC_ALT_EQUIPMENT_BASE = 0x100,
    PC_ALT_EQUIPMENT_YUKARI = 0x102, /* BASE + PC_YUKARI; each of the nine is BASE + the PcId of its name */
    PC_ALT_EQUIPMENT_AIGIS = 0x103,
    PC_ALT_EQUIPMENT_MITSURU = 0x104,
    PC_ALT_EQUIPMENT_JUNPEI = 0x105,
    PC_ALT_EQUIPMENT_FUUKA = 0x106,
    PC_ALT_EQUIPMENT_AKIHIKO = 0x107,
    PC_ALT_EQUIPMENT_KEN = 0x108,
    PC_ALT_EQUIPMENT_SHINJIRO_OR_METIS = 0x109,
    PC_ALT_EQUIPMENT_KOROMARU = 0x10a
} PcAltEquipmentId;

#endif
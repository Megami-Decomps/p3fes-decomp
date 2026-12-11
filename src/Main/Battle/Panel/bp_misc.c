#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "g_flags.h"
#include "Battle/btlUnit.h"
#include "Battle/battle.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Panel/bp_misc.h"




/* Find a battle unit by its unit id.
 * Searches the four unit lists of gBtl for the unit whose flags3 & 8 is set and id equals the argument (assert file
 * bp_misc.c). */
// FUN_001FF430
BtlUnit* bpMiscFindUnitById(u32 id)
{
    s32 i;
    Battle* base;
    BtlUnit* node;
    BtlUnitList* list;

    base = gBtl;
    K_ASSERT(base != NULL, 0x2f);
    for (i = 0; i < 4; i++)
    {
        list = &base->unitLists[i];
        node = list->head;
        while (node != NULL)
        {
            if ((~node->flags3 & 8) == 0 && node->id == id)
            {
                return node;
            }
            node = node->next;
        }
    }
    K_ASSERT(0, 0x3d);
    return NULL;
}


// FUN_001ff500
BtlUnit* bpMiscFindPartyUnitByCharId(u32 id)
{
    Battle* base;
    BtlUnit* node;

    base = gBtl;
    K_ASSERT(gBtl != NULL, 0x47);
    node = base->unitLists[UNIT_GENUS_PC].head;
    while (node != NULL) {
        if ((~node->flags3 & 8) == 0 && node->charId == id) {
            return node;
        }
        node = node->next;
    }
    K_ASSERT(0, 0x52);
    return NULL;
}

// FUN_001ff5b0
int bpMiscCountPartyUnits(void)
{
    Battle* base;
    int count;
    BtlUnit* node;

    base = gBtl;
    K_ASSERT(gBtl != NULL, 0x5d);
    count = 0;
    for (node = base->unitLists[UNIT_GENUS_PC].head; node != NULL; node = node->next) {
        if ((~node->flags3 & 8) == 0) {
            count++;
        }
    }
    return count;
}

/* Character id of the party member at a display index (the list is read from its tail).
 * Counts the party units, then returns charId of the unit at position (count - 1 - index) from the list head (the
 * list is walked with a descending counter), K_ASSERT(0) otherwise. */
// Provisional name: reads units of the PC list whose flags3 bit 8 is set from the tail (flags3 bit 8 unnamed: 'party unit' is the list's name); returns BtlUnit.charId
// FUN_001FF630
u32 bpMiscGetPartyUnitCharId(u32 index)
{
    Battle* base;
    Battle* scan;
    BtlUnit* node;
    s32 count;

    base = gBtl;
    K_ASSERT(base != NULL, 0x88);
    scan = gBtl;
    K_ASSERT(scan != NULL, 0x5d);
    count = 0;
    node = scan->unitLists[UNIT_GENUS_PC].head;
    while (node != NULL)
    {
        if ((~node->flags3 & 8) == 0)
        {
            count++;
        }
        node = node->next;
    }
    count--;
    node = base->unitLists[UNIT_GENUS_PC].head;
    while (node != NULL)
    {
        if ((~node->flags3 & 8) == 0)
        {
            if (count == index)
            {
                return node->charId;
            }
            count--;
        }
        node = node->next;
    }
    K_ASSERT(0, 0x99);
    return 0;
}


// W112BpRoot reconstruction: retail request-mask logging and state-transition paths recovered.


/* Which support character is in the battle: 0 Mitsuru, 1 Fuuka, 2 none.
 * 2 when flag 0x1317 is set; else 0 when flag 0x141 (asserting 0x140 clear), 1 when 0x140, otherwise 2. */
// FUN_001ff740
u32 bpMiscGetSupportKind(void)
{
    u32 mode;
    int flag;

    flag = datGetFlag(FLG_NAVI_DISABLED);
    if (flag != 0) {
        mode = 2;
    } else {
        flag = datGetFlag(FLG_NAVI_MITSURU);
        if (flag != 0) {
            flag = datGetFlag(FLG_NAVI_FUUKA);
            K_ASSERT(flag == 0, 0xe1);
            mode = 0;
        } else {
            flag = datGetFlag(FLG_NAVI_FUUKA);
            if (flag != 0) {
                mode = 1;
            } else {
                mode = 2;
            }
        }
    }
    return mode;
}

// Provisional name: compares datUnit->id (not BtlUnit.charId, which its sibling returns) with the argument among flags3-bit-8 units of the PC list
// FUN_001ff7f0
u32 bpMiscHasPartyMember(u32 id)
{
    Battle* base;
    BtlUnit* node;

    base = gBtl;
    K_ASSERT(gBtl != NULL, 0xf1);
    node = base->unitLists[UNIT_GENUS_PC].head;
    while (node != NULL) {
        if ((~node->flags3 & 8) == 0 && node->datUnit->id == id) {
            return 1;
        }
        node = node->next;
    }
    return 0;
}

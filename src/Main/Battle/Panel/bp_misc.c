#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "g_flags.h"
#include "Battle/btlUnit.h"
#include "Battle/battle.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Panel/bp_misc.h"




// FUN_001FF430
BtlUnit* func_001ff430(u32 id)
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
BtlUnit* bpMisc001ff500(u32 id)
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
int bpMisc001ff5b0(void)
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

// FUN_001FF630
u32 FUN_001FF630(u32 index)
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


// FUN_001ff740
u32 bpMisc001ff740(void)
{
    u32 mode;
    int flag;

    flag = datGetFlag(0x1317);
    if (flag != 0) {
        mode = 2;
    } else {
        flag = datGetFlag(0x141);
        if (flag != 0) {
            flag = datGetFlag(0x140);
            K_ASSERT(flag == 0, 0xe1);
            mode = 0;
        } else {
            flag = datGetFlag(0x140);
            if (flag != 0) {
                mode = 1;
            } else {
                mode = 2;
            }
        }
    }
    return mode;
}

// FUN_001ff7f0
u32 bpMisc001ff7f0(u32 id)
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

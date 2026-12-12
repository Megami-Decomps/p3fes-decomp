#include "Main/g_data.h"
#include "include_asm.h"
#include "Battle/battle.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "Main/Battle/Data/datCalc.h"
#include "GameIds/skillIds.h"
#include "Main/Battle/Data/datUnit.h"


// FUN_002ff340
DatUnitPc* datUnitCreatePc(u16 pcId)
{
    DatUnitPc* pc;

    pc = RwMalloc(sizeof(DatUnitPc), rwMEMHINTDUR_GLOBAL);
    memset(pc, 0, sizeof(DatUnitPc));

    pc->base.genus = UNIT_GENUS_PC;
    pc->base.count = 1;
    pc->base.unit = datGetUnit(pcId);

    datUnitInit(pc->base.unit, UNIT_GENUS_PC, pcId);

    return pc;
}

/* measured: datUnitCreateEc nd 12 -> 0 with loop invariants and lifetimes enabled. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_002ff3e0
DatUnitEc* datUnitCreateEc(u16 encountId)
{
    u16 slot;
    u16 count;
    DatUnitEc* ec;
    u16 unitIndex;

    count = 0;
    slot = 0;
    for (; slot < 5U; slot++)
    {
        if (gEncountTbl[encountId].enmIds[slot] != 0)
        {
            count++;
        }
    }

    ec = RwMalloc(sizeof(DatUnitEc), rwMEMHINTDUR_GLOBAL);
    memset(ec, 0, sizeof(DatUnitEc));

    ec->base.genus = UNIT_GENUS_EC;
    ec->base.count = count;
    ec->encountId = encountId;
    ec->base.unit = ec->units;

    /* The populated count is saved; now count the slots scanned while filling units. */
    unitIndex = 0;
    for (count = 0; count < 5U; count++)
    {
        if (gEncountTbl[encountId].enmIds[count] != 0)
        {
            datUnitInit(&ec->base.unit[unitIndex], UNIT_GENUS_EC, gEncountTbl[encountId].enmIds[count]);

            unitIndex++;
        }
    }

    return ec;
}
#pragma pop

/* Adds an enemy to an enemy-encounter unit group: initialises the first of the six slots whose id is 0 as
 * UNIT_GENUS_EC unit of the id and counts it; asserts the group is an EC group, has room, and that a slot was found. */
// FUN_002ff540
DatUnit* datUnitEcAddEnemy(DatUnitEc* ec, u16 id)
{
    u16 i;
    DatUnit* curr;

    K_ASSERT(ec->base.genus == UNIT_GENUS_EC, 100);
    K_ASSERT(ec->base.count < 6, 101);

    for (i = 0; i < 6; i++)
    {
        curr = &ec->base.unit[i];

        if (curr->id == 0)
        {
            datUnitInit(curr, UNIT_GENUS_EC, id);
            ec->base.count++;

            break;
        }
    }

    K_ASSERT(i < 6, 117);

    return curr;
}

// FUN_002ff660
void datUnitEcRemoveEnemy(DatUnitEc* ec, DatUnit* unit)
{
    u16 i;
    DatUnit* curr;

    K_ASSERT(ec->base.genus == UNIT_GENUS_EC, 134);
    K_ASSERT(ec->base.count <= 6, 135);

    for (i = 0; i < 6; i++)
    {
        curr = &ec->base.unit[i];

        if (unit == curr)
        {
            curr->id = 0;
            ec->base.count--;

            break;
        }
    }

    K_ASSERT(i < 6, 147);
}

// FUN_002ff760
void datUnitDestroyGenus(DatUnitGenusBase* genusBase)
{
    RwFree(genusBase);
}

/* True when every unit of a genus is defeated (enemy side of an encounter).
 * For the enemy genus (UNIT_GENUS_EC) returns 0 as soon as one of the 6 units has an id and is alive (datCalcIsDead),
 * then the genus-specific rest. */
// FUN_002ff790
u32 datUnitIsGenusDefeated(DatUnitGenusBase* genusBase)
{
    u16 i;

    if (genusBase->genus == UNIT_GENUS_EC)
    {
        for (i = 0; i < 6; i++)
        {
            DatUnit* unit = genusBase->unit;
            unit += i;

            if (unit->id != 0 && datCalcIsDead(unit, 0) == 0)
            {
                return 0;
            }
        }
    }
    else
    {
        K_ASSERT(genusBase->count == 1, 0xb9);

        if (datCalcIsDead(genusBase->unit, 0) == 0)
        {
            return 0;
        }
    }

    return 1;
}


/* Removing this loses FUN_002ff890 (MATCH nd0 -> MISMATCH nd56) - measured W161. */
#pragma opt_loop_invariants on
/* Initialises a DatUnit for a genus: party units just clear the enemy flags, enemy units copy level, HP and SP from
 * gBtlEnemyDataTable[id] and take their flag bits from its flags and (the counter flag) its skills. */
// FUN_002ff890
u32 datUnitInit(DatUnit* unit, u8 genus, u16 id)
{
    u32 i;
    u32 j;

    switch (genus)
    {
    case UNIT_GENUS_PC:
        if (id >= 0xB) K_Assert(__FILE__, 0xd3);
        unit->flags &= ~UNIT_FLAG_ENEMY;
        unit->flags &= ~UNIT_FLAG_NO_KNOCKDOWN;
        unit->flags &= ~UNIT_FLAG_NO_STUMBLE;
        break;
    case UNIT_GENUS_EC:
        if (id >= 0x150) K_Assert(__FILE__, 0xd9);
        unit->flags = UNIT_FLAG_ENEMY;
        unit->level = gBtlEnemyDataTable[id].level;
        unit->hp = gBtlEnemyDataTable[id].hp;
        unit->sp = gBtlEnemyDataTable[id].sp;
        unit->bad = 0;
        if (gBtlEnemyDataTable[id].flags & BTL_ENEMY_FLAG_NO_KNOCKDOWN) unit->flags |= UNIT_FLAG_NO_KNOCKDOWN;
        if (gBtlEnemyDataTable[id].flags & BTL_ENEMY_FLAG_NO_STUMBLE) unit->flags |= UNIT_FLAG_NO_STUMBLE;
        if (gBtlEnemyDataTable[id].flags & BTL_ENEMY_FLAG_ALWAYS_HIT) unit->flags |= UNIT_FLAG_ALWAYS_HIT;
        if (gBtlEnemyDataTable[id].flags & BTL_ENEMY_FLAG_NO_CRITICAL) unit->flags |= UNIT_FLAG_NO_CRITICAL;
        for (i = 0; i < 8; i++)
        {
            u16 skill = gBtlEnemyDataTable[id].skills[i];
            switch (skill)
            {
            case SKILL_COUNTER:
            case SKILL_COUNTERSTRIKE:
            case SKILL_HIGH_COUNTER:
                unit->flags |= UNIT_FLAG_HAS_COUNTER;
                break;
            }
        }
        break;
    default:
        K_Assert(__FILE__, 0xfd);
        break;
    }
    for (j = 0; j < 0x15; j++) datCalcClearBuff(unit, (u8)j);
    unit->id = id;
    unit->id2 = id;
    unit->flags |= UNIT_FLAG_ACTIVE;
    return true;
}
#pragma opt_loop_invariants reset

/* Update party members' fatigue and condition after a field encounter step.
 * For the PC genus changes the party member's fatigue counter and physical condition (datGetFatigueCounter,
 * datSetPhysicalCondition). */
// FUN_002ffb00
u16 datUnitUpdatePcFatigue(DatUnitGenusBase* genusBase)
{
    u16 pcId;
    s32 condition;

    if (genusBase->genus == UNIT_GENUS_PC)
    {
        pcId = genusBase->unit->id;
        datAddFatigueCounter(pcId, -1);

        if (datGetFatigueCounter(pcId) == 0)
        {
            condition = datGetPhysicalCondition(pcId);
            switch (condition) {
            case PHYSICAL_CONDITION_NORMAL:
            case PHYSICAL_CONDITION_GOOD:
            case PHYSICAL_CONDITION_GREAT:
                datSetPhysicalCondition(pcId, PHYSICAL_CONDITION_TIRED);
                break;
            }
        }
        return datGetPhysicalCondition(pcId);
    }
    return 0;
}

#include "Battle/battle.h"
#include "include_asm.h"
#include "Battle/btlAction.h"
#include "Battle/btlUnit.h"
#include "temporary.h"
#include "Main/Battle/Data/datCalc.h"
extern u8 gBtlOrderPartyLotWeights[8];
extern u32 datCalcGetTotalStat(DatUnit* unit, u32 statId);

/* Removes `action` from the first arrSize entries of the list, shifts the following entries down and NULL-fills the
 * tail; returns 1 when it was found. */
// FUN_0029a250
static u32 btlOrderRemoveAction(BtlAction** actions, u32 arrSize, BtlAction* action)
{
    BtlAction* curr;
    s32 i;

    for (i = 0; i < arrSize; i++)
    {
        curr = *actions;
        if (curr != action)
        {
            actions++;
        }
        else
        {
            break;
        }
    }

    if (i == arrSize)
    {
        return false;
    }

    for (; i < arrSize - 1; i++)
    {
        *actions = *(actions + 1);
        actions++;
    }

    *actions = NULL;

    return true;
}

/* Appends `action` to the first free slot of order.actions; returns 0 when the list is full. */
// FUN_0029a2c0
u32 btlOrderAddAction(BtlAction* action)
{
    BtlAction** actions;
    BtlAction* curr;
    u32 i;

    actions = gBtl->order.actions;
    for (i = 0; i < BTL_MAXACTIONS; i++)
    {
        curr = *actions;
        if (curr != NULL)
        {
            actions++;
        }
        else
        {
            break;
        }
    }

    if (i == BTL_MAXACTIONS)
    {
        return false;
    }

    *actions = action;

    return true;
}
// FUN_0029a320
u32 btlOrderRemoveActionAll(BtlAction* action)
{
    BtlAction** actions;
    u32 removed;

    actions = gBtl->order.actions;
    removed = 0;
    while (btlOrderRemoveAction(actions, BTL_MAXACTIONS, action) == 1)
    {
        removed = 1;
    }
    return removed;
}

/* Appends `action` to the first free slot of order.actions2 (the queued interrupt actions); returns 0 when full. */
// FUN_0029a380
u32 btlOrderAppendAction2(BtlAction* action)
{
    BtlAction** actions;
    u32 i;

    actions = gBtl->order.actions2;
    i = 0;
    while (i < BTL_MAXACTIONS)
    {
        if (*actions == NULL)
        {
            break;
        }
        actions++;
        i++;
    }

    if (i == BTL_MAXACTIONS)
    {
        return 0;
    }

    *actions = action;
    return 1;
}
// Provisional name: runev2 bt2-mono: 6 calls in Monorail fights with oneMoreCount 0 / rageTurnsLeft 0, gBtl->flags bit 0x08 SET, action flags 0x411 / 0x401 / 0x1401 / 0x3401 (INTERRUPT clear): all returned 0 (the action walks home); none of the three skip reasons held
// FUN_0029a3e0
u32 btlOrderActionSkipsStartHome(BtlAction* action)
{
    if (action->oneMoreCount != 0 || action->rageTurnsLeft != 0)
    {
        return 1;
    }

    if ((gBtl->flags & BTL_FLAG_UNK08) == 0)
    {
        return 1;
    }

    if ((action->flags & BTLACTION_FLAG_INTERRUPT) == 0 &&
        gBtl->order.actions2[BTLORDER_CURRENT] != NULL &&
        gBtl->order.actions2[BTLORDER_CURRENT] == action)
    {
        return 1;
    }

    return gBtl->order.actions[1] == action;
}

/* Moves `action` to slot 0 of order.actions (everything before it shifts up one); returns 0 when it is not in the
 * list. */
// FUN_0029a470
u32 btlOrderMoveActionToFront(BtlAction* action)
{
    BtlAction** actions;
    u32 i;

    actions = gBtl->order.actions;
    i = 0;
    while (i < BTL_MAXACTIONS)
    {
        if (*actions == action)
        {
            break;
        }
        actions++;
        i++;
    }

    if (i == BTL_MAXACTIONS)
    {
        return 0;
    }

    while ((s32)i > 0)
    {
        *actions = *(actions - 1);
        actions--;
        i--;
    }
    *actions = action;

    return 1;
}

/* Moves an action to the last occupied slot of order.actions (finds it, shifts every later non-NULL entry down by
 * one, stores it behind them); returns 0 when it is not in the list. Sibling of btlOrderMoveActionToFront. */
// FUN_0029a4f0
u32 btlOrderMoveActionToBack(BtlAction* action)
{
    BtlAction** actions;
    u32 i;

    actions = gBtl->order.actions;
    i = 0;
    while (i < BTL_MAXACTIONS)
    {
        if (*actions == action)
        {
            break;
        }
        actions++;
        i++;
    }

    if (i == BTL_MAXACTIONS)
    {
        return 0;
    }

    while (i < BTL_MAXACTIONS - 1)
    {
        if (actions[1] == NULL)
        {
            break;
        }
        *actions = *(actions + 1);
        actions++;
        i++;
    }
    *actions = action;

    return 1;
}

/* Bubble-sorts the order by the agility stat (datCalcGetTotalStat(.., 3)) of each action's unit, highest first. */
// FUN_0029a570
void btlOrderSortByAgility(void)
{
    u32 count;
    BtlAction** scan;
    BtlAction** actions;
    u32 i;
    u32 swapped;

    scan = gBtl->order.actions;
    count = 0;
    while (count < BTL_MAXACTIONS)
    {
        if (*scan == NULL)
        {
            break;
        }
        scan++;
        count++;
    }

    do
    {
        swapped = 0;
        actions = gBtl->order.actions;
        i = 0;
        while (i < count - 1)
        {
            BtlAction* first;
            BtlAction* second;
            u16 firstValue;
            u16 secondValue;

            first = *actions;
            second = actions[1];
            if (first != NULL && second != NULL)
            {
                firstValue = (u8)datCalcGetTotalStat(first->unit->datUnit, 3);
                secondValue = (u8)datCalcGetTotalStat(second->unit->datUnit, 3);
                if (firstValue < secondValue)
                {
                    *actions = second;
                    actions[1] = first;
                    swapped = 1;
                }
            }
            i++;
            actions++;
        }
    } while (swapped != 0);
}

/* measured: btlOrderMoveGenusFirst is 32 edits against retail without opt_loop_invariants on and 23 without opt_lifetimes on, 0
 * with both. The list cursor and the counter serve both loops: opt_lifetimes gives their second live range a register
 * of its own, numbered after the hoisted `(u16)genus` (retail: counter $t1, cursor $t2, genus $t3, flag $t4), which
 * a second pair of locals cannot reproduce (5 edits at best: declared locals are all numbered before the hoisted
 * value). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0029a690
/* Bubbles the action order so that actions of units of the given genus come before a neighbour of another genus
 * (one adjacent exchange per pair and pass, until a pass exchanges nothing). */
void btlOrderMoveGenusFirst(u16 genus)
{
    u32 count;
    BtlAction** actions;
    u32 i;
    u32 swapped;

    actions = gBtl->order.actions;
    i = 0;
    while (i < BTL_MAXACTIONS)
    {
        if (*actions == NULL)
        {
            break;
        }
        actions++;
        i++;
    }
    count = i;
    do
    {
        swapped = 0;
        actions = gBtl->order.actions;
        i = 0;
        while (i < count - 1)
        {
            BtlAction* first;
            BtlAction* second;
            u8 firstGenus;
            u8 secondGenus;

            first = *actions;
            second = actions[1];
            if (first != NULL && second != NULL)
            {
                firstGenus = first->unit->genus;
                secondGenus = second->unit->genus;
                if (firstGenus != secondGenus && firstGenus != genus)
                {
                    *actions = second;
                    actions[1] = first;
                    swapped = 1;
                }
            }
            i++;
            actions++;
        }
    } while (swapped != 0);
}
#pragma pop
/* An action waiting to be drawn into the turn order, with its lot weight (0 once drawn). */
typedef struct BtlOrderDraw
{
    BtlAction* action;
    u8 weight;
} BtlOrderDraw;

/* The chance (in percent) that the next slot of the merged turn order goes to the party: even after the opening
 * slot, then 80 and 20 in turn. Two helpers because retail narrows the alternating value to 16 bits on its own
 * (`andi $v0,$v0,0xffff` at 0x0029aa94) before the opening 50 joins it and the result is narrowed again on
 * assignment (0x0029aa98). */
static inline u16 btlOrderAlternateChance(u16 turn)
{
    return ((turn & 1) != 0) ? 0x50 : 0x14;
}

static inline u16 btlOrderPlayerChance(u16 turn)
{
    return (turn == 0) ? 0x32 : btlOrderAlternateChance(turn);
}

/* measured: btlOrderRebuild is 115 edits against retail without opt_lifetimes on and 141 without opt_loop_invariants on, 0
 * with both. One `i` counts all five loops and the two `...Ordered` cursors are reused by the merge: opt_lifetimes
 * gives each of their live ranges its own register, as retail has it (i: $a2, $s5, $s3, $s3, $a0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0029a750
/* Rebuilds the turn order: sorts the list (btlOrderSortByAgility), splits the waiting actions into party and enemy lots
 * (party weights from the table, enemies 10 each), draws each side into a random order by weight and merges the two
 * orders slot by slot behind the action in progress. */
void btlOrderRebuild(void)
{
    BtlAction** actions;
    BtlUnit* unit;
    u16 playerCount;
    u16 enemyCount;
    u16 actionCount;
    u16 i;
    u16 j;
    u16 playerOrdered;
    u16 enemyOrdered;
    u16 playerWeightTotal;
    u16 enemyWeightTotal;
    BtlOrderDraw playerActions[BTL_MAXACTIONS];
    BtlOrderDraw enemyActions[BTL_MAXACTIONS];
    BtlAction* orderedPlayers[BTL_MAXACTIONS];
    BtlAction* orderedEnemies[BTL_MAXACTIONS];
    BtlAction* action;
    u16 outputCount;

    btlOrderSortByAgility();
    actions = gBtl->order.actions;
    playerCount = 0;
    enemyCount = 0;
    playerWeightTotal = 0;
    enemyWeightTotal = 0;
    actionCount = 0;
    i = 0;
    while (i < BTL_MAXACTIONS)
    {
        action = actions[i];
        if (action == NULL)
        {
            break;
        }
        if (gBtl->actionList.head != action)
        {
            unit = action->unit;
            switch (unit->genus)
            {
            case UNIT_GENUS_PC:
                playerActions[playerCount].action = action;
                playerActions[playerCount].weight = gBtlOrderPartyLotWeights[playerCount];
                playerWeightTotal += playerActions[playerCount].weight;
                playerCount++;
                break;
            case UNIT_GENUS_EC:
                enemyActions[enemyCount].action = action;
                enemyActions[enemyCount].weight = 10;
                enemyWeightTotal += enemyActions[enemyCount].weight;
                enemyCount++;
                break;
            }
            actionCount++;
        }
        i++;
    }

    playerOrdered = 0;
    for (i = 0; i < playerCount; i++)
    {
        u16 randomValue;

        randomValue = datCalcRand(playerWeightTotal);
        for (j = 0; j < playerCount; j++)
        {
            u8 weight;

            weight = playerActions[j].weight;
            if (weight > 0 && randomValue < weight)
            {
                playerWeightTotal -= weight;
                orderedPlayers[playerOrdered] = playerActions[j].action;
                playerActions[j].weight = 0;
                playerOrdered++;
                break;
            }
            randomValue -= weight;
        }
    }

    enemyOrdered = 0;
    for (i = 0; i < enemyCount; i++)
    {
        u16 randomValue;

        randomValue = datCalcRand(enemyWeightTotal);
        for (j = 0; j < enemyCount; j++)
        {
            u8 weight;

            weight = enemyActions[j].weight;
            if (weight > 0 && randomValue < weight)
            {
                enemyWeightTotal -= weight;
                orderedEnemies[enemyOrdered] = enemyActions[j].action;
                enemyActions[j].weight = 0;
                enemyOrdered++;
                break;
            }
            randomValue -= weight;
        }
    }

    playerOrdered = 0;
    enemyOrdered = 0;
    actions[0] = gBtl->actionList.head;
    outputCount = 1;
    for (i = 0; i < actionCount; i++)
    {
        if (playerOrdered < playerCount && enemyOrdered < enemyCount)
        {
            u16 chance;

            chance = btlOrderPlayerChance(i);
            if (datCalcRand(DATCALC_RAND_PERCENT) < chance)
            {
                action = orderedPlayers[playerOrdered++];
            }
            else
            {
                action = orderedEnemies[enemyOrdered++];
            }
        }
        else if (playerOrdered < playerCount)
        {
            action = orderedPlayers[playerOrdered++];
        }
        else if (enemyOrdered < enemyCount)
        {
            action = orderedEnemies[enemyOrdered++];
        }

        /* Stored on every path: when both lists are spent this is the action of the previous slot (retail's
         * `sw $s0` at 0x0029ab54 is unconditional). */
        actions[outputCount++] = action;
    }

    for (i = outputCount; i < BTL_MAXACTIONS; i++)
    {
        actions[i] = NULL;
    }
}
#pragma pop
static inline void btlOrderFinishActionBody(BtlAction* action)
{
    if ((action->flags & BTLACTION_FLAG_INTERRUPT) != 0)
    {
        btlOrderRemoveAction(gBtl->order.actions2, BTL_MAXACTIONS, action);
        action->flags &= ~BTLACTION_FLAG_INTERRUPT;
    }
    else if ((gBtl->flags & BTL_FLAG_UNK08) != 0)
    {
        gBtl->order.prevActionPlaying = action;
        btlOrderMoveActionToBack(action);
    }

    gBtl->order.flags |= BTLORDER_FLAG_READY;
}

// FUN_0029abe0
void btlOrderFinishAction(BtlAction* action)
{
    btlOrderFinishActionBody(action);
}

// Provisional name: runev2 (bt2-attack / fnight / mono): 22 calls with BtlAction.flags 0x401 .. 0x449 / 0x19 / 0x419, BTLACTION_FLAG_INTERRUPT (0x4) set in none, so only the else branch (order.flags |= READY, the action stays at the front) ran; every call had oneMoreCount (+0x28) = 1 or 2, i.e. it is the call of btlActionUpdateStateEnd for an actor that has an extra turn (btlAction.c:7065-7070: oneMoreCount / rageTurnsLeft non-zero); the interrupt branch is unwitnessed
// FUN_0029ac70
void btlOrderFinishInterruptAction(BtlAction* action)
{
    if ((action->flags & BTLACTION_FLAG_INTERRUPT) != 0)
    {
        btlOrderFinishActionBody(action);
    }
    else
    {
        gBtl->order.flags |= BTLORDER_FLAG_READY;
    }
}
// FUN_0029ad20
BtlAction* btlOrderGetActionPlaying()
{
    BtlAction** actions;

    actions = gBtl->order.actions2;
    if (actions[BTLORDER_CURRENT] == NULL)
    {
        actions = gBtl->order.actions;
    }

    return *actions;
}

// FUN_0029ad50
BtlAction* btlOrderGetPrevActionPlaying(void)
{
    return gBtl->order.prevActionPlaying;
}

// FUN_0029ad60
BtlAction* btlOrderGetActionByIdx(u16 idx)
{
    if (idx >= BTL_MAXACTIONS)
    {
        return NULL;
    }

    return gBtl->order.actions[idx];
}

// FUN_0029ada0
BtlUnit* btlOrderGetUnitByIdx(u16 idx)
{
    BtlAction* action;

    if (idx >= BTL_MAXACTIONS)
    {
        action = NULL;
    }
    else
    {
        action = gBtl->order.actions[idx];
    }

    if (action == NULL)
    {
        return NULL;
    }

    return action->unit;
}

// FUN_0029adf0
u32 btlOrderContainsAction2(BtlAction* action)
{
    BtlAction** actions;
    u32 i;

    actions = gBtl->order.actions2;
    for (i = 0; i < BTL_MAXACTIONS; i++)
    {
        if (*actions == action)
        {
            return 1;
        }
        actions++;
    }

    return 0;
}

/* Per-flip turn-order driver (called from btlUpdateTask): when the order is on (bit 1), not blocked (gBtl->flags
 * 0x80000) and ready (bit 8) it first starts a queued interrupt action (actions2[0] in STANDBY, queuedState) or else
 * starts actions[0] in STANDBY: re-rolls the order once for a surprise opening (order.flags 2/4), sets the follow-up
 * state (AUTO 9 with auto-battle, COMMAND 5 for the lead party action, 8 for the other party members and every
 * enemy), then enters START, clears the ready bit (order.flags 8) and counts the turn. */
// FUN_0029ae40
void btlOrderUpdate(void)
{
    u16 flags;
    BtlAction** actions;

    flags = gBtl->order.flags;
    if ((flags & BTLORDER_FLAG_ENABLED) == 0)
    {
        return;
    }
    if ((gBtl->flags & BTL_FLAG_80000) != 0)
    {
        return;
    }
    if ((flags & BTLORDER_FLAG_READY) == 0)
    {
        return;
    }

    actions = gBtl->order.actions2;
    if (actions[BTLORDER_CURRENT] != NULL)
    {
        if (actions[BTLORDER_CURRENT]->currState == BTLACTION_STATE_STANDBY)
        {
            actions[BTLORDER_CURRENT]->flags |= BTLACTION_FLAG_INTERRUPT;
            btlActionSetState(actions[BTLORDER_CURRENT],
                              actions[BTLORDER_CURRENT]->queuedState);
            gBtl->order.turnNo++;
            gBtl->order.flags &= ~BTLORDER_FLAG_READY;
        }
    }
    else
    {
        actions = gBtl->order.actions;
        if (gBtl->order.turnNo != 0)
        {
            if ((flags & BTLORDER_FLAG_REROLL_AT_ENEMY_TURN) != 0 &&
                actions[0]->unit->genus == UNIT_GENUS_EC)
            {
                btlOrderRebuild();
                actions = gBtl->order.actions;
                gBtl->order.flags &= ~BTLORDER_FLAG_REROLL_AT_ENEMY_TURN;
            }

            if ((gBtl->order.flags & BTLORDER_FLAG_REROLL_AT_PARTY_TURN) != 0 &&
                actions[0]->unit->genus == UNIT_GENUS_PC)
            {
                btlOrderRebuild();
                actions = gBtl->order.actions;
                gBtl->order.flags &= ~BTLORDER_FLAG_REROLL_AT_PARTY_TURN;
            }
        }

        if (actions[0] == NULL)
        {
            return;
        }
        if (actions[0]->currState != BTLACTION_STATE_STANDBY)
        {
            return;
        }
        {
            if (actions[0]->unit->genus == UNIT_GENUS_PC)
            {
                if ((gBtl->flags & BTL_FLAG_AUTO_BATTLE) != 0)
                {
                    actions[0]->state = BTLACTION_STATE_AUTO;
                }
                else if (gBtl->actionList.head == actions[0])
                {
                    actions[0]->state = BTLACTION_STATE_COMMAND;
                }
                else
                {
                    actions[0]->state = BTLACTION_STATE_AI;
                }
            }
            else
            {
                /* For EC, record AI as the continuation, then enter START. Order runs after the
                 * action update pass; state initializers run immediately. */
                actions[0]->state = BTLACTION_STATE_AI;
            }

            btlActionSetState(actions[0], BTLACTION_STATE_START);
            gBtl->order.flags &= ~BTLORDER_FLAG_READY;
            gBtl->order.turnNo++;
        }
    }
}

// FUN_0029b040
void btlOrderStart(void)
{
    gBtl->order.flags |= BTLORDER_FLAG_READY;
    gBtl->order.flags |= BTLORDER_FLAG_ENABLED;
}

// FUN_0029b070
void btlOrderStop(void)
{
    gBtl->order.flags &= ~BTLORDER_FLAG_ENABLED;
}

// FUN_0029b090
void btlOrderInit()
{
    memset(&gBtl->order, 0, sizeof(BtlOrder));
}
// FUN_0029b0c0
u32 btlOrderIsRegularTurn(BtlAction* action)
{
    return !((action->flags & BTLACTION_FLAG_INTERRUPT) != 0);
}

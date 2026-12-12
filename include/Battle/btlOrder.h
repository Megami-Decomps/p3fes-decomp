#ifndef BTLORDER_H
#define BTLORDER_H

#include "Utils.h"

typedef struct BtlAction BtlAction;
typedef struct BtlUnit BtlUnit;

#define BTLORDER_CURRENT 0
#define BTLORDER_NEXT    1

// BtlOrder.flags: btlOrderStart, btlOrderStop and btlOrderUpdate control the turn queue.
typedef enum
{
    BTLORDER_FLAG_ENABLED = 0x1,
    BTLORDER_FLAG_REROLL_AT_ENEMY_TURN = 0x2,
    BTLORDER_FLAG_REROLL_AT_PARTY_TURN = 0x4,
    BTLORDER_FLAG_READY = 0x8,
} BtlOrderFlag;

// 108 bytes
typedef struct BtlOrder
{
    u16 flags;                    // 0x00
    u32 turnNo;                   // 0x04
    BtlAction* prevActionPlaying; // 0x250. The action who played before current action
    BtlAction* actions[12];       // 0x254
    BtlAction* queuedActions[12]; // +0x3c (+0x284 in Battle), first in line before actions[0]
} BtlOrder;

void btlOrderInit();
u32 btlOrderRemoveAction(BtlAction** actions, u32 arrSize, BtlAction* action);
u32 btlOrderAddAction(BtlAction* action);
BtlAction* btlOrderGetActionPlaying();
BtlAction* btlOrderGetPrevActionPlaying(void);
BtlAction* btlOrderGetActionByIdx(u16 idx);
BtlUnit* btlOrderGetUnitByIdx(u16 idx);
void btlOrderUpdate(void);
u32 btlOrderMoveActionToFront(BtlAction* action);
void btlOrderMoveGenusFirst(u16 genus);
void btlOrderRebuild(void);
void btlOrderFinishAction(BtlAction* action);
u32 btlOrderRemoveActionAll(BtlAction* action);
u32 btlOrderActionSkipsStartHome(BtlAction* action);
void btlOrderFinishInterruptAction(BtlAction* action);

u32 btlOrderIsRegularTurn(BtlAction* action);

#endif
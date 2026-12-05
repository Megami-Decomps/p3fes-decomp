#ifndef BTL_EFFICACY_H
#define BTL_EFFICACY_H

#include "Utils.h"
#include "Battle/battle.h"

int btlEfficacyGetResultIndexForOneToFourEnemies(void);
int btlEfficacyGetResultIndexForTwoToFiveEnemies(void);
void btlMsg002db8d0(void);
void btlMsg002db960(void);
BtlPacket* btlTargetCreateTargetPacket(BtlAction* action, u16 command, u32 argument, u32 extraArgument, u32 flags);
void FUN_002db650(u32 first);
void FUN_002db2a0(u16 slot);
void FUN_002dba80(void);
void FUN_002db420(u32 first);
u32 FUN_002db480(void);
u32 FUN_002db9f0(u16 first, u32 second);
u32 btlGetPreloadTarget(void);
s32 FUN_002daa20(BtlAction* action, u16 effectId, s32 argument, s32 argument2, s32 flags);
u32 FUN_002db450(u32 first);
BtlPacket* btlTargetCreateSimplePacket(u16 command, u32 param);
void FUN_002d7560(BtlAction *action);
void FUN_002dae30(u32 advance);

#endif

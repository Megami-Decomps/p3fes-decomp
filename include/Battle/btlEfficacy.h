#ifndef BTL_EFFICACY_H
#define BTL_EFFICACY_H

#include "Utils.h"
#include "Battle/battle.h"

int btlEfficacyGetResultIndexForOneToFourEnemies(void);
int btlEfficacyGetResultIndexForTwoToFiveEnemies(void);
void btlEfficacyReset(void);
void btlSoundUpdateRecords(void);
BtlPacket* btlTargetCreateTargetPacket(BtlAction* action, u16 command, u32 argument, u32 extraArgument, u32 flags);
void FUN_002db650(u32 first);
void btlActionArmTurnTimer(u16 slot);
void btlSoundStopRecord(void);
void btlActionDisarmTurnTimer(u32 slot);
u32 FUN_002db480(void);
u32 FUN_002db9f0(u16 first, u32 second);
u32 btlGetPreloadTarget(void);
s32 btlSoundRequestRecord(BtlAction* action, u16 eventId, s32 eventArgument, s32 eventArgument2, s32 flags);
u32 btlActionIsTurnTimerRunning(u32 slot);
BtlPacket* btlTargetCreateSimplePacket(u16 command, u32 param);
void btlTargetAddEnemyRewards(BtlAction *action);
void btlActionUpdateTurnTimers(u32 advance);

#endif

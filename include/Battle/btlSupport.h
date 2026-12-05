#ifndef BTLSUPPORT_H
#define BTLSUPPORT_h

#include "Utils.h"
#include "Battle/battle.h"
void btlSound002dcbc0(void);
void btlSoundStopBgmIfEnabled(void);
void btlSound002dcc40(void);
BtlPacket* btlSoundCreateSkillSEPacket(u16 skillId, u16 flags);
u32 FUN_002dc130(BtlAction* action);
u32 func_002ddc80(u16 charId);
void func_002ddbe0(void);
BtlPacket* btlSoundCreateCueQueuePacket(u16 state);
BtlPacket* btlSoundCreateCuePacket(u16 channel, u16 cue, u16 variant);
BtlPacket* func_002dd760(u16 channel, void* streamData, u32 parameter);
BtlPacket* func_002dd830(BtlUnit* unit, u16 a, u16 b, u16 c);
u32 btlSupportIsCharEventFlagSet(u32 unitId);



/* 007ce500. 1 once func_002dd9b0 has loaded the battle voice archives; the voice packet func_002e2d70 (btlVoice.c) requests its stream only while it is 0 */
extern u32 gBtlVoiceAfsLoaded;

void btlSound002dcf80(s16 channel, s32 fadeFrames);

BtlPacket* btlSoundCreateWaitPacket(void);

#endif
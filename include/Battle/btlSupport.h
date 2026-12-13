#ifndef BTLSUPPORT_H
#define BTLSUPPORT_h

#include "Utils.h"
#include "Battle/battle.h"
void btlSoundReset(void);
void btlSoundStopBgmIfEnabled(void);
void btlSoundUpdate(void);
BtlPacket* btlSoundCreateSkillSEPacket(u16 skillId, u16 flags);
u32 btlActionShouldTickPoison(BtlAction* action);
u32 btlVoiceIsFirstPersonaSummonVoicePending(u16 charId);
void btlVoiceFadeOutStream(void);
BtlPacket* btlSoundCreateDynamicCuePacket(u16 state);
BtlPacket* btlSoundCreateCuePacket(u16 channel, u16 cue, u16 variant);
BtlPacket* btlSoundCreateStreamCuePacket(u16 channel, void* streamData, u32 parameter);
BtlPacket* btlSoundCreateUnitCuePacket(BtlUnit* unit, u16 a, u16 b, u16 c);
u32 btlSupportIsCharEventFlagSet(u32 unitId);



/* 007ce500. 1 once btlVoiceLoadAfs has loaded the battle voice archives; the voice packet btlVoiceUpdateLoadNavigatorBankPacket (btlVoice.c) requests its stream only while it is 0 */
extern u32 gBtlVoiceAfsLoaded;

void btlSoundFadeOutChannel(s16 channel, s32 fadeFrames);

BtlPacket* btlVoiceCreateLoadPacket(void);

#endif
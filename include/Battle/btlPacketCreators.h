#ifndef BTL_PACKET_CREATORS_H
#define BTL_PACKET_CREATORS_H

#include "Battle/battle.h"

struct BtlFormationState;

BtlPacket* btlEffectCreateSkillNameMessagePacket(BtlUnit* unit, u16 id);
BtlPacket* btlEffectCreateTextMessagePacket(BtlUnit* unit, u16 id);
BtlPacket* btlEffectCreateCommandNameMessagePacket(BtlUnit* unit, u16 id);
BtlPacket* btlFormationCreateSelfEffectPacket(struct BtlFormationState* formation, BtlUnit* unit, u32 duration, u64 waitUID, u16 flags);
BtlPacket* btlEffectCreateLoadPacket(void);
BtlPacket* btlEffectCreateBattlePanelLoadPacket(void);
BtlPacket* btlUnitCreateColorFadePacket(BtlUnit* unit, u32 targetColor, s16 alphaDuration, s16 rgbDuration, u8 mode, u8 flags);
BtlPacket* btlSoundCreateBankLoadPacket(u16 resource);
BtlPacket* btlTargetCreateOneMoreCountPacket(BtlAction* action, u8 flags);

BtlPacket* btlSoundCreateChannelCuePacket(u16 channel, u16 cue, u16 variant);
BtlPacket* btlPacketCreateUnitCounter(BtlUnit* unit, u8 mode, s16 value);
BtlPacket* btlPacketCreateHpRatio(BtlUnit* unit);
BtlPacket* btlTargetCreateBuffClearPacket(BtlAction* action);
BtlPacket* btlTargetCreateResultPacket(BtlAction* source, BtlAction* action, const void* result, u16 effectKind, u16 targetFlags);

#endif

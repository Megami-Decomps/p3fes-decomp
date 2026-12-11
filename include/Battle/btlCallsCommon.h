#ifndef BTLCALLSCOMMON_H
#define BTLCALLSCOMMON_H

#include "Utils.h"
#include "Battle/battle.h"
#include "Battle/btlAction.h"
#include "Battle/btlUnit.h"
#include "Battle/btlPacket.h"
#include "Battle/btlPacketCreators.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Data/datUnit.h"

/* Battle helpers whose prototype agrees with the owner's definition (btlMain.c may include this header). */

BtlPacket* btlEffectCreateCrossfadePacket(u16 type);

BtlPacket* btlTargetCreateSpawnActionProcPacket(BtlAction* action, u16 mode, const char* procedureName);

BtlPacket* FUN_002dd690(u16 channel, const char* streamName);

f32 FUN_0052e930(f32 angle);

BtlPacket* btlMainCreateColorLerpPacket(u32 startColor, u32 targetColor, u32 duration);

BtlPacket* btlMainCreateUnitFadeInPacket(s32 arg);
BtlPacket* btlMainCreateFadePacket(s32 duration, u16 flags);

BtlPacket* btlMainCreateColorWorkPacket(u32 lightColor, u32 ambientColor, u32 fogColor, u32 duration, u16 flags);

BtlPacket* btlMainCreateTintPacket(u32 color, u32 duration);

s8 datCalcGetBuffLevel(DatUnit* unit, u32 buffIndex);

u32 btlOrderAppendAction2(BtlAction* action);
u32 btlOrderContainsAction2(BtlAction* action);

BtlPacket* btlTargetCreateEmptyPacket(void);

void mdlEffectSetSelectedUnitsTriple(BtlUnit* first, BtlUnit* second, BtlUnit* third);

#endif

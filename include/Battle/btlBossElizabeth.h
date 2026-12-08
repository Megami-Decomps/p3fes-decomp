#ifndef BATTLE_BTLBOSSELIZABETH_H
#define BATTLE_BTLBOSSELIZABETH_H

#include "Utils.h"
#include "Battle/battle.h"
#include "Battle/btlPacket.h"
BtlPacket* btlBossCreateLoadPakPacket(void);
s16 func_002f8eb0(BtlUnit* unit, s16 index);
u32 FUN_002fd7c0(void);
void FUN_002fd820(void);
s32 FUN_002fdbb0(BtlAction* action, BtlUnit* unit);
u32 btlBossOnActionCreate(BtlAction* action);
void btlBossRegisterVoiceScene(BtlAction* action, u32 phase);
u32 btlBossIsEventTaskRunning(void);
void FUN_002fd520(BtlUnit* unit);
u32 FUN_002fd660(void);
void FUN_002fd8a0(BtlAction* action);
u32 FUN_002fdb70(void);
u32 FUN_002fdb90(void);
u32 FUN_002fdcb0(BtlUnit* unit);
s16 func_002f8fd0(BtlUnit* unit, s16 command);
s16 func_002f9690(BtlUnit* unit);
u32 btlBossFlagPairOk(BtlUnit* first, BtlUnit* second);
void FUN_002fe0b0(float scale, const RwRGBA* color, s32 blendMode, s32 testMode, RwTextureFilterMode textureFilter);
void FUN_002fe780(f32 scale, const RwRGBA* centerColor, const RwRGBA* edgeColor, s32 blendMode, s32 testMode);
BtlPacketUpdateFunc FUN_002fded0(s16 param);
u32 btlBossPlaceUnits(void);

u32 btlBossRunEnemyDeadHook(void);

u32 btlBossHasEventTask(void);

u32 func_002fcaa0(BtlAction* action, struct BtlFormationState** outSlots);

s32 btlBossStartScriptProcedure(BtlAction* action, u16 kind);

#endif
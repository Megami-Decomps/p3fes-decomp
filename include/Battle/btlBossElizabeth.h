#ifndef BATTLE_BTLBOSSELIZABETH_H
#define BATTLE_BTLBOSSELIZABETH_H

#include "Utils.h"
#include "Battle/battle.h"
#include "Battle/btlPacket.h"
BtlPacket* btlBossCreateLoadPakPacket(void);
s16 btlBossGetAttackAnimationByElement(BtlUnit* unit, s16 index);
u32 btlBossAllowsRush(void);
void btlBossDisablePanelCommands(void);
s32 btlBossActionIsStationary(BtlAction* action, BtlUnit* unit);
u32 btlBossOnActionCreate(BtlAction* action);
void btlBossRegisterVoiceScene(BtlAction* action, u32 phase);
u32 btlBossIsEventTaskRunning(void);
void btlBossUpdateUnit(BtlUnit* unit);
u32 btlBossCheckDefeat(void);
void btlBossUpdateIdleWeaponAnim(BtlAction* action);
u32 btlBossIsNotBossBattle(void);
u32 btlBossIsNotBossBattle2(void);
u32 btlBossIsBossBattleEnemy(BtlUnit* unit);
s16 btlBossGetCommandAnimationOverride(BtlUnit* unit, s16 command);
s16 btlBossGetEnemySkillLeadBlendFrames(BtlUnit* unit);
u32 btlBossFlagPairOk(BtlUnit* first, BtlUnit* second);
void btlScreenFadeDrawQuad(float scale, const RwRGBA* color, s32 blendMode, s32 testMode, RwTextureFilterMode textureFilter);
void btlScreenFadeDrawFan(f32 scale, const RwRGBA* centerColor, const RwRGBA* edgeColor, s32 blendMode, s32 testMode);
BtlPacketUpdateFunc btlBossSelectActionPacketCallback(s16 skillId);
u32 btlBossPlaceUnits(void);

u32 btlBossRunEnemyDeadHook(void);

u32 btlBossHasEventTask(void);

u32 btlBossGetSkillFormationSlots(BtlAction* action, struct BtlFormationState** outSlots);

s32 btlBossStartScriptProcedure(BtlAction* action, u16 kind);

#endif
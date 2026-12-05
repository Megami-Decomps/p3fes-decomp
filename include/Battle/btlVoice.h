#ifndef BTLVOICE_H
#define BTLVOICE_H

#include "Utils.h"
#include "Battle/btlPacket.h"

typedef struct BtlPacket BtlPacket;
typedef struct BtlAction BtlAction;
typedef struct BtlCamera BtlCamera;
typedef struct BtlUnit BtlUnit;
typedef struct BtlTargetResult BtlTargetResult;

typedef enum
{
    BTLVOICE_PACKET_UNK01 = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_VOICE, 1)
} BtlVoicePacket;

// 24 bytes
typedef struct BtlVoicePacket002e2be0
{
    BtlAction* action; // 0x00
    s16 unk_04;        // 0x04
    u8 unkData1[2];
    s32 unk_08;        // 0x08
    s32 unk_0c;        // 0x0c
    s16 unk_10;        // 0x10
    u8 unkData2[2];
    s32 unk_14;        // 0x14
} BtlVoicePacket002e2be0;

// 4 bytes. Per boss phase: the character id of the form and the skill it casts.
typedef struct BtlVoiceBossForm
{
    u16 charId;
    u16 skillId;
} BtlVoiceBossForm;

extern const BtlVoiceBossForm gBtlVoiceBossForms[];

u32 func_002e4520(BtlAction* action, u32 skillId, u32 mode);
u32 func_002e3350(BtlAction* action, s16 index);
void func_002efc90(BtlAction* action);
void func_002efcd0(BtlAction* action);
BtlPacket* btlVoice002e2be0(BtlAction* action, s32 value, s32 value2, s32 value3, s32 value4);
BtlPacket* btlVoiceCreatePerEfect2EndPacket(void);
BtlPacket* btlVoiceCreateIdPacket(u16 voiceId);
void btlVoiceFreePlaybackBuffers(void);
BtlPacket* func_002e30a0(u16 arg0, u16 arg1, u16 arg2, u16 flags);
void func_002e32a0(BtlAction* action, BtlAction* target, u16 id);
void btlBossCameraUpdateStateRoundup(BtlCamera* camera);
void func_002ea780(BtlAction* action);
u32 func_002eee20(BtlAction* action, f32* position);
u32 func_002f1b60(BtlAction* action, f32* position);
s16 func_002e33f0(BtlAction* action);
BtlPacket* btlVoiceCreatePerEfect0Packet(u16 arg0, u16 arg1);
BtlPacket* func_002e3de0(u16 voiceId, u16 param);
BtlPacket* btlVoiceCreatePerEfect0PlayPacket(void);
BtlPacket* btlVoiceCreatePerEfect0EndPacket(void);
BtlPacket* func_002e3f20(void);
void func_002f3670(BtlAction* action);
void func_002f3760(void);
u32 func_002f6ab0(BtlAction* action);
void func_002e4220(void (*initFunc)(BtlAction* action), u32 (*updateFunc)(BtlAction* action), BtlAction* action);
u32 func_002e4250(void);
/* The scene callbacks the boss encounters register with func_002e4220 (func_002fa510). */
void func_002e9c20(BtlAction* action);
u32 func_002e9f10(BtlAction* action);
void func_002eabf0(BtlAction* unused);
u32 func_002eb250(BtlAction* action);
void func_002eba50(BtlAction* action);
u32 func_002ebec0(BtlAction* action);
void func_002ee640(BtlAction* action);
u32 func_002eea10(BtlAction* action);
void func_002ef000(BtlAction* action);
u32 func_002ef250(BtlAction* action);
void func_002f0ea0(BtlAction* action);
u32 func_002f14a0(BtlAction* action);
void func_002f2b90(BtlAction* action);
u32 func_002f3190(BtlAction* action);
void func_002f3320(BtlAction* action);
u32 func_002f3520(BtlAction* action);
void func_002f5660(BtlAction* action);
u32 func_002f5870(BtlAction* action);
void func_002f6840(BtlAction* action);
u32 func_002f6bc0(void* workData);
s32 func_002f6c50(u16 charId);
void func_002eeb70(BtlAction* action);
void func_002ef5a0(void);
void func_002efb40(BtlUnit* unit);
void func_002f3840(void);
void func_002f39b0(BtlAction* action);
void func_002f4890(BtlAction* action);
void func_002f4950(void);
void func_002f4c00(BtlAction* action);
void func_002f4ce0(void);
void func_002ec190(BtlAction* source, BtlAction* target, BtlTargetResult* result);
void func_002f5bf0(BtlAction* source, BtlAction* target, BtlTargetResult* result);
void func_002faa50(BtlAction* source, BtlAction* target, BtlTargetResult* result);
void btlVoice002e2f20(void);
void btlVoice002e2f30(void);

BtlPacket* btlVoiceCreatePerEfect1PlayPacket(void);
BtlPacket* btlVoiceCreatePerEfect1EndPacket(void);
BtlPacket* btlVoiceCreatePerEfect2Packet(u32 first, u32 second, u32 third);
BtlPacket* func_002e3d10(void);
void btlBossPlaceUnits1C8(void);
void btlBossPlaceUnits1A0(void);
void btlBossEnemyDead1A0(void);
void func_002e9950(void);
void func_002ea060(void);
void func_002ea210(void);
void func_002ea400(void);
void func_002ea590(void);
void func_002ea860(void);
void func_002ec000(void);
void func_002ec2c0(void);
void func_002ec5c0(void);
void func_002eec60(void);
void func_002ef360(void);
void func_002ef7e0(void);
void func_002f1680(void);
void func_002f1810(void);
void func_002f19d0(void);
void func_002f1d40(void);
void func_002f1f00(void);
void func_002f2090(void);
void func_002f2250(void);
void func_002f4540(void);
void func_002f46d0(void);
void func_002f4a40(void);
void func_002f4e70(void);
void func_002f5490(void);
void func_002f5a70(void);
void func_002f6120(void);
int btlBossCheck1A0(void);
int func_002ef9d0(void);
u32 btlGetBossFlag(void);
u32 func_002f24d0(void);

BtlPacket* btlVoiceCreatePerEfect1Packet(u16 voiceId);

BtlPacket* func_002e3fe0(u16 voiceId);

BtlPacket* func_002e40d0(void);

BtlPacket* func_002e41d0(void);

u32 func_002e42c0(void);

u32 func_002e4310(void);

u32 func_002e43a0(void);

void func_002ec4b0(BtlUnit* unit);

void func_002ec990(BtlUnit* unit);

void func_002f5d80(BtlUnit* unit);

#endif
u32 func_002e4910(BtlAction* action, s32 skillId, u32 value);
u32 func_002e47a0(BtlAction* action, s32 skillId, u32 options);
void func_002f2450(BtlAction* action);
void func_002f2490(BtlAction* action);
void func_002eab70(void);
void func_002eabb0(void);
void func_002ec560(u32 value);
u32 func_002ec590(void);
u32 func_002ecb30(BtlAction* action, s16 selection);
int func_002f2510(BtlAction* action);
void func_002f6bf0(u32 value);
u32 func_002f6c20(void);
void btlBossCameraInitStateMoveSet2(void);
void btlBossCameraInitStateOwn(BtlCamera* camera);
void btlBossCameraInitStateSkillReciteP(BtlCamera* camera);
void btlBossCameraUpdateStateSkillReciteP(void);
void btlBossCameraInitStateSkillReciteE(BtlCamera* camera);
void btlBossCameraInitStateMoveTarget(BtlCamera *camera);
void btlBossCameraInitStateAttackShort(BtlCamera* camera);
void btlBossCameraUpdateStateAttackShort(BtlCamera* camera);
void btlBossCameraInitStateAttackLong(BtlCamera* camera);
void btlBossCameraUpdateStateAttackLong(void);
void btlBossCameraInitStateAttackDownP(BtlCamera* camera);
void btlBossCameraUpdateStateAttackDownP(int object);
void btlBossCameraInitStateAttackDownE(BtlCamera* camera);
void btlBossCameraUpdateStateAttackDownE(BtlCamera* camera);
void btlBossCameraInitStateAttackSlip(BtlCamera* camera);
void btlBossCameraUpdateStateAttackSlip(BtlCamera* camera);
void btlBossCameraInitStateMoveHome(void);
void btlBossCameraInitStateSkillExecPc(BtlCamera *camera);
void btlBossCameraInitStateSkillExecEc(BtlCamera* camera);
void btlBossCameraUpdateStateSkillExecEc(BtlCamera* camera);
void btlBossCameraInitStateCommand(BtlCamera *camera);
void btlBossCameraInitStateTarget(BtlCamera* camera);
void btlBossCameraUpdateStateTarget(void);
void btlBossCameraInitStateFree(BtlCamera* camera);
void btlBossCameraInitStateRoundup(int object);
void btlBossCameraInitStateOrder(BtlCamera* camera);
void btlBossCameraInitStateAll(BtlCamera* camera);
void btlBossCameraInitStateEnemyAll(BtlCamera* camera);
void btlBossCameraInitStateAttackSet2(void);
void btlBossStart1A0(void);
void func_002e9ac0(void);
void func_002eaa40(void);
void func_002ec790(void);
u32 func_002ecac0(void);
void func_002ef670(void);
void func_002f4490(BtlAction* action);
void func_002f5330(BtlAction* action);
void func_002f5980(BtlAction* action);
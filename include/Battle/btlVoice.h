#ifndef BTLVOICE_H
#define BTLVOICE_H

#include "Utils.h"
#include "Battle/btlPacket.h"

/* AFS archive slots polled during battle voice startup. */
typedef enum BtlVoiceAfsSlot
{
    BTLVOICE_AFS_SLOT_V450 = 3,
    BTLVOICE_AFS_SLOT_V451 = 4,
    BTLVOICE_AFS_SLOT_V452 = 5
} BtlVoiceAfsSlot;

typedef struct BtlPacket BtlPacket;
typedef struct BtlAction BtlAction;
typedef struct BtlCamera BtlCamera;
typedef struct BtlUnit BtlUnit;
typedef struct BtlTargetResult BtlTargetResult;

typedef enum
{
    BTLVOICE_PACKET_LOAD = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_VOICE, 0),
    BTLVOICE_PACKET_UNK01 = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_VOICE, 1),
    BTLVOICE_PACKET_PLAY = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_VOICE, 2),
    BTLVOICE_PACKET_ID = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_VOICE, 3),
    BTLVOICE_PACKET_PLAYCHANNEL = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_VOICE, 4)
} BtlVoicePacket;

/* Packet ids of the movie module (module 0xc, btlVoice.c: the PerEfect, MixRaid and escape effect movies); BtlPacketModule has no name for it */
typedef enum
{
    BTLMOVIE_PACKET_PEREFECT0 = 0xc00,
    BTLMOVIE_PACKET_PEREFECT0PLAY = 0xc01,
    BTLMOVIE_PACKET_PEREFECT0END = 0xc02,
    BTLMOVIE_PACKET_PEREFECT1 = 0xc03,
    BTLMOVIE_PACKET_PEREFECT1PLAY = 0xc04,
    BTLMOVIE_PACKET_PEREFECT1END = 0xc05,
    BTLMOVIE_PACKET_PEREFECT2 = 0xc06,
    BTLMOVIE_PACKET_PEREFECT2END = 0xc07,
    BTLMOVIE_PACKET_ENDMOVIE2 = 0xc08,
    BTLMOVIE_PACKET_MIXRAID = 0xc09,
    BTLMOVIE_PACKET_MIXRAIDPLAY = 0xc0a,
    BTLMOVIE_PACKET_ESCEFECT = 0xc0b,
    BTLMOVIE_PACKET_ESCEFECTPLAY = 0xc0c,
    BTLMOVIE_PACKET_ESCEFECTEND = 0xc0d
} BtlMoviePacket;

/* The reason code btlSkillGetUnusableMessageId maps to a message row of the battle message table (MSG1 0xc8.. / 0xd9) */
typedef enum
{
    BTL_SKILL_UNUSABLE_NO_TARGET = 2,
    BTL_SKILL_UNUSABLE_ALREADY_ACTIVE = 3,
    BTL_SKILL_UNUSABLE_LIMIT_REACHED = 4,
    BTL_SKILL_UNUSABLE_NOT_NECESSARY = 5,
    BTL_SKILL_UNUSABLE_NOT_NOW = 6,
    BTL_SKILL_UNUSABLE_NO_EFFECT = 7
} BtlSkillUnusableReason;

// Action-voice selector indices at 0x00697c10, used by btlVoiceCreateRequestPacket.
typedef enum
{
    BTLVOICE_SELECT_ESCAPE_PROMPT = 1, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_ESCAPE = 2, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_ESCAPE_CANCEL = 3,
    BTLVOICE_SELECT_ROUNDUP_PROMPT = 4, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_ROUNDUP_GO = 5, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_ROUNDUP_CANCEL = 6,
    BTLVOICE_SELECT_WIN = 7,
    BTLVOICE_SELECT_BAD_STATUS = 8,
    BTLVOICE_SELECT_ONE_MORE = 9, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_ATTACK_START = 10,
    BTLVOICE_SELECT_TACTIC_LOST = 11, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_PERSONA_SUMMON = 12,
    BTLVOICE_SELECT_ENEMIES_LEFT = 13, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_HIT_LANDED = 14, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_HIT_BLOCKED = 15, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_HEAL_OTHER = 16,
    BTLVOICE_SELECT_HEALED = 17,
    BTLVOICE_SELECT_CONDITION_SICK = 18, // Provisional name: Also selected for PHYSICAL_CONDITION_SLIGHTLY_SICK; the shared line is not decoded.
    BTLVOICE_SELECT_CONDITION_TIRED = 19, // Provisional name: The tired condition requests it; the selected voice lines are not decoded.
    BTLVOICE_SELECT_REINFORCE = 20,
    BTLVOICE_SELECT_START_CAST = 21, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_BAD_OVERHEAT = 22, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_CHANGE_FORMATION = 23,
    BTLVOICE_SELECT_ATTACK_MISS = 24, // Provisional name: The request site identifies the situation, but the selected voice lines are not decoded.
    BTLVOICE_SELECT_PERSONA_CHANGE = 25,
    BTLVOICE_SELECT_WAIT = 26,
} BtlVoiceSelector;

// 24 bytes. Queued action-voice request: btlVoiceCreateRequestPacket fills it, btlVoiceUpdateRequestPacket (btlSupport.c) plays it
typedef struct BtlVoiceRequest
{
    BtlAction* action; // 0x00
    u16 index;         // 0x04. BtlVoiceSelector; btlVoiceUpdateRequestPacket calls the selected handler.
    u8 unkData1[2];
    s32 arg0;          // 0x08. Second argument of the selector
    s32 arg1;          // 0x0c. Third argument of the selector
    s16 unused0010; // 0x10. The creator's fourth argument (a halfword store); never read. stores the fourth argument of btlVoiceCreateRequestPacket (named unused): never read, every caller passes 0
    u8 unkData2[2];
    s32 state;         // 0x14. 0 pending, 1 playing
} BtlVoiceRequest;

// 4 bytes. Per boss phase: the character id of the form and the skill it casts.
typedef struct BtlVoiceBossForm
{
    u16 charId;
    u16 skillId;
} BtlVoiceBossForm;

extern const BtlVoiceBossForm gBtlVoiceBossForms[];

u32 btlSkillGetUnusableReasonTargets(BtlAction* action, u32 skillId, u32 mode);
u32 btlAnalyzeIsElementKnown(BtlAction* action, s16 element);
void btlBoss1A8QueueSummonSceneA(BtlAction* action);
void btlBoss1A8QueueSummonSceneB(BtlAction* action);
BtlPacket* btlVoiceCreateRequestPacket(BtlAction* action, s32 index, s32 selectorArg0, s32 selectorArg1, s32 unused);
BtlPacket* btlVoiceCreatePerEfect2EndPacket(void);
BtlPacket* btlVoiceCreateIdPacket(u16 voiceId);
void btlVoiceFreePlaybackBuffers(void);
BtlPacket* btlVoiceCreatePlayChannelPacket(u16 bank, u16 channel, u16 voiceId, u16 flags);
void btlAnalyzeMarkElementKnown(BtlAction* action, BtlAction* target, u16 skillId);
void btlBossCameraUpdateStateRoundup(BtlCamera* camera);
void btlBossOnActionCreate1A4(BtlAction* action);
u32 btlBossGetMovePosition1A7(BtlAction* action, f32* position);
u32 btlBossGetMovePosition1AA(BtlAction* action, f32* position);
s16 btlVoiceGetVoiceCharId(BtlAction* action);
BtlPacket* btlVoiceCreatePerEfect0Packet(u16 cutInCharId, u16 personaId);
BtlPacket* btlVoiceCreateMixRaidPacket(u16 voiceId, u16 param);
BtlPacket* btlVoiceCreatePerEfect0PlayPacket(void);
BtlPacket* btlVoiceCreatePerEfect0EndPacket(void);
BtlPacket* btlVoiceCreateMixRaidPlayPacket(void);
void btlBossOnActionCreate1AD(BtlAction* action);
void btlBossPlaceUnits1AD(void);
u32 btlBossVoiceScene1B4Update(BtlAction* action);
void btlVoiceQueueScene(void (*initFunc)(BtlAction* action), u32 (*updateFunc)(BtlAction* action), BtlAction* action);
u32 btlVoiceHasQueuedScene(void);
/* The scene callbacks the boss encounters register with btlVoiceQueueScene (btlBossRegisterVoiceScene). */
void btlBossVoiceScene1A1Init(BtlAction* action);
u32 btlBossVoiceScene1A1Update(BtlAction* action);
void btlBossVoiceScene1A4Char115Init(BtlAction* unused);
u32 btlBossVoiceScene1A4Char115Update(BtlAction* action);
void btlBossVoiceScene1A4ChariotJusticeInit(BtlAction* action);
u32 btlBossVoiceScene1A4ChariotJusticeUpdate(BtlAction* action);
void btlBossVoiceScene1A6Init(BtlAction* action);
u32 btlBossVoiceScene1A6Update(BtlAction* action);
void btlBossVoiceScene1A7Init(BtlAction* action);
u32 btlBossVoiceScene1A7Update(BtlAction* action);
void btlBossVoiceScene1A8Init(BtlAction* action);
u32 btlBossVoiceScene1A8Update(BtlAction* action);
void btlBossVoiceScene1ACFormInit(BtlAction* action);
u32 btlBossVoiceScene1ACFormUpdate(BtlAction* action);
void btlBossVoiceScene1ACNoFormInit(BtlAction* action);
u32 btlBossVoiceScene1ACNoFormUpdate(BtlAction* action);
void btlBossVoiceScene1B1To1B3Init(BtlAction* action);
u32 btlBossVoiceScene1B1To1B3Update(BtlAction* action);
void btlBossVoiceScene1B4Init(BtlAction* action);
u32 btlBossUpdateResetFadePacket1B4(void* workData);
s32 btlBossGetAnimRecordIndex(u16 charId);
void btlBossOnActionCreate1A7(BtlAction* action);
void btlBossOnUnitLoad1A8(void);
void btlBossUpdateUnit1A8(BtlUnit* unit);
void btlBossEnemyDead1AD(void);
void btlBoss1ADQueueScene(BtlAction* action);
void btlBossOnActionCreate1AF(BtlAction* action);
void btlBossPlaceUnits1AF(void);
void btlBossOnActionCreate1B0(BtlAction* action);
void btlBossPlaceUnits1B0(void);
void btlBossAdjustResult1A5(BtlAction* source, BtlAction* target, BtlTargetResult* result);
void btlBossAdjustResult1B4(BtlAction* source, BtlAction* target, BtlTargetResult* result);
void btlBossAdjustResult(BtlAction* source, BtlAction* target, BtlTargetResult* result);
void btlVoiceUpdateNoop(void);
void btlVoiceInit(void);

BtlPacket* btlVoiceCreatePerEfect1PlayPacket(void);
BtlPacket* btlVoiceCreatePerEfect1EndPacket(void);
BtlPacket* btlVoiceCreatePerEfect2Packet(u32 firstCharId, u32 secondCharId, u32 thirdCharId);
BtlPacket* btlVoiceCreateEndMovie2Packet(void);
void btlBossPlaceUnits1C8(void);
void btlBossPlaceUnits1A0(void);
void btlBossEnemyDead1A0(void);
void btlBossPlaceUnits1A1(void);
void btlBossPlaceUnits1A2(void);
void btlBossEnemyDead1A2(void);
void btlBossPlaceUnits1A3(void);
void btlBossEnemyDead1A3(void);
void btlBossPlaceUnits1A4(void);
void btlBossPlaceUnits1A5(void);
void btlBossEnemyDead1A5(void);
void btlBossPlaceUnits1A6(void);
void btlBossPlaceUnits1A7(void);
void btlBossPlaceUnits1A8(void);
void btlBossEnemyDead1A8(void);
void btlBossPlaceUnits1A9(void);
void btlBossEnemyDead1A9(void);
void btlBossPlaceUnits1AA(void);
void btlBossEnemyDead1AA(void);
void btlBossPlaceUnits1AB(void);
void btlBossEnemyDead1AB(void);
void btlBossPlaceUnits1AC(void);
void btlBossPlaceUnits1AE(void);
void btlBossEnemyDead1AE(void);
void btlBossEnemyDead1AF(void);
void btlBossEnemyDead1B0(void);
void btlBossPlaceUnits1B1To1B3(void);
void btlBossPlaceUnits1B4(void);
void btlBossEnemyDead1B4(void);
int btlBossCheck1A0(void);
int btlBossCheck1A8(void);
u32 btlGetBossFlag(void);
u32 btlBoss1ACFirstEnemyHasBuff0B(void);

BtlPacket* btlVoiceCreatePerEfect1Packet(u16 voiceId);

BtlPacket* btlVoiceCreateEscEfectPacket(u16 voiceId);

BtlPacket* btlVoiceCreateEscEfectPlayPacket(void);

BtlPacket* btlVoiceCreateEscEfectEndPacket(void);

u32 btlVoiceIsBattleStartEventRunning(void);

u32 btlVoiceIsActionStartEventRunning(void);

u32 btlVoiceUpdateActionEndEvent(void);

void btlBossUpdateUnit1A5(BtlUnit* unit);

void btlBossUpdateUnit1A6(BtlUnit* unit);

void btlBossUpdateUnit1B4(BtlUnit* unit);

#endif
u32 btlSkillGetUnusableReasonSelfBuffed(BtlAction* action, s32 skillId, u32 value);
u32 btlSkillGetUnusableReasonTargetsBuffed(BtlAction* action, s32 skillId, u32 options);
void btlBoss1ACQueueSceneA(BtlAction* action);
void btlBoss1ACQueueSceneB(BtlAction* action);
void btlBoss1A4QueueChar115Scene(void);
void btlBoss1A4QueueSceneB(void);
void btlBoss1A5SetSpecialState(u32 value);
u32 btlBoss1A5GetSpecialState(void);
u32 btlBoss1A6QueueAttackScene(BtlAction* action, s16 selection);
int btlBoss1ACGetTurnsSinceMark(BtlAction* action);
void btlBoss1B4SetSpecialState(u32 value);
u32 btlBoss1B4GetSpecialState(void);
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
void btlBossStart1A1(void);
void btlBossOnUnitLoad1A4(void);
void btlBossStart1A6(void);
u32 btlBoss1A6IsStrengthAlive(void);
void btlBossStart1A8(void);
void btlBossOnActionCreate1AE(BtlAction* action);
void btlBossOnActionCreate1B1To1B3(BtlAction* action);
void btlBossOnActionCreate1B4(BtlAction* action);

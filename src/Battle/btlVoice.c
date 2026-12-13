#include "itfMesCmd.h"
#include "Kernel/Kwln/kwln.h"
#include "comuSasoi.h"
#include "Yajima/y_misc_callees.h"
#include "Battle/btlVoice.h"
#include "include_asm.h"
#include "PackedRgba.h"
#include "Battle/battle.h"
#include "Battle/btlAction.h"
#include "rw/std/stddef.h"
#include "Battle/btlUnit.h"
#include "Battle/btlTargetGeometry.h"
#include "Battle/btlOrder.h"
#include "Battle/btlSkillData.h"
#include "Graphics/Model/mdlManager.h"
#include "Battle/btlCamera.h"
#include "Battle/btlFormation.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datUnit.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/btlCallsCommon.h"
#include "Battle/btlMain.h"
#include "Battle/btlSound.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Battle/btlCastMessage.h"
#include "Battle/btlPacketCreators.h"
#include "Main/Game/game_support.h"
#include "h_perefect2.h"
#include "Main/Battle/Panel/bp_root.h"
#include "g_flags.h"
#include "Main/g_data.h"
#include "Battle/btlSupport.h"
#include "Battle/btlEffect.h"
#include "Battle/btlActorRecord.h"
#include "Battle/btlBoss.h"
#include "h_snd.h"
#include "Graphics/Effect/effMisc.h"
#include "Battle/btlAICommand.h"
#include "Graphics/Model/mdlEffect.h"
#include "Battle/btlBossElizabeth.h"
#include "Battle/btlEfficacy.h"
#include "Script/scrScriptProcess.h"
#include "Battle/btlAIScript.h"
#include "GameIds/skillIds.h"
#include "GameIds/charIds.h"
#include "pcId.h"
#include "GameIds/personaIds.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "Main/Battle/Data/datBuffIds.h"
#include "hsndIds.h"
#include "Battle/btlMessageIds.h"
#include "Battle/btlPacket.h"
typedef struct
{
  KwlnTask* streamTask;
  u32 state;
  u16 useV452001;
} BtlVoicePacketA03Work;

typedef struct
{
  u16 bank;
  u16 channel;
  u16 voiceId;
  u16 flags;
  u32 state;
} BtlVoicePacketA04Work;

typedef struct
{
  u16 arg0;
  u16 arg1;
  u16 state;
} BtlVoicePacketC00Work;

typedef struct
{
  u16 charId;
} BtlVoicePacketC03Work;

typedef struct
{
  u32 arg0;
  u32 arg1;
  u32 arg2;
  u16 state;
} BtlVoicePacketC06Work;

typedef struct
{
  u32 sourceCharId;
  u32 fusionSkillId;
} BtlVoicePacketC09Work;

typedef struct
{
  u16 charId;
} BtlVoicePacketC0BWork;

typedef struct
{
  s16 frame;
  u32 state;
} BtlVoicePacketWaitWork;

typedef struct
{
  s16 frame;
} BtlVoicePacketC0AWork;

typedef struct
{
  s8 genus;
  u8 pad;
  u16 charId;
} BtlVoiceUnitEntry;

typedef struct
{
  f32 x;
  f32 z;
} VoiceXZ;
typedef struct
{
    s16 values[3];
} VoiceSlots;

extern u32 btlVoiceUpdateRequestPacket(void* work);


#include "Battle/btlVoice.h"
#include "Utils.h"
#include "Battle/btlTarget.h"
#define CONCAT13(a, b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#define CONCAT44(a, b) ((((u64)(u32)(a)) << 32) | (u32)(b))
extern const RwV3d sBtlErebusOwnCamA __attribute__((aligned(8)));
extern const RwV3d sBtlErebusOwnCamAimA;
extern const RwV3d sBtlErebusOwnCamB __attribute__((aligned(8)));
extern const RwV3d sBtlErebusOwnCamAimB;
extern const RwV3d sBtlVoiceBossCamStart __attribute__((aligned(8)));
extern const RwV3d sBtlVoiceBossCamEnd __attribute__((aligned(8)));
extern const RwV3d sBtlVoiceBossCamStartAt __attribute__((aligned(8)));
extern const RwV3d sBtlVoiceBossCamEndAt __attribute__((aligned(8)));
extern const RwV3d sBtlVoiceBoss126CamStart __attribute__((aligned(8)));
extern const RtQuat gBtlQuatIdentity;
extern const RwV3d gBtlVoiceCam67StartPos[2];
extern const RwV3d gBtlVoiceCam67StartAt[2];
extern const RwV3d gBtlVoiceCam67EndPos[2];
extern const RwV3d gBtlVoiceCam67EndAt[2];
extern const RwV3d sBtlVoiceBoss126CamEnd __attribute__((aligned(8)));
extern const RwV3d sBtlVoiceBoss126CamStartAt __attribute__((aligned(8)));
extern const RwV3d sBtlVoiceBoss126CamEndAt __attribute__((aligned(8)));
extern const RwV3d sBtlErebusReciteStartByMode[];
extern const RwV3d sBtlErebusReciteEndByMode[];
extern const RwV3d sBtlErebusReciteStartAtByMode[];
extern const RwV3d sBtlErebusReciteEndAtByMode[];
extern s16 gBtlBoss1B0PartySlots[3];
extern BtlBossScript* gBtlBossScripts;
extern f32 fBtlVoiceCameraTableDuration;
extern u32 btlOrderRemoveActionAll(BtlAction* action);
extern BtlPacket* btlMainCreateFadePacket(s32 param, u16 mode);

extern f32 tanf(f32 x);
extern BtlBossCameraKey gBtlEncounter1b4CameraKey;
extern f32 gBtlVoiceFaceAngleLimit;
extern void btlTargetKillOrEndureUnit(BtlAction* action, u32 mode);
void btlBossVoiceScene1ADInit(BtlAction* action);
u32 btlBossVoiceScene1ADUpdate(BtlAction* action);
void btlBossVoiceScene1ADSkill157Init(BtlAction* unused);
u32 btlBossVoiceScene1ADSkill157Update(BtlAction* action);
extern u32 btlBossUnitIsBoss(BtlUnit* unit);
extern u8 btlBossIsNotErebusBattle();
extern BtlCameraSeqTable gB64CamHeroByWeapon[];
extern B64CameraScript gB64CamCh2[];
extern B64CameraScript gB64CamCh3Form1[];
extern B64CameraScript gB64CamCh3Form2[];
extern B64CameraScript gB64CamCh3Form3[];
extern B64CameraScript gB64CamCh4[];
extern B64CameraScript gB64CamCh5[];
extern B64CameraScript gB64CamCh7[];
extern B64CameraScript gB64CamCh8[];
extern B64CameraScript gB64CamCh9[];
extern B64CameraScript gB64CamCh10[];
extern B64CameraScript gB64CamCh3Form2Enc1b4[];
extern B64CameraScript gB64CamCh4Enc1b4[];
extern B64CameraScript gB64CamCh7Enc1b4[];
extern B64CameraScript gB64CamCh8Enc1b4[];
void btlBossVoiceScene1ACAInit(BtlAction* action);
u32 btlBossVoiceScene1ACAUpdate(BtlAction* action);
void btlBossVoiceScene1ACBInit(BtlAction* action);
u32 btlBossVoiceScene1ACBUpdate(BtlAction* action);
void btlBossVoiceScene1B4Init(BtlAction* action);
u32 btlBossVoiceScene1B4Update(BtlAction* action);
#include "Battle/btlVoice.h"
#include "Utils.h"
#include "h_pad.h"
#include "temporary.h"
#include "h_cutin.h"
typedef u8 undefined1; typedef u16 undefined2; typedef u32 undefined4; typedef u64 undefined8;
typedef u8 undefined; typedef u32 uint3;
typedef u64 (*code)();
#define CONCAT44(a, b) ((((u64)(u32)(a)) << 32) | (u32)(b))
extern s16 gBtlBossCameraAttackSet2Frames[];
extern RwV3d gBtlBossCameraAttackSet2StartPos[];
extern RwV3d gBtlBossCameraAttackSet2StartLook;
extern RwV3d gBtlBossCameraAttackSet2EndPos[];
extern RwV3d gBtlBossCameraAttackSet2EndLook;
extern void H_Maestro_StartPerEfect0(KwlnTask* task);
extern void H_Maestro_RequestEndPerEfect0(KwlnTask* task);
extern void H_Maestro_StartPerEfect1(KwlnTask* task);
extern s32 H_Maestro_GetPerEfect1EndFrame(KwlnTask* task);
extern u32 H_Maestro_IsPerEfect1PlayDone(KwlnTask* task);
extern void H_Maestro_RequestEndPerEfect1(KwlnTask* task);
extern u32 h_permixefcHasBtlEscEfectReachedHoldFrame(KwlnTask* task);
extern void h_permixefcReleaseBtlEscEfect(KwlnTask* task);
/* Old-style on purpose: retail passes the position array (stack.floats3) to bpRootSetSelectCursorPosition, which bp_root.c defines with no parameter. */
extern void bpRootSetSelectCursorPosition();
extern u32 btlActionShouldMoveToTarget(BtlAction* action);
extern u32 btlOrderRemoveActionAll(BtlAction* action);
extern s32 btlCameraUnitAnimFinished(BtlCamera* camera, BtlUnit* unit);
/* Old-style on purpose (measured, btlBossCameraInitStateCommand/btlBossCameraInitStateTarget nd 1 each): retail masks btlBossGetVoicePoseVariant's result to 16 bits where the u8 prototype of btlBoss.c masks to 8. */
extern u32 btlBossGetVoicePoseVariant();
/* Old-style on purpose: retail calls btlCameraUpdateStateSkillReciteP without the camera argument (the btlCamera.h prototype rejects that call). */
extern void btlCameraUpdateStateSkillReciteP();
extern void btlCameraUpdateStateAttackDownP(int camera);
/* The collector also writes selected and flags after count. */
typedef char BtlVoiceSelectionLayout[sizeof(BtlTargetSelection) == 0x40 &&
    offsetof(BtlTargetSelection, count) == 0x38 && offsetof(BtlTargetSelection, selected) == 0x3a &&
    offsetof(BtlTargetSelection, flags) == 0x3c ? 1 : -1];
extern u16 btlTargetGetGenusMask(BtlTarget* target);
extern void btlTargetRemoveUnitObstacle(BtlUnit* unit);
extern void btlTargetKillOrEndureUnit(BtlAction* action, u32 mode);
u32 btlBossCameraTryOwnFramesErebus(BtlCamera *camera);
u32 btlBossCameraTryReciteFramesErebus(BtlCamera *camera);
/* old-style split: datCalc.h declares s32 datCalcInFusionSpellIdRange(u16); the retail callers in this unit use the full result register (no andi), which a u8 return type would add (btlBossCameraInitStateSkillReciteP nd 0 -> 48) */
extern void FUN_004c6be0(float* out, const RwV3d* basis, void* source);
u32 btlVoiceUpdatePlayChannel4Packet(void* workData);
u32 btlVoiceCreatePlayPacket(u16 voiceId);
u32 btlVoiceUpdateLoadNavigatorBankPacket(void* workData);
u32 btlVoiceUpdatePlayChannelPacket(void* workData);
BtlVoiceCharSlot* btlAnalyzeFindOrAddCharSlot(BtlAction* action);
s16 btlVoiceGetVoiceCharId(BtlAction* action);
void btlVoiceInitPerEfect0Packet(void* workData);
u32 btlVoiceUpdatePerEfect0Packet(void* workData);
u32 btlVoiceUpdatePerEfect0PlayPacket(void* workData);
u32 btlVoiceUpdatePerEfect0EndPacket(void* workData);
void btlVoiceInitPerEfect1Packet(void* workData);
u32 btlVoiceUpdatePerEfect1Packet(void* workData);
u32 btlVoiceUpdatePerEfect1PlayPacket(void* workData);
u32 btlVoiceUpdatePerEfect1EndPacket(void* workData);
void btlVoiceInitPerEfect2Packet(void* workData);
u32 btlVoiceUpdatePerEfect2Packet(void* workData);
u32 btlVoiceUpdatePerEfect2EndPacket(void* workData);
BtlPacket* btlVoiceCreatePerEfect2EndPacket(void);
u32 btlVoiceUpdateDestroyPerEfect2Packet(void* work);
void btlVoiceInitMixRaidPacket(void* workData);
u32 btlVoiceUpdateMixRaidPacket(void* workData);
u32 btlVoiceUpdateMixRaidPlayPacket(void* workData);
void btlVoiceInitEscEfectPacket(void* workData);
u32 btlVoiceUpdateEscEfectPacket(void* workData);
u32 btlVoiceUpdateEscEfectPlayPacket(void* workData);
u32 btlVoiceUpdateEscEfectEndPacket(void* workData);
void btlVoiceSetSceneAction(BtlAction* action);
f32 btlBossCameraGetAttackFraming(BtlUnit* from,BtlUnit* to,RwV3d* fromPos,RwV3d* toPos);
void btlBossCameraBuildAttackFrames(BtlCamera* camera, float duration);
void btlBossCameraBuildSkillExecEcFrames(BtlCamera* camera);
int btlBossCheck1A0(void);
void btlBossVoiceScene1A1Init(BtlAction* action);
u32 btlBossVoiceScene1A1Update(BtlAction* action);
void btlBossVoiceScene1A4Char115Init(BtlAction* unused);
u32 btlBossVoiceScene1A4Char115Update(BtlAction* action);
void btlBossVoiceScene1A4BInit(BtlAction* unused);
u32 btlBossVoiceScene1A4BUpdate(BtlAction* action);
u32 btlBossVoiceScene1A4ChariotJusticeUpdate(BtlAction* action);
u32 btlBoss1A6UpdateRemoveFromTargetsPacket(void* data);
u32 btlBoss1A6UpdateAddToTargetsPacket(void* data);
void btlBossFindJointPairFacingTarget(s16 *outA, s16 *outB);
u32 btlBossVoiceScene1A6AttackStep(void* data);
void btlBossReset1A6AttackState(BtlAction* unused);
u32 btlBossVoiceScene1A6AttackUpdate(BtlAction* action);
void btlBossVoiceScene1A6Init(BtlAction* action);
u32 btlBossVoiceScene1A6Update(BtlAction* action);
void btlBossOnActionCreate1A7(BtlAction* action);
u32 btlBossGetMovePosition1A7(BtlAction* action,float *position);
void btlBossVoiceScene1A7Init(BtlAction* action);
u32 btlBossVoiceScene1A7Update(BtlAction* action);
void btlBossOnUnitLoad1A8(void);
int btlBossCheck1A8(void);
void btlBossUpdateUnit1A8(BtlUnit* unit);
u32 btlGetBossStateValue(void);
u32 btlBossUpdateDeactivateSummonerPacket(void* data);
u32 btlBoss1A8UpdateStatueOnPacket(void* data);
void btlBossSummonSceneAInit(BtlAction* action);
typedef struct
{
  u8 pad_00[0xe0];
  BtlAction *action;
  u8 pad_e4[0x2c];
  u16 mode;
  u8 pad_112[0xe];
  BtlUnit *unit;
  u16 animId;
} BtlVoiceCameraWork;

/* Apply a scripted boss camera key: look-at poses for its start and end points, run as a camera curve of key->duration / 30 seconds.
 * Camera only; no audio operation. */
static inline void btlBossCameraApplyKey(BtlBossCameraKey *key,
                                           BtlCameraKeyFrame *start, BtlCameraKeyFrame *end)
{
  f32 duration;

  btlCameraLookAtQuat(&start->rot, &key->startPos, &key->startAt,
               &gBtlAxisY);
  start->pos = key->startPos;
  btlCameraLookAtQuat(&end->rot, &key->endPos, &key->endAt,
               &gBtlAxisY);
  end->pos = key->endPos;
  duration = (f32)key->duration / 30.0f;
  btlMainCurveSetPoses(&gBtl->camera.curve, start, end, 1);
  btlCameraSetCurveDuration(&gBtl->camera, duration);
}

// FUN_002e2be0
BtlPacket* btlVoiceCreateRequestPacket(BtlAction* action, s32 index, s32 selectorArg0, s32 selectorArg1, s32 unused)
{
    BtlPacket* packet;
    BtlVoiceRequest* work;

    packet = btlPacketCreate(BTLVOICE_PACKET_UNK01, sizeof(BtlVoiceRequest));

    packet->updateFunc = btlVoiceUpdateRequestPacket;

    work = (BtlVoiceRequest*)packet->workData;

    work->action = action;
    work->index = index;
    work->arg0 = selectorArg0;
    work->arg1 = selectorArg1;
    work->unused0010 = unused;
    work->state = 0;

    return packet;
}

/* 2F battle runtime slice recovered from next_2f00_2fff_dump.c. */



 
 
 


// FUN_002e2c70
u32 btlVoiceUpdatePlayChannel4Packet(void* workData)
{
    u16 * work = workData;
  H_Snd_StartAfsTrack(gBtl->voicePlayback.bank,4,*work);
  return 1;
}

/* W367 pragma probe: opt_common_subs off nd 1127 -> 1122; on nd 1127; object 2100/2112. The loop-invariants + common-subs pair also measured nd1122. */
// FUN_002e2cb0
u32 btlVoiceCreatePlayPacket(u16 voiceId)

{
  BtlPacket* packet;

  packet = btlPacketCreate(BTLVOICE_PACKET_PLAY, 2);
  packet->updateFunc = btlVoiceUpdatePlayChannel4Packet;
  *(u16*)packet->workData = voiceId;
  return (u32)packet;
}

// FUN_002e2d00
void btlVoiceStartAnalyzeVoice(u16 voiceId)

{
  H_Snd_StartAfsTrack(gBtl->voicePlayback.navigatorBank,HSND_CHANNEL_VOICE,voiceId);
  return;
}

// FUN_002e2d40
void btlVoiceStopAnalyzeVoice(void)

{
  H_Snd_StopChannelFade(HSND_CHANNEL_VOICE,0,8);
  return;
}

/* Load the id-voice AFS archive v451001 (navigatorBank 4) or v452001 (navigatorBank 5) with H_Snd_CreateAfsLoadTask
 * (0x10a770) and poll the task unless the boot preload set gBtlVoiceAfsLoaded. Nothing plays here.
 * btlVoiceLoadAfs preloads v450001/v451001/v452001 into AFS partitions 3/4/5 at boot; SCENESET registers
 * the packets that check the preload. */
// FUN_002e2d70
u32 btlVoiceUpdateLoadNavigatorBankPacket(void* workData)
{
  BtlVoicePacketA03Work* work = workData;
  KwlnTask* task;
  u32 result;
  u16 code;

  if (work->state == 0) {
    if (work->useV452001 == 0) {
      code = 0x1c3;
    } else {
      code = 0x1c4;
    }
    switch (code) {
    case 0x1c3:
      gBtl->voicePlayback.navigatorBank = 4;
      break;
    case 0x1c4:
      gBtl->voicePlayback.navigatorBank = 5;
      break;
    }
    if (gBtlVoiceAfsLoaded == 0) {
      gBtl->voicePlayback.navigatorBuffer = 0;
      task = H_Snd_CreateAfsLoadTask(gBtl->btlTask,
                                    gBtl->voicePlayback.navigatorBank,
                                    gBtl->voicePlayback.navigatorBuffer,
                                    2, code, 1);
    } else {
      task = NULL;
    }
    work->streamTask = task;
    work->state = 1;
  }
  if (work->streamTask != NULL) {
    if ((gBtl->voicePlayback.navigatorLoadFlags & BTLVOICE_PLAYBACK_NAVIGATOR_TASK_FINISHED) != 0) {
      result = 1;
    } else if (H_Snd_PollAndDestroyCompletedAfsLoad(work->streamTask) != 0) {
      gBtl->voicePlayback.navigatorLoadFlags =
          gBtl->voicePlayback.navigatorLoadFlags | BTLVOICE_PLAYBACK_NAVIGATOR_TASK_FINISHED;
      result = 1;
    } else {
      result = 0;
    }
    return result != 0;
  }
  return 1;
}

// FUN_002e2ec0
BtlPacket* btlVoiceCreateLoadNavigatorBankPacket(u16 voiceId)
{
  BtlPacket* packet;
  BtlVoicePacketA03Work* work;

  packet = btlPacketCreate(BTLVOICE_PACKET_LOAD_NAVIGATOR_BANK, sizeof(BtlVoicePacketA03Work));
  packet->flags &= ~BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE;
  packet->updateFunc = btlVoiceUpdateLoadNavigatorBankPacket;
  work = (BtlVoicePacketA03Work*)packet->workData;
  work->useV452001 = voiceId;
  work->streamTask = NULL;
  work->state = 0;
  return packet;
}

/* Removing this loses btlBossEnemyDead1A9 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002e2f20
void btlVoiceUpdateNoop(void)

{
  return;
}
// FUN_002e2f30
void btlVoiceInit(void)

{
  memset(&gBtl->voicePlayback, 0, sizeof(gBtl->voicePlayback));
  gBtl->voicePlayback.bank = 3;
  gBtl->voicePlayback.navigatorBank = 0;
  gSndBgmVoiceDuck = 1;
  return;
}

// FUN_002e2f80
void btlVoiceFreePlaybackBuffers(void)
{
  void* handle;

  handle = gBtl->voicePlayback.buffer;
  if (handle != 0) {
    RwFree(handle);
    gBtl->voicePlayback.buffer = 0;
    gBtl->voicePlayback.flags &= ~BTLVOICE_PLAYBACK_ACTION_BANK_READY;
  }
  handle = gBtl->voicePlayback.navigatorBuffer;
  if (handle != 0) {
    RwFree(handle);
    gBtl->voicePlayback.navigatorBuffer = 0;
    gBtl->voicePlayback.navigatorLoadFlags &= ~BTLVOICE_PLAYBACK_NAVIGATOR_TASK_FINISHED;
  }
  gSndBgmVoiceDuck = 0;
}

/* Removing this loses btlBossEnemyDead1AA (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002e3010
u32 btlVoiceUpdatePlayChannelPacket(void* workData)
{
    BtlVoicePacketA04Work* work = workData;
  s32 status;

  if (work->state == 0) {
    H_Snd_StartAfsTrack(work->bank,work->channel,work->voiceId);
    work->state = 1;
  }
  if ((work->flags & 1) != 0) {
    status = H_Snd_IsAuxStreamActive((s16)work->channel);
    if (status == 1) {
      return 0;
    }
  }
  return 1;
}
// FUN_002e30a0
BtlPacket* btlVoiceCreatePlayChannelPacket(u16 bank, u16 channel, u16 voiceId, u16 flags)
{
  BtlPacket* packet;
  BtlVoicePacketA04Work* work;

  packet = btlPacketCreate(BTLVOICE_PACKET_PLAYCHANNEL, sizeof(BtlVoicePacketA04Work));
  packet->updateFunc = btlVoiceUpdatePlayChannelPacket;
  work = (BtlVoicePacketA04Work*)packet->workData;
  work->bank = bank;
  work->channel = channel;
  work->voiceId = voiceId;
  work->flags = flags;
  work->state = 0;
  return packet;
}

#pragma push
#pragma opt_loop_invariants on
/* measured: btlAnalyzeFindOrAddCharSlot loop invariants on takes the unit from nd 217 to 19 edit instructions (the -1 and the gBtl base stay in registers); no `slot` pointer in the first loop and the action's unit read before `freeSlot = NULL` close it to 0. */
/* Removing this loses btlBossEnemyDead1AB (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002e3120
BtlVoiceCharSlot* btlAnalyzeFindOrAddCharSlot(BtlAction* action)
{
    BtlVoiceCharSlot* slot;
    BtlVoiceCharSlot* freeSlot;
    BtlUnit* unit;
    s8 genus;
    s8 slotGenus;
    u32 id;
    u16 i;
    u16 j;

    for (i = 0; i < 12U; i++) {
        slotGenus = gBtl->enemySlots[i].genus;
        if (slotGenus != -1) {
            id = gBtl->enemySlots[i].id;
            for (unit = gBtl->unitLists[slotGenus].tail; unit != NULL; unit = unit->prev) {
                if (unit->datUnit != NULL && id == unit->datUnit->id2) {
                    break;
                }
            }
            if (unit == NULL) {
                gBtl->enemySlots[i].genus = -1;
                gBtl->enemySlots[i].id = 0;
            }
        }
    }

    unit = action->unit;
    freeSlot = NULL;
    genus = unit->genus;
    id = unit->datUnit->id2;
    for (j = 0; j < 12U; j++) {
        slot = &gBtl->enemySlots[j];
        slotGenus = gBtl->enemySlots[j].genus;
        if (slotGenus == genus && gBtl->enemySlots[j].id == id) {
            return slot;
        }
        if (freeSlot == NULL && slotGenus == -1) {
            freeSlot = slot;
        }
    }
    memset(freeSlot, 0, sizeof(BtlVoiceCharSlot));
    freeSlot->genus = genus;
    freeSlot->id = id;
    return freeSlot;
}
#pragma pop
// FUN_002e32a0
void btlAnalyzeMarkElementKnown(BtlAction* action, BtlAction* target, u16 skillId)
{
  s16 index;
  BtlVoiceUnitEntry* entry;

  if (target->unit->genus == UNIT_GENUS_EC) {
    entry = (BtlVoiceUnitEntry*)btlAnalyzeFindOrAddCharSlot(target);
    index = datCalcGetSkillAttribute(action->unit->datUnit, skillId);
    if ((index != -1) && (index < 10)) {
      datSetAffinityKnown(entry->charId, index, 1);
    }
  }
}

// FUN_002e3350
u32 btlAnalyzeIsElementKnown(BtlAction* action,s16 element)
{
  BtlUnit* unit;
  BtlVoiceCharSlot* entry;
  u32 result;

  unit = action->unit;
  if (unit->genus != UNIT_GENUS_EC) {
    result = 1;
  }
  else {
    entry = btlAnalyzeFindOrAddCharSlot(action);
    if (!((element != -1) && (element < 10))) {
      result = 1;
    }
    else if (element == 7) {
      result = 1;
    }
    else {
      result = datIsAffinityKnown(entry->id,element);
    }
  }
  return result;
}

/* Return the id of the voice set a unit speaks with (-1 when none). */
// FUN_002e33f0
s16 btlVoiceGetVoiceCharId(BtlAction* action)
{
    BtlUnit* unit;

    unit = action->unit;
    if (unit->genus == UNIT_GENUS_EC)
    {
        switch (unit->charId)
        {
        case CHAR_TAKAYA:
        case CHAR_TAKAYA_110: return 0xf;
        case CHAR_JIN:
        case CHAR_JIN_10F: return 0x10;
        case CHAR_CHIDORI: return 0x11;
        case CHAR_ELIZABETH: return 0x67;
        case CHAR_METIS: return 0xe9;
        case CHAR_0EA: return 0xea;
        case CHAR_AKIHIKO: return 7;
        case CHAR_KEN: return 8;
        case CHAR_JUNPEI: return 5;
        case CHAR_KOROMARU: return 10;
        case CHAR_YUKARI: return 2;
        case CHAR_MITSURU: return 4;
        default: return -1;
        }
    }
    return unit->charId;
}



// FUN_002e3560
void btlVoiceInitPerEfect0Packet(void* workData)
{
    u16 * work = workData;
  KwlnTask* movie;
  
  movie = H_Maestro_CreatePerEfect0DrawTask(gBtl->btlTask,*work,work[1]);
  gBtl->battleEffectDrawTask = movie;
  return;
}

// FUN_002e35a0
u32 btlVoiceUpdatePerEfect0Packet(void* workData)
{
  s32 status;
  
  status = H_Maestro_IsPerEfect0Ready(gBtl->battleEffectDrawTask);
  return status == 1;
}

// FUN_002e35d0
BtlPacket* btlVoiceCreatePerEfect0Packet(u16 cutInCharId,u16 personaId)
{
  BtlPacket* packet;
  BtlVoicePacketC00Work* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT0,sizeof(BtlVoicePacketC00Work));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->initFunc = btlVoiceInitPerEfect0Packet;
  packet->updateFunc = btlVoiceUpdatePerEfect0Packet;
  work = (BtlVoicePacketC00Work*)packet->workData;
  work->arg0 = cutInCharId;
  work->arg1 = personaId;
  work->state = 0;
  return packet;
}

// FUN_002e3650
u32 btlVoiceUpdatePerEfect0PlayPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  s32 endFrame;

  if (work->state == 0) {
    H_Maestro_StartPerEfect0(gBtl->battleEffectDrawTask);
    work->state = 1;
  }
  else {
    endFrame = H_Maestro_GetPerEfect0EndFrame(gBtl->battleEffectDrawTask,0);
    if (endFrame <= work->frame + 0x1b) {
      return 1;
    }
  }
  work->frame++;
  return 0;
}
// FUN_002e36f0
BtlPacket* btlVoiceCreatePerEfect0PlayPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT0PLAY,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdatePerEfect0PlayPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}

// FUN_002e3740
u32 btlVoiceUpdatePerEfect0EndPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  s32 endFrame;

  if (work->state == 0) {
    H_Maestro_RequestEndPerEfect0(gBtl->battleEffectDrawTask);
    work->state = 1;
  }
  else {
    endFrame = H_Maestro_GetPerEfect0EndFrame(gBtl->battleEffectDrawTask,1);
    if (endFrame <= work->frame) {
      gBtl->battleEffectDrawTask = 0;
      return 1;
    }
  }
  work->frame++;
  return 0;
}
// FUN_002e37e0
BtlPacket* btlVoiceCreatePerEfect0EndPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT0END,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdatePerEfect0EndPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}

// FUN_002e3830
void btlVoiceInitPerEfect1Packet(void* workData)
{
    u16 * work = workData;
  KwlnTask* movie;
  
  movie = H_Maestro_CreatePerEfect1DrawTask(gBtl->btlTask,*work);
  gBtl->battleEffectDrawTask = movie;
  return;
}

// FUN_002e3870
u32 btlVoiceUpdatePerEfect1Packet(void* workData)
{
  s32 status;
  
  status = H_Maestro_IsPerEfect1Ready(gBtl->battleEffectDrawTask);
  return status == 1;
}

// FUN_002e38a0
BtlPacket* btlVoiceCreatePerEfect1Packet(u16 charId)
{
  BtlPacket* packet;
  BtlVoicePacketC03Work* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT1,sizeof(BtlVoicePacketC03Work));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->initFunc = btlVoiceInitPerEfect1Packet;
  packet->updateFunc = btlVoiceUpdatePerEfect1Packet;
  work = (BtlVoicePacketC03Work*)packet->workData;
  work->charId = charId;
  return packet;
}

// FUN_002e3900
u32 btlVoiceUpdatePerEfect1PlayPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  if (work->state == 0) {
    H_Maestro_StartPerEfect1(gBtl->battleEffectDrawTask);
    work->state = 1;
  }
  else {
    if (H_Maestro_IsPerEfect1PlayDone(gBtl->battleEffectDrawTask) != 0) {
      return 1;
    }
  }
  work->frame++;
  return 0;
}

// FUN_002e3990
BtlPacket* btlVoiceCreatePerEfect1PlayPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT1PLAY,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdatePerEfect1PlayPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}

// FUN_002e39e0
u32 btlVoiceUpdatePerEfect1EndPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  s32 endFrame;

  if (work->state == 0) {
    H_Maestro_RequestEndPerEfect1(gBtl->battleEffectDrawTask);
    work->state = 1;
    work->frame = H_Maestro_GetPerEfect1Frame(gBtl->battleEffectDrawTask);
  }
  else {
    endFrame = H_Maestro_GetPerEfect1EndFrame(gBtl->battleEffectDrawTask);
    if (endFrame <= work->frame) {
      gBtl->battleEffectDrawTask = 0;
      return 1;
    }
  }
  work->frame++;
  return 0;
}

// FUN_002e3a90
BtlPacket* btlVoiceCreatePerEfect1EndPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT1END,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdatePerEfect1EndPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}

/* Removing this loses btlBossEnemyDead1AD (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002e3ae0
void btlVoiceInitPerEfect2Packet(void* workData)
{
    const u32* cue = workData;
  KwlnTask* movie;
  
  movie = h_perefect2CreatePerEfect2DrawTask(gBtl->btlTask,cue);
  gBtl->perEfect2DrawTask = movie;
  return;
}
// FUN_002e3b20
u32 btlVoiceUpdatePerEfect2Packet(void* workData)
{
  s32 status;
  
  status = h_perefect2IsPerEfect2Ready(gBtl->perEfect2DrawTask);
  return status == 1;
}

// FUN_002e3b50
BtlPacket* btlVoiceCreatePerEfect2Packet(u32 firstCharId,u32 secondCharId,u32 thirdCharId)
{
  BtlPacket* packet;
  BtlVoicePacketC06Work* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT2,sizeof(BtlVoicePacketC06Work));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->initFunc = btlVoiceInitPerEfect2Packet;
  packet->updateFunc = btlVoiceUpdatePerEfect2Packet;
  work = (BtlVoicePacketC06Work*)packet->workData;
  work->arg0 = firstCharId & 0xffff;
  work->arg1 = secondCharId & 0xffff;
  work->arg2 = thirdCharId & 0xffff;
  work->state = 0;
  return packet;
}

// FUN_002e3be0
u32 btlVoiceUpdatePerEfect2EndPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  s32 endFrame;

  if (work->state == 0) {
    h_perefect2StartPerEfect2(gBtl->perEfect2DrawTask);
    work->state = 1;
  }
  else {
    endFrame = h_perefect2GetPerEfect2EndFrame(gBtl->perEfect2DrawTask);
    if (endFrame <= work->frame + 0xc) {
      gBtl->perEfect2DrawTask = 0;
      return 1;
    }
  }
  work->frame++;
  return 0;
}

/* Removing this loses btlBossVoiceScene1ADSkill157Init (MATCH nd0 -> MISMATCH nd46) - measured W161. */
// FUN_002e3c80
BtlPacket* btlVoiceCreatePerEfect2EndPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_PEREFECT2END,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdatePerEfect2EndPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  return packet;
}
// FUN_002e3cd0
u32 btlVoiceUpdateDestroyPerEfect2Packet(void* work)

{
  kwlnTaskDestroyWithHierarchy(gBtl->perEfect2DrawTask);
  gBtl->perEfect2DrawTask = 0;
  return 1;
}

// FUN_002e3d10
BtlPacket* btlVoiceCreateEndMovie2Packet(void)
{
  BtlPacket* packet;

  packet = btlPacketCreate(BTLMOVIE_PACKET_ENDMOVIE2,0);
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdateDestroyPerEfect2Packet;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}

// FUN_002E3D50
void btlVoiceInitMixRaidPacket(void* workData)
{
    BtlVoicePacketC09Work* work = workData;
    KwlnTask* playbackTask;
    s32 skillId;
    const DatCalcRecipeRow* entries;
    u32 personaIds[2];

    entries = gDatFusionSpellRecipes;
    skillId = work->fusionSkillId;
    personaIds[0] = entries[skillId - 0x110].first;
    personaIds[1] = entries[skillId - 0x110].second;
    playbackTask = h_permixefcCreatePerEfcMixraidDrawTask(gBtl->btlTask, skillId, personaIds);
    gBtl->battleEffectDrawTask = playbackTask;
}

/* Removing this loses btlBossEnemyDead1AE (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002e3db0
u32 btlVoiceUpdateMixRaidPacket(void* workData)
{
  s32 status;
  
  status = h_permixefcIsPerEfcMixraidReady(gBtl->battleEffectDrawTask);
  return status == 1;
}
// FUN_002e3de0
BtlPacket* btlVoiceCreateMixRaidPacket(u16 sourceCharId,u16 fusionSkillId)
{
  BtlPacket* packet;
  BtlVoicePacketC09Work* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_MIXRAID,sizeof(BtlVoicePacketC09Work));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->initFunc = btlVoiceInitMixRaidPacket;
  packet->updateFunc = btlVoiceUpdateMixRaidPacket;
  work = (BtlVoicePacketC09Work*)packet->workData;
  work->sourceCharId = sourceCharId;
  work->fusionSkillId = fusionSkillId;
  return packet;
}

/* Update of the mix raid play packet: start the movie and wait for 30 frames. */
// FUN_002e3e60
u32 btlVoiceUpdateMixRaidPlayPacket(void* workData)
{
    BtlVoicePacketC0AWork* work = workData;
    if (work->frame == 0)
    {
        h_permixefcStartPerEfcMixraid(gBtl->battleEffectDrawTask);
    }
    else
    {
        switch (kwlnTaskGetState(
            gBtl->battleEffectDrawTask))
        {
            case KWLNTASK_STATE_STAGED:
                break;
            case KWLNTASK_STATE_RUNNING:
                if (h_permixefcGetPerEfcMixraidFrame(
                        gBtl->battleEffectDrawTask) >= 30)
                {
                    gBtl->battleEffectDrawTask = 0;
                    return 1;
                }
                break;
        }
    }

    work->frame++;
    return 0;
}

/* Removing this loses btlBossEnemyDead1AF (MATCH nd0 -> MISMATCH nd12) - measured W161. */
// FUN_002e3f20
BtlPacket* btlVoiceCreateMixRaidPlayPacket(void)
{
    BtlPacket* packet;
    BtlVoicePacketC0AWork* work;

    packet = btlPacketCreate(BTLMOVIE_PACKET_MIXRAIDPLAY, sizeof(BtlVoicePacketC0AWork));
    packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
    packet->updateFunc = btlVoiceUpdateMixRaidPlayPacket;
    work = (BtlVoicePacketC0AWork*)packet->workData;
    work->frame = 0;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}
// FUN_002e3f70
void btlVoiceInitEscEfectPacket(void* workData)
{
    u16 * work = workData;
  KwlnTask* movie;
  
  movie = h_permixefcCreateBtlEscEfectDrawTask(gBtl->btlTask,*work);
  gBtl->battleEffectDrawTask = movie;
  return;
}

// FUN_002e3fb0
u32 btlVoiceUpdateEscEfectPacket(void* workData)
{
  s32 status;
  
  status = h_permixefcIsBtlEscEfectReady(gBtl->battleEffectDrawTask);
  return status == 1;
}

/* Removing this loses btlBossEnemyDead1B0 (MATCH nd0 -> MISMATCH nd12) - measured W161. */
// FUN_002e3fe0
BtlPacket* btlVoiceCreateEscEfectPacket(u16 charId)
{
  BtlPacket* packet;
  BtlVoicePacketC0BWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_ESCEFECT,sizeof(BtlVoicePacketC0BWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->initFunc = btlVoiceInitEscEfectPacket;
  packet->updateFunc = btlVoiceUpdateEscEfectPacket;
  work = (BtlVoicePacketC0BWork*)packet->workData;
  work->charId = charId;
  return packet;
}
// FUN_002e4040
u32 btlVoiceUpdateEscEfectPlayPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  if (work->state == 0) {
    h_permixefcStartBtlEscEfect(gBtl->battleEffectDrawTask);
    work->state = 1;
  }
  else {
    if (h_permixefcHasBtlEscEfectReachedHoldFrame(gBtl->battleEffectDrawTask) != 0) {
      return 1;
    }
  }
  work->frame++;
  return 0;
}

// FUN_002e40d0
BtlPacket* btlVoiceCreateEscEfectPlayPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_ESCEFECTPLAY,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdateEscEfectPlayPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  return packet;
}

// FUN_002e4120
u32 btlVoiceUpdateEscEfectEndPacket(void* workData)
{
    BtlVoicePacketWaitWork* work = workData;
  s32 endFrame;

  if (work->state == 0) {
    h_permixefcReleaseBtlEscEfect(gBtl->battleEffectDrawTask);
    work->state = 1;
    work->frame = h_permixefcGetBtlEscEfectFrame(gBtl->battleEffectDrawTask);
  }
  else {
    endFrame = h_permixefcGetBtlEscEfectEndFrame(gBtl->battleEffectDrawTask);
    if (endFrame <= work->frame) {
      gBtl->battleEffectDrawTask = 0;
      return 1;
    }
  }
  work->frame++;
  return 0;
}

// FUN_002e41d0
BtlPacket* btlVoiceCreateEscEfectEndPacket(void)
{
  BtlPacket* packet;
  BtlVoicePacketWaitWork* work;

  packet = btlPacketCreate(BTLMOVIE_PACKET_ESCEFECTEND,sizeof(BtlVoicePacketWaitWork));
  packet->flags &= ~(BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE | BTLPACKET_FLAG_10);
  packet->updateFunc = btlVoiceUpdateEscEfectEndPacket;
  work = (BtlVoicePacketWaitWork*)packet->workData;
  work->state = 0;
  work->frame = 0;
  return packet;
}

// FUN_002e4220
void btlVoiceQueueScene(void (*initFunc)(BtlAction* action), u32 (*updateFunc)(BtlAction* action), BtlAction* action)

{
  gBtl->voiceInitFunc = initFunc;
  gBtl->voiceUpdateFunc = updateFunc;
  gBtl->voiceAction = action;
  return;
}

// FUN_002e4240
void btlVoiceSetSceneAction(BtlAction* action)

{
  gBtl->voiceAction = action;
  return;
}

// FUN_002e4250
u32 btlVoiceHasQueuedScene(void)

{
  u32 pending;
  
  if ((gBtl->voiceInitFunc != 0) ||
      (gBtl->voiceUpdateFunc != 0)) {
    pending = 1;
  }
  else {
    pending = 0;
  }
  return pending;
}

// FUN_002e4290
u32 btlVoiceStartBattleStartEvent(BtlAction* action)
{
  return btlBossStartScriptProcedure(action, 0);
}


/* Poll for the BTLSTART boss event: whether the shared AI_EVENT script task is still running (btlBossIsEventTaskRunning also clears a stale
 * task pointer once the task is gone). The phase is only the caller's context (btlMain, at battle start); the poll is not specific to the
 * event kind. */
// FUN_002e42c0
u32 btlVoicePollBossEventAtBattleStart(void)
{
  return btlBossIsEventTaskRunning();
}
/* ACTSTART is an encounter event intercept, not the charId decision table. The encounter lookup selects
 * the procedure and the action list head supplies its user data. btlTargetSpawnActionProc is a separate
 * action-procedure packet. */
// FUN_002e42e0
s32 btlVoiceStartActionStartEvent(BtlAction* action)
{
  return btlBossStartScriptProcedure(action, 1);
}

/* Removing this loses btlBossEnemyDead1B4 (MATCH nd0 -> MISMATCH nd12) - measured W296. */
/* Poll for the ACTSTART boss event: the same shared AI_EVENT task check as btlVoicePollBossEventAtBattleStart, called by btlAction at the
 * start of an action; the phase is caller context, not a type check. */
// FUN_002e4310
u32 btlVoicePollBossEventAtActionStart(void)
{
  return btlBossIsEventTaskRunning();
}
// FUN_002e4330
u32 btlVoiceStartActionEndEvent(BtlAction* action)

{
  void (*callback)(BtlAction* action);

  if (btlBossHasEventTask() == 0) {
    callback = gBtl->voiceInitFunc;
    if (callback != NULL) {
      callback(gBtl->voiceAction);
      return 1;
    }
  }
  return btlBossStartScriptProcedure(action, 2);
}

// FUN_002e43a0
u32 btlVoiceUpdateActionEndEvent(void)

{
  u32 (*callback)(BtlAction* action);
  s32 result;

  result = 0;
  if (btlBossHasEventTask() == 0) {
    callback = gBtl->voiceUpdateFunc;
    if (callback != NULL) {
      result = callback(gBtl->voiceAction);
      if (result == 0) {
        gBtl->voiceInitFunc = 0;
        gBtl->voiceUpdateFunc = 0;
        gBtl->voiceAction = 0;
      }
    }
  }
  if (result == 0) {
    result = btlBossIsEventTaskRunning();
  }
  return result;
}

// FUN_002e4430
u32 btlSkillGetUnusableReasonCommand(BtlAction* action, s32 skillId, u32 unusedItemMode)
{
    BtlSkillData* entry;
    u32 value;
    BtlTargetSelection target;
    if (skillId < 1)
        return 0;
    entry = &gBtlSkillTable[skillId];
    if ((entry->flags & BTL_SKILL_FLAG_CHECK_USEFUL) == 0)
        return 0;
    value = entry->targetStatusExclusionMask;
    btlTargetSelectionCollectUnits(action, &target, entry->targetKind, entry->targetFilterFlags, value);
    if (target.count == 0)
        return 2;
    switch (gBtlSkillTable[skillId].specialRule)
    {
    case BTL_SKILL_RULE_TRAFURI:
        if (btlCond_ESCAPE(action, 0) == 0)
            return 6;
        break;
    }
    return 0;
}
/* Reason code why a skill is useless on the selected targets (buffs already active, no effect), 0 when usable. */
// FUN_002e4520
u32 btlSkillGetUnusableReasonTargets(BtlAction* action, u32 skillId, u32 value)
{
    BtlSkillData* skill;
    u32 i;
    u32 flags;
    u32 j;
    u32 bit;
    s32 ok;

    if ((s32)skillId <= 0) {
        return 0;
    }
    skill = &gBtlSkillTable[(s32)skillId];
    if ((skill->flags & BTL_SKILL_FLAG_CHECK_USEFUL) == 0) {
        return 0;
    }
    flags = skill->buffMask;
    if (((flags & 0x3ffffff) != 0) && ((flags & 0xfc000000) == 0)) {
        for (i = 0; i < 0x20; i++) {
            bit = 1 << i;
            if ((flags & bit) != 0) {
                j = 0;
                while (j < action->target.targetedCount) {
                    ok = datCalcHasBuffStates((*(BtlAction**)(action->target.targetedActions + j))->unit->datUnit, bit);
                    if (ok == 0) break;
                    j++;
                }
                if (j != action->target.targetedCount) break;
            }
        }
        if (i == 0x20) {
            if ((flags & 0x3000) != 0) {
                return 5;
            }
            return 3;
        }
    }
    flags = 0;
    while (flags < action->target.targetedCount) {
        ok = datCalcGetSkillNoEffectMask(skillId, action->unit->datUnit,
                          (*(BtlAction**)(action->target.targetedActions + flags))->unit->datUnit, value);
        if (ok == 0 || ok == 0xffff) break;
        flags++;
    }
    if (flags == action->target.targetedCount) {
        return 4;
    }
    return 0;
}

// FUN_002e4720
u32 btlSkillGetUnusableMessageId(u16 id)

{
  switch (id) {
  case BTL_SKILL_UNUSABLE_NO_TARGET:
    return BTLMSG_NO_TARGET;
  case BTL_SKILL_UNUSABLE_ALREADY_ACTIVE:
    return BTLMSG_ALREADY_ACTIVE;
  case BTL_SKILL_UNUSABLE_LIMIT_REACHED:
    return BTLMSG_LIMIT_REACHED;
  case BTL_SKILL_UNUSABLE_NOT_NECESSARY:
    return BTLMSG_UNNECESSARY;
  case BTL_SKILL_UNUSABLE_NOT_NOW:
    return BTLMSG_NOT_NOW;
  case BTL_SKILL_UNUSABLE_NO_EFFECT:
    return BTLMSG_NO_EFFECT;
  default:
    return 0;
  }
}

/* `options` is never read: the call at 002d74ec (btlTargetCalcActionResults) sets $a2 from the action's option word. */
// FUN_002e47a0
u32 btlSkillGetAllTargetsBuffReason(BtlAction* action, s32 skillId, u32 options)
{
    BtlSkillData* entry;
    u32 flags;
    u32 i;
    u32 j;
    u32 bit;

    if (skillId < 1)
        return 0;
    entry = &gBtlSkillTable[skillId];
    if ((entry->flags & BTL_SKILL_FLAG_CHECK_USEFUL) == 0)
        return 0;
    flags = entry->buffMask;
    if (((flags & 0x3ffffff) != 0) && ((flags & 0xfc000000) == 0))
    {
        for (i = 0; i < 0x20; i++)
        {
            bit = 1 << i;
            if ((flags & bit) != 0)
            {
                for (j = 0; j < action->target.targetedCount; j++)
                {
                    if (datCalcHasBuffStates((*(BtlAction**)(action->target.targetedActions + j))->unit->datUnit, bit) == 0)
                        break;
                }
                if (j != action->target.targetedCount)
                    break;
            }
        }
        if (i == 0x20)
        {
            if ((flags & 0x3000) != 0)
                return 7;
            return 3;
        }
    }
    return 0;
}

/* Reason code when the acting unit already has the skill's buffs. */
// FUN_002e4910
u32 btlSkillGetTargetBuffReason(BtlAction* action, s32 skillId, u32 value)
{
    BtlSkillData* entry;
    u32 flags;
    u32 bit;
    u32 i;

    if (skillId < 1)
        return 0;
    entry = &gBtlSkillTable[skillId];
    if ((entry->flags & BTL_SKILL_FLAG_CHECK_USEFUL) == 0)
        return 0;
    flags = entry->buffMask;
    if (((flags & 0x3ffffff) != 0) && ((flags & 0xfc000000) == 0))
    {
        for (i = 0; i < 0x20; i++)
        {
            bit = 1 << i;
            if (((flags & bit) != 0) &&
                (datCalcHasBuffStates(action->unit->datUnit, bit) == 0))
            {
                break;
            }
        }
        if (i == 0x20)
        {
            if ((flags & 0x3000) != 0)
                return 7;
            return 3;
        }
    }
    return 0;
}

// FUN_002e4a30
void btlBossCameraInitStateMoveSet2(void)
{
}

extern void btlCameraBuildTargetOnlyFrames(BtlCamera* camera, f32 first, f32 secondScale);
/* The no-action, party and enemy checks of the close view: retail inlines them, each early return branching to the
 * shared exit of btlBossCameraInitStateSkillReciteP. */
static inline u32 btlCameraGetCloseView(BtlAction* action)
{
    if (action == NULL)
    {
        return 1;
    }

    if (action->unit->genus == UNIT_GENUS_PC)
    {
        switch (gBtl->camera.stateHistory[0])
        {
            case BTLCAMERA_STATE_COMMAND:
            case BTLCAMERA_STATE_TARGET:
                return 0;
        }
    }
    else
    {
        switch (gBtl->camera.stateHistory[0])
        {
            case BTLCAMERA_STATE_MOVETARGET:
            case BTLCAMERA_STATE_RESET:
                return 0;
        }
    }

    return 1;
}

/* measured: the camera-state tests of the close view are `switch`es (retail dispatches `beq 0x1c / beq 0x1d / b` and a one-case switch on the OWN state); with `if` chains 25 edits, with the switches 8, and 0 with `1.25f * floorY` written twice (a `distance` temporary is CSEd away). No pragma is needed. */
// FUN_002e4a40
void btlBossCameraInitStateOwn(BtlCamera* camera)
{
    f32 radius;
    f32 distance;
    f32 floorY;
    RwV3d party;
    RwV3d center;
    RwV3d aim;
    RwV3d direction;
    RwV3d scaled;
    BtlCameraKeyFrame frames[2];
    BtlAction* action;
    BtlUnit* unit;
    s32 canClose;

    action = camera->action;
    canClose = btlCameraGetCloseView(action);
    unit = action->unit;
    radius = unit->sphereRadius * unit->scale;
    switch (gBtl->camera.stateHistory[0]) {
    case BTLCAMERA_STATE_OWN:
        if (gBtl->bossCameraOwnActionId == action->id) {
            if (gBtl->bossCameraOwnGeometryApplied != 0) {
                btlCameraSetupActionGeometry(action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS);
            }
            return;
        }
        break;
    }
    gBtl->bossCameraOwnActionId = action->id;
    gBtl->bossCameraOwnGeometryApplied = 0;
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    if (unit->genus == UNIT_GENUS_PC) {
        btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 1, &party, NULL, NULL, 1);
        btlUnitGetSphereWorldCenter(unit, &center);
        center.y = 0.0f;
        party.y = 0.0f;
        direction.x = center.x - party.x;
        direction.y = center.y - party.y;
        direction.z = center.z - party.z;
        distance = 0.65f * RwV3dNormalize(&direction, &direction);
        scaled.x = direction.x * distance;
        scaled.y = direction.y * distance;
        scaled.z = direction.z * distance;
        party.x += scaled.x;
        party.y += scaled.y;
        party.z += scaled.z;
        aim.x = center.x;
        /* Retail adds to the stack word at 0xA4 without storing it first (asm 0x2E4C54: lwc1 $f1, 0xA4($sp)). */
        aim.y += 0.45f * (unit->height * unit->scale);
        aim.z = center.z;
        btlCameraLookAtQuat(&frames[1].rot, &aim, &party, &gBtlAxisY);
        distance = 5.5f * radius / tanf(0.5f * camera->fovRad);
        direction.x = aim.x - party.x;
        direction.y = aim.y - party.y;
        direction.z = aim.z - party.z;
        RwV3dNormalize(&direction, &direction);
        scaled.x = direction.x * distance;
        scaled.y = direction.y * distance;
        scaled.z = direction.z * distance;
        frames[1].pos.x = aim.x + scaled.x;
        frames[1].pos.y = aim.y + scaled.y;
        frames[1].pos.z = aim.z + scaled.z;
    } else {
        if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_EREBUS && btlBossCameraTryOwnFramesErebus(camera) != 0) {
            return;
        }
        btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 1, &center, &floorY, NULL, 1);
        btlUnitGetAnimBoundsWorldCenter(unit, &party);
        frames[1].pos = frames[0].pos;
        if (frames[1].pos.y < 1.25f * floorY) {
            frames[1].pos.y = 1.25f * floorY;
        }
        btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &party, &gBtlAxisY);
    }
    if (!(btlTargetQuatAngle(&frames[0].rot, &frames[1].rot) <= gBtlVoiceFaceAngleLimit) && canClose == 1) {
        if (unit->genus == UNIT_GENUS_EC && datCalcEnemyHasTableFlag(unit->datUnit) != 0) {
            btlCameraBuildTargetOnlyFrames(camera, 2.25f, 2.0f);
        } else {
            btlCameraInitStateTargetOnly(camera);
        }
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS);
        gBtl->bossCameraOwnGeometryApplied = 1;
        return;
    }
    if (frames[0].pos.y < 25.0f) {
        frames[0].pos.y = 25.0f;
    }
    if (frames[1].pos.y < 25.0f) {
        frames[1].pos.y = 25.0f;
    }
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, canClose != 0 ? 2.5f : 1.25f);
}

/* 2E battle voice/runtime slice recovered from next_2e00_2eff_dump.c. */



/* Broad declarations in this block intentionally coexist with caller-local result-width aliases below. */
/* These spellings intentionally select different return widths at their respective call sites. */
// FUN_002E4F50
void btlBossCameraInitStateSkillReciteP(BtlCamera* camera)
{
    BtlAction* action;
    u32 closeView;

    action = camera->action;
    closeView = btlCameraGetCloseView(action);
    if (datCalcInFusionSpellIdRange(action->target.originalSpecificId) != 0)
        closeView = 1;
    btlCameraFrameAction(camera, closeView, 10, 10);
}

// FUN_002e5040
void btlBossCameraUpdateStateSkillReciteP(void)

{
  btlCameraUpdateStateSkillReciteP();
  return;
}

/* Slerp cache filled by FUN_004be310: the two quaternions scaled for the blend, the angle between them and a flag for the near-parallel case. */
typedef struct BtlVoiceQuatBlend
{
    RtQuat first;
    RtQuat second;
    f32 scalar;
    s32 flag;
} BtlVoiceQuatBlend;

extern void FUN_004be310(f32* first, f32* second, f32* cache);

/* The skill recitation camera for an enemy (non-PC) actor (btlAction selects the P variant for a party actor and this E variant otherwise).
 * Erebus first tries its scripted frames (btlBossCameraTryReciteFramesErebus). For an actor whose enemy-table flag is set and which may be
 * framed close (btlCameraGetCloseView) it builds a two-key slerped orbit around the actor (distance from its radius, a random side swing
 * and tilt; Takaya outside his first attack animation gets the wider fixed-yaw close-up). Every other actor takes the scripted boss key
 * (cameraKeysA, or the current pose when the close view is not allowed), so the fallback is not a pure distance rule.
 * measured: `yaw` is a conditional expression (an if/else leaves `b .+25` straight to the outer join, retail jumps to a join block first); the charId test is a switch whose `0x10b/0x110` case falls into `default` (one shared `closeUp = 0` block; an if/else or an `||` condition emits two). */
// FUN_002e5060
void btlBossCameraInitStateSkillReciteE(BtlCamera* camera)
{
    RwV3d offset;
    RwV3d forward;
    RwV3d focus;
    RwV3d center;
    RwV3d targetCenter;
    RwMatrix rotation;
    RtQuat quaternion;
    BtlCameraKeyFrame frames[2];
    BtlVoiceQuatBlend blend;
    BtlBossCameraKey* key;
    BtlAction* action;
    BtlUnit* unit;
    f32 farDistance;
    f32 nearDistance;
    f32 yaw;
    f32 pitch;
    f32 distance;
    f32 firstWeight;
    f32 secondWeight;
    f32 x;
    f32 xSquared;
    f32 r;
    f32 r2;
    f32 height;
    s32 canClose;
    s32 closeUp;
    s32 hasKey;

    if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_EREBUS && btlBossCameraTryReciteFramesErebus(camera) != 0) {
        return;
    }
    action = camera->action;
    canClose = btlCameraGetCloseView(action);
    unit = action->unit;
    btlUnitGetSphereWorldCenter(unit, &center);
    if (datCalcEnemyHasTableFlag(camera->action->unit->datUnit) != 0 && canClose == 1) {
        switch (unit->charId) {
        case CHAR_TAKAYA:
        case CHAR_TAKAYA_110:
            if ((s16)btlUnitGetCurrentAnimId(unit) != BTLUNIT_ANIM_ATTACK_1) {
                closeUp = 1;
                break;
            }
        default:
            closeUp = 0;
            break;
        }
        if (closeUp == 0) {
            center.y = 0.0f + center.y + 0.25f * (unit->height * unit->scale);
        }
        if (btlActionUsesSingleTargetKind(camera->action) != 0) {
            btlUnitGetSphereWorldCenter(camera->action->target.targetedActions[0]->unit, &targetCenter);
        } else {
            btlUnitGetGroupBounds(btlTargetGetGenusMask(&camera->action->target) & 0xffff, 1, &targetCenter, NULL, NULL, 1);
        }
        btlTargetBlendVectors(&quaternion, &center, &targetCenter);
        RtQuatTransformVectors(&forward, &gBtlAxisZ, 1, &quaternion);
        if (closeUp != 0) {
            farDistance = 2.75f * (unit->sphereRadius * unit->scale);
            nearDistance = 2.25f * (unit->sphereRadius * unit->scale);
        } else {
            farDistance = 2.1f * (unit->sphereRadius * unit->scale);
            nearDistance = 1.95f * (unit->sphereRadius * unit->scale);
        }
        if (closeUp != 0) {
            yaw = (effMiscRand(0) & 1) ? 30.0f : -30.0f;
        } else {
            switch (datCalcRand(3)) {
            case 0:
                yaw = 30.0f;
                break;
            case 1:
                yaw = -30.0f;
                break;
            default:
                yaw = 0.0f;
                break;
            }
        }
        if (closeUp != 0) {
            pitch = -40.0f;
        } else {
            switch (datCalcRand(3)) {
            case 0:
                pitch = 15.0f;
                break;
            case 1:
                pitch = -15.0f;
                break;
            default:
                pitch = 0.0f;
                break;
            }
        }
        RwMatrixRotate(&rotation, &gBtlAxisX, pitch, rwCOMBINEREPLACE);
        RwMatrixRotate(&rotation, &gBtlAxisY, yaw, rwCOMBINEPOSTCONCAT);
        RwV3dTransformVector(&offset, &forward, &rotation);
        distance = farDistance / tanf(gFloat1p2 * (0.5f * camera->fovRad));
        offset.x *= distance;
        offset.y *= distance;
        offset.z *= distance;
        focus.x = center.x;
        focus.y = center.y;
        focus.z = center.z;
        frames[0].pos.x = center.x + offset.x;
        frames[0].pos.y = center.y + offset.y;
        frames[0].pos.z = center.z + offset.z;
        btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &focus, &gBtlAxisY);
        distance = nearDistance / tanf(gFloat1p2 * (0.5f * camera->fovRad));
        offset.x = forward.x * distance;
        offset.y = forward.y * distance;
        offset.z = forward.z * distance;
        focus.x = center.x;
        focus.y = center.y;
        focus.z = center.z;
        frames[1].pos.x = center.x + offset.x;
        frames[1].pos.y = center.y + offset.y;
        frames[1].pos.z = center.z + offset.z;
        btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &focus, &gBtlAxisY);
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
        if (frames[0].pos.y < 25.0f) {
            frames[0].pos.y = 25.0f;
        }
        if (frames[1].pos.y < 25.0f) {
            frames[1].pos.y = 25.0f;
        }
        btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
        btlCameraSetCurveDuration(camera, 3.0f);
        return;
    }
    center.y = 0.0f + center.y - 0.1f * (unit->height * unit->scale);
    key = &gBtl->bossScriptData->cameraKeysA[datCalcRand(2)];
    if (canClose == 1) {
        btlCameraLookAtQuat(&frames[0].rot, &key->startPos, &key->startAt, &gBtlAxisY);
        frames[0].pos = key->startPos;
        hasKey = 1;
    } else {
        btlCameraKeyFrameCopy(&frames[0], &camera->pose);
        hasKey = 0;
    }
    btlCameraLookAtQuat(&frames[1].rot, &frames[0].pos, &center, &gBtlAxisY);
    frames[1].pos = frames[0].pos;
    FUN_004be310((f32*)&frames[0].rot, (f32*)&frames[1].rot, (f32*)&blend);
    firstWeight = 0.3f;
    secondWeight = 0.7f;
    if (blend.flag == 0) {
        x = firstWeight * blend.scalar;
        xSquared = x * x;
        r = (-2.505076e-08f) + 1.589691e-10f * xSquared;
        r = 2.7557314e-06f + xSquared * r;
        r = (-0.0001984127f) + xSquared * r;
        r = 0.008333334f + xSquared * r;
        r2 = (-0.16666667f) + xSquared * r;
        r = xSquared * x;
        firstWeight = r * r2 + x;
        x = secondWeight * blend.scalar;
        xSquared = x * x;
        r = (-2.505076e-08f) + 1.589691e-10f * xSquared;
        r = 2.7557314e-06f + xSquared * r;
        r = (-0.0001984127f) + xSquared * r;
        r = 0.008333334f + xSquared * r;
        r2 = (-0.16666667f) + xSquared * r;
        r = xSquared * x;
        secondWeight = r * r2 + x;
    }
    quaternion.imag.x = blend.first.imag.x * firstWeight;
    quaternion.imag.y = blend.first.imag.y * firstWeight;
    quaternion.imag.z = blend.first.imag.z * firstWeight;
    quaternion.imag.x = 0.0f + quaternion.imag.x + blend.second.imag.x * secondWeight;
    quaternion.imag.y = 0.0f + quaternion.imag.y + blend.second.imag.y * secondWeight;
    quaternion.imag.z = 0.0f + quaternion.imag.z + blend.second.imag.z * secondWeight;
    quaternion.real = blend.first.real * firstWeight + blend.second.real * secondWeight;
    frames[1].rot = quaternion;
    if (hasKey != 0) {
        mdlEffectStartCrossfade(BTL_CROSSFADE_SLOT);
    }
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 2.0f);
}

/* Frames the party/enemy pair for the camera (side-on framing); same-genus pairs use the boss presets. */
// FUN_002e58a0
void btlBossCameraInitStateMoveTarget(BtlCamera *camera)
{
    RwV3d firstCenter;
    RwV3d secondCenter;
    RwV3d lookAt;
    RwV3d anchor;
    RwV3d direction;
    RwV2d firstXZ;
    RwV2d projectedXZ;
    f32 sideXZ[2];
    struct CameraPosePair {
        BtlCameraKeyFrame first;
        BtlCameraKeyFrame second;
    };
    struct {
        RwV2d lookAtXZ;
        RwV2d anchorXZ;
        f32 perpendicular[2];
        RwV2d cameraSide;
        struct CameraPosePair poses;
    } geometry;
    struct CameraPosePair fixedPoses;
    BtlBossCameraKey *key;
    f32 side;
    f32 radius;
    f32 firstHeight;
    f32 secondHeight;
    f32 distance;
    f32 scale;
    f32 angle;
    f32 duration;
    BtlUnit *unit;
    BtlUnit *first;
    BtlUnit *second;
    BtlUnit *target;
    BtlAction **slot;
    u16 index;
    s32 reverseSide;
    s32 allowCut;
    s32 forceActorSide;

    if (camera->action != NULL) {
        unit = camera->action->unit;
        if (unit->genus == UNIT_GENUS_PC) {
            for (index = 0; index < camera->action->target.targetedCount; index++) {
                /* element pointer: retail adds the base first (matching-levers E.5) */
                slot = &camera->action->target.targetedActions[index];
                target = (*slot)->unit;
                if (target->genus == UNIT_GENUS_EC) {
                    btlUnitFaceTarget(target, &unit->pos);
                }
            }
        }
    }
    allowCut = btlCameraGetCloseView(camera->action);
    if (camera->action->unit->genus == UNIT_GENUS_PC) {
        first = camera->action->unit;
        second = camera->action->target.targetedActions[0]->unit;
        reverseSide = 0;
        forceActorSide = 1;
    } else {
        first = camera->action->target.targetedActions[0]->unit;
        second = camera->action->unit;
        reverseSide = 1;
        forceActorSide = 0;
    }
    if (first->genus == second->genus) {
        if (first->genus == UNIT_GENUS_PC) {
            btlBossCameraInitStateAll(camera);
        } else {
            btlBossCameraInitStateEnemyAll(camera);
        }
        return;
    }
    switch (gBtl->startInfo.enmUnits->encountId) {
    case BTLENCOUNT_EREBUS:
        if (first->genus == UNIT_GENUS_PC) {
            key = &gBtlEncounter1b4CameraKey;
            btlCameraLookAtQuat(&fixedPoses.first.rot, &key->startPos, &key->startAt, &gBtlAxisY);
            fixedPoses.first.pos = key->startPos;
            btlCameraLookAtQuat(&fixedPoses.second.rot, &key->endPos, &key->endAt, &gBtlAxisY);
            fixedPoses.second.pos = key->endPos;
            duration = (f32)key->duration / 30.0f;
            btlMainCurveSetPoses(&gBtl->camera.curve, &fixedPoses.first, &fixedPoses.second, 1);
            btlCameraSetCurveDuration(&gBtl->camera, duration);
            return;
        }
        break;
    }

    btlCameraKeyFrameCopy(&geometry.poses.first, &camera->pose);
    btlUnitGetGridSphereCenter(first, &firstCenter);
    btlUnitGetGridSphereCenter(second, &secondCenter);
    radius = first->sphereRadius * first->scale;
    firstHeight = (0.0f + firstCenter.y) + 0.5f * (first->height * first->scale);
    secondHeight = (0.0f + secondCenter.y) + 0.5f * (second->height * second->scale);
    direction.x = firstCenter.x - secondCenter.x;
    direction.y = firstCenter.y - secondCenter.y;
    direction.z = firstCenter.z - secondCenter.z;
    scale = 0.15f * RwV3dNormalize(&direction, &direction);
    lookAt.x = direction.x * scale;
    lookAt.y = direction.y * scale;
    lookAt.z = direction.z * scale;
    lookAt.x += secondCenter.x;
    lookAt.y += secondCenter.y;
    lookAt.z += secondCenter.z;
    geometry.cameraSide.x = camera->pose.pos.x - lookAt.x;
    geometry.cameraSide.y = camera->pose.pos.z - lookAt.z;
    RwV2dNormalize(&geometry.cameraSide, &geometry.cameraSide);
    geometry.perpendicular[0] = direction.z;
    geometry.perpendicular[1] = -direction.x;
    side = geometry.perpendicular[0] * geometry.cameraSide.x + geometry.perpendicular[1] * geometry.cameraSide.y;
    if (reverseSide == 0) {
        scale = 1.5f * radius;
    } else {
        scale = 2.5f * radius;
    }
    if (!(side < 0.0f)) {
        anchor.x = (0.0f + firstCenter.x) + direction.z * scale;
        anchor.z = (0.0f + firstCenter.z) - direction.x * scale;
    } else {
        anchor.x = (0.0f + firstCenter.x) - direction.z * scale;
        anchor.z = (0.0f + firstCenter.z) + direction.x * scale;
    }
    if (reverseSide == 0) {
        if (firstHeight < secondHeight) {
            anchor.y = firstHeight;
            lookAt.y = (0.0f + lookAt.y) - 0.15f * secondHeight;
        } else {
            anchor.y = (0.0f + firstCenter.y) - 0.1f * firstHeight;
            lookAt.y = (0.0f + lookAt.y) + 0.1f * secondHeight;
        }
        distance = 2.5f * radius;
    } else {
        anchor.y = firstHeight;
        lookAt.y = (0.0f + lookAt.y) - 0.15f * secondHeight;
        distance = 3.5f * radius;
    }
    btlCameraLookAtQuat(&geometry.poses.second.rot, &anchor, &lookAt, &gBtlAxisY);
    RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &geometry.poses.second.rot);
    geometry.lookAtXZ.x = lookAt.x;
    geometry.lookAtXZ.y = lookAt.z;
    geometry.anchorXZ.x = anchor.x;
    geometry.anchorXZ.y = anchor.z;
    firstXZ.x = firstCenter.x;
    firstXZ.y = firstCenter.z;
    scale = btlTargetPointLineDistance(&geometry.lookAtXZ, &geometry.anchorXZ, &firstXZ, &projectedXZ);
    scale += distance;
    distance = scale;
    anchor.x = projectedXZ.x;
    anchor.z = projectedXZ.y;
    distance /= tanf(gFloat1p2 * (0.5f * camera->fovRad));
    direction.x *= distance;
    direction.y *= distance;
    direction.z *= distance;
    if (side < 0.0f) {
        scale = distance * tanf(gFloat1p2 * (0.5f * camera->fovRad));
        scale *= 0.21875f;
        firstHeight = scale;
        firstHeight *= 1.25f;
        sideXZ[0] = direction.x;
        sideXZ[1] = direction.z;
        RwV2dNormalize((RwV2d *)sideXZ, (RwV2d *)sideXZ);
        anchor.x = (0.0f + anchor.x) + sideXZ[1] * firstHeight;
        anchor.z = (0.0f + anchor.z) - sideXZ[0] * firstHeight;
    }
    geometry.poses.second.pos.x = anchor.x + direction.x;
    geometry.poses.second.pos.y = anchor.y + direction.y;
    geometry.poses.second.pos.z = anchor.z + direction.z;
    if (geometry.poses.second.pos.y < 25.0f) {
        geometry.poses.second.pos.y = 25.0f;
    }
    angle = btlTargetQuatAngle(&geometry.poses.first.rot, &geometry.poses.second.rot);
    if (forceActorSide == 1 || !(angle <= gBtlVoiceFaceAngleLimit)) {
        if (allowCut == 1) {
            geometry.poses.first.rot = geometry.poses.second.rot;
            RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &geometry.poses.second.rot);
            scale = 200.0f + distance;
            direction.x *= scale;
            direction.y *= scale;
            direction.z *= scale;
            geometry.poses.first.pos.x = anchor.x + direction.x;
            geometry.poses.first.pos.y = anchor.y + direction.y;
            geometry.poses.first.pos.z = anchor.z + direction.z;
            if (geometry.poses.first.pos.y < 25.0f) {
                geometry.poses.first.pos.y = 25.0f;
            }
            mdlEffectStartCrossfade(BTL_CROSSFADE_SLOT);
        }
    }
    btlMainCurveSetPoses(&camera->curve, &geometry.poses.first, &geometry.poses.second, 1);
    btlCameraSetCurveDuration(camera, 1.5f);
}

/* Boss attack camera: compute the actor and target focus points and their distance. */
// FUN_002e6130
f32 btlBossCameraGetAttackFraming(BtlUnit* from,BtlUnit* to,RwV3d* fromPos,RwV3d* toPos)
{
  u16 charId;
  f32 distance;
  btlUnitGetAnimBoundsWorldCenter(from,fromPos);
  btlUnitGetAnimBoundsWorldCenter(to,toPos);
  if ((from->genus == '\0') && (to->genus == '\1')) {
    charId = to->charId;
    switch (charId) {
    case CHAR_PRIESTESS:
      fromPos->y =
           from->height * from->scale * 0.1f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           (to->height * to->scale) * 0.125f;
      distance = 4.5f;
      break;
    case CHAR_EMPRESS:
    case CHAR_EMPEROR:
      fromPos->y =
           from->height * from->scale * 0.2f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.1f;
      distance = 4.0f;
      break;
    case CHAR_HIEROPHANT:
      fromPos->y =
           from->height * from->scale * 0.15f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.2f;
      distance = 4.0f;
      break;
    case CHAR_LOVERS:
      fromPos->y =
           from->height * from->scale * 0.45f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.55f;
      distance = 5.0f;
      break;
    case CHAR_CHARIOT:
      fromPos->y =
           from->height * from->scale * gFloat0p4 +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.15f;
      distance = 4.5f;
      break;
    case CHAR_JUSTICE:
      fromPos->y =
           from->height * from->scale * 0.45f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * gFloat0p4;
      distance = 4.5f;
      break;
    case 0x115:
      fromPos->y =
           from->height * from->scale * 0.35f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.15f;
      distance = 4.5f;
      break;
    case CHAR_HERMIT:
      fromPos->y =
           from->height * from->scale * 0.45f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.15f;
      distance = 5.0f;
      break;
    case CHAR_STRENGTH:
      fromPos->y =
           from->height * from->scale * 0.6f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.15f;
      distance = 5.0f;
      break;
    case CHAR_HANGED_MAN:
      fromPos->y =
           from->height * from->scale * gFloat0p4 +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.1f;
      distance = 4.0f;
      break;
    case CHAR_NYX_AVATAR:
    case CHAR_NYX_AVATAR_11A:
    case CHAR_NYX_AVATAR_11B:
    case CHAR_NYX_AVATAR_11C:
    case CHAR_NYX_AVATAR_11D:
    case CHAR_NYX_AVATAR_11E:
    case CHAR_NYX_AVATAR_11F:
    case CHAR_NYX_AVATAR_120:
    case CHAR_NYX_AVATAR_121:
    case CHAR_NYX_AVATAR_122:
    case CHAR_NYX_AVATAR_123:
    case CHAR_NYX_AVATAR_124:
    case CHAR_NYX_AVATAR_125:
    case CHAR_NYX_AVATAR_128:
      fromPos->y =
           from->height * from->scale * 0.5f + fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.16f;
      distance = 6.0f;
      break;
    case CHAR_EREBUS:
      fromPos->y =
           from->height * from->scale * 0.5f + fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.16f;
      distance = 6.0f;
      break;
    default:
      fromPos->y =
           from->height * from->scale * 0.1f +
           fromPos->y + 0.0f;
      toPos->y =
           (toPos->y + 0.0f) -
           to->height * to->scale * 0.005f;
      distance = 4.0f;
      break;
    }
  }
  else if ((from->genus == '\1') && (to->genus == '\0')) {
    switch(from->charId) {
    case CHAR_EMPRESS:
    case CHAR_EMPEROR:
      fromPos->y =
           from->height * from->scale * 0.05f +
           fromPos->y + 0.0f;
      toPos->y =
           to->height * to->scale * 0.5f + toPos->y + 0.0f;
      distance = 5.5f;
      break;
    case CHAR_HIEROPHANT:
      fromPos->y =
           (fromPos->y + 0.0f) -
           from->height * from->scale * 0.25f;
      toPos->y =
           to->height * to->scale * 0.6f +
           toPos->y + 0.0f;
      distance = 5.5f;
      break;
    case CHAR_LOVERS:
      fromPos->y =
           (fromPos->y + 0.0f) - from->height * from->scale * 0.5f
      ;
      toPos->y = 170.0f;
      distance = 6.5f;
      break;
    case CHAR_CHARIOT:
      fromPos->y =
           (fromPos->y + 0.0f) -
           from->height * from->scale * 0.25f;
      toPos->y =
           to->height * to->scale * 0.5f + toPos->y + 0.0f;
      distance = 6.0f;
      break;
    case CHAR_HERMIT:
      fromPos->y =
           (fromPos->y + 0.0f) -
           from->height * from->scale * 0.1f;
      toPos->y =
           to->height * to->scale * 0.25f + toPos->y + 0.0f;
      distance = 6.0f;
      break;
    case CHAR_STRENGTH:
      fromPos->y =
           (fromPos->y + 0.0f) -
           from->height * from->scale * 0.25f;
      toPos->y = 170.0f;
      distance = 6.0f;
      break;
    default:
      fromPos->y =
           from->height * from->scale * 0.05f +
           fromPos->y + 0.0f;
      toPos->y =
           to->height * to->scale * 0.5f + toPos->y + 0.0f;
      distance = 5.5f;
      break;
    }
  }
  else {
    distance = 4.5f;
  }
  return distance;
}

/* Frames the actor/target pair from the side; a zero duration snaps the camera there. */
// FUN_002e6a20
void btlBossCameraBuildAttackFrames(BtlCamera *camera, f32 duration)
{
    RwV3d actorPosition;
    RwV3d targetPosition;
    RwV3d basePosition;
    RwV3d focus;
    RwV3d offset;
    RwV3d direction;
    RwV3d eye;
    RwV2d baseXZ;
    RwV2d projectionXZ;
    struct {
        f32 perpendicular[2];
        RwV2d horizontal;
        RwV2d focusXZ;
        RwV2d eyeXZ;
        RtQuat yaw;
    } geometry;
    struct {
        BtlCameraKeyFrame first;
        BtlCameraKeyFrame second;
    } poses;
    BtlAction *action;
    BtlUnit *actor;
    BtlUnit *target;
    BtlUnit *farUnit;
    BtlUnit *nearUnit;
    f32 framingScale;
    f32 actorRadius;
    f32 targetRadius;
    f32 length;
    f32 sideOffset;
    f32 along;
    f32 baseZ;
    f32 baseHeight;
    f32 side;
    f32 extent;
    f32 halfAngle;
    f32 distance;
    u16 flags;

    action = camera->action;
    actor = action->unit;
    target = action->target.targetedActions[0]->unit;
    framingScale = btlBossCameraGetAttackFraming(actor, target, &actorPosition, &targetPosition);
    actorRadius = actor->sphereRadius * actor->scale;
    targetRadius = target->sphereRadius * target->scale;
    geometry.horizontal.x = camera->pose.pos.x - actorPosition.x;
    geometry.horizontal.y = camera->pose.pos.z - actorPosition.z;
    RwV2dNormalize(&geometry.horizontal, &geometry.horizontal);

    if (actor->genus == UNIT_GENUS_PC) {
        btlTargetBlendVectors(&geometry.yaw, &actorPosition, &targetPosition);
        RtQuatTransformVectors(&offset, &gBtlAxisNegZ, 1, &geometry.yaw);
        offset.x = offset.x * targetRadius;
        offset.y = offset.y * targetRadius;
        offset.z = offset.z * targetRadius;
        targetPosition.x = targetPosition.x + offset.x;
        targetPosition.y = targetPosition.y + offset.y;
        targetPosition.z = targetPosition.z + offset.z;
        direction.x = actorPosition.x - targetPosition.x;
        direction.y = actorPosition.y - targetPosition.y;
        direction.z = actorPosition.z - targetPosition.z;
        length = RwV3dNormalize(&direction, &direction);
        nearUnit = actor;
        farUnit = target;
        basePosition = actorPosition;
        sideOffset = 1.25f * (actor->sphereRadius * actor->scale);
        along = 0.35f * length;
        focus.x = direction.x * along;
        focus.y = direction.y * along;
        focus.z = direction.z * along;
        baseHeight = basePosition.y;
        eye.y = baseHeight;
    } else {
        btlTargetBlendVectors(&geometry.yaw, &targetPosition, &actorPosition);
        RtQuatTransformVectors(&offset, &gBtlAxisNegZ, 1, &geometry.yaw);
        offset.x = offset.x * actorRadius;
        offset.y = offset.y * actorRadius;
        offset.z = offset.z * actorRadius;
        actorPosition.x = actorPosition.x + offset.x;
        actorPosition.y = actorPosition.y + offset.y;
        actorPosition.z = actorPosition.z + offset.z;
        direction.x = actorPosition.x - targetPosition.x;
        direction.y = actorPosition.y - targetPosition.y;
        direction.z = actorPosition.z - targetPosition.z;
        length = RwV3dNormalize(&direction, &direction);
        nearUnit = target;
        farUnit = actor;
        basePosition = targetPosition;
        sideOffset = 0.5f * (target->sphereRadius * target->scale);
        along = 0.65f * length;
        focus.x = direction.x * along;
        focus.y = direction.y * along;
        focus.z = direction.z * along;
        baseHeight = basePosition.y;
        eye.y = baseHeight;
    }
    focus.x = focus.x + targetPosition.x;
    focus.y = focus.y + targetPosition.y;
    focus.z = focus.z + targetPosition.z;
    geometry.perpendicular[0] = direction.z;
    geometry.perpendicular[1] = -direction.x;
    side = geometry.perpendicular[0] * geometry.horizontal.x + geometry.perpendicular[1] * geometry.horizontal.y;
    if (!(side < 0.0f)) {
        eye.x = (0.0f + basePosition.x) + direction.z * sideOffset;
        baseZ = basePosition.z;
        eye.z = (0.0f + baseZ) - direction.x * sideOffset;
    } else {
        eye.x = (0.0f + basePosition.x) - direction.z * sideOffset;
        baseZ = basePosition.z;
        eye.z = (0.0f + baseZ) + direction.x * sideOffset;
    }
    btlCameraLookAtQuat(&poses.second.rot, &eye, &focus, &gBtlAxisY);
    RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &poses.second.rot);
    geometry.focusXZ.x = focus.x;
    geometry.focusXZ.y = focus.z;
    geometry.eyeXZ.x = eye.x;
    geometry.eyeXZ.y = eye.z;
    baseXZ.x = basePosition.x;
    baseXZ.y = baseZ;
    extent = btlTargetPointLineDistance(&geometry.focusXZ, &geometry.eyeXZ, &baseXZ, &projectionXZ);
    extent = (0.0f + extent) + framingScale * (nearUnit->sphereRadius * nearUnit->scale);
    eye.x = projectionXZ.x;
    eye.y = baseHeight;
    eye.z = projectionXZ.y;
    halfAngle = 0.5f * camera->fovRad;
    distance = extent / tanf(gFloat1p2 * halfAngle);
    if (distance < 100.0f) {
        distance = 100.0f;
    }
    direction.x = direction.x * distance;
    direction.y = direction.y * distance;
    direction.z = direction.z * distance;
    poses.second.pos.x = eye.x + direction.x;
    poses.second.pos.y = eye.y + direction.y;
    poses.second.pos.z = eye.z + direction.z;
    if (poses.second.pos.y < 22.5f) {
        poses.second.pos.y = 22.5f;
    }
    btlCameraKeyFrameCopy(&poses.first, &camera->pose);
    if (!(btlTargetQuatAngle(&poses.first.rot, &poses.second.rot) <= 0.7853982f)) {
        btlCameraKeyFrameCopy3(&poses.first, &poses.second);
        flags = 3;
    } else {
        flags = 0x33;
    }
    btlCameraSetupActionGeometry(camera->action, &farUnit->pos, &poses.second.pos, 50.0f, flags);
    if (duration == 0.0f) {
        btlCameraKeyFrameCopy3(&poses.first, &poses.second);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &poses.first.rot);
        direction.x = direction.x * 150.0f;
        direction.y = direction.y * 150.0f;
        direction.z = direction.z * 150.0f;
        poses.second.pos.x = poses.first.pos.x + direction.x;
        poses.second.pos.y = poses.first.pos.y + direction.y;
        poses.second.pos.z = poses.first.pos.z + direction.z;
        if (poses.second.pos.y < 22.5f) {
            poses.second.pos.y = 22.5f;
        }
        btlMainCurveSetPoses(&camera->curve, &poses.first, &poses.second, 1);
        btlCameraSetCurveDuration(camera, 2.0f);
    } else {
        btlMainCurveSetPoses(&camera->curve, &poses.first, &poses.second, 1);
        btlCameraSetCurveDuration(camera, duration);
    }
}

/* Boss camera ATTACK_SHORT init, by the actor's genus and the target genus mask. A party actor with no PC target builds the boss attack
 * frames (btlBossCameraBuildAttackFrames) unless a target result has a stumble (then it builds nothing and does not fall back); with a PC
 * target it uses the regular btlCameraInitStateAttackShort camera. A non-party actor with no EC target builds the boss frames when its
 * enemy-table flag is set, else uses the regular camera; with an EC target it does nothing. gBtl->useRegularAttackShortCamera records
 * the regular-camera case. */
// FUN_002e70b0
void btlBossCameraInitStateAttackShort(BtlCamera* camera)

{
  BtlUnit* unit;
  u16 targetMask;
  
  gBtl->useRegularAttackShortCamera = 0;
  unit = camera->action->unit;
  targetMask = btlTargetGetGenusMask(&camera->action->target);
  if (unit->genus == UNIT_GENUS_PC) {
    if ((targetMask & 1) == 0) {
      if (btlActionAnyTargetResultHasStumble(camera->action) == 0) {
        btlBossCameraBuildAttackFrames(camera,1.0f);
      }
    }
    else {
      btlCameraInitStateAttackShort(camera);
      gBtl->useRegularAttackShortCamera = 1;
    }
  }
  else if ((targetMask & 2) == 0) {
    if (datCalcEnemyHasTableFlag(unit->datUnit) != 0) {
      btlBossCameraBuildAttackFrames(camera,1.0f);
    }
    else {
      btlCameraInitStateAttackShort(camera);
      gBtl->useRegularAttackShortCamera = 1;
    }
  }
  return;
}

// FUN_002E71C0
void btlBossCameraUpdateStateAttackShort(BtlCamera* camera)
{
  if (camera->action != NULL && (camera->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
    if (gBtl->useRegularAttackShortCamera == 1) {
      btlCameraUpdateStateAttackShort((int)camera);
    }
  }
}

/* Boss camera ATTACK_LONG init: builds the attack frames with btlCameraAttackLongBuildFrames and turns the actor toward the target
 * (btlUnitFaceTarget). */
// FUN_002e7210 MATCHING
void btlBossCameraInitStateAttackLong(BtlCamera* camera)
{
    BtlUnit* unit;
    BtlUnit* targetUnit;
    u16 index;

    if ((camera->action != NULL) && ((camera->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
        if (camera->action != NULL) {
            unit = camera->action->unit;
            if (unit->genus == UNIT_GENUS_PC) {
                for (index = 0; index < camera->action->target.targetedCount; index++) {
                    targetUnit = ((BtlAction *)camera->action)->target.targetedActions[index]->unit;
                    if (targetUnit->genus == UNIT_GENUS_EC) {
                        btlUnitFaceTarget(targetUnit, &unit->pos);
                    }
                }
            }
        }
        if (camera->action->unit->genus == UNIT_GENUS_PC) {
            btlCameraAttackLongBuildFrames(camera, 0.0f, 0, 1);
        } else {
            btlCameraAttackLongBuildFrames(camera, 0.0f, 1, 0);
        }
    }
    return;
}

// FUN_002e7320 MATCHING
void btlBossCameraUpdateStateAttackLong(void)
{
    return;
}

/* Boss camera ATTACK_DOWN_P init: picks the B64 camera script by party character (as btlCameraInitStateAttackDownP),
 * starts it with btlCameraB64InitWork and frames the action; encounter 0x1b4 (Erebus) takes a different path. */
// FUN_002E7330
void btlBossCameraInitStateAttackDownP(BtlCamera* camera)
{
    B64CameraScript* script;
    BtlUnit* unit;
    B64CameraEntry* record;
    u16 kind;
    u16 mask;

    if (btlBossUnitIsBoss(camera->action->target.targetedActions[0]->unit) != 0) {
        camera->phaseTarget = camera->action->target.targetedActions[0];
        unit = camera->action->unit;
        if (unit->genus != UNIT_GENUS_PC) {
            return;
        }
        kind = btlTargetIsAnswerLeader(unit) ? 3 : unit->charId;
        switch (kind) {
        case PC_HERO:
            script = (B64CameraScript*)&gB64CamHeroByWeapon[(u8)datCalcGetHeldWeaponType(unit->datUnit)];
            break;
        case PC_YUKARI:
            script = gB64CamCh2;
            break;
        case PC_AIGIS:
            switch (datCalcGetWeaponAttackVariant(unit->datUnit)) {
            case 1:
                script = gB64CamCh3Form1;
                break;
            case 2:
                if (gBtl->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS) {
                    script = gB64CamCh3Form2;
                } else {
                    script = gB64CamCh3Form2Enc1b4;
                }
                break;
            case 3:
                script = gB64CamCh3Form3;
                break;
            }
            break;
        case PC_MITSURU:
            if (gBtl->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS) {
                script = gB64CamCh4;
            } else {
                script = gB64CamCh4Enc1b4;
            }
            break;
        case PC_JUNPEI:
            script = gB64CamCh5;
            break;
        case PC_AKIHIKO:
            if (gBtl->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS) {
                script = gB64CamCh7;
            } else {
                script = gB64CamCh7Enc1b4;
            }
            break;
        case PC_KEN:
            if (gBtl->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS) {
                script = gB64CamCh8;
            } else {
                script = gB64CamCh8Enc1b4;
            }
            break;
        case PC_SHINJIRO_OR_METIS:
            script = gB64CamCh9;
            break;
        case PC_KOROMARU:
            script = gB64CamCh10;
        }
        mask = 1;
        if (btlBossIsNotErebusBattle(unit)) {
            mask |= 4;
        } else {
            mask |= 8;
        }
        btlCameraB64InitWork(&camera->seqWork, camera->action, camera->action->target.targetedActions[0], script, mask);
    } else {
        btlCameraInitStateAttackDownP(camera);
    }
    record = (B64CameraEntry*)btlCameraB64GetCurrentEntry(&camera->seqWork);
    if (record != NULL) {
        if (record->targetMode == 1) {
            btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
            camera->subStateWord = 1;
        } else {
            btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f,
                (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
            camera->subStateWord = 0;
        }
    }
    camera->stationaryCast = 1;
}

// FUN_002e7680
void btlBossCameraUpdateStateAttackDownP(int object)

{
  btlCameraUpdateStateAttackDownP(object);
  return;
}

// FUN_002E76A0
void btlBossCameraInitStateAttackDownE(BtlCamera* camera)
{
  BtlAction* action;
  BtlUnit* unit;
  action = camera->action;
  if (action != NULL) {
    gBtl->targetedAction = action->target.targetedActions[0];
    unit = camera->action->unit;
    if (datCalcEnemyHasTableFlag(unit->datUnit) == 0) {
      btlCameraInitStateAttackDownE(camera);
    }
  }
}

// FUN_002E7710
void btlBossCameraUpdateStateAttackDownE(BtlCamera* camera)
{
  BtlAction* action;
  BtlUnit* unit;
  action = camera->action;
  if ((action != NULL) && ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
    unit = action->unit;
    if (datCalcEnemyHasTableFlag(unit->datUnit) != 0) {
      action = camera->action;
      if ((action->target.targetedCount == 1) &&
          (gBtl->targetedAction == action->target.targetedActions[0])) {
        btlBossCameraBuildAttackFrames(camera,0.65f);
      }
    }
    else {
      btlCameraUpdateStateAttackDownE(camera);
    }
  }
}

// FUN_002e77c0
void btlBossCameraInitStateAttackSlip(BtlCamera* camera)

{
  BtlAction* action;
  
  action = camera->action;
  if (((action != NULL) && ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) &&
     (action->unit->genus != UNIT_GENUS_PC)) {
    btlBossCameraInitStateAttackShort(camera);
  }
  return;
}

// FUN_002E7810
void btlBossCameraUpdateStateAttackSlip(BtlCamera* camera)
{
  BtlAction* action = camera->action;

  if ((action != NULL && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && action->unit->genus != UNIT_GENUS_PC) &&
      (action != NULL && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && gBtl->useRegularAttackShortCamera == 1)) {
    btlCameraUpdateStateAttackShort((int)camera);
  }
}

// FUN_002e7880
void btlBossCameraInitStateMoveHome(void)
{
}

/* Boss-fight camera hook: re-frames the action's persona and picks a preset camera key by camera sub-state. */
// FUN_002e7890
void btlBossCameraInitStateSkillExecPc(BtlCamera *camera)
{
    RwRGBA color;
    struct CameraPosePair {
        BtlCameraKeyFrame first;
        BtlCameraKeyFrame second;
    } selected, player, other;
    f32 duration;
    BtlAction *action;
    BtlUnit *unit;
    BtlUnit *persona;
    BtlUnit *target;
    BtlAction **slot;
    BtlBossCameraKey *key;
    u16 index;
    u16 variant;
    s32 matchesPersona;

    action = camera->action;
    unit = action->unit;
    persona = unit->personaUnit;
    if (action != NULL && unit->genus == UNIT_GENUS_PC) {
        for (index = 0; index < camera->action->target.targetedCount; index++) {
            /* element pointer: retail adds the base first (matching-levers E.6) */
            slot = &camera->action->target.targetedActions[index];
            target = (*slot)->unit;
            if (target->genus == UNIT_GENUS_EC) {
                btlUnitFaceTarget(target, &unit->pos);
            }
        }
    }
    camera->subState = btlCameraSelectMode(camera);
    /* matchesPersona is a real local in the P4 twin (btlCameraTickModeState, 0x226c40), which retail also materialises as a 0/1 value. */
    matchesPersona = persona != NULL && btlBossActionIsStationary(camera->action, persona) != 0;
    if (matchesPersona && camera->subState != 1) {
        btlUnitHideModel(persona);
        color.r = persona->cols[0].r;
        color.g = persona->cols[0].g;
        color.b = persona->cols[0].b;
        color.a = 0;
        btlUnitSetColor(persona, color);
    }
    btlUnitSetPersonaDrawFlag(persona, 0);
    switch (camera->subState) {
    case 0:
    case 1:
    case BTLCAMERA_SKILL_FOCUS:
    case BTLCAMERA_SKILL_FOCUS_PHYSICAL:
        btlCameraInitStateSkillExecPc(camera);
        action = camera->action;
        if (action->target.targetedCount != 1) {
            break;
        }
        if (action->unit->genus != UNIT_GENUS_PC) {
            break;
        }
        if (action == action->target.targetedActions[0]) {
            break;
        }
        if (action->target.targetedActions[0]->unit->genus != UNIT_GENUS_PC) {
            break;
        }
        btlCameraSetupActionGeometry(action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS);
        break;
    case BTLCAMERA_SKILL_GROUP:
    case BTLCAMERA_SKILL_GROUP_PHYSICAL:
        unit = camera->action->unit;
        variant = datCalcRand(2);
        key = &gBtl->bossScriptData->cameraKeysParty[unit->formationSlot][variant];
        btlCameraLookAtQuat(&selected.first.rot, &key->startPos, &key->startAt, &gBtlAxisY);
        selected.first.pos = key->startPos;
        btlCameraLookAtQuat(&selected.second.rot, &key->endPos, &key->endAt, &gBtlAxisY);
        selected.second.pos = key->endPos;
        duration = (f32)key->duration / 30.0f;
        btlMainCurveSetPoses(&gBtl->camera.curve, &selected.first, &selected.second, 1);
        btlCameraSetCurveDuration(&gBtl->camera, duration);
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
        break;
    case BTLCAMERA_SKILL_TARGETING:
        action = camera->action;
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            break;
        }
        if (action->unit->genus == UNIT_GENUS_PC) {
            key = &gBtl->bossScriptData->cameraKeyFixed;
            btlCameraLookAtQuat(&player.first.rot, &key->startPos, &key->startAt, &gBtlAxisY);
            player.first.pos = key->startPos;
            btlCameraLookAtQuat(&player.second.rot, &key->endPos, &key->endAt, &gBtlAxisY);
            player.second.pos = key->endPos;
            duration = (f32)key->duration / 30.0f;
            btlMainCurveSetPoses(&gBtl->camera.curve, &player.first, &player.second, 1);
            btlCameraSetCurveDuration(&gBtl->camera, duration);
        } else {
            variant = datCalcRand(2);
            key = &gBtl->bossScriptData->cameraKeysB[variant];
            btlCameraLookAtQuat(&other.first.rot, &key->startPos, &key->startAt, &gBtlAxisY);
            other.first.pos = key->startPos;
            btlCameraLookAtQuat(&other.second.rot, &key->endPos, &key->endAt, &gBtlAxisY);
            other.second.pos = key->endPos;
            duration = (f32)key->duration / 30.0f;
            btlMainCurveSetPoses(&gBtl->camera.curve, &other.first, &other.second, 1);
            btlCameraSetCurveDuration(&gBtl->camera, duration);
        }
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
        break;
    default:
        break;
    }
}

/* Frames the actor and its first target from the side with a long pull-back; the camera ends 85 units behind the fit distance. */
/* measured: opt_scalarize off takes btlBossCameraBuildSkillExecEcFrames from 131 to 0 edit instructions; retail keeps the perpendicular and view vectors as real stack stores (the P4 twin 0x2266b0 carries the same pragma). */
#pragma push
#pragma opt_scalarize off
/* Build the boss SKILL_EXEC_EC camera key frames. */
// FUN_002e7db0
void btlBossCameraBuildSkillExecEcFrames(BtlCamera *camera)
{
    RwV3d actorPosition;
    RwV3d targetPosition;
    RwV3d targetSnapshot;
    RwV3d center;
    RwV3d direction;
    RwV3d eye;
    RwV3d originalDirection;
    RwV2d targetXZ;
    RwV2d projected;
    RwV2d eyeXZ;
    RwV2d centerXZ;
    RwV2d previousView;
    f32 perpendicular[2];
    struct {
        BtlCameraKeyFrame first;
        BtlCameraKeyFrame second;
    } poses;
    BtlUnit *actor;
    BtlUnit *target;
    f32 separation;
    f32 centerOffset;
    f32 targetRadius;
    f32 lateralRadius;
    f32 side;
    f32 targetZ;
    f32 fitRadius;
    f32 distance;
    f32 stepX;
    f32 stepY;
    f32 stepZ;
    f32 endDistance;

    actor = camera->action->unit;
    target = camera->action->target.targetedActions[0]->unit;
    btlUnitGetSphereWorldCenter(actor, &actorPosition);
    btlUnitGetSphereWorldCenter(target, &targetPosition);
    if (!((0.0f + actorPosition.y) + 0.5f * (actor->height * actor->scale) < 450.0f)) {
        actorPosition.y = (0.0f + actorPosition.y) - 0.1f * (actor->height * actor->scale);
    }
    direction.x = actorPosition.x - targetPosition.x;
    direction.y = actorPosition.y - targetPosition.y;
    direction.z = actorPosition.z - targetPosition.z;
    separation = RwV3dNormalize(&direction, &direction);
    previousView.x = camera->pose.pos.x - actorPosition.x;
    previousView.y = camera->pose.pos.z - actorPosition.z;
    RwV2dNormalize(&previousView, &previousView);
    centerOffset = 0.35f * separation;
    center.x = direction.x * centerOffset;
    center.y = direction.y * centerOffset;
    center.z = direction.z * centerOffset;
    center.x = center.x + targetPosition.x;
    center.y = center.y + targetPosition.y;
    center.z = center.z + targetPosition.z;
    perpendicular[0] = direction.x;
    perpendicular[1] = direction.z;
    targetSnapshot = targetPosition;
    targetRadius = target->sphereRadius;
    targetRadius = targetRadius * target->scale;
    lateralRadius = 1.5f * targetRadius;
    {
        f32 x = perpendicular[0];
        perpendicular[0] = perpendicular[1];
        perpendicular[1] = -x;
    }
    side = perpendicular[0] * previousView.x + perpendicular[1] * previousView.y;
    eye.y = (0.0f + targetSnapshot.y) + 0.25f * (target->height * target->scale);
    if (!(side < 0.0f)) {
        eye.x = (0.0f + targetSnapshot.x) + direction.z * lateralRadius;
        targetZ = targetSnapshot.z;
        eye.z = (0.0f + targetZ) - direction.x * lateralRadius;
    } else {
        eye.x = (0.0f + targetSnapshot.x) - direction.z * lateralRadius;
        targetZ = targetSnapshot.z;
        eye.z = (0.0f + targetZ) + direction.x * lateralRadius;
    }
    originalDirection = direction;
    btlCameraLookAtQuat(&poses.first.rot, &eye, &center, &gBtlAxisY);
    RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &poses.first.rot);
    centerXZ.x = center.x;
    centerXZ.y = center.z;
    eyeXZ.x = eye.x;
    eyeXZ.y = eye.z;
    targetXZ.x = targetSnapshot.x;
    targetXZ.y = targetZ;
    fitRadius = btlTargetPointLineDistance(&centerXZ, &eyeXZ, &targetXZ, &projected);
    fitRadius = (0.0f + fitRadius) + 3.5f * (target->sphereRadius * target->scale);
    eye.x = projected.x;
    eye.y = targetSnapshot.y;
    eye.z = projected.y;
    distance = fitRadius / tanf(gFloat1p2 * (0.5f * camera->fovRad));
    if (distance < 500.0f) {
        distance = 500.0f;
    }
    stepX = direction.x * (distance - 15.0f);
    stepY = direction.y * (distance - 15.0f);
    stepZ = direction.z * (distance - 15.0f);
    if (!(side < 0.0f)) {
        f32 radius = target->sphereRadius * target->scale;
        eye.x = (0.0f + eye.x) - originalDirection.z * radius;
        eye.z = (0.0f + eye.z) + originalDirection.x * radius;
    }
    eye.y = (0.0f + targetSnapshot.y) + 0.25f * (target->height * target->scale);
    poses.first.pos.x = eye.x + stepX;
    poses.first.pos.y = eye.y + stepY;
    poses.first.pos.z = eye.z + stepZ;
    poses.second.rot = poses.first.rot;
    endDistance = 85.0f + distance;
    poses.second.pos.x = (0.0f + eye.x) + direction.x * endDistance;
    poses.second.pos.y = (0.0f + eye.y) + direction.y * endDistance;
    poses.second.pos.z = (0.0f + eye.z) + direction.z * endDistance;
    if (poses.first.pos.y < 25.0f) {
        poses.first.pos.y = 25.0f;
    }
    if (poses.second.pos.y < 25.0f) {
        poses.second.pos.y = 25.0f;
    }
    btlCameraSetupActionGeometry(camera->action, &actor->pos, &target->pos, 50.0f,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
    btlMainCurveSetPoses(&camera->curve, &poses.first, &poses.second, 1);
    btlCameraSetCurveDuration(camera, 2.0f);
}
#pragma pop

/* Boss camera SKILL_EXEC_EC init, in two parts. First the Persona setup: when the action has a Persona and the actor is Metis, 0x0ea,
 * Akihiko, Ken, Junpei, Koromaru, Yukari or Mitsuru, its Persona draw flag is set to 0 and the Persona model is tracked (animId 1) so
 * btlBossCameraUpdateStateSkillExecEc restores the flag when its animation finishes; any other actor gets the flag set to 1. Then the shot
 * is chosen by the camera mode, the target genus mask, the actor and whether it moves: the own/PC frames, the boss attack frames
 * (btlBossCameraBuildAttackFrames) or skill-exec frames, or a scripted boss key (cameraKeysA / cameraKeysB drawn at random, cameraKeyFixed
 * for a party actor) followed by the action geometry setup. It is not a voice operation. */
// FUN_002e82b0
void btlBossCameraInitStateSkillExecEc(BtlCamera* camera)
{
  typedef struct {
    BtlCameraKeyFrame start;
    BtlCameraKeyFrame end;
  } BtlVoicePlayback;
  BtlVoiceCameraWork* work;
  u16 modeFlags;

  work = (BtlVoiceCameraWork*)camera;
  work->mode = (u16)btlCameraSelectMode(camera);
  modeFlags = btlTargetGetGenusMask(&work->action->target);
  work->unit = NULL;
  if ((work->action->activeFlags & BTLACTION_ACTIVE_HAS_PERSONA) != 0) {
    switch (work->action->unit->charId) {
    case CHAR_METIS:
    case CHAR_0EA:
    case CHAR_AKIHIKO:
    case CHAR_KEN:
    case CHAR_JUNPEI:
    case CHAR_KOROMARU:
    case CHAR_YUKARI:
    case CHAR_MITSURU:
      btlUnitSetPersonaDrawFlag(work->action->unit->personaUnit, 0);
      work->unit = work->action->unit->personaUnit;
      work->animId = 1;
      break;
    default:
      btlUnitSetPersonaDrawFlag(work->action->unit->personaUnit, 1);
    }
  }

  switch (work->mode) {
  case 1:
    if ((work->action->activeFlags & BTLACTION_ACTIVE_HAS_PERSONA) == 0) {
      btlBossCameraInitStateOwn(camera);
    }
    else {
      btlCameraInitStateSkillExecPc(camera);
    }
    break;
  case BTLCAMERA_SKILL_FOCUS:
    if ((modeFlags & UNIT_GENUS_MASK_EC) == 0) {
      btlBossCameraBuildSkillExecEcFrames(camera);
      return;
    }
  case BTLCAMERA_SKILL_FOCUS_PHYSICAL:
    if ((modeFlags & UNIT_GENUS_MASK_EC) == 0) {
      if ((datCalcEnemyHasTableFlag(work->action->unit->datUnit) != 0) &&
          (btlActionShouldMoveToTarget(work->action) != 0)) {
        btlBossCameraBuildAttackFrames(camera, 0.75f);
      }
      else {
        btlBossCameraBuildSkillExecEcFrames(camera);
      }
      break;
    }
  case BTLCAMERA_SKILL_GROUP:
  case BTLCAMERA_SKILL_GROUP_PHYSICAL:
    if ((modeFlags & UNIT_GENUS_MASK_EC) != 0) {
      BtlVoicePlayback playbackA;
      u32 randomIndex;
      BtlBossCameraKey* voiceData;

      randomIndex = (u16)datCalcRand(2);
      voiceData = &gBtl->bossScriptData->cameraKeysA[randomIndex];
      btlBossCameraApplyKey(voiceData, &playbackA.start, &playbackA.end);
      btlCameraSetupActionGeometry(work->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
      break;
    }
  case BTLCAMERA_SKILL_TARGETING:
    if ((work->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
      if (work->action->unit->genus == UNIT_GENUS_PC) {
        BtlVoicePlayback playbackB;
        BtlBossCameraKey* voiceData;

        voiceData = &gBtl->bossScriptData->cameraKeyFixed;
        btlBossCameraApplyKey(voiceData, &playbackB.start, &playbackB.end);
      }
      else {
        BtlVoicePlayback playbackC;
        u32 randomIndex;
        BtlBossCameraKey* voiceData;

        randomIndex = (u16)datCalcRand(2);
        voiceData = &gBtl->bossScriptData->cameraKeysB[randomIndex];
        btlBossCameraApplyKey(voiceData, &playbackC.start, &playbackC.end);
      }
      btlCameraSetupActionGeometry(work->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
    }
    break;
  }
}

// FUN_002e87b0
void btlBossCameraUpdateStateSkillExecEc(BtlCamera* camera)
{
    typedef struct CameraVoiceWork
    {
        u8 pad_00[0xe0];
        BtlAction* action;
        u8 pad_e4[0x3c];
        BtlUnit* unit;
        u16 mode;
    } CameraVoiceWork;
    CameraVoiceWork* work;

    work = (CameraVoiceWork*)camera;
    if (work->unit != 0 &&
        work->action != NULL &&
        (work->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 &&
        btlCameraUnitAnimFinished(camera, work->unit) != 0)
    {
        btlUnitSetPersonaDrawFlag(work->unit, work->mode);
    }
}

/* Boss camera COMMAND init: the camera pose of the command menu. The pose row comes from btlBossGetVoicePoseVariant (partner unit); the
 * table is commandPosesEnemyDown when any in-battle EC unit is DOWN and commandPosesNoEnemyDown otherwise (a scan of the whole EC list,
 * not of the actor alone). From a camera state other than TARGET / ORDER / ENCOUNT the pose is entered with a crossfade; otherwise the
 * curve runs from the current pose in 1.25 s. */
// FUN_002e8820
void btlBossCameraInitStateCommand(BtlCamera *camera)
{
    struct {
        BtlCameraKeyFrame start;
        BtlCameraKeyFrame pose;
    } work;
    BtlUnit *unit;
    BtlBossVoicePose *pose;
    u16 voiceVariant;
    u32 useCurrentPosition;
    u16 mode;

    mode = gBtl->camera.stateHistory[0];
    switch (mode) {
    case BTLCAMERA_STATE_TARGET:
    case BTLCAMERA_STATE_ORDER:
    case BTLCAMERA_STATE_ENCOUNT:
        useCurrentPosition = 0;
        break;
    default:
        useCurrentPosition = 1;
        break;
    }

    voiceVariant = btlBossGetVoicePoseVariant();
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != 0; unit = unit->next) {
        if ((unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0 && unit->datUnit != 0 &&
            datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) != 0) {
            break;
        }
    }

    btlCameraKeyFrameCopy(&work.start, &camera->pose);
    if (unit == 0) {
        pose = &gBtl->bossScriptData->commandPosesNoEnemyDown[voiceVariant];
        btlCameraLookAtQuat(&work.pose.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
        work.pose.pos = pose->position;
    } else {
        pose = &gBtl->bossScriptData->commandPosesEnemyDown[voiceVariant];
        btlCameraLookAtQuat(&work.pose.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
        work.pose.pos = pose->position;
    }

    if (useCurrentPosition) {
        mdlEffectStartCrossfade(BTL_CROSSFADE_SLOT);
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
        btlMainCurveReset(&camera->curve, &work.pose);
    } else {
        btlMainCurveSetPoses(&camera->curve, &work.start, &work.pose, 1);
        btlCameraSetCurveDuration(camera, 1.25f);
    }
}

/* Boss camera TARGET init: builds the target view key frames from the target genus mask and chooses a pose with
 * btlBossGetVoicePoseVariant (partner unit). */
// FUN_002e8a40
void btlBossCameraInitStateTarget(BtlCamera* camera)
{
    struct {
        BtlCameraKeyFrame start;
        BtlCameraKeyFrame pose;
    } work;
    BtlBossVoicePose* pose;
    u16 voiceVariant;
    u32 useCurrentPosition;
    u16 unitType;
    u16 mode;

    mode = gBtl->camera.stateHistory[0];
    switch (mode) {
    case BTLCAMERA_STATE_COMMAND:
    case BTLCAMERA_STATE_ORDER:
    case BTLCAMERA_STATE_ENCOUNT:
        useCurrentPosition = 0;
        break;
    default:
        useCurrentPosition = 1;
        break;
    }

    voiceVariant = btlBossGetVoicePoseVariant();
    unitType = btlEffectCollectGenusMask(&camera->action->selection);
    btlCameraKeyFrameCopy(&work.start, &camera->pose);

    if (unitType == 2) {
        pose = &gBtl->bossScriptData->voicePosesEnemyOnly[voiceVariant];
        btlCameraLookAtQuat(&work.pose.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
        work.pose.pos = pose->position;
    } else if (unitType == 1) {
        pose = &gBtl->bossScriptData->voicePosesPartyOnly[voiceVariant];
        btlCameraLookAtQuat(&work.pose.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
        work.pose.pos = pose->position;
    } else {
        pose = &gBtl->bossScriptData->voicePosesOtherMasks[voiceVariant];
        btlCameraLookAtQuat(&work.pose.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
        work.pose.pos = pose->position;
    }

    if (useCurrentPosition) {
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
        btlMainCurveReset(&camera->curve, &work.pose);
    } else {
        btlMainCurveSetPoses(&camera->curve, &work.start, &work.pose, 1);
        btlCameraSetCurveDuration(camera, 1.0f);
    }
}

// FUN_002e8c80
void btlBossCameraUpdateStateTarget(void)
{
}

// FUN_002E8C90
void btlBossCameraInitStateFree(BtlCamera* camera)
{
  BtlBossVoicePose *pose;
  struct {
    BtlCameraKeyFrame pose;
  } work;
  pose = &gBtl->bossScriptData->voicePosesExtra[1];
  btlCameraLookAtQuat(&work.pose.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
  work.pose.pos = pose->position;
  btlMainCurveReset(&gBtl->camera.curve, &work.pose);
  btlCameraKeyFrameCopy2(&camera->pose, &work.pose);
}

// FUN_002e8d20
void btlBossCameraInitStateRoundup(int object)

{
  btlCameraInitStateRoundup(object);
  return;
}

// FUN_002e8d40
void btlBossCameraUpdateStateRoundup(BtlCamera* camera)
{
  btlCameraRoundupUpdateFrame(camera, 0.775f);
}

// FUN_002E8D70
void btlBossCameraInitStateOrder(BtlCamera* camera)
{
  BtlBossVoicePose *pose;
  struct {
    BtlCameraKeyFrame start;
    BtlCameraKeyFrame end;
  } work;
  btlCameraKeyFrameCopy(&work.start, &camera->pose);
  pose = &gBtl->bossScriptData->voicePosesExtra[0];
  btlCameraLookAtQuat(&work.end.rot, &pose->position, &pose->lookAt, &gBtlAxisY);
  work.end.pos = pose->position;
  btlMainCurveSetPoses(&camera->curve, &work.start, &work.end, 1);
  btlCameraSetCurveDuration(camera, 0.75f);
}

// FUN_002e8e20
void btlBossCameraInitStateAll(BtlCamera* camera)
{
  struct {
    BtlCameraKeyFrame start;
    BtlCameraKeyFrame end;
  } work;
  u32 characterId;
  BtlBossCameraKey* key;
  float duration;

  characterId = (u16)datCalcRand(2);
  key = &gBtl->bossScriptData->cameraKeysB[characterId];
  btlCameraLookAtQuat(&work.start.rot, &key->startPos, &key->startAt, &gBtlAxisY);
  work.start.pos = key->startPos;
  btlCameraLookAtQuat(&work.end.rot, &key->endPos, &key->endAt, &gBtlAxisY);
  work.end.pos = key->endPos;
  duration = (float)key->duration / 30.0f;
  btlMainCurveSetPoses(&gBtl->camera.curve, &work.start,
               &work.end, 1);
  btlCameraSetCurveDuration(&gBtl->camera, duration);
}

// FUN_002e8f40
void btlBossCameraInitStateEnemyAll(BtlCamera* camera)
{
  struct {
    BtlCameraKeyFrame start;
    BtlCameraKeyFrame end;
  } work;
  u32 characterId;
  BtlBossCameraKey* key;
  float duration;

  characterId = (u16)datCalcRand(2);
  key = &gBtl->bossScriptData->cameraKeysA[characterId];
  btlCameraLookAtQuat(&work.start.rot, &key->startPos, &key->startAt, &gBtlAxisY);
  work.start.pos = key->startPos;
  btlCameraLookAtQuat(&work.end.rot, &key->endPos, &key->endAt, &gBtlAxisY);
  work.end.pos = key->endPos;
  duration = (float)key->duration / 30.0f;
  btlMainCurveSetPoses(&gBtl->camera.curve, &work.start,
               &work.end, 1);
  btlCameraSetCurveDuration(&gBtl->camera, duration);
}

// FUN_002e9060
void btlBossCameraInitStateAttackSet2(void)
{
  struct {
    BtlCameraKeyFrame start;
    BtlCameraKeyFrame end;
  } work;
  float duration;

  btlCameraLookAtQuat(&work.start.rot, gBtlBossCameraAttackSet2StartPos, &gBtlBossCameraAttackSet2StartLook, &gBtlAxisY);
  work.start.pos = gBtlBossCameraAttackSet2StartPos[0];
  btlCameraLookAtQuat(&work.end.rot, gBtlBossCameraAttackSet2EndPos, &gBtlBossCameraAttackSet2EndLook, &gBtlAxisY);
  work.end.pos = gBtlBossCameraAttackSet2EndPos[0];
  duration = (float)gBtlBossCameraAttackSet2Frames[0] / 30.0f;
  btlMainCurveSetPoses(&gBtl->camera.curve, &work.start, &work.end, 1);
  btlCameraSetCurveDuration(&gBtl->camera, duration);
}

/* Places the units for encounter 0x1c8 (Cowardly Maya): sets each party and enemy unit's position, formation cell and
 * slot. */
// FUN_002e9170
void btlBossPlaceUnits1C8(void)
{
    VoiceXZ positions[2] = {{0.0f, -250.0f}, {200.0f, 150.0f}};
    RwV3d position;
    BtlUnit* primaryUnit;
    BtlUnit* secondaryUnit;
    s16 index;
    VoiceXZ* selected;

    position.y = 0.0f;
    for (primaryUnit = gBtl->unitLists[UNIT_GENUS_PC].head;
         primaryUnit != NULL; primaryUnit = primaryUnit->next) {
        if (primaryUnit->charId == 1) {
            position.x = -300.0f;
            position.z = 200.0f;
            primaryUnit->formationSlot = 0;
        } else {
            position.x = 0.0f;
            position.z = 0.0f;
        }
        btlTargetPositionToCell(&primaryUnit->cellX,&primaryUnit->cellZ,&position);
        btlUnitSetPos(primaryUnit, &position);
    }

    index = 0;
    for (secondaryUnit = gBtl->unitLists[UNIT_GENUS_EC].head;
         secondaryUnit != NULL; secondaryUnit = secondaryUnit->next) {
        selected = &positions[index];
        position.x = selected->x;
        position.z = selected->z;
        index++;
        btlTargetPositionToCell(&secondaryUnit->cellX,&secondaryUnit->cellZ,&position);
        btlUnitSetPos(secondaryUnit, &position);
    }
}

/* Places the units for encounter 0x1a0 (Priestess): party at fixed positions, the Priestess (0x100) and her Muttering
 * Tiara units (0x113 / 0x114) at theirs, with their formation cells. */
// FUN_002e92c0
void btlBossPlaceUnits1A0(void)

{
  RwV3d position;
  u16 value;
  BtlUnit* unit;

  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != 0; unit = unit->next) {
    value = unit->charId;
    switch (value) {
    case PC_HERO:
      position.x = -250.0f;
      position.z = 500.0f;
      unit->formationSlot = 0;
      break;
    case PC_YUKARI:
      position.x = 250.0f;
      position.z = 500.0f;
      unit->formationSlot = 2;
      break;
    case PC_JUNPEI:
      position.x = 0.0f;
      position.z = 400.0f;
      unit->formationSlot = 1;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != 0; unit = unit->next) {
    value = unit->charId;
    switch (value) {
    case CHAR_PRIESTESS:
      position.x = 0.0f;
      position.z = -400.0f;
      break;
    case CHAR_MUTTERING_TIARA_113:
      position.x = -200.0f;
      position.z = 100.0f;
      break;
    case CHAR_MUTTERING_TIARA_114:
      position.x = 200.0f;
      position.z = 100.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  return;
}

#pragma opt_loop_invariants on
/* Boss opening hook for encounter 0x1a0 (Priestess): allocates the formation state, loads boss pak file 1, finds the
 * hero and party members by character id (1, 2, 5, ...) and queues the opening cut-in packets. */
// FUN_002e9450
void btlBossStart1A0(void)
{
  BtlUnit* source;
  BtlUnit* target;
  void* object;
  BtlPacket* packet;
  BtlUnit* unit;
  BtlUnit* enemy;
  BtlUnit* firstSelected;
  BtlUnit* secondSelected;
  BtlUnit* thirdSelected;
  BtlPacket* raw;

  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(1));
  source = NULL;
  firstSelected = NULL;
  secondSelected = NULL;
  thirdSelected = NULL;
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case PC_HERO:
      source = unit;
      break;
    case PC_YUKARI:
      firstSelected = unit;
      break;
    case PC_JUNPEI:
      secondSelected = unit;
      break;
    default:
      thirdSelected = unit;
      break;
    }
  }
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head;
       enemy != NULL; enemy = enemy->next) {
    switch (enemy->charId) {
    case CHAR_PRIESTESS:
      target = enemy;
      break;
    }
  }
  raw = btlFormationDispatchPacketNew(firstSelected, secondSelected, thirdSelected);
  btlPacketRegister(raw, 1);
  packet = btlFormationCreatePacket(object, source, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  raw = btlFormationDispatchPacketNew(0, 0, 0);
  raw->waitType = 4;
  raw->parentUID = packet->uid;
  btlPacketRegister(raw, 1);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* Removing this loses btlBossEnemyDead1A0 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
/* Defeat scene of encounter 0x1a0 (Priestess): queues the boss archive's formation record, the voice, the Priestess's
 * animation and camera packets. */
// FUN_002e95f0
void btlBossEnemyDead1A0(void)
{
    BtlUnit* target;
    void* object;
    BtlPacket* parent;
    BtlUnit* unit;
    BtlPacket* packet;

    gBtl->flags &= ~0x02000000;
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(2));
    target = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_PRIESTESS:
            target = unit;
            break;
        }
    }
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A0_99.ADX");
    btlPacketRegister(packet, 1);
    parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
    parent->preUpdateDelay = 3;
    btlPacketRegister(parent, 1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 0);
    packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


// FUN_002e97e0
int btlBossCheck1A0(void)
{
  /* Caller-specific return width: retail consumes only the s32 result in this path. */
  BtlUnit* enemy;
  BtlAction* action;
  s32 found;
  BtlUnit* unit;
  BtlPacket* packet;
  BtlTargetResult data;

  found = 0;
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head;
       enemy != NULL; enemy = enemy->next) {
    if (enemy->charId == CHAR_PRIESTESS &&
        datCalcIsDead(enemy->datUnit, 0) != 0) {
      found = 1;
      break;
    }
  }
  if (found != 0) {
    btlTargetResultReset(&data);
    data.hpDelta = -0xfffff;
    for (action = gBtl->actionList.tail;
         action != NULL; action = action->prev) {
      if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC &&
            unit->charId != CHAR_PRIESTESS &&
            datCalcIsDead(unit->datUnit, 0) == 0) {
          packet = btlTargetCreateResultPacket(action, action, &data, 1, 1);
          btlPacketRegister(packet, 1);
          packet = btlUnitCreateAnimPacket(unit, 2, 0, 1.0f, 0);
          btlPacketRegister(packet, 1);
        }
      }
    }
  }
  return found;
}

/* Boss hook of btlBossPlaceUnits (Empress, Emperor): puts the party and enemy units at their start positions. */
// FUN_002e9950
void btlBossPlaceUnits1A1(void)
{
  u16 value;
  BtlUnit* unit;
  RwV3d position;
  
  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != 0; unit = unit->next) {
    value = unit->charId;
    switch (value) {
    case PC_HERO:
      position.x = -300.0f;
      position.z = 250.0f;
      unit->formationSlot = 0;
      break;
    case PC_JUNPEI:
      position.x = 300.0f;
      position.z = 250.0f;
      unit->formationSlot = 2;
      break;
    case PC_AKIHIKO:
      position.x = 0.0f;
      position.z = 350.0f;
      unit->formationSlot = 1;
      break;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit,&position);
  }
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != 0; unit = unit->next) {
    value = unit->charId;
    switch (value) {
    case CHAR_EMPRESS:
      position.x = -250.0f;
      position.z = -350.0f;
      break;
    case CHAR_EMPEROR:
      position.x = 250.0f;
      position.z = -350.0f;
      break;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit,&position);
  }
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossStart (Empress, Emperor): plays the encounter's opening (formation record of the boss pak,
 * packets). */
// FUN_002e9ac0
void btlBossStart1A1(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* packet;
  BtlUnit* unit;
  BtlUnit* firstSelected;
  BtlUnit* secondSelected;
  BtlUnit* thirdSelected;
  BtlPacket* raw;

  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(1));
  target = NULL;
  firstSelected = NULL;
  secondSelected = NULL;
  thirdSelected = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case PC_HERO:
      target = unit;
      break;
    case PC_JUNPEI:
      firstSelected = unit;
      break;
    case PC_AKIHIKO:
      secondSelected = unit;
      break;
    default:
      thirdSelected = unit;
      break;
    }
  }
  raw = btlFormationDispatchPacketNew(firstSelected, secondSelected, thirdSelected);
  btlPacketRegister(raw, 1);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  raw = btlFormationDispatchPacketNew(0, 0, 0);
  raw->waitType = 4;
  raw->parentUID = packet->uid;
  btlPacketRegister(raw, 1);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Init of the boss voice scene of Empress / Emperor: queue the scene packets (voice ADX, formation record, camera)
 * for the acting boss. */
// FUN_002e9c20
void btlBossVoiceScene1A1Init(BtlAction* action)
{
    BtlUnit* unit;
    void* object;
    BtlPacket* parent;
    BtlPacket* packet;

    gBtl->flags &= ~0x02000000;
    gBtl->flags |= BTL_FLAG_80000;
    unit = action->unit;
    object = btlFormationAllocState(0);
    switch (unit->charId) {
    case CHAR_EMPRESS:
        btlFormationCopyRecord(object, btlBossGetPakFile(2));
        packet = btlSoundCreateStreamPacket(
            HSND_CHANNEL_EVENT_ADX, "E1A1_98.ADX");
        btlPacketRegister(packet, 1);
        break;
    case CHAR_EMPEROR:
        btlFormationCopyRecord(object, btlBossGetPakFile(3));
        packet = btlSoundCreateStreamPacket(
            HSND_CHANNEL_EVENT_ADX, "E1A1_99.ADX");
        btlPacketRegister(packet, 1);
        break;
    }
    parent = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
    parent->preUpdateDelay = 2;
    parent->actionUID = action->uid;
    btlPacketRegister(parent, 1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreatePosRotColPacket(unit, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, 1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, 0);
    packet = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    if (btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD) == 1) {
        packet = btlTargetCreateEmptyPacket();
        packet->preUpdateDelay = 0x2d;
        btlPacketRegister(packet, 1);
        packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_ONE_ENEMY_LEFT_PRAISE);
        packet->preUpdateDelay = 0x2d;
        btlPacketRegister(packet, 1);
    }
    gBtl->flags |= BTL_FLAG_RESET_PENDING;
    gBtl->pendingResetFlags |= (BTL_RESET_UNIT_IDLE | BTL_RESET_FORMATION | BTL_RESET_CAMERA);
    btlFormationReleaseState(object);
}

/* Update of the boss voice scene of Empress / Emperor: wait for the scene packets, then end the scene. */
// FUN_002e9f10
u32 btlBossVoiceScene1A1Update(BtlAction* action)
{
    BtlPacket* packet;

    if (action != btlOrderGetActionPlaying())
    {
        if ((action->unit->flags3 & BTLUNIT_FLAG3_ENDURE) != 0)
        {
            return 1;
        }
    }
    else
    {
        action->unit->flags3 &= ~BTLUNIT_FLAG3_ENDURE;
    }

    packet = btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX);
    if (packet == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        btlTargetKillOrEndureUnit(action, 0);
        btlOrderRemoveActionAll(action);
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}

/* Boss hook of btlBossPlaceUnits (Hierophant): puts the party and enemy units at their start positions. */
// FUN_002ea060
void btlBossPlaceUnits1A2(void)
{
  BtlUnit* unit1;
  BtlUnit* unit2;
  u16 kind;
  s16 index;
  VoiceXZ positions[2] = {{-350.0f, 250.0f}, {350.0f, 250.0f}};
  VoiceXZ* point;
  RwV3d position;
  s16 slots[2] = {0, 3};

  index = 0;
  position.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    kind = unit1->charId;
    if (kind == 1) {
      position.x = 150.0f;
      position.z = 450.0f;
      unit1->formationSlot = 2;
    }
    else if (kind == 2) {
      position.x = -150.0f;
      position.z = 450.0f;
      unit1->formationSlot = 1;
    }
    else {
      point = &positions[index];
      position.x = point->x;
      position.z = point->z;
      unit1->formationSlot = slots[index];
      index++;
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&position);
    btlUnitSetPos(unit1,&position);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    kind = unit2->charId;
    switch (kind) {
    case 0x103:
      position.x = 0.0f;
      position.z = -300.0f;
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&position);
    btlUnitSetPos(unit2,&position);
  }
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Hierophant): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002ea210
void btlBossEnemyDead1A2(void)
{
    BtlUnit* target;
    void* object;
    BtlPacket* parent;
    BtlUnit* unit;
    BtlPacket* packet;

    gBtl->flags &= ~0x02000000;
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(2));
    target = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_HIEROPHANT:
            target = unit;
            break;
        }
    }
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A2_99.ADX");
    btlPacketRegister(packet, 1);
    parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
    parent->preUpdateDelay = 3;
    btlPacketRegister(parent, 1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 0);
    packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Boss hook of btlBossPlaceUnits (Lovers): puts the party and enemy units at their start positions. */
// FUN_002ea400
void btlBossPlaceUnits1A3(void)
{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-350.0f, 250.0f}, {-150.0f, 450.0f}, {350.0f, 250.0f}};
  RwV3d scratch;
  s16 value2[3] = {0, 1, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = 150.0f;
      scratch.z = 450.0f;
      unit1->formationSlot = 2;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    switch (unit2->charId) {
    case CHAR_LOVERS:
      scratch.x = 0.0f;
      scratch.z = -300.0f;
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Lovers): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002ea590
void btlBossEnemyDead1A3(void)
{
    BtlUnit* target;
    void* object;
    BtlPacket* parent;
    BtlUnit* unit;
    BtlPacket* packet;

    gBtl->flags &= ~0x02000000;
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(2));
    target = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_LOVERS:
            target = unit;
            break;
        }
    }
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A3_99.ADX");
    btlPacketRegister(packet, 1);
    parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
    parent->preUpdateDelay = 3;
    btlPacketRegister(parent, 1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 0);
    packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Boss hook of btlBossOnActionCreate (Chariot, Justice, ???): sets the boss unit's flags (and, per encounter, its
 * persona or turn-order entry) when its action is created. */
// FUN_002ea780
void btlBossOnActionCreate1A4(BtlAction* action)
{
    BtlUnit* unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC)
        {
            switch (unit->charId)
            {
            case CHAR_115:
                unit->datUnit->flags |= UNIT_FLAG_FORCE_ENDURE_RESULT;
                unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                return;
            case CHAR_CHARIOT:
                unit->flags3 |= BTLUNIT_FLAG3_UNK400;
            case CHAR_JUSTICE:
                unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                unit->flags3 |= BTLUNIT_FLAG3_USE_REVIVE_ANIM_19;
                unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                unit->flags3 &= ~BTLUNIT_FLAG3_IN_BATTLE;
                action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
                btlOrderRemoveActionAll(action);
                break;
            default:
                return;
            }
        }
    }
}

/* Boss hook of btlBossPlaceUnits (Chariot, Justice, ???): puts the party and enemy units at their start positions. */
// FUN_002EA860
void btlBossPlaceUnits1A4(void)
{
  BtlUnit* unit;
  BtlUnit* enemy;
  s16 index;
  VoiceXZ *entry;
  VoiceXZ xz[3] = {{-3.5e+02f, 2.5e+02f}, {1.5e+02f, 4.5e+02f}, {3.5e+02f, 2.5e+02f}};
  RwV3d position;
  s16 ids[3] = {0, 2, 3};
  index = 0;
  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != 0; unit = unit->next) {
    if (unit->charId == 1) {
      position.x = -150.0f;
      position.z = 450.0f;
      unit->formationSlot = 1;
    }
    else {
      entry = &xz[index];
      position.x = entry->x;
      position.z = entry->z;
      unit->formationSlot = ids[index];
      index++;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head; enemy != 0; enemy = enemy->next) {
    switch (enemy->charId) {
    case CHAR_CHARIOT:
      position.x = -300.0f;
      position.z = -400.0f;
      break;
    case CHAR_JUSTICE:
      position.x = 300.0f;
      position.z = -500.0f;
      break;
    case CHAR_115:
      position.x = 0.0f;
      position.z = -400.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&enemy->cellX,&enemy->cellZ,&position);
    btlUnitSetPos(enemy, &position);
  }
}

#pragma opt_propagation off
/* Boss hook of btlBossOnUnitLoad (Chariot, Justice, ???): adjusts the boss units after they are loaded. */
// FUN_002EAA40
void btlBossOnUnitLoad1A4(void)
{
    BtlUnit* unit;
    BtlUnit* selected;
    Model* model105;
    Model* model106;
    s8 voiceValue;
    selected = 0;
    model105 = 0;
    model106 = 0;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != 0;
         unit = unit->next)
    {
        switch (unit->charId)
        {
        case CHAR_CHARIOT:
            model105 = unit->mdl;
            btlTargetRemoveUnitObstacle(unit);
            break;
        case CHAR_JUSTICE:
            model106 = unit->mdl;
            btlTargetRemoveUnitObstacle(unit);
            break;
        case CHAR_115:
            selected = unit;
            break;
        }
    }
    mdlCreateAttachedWpnFromModel(selected->mdl, 0, model105);
    mdlCreateAttachedWpnFromModel(selected->mdl, 1, model106);
    btlUnitUpdateIdleAnimFromStatus(selected, 0);
    voiceValue = selected->idleAnimMode;
    btlUnitAnimate(selected, selected->idleAnimId, 0, selected->idleAnimSpeed, voiceValue);
    btlUnitSetRandomAnimFrame(selected);
}
#pragma opt_propagation on


// FUN_002eab70
void btlBoss1A4QueueChar115Scene(void)

{
  btlVoiceQueueScene(btlBossVoiceScene1A4Char115Init, btlBossVoiceScene1A4Char115Update, NULL);
  return;
}

// FUN_002eabb0
void btlBoss1A4QueueSceneB(void)

{
  btlVoiceQueueScene(btlBossVoiceScene1A4BInit, btlBossVoiceScene1A4BUpdate, NULL);
  return;
}

/* measured: btlBossVoiceScene1A4Char115Init 29 -> 21 edits with u16 hp/maxHp locals, 21 -> 0 with the declaration order below (both pragmas on): opt_loop_invariants on + opt_lifetimes on, u16 hp/maxHp locals (retail repeats the 0xFFFF mask and loads the constant 1 with daddiu), `(maxHp < hp) ? maxHp : hp` (an if with an empty arm compiles to one branch) and the declaration order below. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of the boss voice scene of the extra '???' unit (char 0x115) of Chariot + Justice: queue the scene packets
 * (voice ADX, formation record, camera) for the acting boss. */
// FUN_002eabf0
void btlBossVoiceScene1A4Char115Init(BtlAction* unused)
{
    BtlAction* merged;
    struct BtlFormationState* formation;
    BtlAction* action;
    u16 maxHp;
    BtlPacket* effectPacket;
    BtlUnit* unit;
    char formationName[0x80];
    u16 hp;
    BtlPacket* formPacket;
    BtlPacket* groupPacket;
    BtlPacket* packet;
    BtlUnit* units[2];
    BtlPacket* sePacket;

    datSetFlagOn(FLG_BOSS_1A4_CHAR115_SCENE_STARTED);
    gBtl->flags |= BTL_FLAG_80000;
    units[0] = NULL;
    units[1] = NULL;
    for (action = gBtl->actionList.tail; action != NULL; action = action->prev) {
        if (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) {
            unit = action->unit;
            if (unit->genus == UNIT_GENUS_EC) {
                switch (unit->charId) {
                case CHAR_115:
                    if (action->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) {
                        unit->flags3 &= ~BTLUNIT_FLAG3_IN_BATTLE;
                        action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
                        btlOrderRemoveActionAll(action);
                        btlTargetRemoveUnitObstacle(unit);
                        datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_ALL);
                        btlUnitUpdateIdleAnimFromStatus(unit, 6);
                    }
                    merged = action;
                    break;
                case CHAR_CHARIOT:
                case CHAR_JUSTICE:
                    if (!(action->activeFlags & BTLACTION_ACTIVE_IN_BATTLE)) {
                        unit->flags3 |= BTLUNIT_FLAG3_IN_BATTLE;
                        action->activeFlags |= BTLACTION_ACTIVE_IN_BATTLE;
                        btlOrderAddAction(action);
                        btlTargetAddUnitObstacle(unit, NULL);
                        datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_ALL);
                        btlUnitUpdateIdleAnimFromStatus(unit, 6);
                    }
                    units[unit->charId != CHAR_CHARIOT] = unit;
                    break;
                }
            }
        }
    }
    bpRootRebuildPartyPanels();
    hp = datCalcGetHp(merged->unit->datUnit);
    if (hp == 0) {
        hp = 1;
    }
    maxHp = datCalcGetMaxHp(units[0]->datUnit);
    maxHp = (maxHp < hp) ? maxHp : hp;
    datCalcSetHp(units[0]->datUnit, maxHp);
    maxHp = datCalcGetMaxHp(units[1]->datUnit);
    maxHp = (maxHp < hp) ? maxHp : hp;
    datCalcSetHp(units[1]->datUnit, maxHp);
    btlUnitUpdateIdleAnimFromStatus(units[0], 6);
    btlUnitUpdateIdleAnimFromStatus(units[1], 6);
    btlVoiceSetSceneAction(merged);
    formation = btlFormationAllocState(0);
    btlEffectFormatSkillBedPath(SKILL_SEPARATE, formationName);
    effectPacket = btlFormationCreateNamedPacket(formation, formationName, 0);
    effectPacket->actionUID = merged->uid;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
    sePacket = btlSoundCreateSkillSEPacket(SKILL_SEPARATE, 0);
    sePacket->waitType = 4;
    sePacket->parentUID = effectPacket->uid;
    btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, units[0], units[1], 0, 0);
    formPacket->waitType = 4;
    formPacket->parentUID = effectPacket->uid;
    formPacket->preUpdateWait.type = 4;
    formPacket->preUpdateWait.value = sePacket->uid;
    formPacket->actionUID = merged->uid;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    if (gBtl->bossSlots[0].value == 0) {
        packet = btlTargetCreateEmptyPacket();
        packet->preUpdateDelay = 0x1e;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_CHARIOT_JUSTICE_SPLIT);
        packet->preUpdateDelay = 0x1e;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        gBtl->bossSlots[0].value = 1;
    }
    groupPacket = btlUnitCreateHidePacket(merged->unit);
    groupPacket->waitType = 5;
    groupPacket->parentUID = formPacket->uid;
    groupPacket->preUpdateDelay = 3;
    groupPacket->actionUID = merged->uid;
    btlPacketRegister(groupPacket, BTLPACKET_TYPE_0);
    packet = btlEffectCreateSkillNameMessagePacket(merged->unit, SKILL_SEPARATE);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    packet = btlUnitCreateShowPacket(units[0]);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreateShowPacket(units[1]);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreateAnimPacket(units[0], 0x18, 0, 1.0f, 0);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlUnitCreateAnimPacket(units[1], 0x18, 0, 1.0f, 0);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlSoundCreateUnitCuePacket(units[0], 0xe, 0, 3);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    gBtl->flags |= BTL_FLAG_RESET_PENDING;
    gBtl->pendingResetFlags |= (BTL_RESET_UNIT_IDLE | BTL_RESET_FORMATION | BTL_RESET_CAMERA);
    btlFormationReleaseState(formation);
}
#pragma pop

// FUN_002eb250
u32 btlBossVoiceScene1A4Char115Update(BtlAction* action)
{
    BtlPacket* packet;

    packet = btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX);
    if (packet == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        return 0;
    }

    return 1;
}

/* measured: btlBossVoiceScene1A4BInit needs both opt_loop_invariants on and opt_lifetimes on (the register colours follow the declaration order: formation, formPacket, groupPacket, statePacket last, nd 11 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of voice scene B of encounter 0x1A4 (Chariot, Justice). */
// FUN_002eb2c0
void btlBossVoiceScene1A4BInit(BtlAction* unused)
{
    BtlPacket* packet;
    u16 hpA;
    BtlAction* action;
    BtlPacket* leftPacket;
    BtlUnit* unit;
    BtlPacket* effectPacket;
    BtlUnit* units[2];
    char formationName[0x80];
    u16 maxHp;
    BtlPacket* sePacket;
    BtlPacket* cameraPacket;
    BtlPacket* rightPacket;
    s32 total;
    BtlAction* merged;
    u16 hp;
    struct BtlFormationState* formation;
    BtlPacket* formPacket;
    BtlPacket* groupPacket;
    BtlPacket* statePacket;

    gBtl->flags |= BTL_FLAG_80000;
    units[0] = NULL;
    units[1] = NULL;
    for (action = gBtl->actionList.tail; action != NULL; action = action->prev) {
        if (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) {
            unit = action->unit;
            if (unit->genus == UNIT_GENUS_EC) {
                switch (unit->charId) {
                case CHAR_115:
                    if (!(action->activeFlags & BTLACTION_ACTIVE_IN_BATTLE)) {
                        unit->flags3 |= BTLUNIT_FLAG3_IN_BATTLE;
                        action->activeFlags |= BTLACTION_ACTIVE_IN_BATTLE;
                        btlOrderAddAction(action);
                        btlTargetAddUnitObstacle(unit, NULL);
                        datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_ALL);
                        btlUnitUpdateIdleAnimFromStatus(unit, 6);
                    }
                    merged = action;
                    break;
                case CHAR_CHARIOT:
                case CHAR_JUSTICE:
                    if (action->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) {
                        unit->flags3 &= ~BTLUNIT_FLAG3_IN_BATTLE;
                        action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
                        btlOrderRemoveActionAll(action);
                        btlTargetRemoveUnitObstacle(unit);
                        datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_ALL);
                        btlUnitUpdateIdleAnimFromStatus(unit, 6);
                    }
                    units[unit->charId != CHAR_CHARIOT] = unit;
                    break;
                }
            }
        }
    }
    bpRootRebuildPartyPanels();
    hpA = datCalcGetHp(units[0]->datUnit);
    total = hpA + datCalcGetHp(units[1]->datUnit);
    hp = total / 2;
    if (hp == 0) {
        hp = 1;
    }
    maxHp = datCalcGetMaxHp(merged->unit->datUnit);
    maxHp = (maxHp < hp) ? maxHp : hp;
    datCalcSetHp(merged->unit->datUnit, maxHp);
    btlUnitUpdateIdleAnimFromStatus(merged->unit, 6);
    btlVoiceSetSceneAction(merged);
    formation = btlFormationAllocState(0);
    btlEffectFormatSkillBedPath(SKILL_UNITE, formationName);
    effectPacket = btlFormationCreateNamedPacket(formation, formationName, 0);
    effectPacket->actionUID = merged->uid;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
    sePacket = btlSoundCreateSkillSEPacket(SKILL_UNITE, 0);
    sePacket->waitType = 4;
    sePacket->parentUID = effectPacket->uid;
    btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, units[0], units[1], 0, 0);
    formPacket->waitType = 4;
    formPacket->parentUID = effectPacket->uid;
    formPacket->preUpdateWait.type = 4;
    formPacket->preUpdateWait.value = sePacket->uid;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    groupPacket = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    groupPacket->waitType = 5;
    groupPacket->parentUID = formPacket->uid;
    groupPacket->preUpdateDelay = 3;
    groupPacket->actionUID = merged->uid;
    btlPacketRegister(groupPacket, BTLPACKET_TYPE_1);
    packet = btlEffectCreateSkillNameMessagePacket(merged->unit, SKILL_UNITE);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    packet = btlUnitCreateAnimPacket(units[0], 0x17, 0, 1.0f, 0);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlUnitCreateAnimPacket(units[1], 0x17, 0, 1.0f, 0);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    leftPacket = btlUnitCreateWaitIdleAnimPacket(units[0]);
    leftPacket->waitType = 4;
    leftPacket->parentUID = groupPacket->uid;
    leftPacket->actionUID = merged->uid;
    btlPacketRegister(leftPacket, BTLPACKET_TYPE_1);
    packet = btlUnitCreateAnimPacket(units[0], 0x19, 8, 1.0f, 1);
    packet->waitType = 4;
    packet->parentUID = leftPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    rightPacket = btlUnitCreateWaitIdleAnimPacket(units[1]);
    rightPacket->waitType = 4;
    rightPacket->parentUID = groupPacket->uid;
    rightPacket->actionUID = merged->uid;
    btlPacketRegister(rightPacket, BTLPACKET_TYPE_1);
    packet = btlUnitCreateAnimPacket(units[1], 0x19, 8, 1.0f, 1);
    packet->waitType = 4;
    packet->parentUID = rightPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = groupPacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    statePacket = btlFormationCreateResetPacket(UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    statePacket->waitType = 4;
    statePacket->parentUID = formPacket->uid;
    statePacket->actionUID = merged->uid;
    btlPacketRegister(statePacket, BTLPACKET_TYPE_0);
    cameraPacket = btlCameraCreateSetStatePacket(merged, BTLCAMERA_STATE_RESET);
    cameraPacket->waitType = 4;
    cameraPacket->parentUID = statePacket->uid;
    cameraPacket->postUpdateDelay = 0x1e;
    cameraPacket->actionUID = merged->uid;
    btlPacketRegister(cameraPacket, BTLPACKET_TYPE_0);
    packet = btlUnitCreateShowPacket(merged->unit);
    packet->waitType = 4;
    packet->parentUID = statePacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreateReturnToIdleAnimPacket(merged->unit, 0);
    packet->waitType = 4;
    packet->parentUID = statePacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreateHidePacket(units[0]);
    packet->waitType = 4;
    packet->parentUID = statePacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreateHidePacket(units[1]);
    packet->waitType = 4;
    packet->parentUID = statePacket->uid;
    packet->actionUID = merged->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlFormationReleaseState(formation);
}
#pragma pop

// FUN_002eb9e0
u32 btlBossVoiceScene1A4BUpdate(BtlAction* action)
{
    BtlPacket* packet;

    packet = btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX);
    if (packet == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        return 0;
    }

    return 1;
}

#pragma push
#pragma opt_loop_invariants on
/* measured: btlBossVoiceScene1A4ChariotJusticeInit 13 -> 0 edits (281/281) with opt_propagation off + opt_pulloutconstants off (opt_propagation on folds current==NULL to action==NULL and permutes $s5/$s6/$s7; opt_propagation off alone is 57 edits / 285 insns). */
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Init of the boss voice scene of Chariot / Justice: queue the scene packets (voice ADX, formation record, camera)
 * for the acting boss. */
// FUN_002eba50
void btlBossVoiceScene1A4ChariotJusticeInit(BtlAction* action)
{
    BtlPacket* packet;
    BtlUnit* unit;
    BtlUnit* pair[2];
    BtlAction* current;
    BtlUnit* dead[2];
    BtlPacket* animPacket;
    s32 phase;
    struct BtlFormationState* formation;
    s32 i;
    BtlUnit* first;
    BtlUnit* second;

    gBtl->flags &= ~0x02000000;
    gBtl->flags |= BTL_FLAG_80000;
    current = action;
    if (current == NULL) {
        for (current = gBtl->actionList.tail; current != NULL; current = current->prev) {
            if ((current->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) && current->unit->genus == UNIT_GENUS_EC && current->unit->charId == CHAR_115) {
                break;
            }
        }
    }
    phase = 0;
    dead[0] = NULL;
    dead[1] = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next) {
        if (datCalcIsDead(unit->datUnit, 0) != 0) {
            switch (unit->charId) {
            case CHAR_CHARIOT:
                dead[0] = unit;
                break;
            case CHAR_JUSTICE:
                dead[1] = unit;
                break;
            }
        }
    }
    if (dead[0] == NULL || dead[1] == NULL) {
        for (i = 0; i < 2; i++) {
            if (dead[i] != NULL) {
                animPacket = btlUnitCreateAnimPacket(dead[i], BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
                btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            }
        }
        return;
    }
    formation = btlFormationAllocState(0);
    if (action == NULL) {
        pair[0] = dead[0];
        pair[1] = dead[1];
        first = pair[0];
        second = pair[1];
        phase = 2;
        btlPacketRegister(btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A4_97.ADX"), BTLPACKET_TYPE_1);
    } else if (current->unit == dead[0]) {
        pair[0] = dead[0];
        pair[1] = NULL;
        first = dead[0];
        second = dead[0];
        phase = 3;
        btlPacketRegister(btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A4_98.ADX"), BTLPACKET_TYPE_1);
    } else if (current->unit == dead[1]) {
        pair[0] = dead[1];
        pair[1] = NULL;
        first = dead[1];
        second = dead[1];
        phase = 4;
        btlPacketRegister(btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A4_99.ADX"), BTLPACKET_TYPE_1);
    }
    btlFormationCopyRecord(formation, btlBossGetPakFile(phase));
    for (i = 0; i < 2; i++) {
        if (pair[i] != NULL) {
            animPacket = btlUnitCreateAnimPacket(pair[i], BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
            animPacket->preUpdateDelay = 3;
            animPacket->actionUID = current->uid;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
        }
    }
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = current->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next) {
        packet = btlUnitCreatePosRotColPacket(unit, NULL, &gBtlQuatIdentity, NULL);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        packet->actionUID = current->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = current->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlFormationCreatePacket(formation, first, second, 0, 0x200);
    packet->actionUID = current->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(formation);
}
#pragma pop

#pragma opt_loop_invariants on
/* Update of the boss voice scene of Chariot / Justice: wait for the scene packets, then end the scene. */
// FUN_002ebec0
u32 btlBossVoiceScene1A4ChariotJusticeUpdate(BtlAction* action)
{
    BtlPacket* packet;
    u8 genus = UNIT_GENUS_EC;
    u16 charId = 0x115;

    if (action == NULL)
    {
        action = gBtl->actionList.tail;
        while (action != NULL)
        {
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0 ||
                action->unit->genus != genus ||
                action->unit->charId != charId)
            {
                action = action->prev;
            }
            else
            {
                break;
            }
        }
    }

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}
#pragma opt_loop_invariants off


/* Boss hook of btlBossPlaceUnits (Hermit): puts the party and enemy units at their start positions. */
// FUN_002ec000
void btlBossPlaceUnits1A5(void)
{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-3.5e+02f, 2.5e+02f}, {-1.5e+02f, 4.5e+02f}, {3.5e+02f, 2.5e+02f}};
  RwV3d scratch;
  s16 value2[3] = {0, 1, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = 150.0f;
      scratch.z = 450.0f;
      unit1->formationSlot = 2;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    switch (unit2->charId) {
    case CHAR_HERMIT:
      scratch.x = 0.0f;
      scratch.z = -400.0f;
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}

/* Boss hook of btlBossOnHitResult (Hermit): adjusts the result of an attack on the boss. */
// FUN_002ec190
void btlBossOnHitResult1A5(BtlAction* source, BtlAction* target, BtlTargetResult* result)
{
    if (source->unit->genus == UNIT_GENUS_EC &&
        source->unit->charId == CHAR_HERMIT &&
        (result->flags & BTL_RESULT_FLAG_GIGA_SPARK) != 0)
    {
        gBtl->bossSlots[0].value = 0;
    }

    if (target->unit->genus == UNIT_GENUS_EC && target->unit->charId == CHAR_HERMIT)
    {
        if ((result->statusFlags & UNIT_BADSTATUS_DOWN) != 0)
        {
            gBtl->bossSlots[0].value = 0;
            gBtl->bossSlots[3].shortValue = 2;
        }
        else if (result->hpDelta < 0 && btlBoss1A5GetSpecialState() == 1)
        {
            if (gBtl->bossSlots[3].shortValue < 2)
            {
                (gBtl->bossSlots[3].shortValue)++;
            }
        }

        if (result->hpDelta < 0)
        {
            if (gBtl->bossSlots[1].state > -result->hpDelta)
            {
                gBtl->bossSlots[1].state += result->hpDelta;
            }
            else
            {
                gBtl->bossSlots[1].state = 0;
            }
        }
    }
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Hermit): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002ec2c0
void btlBossEnemyDead1A5(void)
{
    BtlUnit* target;
    void* object;
    BtlPacket* parent;
    BtlUnit* unit;
    BtlPacket* packet;

    gBtl->flags &= ~0x02000000;
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(2));
    target = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_HERMIT:
            target = unit;
            break;
        }
    }
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A5_99.ADX");
    btlPacketRegister(packet, 1);
    parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
    parent->preUpdateDelay = 3;
    btlPacketRegister(parent, 1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 0);
    packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Boss hook of btlBossUpdateUnit (Hermit): per-frame update of the boss unit. */
// FUN_002ec4b0
void btlBossUpdateUnit1A5(BtlUnit* unit)
{
    if (unit->genus == UNIT_GENUS_EC &&
        unit->charId == CHAR_HERMIT &&
        (unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        if (gBtl->bossSlots[2].state != 0)
        {
            u8* field = &unit->mdl->runtimeData.cueAndEffectState.tint.a;
            if (*field < 0xdf)
                *field += 0x20;
            else
                *field = 0xff;
        }
        else
        {
            u8* field = &unit->mdl->runtimeData.cueAndEffectState.tint.a;
            if (0x20 < *field)
                *field -= 0x20;
            else
                *field = 0;
        }
    }
}

// FUN_002ec560
void btlBoss1A5SetSpecialState(u32 value)

{
  if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_HERMIT) {
    gBtl->bossSlots[0].value = 1;
    gBtl->bossSlots[1].value = value;
  }
  return;
}

// FUN_002ec590
u32 btlBoss1A5GetSpecialState(void)

{
  u32 state;
  
  if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_HERMIT) {
    state = gBtl->bossSlots[0].value;
  }
  else {
    state = 0;
  }
  return state;
}

/* Boss hook of btlBossPlaceUnits (Fortune, Strength): puts the party and enemy units at their start positions. */
// FUN_002EC5C0
void btlBossPlaceUnits1A6(void)
{
  BtlUnit* unit;
  BtlUnit* enemy;
  s16 index;
  VoiceXZ *entry;
  VoiceXZ xz[3] = {{-4e+02f, 4e+02f}, {-1.5e+02f, 5.5e+02f}, {4e+02f, 4e+02f}};
  RwV3d position;
  s16 ids[3] = {0, 1, 3};
  index = 0;
  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != 0; unit = unit->next) {
    if (unit->charId == 1) {
      position.x = 150.0f;
      position.z = 550.0f;
      unit->formationSlot = 2;
    }
    else {
      entry = &xz[index];
      position.x = entry->x;
      position.z = entry->z;
      unit->formationSlot = ids[index];
      index++;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head; enemy != 0; enemy = enemy->next) {
    switch (enemy->charId) {
    case CHAR_FORTUNE:
      position.x = -400.0f;
      position.z = -300.0f;
      break;
    case CHAR_STRENGTH:
      position.x = 400.0f;
      position.z = -300.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&enemy->cellX,&enemy->cellZ,&position);
    btlUnitSetPos(enemy, &position);
  }
}

#pragma opt_loop_invariants on
/* Boss opening hook for encounter 0x1a6 (Fortune + Strength): finds the Fortune and Strength units, loads pak file 1
 * into a formation state and queues the opening formation packets. */
// FUN_002ec790
void btlBossStart1A6(void)
{
    void* object;
    BtlPacket* parent;
    BtlUnit* value2;
    BtlUnit* value;
    BtlUnit* unit;
    BtlPacket* packet;

    value2 = NULL;
    value = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_FORTUNE:
            value = unit;
            break;
        case CHAR_STRENGTH:
            value2 = unit;
            break;
        }
    }
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(1));
    parent = btlFormationCreatePacket(object, (value2), (value), 0, 0x200);
    btlPacketRegister(parent, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateUnitCuePacket(value2, 10, 0, 6);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->preUpdateDelay = 0x40;
    btlPacketRegister(packet, 1);
    packet = btlSoundCreateUnitCuePacket(value2, 0xc, 0, 7);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->preUpdateDelay = 0x84;
    btlPacketRegister(packet, 1);
    packet = btlPacketCreateCallbackPacket(btlBoss1A6UpdateRemoveFromTargetsPacket, value);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->preUpdateDelay = 0x8c;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreateAnimPacket((value), 0, 0, 1.0f, 1);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->preUpdateDelay = 0x8c;
    btlPacketRegister(packet, 1);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* W367 stacked probe: opt_lifetimes + opt_dead_assignments nd 911 -> 895; singles 910/896; object 1288/1296. */

/* Boss hook of btlBossUpdateUnit (Fortune, Strength): per-frame update of the boss unit. */
// FUN_002ec990
void btlBossUpdateUnit1A6(BtlUnit* unit)
{
  u16 value2;
  
  if ((unit->genus == UNIT_GENUS_EC) && (unit->charId == CHAR_FORTUNE) &&
      ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)) {
    value2 = (u16)mdlAnimGetId(unit->mdl, 0);
    if ((gBtl->bossSlots[3].state != 0) && (value2 == 6)) {
      unit->mdl->flags = unit->mdl->flags | MDL_FLAG_KEEP_EFFECT_COLOR;
      if (unit->cols[4].a > 1) {
        u8 value;
        value = unit->cols[4].a;
        if (value > 9) {
          unit->cols[4].a = value - 8;
        } else {
          unit->cols[4].a = 1;
        }
        unit->flags2 = unit->flags2 | BTLUNIT_FLAG2_DIRTY;
      }
    } else {
      u8 value;
      unit->mdl->flags = unit->mdl->flags & (0xffff & ~MDL_FLAG_KEEP_EFFECT_COLOR);
      value = unit->cols[4].a;
      if (value < 0xff) {
        if (value < 0xf7) {
          unit->cols[4].a = value + 8;
        } else {
          unit->cols[4].a = 0xff;
        }
        unit->flags2 = unit->flags2 | BTLUNIT_FLAG2_DIRTY;
      }
    }
  }
  return;
}

#pragma opt_loop_invariants on
// FUN_002ecac0
u32 btlBoss1A6IsStrengthAlive(void)
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL;
         unit = unit->next)
    {
        if (unit->charId == CHAR_STRENGTH)
            return datCalcIsDead(unit->datUnit, 0) == 0;
    }
    return 0;
}
#pragma opt_loop_invariants off


// FUN_002ecb30
u32 btlBoss1A6QueueAttackScene(BtlAction* action, s16 selection)
{
    u16 specificId;
    s32 result;

    gBtl->boss1A6WheelSkillId = selection;
    result = datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_PANIC);
    if (result == 0)
    {
        btlVoiceQueueScene(btlBossReset1A6AttackState, btlBossVoiceScene1A6AttackUpdate, action);
    }
    else
    {
        action->target.commandId = BTL_COMMAND_ATTACK;
        specificId = datCalcGetAttackSkillId(action->unit->datUnit);
        action->target.specificId = specificId;
        btlAICommandPickAi(action, 0);
        return 0;
    }
    return 1;
}

/* W367 pragma probe: opt_propagation off nd 1421 -> 1395; on nd 1421; object 1924/2112. */
// FUN_002ecbe0
u32 btlBoss1A6UpdateRemoveFromTargetsPacket(void* data)

{
  BtlAction* action;

  action = btlActionFindByUnit(data);
  gBtl->bossSlots[3].value = 1;
  action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
  return 1;
}

/* W367 pragma probe: opt_dead_assignments off nd 1472 -> 1467; on nd 1472; object 2020/2192. */
// FUN_002ecc20
u32 btlBoss1A6UpdateAddToTargetsPacket(void* data)

{
  BtlAction* action;

  action = btlActionFindByUnit(data);
  gBtl->bossSlots[3].value = 0;
  action->activeFlags |= BTLACTION_ACTIVE_IN_BATTLE;
  return 1;
}

// 8 bytes. One row of a boss joint-pair table (terminated by a row of -1): the two model joints that span the pose
// and the pair of ids returned when the pair faces the target.
typedef struct BtlVoiceJointRow
{
    s16 jointA;
    s16 jointB;
    s16 idA;
    s16 idB;
} BtlVoiceJointRow;
// Positions of the two joints of a row.
typedef struct BtlVoiceJointPair
{
    RwV3d first;
    RwV3d second;
} BtlVoiceJointPair;
// Normalised ground-plane directions used to pick a row.
typedef struct BtlVoiceJointDirs
{
    RwV2d mean;
    RwV2d first;
    RwV2d second;
    RwV2d center;
} BtlVoiceJointDirs;
extern const BtlVoiceJointRow gBtlVoiceJointRowsE2[];
extern const BtlVoiceJointRow gBtlVoiceJointRowsE3[];
extern const BtlVoiceJointRow gBtlVoiceJointRowsE4[];
extern const BtlVoiceJointRow gBtlVoiceJointRowsE5[];
extern const BtlVoiceJointRow gBtlVoiceJointRowsE6[];
// FUN_002ecc60
void btlBossFindJointPairFacingTarget(s16* outA, s16* outB)
{
    RwV3d center;
    RwV2d origin;
    BtlVoiceJointPair pair;
    BtlVoiceJointDirs dir;
    const BtlVoiceJointRow* rows;
    const BtlVoiceJointRow* row;
    const s16* idA;
    f32 firstDot;
    f32 secondDot;
    f32 centerDot;
    u16 index;
    s16 foundA;
    s16 foundB;
    f32 targetX;
    f32 targetZ;

    /* Any other charId leaves rows unassigned: retail takes the default branch to 0x2ECD30 without writing $s3. */
    switch (gBtl->bossSlots[0].unit->charId) {
    case CHAR_0E2:
        rows = gBtlVoiceJointRowsE2;
        break;
    case CHAR_0E3:
        rows = gBtlVoiceJointRowsE3;
        break;
    case CHAR_0E4:
        rows = gBtlVoiceJointRowsE4;
        break;
    case CHAR_0E5:
        rows = gBtlVoiceJointRowsE5;
        break;
    case CHAR_0E6:
        rows = gBtlVoiceJointRowsE6;
        break;
    }
    foundA = -1;
    foundB = -1;
    origin.x = 0.0f;
    origin.y = 0.0f;
    if (mdlGetHelperPosition(gBtl->bossSlots[1].unit->mdl, 0x15, &center) != 0) {
        targetX = center.x;
        targetZ = center.z;
        for (index = 0; *(idA = &rows[index].idA) != -1; index++) {
            row = &rows[index];
            if (mdlGetHelperPosition(gBtl->bossSlots[0].unit->mdl, row->jointA, &pair.first) != 0 &&
                mdlGetHelperPosition(gBtl->bossSlots[0].unit->mdl, row->jointB, &pair.second) != 0) {
                dir.mean.x = (origin.x + pair.first.x + pair.second.x) / 3.0f - origin.x;
                dir.mean.y = (origin.y + pair.first.z + pair.second.z) / 3.0f - origin.y;
                RwV2dNormalize(&dir.mean, &dir.mean);
                {
                    /* Retail loads z before x at 0x2ece0c/10 and subtracts z at 0x2ece24, after the x store. */
                    f32 firstZ = pair.first.z;
                    f32 firstX = pair.first.x;
                    firstX -= origin.x;
                    dir.first.x = firstX;
                    firstZ -= origin.y;
                    dir.first.y = firstZ;
                }
                RwV2dNormalize(&dir.first, &dir.first);
                dir.second.x = pair.second.x - origin.x;
                dir.second.y = pair.second.z - origin.y;
                RwV2dNormalize(&dir.second, &dir.second);
                dir.center.x = targetX - origin.x;
                dir.center.y = targetZ - origin.y;
                RwV2dNormalize(&dir.center, &dir.center);
                secondDot = dir.mean.x * dir.second.x + dir.mean.y * dir.second.y;
                centerDot = dir.mean.x * dir.center.x + dir.mean.y * dir.center.y;
                firstDot = dir.mean.x * dir.first.x + dir.mean.y * dir.first.y;
                if (firstDot <= centerDot && secondDot <= centerDot) {
                    foundA = rows[index].idA;
                    foundB = rows[index].idB;
                    break;
                }
            }
        }

    }
    if (outA != NULL) {
        *outA = foundA;
    }
    if (outB != NULL) {
        *outB = foundB;
    }
}



/* Retail 0x00-0x67f: reconstruct the paired-unit quaternion, projection, and playback paths; 1644/1680 bytes emitted, with no unjustified bytes. */
/* W367 pragma probe: opt_propagation off nd 1266 -> 1242; on nd 1266; object 1652/1680. */
// FUN_002ecf80
u32 btlBossVoiceScene1A6AttackStep(void* data)
{
  BtlAction* action = data;
  u16 value5;
  s32 value4;
  BtlUnit* slotUnit;
  BtlPacket* packet;
  float* ptr;
  f32 value;
  struct {
    RwMatrix matrix;
    RtQuat value2;
    u8 pad_value2[8];
    float floats3[2];
    float floats2[3];
    u8 pad_14[4];
    RwV3d floats;
    short scratch2;
    short scratch;
  } stack;

  if (((gBtl->bossSlots[1].unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0) &&
     ((value4 = mdlGetHelperMatrix(gBtl->bossSlots[1].unit->mdl,0x14,&stack.matrix)) != 0)) {
    FUN_004c6be0(stack.floats2,&gBtlAxisZ,&stack.matrix);
    stack.floats.x = stack.matrix.pos.x + stack.floats2[0];
    stack.floats.y = stack.matrix.pos.y + stack.floats2[1];
    stack.floats.z = stack.matrix.pos.z + stack.floats2[2];
    btlTargetBlendVectors(&stack.value2,&stack.matrix.pos,&stack.floats);
    btlUnitSetRot(action->unit,&stack.value2);
  }
  btlBossFindJointPairFacingTarget(&stack.scratch, &stack.scratch2);
  value5 = gBtl->boss1A6SpinPhase;
  switch (value5) {
  case 0:
    gBtl->unk_b5cw = 0;
    gBtl->boss1A6SpinPhase = 1;
    gBtl->bossScenePendingSkillId = -1;
    gBtl->bossSceneCastMessageId = -1;
    gBtl->unk_b64w = 0;
    stack.floats3[0] = 405;
    stack.floats3[1] = 347;
    bpRootShowSelectIndicator();
    bpRootSetSelectCursorPosition(stack.floats3);
    break;
  case 1:
    if (gBtl->boss1A6SpinSpeed < 3.0f) {
      slotUnit = gBtl->bossSlots[0].unit;
      btlUnitSetAnimSpeed(gBtl->boss1A6SpinSpeed,slotUnit);
      slotUnit = gBtl->bossSlots[1].unit;
      btlUnitSetAnimSpeed(gBtl->boss1A6SpinSpeed,slotUnit);
      gBtl->boss1A6SpinSpeed = gBtl->boss1A6SpinSpeed + gFloat0p2;
      if (gBtl->boss1A6SpinSpeed > 3.0f) {
        gBtl->boss1A6SpinSpeed = 3.0f;
      }
    }
    else {
      gBtl->boss1A6SpinPhase = 2;
    }
    break;
  case 2:
    if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) || ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0)) {
      gBtl->boss1A6SpinPhase = 3;
      bpRootHideSelectIndicator();
      packet = btlSoundCreateDynamicCuePacket(1);
      btlPacketRegister(packet, 1);
    }
    break;
  case 3:
    if (stack.scratch != -1) {
      gBtl->bossScenePendingSkillId = stack.scratch;
      gBtl->unk_b62u = stack.scratch2;
    }
    ptr = &gBtl->boss1A6SpinSpeed;
    value = *ptr;
    if (value > 0.025f) {
      *ptr = value - 0.025f;
    }
    else if (gBtl->bossScenePendingSkillId != -1) {
      *ptr = 0.0f;
    }
    else {
      *ptr = 0.025f;
    }
    slotUnit = gBtl->bossSlots[0].unit;
    btlUnitSetAnimSpeed(gBtl->boss1A6SpinSpeed,slotUnit);
    slotUnit = gBtl->bossSlots[1].unit;
    btlUnitSetAnimSpeed(gBtl->boss1A6SpinSpeed,slotUnit);
    if ((gBtl->boss1A6SpinSpeed == 0.0f) && (gBtl->bossScenePendingSkillId != -1)) {
      return 1;
    }
    break;
  }
  if ((gBtl->bossSlots[1].unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0) {
    gBtl->bossSceneCueProgress = (gBtl->boss1A6SpinSpeed / 3.0f) * 0.5f + gBtl->bossSceneCueProgress + 0.0f;
    if (gBtl->bossSceneCueProgress >= 1.0f) {
      packet = btlSoundCreateDynamicCuePacket(0);
      btlPacketRegister(packet, 1);
      gBtl->unk_b64w = 0;
    }
  }
  return 0;
}
// FUN_002ed350
void btlBossReset1A6AttackState(BtlAction* unused)
{
    gBtl->boss1A6AttackState = 0;
}

/* W415 negative: suffixing the divisor and adding an absolute global alias removed soft calls but measured nd3177/4856 and nd3175/4852 versus nd3006/4824. */
/* measured: btlBossVoiceScene1A6AttackUpdate nd 1001 -> 102 with opt_loop_invariants on (hoists the 0x10a compare constant out of the unit walk) and opt_lifetimes on
 * (every packet keeps its own register), then 0 with the source forms below. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Retail inlines this search into btlBossVoiceScene1A6AttackUpdate with a branch-chosen result (asm 0x2ED3F0: bnez / li 1 / b); it is not btlBoss1A6IsStrengthAlive,
 * whose `datCalcIsDead(...) == 0` return is materialised with xor/sltiu. */
static inline u32 btlBoss1A6IsStrengthAliveInline(void)
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next) {
        if (unit->charId == CHAR_STRENGTH) {
            if (datCalcIsDead(unit->datUnit, 0) == 0) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}
// FUN_002ed360
u32 btlBossVoiceScene1A6AttackUpdate(BtlAction* action)
{
    u64 actionUID;
    u64 animUid;
    BtlPacket* packet;
    BtlPacket* sePacket;
    BtlPacket* animPacket;
    BtlPacket* modelPacket;
    BtlPacket* modelPacket2;
    BtlPacket* modelPacket3;
    BtlPacket* groupPacket;
    s32 delay;
    BtlPacket* hpPacket;
    BtlPacket* formPacket;
    BtlPacket* holdPacket;
    BtlPacket* movePacket;
    BtlPacket* callbackPacket;
    BtlPacket* lastPacket;
    BtlPacket* targetPacket;
    BtlAction* target;
    struct BtlFormationState* formations[3];
    RwV3d position;
    RwV3d endPosition;
    RwV3d endTarget;
    u32 seValue;
    u32 seCount;
    u32 seId;
    s32 animFrames;
    f32 duration;
    u16 charId;
    u16 skillId;
    u32 resultCount;
    u32 strengthAlive;
    u32 i;
    u32 j;

    actionUID = action->uid;
    switch (gBtl->boss1A6AttackState) {
    case 0:
        strengthAlive = btlBoss1A6IsStrengthAliveInline();
        skillId = gBtl->boss1A6WheelSkillId;
        /* Any other skill id leaves charId unassigned: retail takes the default branch to 0x2ED4A0 without writing $s2. */
        switch (skillId) {
        case SKILL_WHEEL_OF_FORTUNE:
            charId = 0xe2;
            break;
        case SKILL_WHEEL_OF_FORTUNE_16E:
            charId = 0xe3;
            break;
        case SKILL_WHEEL_OF_FORTUNE_16F:
            charId = 0xe4;
            break;
        case SKILL_WHEEL_OF_FORTUNE_171:
            charId = 0xe5;
            break;
        case SKILL_WHEEL_OF_FORTUNE_172:
            charId = 0xe6;
            break;
        }
        gBtl->boss1A6SpinPhase = 0;
        gBtl->flags |= BTL_FLAG_80000;
        gBtl->bossSlots[0].unit = btlUnitCreate(UNIT_GENUS_EC);
        gBtl->bossSlots[1].unit = btlUnitCreate(UNIT_GENUS_EC);
        gBtl->bossSlots[2].unit = btlUnitCreate(UNIT_GENUS_EC);
        gBtl->bossSlots[0].unit->charId = charId;
        gBtl->bossSlots[1].unit->charId = 0xe7;
        gBtl->bossSlots[2].unit->charId = 0xe8;
        position.x = 0.0f;
        position.y = 0.0f;
        position.z = 0.0f;
        btlUnitSetPos(gBtl->bossSlots[0].unit, &position);
        btlUnitSetPos(gBtl->bossSlots[1].unit, &position);
        btlUnitSetPos(gBtl->bossSlots[2].unit, &position);
        btlUnitSetScale(gBtl->bossSlots[0].unit, 0.5f);
        btlUnitSetScale(gBtl->bossSlots[1].unit, 0.5f);
        btlUnitSetScale(gBtl->bossSlots[2].unit, (f32)gBtlEnemyActorRecordTable[0xe8].scale / 100.0f);
        gBtl->bossSlots[0].unit->animSpeed = 0.0f;
        gBtl->bossSlots[1].unit->animSpeed = 0.0f;
        mdlEffectSetSelectedUnitsTriple(gBtl->bossSlots[1].unit, gBtl->bossSlots[0].unit, gBtl->bossSlots[2].unit);
        for (i = 0; i < 3; i++) {
            formations[i] = btlFormationAllocState(0);
            btlFormationCopyRecord(formations[i], btlBossGetPakFile(i + 2));
        }
        packet = btlEffectCreateSkillNameMessagePacket(action->unit, skillId);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        if (strengthAlive != 0) {
            packet = btlPacketCreateCallbackPacket(btlBoss1A6UpdateAddToTargetsPacket, action->unit);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        sePacket = btlSoundCreateSkillSEPacket(skillId, 0);
        sePacket->actionUID = actionUID;
        btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
        animPacket = btlUnitCreateAnimPacket(action->unit, 7, 6, 1.0f, 0);
        animPacket->actionUID = actionUID;
        btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
        packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLRECITE_E);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        animFrames = btlUnitGetModelAnimFrameCount(action->unit, 0x18, 1.0f);
        animUid = animPacket->uid;
        btlMainGetCommandFieldColors(skillId, &seValue, &seCount);
        packet = btlMainCreateColorLerpPacket(seValue, seCount, 0x10);
        packet->waitType = 4;
        packet->parentUID = animUid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        seId = btlMainGetCommandLightColor(skillId);
        btlMainGetCommandCharColors(skillId, &seValue, &seCount);
        packet = btlMainCreateColorWorkPacket(seId, seValue, seCount, 0x10, 0);
        packet->waitType = 4;
        packet->parentUID = animUid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(skillId), 0x10);
        packet->waitType = 4;
        packet->parentUID = animUid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateOtherUnitsFadeOutPacket(action, skillId, 0x10);
        packet->waitType = 4;
        packet->parentUID = animUid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        modelPacket = btlUnitCreateModelPacket(gBtl->bossSlots[0].unit, charId,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST));
        modelPacket->waitType = 4;
        modelPacket->parentUID = animUid;
        modelPacket->preUpdateWait.type = 4;
        modelPacket->preUpdateWait.value = sePacket->uid;
        modelPacket->preUpdateDelay = animFrames + 6;
        modelPacket->actionUID = actionUID;
        btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
        modelPacket2 = btlUnitCreateModelPacket(gBtl->bossSlots[1].unit, 0xe7,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST));
        modelPacket2->waitType = 4;
        modelPacket2->parentUID = modelPacket->uid;
        modelPacket2->actionUID = actionUID;
        btlPacketRegister(modelPacket2, BTLPACKET_TYPE_1);
        modelPacket3 = btlUnitCreateModelPacket(gBtl->bossSlots[2].unit, 0xe8,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST));
        modelPacket3->waitType = 4;
        modelPacket3->parentUID = modelPacket2->uid;
        modelPacket3->actionUID = actionUID;
        btlPacketRegister(modelPacket3, BTLPACKET_TYPE_1);
        packet = btlUnitCreateColorFadePacket(gBtl->bossSlots[0].unit, -1, 0, 0, 1, 1);
        packet->waitType = 4;
        packet->parentUID = modelPacket->uid;
        packet->preUpdateDelay = 2;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlUnitCreateColorFadePacket(gBtl->bossSlots[1].unit, -1, 0, 0, 1, 1);
        packet->waitType = 4;
        packet->parentUID = modelPacket2->uid;
        packet->preUpdateDelay = 2;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlUnitCreateColorFadePacket(gBtl->bossSlots[2].unit, -1, 0, 0, 1, 1);
        packet->waitType = 4;
        packet->parentUID = modelPacket3->uid;
        packet->preUpdateDelay = 2;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x21], action->unit, 0, modelPacket3->uid, 0x300);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlSoundCreateChannelCuePacket(0xa, 2, 5);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        formPacket = btlFormationCreatePacket(formations[0], action->unit, action->unit, 0, 0x200);
        formPacket->waitType = 4;
        formPacket->parentUID = modelPacket2->uid;
        formPacket->preUpdateWait.type = 4;
        formPacket->preUpdateWait.value = modelPacket3->uid;
        formPacket->actionUID = actionUID;
        btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
        packet = btlSoundCreateStreamCuePacket(3, btlBossGetFirstPakFile(), 0);
        packet->waitType = 5;
        packet->parentUID = formPacket->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        if (gBtl->bossSceneNaviLineFirstPlayed == 0) {
            packet = btlTargetCreateEmptyPacket();
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = 0x28;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_WHEEL_FIRST);
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = 0x28;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            gBtl->bossSceneNaviLineFirstPlayed = 1;
        } else if (skillId == SKILL_WHEEL_OF_FORTUNE_171 && gBtl->bossSceneNaviLine171Played == 0) {
            packet = btlTargetCreateEmptyPacket();
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = 0x34;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_WHEEL_171);
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = 0x34;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            gBtl->bossSceneNaviLine171Played = 1;
        } else if (skillId == SKILL_WHEEL_OF_FORTUNE_172 && gBtl->bossSceneNaviLine172Played == 0) {
            packet = btlTargetCreateEmptyPacket();
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = 0x34;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_WHEEL_172);
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = 0x34;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            gBtl->bossSceneNaviLine172Played = 1;
        }
        holdPacket = btlFormationCreatePacket(formations[1], action->unit, action->unit, 0, 0x200);
        holdPacket->waitType = 4;
        holdPacket->parentUID = formPacket->uid;
        holdPacket->actionUID = actionUID;
        btlPacketRegister(holdPacket, BTLPACKET_TYPE_3D);
        endPosition.x = 52.43f;
        endPosition.y = 1013.33f;
        endPosition.z = 860.28f;
        endTarget.x = 52.98f;
        endTarget.y = 936.54f;
        endTarget.z = 796.25f;
        duration = 1.0f;
        movePacket = btlCameraCreateMoveToPacket(action, NULL, NULL, &endPosition, &endTarget, duration);
        movePacket->waitType = 4;
        movePacket->parentUID = holdPacket->uid;
        movePacket->actionUID = actionUID;
        btlPacketRegister(movePacket, BTLPACKET_TYPE_1);
        callbackPacket = btlPacketCreateCallbackPacket(btlBossVoiceScene1A6AttackStep, action);
        callbackPacket->waitType = 4;
        callbackPacket->parentUID = movePacket->uid;
        callbackPacket->preUpdateDelay = (s16)(duration * 30.0f) - 4;
        callbackPacket->postUpdateDelay = 0x1e;
        callbackPacket->actionUID = actionUID;
        btlPacketRegister(callbackPacket, BTLPACKET_TYPE_1);
        if (strengthAlive != 0) {
            packet = btlPacketCreateCallbackPacket(btlBoss1A6UpdateRemoveFromTargetsPacket, action->unit);
            packet->waitType = 4;
            packet->parentUID = callbackPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        lastPacket = btlFormationCreatePacket(formations[2], action->unit, action->unit, 0, 0x200);
        lastPacket->waitType = 4;
        lastPacket->parentUID = callbackPacket->uid;
        lastPacket->actionUID = actionUID;
        btlPacketRegister(lastPacket, BTLPACKET_TYPE_3D);
        packet = btlSoundCreateStreamCuePacket(3, btlBossGetFirstPakFile(), 1);
        packet->waitType = 5;
        packet->parentUID = lastPacket->uid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateTintPacket(-1, 0x14);
        packet->waitType = 5;
        packet->parentUID = lastPacket->uid;
        packet->actionUID = actionUID;
        packet->preUpdateDelay = 0x1e;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        for (i = 0; i < 3; i++) {
            btlFormationReleaseState(formations[i]);
        }
        gBtl->boss1A6AttackState = 2;
        break;
    case 2:
        mdlEffectSetSelectedUnitsTriple(gBtl->bossSlots[1].unit, gBtl->bossSlots[0].unit, gBtl->bossSlots[2].unit);
        if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL) {
            action->target.commandId = BTL_COMMAND_SKILL;
            action->target.specificId = gBtl->bossScenePendingSkillId;
            btlAICommandPickAi(action, 0);
            btlTargetCalcActionResults(action);
            for (i = 0; i < 2; i++) {
                formations[i] = btlFormationAllocState(0);
                btlFormationCopyRecord(formations[i], btlBossGetPakFile(i + 5));
            }
            groupPacket = btlFormationCreatePacket(formations[0], action->unit, action->unit, 0, 0x200);
            groupPacket->actionUID = actionUID;
            btlPacketRegister(groupPacket, BTLPACKET_TYPE_3D);
            packet = btlMainCreateColorFadePacket(0x14);
            packet->waitType = 5;
            packet->parentUID = groupPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            delay = 0;
            for (i = 0; i < action->target.targetedCount; i++) {
                target = action->target.targetedActions[i];
                resultCount = target->resolution.resultCount;
                packet = btlPacketCreateHpRatio(target->unit);
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                hpPacket = btlFormationCreatePacket(formations[0], action->unit, target->unit, 1, 0x200);
                hpPacket->preUpdateDelay = delay;
                hpPacket->actionUID = actionUID;
                btlPacketRegister(hpPacket, BTLPACKET_TYPE_3D);
                for (j = 0; j < resultCount; j++) {
                    animPacket = btlUnitCreateAnimPacket(target->unit, target->results[j].reactionAnimId, 0, 1.0f, 0);
                    animPacket->waitType = 0xb;
                    animPacket->parentUID = hpPacket->uid;
                    animPacket->actionUID = actionUID;
                    btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
                    if (i == 0 && j == 0 && gBtl->bossSceneCastMessageId != -1) {
                        packet = btlPacketCreateCastMessage(action->unit, gBtl->bossSceneCastMessageId);
                        packet->waitType = 0xb;
                        packet->parentUID = hpPacket->uid;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                    }
                    packet = btlFormationCreate050aPacket(action->unit, target->unit, action->target.specificId, target->resolution.hitOutcome, target->resolution.hitKind, j, resultCount, &target->results[j]);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                    packet = btlTargetCreateResultPacket(action, target, &target->results[j], target->resolution.hitOutcome, target->resolution.hitKind);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    packet = btlTargetCreateBuffClearPacket(target);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
                delay++;
            }
            targetPacket = btlFormationCreatePacket(formations[1], action->unit, action->unit, 0, 0x200);
            targetPacket->waitType = 4;
            targetPacket->parentUID = groupPacket->uid;
            /* Retail waits on the packet's own uid here (asm 0x2EE3A0: sb 4, 0x10($s1); ld/sd 0x58 -> 0x18 on the same register). */
            if (targetPacket != NULL) {
                targetPacket->preUpdateWait.type = 4;
                targetPacket->preUpdateWait.value = targetPacket->uid;
            }
            targetPacket->actionUID = actionUID;
            btlPacketRegister(targetPacket, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateStreamCuePacket(3, btlBossGetFirstPakFile(), 2);
            packet->waitType = 5;
            packet->parentUID = targetPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlMainCreateFieldLightBlendPacket(0x10);
            packet->waitType = 4;
            packet->parentUID = targetPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlMainCreateFadePacket(0x10, 0);
            packet->waitType = 4;
            packet->parentUID = targetPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlMainCreateColorFadePacket(0x10);
            packet->waitType = 4;
            packet->parentUID = targetPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlMainCreateUnitFadeInPacket(8);
            packet->waitType = 4;
            packet->parentUID = targetPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            for (i = 0; i < 2; i++) {
                btlFormationReleaseState(formations[i]);
            }
            gBtl->boss1A6AttackState = 3;
        }
        break;
    case 3:
        mdlEffectSetSelectedUnitsTriple(gBtl->bossSlots[1].unit, gBtl->bossSlots[0].unit, gBtl->bossSlots[2].unit);
        if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL) {
            gBtl->flags &= ~BTL_FLAG_80000;
            btlUnitRelease(gBtl->bossSlots[0].unit);
            btlUnitRelease(gBtl->bossSlots[1].unit);
            btlUnitRelease(gBtl->bossSlots[2].unit);
            gBtl->bossSlots[0].unit = NULL;
            gBtl->bossSlots[1].unit = NULL;
            gBtl->bossSlots[2].unit = NULL;
            mdlEffectSetSelectedUnitsTriple(0, 0, 0);
            return 0;
        }
        break;
    }
    return 1;
}
#pragma pop

#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of the boss voice scene of Fortune / Strength: queue the scene packets (voice ADX, formation record, camera)
 * for the acting boss. */
// FUN_002ee640
void btlBossVoiceScene1A6Init(BtlAction* action)
{
  BtlUnit* other;
  BtlUnit* unit;
  void* object;
  BtlPacket* parent;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  gBtl->flags |= BTL_FLAG_80000;
  unit = action->unit;
  other = NULL;
  unit->packetCount++;
  object = btlFormationAllocState(0);
  switch (unit->charId) {
  case CHAR_STRENGTH:
    btlFormationCopyRecord(object, btlBossGetPakFile(7));
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A6_98.ADX");
    btlPacketRegister(packet, 1);
    break;
  case CHAR_FORTUNE:
    btlFormationCopyRecord(object, btlBossGetPakFile(8));
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A6_99.ADX");
    btlPacketRegister(packet, 1);
    break;
  }
  if (unit->charId == CHAR_STRENGTH) {
    other = gBtl->unitLists[UNIT_GENUS_EC].head;
    while (other != NULL) {
      if (other->charId == CHAR_FORTUNE) {
        break;
      }
      other = other->next;
    }
  }
  parent = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 2;
  parent->actionUID = action->uid;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(unit, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  if (other != NULL) {
    parent = btlFormationCreatePacket(object, other, other, 1, 0x200);
    parent->actionUID = action->uid;
    btlPacketRegister(parent, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateUnitCuePacket(other, 10, 0, 7);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->actionUID = action->uid;
    packet->preUpdateDelay = 0x96;
    btlPacketRegister(packet, 1);
    packet = btlPacketCreateCallbackPacket(btlBoss1A6UpdateAddToTargetsPacket, other);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->preUpdateDelay = 8;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreateAnimPacket(other, 0, 0, 1.0f, 1);
    packet->waitType = 5;
    packet->parentUID = parent->uid;
    packet->preUpdateDelay = 8;
    btlPacketRegister(packet, 1);
  }
  btlFormationReleaseState(object);
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset

/* Update of the boss voice scene of Fortune / Strength: wait for the scene packets, then end the scene. */
// FUN_002eea10
u32 btlBossVoiceScene1A6Update(BtlAction* action)
{
    BtlPacket* packet;

    if (action != btlOrderGetActionPlaying())
    {
        if ((action->unit->flags3 & BTLUNIT_FLAG3_ENDURE) != 0)
        {
            return 1;
        }
    }
    else
    {
        action->unit->flags3 &= ~BTLUNIT_FLAG3_ENDURE;
    }

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        btlTargetKillOrEndureUnit(action, 0);
        btlOrderRemoveActionAll(action);
        action->unit->packetCount--;
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}


/* Boss hook of btlBossOnActionCreate (Takaya, Jin): sets the boss unit's flags (and, per encounter, its persona or
 * turn-order entry) when its action is created. */
// FUN_002eeb70
void btlBossOnActionCreate1A7(BtlAction* action)
{
    BtlUnit* unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC)
        {
            switch (unit->charId)
            {
                case CHAR_TAKAYA:
                case CHAR_JIN:
                    action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
                    unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                    unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                    unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
                    unit->datUnit->flags |= UNIT_FLAG_FORCE_ENDURE_RESULT;
                    break;
            }
            switch (unit->charId)
            {
                case CHAR_TAKAYA:
                    btlUnitInitPersona(unit, PERSONA_HYPNOS);
                    break;
                case CHAR_JIN:
                    btlUnitInitPersona(unit, PERSONA_MOROS);
                    break;
            }
        }
    }
}

/* Boss hook of btlBossPlaceUnits (Takaya, Jin): puts the party and enemy units at their start positions. */
// FUN_002EEC60
void btlBossPlaceUnits1A7(void)
{
  BtlUnit* unit;
  BtlUnit* enemy;
  s16 index;
  VoiceXZ *entry;
  VoiceXZ xz[3] = {{-4.5e+02f, 2.5e+02f}, {-1.5e+02f, 3.5e+02f}, {4.5e+02f, 2.5e+02f}};
  RwV3d position;
  s16 ids[3] = {0, 1, 3};
  index = 0;
  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != 0; unit = unit->next) {
    if (unit->charId == 1) {
      position.x = 150.0f;
      position.z = 350.0f;
      unit->formationSlot = 2;
    }
    else {
      entry = &xz[index];
      position.x = entry->x;
      position.z = entry->z;
      unit->formationSlot = ids[index];
      index++;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head; enemy != 0; enemy = enemy->next) {
    switch (enemy->charId) {
    case CHAR_TAKAYA:
      position.x = -200.0f;
      position.z = -350.0f;
      break;
    case CHAR_JIN:
      position.x = 200.0f;
      position.z = -350.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&enemy->cellX,&enemy->cellZ,&position);
    btlUnitSetPos(enemy, &position);
  }
}

/* Boss hook of btlBossGetMovePosition (Takaya, Jin): returns the position the boss action moves to. */
// FUN_002eee20
u32 btlBossGetMovePosition1A7(BtlAction* action, f32* position)
{
  BtlUnit* unit;
  BtlUnit* target;
  RwV3d sourcePosition;
  RwV3d targetPosition;
  RwV3d direction;
  u16 moveId;
  f32 distance;
  u32 result;

  unit = action->unit;
  if (unit->genus != UNIT_GENUS_EC) {
    result = 0;
  }
  else {
    if (unit->charId != CHAR_JIN) {
      result = 0;
    }
    else {
      if (action->target.targetedCount != 1) {
        result = 0;
      }
      else {
        if (action->target.commandId != BTL_COMMAND_SKILL) {
          result = 0;
        }
        else {
          if ((gBtlSkillTable[action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON) == 0) {
            result = 0;
          }
          else {
            target = action->target.targetedActions[0]->unit;
            btlUnitGetGridSphereCenter(unit, &sourcePosition);
            btlUnitGetGridSphereCenterTowardTarget(target, unit, &targetPosition);
            direction.x = sourcePosition.x - targetPosition.x;
            direction.z = sourcePosition.z - targetPosition.z;
            direction.y = 0.0f;
            RwV3dNormalize(&direction, &direction);
            if (btlActionAnyTargetResultHasStumble(action) != 0) {
              moveId = 0xb;
            }
            else {
              moveId = 4;
            }
            distance = btlUnitGetAnimReach(unit, target, moveId);
            direction.x *= distance;
            direction.y *= distance;
            direction.z *= distance;
            position[0] = targetPosition.x + direction.x;
            position[1] = targetPosition.y + direction.y;
            position[2] = targetPosition.z + direction.z;
            result = 1;
          }
        }
      }
    }
  }
  return result;
}

/* Init of the boss voice scene of Takaya / Jin: queue the scene packets (voice ADX, formation record, camera) for the
 * acting boss. */
// FUN_002ef000
void btlBossVoiceScene1A7Init(BtlAction* action)
{
  BtlUnit* unit;
  void* object;
  BtlPacket* parent;
  BtlPacket* packet;
  s32 state;

  gBtl->flags &= ~0x02000000;
  gBtl->flags |= BTL_FLAG_80000;
  unit = action->unit;
  switch (unit->charId) {
  case CHAR_TAKAYA:
    state = 2;
    packet = (BtlPacket*)btlVoiceCreatePlayPacket(0x2ff);
    packet->preUpdateDelay = 3;
    btlPacketRegister(packet, 1);
    break;
  case CHAR_JIN:
    state = 3;
    packet = (BtlPacket*)btlVoiceCreatePlayPacket(0x312);
    packet->preUpdateDelay = state;
    btlPacketRegister(packet, 1);
    break;
  }
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(state));
  parent = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  parent->actionUID = action->uid;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(unit, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}

// FUN_002ef250
u32 btlBossVoiceScene1A7Update(BtlAction* action)
{
    BtlPacket* packet;

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        btlTargetKillOrEndureUnit(action, 0);
        btlOrderRemoveActionAll(action);
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}

/* Boss hook of btlBossPlaceUnits (Hanged Man, Statue, Statue, Statue): puts the party and enemy units at their start
 * positions. */
// FUN_002EF360
void btlBossPlaceUnits1A8(void)
{
  BtlUnit* unit;
  BtlUnit* enemy;
  s16 index;
  VoiceXZ *entry;
  VoiceXZ xz[3] = {{-4.5e+02f, 4e+02f}, {-1.5e+02f, 5e+02f}, {4.5e+02f, 4e+02f}};
  RwV3d position;
  s16 ids[3] = {0, 1, 3};
  index = 0;
  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != 0; unit = unit->next) {
    if (unit->charId == 1) {
      position.x = 150.0f;
      position.z = 500.0f;
      unit->formationSlot = 2;
    }
    else {
      entry = &xz[index];
      position.x = entry->x;
      position.z = entry->z;
      unit->formationSlot = ids[index];
      index++;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head; enemy != 0;
       enemy = enemy->next) {
    switch (enemy->charId) {
    case CHAR_HANGED_MAN:
      position.x = 0.0f;
      position.z = -500.0f;
      break;
    case CHAR_STATUE:
      position.x = -250.0f;
      position.z = -450.0f;
      break;
    case CHAR_STATUE_117:
      position.x = 0.0f;
      position.z = -200.0f;
      break;
    case CHAR_STATUE_118:
      position.x = 250.0f;
      position.z = -450.0f;
      break;
    case CHAR_DEVIOUS_MAYA_119:
      position.x = -250.0f;
      position.z = 100.0f;
      break;
    case CHAR_DEVIOUS_MAYA_127:
      position.x = 250.0f;
      position.z = 100.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&enemy->cellX,&enemy->cellZ,&position);
    btlUnitSetPos(enemy, &position);
  }
}

// FUN_002ef5a0
void btlBossOnUnitLoad1A8(void)
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next)
    {
        switch (unit->charId)
        {
            case CHAR_HANGED_MAN:
                btlTargetRemoveUnitObstacle(unit);
                unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_UNK20;
                unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_UNK80;
                break;
            case CHAR_DEVIOUS_MAYA_119:
                gBtl->bossFadeIn[0] = 0;
                unit->mdl->runtimeData.cueAndEffectState.tint.a = 0;
                break;
            case CHAR_DEVIOUS_MAYA_127:
                gBtl->bossFadeIn[1] = 0;
                unit->mdl->runtimeData.cueAndEffectState.tint.a = 0;
                break;
        }
    }
}



/* W212: matched 002e82b0's per-branch playback aggregates plus the retail u32 pointer contract improve nd912/1272 to nd848/1268 (window 1312); residual begins at frame 0xd0 versus retail 0x120. */
#pragma opt_loop_invariants on
/* Boss opening hook for encounter 0x1a8 (Hanged Man + statues): loads pak file 1 into a formation state, collects the
 * hero and the other party members and queues the opening packets. */
// FUN_002ef670
void btlBossStart1A8(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* packet;
  BtlUnit* unit;
  BtlUnit* args[3];
  s16 count;
  BtlPacket* raw;

  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(1));
  count = 0;
  target = NULL;
  args[0] = NULL;
  args[1] = NULL;
  args[2] = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case 1:
      target = unit;
      break;
    default:
      args[2 - count] = unit;
      count++;
      break;
    }
  }
  raw = btlFormationDispatchPacketNew(args[0], args[1], args[2]);
  btlPacketRegister(raw, 1);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  raw = btlFormationDispatchPacketNew(NULL, NULL, NULL);
  raw->waitType = 4;
  raw->parentUID = packet->uid;
  btlPacketRegister(raw, 1);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* W212: template 002f6510 confirms aggregate-based camera math, but this target remains an incomplete reconstruction at nd865/1156 (window 1280); residual begins at frame 0xf0 versus retail 0x130 and retail has 124 bytes of real tail code, so no honest local transfer was kept. */

/* Removing this loses btlBossEnemyDead1A8 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
/* Defeat hook of encounter 0x1a8: clears gBtl->flags 0x02000000, loads pak file 9 into a formation state, finds the
 * Hanged Man unit and queues the defeat packets (including the voice stream E1A8_99.ADX). */
// FUN_002ef7e0
void btlBossEnemyDead1A8(void)
{
    BtlUnit* target;
    void* object;
    BtlPacket* parent;
    BtlUnit* unit;
    BtlPacket* packet;

    gBtl->flags &= ~0x02000000;
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(9));
    target = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_HANGED_MAN:
            target = unit;
            break;
        }
    }
    packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1A8_99.ADX");
    btlPacketRegister(packet, 1);
    parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
    parent->preUpdateDelay = 2;
    btlPacketRegister(parent, 1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 1);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = parent->uid;
    btlPacketRegister(packet, 0);
    packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants reset

/* Retail reconstruction: action/mode dispatch 0x2e82d0-0x2e8464; playback A 0x2e8470-0x2e8584; playback B/C 0x2e8590-0x2e8784. Every added statement maps to these retail ranges; unjustified bytes: 0. */
// FUN_002ef9d0
int btlBossCheck1A8(void)
{
  /* Caller-specific return width: retail consumes only the s32 result in this path. */
  BtlUnit* enemy;
  BtlAction* action;
  s32 found;
  BtlUnit* unit;
  BtlPacket* packet;
  BtlTargetResult data;

  found = 0;
  for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head;
       enemy != NULL; enemy = enemy->next) {
    if (enemy->charId == CHAR_HANGED_MAN &&
        datCalcIsDead(enemy->datUnit, 0) != 0) {
      found = 1;
      break;
    }
  }
  if (found != 0) {
    btlTargetResultReset(&data);
    data.hpDelta = -0xfffff;
    for (action = gBtl->actionList.tail;
         action != NULL; action = action->prev) {
      if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC &&
            unit->charId != CHAR_HANGED_MAN &&
            datCalcIsDead(unit->datUnit, 0) == 0) {
          packet = btlTargetCreateResultPacket(action, action, &data, 1, 1);
          btlPacketRegister(packet, 1);
          packet = btlUnitCreateAnimPacket(unit, 2, 0, 1.0f, 0);
          btlPacketRegister(packet, 1);
        }
      }
    }
  }
  return found;
}

/* Boss hook of btlBossUpdateUnit (Hanged Man, Statue, Statue, Statue): per-frame update of the boss unit. */
// FUN_002efb40
void btlBossUpdateUnit1A8(BtlUnit* unit)
{
    u8* value;

    if (unit->genus == UNIT_GENUS_EC && (unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        switch (unit->charId)
        {
            case CHAR_DEVIOUS_MAYA_119:
            case CHAR_DEVIOUS_MAYA_127:
                if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_ARMED_READY) != 0)
                {
                    gBtl->bossFadeIn[unit->charId != CHAR_DEVIOUS_MAYA_119] = 1;
                }
                else
                {
                    gBtl->bossFadeIn[unit->charId != CHAR_DEVIOUS_MAYA_119] = 0;
                }
                if (gBtl->bossFadeIn[unit->charId != CHAR_DEVIOUS_MAYA_119] != 0)
                {
                    value = &unit->mdl->runtimeData.cueAndEffectState.tint.a;
                    if (*value < 0xdf)
                    {
                        *value += 0x20;
                    }
                    else
                    {
                        *value = 0xff;
                    }
                }
                else
                {
                    value = &unit->mdl->runtimeData.cueAndEffectState.tint.a;
                    if (*value > 0x20)
                    {
                        *value -= 0x20;
                    }
                    else
                    {
                        *value = 0;
                    }
                }
                break;
        }
    }
}

u32 btlBossSummonSceneAUpdate(BtlAction* action);
void btlBossSummonSceneBInit(BtlAction* action);
u32 btlBossSummonSceneBUpdate(BtlAction* action);
// FUN_002efc90
void btlBossQueueSummonSceneA(BtlAction* action)

{
  btlVoiceQueueScene(btlBossSummonSceneAInit, btlBossSummonSceneAUpdate, action);
  return;
}

// FUN_002efcd0
void btlBossQueueSummonSceneB(BtlAction* action)

{
  btlVoiceQueueScene(btlBossSummonSceneBInit, btlBossSummonSceneBUpdate, action);
  return;
}

// FUN_002efd10
u32 btlGetBossStateValue(void)

{
  return gBtl->bossStateValue;
}

// FUN_002efd20
u32 btlBossUpdateDeactivateSummonerPacket(void* data)

{
  BtlUnit* unit = data;
  BtlAction* action;
  
  action = btlActionFindByUnit(unit);
  gBtl->bossStateValue = 0;
  action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
  datCalcClearBadStatus(unit->datUnit,UNIT_BADSTATUS_DOWN);
  btlUnitUpdateIdleAnimFromStatus(unit,6);
  btlTargetRemoveUnitObstacle(unit);
  if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0) {
    unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_UNK20;
  }
  return 1;
}

// FUN_002efdb0
u32 btlBoss1A8UpdateStatueOnPacket(void* data)

{
  BtlUnit* unit = data;
  BtlAction* action;
  
  action = btlActionFindByUnit(unit);
  gBtl->bossStateValue = 1;
  action->activeFlags |= BTLACTION_ACTIVE_IN_BATTLE;
  datCalcSetBadStatus(unit->datUnit,UNIT_BADSTATUS_DOWN);
  btlUnitUpdateIdleAnimFromStatus(unit,6);
  btlTargetAddUnitObstacle(unit,0);
  if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0) {
    unit->mdl->shadowFlags &= ~MDL_SHADOW_FLAG_UNK20;
  }
  return 1;
}

/* measured: btlBossSummonSceneAInit nd 52 -> 0 with opt_loop_invariants on + opt_lifetimes on and the declaration order below; `(s16)summonId` is kept as its own value because retail re-extends the id once (asm 0x2EFE9C) and reuses it for the compare and for btlUnitInitFromCharId. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of summon voice scene A. */
// FUN_002efe50
void btlBossSummonSceneAInit(BtlAction* action)
{
    BtlAction* summonAction;
    u16 skillId;
    s32 summonCode;
    BtlPacket* modelPacket;
    u32 colorFirst;
    s32 animFrames;
    struct BtlFormationState* formation;
    u16 charId;
    RwV3d position;
    u32 colorId;
    u64 animUid;
    u64 actionUID;
    u32 colorSecond;
    BtlPacket* packet;
    s32 summonId;
    s32 specific;
    BtlPacket* formPacket;
    BtlAction* other;
    BtlPacket* animPacket;
    BtlUnit* summonUnit;

    specific = (s16)action->target.specificId;
    actionUID = action->uid;
    summonId = (s16)action->target.summonIds[0];
    formation = btlFormationAllocState(0);
    summonCode = (s16)summonId;
    if (summonCode == 0x119) {
        btlFormationCopyRecord(formation, btlBossGetPakFile(7));
    } else {
        btlFormationCopyRecord(formation, btlBossGetPakFile(8));
    }
    packet = btlEffectCreateSkillNameMessagePacket(action->unit, specific & 0xffff);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    animPacket = btlUnitCreateAnimPacket(action->unit, 7, 6, 1.0f, 2);
    animPacket->actionUID = actionUID;
    btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
    animFrames = btlUnitGetModelAnimFrameCount(action->unit, 7, 1.0f);
    animUid = animPacket->uid;
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreatePosRotColPacket(action->unit, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLRECITE_E);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlBossGetPositiveZOffsetPosition(action->unit, &position);
    packet = btlUnitCreateRotatePacket(action->unit, &position, 0);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    for (other = gBtl->actionList.tail; other != NULL; other = other->prev) {
        if (action != other && (other->activeFlags & BTLACTION_ACTIVE_HAS_UNIT)) {
            packet = btlUnitCreateColorFadePacket(other->unit, 0xffffff, 0, 0, BTLUNIT_COLORFADE_RGB_THEN_ALPHA, 0);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
    }
    skillId = specific;
    btlMainGetCommandFieldColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorLerpPacket(colorFirst, colorSecond, 0x10);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    colorId = btlMainGetCommandLightColor(skillId);
    btlMainGetCommandCharColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorWorkPacket(colorId, colorFirst, colorSecond, 0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(skillId), 0x10);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateOtherUnitsFadeOutPacket(action, skillId, 0x10);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    charId = summonId & 0xffff;
    summonAction = btlActionCreateWithUnit(1, charId, datUnitEcAddEnemy(gBtl->startInfo.enmUnits, charId));
    summonUnit = summonAction->unit;
    btlUnitInitFromCharId(summonUnit, summonCode);
    btlFormationPlaceUnits();
    position.x = 0.0f;
    position.y = -1000.0f;
    position.z = 0.0f;
    btlUnitSetPos(summonUnit, &position);
    mdlEffectSetSelectedUnitsTriple(summonUnit, NULL, NULL);
    modelPacket = btlUnitCreateModelPacket(summonUnit, charId,
        (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
        BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST |
        BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME | BTLUNIT_MODEL_LOAD_ADD_OBSTACLE));
    modelPacket->waitType = 4;
    modelPacket->parentUID = animUid;
    modelPacket->preUpdateDelay = animFrames + 6;
    modelPacket->actionUID = actionUID;
    btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, action->unit, summonUnit, 0, 0x200);
    formPacket->waitType = 4;
    formPacket->parentUID = modelPacket->uid;
    formPacket->actionUID = actionUID;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlUnitCreateColorFadePacket(summonUnit, -1, 0, 0, 1, 1);
    packet->waitType = 4;
    packet->parentUID = modelPacket->uid;
    packet->preUpdateDelay = 1;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ALL);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->postUpdateDelay = 0x1e;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    for (other = gBtl->actionList.tail; other != NULL; other = other->prev) {
        if (action != other && action != summonAction && (other->activeFlags & BTLACTION_ACTIVE_HAS_UNIT)) {
            packet = btlUnitCreateColorFadePacket(other->unit, -1, 0, 0, 1, 0);
            packet->waitType = 4;
            packet->parentUID = formPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
    }
    bpRootRebuildPartyPanels();
    packet = btlMainCreateFieldLightBlendPacket(0x10);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateColorFadePacket(0x10);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateUnitFadeInPacket(8);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlFormationReleaseState(formation);
}
#pragma pop

// FUN_002f0580
u32 btlBossSummonSceneAUpdate(BtlAction* action)
{
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        mdlEffectSetSelectedUnitsTriple(0, 0, 0);
        return 0;
    }

    return 1;
}

/* measured: btlBossSummonSceneBInit nd 1417 -> 109 edits with opt_lifetimes on (each packet its own register); opt_loop_invariants on is needed for the last edit (1 without it); then 0 with the sign-extending `(s16)` load of the specific id and the declaration order below. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of summon voice scene B. */
// FUN_002f05f0
void btlBossSummonSceneBInit(BtlAction* action)
{
    BtlAction* other;
    BtlUnit* summonUnit;
    BtlPacket* animPacket;
    s16 i;
    s32 specific;
    u32 colorFirst;
    s16 summonId;
    s16 count;
    struct BtlFormationState* formation;
    u16 skillId;
    u64 actionUID;
    u32 colorId;
    u32 colorSecond;
    BtlUnit* summonUnits[3];
    u64 animUid;
    RwV3d position;
    BtlPacket* packet;
    BtlPacket* formPacket;
    BtlPacket* modelPacket;

    specific = (s16)action->target.specificId;
    actionUID = action->uid;
    formation = btlFormationAllocState(0);
    btlFormationCopyRecord(formation, btlBossGetPakFile(6));
    packet = btlEffectCreateSkillNameMessagePacket(action->unit, specific & 0xffff);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    animPacket = btlUnitCreateAnimPacket(action->unit, 0, 0, 1.0f, 1);
    animPacket->actionUID = actionUID;
    btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
    animUid = animPacket->uid;
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreatePosRotColPacket(action->unit, NULL, &gBtlQuatIdentity, NULL);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLRECITE_E);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlBossGetPositiveZOffsetPosition(action->unit, &position);
    packet = btlUnitCreateRotatePacket(action->unit, &position, 0);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    for (other = gBtl->actionList.tail; other != NULL; other = other->prev) {
        if (action != other && (other->activeFlags & BTLACTION_ACTIVE_HAS_UNIT)) {
            packet = btlUnitCreateColorFadePacket(other->unit, 0xffffff, 0, 0, BTLUNIT_COLORFADE_RGB_THEN_ALPHA, 0);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
    }
    skillId = specific;
    btlMainGetCommandFieldColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorLerpPacket(colorFirst, colorSecond, 0x10);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    colorId = btlMainGetCommandLightColor(skillId);
    btlMainGetCommandCharColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorWorkPacket(colorId, colorFirst, colorSecond, 0x10, 0);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(skillId), 0x10);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateOtherUnitsFadeOutPacket(action, skillId, 0x10);
    packet->waitType = 4;
    packet->parentUID = animUid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    count = 0;
    for (i = 0; i < 3; i++) {
        summonId = action->target.summonIds[i];
        summonUnit = btlActionCreateWithUnit(1, summonId, datUnitEcAddEnemy(gBtl->startInfo.enmUnits, summonId))->unit;
        summonUnits[count] = summonUnit;
        count++;
        btlUnitInitFromCharId(summonUnit, summonId);
        modelPacket = btlUnitCreateModelPacket(summonUnit, summonId,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST |
            BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME | BTLUNIT_MODEL_LOAD_ADD_OBSTACLE |
            BTLUNIT_MODEL_LOAD_ZERO_SHADOW_ALPHA));
        modelPacket->waitType = 4;
        modelPacket->parentUID = animUid;
        modelPacket->preUpdateDelay = 0x1e;
        modelPacket->actionUID = actionUID;
        btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
        packet = btlUnitCreateColorFadePacket(summonUnit, -1, 0, 0, 1, 1);
        packet->waitType = 4;
        packet->parentUID = modelPacket->uid;
        packet->preUpdateDelay = 1;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    mdlEffectSetSelectedUnitsTriple(summonUnits[0], summonUnits[1], summonUnits[2]);
    btlFormationPlaceUnits();
    position.x = 0.0f;
    position.y = -1000.0f;
    position.z = 0.0f;
    for (i = 0; i < 3; i++) {
        btlUnitSetPos(summonUnits[i], &position);
    }
    packet = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x21], action->unit, 0, modelPacket->uid, 0x300);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlSoundCreateChannelCuePacket(0xa, 2, 5);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, action->unit, action->unit, 0, 0x200);
    formPacket->waitType = 4;
    formPacket->parentUID = modelPacket->uid;
    formPacket->actionUID = actionUID;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlPacketCreateCallbackPacket(btlBossUpdateDeactivateSummonerPacket, action->unit);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    packet->preUpdateDelay = 0x78;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ALL);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->postUpdateDelay = 0x1e;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    for (other = gBtl->actionList.tail; other != NULL; other = other->prev) {
        if (action != other && (other->activeFlags & BTLACTION_ACTIVE_HAS_UNIT)) {
            packet = btlUnitCreateColorFadePacket(other->unit, -1, 0, 0, 1, 0);
            packet->waitType = 4;
            packet->parentUID = formPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
    }
    bpRootRebuildPartyPanels();
    packet = btlMainCreateFieldLightBlendPacket(0x10);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFadePacket(0x10, 0);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateColorFadePacket(0x10);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateUnitFadeInPacket(8);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlFormationReleaseState(formation);
}
#pragma pop

// FUN_002f0e30
u32 btlBossSummonSceneBUpdate(BtlAction* action)
{
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        mdlEffectSetSelectedUnitsTriple(0, 0, 0);
        return 0;
    }

    return 1;
}

/* measured: btlBossVoiceScene1A8Init 24 edits -> 17 (the slot count is a u16 that is widened once after the unit walk, `boss1A8NaviLinePlayed` is the word at 0xB60), -> 0 with the declaration order below; opt_loop_invariants on + opt_lifetimes on. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of the boss voice scene of the three Statues of Hanged Man: queue the scene packets (voice ADX, formation
 * record, camera) for the acting boss. */
// FUN_002f0ea0
void btlBossVoiceScene1A8Init(BtlAction* action)
{
    u16 slot;
    BtlPacket* formPacket;
    BtlPacket* packet;
    u16 expected;
    BtlAction* slotAction;
    BtlUnit* leader;
    s32 allPresent;
    s32 count;
    BtlPacket* cameraPacket;
    struct BtlFormationState* formationA;
    BtlUnit* unit;
    u16 i;
    u16 alive;
    struct BtlFormationState* formationB;
    BtlPacket* animPacket;
    BtlAction* playing;

    expected = gBtl->bossSlots[3].count;
    gBtl->flags |= BTL_FLAG_80000;
    leader = NULL;
    alive = 0;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next) {
        if (datCalcIsDead(unit->datUnit, 0) == 0) {
            switch (unit->charId) {
            case CHAR_HANGED_MAN:
                leader = unit;
                break;
            case CHAR_STATUE:
            case CHAR_STATUE_117:
            case CHAR_STATUE_118:
                alive++;
                break;
            }
        }
    }
    count = expected;
    allPresent = alive == count;
    formationA = btlFormationAllocState(0);
    formationB = btlFormationAllocState(0);
    if (count == 1) {
        btlFormationCopyRecord(formationA, btlBossGetPakFile(2));
    } else {
        btlFormationCopyRecord(formationA, btlBossGetPakFile(3));
    }
    if (allPresent != 0) {
        btlFormationCopyRecord(formationB, btlBossGetPakFile(5));
    } else {
        btlFormationCopyRecord(formationB, btlBossGetPakFile(4));
    }
    slotAction = NULL;
    animPacket = NULL;
    for (slot = 0; slot < count; slot++) {
        slotAction = gBtl->bossSlots[slot].object;
        animPacket = btlUnitCreateAnimPacket(slotAction->unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
        animPacket->preUpdateDelay = 2;
        animPacket->actionUID = action->uid;
        btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
    }
    packet = btlSoundCreateStreamCuePacket(3, btlBossGetFirstPakFile(), 0);
    packet->preUpdateDelay = 2;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    for (slot = 0; slot < count; slot++) {
        slotAction = gBtl->bossSlots[slot].object;
        packet = btlUnitCreatePosRotColPacket(slotAction->unit, NULL, &gBtlQuatIdentity, NULL);
        packet->waitType = 4;
        packet->parentUID = animPacket->uid;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    cameraPacket = btlFormationCreatePacket(formationA, slotAction->unit, slotAction->unit, 0, 0x200);
    cameraPacket->actionUID = action->uid;
    btlPacketRegister(cameraPacket, BTLPACKET_TYPE_3D);
    for (i = 0; i < count; i++) {
        slotAction = gBtl->bossSlots[i].object;
        formPacket = btlFormationCreatePacket(formationA, slotAction->unit, slotAction->unit, 1, 0x200);
        formPacket->waitType = 5;
        formPacket->parentUID = cameraPacket->uid;
        formPacket->preUpdateDelay = 0x37;
        formPacket->actionUID = action->uid;
        btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
        btlUnitApplyModelMode(slotAction->unit, BTLUNIT_MODEL_SPECIAL_TRANSPARENCY);
        packet = btlUnitCreateColorFadePacket(slotAction->unit, 0xffffff, 6, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
        packet->waitType = 5;
        packet->parentUID = cameraPacket->uid;
        packet->preUpdateDelay = 0x41;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    if (allPresent != 0) {
        packet = btlPacketCreateCallbackPacket(btlBoss1A8UpdateStatueOnPacket, leader);
        packet->waitType = 4;
        packet->parentUID = cameraPacket->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        playing = btlOrderGetActionPlaying();
        if (playing != NULL) {
            playing->flags |= BTLACTION_FLAG_ROUNDUP_READY;
        }
    }
    formPacket = btlFormationCreatePacket(formationB, leader, leader, 0, 0x200);
    formPacket->waitType = 4;
    formPacket->parentUID = cameraPacket->uid;
    formPacket->actionUID = action->uid;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    if (allPresent != 0 && gBtl->boss1A8NaviLinePlayed == 0) {
        packet = btlTargetCreateEmptyPacket();
        packet->waitType = 5;
        packet->parentUID = formPacket->uid;
        packet->preUpdateDelay = 0x41;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_HANGED_MAN_IN_REACH);
        packet->waitType = 5;
        packet->parentUID = formPacket->uid;
        packet->preUpdateDelay = 0x41;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        gBtl->boss1A8NaviLinePlayed = 1;
    }
    gBtl->flags |= BTL_FLAG_RESET_PENDING;
    gBtl->pendingResetFlags |= (BTL_RESET_UNIT_IDLE | BTL_RESET_FORMATION | BTL_RESET_CAMERA);
    btlFormationReleaseState(formationB);
    btlFormationReleaseState(formationA);
}
#pragma pop

/* measured: btlBossVoiceScene1A8Update nd 31 -> 13 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
// FUN_002f14a0
// count is copied into cleanupCount for the second loop. The copy is a move-use of count, so b210's
// copy propagation keeps count in its own declared register (declared first: below both indices)
// instead of renaming it to the lhu temp; that is what puts the indices in $s0 and count in $s1.
u32 btlBossVoiceScene1A8Update(BtlAction* action)
{
    s32 count;
    u16 actionIndex;
    u16 cleanupIndex;
    s32 cleanupCount;
    BtlAction* current;
    BtlAction* cleanupAction;
    BtlPacket* packet;

    count = gBtl->bossSlots[3].count;
    for (actionIndex = 0; actionIndex < count; actionIndex++)
    {
        current = (BtlAction*)gBtl->bossSlots[actionIndex].object;
        if (current != btlOrderGetActionPlaying())
        {
            if ((current->unit->flags3 & BTLUNIT_FLAG3_ENDURE) != 0)
            {
                return 1;
            }
        }
        else
        {
            current->unit->flags3 &= ~BTLUNIT_FLAG3_ENDURE;
        }
    }

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        cleanupCount = count;
        for (cleanupIndex = 0; cleanupIndex < cleanupCount; cleanupIndex++)
        {
            cleanupAction = (BtlAction*)gBtl->bossSlots[cleanupIndex].object;
            btlTargetKillOrEndureUnit(cleanupAction, 0);
            btlOrderRemoveActionAll(cleanupAction);
        }
        gBtl->bossSlots[3].count = 0;
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}
#pragma pop

/* Boss hook of btlBossPlaceUnits (Chidori): puts the party and enemy units at their start positions. */
// FUN_002f1680
void btlBossPlaceUnits1A9(void)

{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-3.5e+02f, 5e+01f}, {1.3e+02f, 2e+02f}, {3.5e+02f, 5e+01f}};
  RwV3d scratch;
  s16 value2[3] = {0, 2, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = -130.0f;
      scratch.z = 200.0f;
      unit1->formationSlot = 1;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    switch (unit2->charId) {
    case CHAR_CHIDORI:
      scratch.x = 0.0f;
      scratch.z = -300.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Chidori): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002f1810
void btlBossEnemyDead1A9(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(2));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_CHIDORI:
      target = unit;
      break;
    }
  }
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* Boss hook of btlBossPlaceUnits (Jin): puts the party and enemy units at their start positions. */
// FUN_002f19d0
void btlBossPlaceUnits1AA(void)
{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-3.5e+02f, 5e+01f}, {1.3e+02f, 2e+02f}, {3.5e+02f, 5e+01f}};
  RwV3d scratch;
  s16 value2[3] = {0, 2, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = -130.0f;
      scratch.z = 200.0f;
      unit1->formationSlot = 1;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    switch (unit2->charId) {
    case CHAR_JIN_10F:
      scratch.x = 0.0f;
      scratch.z = -300.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}
/* Boss hook of btlBossGetMovePosition (Jin): returns the position the boss action moves to. */
// FUN_002f1b60
u32 btlBossGetMovePosition1AA(BtlAction* action, f32* position)
{
  BtlUnit* unit;
  BtlUnit* target;
  RwV3d sourcePosition;
  RwV3d targetPosition;
  RwV3d direction;
  u16 moveId;
  f32 distance;
  u32 result;

  unit = action->unit;
  if (unit->genus != UNIT_GENUS_EC) {
    result = 0;
  }
  else {
    if (unit->charId != CHAR_JIN_10F) {
      result = 0;
    }
    else {
      if (action->target.targetedCount != 1) {
        result = 0;
      }
      else {
        if (action->target.commandId != BTL_COMMAND_SKILL) {
          result = 0;
        }
        else {
          if ((gBtlSkillTable[action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON) == 0) {
            result = 0;
          }
          else {
            target = action->target.targetedActions[0]->unit;
            btlUnitGetGridSphereCenter(unit, &sourcePosition);
            btlUnitGetGridSphereCenterTowardTarget(target, unit, &targetPosition);
            direction.x = sourcePosition.x - targetPosition.x;
            direction.z = sourcePosition.z - targetPosition.z;
            direction.y = 0.0f;
            RwV3dNormalize(&direction, &direction);
            if (btlActionAnyTargetResultHasStumble(action) != 0) {
              moveId = 0xb;
            }
            else {
              moveId = 4;
            }
            distance = btlUnitGetAnimReach(unit, target, moveId);
            direction.x *= distance;
            direction.y *= distance;
            direction.z *= distance;
            position[0] = targetPosition.x + direction.x;
            position[1] = targetPosition.y + direction.y;
            position[2] = targetPosition.z + direction.z;
            result = 1;
          }
        }
      }
    }
  }
  return result;
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Jin): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002f1d40
void btlBossEnemyDead1AA(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(2));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_JIN_10F:
      target = unit;
      break;
    }
  }
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Boss hook of btlBossPlaceUnits (Takaya): puts the party and enemy units at their start positions. */
// FUN_002f1f00
void btlBossPlaceUnits1AB(void)

{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-3.5e+02f, 5e+01f}, {1.3e+02f, 2e+02f}, {3.5e+02f, 5e+01f}};
  RwV3d scratch;
  s16 value2[3] = {0, 2, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = -130.0f;
      scratch.z = 200.0f;
      unit1->formationSlot = 1;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    switch (unit2->charId) {
    case CHAR_TAKAYA_110:
      scratch.x = 0.0f;
      scratch.z = -300.0f;
      break;
    default:
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}
#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Takaya): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002f2090
void btlBossEnemyDead1AB(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(2));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_TAKAYA_110:
      target = unit;
      break;
    }
  }
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Boss hook of btlBossPlaceUnits (Nyx Avatar): puts the party and enemy units at their start positions. */
// FUN_002f2250
void btlBossPlaceUnits1AC(void)
{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-4.5e+02f, 4e+02f}, {-1.5e+02f, 5e+02f}, {4.5e+02f, 4e+02f}};
  RwV3d scratch;
  s16 value2[3] = {0, 1, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = 150.0f;
      scratch.z = 500.0f;
      unit1->formationSlot = 2;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    scratch.x = 0.0f;
    scratch.z = -500.0f;
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}

// FUN_002F23D0
u32 btlBossUpdateStartMoonlessGownPacket(void* data)
{
  BtlUnit* unit = data;
  datCalcAddBuffLevelsByMask(unit->datUnit, DAT_BUFFMASK_MOONLESS_GOWN, 1);
  gBtl->bossSlots[3].value = 1;
  return 1;
}

/* Removing this loses btlBossEnemyDead1A2 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002F2410
u32 btlBossUpdateClearMoonlessGownPacket(void* data)
{
  BtlUnit* unit = data;
  datCalcClearBuff(unit->datUnit, DAT_BUFF_MOONLESS_GOWN);
  gBtl->bossSlots[3].value = 0;
  return 1;
}
// FUN_002F2450
void btlBoss1ACQueueSceneA(BtlAction* action)
{
  gBtl->bossSlots[2].value = action->turnCount;
  btlVoiceQueueScene(btlBossVoiceScene1ACAInit, btlBossVoiceScene1ACAUpdate, action);
}

/* Removing this loses btlBossEnemyDead1A3 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
// FUN_002f2490
void btlBoss1ACQueueSceneB(BtlAction* action)
{
  btlVoiceQueueScene(btlBossVoiceScene1ACBInit, btlBossVoiceScene1ACBUpdate, action);
}
// FUN_002F24D0
u32 btlBoss1ACFirstEnemyHasBuff0B(void)
{
  s8 count;

  count = datCalcGetBuffLevel(gBtl->unitLists[UNIT_GENUS_EC].head->datUnit, DAT_BUFF_MOONLESS_GOWN);
  return 0 < count;
}

// FUN_002f2510
int btlBoss1ACGetTurnsSinceMark(BtlAction* action)
{
  int* frame;
  int previous;
  int current;
  int result;

  frame = &gBtl->bossSlots[2].state;
  previous = *frame;
  current = action->turnCount;
  if (current >= previous) {
    result = current - previous;
  }
  else {
    *frame = current;
    result = 0;
  }
  return result;
}

/* W419 negative: swapped actionPacket/parent local declaration order in btlBossVoiceScene1ACAInit; nd17 -> 24 at object 752/752. */
/* W421 classification: baseline verify nd17 at 752/752 (rate 0.022606).
 * This is action-input versus parent-packet saved-register role coloring,
 * not a commutative or argument-setup difference.  At +28 ours move
 * $s4,$a0 versus retail move $s0,$a0; +104/+152/+196/+280/+320/+392/
 * +508/+620/+684 ours ld $v1,($s4) versus retail ld $v1,($s0);
 * +316/+592 ours move $s0,$v0 versus retail move $s4,$v0; +328/+628
 * ours move $a0,$s0 versus retail move $a0,$s4; +384/+500/+676 ours
 * ld $v1,0x58($s0) versus retail ld $v1,0x58($s4).  Declaration swap
 * measured nd24 at 752/752 (rate 0.031915); exhaustive declaration
 * permutations and const-pointer spelling stayed at or above nd17. */
extern const RwV3d gBtlVoiceCam66StartPos;
extern const RwV3d gBtlVoiceCam66StartAt;
extern const RwV3d gBtlVoiceCam66EndPos;
extern const RwV3d gBtlVoiceCam66EndAt;
/* measured: btlBossVoiceScene1ACAInit 35 -> 33 edits with opt_loop_invariants on + opt_lifetimes on, then 0 with the declaration order below; btlBossUpdateStartMoonlessGownPacket takes void* (packet callback). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of voice scene A of encounter 0x1AC. */
// FUN_002f2550
void btlBossVoiceScene1ACAInit(BtlAction* action)
{
    BtlPacket* formPacket;
    BtlPacket* messagePacket;
    BtlPacket* sePacket;
    BtlUnit* unit;
    BtlPacket* packet;
    struct BtlFormationState* formation;

    unit = gBtl->unitLists[UNIT_GENUS_EC].head;
    formation = btlFormationAllocState(0);
    btlFormationCopyRecord(formation, btlBossGetPakFile(3));
    packet = btlEffectCreateSkillNameMessagePacket(unit, SKILL_MOONLESS_GOWN);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->preUpdateDelay = 3;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlEffectCreateCrossfadePacket(BTL_CROSSFADE_SLOT);
    packet->preUpdateDelay = 3;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateMoveToPacket(gBtl->actionList.head, &gBtlVoiceCam66StartPos, &gBtlVoiceCam66StartAt, &gBtlVoiceCam66EndPos, &gBtlVoiceCam66EndAt, 6.6666665f);
    packet->preUpdateDelay = 3;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    sePacket = btlSoundCreateSkillSEPacket(SKILL_MOONLESS_GOWN, 0);
    sePacket->actionUID = action->uid;
    btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, unit, unit, 0, 0x200);
    formPacket->waitType = 4;
    formPacket->parentUID = sePacket->uid;
    formPacket->actionUID = action->uid;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, unit, unit, 1, 0x200);
    formPacket->waitType = 4;
    formPacket->parentUID = sePacket->uid;
    formPacket->actionUID = action->uid;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(1);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    messagePacket = btlPacketCreateCastMessage(unit, BTLMSG_MOONLESS_GOWN_ACTIVATED_ENEMY);
    messagePacket->postUpdateWaits[0].type = 5;
    messagePacket->postUpdateWaits[0].value = formPacket->uid;
    messagePacket->preUpdateDelay = 0x9b;
    messagePacket->actionUID = action->uid;
    btlPacketRegister(messagePacket, BTLPACKET_TYPE_2D);
    packet = btlPacketCreateCallbackPacket(btlBossUpdateStartMoonlessGownPacket, unit);
    packet->waitType = 5;
    packet->parentUID = messagePacket->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlFormationReleaseState(formation);
}
#pragma pop
// FUN_002f2840
u32 btlBossVoiceScene1ACAUpdate(BtlAction* action)
{
  BtlPacket* status;

  status = btlPacketFindFirstWaitTargetByActionUID(action->uid,BTL_UIDMAX);
  return status != 0;

}

/* Init of voice scene B of encounter 0x1AC. */
// FUN_002f2890
void btlBossVoiceScene1ACBInit(BtlAction* action)
{
  BtlUnit* unit;
  void* object;
  BtlPacket* actionPacket;
  BtlPacket* packet;
  BtlPacket* parent;
  u32 variant;
  unit = gBtl->unitLists[UNIT_GENUS_EC].head;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(4));
  {
    BtlPacket* introPacket;
    introPacket = btlEffectCreateSkillNameMessagePacket(unit, SKILL_MOONLESS_GOWN_067);
    introPacket->actionUID = action->uid;
    btlPacketRegister(introPacket, BTLPACKET_TYPE_2D);
  }
  {
    BtlPacket* introPacket;
    introPacket = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    introPacket->preUpdateDelay = 3;
    introPacket->actionUID = action->uid;
    btlPacketRegister(introPacket, 0);
  }
  {
    BtlPacket* introPacket;
    introPacket = btlEffectCreateCrossfadePacket(BTL_CROSSFADE_SLOT);
    introPacket->preUpdateDelay = 3;
    introPacket->actionUID = action->uid;
    btlPacketRegister(introPacket, 0);
  }
  variant = datCalcRand(DATCALC_RAND_PERCENT) < 0x32;
  {
    BtlPacket* introPacket;
    introPacket = btlCameraCreateMoveToPacket(gBtl->actionList.head,
                                           &gBtlVoiceCam67StartPos[variant],
                                           &gBtlVoiceCam67StartAt[variant],
                                           &gBtlVoiceCam67EndPos[variant],
                                           &gBtlVoiceCam67EndAt[variant],
                                           fBtlVoiceCameraTableDuration);
    introPacket->preUpdateDelay = 3;
    introPacket->actionUID = action->uid;
    btlPacketRegister(introPacket, 0);
  }
  parent = btlSoundCreateSkillSEPacket(SKILL_MOONLESS_GOWN_067, 0);
  parent->actionUID = action->uid;
  btlPacketRegister(parent, 1);
  actionPacket = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
  actionPacket->waitType = 4;
  actionPacket->parentUID = parent->uid;
  actionPacket->actionUID = action->uid;
  btlPacketRegister(actionPacket, BTLPACKET_TYPE_3D);
  {
    BtlPacket* waitPacket;
    waitPacket = btlSoundCreateDynamicCuePacket(0);
    waitPacket->waitType = 5;
    waitPacket->parentUID = actionPacket->uid;
    btlPacketRegister(waitPacket, 1);
  }
  packet = btlPacketCreateCastMessage(unit, BTLMSG_MOONLESS_GOWN_LIFTED_2);
  packet->postUpdateWaits[0].type = 5;
  packet->postUpdateWaits[0].value = actionPacket->uid;
  packet->actionUID = action->uid;
  packet->preUpdateDelay = 0x28;
  btlPacketRegister(packet, BTLPACKET_TYPE_2D);
  {
    BtlPacket* waitPacket;
    waitPacket = btlPacketCreateCallbackPacket(btlBossUpdateClearMoonlessGownPacket, unit);
    waitPacket->waitType = 5;
    waitPacket->parentUID = packet->uid;
    waitPacket->actionUID = action->uid;
    btlPacketRegister(waitPacket, 1);
  }
  btlFormationReleaseState(object);
}

/* W367 pragma probe: opt_propagation off nd 1029 -> 1024; on nd 1029; object 1620/1632. */
#pragma optimization_level 2
// FUN_002f2b40
u32 btlBossVoiceScene1ACBUpdate(BtlAction* action)
{
  BtlPacket* status;

  status = btlPacketFindFirstWaitTargetByActionUID(action->uid,BTL_UIDMAX);
  return status != 0;
}

/* Init of the boss voice scene of Nyx Avatar's form change: queue the scene packets for the acting boss (the NYX_TAROT_CHANGE action
 * procedure, the camera, the self formation effect and animation 0x17, the formation reset, the skill-name message, the colour / tint /
 * other-units fade packets, the skill's formation effect and its skill SE and cues). No voice ADX is queued directly; any audio comes
 * from the scripts and effects. */
// FUN_002f2b90
void btlBossVoiceScene1ACFormInit(BtlAction* action)
{
    u32 colorFirst;
    u32 colorSecond;
    char formationName[0x80];
    u16 skillId;
    s64 actionUID;
    BtlPacket* effectPacket;
    BtlPacket* parentPacket;
    BtlPacket* camPacket;
    struct BtlFormationState* formationB;
    BtlPacket* packet;
    BtlPacket* sePacket;
    BtlPacket* formPacket0;
    BtlPacket* formPacket1;
    u32 colorId;
    struct BtlFormationState* formationA;
    s32 animFrames;

    actionUID = action->uid;
    animFrames = btlUnitGetAnimFrameCount(action->unit, 0x17, 1.0f);
    skillId = gBtlVoiceBossForms[gBtl->bossSlots[1].count].skillId;
    formationA = btlFormationAllocState(0);
    formationB = btlFormationAllocState(1);
    btlFormationCopyRecord(formationA, btlBossGetPakFile(5));
    parentPacket = btlTargetCreateSpawnActionProcPacket(action, 2, "NYX_TAROT_CHANGE");
    parentPacket->preUpdateDelay = 0x1e;
    parentPacket->actionUID = action->uid;
    btlPacketRegister(parentPacket, BTLPACKET_TYPE_0);
    camPacket = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    camPacket->waitType = 4;
    camPacket->parentUID = parentPacket->uid;
    camPacket->preUpdateDelay = 0x10;
    btlPacketRegister(camPacket, BTLPACKET_TYPE_0);
    packet = btlFormationCreateSelfEffectPacket(formationA, action->unit, (s16)animFrames + 6, 0, 0x200);
    packet->waitType = 4;
    packet->parentUID = camPacket->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    parentPacket = btlUnitCreateAnimPacket(action->unit, 0x17, 0, 1.0f, 0);
    parentPacket->waitType = 4;
    parentPacket->parentUID = camPacket->uid;
    parentPacket->preUpdateDelay = 4;
    parentPacket->actionUID = action->uid;
    btlPacketRegister(parentPacket, BTLPACKET_TYPE_1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->waitType = 4;
    packet->parentUID = parentPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlEffectCreateSkillNameMessagePacket(action->unit, skillId);
    packet->waitType = 4;
    packet->parentUID = parentPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    btlMainGetCommandFieldColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorLerpPacket(colorFirst, colorSecond, 0x10);
    packet->waitType = 4;
    packet->parentUID = camPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    colorId = btlMainGetCommandLightColor(skillId);
    btlMainGetCommandCharColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorWorkPacket(colorId, colorFirst, colorSecond, 0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
    packet->waitType = 4;
    packet->parentUID = camPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(skillId), 0x10);
    packet->waitType = 4;
    packet->parentUID = camPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateOtherUnitsFadeOutPacket(action, skillId, 0x10);
    packet->waitType = 4;
    packet->parentUID = camPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlEffectFormatSkillBedPath(skillId, formationName);
    effectPacket = btlFormationCreateNamedPacket(formationB, formationName, 0);
    effectPacket->waitType = 4;
    effectPacket->parentUID = camPacket->uid;
    effectPacket->preUpdateDelay = animFrames;
    effectPacket->actionUID = actionUID;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
    sePacket = btlSoundCreateSkillSEPacket(skillId, 0);
    sePacket->waitType = 4;
    sePacket->parentUID = effectPacket->uid;
    btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
    formPacket0 = btlFormationCreatePacket(formationB, action->unit, action->unit, 0, 0);
    formPacket0->waitType = 4;
    formPacket0->parentUID = effectPacket->uid;
    formPacket0->preUpdateWait.type = 4;
    formPacket0->preUpdateWait.value = sePacket->uid;
    formPacket0->actionUID = actionUID;
    btlPacketRegister(formPacket0, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = formPacket0->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    formPacket1 = btlFormationCreatePacket(formationB, action->unit, action->unit, 1, 0);
    formPacket1->waitType = 4;
    formPacket1->parentUID = effectPacket->uid;
    formPacket1->preUpdateWait.type = 4;
    formPacket1->preUpdateWait.value = sePacket->uid;
    formPacket1->actionUID = actionUID;
    btlPacketRegister(formPacket1, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(1);
    packet->waitType = 5;
    packet->parentUID = formPacket1->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFieldLightBlendPacket(0x10);
    packet->waitType = 0xb;
    packet->parentUID = formPacket1->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
    packet->waitType = 0xb;
    packet->parentUID = formPacket1->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateColorFadePacket(0x10);
    packet->waitType = 0xb;
    packet->parentUID = formPacket1->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateUnitFadeInPacket(8);
    packet->waitType = 0xb;
    packet->parentUID = formPacket1->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    gBtl->flags |= BTL_FLAG_RESET_PENDING;
    gBtl->pendingResetFlags |= (BTL_RESET_UNIT_IDLE | BTL_RESET_FORMATION | BTL_RESET_CAMERA);
    btlFormationReleaseState(formationB);
    btlFormationReleaseState(formationA);
}

/* W367 pragma probe: opt_propagation off nd 1176 -> 1109; on nd 1176; object 1812/1824. */
// FUN_002f3190
u32 btlBossVoiceScene1ACFormUpdate(BtlAction* action)
{
  u32 value2;
  DatUnit* value;
  u32 value3;
  /* Retail's views in this function (config/retail_view_allowlist.txt): the u16 maximum HP goes to datCalcSetHp as the returned word, with no andi 0xFFFF. */
  extern u32 datCalcGetMaxHp();
  extern void datCalcSetHp();

  if (btlPacketFindFirstWaitTargetByActionUID(action->uid,BTL_UIDMAX) == 0) {
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_80000;
    value = action->unit->datUnit;
    value2 = gBtlVoiceBossForms[gBtl->bossSlots[1].count].charId;
    btlUnitInitFromCharId(action->unit,value2);
    value->id = value2;
    value->id2 = value2;
    value3 = datCalcGetMaxHp(value);
    datCalcSetHp(value,value3);
    datCalcSetSp(value, datCalcGetMaxSp(value));
    datCalcClearBadStatus(value,UNIT_BADSTATUS_ALL);
    datClearCharIdBit(value2);
    btlClearDatFlagBlock();
    datCalcClearBuff(value,DAT_BUFF_FIRE_BREAK);
    datCalcClearBuff(value,DAT_BUFF_ICE_BREAK);
    datCalcClearBuff(value,DAT_BUFF_WIND_BREAK);
    datCalcClearBuff(value,DAT_BUFF_ELEC_BREAK);
    btlUnitUpdateIdleAnimFromStatus(action->unit,6);
    gBtl->bossSlots[1].count = gBtl->bossSlots[1].count + 1;
    bpRootRebuildPartyPanels();
    return 0;
  }
  return 1;
}

/* Init of the boss voice scene of Nyx Avatar: queue the scene packets (voice ADX, formation record, camera) for the
 * acting boss. */
// FUN_002f3320
void btlBossVoiceScene1ACNoFormInit(BtlAction* action)
{
  BtlUnit* unit;
  void* object;
  BtlPacket* parent;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  gBtl->flags |= BTL_FLAG_80000;
  unit = action->unit;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(6));
  packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1AC_99.ADX");
  btlPacketRegister(packet, 1);
  parent = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 2;
  parent->actionUID = action->uid;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(unit, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}

/* W212: template 002ef000 confirms direct packet locals and flag-first setup already used here; target remains nd768/1064 (window 1136). Residual starts at frame 0x70 versus retail 0xa0 and retail has 52 bytes of real tail code, so the deficit is reconstruction rather than a removable staged result. */
/* W367 stacked probe: opt_common_subs + opt_propagation nd 758 -> 696; singles 753/751; object 1100/1136. */
// FUN_002f3520
u32 btlBossVoiceScene1ACNoFormUpdate(BtlAction* action)
{
    BtlPacket* packet;

    if (action != btlOrderGetActionPlaying())
    {
        if ((action->unit->flags3 & BTLUNIT_FLAG3_ENDURE) != 0)
        {
            return 1;
        }
    }
    else
    {
        action->unit->flags3 &= ~BTLUNIT_FLAG3_ENDURE;
    }

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        btlTargetKillOrEndureUnit(action, 0);
        btlOrderRemoveActionAll(action);
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}

/* Removing this loses btlBossVoiceScene1A4ChariotJusticeUpdate (MATCH nd0 -> MISMATCH nd42) - measured W161. */
// FUN_002f3670
void btlBossOnActionCreate1AD(BtlAction* action)
{
    BtlUnit* unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_PC) {
            switch (unit->charId) {
            case PC_HERO:
                datPersonaClearHeroPersonas();
                datPersonaAddHeroPersona(PERSONA_UNIVERSE);
                datPersonaEquipHeroPersonaById(PERSONA_UNIVERSE);
                btlUnitInitPersona(unit, PERSONA_UNIVERSE);
                datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_ALL);
                break;
            }
        } else if (unit->genus == UNIT_GENUS_EC) {
            switch (unit->charId) {
            case CHAR_NYX:
                unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                break;
            }
        }
    }
}
/* Boss hook of btlBossPlaceUnits (Nyx): puts the party and enemy units at their start positions. */
// FUN_002f3760
void btlBossPlaceUnits1AD(void)
{
    BtlUnit* unit;
    RwV3d position;

    position.y = 0.0f;
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head;
         unit != NULL; unit = unit->next) {
        if (unit->charId == 1) {
            position.x = 0.0f;
            position.z = 500.0f;
            unit->formationSlot = 0;
        } else {
            position.x = 0.0f;
            position.z = 0.0f;
        }
        btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
        btlUnitSetPos(unit, &position);
    }

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        position.x = 0.0f;
        position.z = -500.0f;
        btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
        btlUnitSetPos(unit, &position);
    }
}

#pragma opt_loop_invariants on
/* Defeat hook of encounter 0x1ad (Nyx): stops the BGM if enabled, clears gBtl->flags 0x02000000, loads pak file 3
 * into a formation state and queues the defeat packets for the Nyx unit. */
// FUN_002f3840
void btlBossEnemyDead1AD(void)
{
    BtlUnit* source;
    BtlUnit* target;
    void* object;
    BtlUnit* unit;
    BtlPacket* packet;

    btlSoundStopBgmIfEnabled();
    gBtl->flags &= ~0x02000000;
    object = btlFormationAllocState(0);
    btlFormationCopyRecord(object, btlBossGetPakFile(3));

    source = gBtl->actionList.head->unit;
    target = NULL;
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next) {
        switch (unit->charId) {
        case CHAR_NYX:
            target = unit;
            break;
        }
    }

    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->preUpdateDelay = 3;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);

    packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
    packet->preUpdateDelay = 3;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);

    packet = btlFormationCreatePacket(object, source, target, 0, 0x200);
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);

    packet = btlEffectCreateFadeOutPacket(&gBtlWhite, 0xc);
    packet->preUpdateDelay = 0xe5;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* Removing this loses btlBossEnemyDead1A5 (MATCH nd0 -> MISMATCH nd14) - measured W161. */

// FUN_002f39b0
void btlBoss1ADQueueScene(BtlAction* action)
{
    BtlAction* currentAction;
    BtlUnit* unit;
    u16* phase;

    currentAction = btlOrderGetActionPlaying();
    if (currentAction != NULL) {
        if (currentAction->target.specificId == SKILL_GREAT_SEAL) {
            btlVoiceQueueScene(btlBossVoiceScene1ADSkill157Init, btlBossVoiceScene1ADSkill157Update, action);
        } else {
            unit = currentAction->unit;
            if (unit->genus == UNIT_GENUS_EC && unit->charId == CHAR_NYX) {
                phase = &gBtl->bossSlots[1].count;
                if (*phase == 0) {
                    (*phase)++;
                } else {
                    btlVoiceQueueScene(btlBossVoiceScene1ADInit, btlBossVoiceScene1ADUpdate, action);
                }
            }
        }
    }
}
extern const RwV3d gBtlVoiceCamPhaseStartPos[];
extern const RwV3d gBtlVoiceCamPhaseStartAt[];
extern const RwV3d gBtlVoiceCamPhaseEndPos[];
extern const RwV3d gBtlVoiceCamPhaseEndAt[];
extern const f32 gBtlVoiceCamPhaseFrames[];
/* measured: btlBossVoiceScene1ADInit nd 1456 -> 12 with opt_loop_invariants on + opt_lifetimes on (every packet keeps its own register), then 0 with the source forms below. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of the Nyx (1AD) voice scene. */
// FUN_002f3a80
void btlBossVoiceScene1ADInit(BtlAction* action)
{
    BtlTargetResult statusResult;
    char formationName[0x80];
    s32 cueIds[3];
    s32 voiceIds[3];
    u32 colorFirst;
    u32 colorSecond;
    BtlPacket* packet;
    BtlPacket* chain;
    BtlPacket* effectPacket;
    BtlPacket* sePacket;
    BtlPacket* formPacket;
    BtlPacket* lastPacket;
    BtlPacket* animPacket;
    BtlAction* target;
    struct BtlFormationState* formation;
    u64 actionUID;
    u64 parentUID;
    s32 variant;
    u32 colorId;
    s32 castMessage;
    u16 skillId;
    u16 i;
    u16 targetIndex;
    u16 resultIndex;

    switch (gBtl->bossSlots[1].count) {
    case 1:
        skillId = SKILL_YELL;
        castMessage = 0x11a;
        cueIds[0] = 0x1d4;
        cueIds[1] = 0x1d3;
        cueIds[2] = 0x1d1;
        voiceIds[0] = -1;
        voiceIds[1] = -1;
        voiceIds[2] = -1;
        variant = 0;
        break;
    case 2:
        skillId = SKILL_YELL_062;
        castMessage = 0x11b;
        cueIds[0] = 0x1cf;
        cueIds[1] = 0x1d7;
        cueIds[2] = 0x1d2;
        voiceIds[0] = -1;
        voiceIds[1] = -1;
        voiceIds[2] = -1;
        variant = 1;
        break;
    default:
        skillId = SKILL_YELL_06C;
        castMessage = 0x11c;
        cueIds[0] = 0x1d6;
        cueIds[1] = 0x1d0;
        cueIds[2] = -1;
        voiceIds[0] = -1;
        voiceIds[1] = -1;
        voiceIds[2] = 0x386;
        variant = 2;
        break;
    }
    gBtl->bossSlots[1].count++;
    actionUID = action->uid;
    action->target.commandId = BTL_COMMAND_SKILL;
    action->target.specificId = skillId;
    btlAICommandPickAi(action, 0);
    btlTargetCalcActionResults(action);
    formation = btlFormationAllocState(1);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->preUpdateDelay = 0;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    chain = btlCameraCreateMoveToPacket(gBtl->actionList.head, &gBtlVoiceCamPhaseStartPos[variant], &gBtlVoiceCamPhaseStartAt[variant], &gBtlVoiceCamPhaseEndPos[variant], &gBtlVoiceCamPhaseEndAt[variant], gBtlVoiceCamPhaseFrames[variant] / 30.0f);
    chain->preUpdateDelay = 0;
    chain->actionUID = action->uid;
    btlPacketRegister(chain, BTLPACKET_TYPE_0);
    parentUID = 0;
    for (i = 0; i < 3; i++) {
        if (cueIds[i] != -1) {
            chain = btlSoundCreateRecordRequestPacket(action, 0x1f, cueIds[i], 0, 1);
        } else if (voiceIds[i] != -1) {
            chain = btlVoiceCreatePlayChannelPacket(gBtl->voicePlayback.navigatorBank, 2, 0x386, 1);
        } else {
            continue;
        }
        chain->waitType = 4;
        chain->parentUID = parentUID;
        chain->preUpdateDelay = 0;
        chain->actionUID = actionUID;
        btlPacketRegister(chain, BTLPACKET_TYPE_0);
        parentUID = chain->uid;
    }
    btlMainGetCommandFieldColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorLerpPacket(colorFirst, colorSecond, 0x10);
    packet->waitType = 4;
    packet->parentUID = chain->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    colorId = btlMainGetCommandLightColor(skillId);
    btlMainGetCommandCharColors(skillId, &colorFirst, &colorSecond);
    packet = btlMainCreateColorWorkPacket(colorId, colorFirst, colorSecond, 0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
    packet->waitType = 4;
    packet->parentUID = chain->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(skillId), 0x10);
    packet->waitType = 4;
    packet->parentUID = chain->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateOtherUnitsFadeOutPacket(action, skillId, 0x10);
    packet->waitType = 4;
    packet->parentUID = chain->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlEffectFormatSkillBedPath(skillId, formationName);
    effectPacket = btlFormationCreateNamedPacket(formation, formationName, 0);
    effectPacket->waitType = 4;
    effectPacket->parentUID = chain->uid;
    effectPacket->preUpdateDelay = 0;
    effectPacket->actionUID = actionUID;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
    sePacket = btlSoundCreateSkillSEPacket(skillId, 0);
    sePacket->waitType = 4;
    sePacket->parentUID = chain->uid;
    sePacket->actionUID = actionUID;
    btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, action->unit, action->unit, 0, 0);
    lastPacket = formPacket;
    formPacket->waitType = 4;
    formPacket->parentUID = effectPacket->uid;
    formPacket->preUpdateWait.type = 4;
    formPacket->preUpdateWait.value = sePacket->uid;
    formPacket->actionUID = actionUID;
    btlPacketRegister(lastPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = lastPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    for (targetIndex = 0; targetIndex < action->target.targetedCount; targetIndex++) {
        target = action->target.targetedActions[targetIndex];
        packet = btlPacketCreateHpRatio(target->unit);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        formPacket = btlFormationCreatePacket(formation, target->unit, target->unit, 1, 0);
        lastPacket = formPacket;
        formPacket->waitType = 4;
        formPacket->parentUID = effectPacket->uid;
        formPacket->preUpdateWait.type = 4;
        formPacket->preUpdateWait.value = sePacket->uid;
        formPacket->actionUID = actionUID;
        btlPacketRegister(lastPacket, BTLPACKET_TYPE_3D);
        packet = btlSoundCreateDynamicCuePacket(1);
        packet->waitType = 5;
        packet->parentUID = lastPacket->uid;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        for (resultIndex = 0; resultIndex < target->resolution.resultCount; resultIndex++) {
            animPacket = btlUnitCreateAnimPacket(target->unit, target->results[resultIndex].reactionAnimId, 0, 1.0f, 0);
            animPacket->waitType = 0xb;
            animPacket->parentUID = lastPacket->uid;
            animPacket->actionUID = actionUID;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            if (resultIndex == 0) {
                packet = btlPacketCreateCastMessage(target->unit, (s16)castMessage);
                packet->waitType = 0xb;
                packet->parentUID = lastPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            packet = btlFormationCreate050aPacket(action->unit, target->unit, action->target.specificId, target->resolution.hitOutcome, target->resolution.hitKind, resultIndex, target->resolution.resultCount, &target->results[resultIndex]);
            packet->waitType = 5;
            packet->parentUID = animPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            packet = btlTargetCreateResultPacket(action, target, &target->results[resultIndex], target->resolution.hitOutcome, target->resolution.hitKind);
            packet->waitType = 5;
            packet->parentUID = animPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        if (skillId == SKILL_YELL) {
            animPacket = btlUnitCreateAnimPacket(target->unit, BTLUNIT_ANIM_GET_UP, 0, 1.0f, 0);
            animPacket->waitType = 5;
            animPacket->parentUID = lastPacket->uid;
            animPacket->preUpdateDelay = 0xa1;
            animPacket->actionUID = actionUID;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            btlTargetResultReset(&statusResult);
            statusResult.clearStatusFlags = 0x100000;
            packet = btlTargetCreateResultPacket(action, target, &statusResult, 1, 1);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    }
    packet = btlMainCreateFieldLightBlendPacket(0x10);
    packet->waitType = 0xb;
    packet->parentUID = lastPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
    packet->waitType = 0xb;
    packet->parentUID = lastPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateColorFadePacket(0x10);
    packet->waitType = 0xb;
    packet->parentUID = lastPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateUnitFadeInPacket(8);
    packet->waitType = 0xb;
    packet->parentUID = lastPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlFormationReleaseState(formation);
}
#pragma pop

// FUN_002f43a0
u32 btlBossVoiceScene1ADUpdate(BtlAction* action)
{
    BtlPacket* packet;

    packet = btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX);
    if (packet == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        return 0;
    }

    return 1;
}

#pragma opt_loop_invariants on
// FUN_002F4410
void btlBossVoiceScene1ADSkill157Init(BtlAction* unused)
{
    BtlUnit* node;
    u16 wantedId;
    BtlAction* action;
    wantedId = 0x112;
    node = gBtl->unitLists[UNIT_GENUS_EC].head;
    while (node != NULL)
    {
        if (node->charId == wantedId)
        {
            break;
        }
        node = node->next;
    }
    action = btlActionFindByUnit(node);
    btlTargetKillOrEndureUnit(action, 0);
}
#pragma opt_loop_invariants off


// FUN_002f4480
u32 btlBossVoiceScene1ADSkill157Update(BtlAction* action)
{
    return 0;
}

/* Removing this loses btlBossStart1A6 (MATCH nd0 -> MISMATCH nd32) - measured W161. */
// FUN_002f4490
void btlBossOnActionCreate1AE(BtlAction* action)
{
    BtlUnit* unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC)
        {
            switch (unit->charId)
            {
            case CHAR_ELIZABETH:
                action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
                unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
                btlOrderAddAction(action);
                break;
            }

            switch (unit->charId)
            {
            case CHAR_ELIZABETH:
                btlUnitInitPersona(unit, PERSONA_JACK_FROST);
                break;
            }
        }
    }
}
/* Places the units for encounter 0x1ae (Elizabeth): the hero at (-130, 200) in slot 1, the other party members on the
 * fixed x/z positions of a three-entry table. */
// FUN_002f4540
void btlBossPlaceUnits1AE(void)
{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-3.5e+02f, 5e+01f}, {1.3e+02f, 2e+02f}, {3.5e+02f, 5e+01f}};
  RwV3d scratch;
  s16 value2[3] = {0, 2, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = -130.0f;
      scratch.z = 200.0f;
      unit1->formationSlot = 1;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    switch (unit2->charId) {
    case CHAR_ELIZABETH:
      scratch.x = 0.0f;
      scratch.z = -300.0f;
      break;
    }
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}

/* Removing this loses btlBoss1A6IsStrengthAlive (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Elizabeth): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002f46d0
void btlBossEnemyDead1AE(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(2));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_ELIZABETH:
      target = unit;
      break;
    }
  }
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* Boss hook of btlBossOnActionCreate (Metis): sets the boss unit's flags (and, per encounter, its persona or
 * turn-order entry) when its action is created. */
// FUN_002f4890
void btlBossOnActionCreate1AF(BtlAction* action)
{
    BtlUnit* unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = action->unit;
        if (unit->genus != UNIT_GENUS_EC)
        {
            action->flags |= BTLACTION_FLAG_SUPPRESS_CUT_IN_VOICE;
        }
        else
        {
            switch (unit->charId)
            {
            case CHAR_METIS:
                action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
                unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
            }
            switch (unit->charId)
            {
            case CHAR_METIS:
                btlUnitInitPersona(unit, PERSONA_PSYCHE);
            }
        }
    }
}

/* Boss hook of btlBossPlaceUnits (Metis): puts the party and enemy units at their start positions. */
// FUN_002f4950
void btlBossPlaceUnits1AF(void)
{
    RwV3d position;
    BtlUnit* unit;

    position.y = 0.0f;
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head;
         unit != NULL; unit = unit->next)
    {
        if (unit->charId == 1)
        {
            position.x = 0.0f;
            position.z = 300.0f;
            unit->formationSlot = 0;
        }
        btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
        btlUnitSetPos(unit, &position);
    }
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
         unit != NULL; unit = unit->next)
    {
        switch (unit->charId)
        {
        case CHAR_METIS:
            position.x = 0.0f;
            position.z = -300.0f;
        }
        btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
        btlUnitSetPos(unit, &position);
    }
}

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Metis): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002f4a40
void btlBossEnemyDead1AF(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(2));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_METIS:
      target = unit;
      break;
    }
  }
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* Boss hook of btlBossOnActionCreate (???): sets the boss unit's flags (and, per encounter, its persona or turn-order
 * entry) when its action is created. */
// FUN_002f4c00
void btlBossOnActionCreate1B0(BtlAction* action)
{
    BtlUnit* unit;

    if (((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) &&
        ((unit = action->unit)->genus == UNIT_GENUS_EC))
    {
        switch (unit->charId)
        {
        case CHAR_0EA:
            action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
            unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
            gBtl->bossStateValue = 1;
            gBtl->boss1B0PersonaId = 0xe1;
            memset(gBtl->boss1B0FormPickCounts, 0, sizeof(gBtl->boss1B0FormPickCounts));
            gBtl->boss1B0FormPickCounts[PC_HERO] = 1;
        }
        switch (unit->charId)
        {
        case CHAR_0EA:
            btlUnitInitPersona(unit, PERSONA_PYRO_JACK);
        }
    }
}

/* Boss hook of btlBossPlaceUnits (???): puts the party and enemy units at their start positions. */
// FUN_002f4ce0
void btlBossPlaceUnits1B0(void)
{
    VoiceXZ positions[3] = {{-350.0f, 50.0f}, {130.0f, 200.0f},
                            {350.0f, 50.0f}};
    RwV3d position;
    VoiceSlots slots;
    BtlUnit* primaryUnit;
    BtlUnit* secondaryUnit;
    s16 index;
    VoiceXZ* selected;

    slots = *(VoiceSlots*)gBtlBoss1B0PartySlots;
    index = 0;
    position.y = 0.0f;
    for (primaryUnit = gBtl->unitLists[UNIT_GENUS_PC].head;
         primaryUnit != NULL; primaryUnit = primaryUnit->next)
    {
        if (primaryUnit->charId == 1)
        {
            position.x = -130.0f;
            position.z = 200.0f;
            primaryUnit->formationSlot = 1;
        }
        else
        {
            selected = &positions[index];
            position.x = selected->x;
            position.z = selected->z;
            primaryUnit->formationSlot = slots.values[index];
            index++;
        }
        btlTargetPositionToCell(&primaryUnit->cellX,&primaryUnit->cellZ,&position);
        btlUnitSetPos(primaryUnit, &position);
    }
    for (secondaryUnit = gBtl->unitLists[UNIT_GENUS_EC].head;
         secondaryUnit != NULL; secondaryUnit = secondaryUnit->next)
    {
        switch (secondaryUnit->charId)
        {
        case CHAR_0EA:
            position.x = 0.0f;
            position.z = -300.0f;
        }
        btlTargetPositionToCell(&secondaryUnit->cellX,&secondaryUnit->cellZ,&position);
        btlUnitSetPos(secondaryUnit, &position);
    }
}

#pragma opt_loop_invariants on
/* Defeat hook of encounter 0x1b0: clears gBtl->flags 0x02000000, loads pak file 2, finds the boss unit (charId 0xea),
 * plays its animation 0x12 and queues the defeat packets. */
// FUN_002f4e70
void btlBossEnemyDead1B0(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(2));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_0EA:
      target = unit;
      break;
    }
  }
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


#pragma push
#pragma opt_loop_invariants on
/* measured: btlBoss1B0PickLeastUsedPc nd 557 -> 0 with loop invariants on (the hoisted 9 and the table base stay in registers). */
// FUN_002F5030
void btlBoss1B0PickLeastUsedPc(BtlAction* action)
{
    BtlUnit* candidates[4];
    BtlUnit* pool[4];
    BtlUnit* unit;
    BtlUnit* chosen;
    u16 lowest;
    u16 candidateCount;
    u16 poolCount;
    u16 index;

    lowest = 0xffff;
    candidateCount = 0;
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
        if (gBtl->bossStateValue != unit->charId && unit->charId != PC_SHINJIRO_OR_METIS) {
            candidates[candidateCount] = unit;
            if (gBtl->boss1B0FormPickCounts[unit->charId] < lowest) {
                lowest = gBtl->boss1B0FormPickCounts[unit->charId];
            }
            candidateCount++;
        }
    }
    if (candidateCount != 0) {
        poolCount = 0;
        for (index = 0; index < candidateCount; index++) {
            if (gBtl->boss1B0FormPickCounts[candidates[index]->charId] <= lowest) {
                pool[poolCount] = candidates[index];
                poolCount++;
            }
        }
        if (poolCount != 0) {
            chosen = pool[datCalcRand(poolCount)];
            if (gBtl->boss1B0FormPickCounts[chosen->charId] == 0) {
                action->flags &= ~0x40;
                datClearCharIdBit(action->unit->charId);
            }
            gBtl->bossStateValue = chosen->charId;
            gBtl->boss1B0FormPickCounts[chosen->charId]++;
            switch (chosen->charId) {
            case PC_HERO:
                gBtl->boss1B0PersonaId = 0xe1;
                action->unit->datUnit->id2 = 0x129;
                break;
            case PC_YUKARI:
                gBtl->boss1B0PersonaId = 0xe0;
                action->unit->datUnit->id2 = 0x12a;
                break;
            case PC_MITSURU:
                gBtl->boss1B0PersonaId = 0xe2;
                action->unit->datUnit->id2 = 0x12b;
                break;
            case PC_JUNPEI:
                gBtl->boss1B0PersonaId = 0xe3;
                action->unit->datUnit->id2 = 0x12c;
                break;
            case PC_AKIHIKO:
                gBtl->boss1B0PersonaId = 0xe4;
                action->unit->datUnit->id2 = 0x12d;
                break;
            case PC_KEN:
                gBtl->boss1B0PersonaId = 0xe5;
                action->unit->datUnit->id2 = 0x12e;
                break;
            case PC_SHINJIRO_OR_METIS:
                gBtl->boss1B0PersonaId = 0xe7;
                action->unit->datUnit->id2 = action->unit->charId;
                break;
            case PC_KOROMARU:
                gBtl->boss1B0PersonaId = 0xe6;
                action->unit->datUnit->id2 = 0x12f;
                break;
            }
        }
    }
}
#pragma pop

/* W212: template 002f3320's packet-local structure is already present. Recasting the unit search as retail's explicit do/while held nd444 but shrank 968 to 960 (window 976), so it was reverted; residual first differs at offset 28 as cyclic saved-register coloring, then at offset 292 in the search dispatch. */
/* W367 stacked probe: opt_loop_invariants + opt_lifetimes nd 444 -> 432; singles 433/443; object 968/976. */
// FUN_002f5320
u32 btlBoss1B0GetPersonaId(void)

{
  return gBtl->boss1B0PersonaId;
}

/* Boss hook of btlBossOnActionCreate (Akihiko, Ken / Junpei, Koromaru / Yukari, Mitsuru): sets the boss unit's flags
 * (and, per encounter, its persona or turn-order entry) when its action is created. */
// FUN_002F5330
void btlBossOnActionCreate1B1To1B3(BtlAction* action)
{
  BtlUnit* unit;
  u16 flags;
  u16 kind;

  flags = action->activeFlags;
  if (((flags & 1) != 0) &&
     ((unit = action->unit)->genus == UNIT_GENUS_EC)) {
    kind = unit->charId;
    switch(kind) {
    case CHAR_AKIHIKO:
    case CHAR_KEN:
    case CHAR_JUNPEI:
    case CHAR_KOROMARU:
    case CHAR_YUKARI:
    case CHAR_MITSURU:
      action->activeFlags = flags | 0x10;
      unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
      unit->flags3 |= BTLUNIT_FLAG3_UNK40;
      unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
      unit->datUnit->flags = unit->datUnit->flags | UNIT_FLAG_FORCE_ENDURE_RESULT;
    }
    kind = unit->charId;
    switch(kind) {
    case CHAR_AKIHIKO:
      btlUnitInitPersona(unit,PERSONA_CAESAR);
      break;
    case CHAR_JUNPEI:
      btlUnitInitPersona(unit,PERSONA_TRISMEGISTUS);
      break;
    case CHAR_YUKARI:
      btlUnitInitPersona(unit,PERSONA_ISIS);
      break;
    case CHAR_KEN:
      btlUnitInitPersona(unit,PERSONA_KALA_NEMI);
      break;
    case CHAR_KOROMARU:
      btlUnitInitPersona(unit,PERSONA_CERBERUS);
      break;
    case CHAR_MITSURU:
      btlUnitInitPersona(unit,PERSONA_ARTEMISIA);
    }
  }
  return;
}

/* Boss hook of btlBossPlaceUnits (Akihiko, Ken / Junpei, Koromaru / Yukari, Mitsuru): puts the party and enemy units
 * at their start positions. */
// FUN_002f5490
void btlBossPlaceUnits1B1To1B3(void)
{
  BtlUnit* unit;
  RwV3d position;

  position.y = 0.0f;
  for (unit = gBtl->unitLists[UNIT_GENUS_PC].head;
       unit != NULL; unit = unit->next) {
    if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_JUNPEI_KOROMARU) {
      switch (unit->charId) {
      case PC_HERO:
        position.x = 150.0f;
        position.z = 300.0f;
        unit->formationSlot = 1;
        break;
      case PC_SHINJIRO_OR_METIS:
        position.x = -150.0f;
        position.z = 300.0f;
        unit->formationSlot = 0;
        break;
      }
    }
    else {
      switch (unit->charId) {
      case PC_HERO:
        position.x = -150.0f;
        position.z = 300.0f;
        unit->formationSlot = 0;
        break;
      case PC_SHINJIRO_OR_METIS:
        position.x = 150.0f;
        position.z = 300.0f;
        unit->formationSlot = 1;
        break;
      }
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_AKIHIKO:
    case CHAR_KOROMARU:
    case CHAR_YUKARI:
      position.x = -150.0f;
      position.z = -300.0f;
      break;
    case CHAR_KEN:
    case CHAR_JUNPEI:
    case CHAR_MITSURU:
      position.x = 150.0f;
      position.z = -300.0f;
      break;
    }
    btlTargetPositionToCell(&unit->cellX,&unit->cellZ,&position);
    btlUnitSetPos(unit, &position);
  }
}

/* Init of the boss voice scene of the SEES party members (Akihiko, Ken, Junpei, Koromaru, Yukari, Mitsuru): queue the dead animation, the
 * formation reset, the position / rotation / colour reset (transform) packet, the camera state and the self formation effect for the
 * acting boss; the update then waits for that action's packets before resolving the defeat. No voice ADX is queued directly; any audio
 * comes from the scripts and effects. */
// FUN_002f5660
void btlBossVoiceScene1B1To1B3Init(BtlAction* action)
{
  BtlUnit* unit;
  void* object;
  BtlPacket* parent;
  BtlPacket* packet;
  u32 state;

  gBtl->flags &= ~0x02000000;
  gBtl->flags |= BTL_FLAG_80000;
  unit = action->unit;
  switch (unit->charId) {
  case CHAR_AKIHIKO:
  case CHAR_JUNPEI:
  case CHAR_YUKARI:
    state = 2;
    break;
  case CHAR_KEN:
  case CHAR_KOROMARU:
  case CHAR_MITSURU:
    state = 3;
    break;
  }
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(state));
  parent = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  parent->actionUID = action->uid;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(unit, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  btlFormationReleaseState(object);
}

// FUN_002f5870
u32 btlBossVoiceScene1B1To1B3Update(BtlAction* action)
{
    BtlPacket* packet;

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        btlTargetKillOrEndureUnit(action, 0);
        btlOrderRemoveActionAll(action);
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        return 0;
    }

    return 1;
}

/* Boss hook of btlBossOnActionCreate (Erebus, 0F2): sets the boss unit's flags (and, per encounter, its persona or
 * turn-order entry) when its action is created. */
// FUN_002f5980
void btlBossOnActionCreate1B4(BtlAction* action)
{
    BtlUnit* unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC) {
            switch (unit->charId) {
            case CHAR_EREBUS:
                unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                unit->flags3 |= BTLUNIT_FLAG3_NOROT;
                break;
            case CHAR_0F2:
                unit->datUnit->flags |= UNIT_FLAG_FORCE_ENDURE_RESULT;
                unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                unit->flags3 &= ~BTLUNIT_FLAG3_IN_BATTLE;
                action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
                unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                unit->flags3 |= BTLUNIT_FLAG3_NOROT;
                btlOrderRemoveActionAll(action);
                gBtl->bossSlots[3].value = 0;
                break;
            }
        }
    }
    return;
}

/* Places the units for encounter 0x1b4 (Erebus): the hero at (150, 500) in slot 2, the other party members on the
 * positions of a three-entry table. */
// FUN_002f5a70
void btlBossPlaceUnits1B4(void)

{
  BtlUnit* unit1;
  BtlUnit* unit2;
  int value7;
  VoiceXZ* xz;
  VoiceXZ value3[3] = {{-4.5e+02f, 4e+02f}, {-1.5e+02f, 5e+02f}, {4.5e+02f, 4e+02f}};
  RwV3d scratch;
  s16 value2[3] = {0, 1, 3};

  value7 = 0;
  scratch.y = 0.0f;
  for (unit1 = gBtl->unitLists[UNIT_GENUS_PC].head; unit1 != 0; unit1 = unit1->next) {
    if (unit1->charId == 1) {
      scratch.x = 150.0f;
      scratch.z = 500.0f;
      unit1->formationSlot = 2;
    }
    else {
      xz = &value3[(short)value7];
      scratch.x = xz->x;
      scratch.z = xz->z;
      unit1->formationSlot = (char)value2[(short)value7];
      value7 = (short)((int)value7 + 1);
    }
    btlTargetPositionToCell(&unit1->cellX,&unit1->cellZ,&scratch);
    btlUnitSetPos(unit1,&scratch);
  }
  for (unit2 = gBtl->unitLists[UNIT_GENUS_EC].head; unit2 != 0; unit2 = unit2->next) {
    scratch.x = 0.0f;
    scratch.z = -500.0f;
    btlTargetPositionToCell(&unit2->cellX,&unit2->cellZ,&scratch);
    btlUnitSetPos(unit2,&scratch);
  }
  return;
}

// Measured 002f5bf0: opt_loop_invariants on gives normalized_diff 0; off gives 209 (object 400B/window 400B).
#pragma opt_loop_invariants on
/* Boss hook of btlBossOnHitResult (Erebus, 0F2): adjusts the result of an attack on the boss. */
// FUN_002F5BF0
void btlBossOnHitResult1B4(BtlAction* action,BtlAction* action2,BtlTargetResult* result)
{
  u32 start;
  BtlUnit* unit;
  s32 hpDelta;
  BtlUnit* sourceUnit;
  DatUnit *datUnit;
  s32 busy;
  BtlAction* actor;

  start = false;
  sourceUnit = action->unit;
  if ((sourceUnit->genus == UNIT_GENUS_EC) && (sourceUnit->charId == CHAR_EREBUS)) {
    if ((result->flags & BTL_RESULT_FLAG_PRIMAL_DARKNESS) != 0) {
      actor = action;
      start = true;
    }
    if ((result->flags & BTL_RESULT_FLAG_DARK_EMBRACE) != 0) {
      gBtl->bossSlots[1].value = 1;
      for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != 0; unit = unit->next) {
        if (unit->charId == CHAR_0F2) {
          gBtl->bossSlots[3].value = 1;
          gBtl->erebusFadeDelay = 0;
          gBtl->erebusFadeDuration = 10;
          gBtl->erebusFadeElapsed = 0;
        }
      }
      datUnit = action->unit->datUnit;
      datUnit->flags = datUnit->flags | UNIT_FLAG_FORCE_ENDURE_RESULT;
    }
  }
  else {
    sourceUnit = action2->unit;
    if ((sourceUnit->genus == UNIT_GENUS_EC) && (sourceUnit->charId == CHAR_EREBUS)) {
      hpDelta = result->hpDelta;
      if (hpDelta < 0) {
        if (gBtl->bossSlots[1].state == 1) {
          if (gBtl->bossSlots[2].state > -hpDelta) {
            gBtl->bossSlots[2].state = gBtl->bossSlots[2].state + hpDelta;
          }
          else {
            gBtl->bossSlots[2].state = 0;
            actor = action2;
            start = true;
          }
        }
      }
    }
  }
  if ((start) && ((busy = btlVoiceHasQueuedScene()) == 0)) {
    btlVoiceQueueScene(btlBossVoiceScene1B4Init, btlBossVoiceScene1B4Update, actor);
  }
  return;
}
/* measured: retail hoists the 0xf2 compare constant above the unit scan (loop-invariant motion on). */
#pragma opt_loop_invariants on


/* Per-frame update of Erebus (0xf1) while its model updates: for the first 0xf2 unit it counts down gBtl->erebusFadeDelay, then fades that
 * unit's model alpha in (when bossSlots[3] is set) or out over erebusFadeDuration frames (erebusFadeElapsed is the progress). The 0xf2
 * model is shown with that colour while the fade is active and Erebus's own model is requested shown with a nonzero draw alpha, and
 * hidden otherwise. */
// FUN_002f5d80
void btlBossUpdateUnit1B4(BtlUnit* unit)
{
    BtlUnit* target;
    RwRGBA* drawColor;
    u32 waiting;
    u32 active;
    PackedRgba color;

    if (unit->genus == UNIT_GENUS_EC && unit->charId == CHAR_EREBUS && (unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0) {
        for (target = gBtl->unitLists[UNIT_GENUS_EC].head; target != NULL; target = target->next) {
            if (target->charId != CHAR_0F2) {
                continue;
            }
            if (gBtl->erebusFadeDelay > 0) {
                waiting = 1;
                gBtl->erebusFadeDelay--;
            } else {
                waiting = 0;
            }
            color.rgba.r = 0xff;
            color.rgba.g = 0xff;
            color.rgba.b = 0xff;
            color.rgba.a = 0xff;
            if (gBtl->bossSlots[3].state != 0) {
                if (waiting != 0) {
                    active = 0;
                } else {
                    if (gBtl->erebusFadeElapsed < gBtl->erebusFadeDuration) {
                        color.rgba.a = (u8)(255.0f * gBtl->erebusFadeElapsed / gBtl->erebusFadeDuration);
                        gBtl->erebusFadeElapsed++;
                    }
                    active = 1;
                }
            } else if (waiting != 0) {
                active = 1;
            } else if (gBtl->erebusFadeElapsed < gBtl->erebusFadeDuration) {
                color.rgba.a = 0xff - (u8)(255.0f * gBtl->erebusFadeElapsed / gBtl->erebusFadeDuration);
                gBtl->erebusFadeElapsed++;
                active = 1;
            } else {
                active = 0;
            }
            drawColor = btlUnitGetDrawColor(unit);
            if (active == 1 && btlUnitIsModelShowRequested(unit) != 0 && drawColor->a > 0) {
                btlUnitSetColor(target, color.rgba);
                btlUnitShowModel(target);
                return;
            }
            btlUnitHideModel(target);
            return;
        }
    }
}
#pragma opt_lifetimes reset

#pragma opt_loop_invariants on
/* Boss hook of btlBossRunEnemyDeadHook (Erebus, 0F2): runs the encounter's defeat scene when the boss enemy dies. */
// FUN_002f6120
void btlBossEnemyDead1B4(void)
{
  BtlUnit* target;
  void* object;
  BtlPacket* parent;
  BtlUnit* unit;
  BtlPacket* packet;

  gBtl->flags &= ~0x02000000;
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(4));
  target = NULL;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head;
       unit != NULL; unit = unit->next) {
    switch (unit->charId) {
    case CHAR_EREBUS:
      target = unit;
      break;
    }
  }
  packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "E1B4_99.ADX");
  btlPacketRegister(packet, 1);
  parent = btlUnitCreateAnimPacket(target, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2);
  parent->preUpdateDelay = 3;
  btlPacketRegister(parent, 1);
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlUnitCreatePosRotColPacket(target, NULL, &gBtlQuatIdentity, NULL);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->waitType = 4;
  packet->parentUID = parent->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, target, target, 0, 0x200);
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  packet = btlEffectCreateFadeOutPacket(&gBtlWhite, 0x18);
  packet->preUpdateDelay = 200;
  btlPacketRegister(packet, 1);
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off

/* Boss OWN camera: use the fixed Erebus camera poses (random order), 0 for other units. */
// FUN_002F6330
u32 btlBossCameraTryOwnFramesErebus(BtlCamera *camera)
{
  struct {
    BtlCameraKeyFrame first;
    BtlCameraKeyFrame second;
  } work;
  BtlUnit *unit;

  unit = camera->action->unit;
  if (unit->genus != UNIT_GENUS_EC) {
    return 0;
  }
  if (unit->charId != CHAR_EREBUS) {
    return 0;
  }
  if ((effMiscRand(0) & 1) != 0) {
    btlCameraLookAtQuat(&work.first.rot, &sBtlErebusOwnCamA,
                 &sBtlErebusOwnCamAimA, &gBtlAxisY);
    work.first.pos = sBtlErebusOwnCamA;
    btlCameraLookAtQuat(&work.second.rot, &sBtlErebusOwnCamB,
                 &sBtlErebusOwnCamAimB, &gBtlAxisY);
    work.second.pos = sBtlErebusOwnCamB;
  } else {
    btlCameraLookAtQuat(&work.second.rot, &sBtlErebusOwnCamA,
                 &sBtlErebusOwnCamAimA, &gBtlAxisY);
    work.second.pos = sBtlErebusOwnCamA;
    btlCameraLookAtQuat(&work.first.rot, &sBtlErebusOwnCamB,
                 &sBtlErebusOwnCamAimB, &gBtlAxisY);
    work.first.pos = sBtlErebusOwnCamB;
  }
  btlMainCurveSetPoses(&camera->curve, &work.first,
                &work.second, 1);
  btlCameraSetCurveDuration(camera, 5.0f);
  btlCameraSetupActionGeometry(camera->action, NULL, NULL,
                0.0f, BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS);
  gBtl->bossCameraOwnGeometryApplied = 1;
  return 1;
}

/* Boss SKILL_RECITE_E camera: key frames for Erebus's special skills. */
// FUN_002F6510
u32 btlBossCameraTryReciteFramesErebus(BtlCamera *camera)
{
  struct {
    BtlCameraKeyFrame first;
    BtlCameraKeyFrame second;
  } work;
  s32 reciteSkillId = gBtl->erebusReciteSkillId;
  float distance;
  u32 result;
  u32 special;

  switch (reciteSkillId) {
  case SKILL_PRIMAL_DARKNESS:
  case SKILL_PRIMAL_DARKNESS_127:
  case SKILL_PRIMAL_DARKNESS_128:
    btlCameraLookAtQuat(&work.first.rot, &sBtlVoiceBossCamStart,
                 &sBtlVoiceBossCamStartAt, &gBtlAxisY);
    work.first.pos = sBtlVoiceBossCamStart;
    btlCameraLookAtQuat(&work.second.rot, &sBtlVoiceBossCamEnd,
                 &sBtlVoiceBossCamEndAt, &gBtlAxisY);
    work.second.pos = sBtlVoiceBossCamEnd;
    distance = 2.0f;
    special = 1;
    result = special;
    break;
  case SKILL_DARK_EMBRACE:
    btlCameraLookAtQuat(&work.first.rot, &sBtlVoiceBoss126CamStart,
                 &sBtlVoiceBoss126CamStartAt, &gBtlAxisY);
    work.first.pos = sBtlVoiceBoss126CamStart;
    btlCameraLookAtQuat(&work.second.rot, &sBtlVoiceBoss126CamEnd,
                 &sBtlVoiceBoss126CamEndAt, &gBtlAxisY);
    work.second.pos = sBtlVoiceBoss126CamEnd;
    distance = 2.0f;
    special = 1;
    result = special;
    break;
  default:
    {
      u16 index;
      const RwV3d* position;

      if (btlSkillIsPhysical((s16)camera->action->target.specificId) == 1 &&
          btlBoss1B4GetSpecialState() == 0) {
        index = 0;
      } else {
        index = 1;
      }
      position = &sBtlErebusReciteStartByMode[index];
      btlCameraLookAtQuat(&work.first.rot, position,
                   &sBtlErebusReciteStartAtByMode[index], &gBtlAxisY);
      work.first.pos = *position;
      position = &sBtlErebusReciteEndByMode[index];
      btlCameraLookAtQuat(&work.second.rot, position,
                   &sBtlErebusReciteEndAtByMode[index], &gBtlAxisY);
      work.second.pos = *position;
    }
    distance = 3.0f;
    special = 0;
    result = 1;
    break;
  }

  if (result) {
    btlMainCurveSetPoses(&gBtl->camera.curve,
                 &work.first, &work.second, 1);
    btlCameraSetCurveDuration(&gBtl->camera, distance);
    if (special) {
      btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
    } else {
      btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
    }
  }
  gBtl->unk_b5cw = 0xffffffff;
  return result;
}

#pragma opt_loop_invariants on
/* Init of the boss voice scene of Erebus: queue the scene packets (voice ADX, formation record, camera) for the
 * acting boss. */
// FUN_002f6840
void btlBossVoiceScene1B4Init(BtlAction* action)
{
  BtlUnit* unit;
  BtlUnit* iter;
  void* object;
  BtlPacket* packet;
  void* stream;
  s32 mode;
  s32 result;

  gBtl->flags &= ~0x02000000;
  gBtl->flags |= BTL_FLAG_80000;
  unit = action->unit;
  if (gBtl->bossSlots[2].state > 0) {
    mode = 2;
  } else {
    mode = 3;
  }
  object = btlFormationAllocState(0);
  btlFormationCopyRecord(object, btlBossGetPakFile(mode));
  packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC, BTLFORMATION_RESET_LOW_12);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 1);
  packet = btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_NOP);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, 0);
  packet = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  packet = btlFormationCreatePacket(object, unit, unit, 1, 0x200);
  packet->actionUID = action->uid;
  btlPacketRegister(packet, BTLPACKET_TYPE_3D);
  if (mode == 3) {
    for (iter = gBtl->unitLists[UNIT_GENUS_EC].head;
         iter != NULL; iter = iter->next) {
      if (iter->charId == CHAR_0F2) {
        gBtl->bossSlots[3].value = 0;
        gBtl->erebusFadeDelay = 0x1e;
        gBtl->erebusFadeDuration = 4;
        gBtl->erebusFadeElapsed = 0;
      }
    }
    stream = btlBossGetFirstPakFile();
    packet = btlSoundCreateStreamCuePacket(3, stream, 4);
    packet->preUpdateDelay = 0x1e;
    btlPacketRegister(packet, 1);
    result = datIsFlagSet(FLG_EREBUS_VOICE_SCENE_SEEN);
    if (result == 0) {
      datSetFlagOn(FLG_EREBUS_VOICE_SCENE_SEEN);
      packet = btlTargetCreateEmptyPacket();
      packet->preUpdateDelay = 0;
      btlPacketRegister(packet, 1);
      packet = btlSoundCreateDirectRecordPacket(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_EREBUS_ATTACK_STOPPED);
      packet->preUpdateDelay = 0;
      btlPacketRegister(packet, 1);
    }
  }
  btlFormationReleaseState(object);
}
#pragma opt_loop_invariants off


/* Update of the boss voice scene of Erebus: wait for the scene packets, then end the scene. */
// FUN_002f6ab0
u32 btlBossVoiceScene1B4Update(BtlAction* action)
{
    BtlPacket* packet;
    u32 result;

    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        gBtl->bossSlots[1].value = 0;
        action->unit->datUnit->flags &= ~0x40;
        gBtl->flags &= ~BTL_FLAG_80000;
        gBtl->flags |= BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED;

        packet = btlMainCreateFieldLightBlendPacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateFadePacket(0x10, BTL_LIGHT_FADE_SKIP_SHADOW);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlMainCreateColorFadePacket(0x10);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        result = 0;
    }
    else
    {
        result = 1;
    }
    return result;
}

// FUN_002f6bc0
u32 btlBossUpdateErebusFadeResetPacket(void* workData)
{
    gBtl->bossSlots[3].value = 0;
    gBtl->erebusFadeDelay = 0x28;
    gBtl->erebusFadeDuration = 0;
    gBtl->erebusFadeElapsed = 0;
    return 1;
}

// FUN_002f6bf0
void btlBoss1B4SetSpecialState(u32 value)

{
  if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_EREBUS) {
    gBtl->bossSlots[1].value = 0;
    gBtl->bossSlots[2].value = value;
  }
  return;
}

// FUN_002f6c20
u32 btlBoss1B4GetSpecialState(void)

{
  u32 state;
  
  if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_EREBUS) {
    state = gBtl->bossSlots[1].value;
  }
  else {
    state = 0;
  }
  return state;
}

/* Map a boss character id to its index in the boss animation-record table (gBtlBossAnimRecords: BtlBossAnimRecord), -1 when
 * the character has none. */
// FUN_002f6c50
s32 btlBossGetAnimRecordIndex(u16 charId)
{
    s32 animation;

    switch (charId)
    {
    case CHAR_PRIESTESS: animation = 0; break;
    case CHAR_EMPRESS: animation = 1; break;
    case CHAR_EMPEROR: animation = 2; break;
    case CHAR_HIEROPHANT: animation = 3; break;
    case CHAR_LOVERS: animation = 4; break;
    case CHAR_CHARIOT: animation = 5; break;
    case CHAR_JUSTICE: animation = 6; break;
    case CHAR_HERMIT: animation = 8; break;
    case CHAR_CHIDORI: animation = 0xe; break;
    case CHAR_FORTUNE: animation = 9; break;
    case CHAR_STRENGTH: animation = 0xa; break;
    case CHAR_TAKAYA: animation = 0xb; break;
    case CHAR_JIN: animation = 0xc; break;
    case CHAR_HANGED_MAN: animation = 0xd; break;
    case CHAR_JIN_10F: animation = 0xf; break;
    case CHAR_TAKAYA_110: animation = 0x10; break;
    case CHAR_NYX: animation = 0x12; break;
    case 0x115: animation = 7; break;
    case CHAR_NYX_AVATAR:
    case CHAR_NYX_AVATAR_11A:
    case CHAR_NYX_AVATAR_11B:
    case CHAR_NYX_AVATAR_11C:
    case CHAR_NYX_AVATAR_11D:
    case CHAR_NYX_AVATAR_11E:
    case CHAR_NYX_AVATAR_11F:
    case CHAR_NYX_AVATAR_120:
    case CHAR_NYX_AVATAR_121:
    case CHAR_NYX_AVATAR_122:
    case CHAR_NYX_AVATAR_123:
    case CHAR_NYX_AVATAR_124:
    case CHAR_NYX_AVATAR_125:
    case CHAR_NYX_AVATAR_128:
        animation = 0x11;
        break;
    case CHAR_ELIZABETH: animation = 0x13; break;
    case CHAR_STATUE:
    case CHAR_STATUE_117:
    case CHAR_STATUE_118:
        animation = 0x14;
        break;
    case CHAR_DEVIOUS_MAYA_119:
    case CHAR_DEVIOUS_MAYA_127:
        animation = 0x15;
        break;
    case CHAR_METIS: animation = 0x16; break;
    case 0xea: animation = 0x17; break;
    case CHAR_AKIHIKO: animation = 0x18; break;
    case CHAR_KEN: animation = 0x19; break;
    case CHAR_JUNPEI: animation = 0x1a; break;
    case CHAR_KOROMARU: animation = 0x1b; break;
    case CHAR_YUKARI: animation = 0x1c; break;
    case CHAR_MITSURU: animation = 0x1d; break;
    case CHAR_EREBUS: animation = 0x1e; break;
    default: animation = -1; break;
    }
    return animation;
}

/* Initialise the boss encounter state: per-encounter battle flags and script data, and the indices of its
 * AI_EVENT_xxx script procedures. */
// FUN_002f6e00
void btlBossInitEncounter(void)

{
  u16 value2;
  u32 value3;
  char value [64];
  
  memset(&gBtl->bossPakCdvd,0,0x74);
  gBtl->bossCameraSet = 0;
  value2 = gBtl->startInfo.enmUnits->encountId;

  switch (value2)
  {
  case BTLENCOUNT_COWARDLY_MAYA:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_FORCE_SKILL_CAMERA_PATH;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = gBtlBossScripts;
    gBtl->bossCameraSet = 1;
    break;
  case BTLENCOUNT_PRIESTESS:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[1];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_EMPRESS_EMPEROR:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[2];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_HIEROPHANT:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[3];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_LOVERS:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[4];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_CHARIOT_JUSTICE:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[5];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_HERMIT:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[6];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_FORTUNE_STRENGTH:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[7];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_TAKAYA_JIN:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[8];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_HANGED_MAN:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[9];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_CHIDORI:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[10];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_JIN:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[11];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_TAKAYA:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[12];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_NYX_AVATAR:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[13];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_NYX:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_NO_ONE_MORE_POPUP;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_SHOW_RESULT;
    gBtl->bossScriptData = &gBtlBossScripts[14];
    gBtl->bossCameraSet = 2;
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_ELIZABETH:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[15];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_METIS:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[16];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_UNKNOWN_1B0:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z;
    gBtl->bossScriptData = &gBtlBossScripts[17];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_AKIHIKO_KEN:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[18];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_JUNPEI_KOROMARU:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[19];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_YUKARI_MITSURU:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->bossScriptData = &gBtlBossScripts[20];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  case BTLENCOUNT_EREBUS:
    gBtl->flags = gBtl->flags & ~BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_COMBO_ATTACKS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_START;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS;
    gBtl->scriptFlags = gBtl->scriptFlags | BTL_SCRIPT_FLAG_BOSS_CAMERAS;
    gBtl->flags = gBtl->flags & ~(u32)BTL_FLAG_SHOW_RESULT;
    gBtl->bossScriptData = &gBtlBossScripts[21];
    gBtl->flags = gBtl->flags | BTL_FLAG_BOSS_BATTLE;
    break;
  }

  sprintf(value,"AI_EVENT_%03X_BTLSTART",gBtl->startInfo.enmUnits->encountId);
  value3 = scrFindPrcdIdxByName(gBtlEcAiScript, value);
  gBtl->bossEventProcedure[0] = value3;
  sprintf(value,"AI_EVENT_%03X_ACTSTART",gBtl->startInfo.enmUnits->encountId);
  value3 = scrFindPrcdIdxByName(gBtlEcAiScript, value);
  gBtl->bossEventProcedure[1] = value3;
  sprintf(value,"AI_EVENT_%03X_ACTEND",gBtl->startInfo.enmUnits->encountId);
  value3 = scrFindPrcdIdxByName(gBtlEcAiScript, value);
  gBtl->bossEventProcedure[2] = value3;
  gBtl->bossEventTask = 0;
  return;
}

#pragma opt_loop_invariants reset
#pragma opt_loop_invariants reset

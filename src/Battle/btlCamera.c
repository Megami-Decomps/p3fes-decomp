#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "Yajima/y_misc_callees.h"
#include "include_asm.h"
#include "Battle/btlCamera.h"
#include "Battle/btlMain.h"
#include "Battle/battle.h"
#include "Battle/btlUnit.h"
#include "Battle/btlBoss.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Data/datUnit.h"
#include "Graphics/primitive.h"
#include "Battle/btlAction.h"
#include "Battle/btlFormation.h"
#include "libm.h"
#include "Battle/btlCameraTwinTypes.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/btlTargetGeometry.h"
#include "Graphics/Effect/effMisc.h"
#include "Main/g_data.h"
#include "Battle/btlBossElizabeth.h"
#include "Graphics/Model/mdlEffect.h"
#include "Battle/btlEffect.h"
#include "temporary.h"
#include "Battle/btlTarget.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "pcId.h"
#include "GameIds/skillIds.h"
/* Small-data float constants of retail's battle camera code. Retail keeps the same value in several gp slots (copies A, B, C, in address
 * order: the functions that share a copy are not contiguous, docs/tu_split.md section 11), so each copy is its own object. The sine series
 * coefficients are those of the sin(x) polynomial the slerp functions evaluate (c9 = 2.7557314e-06, c13 = 1.589691e-10). */
extern f32 sBtlCameraDegToRadA; /* 0x007CADD8, pi/180 read by btlCameraFrameAction */
extern f32 sBtlCameraDegToRadB; /* 0x007CADF4, pi/180 read by btlCameraAttackLongBuildFrames */
extern f32 sBtlCameraDegToRadC; /* 0x007CAE1C, pi/180 read by btlCameraBuildActorFacingFrames */
extern f32 sBtlCameraSinC13A; /* 0x007CADDC */
extern f32 sBtlCameraSinC13B; /* 0x007CAE04 */
extern f32 sBtlCameraSinC13C; /* 0x007CAE20 */
extern void btlUnitGetGridSphereCenter(BtlUnit* unit, RwV3d* out);
/* old-style split: datCalc.h declares u8 datCalcIsFusionSpell; the retail callers in this unit use the full result register (no andi), which the u8 prototype adds (btlCameraIsFusionSpell nd 0 -> 13) */

/* Recovered battle-misc support prelude */
u32 btlCameraHasSkillFramingException(BtlCamera* camera);
u32 btlCameraAllowsSkillSideView(BtlCamera* camera);
u32 btlCameraPrefersSkillSideView(BtlCamera* camera);
u32 btlCameraActionIsItem(BtlCamera* camera);
u32 btlCameraIsFusionSpell(BtlCamera* camera);
u32 btlCameraClampOffsetToLimit(BtlCameraKeyFrame *offset, RwV3d *destination);
s32 btlCameraUnitAnimFinished(BtlCamera* camera, BtlUnit* unitPtr);
extern s16 btlUnitGetCurrentAnimId(BtlUnit* unit);
extern s16 btlUnitGetAnimFrame(BtlUnit* unit);
u32 btlCameraCommandHasFlag4000(BtlCamera* camera);
u32 btlCameraAnyTargetIsDead(BtlCamera* camera);
/* Target-local ABI aliases for btlCameraInitStateWin. */
void btlCameraClearUnitFadeFlags(void);
void btlCameraBuildLookAtFrame(RwMatrix* frame, RwV3d* eye, RwV3d* target, const RwV3d* up);
extern u8 gBtlAttackDownCameraScriptShinjiroMetisDefault[];
void btlCameraClearUnitFadeFlags(void);
void btlCameraBuildLookAtFrame(RwMatrix* frame, RwV3d* eye, RwV3d* target, const RwV3d* up);
/* b6070 exact call signatures */

extern void btlCameraAdvanceKeyframes(BtlCamera* curve, f32 step);
typedef struct F32Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} F32Vec4;
extern u32 FUN_0048dab0(int count, int type, void* points);
extern void btlMainBlendCameraKeyFrames(f32* out, f32* start, f32* end, f32 t);



extern void btlCameraInitStateOwn(BtlCamera* camera);
extern void btlCameraUpdateStateOwn(BtlCamera* camera);
extern void btlCameraInitStateSkillReciteP(BtlCamera* camera);
extern void btlCameraUpdateStateSkillReciteP(BtlCamera* camera);
extern void btlCameraInitStateSkillReciteE(BtlCamera* camera);
extern void btlCameraUpdateStateSkillReciteE(BtlCamera* camera);
extern void btlCameraInitStateMoveTarget(BtlCamera* camera);
extern void btlCameraUpdateStateMoveTarget(void);
extern void btlCameraInitStateMoveTargetA(BtlCamera* camera);
extern void btlCameraUpdateStateMoveTargetA(void);
extern void btlCameraInitStateMoveHome(BtlCamera* camera);
extern void btlCameraUpdateStateMoveHome(void);
void btlCameraInitStateSkillExecPc(BtlCamera* camera);
extern void btlCameraUpdateStateSkillExecPc(BtlCamera* camera);
extern void btlCameraInitStateSkillExecEc(BtlCamera* camera);
void btlCameraUpdateStateSkillExecEc(BtlCamera* camera);
extern void btlCameraInitStateSkillExecOne(BtlCamera* camera);
extern void btlCameraUpdateStateSkillExecOne(void);
extern void btlCameraInitStateSkillExecRec(BtlCamera* camera);
extern void btlCameraUpdateStateSkillExecRec(void);
extern void btlCameraInitStateSkillExecPs(BtlCamera* camera);
extern void btlCameraUpdateStateSkillExecPs(void);
extern void btlCameraInitStateCommand(BtlCamera* camera);
extern void btlCameraUpdateStateCommand(void);
extern void btlCameraInitStatePersona(BtlCamera* camera);
extern void btlCameraUpdateStatePersona(void);
extern void btlCameraInitStateOverlimit(BtlCamera* camera);
extern void btlCameraUpdateStateOverlimit(void);
void btlCameraInitStateTarget(BtlCamera* camera);
void btlCameraUpdateStateTarget(BtlCamera* camera);
extern void btlCameraInitStateAttackLong(BtlCamera* camera);
extern void btlCameraUpdateStateAttackLong(void);
void btlCameraInitStateAttackComb(int cameraAddress);
extern void btlCameraUpdateStateAttackComb(BtlCamera* camera);
extern void btlCameraUpdateStateAttackDownP(BtlCamera* camera);
extern void btlCameraInitStateAttackSlip(BtlCamera* camera);
extern void btlCameraUpdateStateAttackSlip(void);
extern void btlCameraInitStateFree(BtlCamera* camera);
extern void btlCameraUpdateStateFree(void);
extern void btlCameraInitStateReset(BtlCamera* camera);
extern void btlCameraUpdateStateReset(void);
extern void btlCameraInitStateEncount(BtlCamera* camera);
extern void btlCameraInitStateWin(BtlCamera* camera);
extern void btlCameraInitStateCondition(BtlCamera* camera);
extern void btlCameraInitStateOrder(BtlCamera* camera);
extern void btlCameraInitStateReinforce(BtlCamera* camera);
void btlCameraUpdateStateReinforce(int cameraAddress);
extern void btlCameraInitStateAnalyze(BtlCamera* camera);
extern void btlCameraInitStateAssist(BtlCamera* camera);
extern void btlCameraUpdateStateAssist(int cameraAddress);
extern void btlCameraUpdateStateRoundup(int cameraAddress);
void btlCameraInitStateEscape(int cameraAddress);
extern void btlCameraInitStateEscapeMes(BtlCamera* camera);
extern void btlCameraInitStateChangeForm(void);
extern void btlCameraUpdateStateChangeForm(void* work);
void btlCameraInitStateNyxFeather(int cameraAddress);
void btlCameraUpdateStateNyxFeather(u8* cameraBytes);
extern void btlCameraInitStateEnemyAll(BtlCamera* camera);
void btlCameraResetWork(void* work);

static const BtlCameraStateEntry sCameraStateEntries[] =
{
    {NULL, NULL, 0, 0, NULL}, // BTLCAMERA_STATE_NULL
    {NULL, NULL, 1, 0, "NOP"}, // NOP
    {btlCameraInitStateEncount, NULL, 1, 1, "ENCOUNT"}, // ENCOUNT
    {btlCameraInitStateAnalyze, NULL, 1, 1, "ANALYZE"}, // ANALYZE
    {(void(*)(BtlCamera*))btlCameraInitStateAssist, (void(*)(BtlCamera*))btlCameraUpdateStateAssist, 1, 1, "ASSIST"}, // ASSIST
    {btlCameraInitStateReinforce, (void(*)(BtlCamera*))btlCameraUpdateStateReinforce, 1, 1, "REINFORCE"}, // REINFORCE
    {(void(*)(BtlCamera*))btlCameraInitStateRoundup, (void(*)(BtlCamera*))btlCameraUpdateStateRoundup, 1, 1, "ROUNDUP"}, // ROUNDUP
    {(void(*)(BtlCamera*))btlCameraInitStateEscape, NULL, 1, 1, "ESCAPE"}, // ESCAPE
    {btlCameraInitStateEscapeMes, NULL, 1, 1, "ESCAPE_MES"}, // ESCAPE_MES
    {btlCameraInitStateOwn, btlCameraUpdateStateOwn, 1, 1, "OWN"}, // OWN
    {btlCameraInitStateAttackShort, (void(*)(BtlCamera*))btlCameraUpdateStateAttackShort, 1, 1, "ATTACK_SHORT"}, // ATTACK_SHORT
    {(void(*)(BtlCamera*))btlCameraInitStateAttackLong, (void(*)(BtlCamera*))btlCameraUpdateStateAttackLong, 1, 1, "ATTACK_LONG"}, // ATTACK_LONG
    {(void(*)(BtlCamera*))btlCameraInitStateAttackDownP, (void(*)(BtlCamera*))btlCameraUpdateStateAttackDownP, 1, 1, "ATTACK_DOWN_P"}, // ATTACK_DOWN_P
    {btlCameraInitStateAttackDownE, (void(*)(BtlCamera*))btlCameraUpdateStateAttackDownE, 1, 1, "ATTACK_DOWN_E"}, // ATTACK_DOWN_E
    {btlCameraInitStateAttackSlip, (void(*)(BtlCamera*))btlCameraUpdateStateAttackSlip, 1, 1, "ATTACK_SLIP"}, // ATTACK_SLIP
    {(void(*)(BtlCamera*))btlCameraInitStateAttackComb, (void(*)(BtlCamera*))btlCameraUpdateStateAttackComb, 1, 1, "ATTACK_COMB"}, // ATTACK_COMB
    {btlCameraInitStateSkillReciteP, btlCameraUpdateStateSkillReciteP, 1, 1, "SKILL_RECITE_P"}, // SKILL_RECITE_P
    {btlCameraInitStateSkillReciteE, btlCameraUpdateStateSkillReciteE, 1, 1, "SKILL_RECITE_E"}, // SKILL_RECITE_E
    {btlCameraInitStateMoveTarget, (void(*)(BtlCamera*))btlCameraUpdateStateMoveTarget, 1, 1, "MOVE_TARGET"}, // MOVE_TARGET
    {btlCameraInitStateMoveTargetA, (void(*)(BtlCamera*))btlCameraUpdateStateMoveTargetA, 1, 1, "MOVE_TARGET_A"}, // MOVE_TARGET_A
    {btlCameraInitStateMoveHome, (void(*)(BtlCamera*))btlCameraUpdateStateMoveHome, 1, 1, "MOVE_HOME"}, // MOVE_HOME
    {btlCameraInitStateSkillExecPc, btlCameraUpdateStateSkillExecPc, 1, 1, "SKILL_EXEC_PC"}, // SKILL_EXEC_PC
    {btlCameraInitStateSkillExecEc, btlCameraUpdateStateSkillExecEc, 1, 1, "SKILL_EXEC_EC"}, // SKILL_EXEC_EC
    {btlCameraInitStateSkillExecOne, (void(*)(BtlCamera*))btlCameraUpdateStateSkillExecOne, 1, 0, "SKILL_EXEC_ONE"}, // SKILL_EXEC_ONE
    {btlCameraInitStateSkillExecRec, (void(*)(BtlCamera*))btlCameraUpdateStateSkillExecRec, 1, 0, "SKILL_EXEC_REC"}, // SKILL_EXEC_REC
    {btlCameraInitStateSkillExecPs, (void(*)(BtlCamera*))btlCameraUpdateStateSkillExecPs, 1, 1, "SKILL_EXEC_PS"}, // SKILL_EXEC_PS
    {btlCameraInitStatePersona, (void(*)(BtlCamera*))btlCameraUpdateStatePersona, 1, 1, "PERSONA"}, // PERSONA
    {btlCameraInitStateOverlimit, (void(*)(BtlCamera*))btlCameraUpdateStateOverlimit, 1, 1, "OVERLIMIT"}, // OVERLIMIT
    {btlCameraInitStateCommand, (void(*)(BtlCamera*))btlCameraUpdateStateCommand, 0, 1, "COMMAND"}, // COMMAND
    {btlCameraInitStateTarget, btlCameraUpdateStateTarget, 0, 1, "TARGET"}, // TARGET
    {(void(*)(BtlCamera*))btlCameraInitStateFree, (void(*)(BtlCamera*))btlCameraUpdateStateFree, 0, 1, "FREE"}, // FREE
    {btlCameraInitStateReset, (void(*)(BtlCamera*))btlCameraUpdateStateReset, 0, 1, "RESET"}, // RESET
    {btlCameraInitStateWin, NULL, 1, 0, "WIN"}, // WIN
    {btlCameraInitStateCondition, NULL, 1, 0, "CONDITION"}, // CONDITION
    {btlCameraInitStateOrder, NULL, 1, 1, "ORDER"}, // ORDER
    {(void(*)(BtlCamera*))btlCameraInitStateChangeForm, (void(*)(BtlCamera*))btlCameraUpdateStateChangeForm, 0, 1, "CHANGE FORM"}, // CHANGE FORM
    {(void(*)(BtlCamera*))btlCameraInitStateNyxFeather, (void(*)(BtlCamera*))btlCameraUpdateStateNyxFeather, 0, 1, "NYX FEATHER"}, // NYX FEATHER
    {btlCameraInitStateAll, NULL, 1, 0, "ALL"}, // ALL
    {btlCameraInitStateEnemyAll, NULL, 1, 0, "ENEMY_ALL"}, // ENEMY_ALL
    {btlCameraInitStateTargetOnly, NULL, 1, 0, "TARGET_ONLY"}, // TARGET_ONLY
};



extern BtlActorGeometry *btlBossGetAnimRecordBounds(BtlUnit *unit);


/* Per-frame camera curve update: advances the progress by the curve speed (smoothstep or ease modes by flags 2 / 4),
 * moves the key frames (btlCameraAdvanceKeyframes) and samples them into the camera pose. */
// FUN_002a31b0
void btlCameraUpdate(BtlCamera* camera)
{
    f32 step;
    f32 t;
    u16 flags;

    flags = *(u16*)camera;
    if ((flags & 2) != 0)
    {
        step = btlTargetSmoothStep(1.0f, &camera->curve.speed) - camera->curve.progress;
    }
    else if ((flags & 4) != 0)
    {
        t = camera->curve.easeT;
        if (t < 0.99999f)
        {
            t = t + 1.0f / camera->curve.speed;
            camera->curve.easeT = t;
            step = 0.0f + -1.0f + (-2.0f * t) * t + 4.0f * t;
            step = (step - 0.5f) * 2.0f;
            step -= camera->curve.progress;
        }
        else
        {
            step = 0.0f;
        }
    }
    else
    {
        step = 1.0f / camera->curve.speed;
    }
    camera->curve.progress += step;
    btlCameraAdvanceKeyframes(camera, step);
    btlCameraSampleKeyframes(&gBtl->camera.curve, &gBtl->camera.pose.pos, &gBtl->camera.pose.rot);
}

// Provisional name: runev2 forced boss runs (FORCED reachability only): called at the start of boss skill casts (camera state 0x15, sub-states 0 and 4) in 13 encounters, 2-11 calls each, all returning 0; the positive cases (poisoned actor, repelling target, Erebus single-target physical) did not occur
// FUN_002A32F0
u32 btlCameraHasSkillFramingException(BtlCamera* camera)
{
    BtlAction* action;
    action = camera->action;
    if (action == NULL)
        return 0;
    if (btlBossIsErebusSingleTargetSpecial(camera) != 0)
        return 1;
    if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_POISON) != 0)
        return 1;
    return btlActionAnyTargetRepelled(action) != 0;
}

// Provisional name: runev2 (bt1-fnight, bt1-visit): returned 1 at flip 5939 and 0 at 7078 in camera state 0x15 SKILLEXEC_PC (sub-states 4 / 2), so both results occur; the two record bits (BtlCharRecord.flags bit 1, BtlCommandRecord.flags 0x10) were not logged, so the 1 / 0 split is not tied to a flag
// FUN_002A3380
u32 btlCameraAllowsSkillSideView(BtlCamera* camera)
{
  BtlAction* action;
  BtlUnit* persona;
  u16 id;
  u16 n;
  action = camera->action;
  persona = action->unit->personaUnit;
  id = action->target.specificId;
  if (persona != NULL) {
    n = persona->charId;
    if ((gBtlCharRecords[n].flags & 1) != 0) {
      return 0;
    }
  }
  if ((gBtlCommandRecords[id].flags & BTL_COMMAND_FLAG_NO_CAMERA_SIDE_VIEW) != 0) {
    return 0;
  }
  return 1;
}


/* Camera gate: true in boss battles (flags 0x200000), otherwise whether the command record of the action's skill has
 * flag 0x20 and neither the persona character record flag 1 nor the command record flag 0x10 is set. */
// Provisional name: runev2 forced boss runs (FORCED reachability only): 3 calls in 2 boss fights (0x1a0 flip 3473, 0x1a4 flips 2647 / 3797) all returned 1, in camera state 0x15 SKILLEXEC_PC sub-state 2; the command-record flags 0x20 / 0x10 behind the answer were not read and no 0 was seen
// FUN_002A3420
u32 btlCameraPrefersSkillSideView(BtlCamera* camera)
{
  BtlAction* action;
  BtlUnit* persona;
  u16 id;
  u32 flag;
  if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) {
    return 1;
  }
  action = camera->action;
  id = action->target.specificId;
  persona = action->unit->personaUnit;
  if ((persona != NULL) && ((gBtlCharRecords[persona->charId].flags & 1) != 0)) {
    flag = 0;
  }
  else if ((gBtlCommandRecords[id].flags & BTL_COMMAND_FLAG_NO_CAMERA_SIDE_VIEW) != 0) {
    flag = 0;
  }
  else {
    flag = 1;
  }
  if (flag != 0) {
    if ((gBtlCommandRecords[id].flags & BTL_COMMAND_FLAG_PREFER_CAMERA_SIDE_VIEW) != 0) {
      return 1;
    }
  }
  return 0;
}



// FUN_002A3520
u32 btlCameraActionIsItem(BtlCamera* camera)
{
  u32 result;
  if (camera->action == NULL) {
    result = 0;
  }
  else {
    result = camera->action->target.commandId == BTL_COMMAND_ITEM;
  }
  return result;
}

// FUN_002A3550
u32 btlCameraIsFusionSpell(BtlCamera* camera)
{
  u32 result;
  if (camera->action == NULL) {
    result = 0;
  }
  else {
    result = datCalcIsFusionSpell(camera->action->target.originalSpecificId);
  }
  return result;
}

/* Test X then Z, returning 1 if either magnitude exceeds 1500, even without a write. For each excess, write the
 * position shifted along rotated +Z if destination and that direction component are nonzero. In place, Z uses the
 * position after the X step. */
// FUN_002A3590
u32 btlCameraClampOffsetToLimit(BtlCameraKeyFrame *offset,RwV3d *destination)
{
  f32 tmp[3];
  f32 t;
  f32 a;
  u32 ret;

  ret = 0;
  a = fabsf(offset->pos.x);
  if (a > 1500) {
    if (destination != 0) {
      t = a - 1500;
      RtQuatTransformVectors((RwV3d*)tmp,&gBtlAxisZ,1,&offset->rot);
      if (tmp[0] != 0.0f) {
        a = fabsf(tmp[0]);
        t = t / a;
        tmp[0] = tmp[0] * t;
        tmp[1] = tmp[1] * t;
        tmp[2] = tmp[2] * t;
        destination->x = offset->pos.x + tmp[0];
        destination->y = offset->pos.y + tmp[1];
        destination->z = offset->pos.z + tmp[2];
      }
    }
    ret = 1;
  }
  a = fabsf(offset->pos.z);
  if (a > 1500) {
    if (destination != 0) {
      t = a - 1500;
      RtQuatTransformVectors((RwV3d*)tmp,&gBtlAxisZ,1,&offset->rot);
      if (tmp[2] != 0.0f) {
        a = fabsf(tmp[2]);
        t = t / a;
        tmp[0] = tmp[0] * t;
        tmp[1] = tmp[1] * t;
        tmp[2] = tmp[2] * t;
        destination->x = offset->pos.x + tmp[0];
        destination->y = offset->pos.y + tmp[1];
        destination->z = offset->pos.z + tmp[2];
      }
    }
    ret = 1;
  }
  return ret;
}

// FUN_002A3750


s32 btlCameraUnitAnimFinished(BtlCamera* camera, BtlUnit* unitPtr)
{
  s32 result;
  s16 frameCount;
  s16 animFrame;

  if (unitPtr == NULL) {
    result = 0;
  }
  else if (unitPtr->cols[BTLUNIT_COL_MAIN].a == 0) {
    result = 0;
  }
  else if ((unitPtr->flags2 & BTLUNIT_FLAG2_UPDATE) == 0) {
    result = 0;
  }
  else {
    frameCount = btlUnitGetAnimFrameCount(unitPtr, (u16)(s32)btlUnitGetCurrentAnimId(unitPtr), 1.0f);
    animFrame = btlUnitGetAnimFrame(unitPtr);
    result = animFrame < frameCount;
    result = result ^ 1;
  }
  return result;
}

// FUN_002A3820
u32 btlCameraCommandHasFlag4000(BtlCamera* camera)
{
  return (gBtlCommandRecords[camera->action->target.specificId].flags &
         BTL_COMMAND_FLAG_FIXED_CAMERA) != 0;
}

// FUN_002A3850
u32 btlCameraAnyTargetIsDead(BtlCamera* camera)
{
  s32 index;
  BtlAction* owner;
  BtlAction** slot;
  BtlUnit* object;
  BtlAction* work;
  work = camera->action;
  index = 0;
  for (; (index & 0xffff) < work->target.targetedCount;
       index = (u16)(index + 1)) {
    slot = &work->target.targetedActions[(u16)index]; /* element address as a value: base-first addu, matching-levers E.5 */
    owner = *slot;
    if (owner != NULL) {
      object = owner->unit;
      if (object != NULL &&
          datCalcIsDead(object->datUnit, 0) != 0) {
        return 1;
      }
    }
  }
  return 0;
}
/* measured: default nd 2 -> nd 0 with opt_loop_invariants on (retail emits base + index in the
 * dead history-shift loop; typed stateHistory[i] alone emits index + base). */
#pragma push
#pragma opt_loop_invariants on
// FUN_002A38F0
void btlCameraSetState(u16 state, BtlAction* action, u32 resetPose)
{
    const BtlCameraStateEntry* entry;
    s32 stateId;
    u16 i;

    if ((entry = btlBossGetCameraStateEntry(state)) == NULL)
    {
        entry = &sCameraStateEntries[state];
    }
    stateId = (u16)state;
    if (gBtl->camera.state != stateId || entry->reenter != 0)
    {
        /* Retail keeps this history shift behind a loop test that is false on entry (dead code). */
        for (i = 2; i == 0; i--)
        {
            gBtl->camera.stateHistory[i] = gBtl->camera.stateHistory[i - 1];
        }
        gBtl->camera.stateHistory[0] = gBtl->camera.state;
        if (gBtl->camera.state == stateId)
        {
            gBtl->camera.sameStateCount += 1;
        }
        else
        {
            gBtl->camera.sameStateCount = 0;
        }
        gBtl->camera.state = state;
        gBtl->camera.updateCounter = 0;
        gBtl->camera.framesUntilUpdate = 0;
        gBtl->camera.action = action;
        if (entry->checksUnitFade != 0)
        {
            gBtl->camera.flags |= 2;
        }
        else
        {
            gBtl->camera.flags &= ~2;
        }
        if (resetPose != 0)
        {
            btlCameraClearUnitFadeFlags();
        }
        if (entry->init != NULL)
        {
            entry->init(&gBtl->camera);
        }
    }
}
#pragma pop
#pragma opt_loop_invariants reset

// FUN_002A3A80


u16 btlCameraGetState(void)



{

  return gBtl->camera.state;

}

// FUN_002A3A90
void btlCameraClearActionRefs(BtlAction* action)
{
  if (gBtl->camera.action != NULL) {
    if (gBtl->camera.action->id == action->id) {
      gBtl->camera.action = NULL;
    }
    switch (gBtl->camera.state) {
      case BTLCAMERA_STATE_ATTACKDOWN_P:
        if ((gBtl->camera.track.action != NULL) &&
            (gBtl->camera.track.action->id == action->id)) {
          gBtl->camera.track.action = NULL;
        }
        break;
      default:
        break;
    }
  }
  return;
}
// FUN_002a3b00
u32 btlCameraUpdateSetStatePacket(void* work)
{
    BtlCameraPacketSetState* packet;

    packet = (BtlCameraPacketSetState*)work;

    btlCameraSetState(packet->state, packet->action, 1);

    return 1;
}

// FUN_002a3b40
BtlPacket* btlCameraCreateSetStatePacket(BtlAction* action, u16 state)
{
    BtlPacket* packet;
    BtlCameraPacketSetState* work;

    packet = btlPacketCreate(BTLCAMERA_PACKET_SETSTATE, sizeof(BtlCameraPacketSetState));

    packet->updateFunc = btlCameraUpdateSetStatePacket;

    work = (BtlCameraPacketSetState*)packet->workData;

    work->action = action;
    work->state = state;

    return packet;
}

/* Update of the camera move-to packet: sets camera state NOP, builds start and end poses (the current pose or a
 * look-at start, a look-at end) and appends interpolated key frames to the camera curve. */
// FUN_002A3BA0
u32 btlCameraUpdateMoveToPacket(void* work)
{
    BtlCameraPacketMoveTo* packet;
    struct
    {
        BtlCameraKeyFrame current;
        u32 pad;
        BtlCameraKeyFrame start;
        BtlCameraKeyFrame end;
    } frames;
    Battle* battle;
    BtlCamera* camera;

    packet = (BtlCameraPacketMoveTo*)work;

    btlCameraSetState(BTLCAMERA_STATE_NOP, packet->action, 1);

    if (packet->currPosAsStart != 0)
    {
        btlCameraKeyFrameCopy(&frames.start, &gBtl->camera.pose);
    }
    else
    {
        btlCameraLookAtQuat(&frames.start.rot, &packet->startPos,
                     &packet->startTarget, &gBtlAxisY);
        frames.start.pos = packet->startPos;
    }

    btlCameraLookAtQuat(&frames.end.rot, &packet->endPos, &packet->endTarget,
                 &gBtlAxisY);
    frames.end.pos = packet->endPos;

    camera = &gBtl->camera;
    camera->curve.flags = 1;
    camera->curve.head = 0;
    camera->curve.count = 0;
    camera->curve.tail = 0;
    camera->curve.progress = 0;
    camera->curve.time = 0;

    btlMainCurveAppendKeyframe(&camera->curve, &frames.start.pos,
                 &frames.start.rot);
    btlMainBlendCameraKeyFrames((f32*)&frames.current, (f32*)&frames.start,
                 (f32*)&frames.end, gBtlCurveKeyPeriod);
    btlMainCurveAppendKeyframe(&camera->curve, &frames.current.pos,
                 &frames.current.rot);
    btlMainBlendCameraKeyFrames((f32*)&frames.current, (f32*)&frames.start,
                 (f32*)&frames.end, 0.6666667f);
    btlMainCurveAppendKeyframe(&camera->curve, &frames.current.pos,
                 &frames.current.rot);
    btlMainCurveAppendKeyframe(&camera->curve, &frames.end.pos,
                 &frames.end.rot);

    battle = gBtl;
    battle->camera.curve.speed =
        (60.0f * (2.0f * packet->duration)) / 2.0f;
    battle->camera.curve.easeT = 0.5f;
    battle->camera.curve.flags =
        (u16)(battle->camera.curve.flags & (u16)~BTLCAMERA_CURVE_FLAG_SMOOTHSTEP);
    battle->camera.curve.flags =
        (u16)(battle->camera.curve.flags | BTLCAMERA_CURVE_FLAG_EASE);

    return 1;
}

/* Creates the camera move-to packet: stores the action, the duration and the start/end position and target for
 * btlCameraUpdateMoveToPacket. */
// FUN_002a3d70
BtlPacket* btlCameraCreateMoveToPacket(BtlAction* action, 
                                       const RwV3d* startPos,
                                       const RwV3d* startTarget,
                                       const RwV3d* endPos,
                                       const RwV3d* endTarget,
                                       f32 duration)
{
    BtlPacket* packet;
    BtlCameraPacketMoveTo* work;

    packet = btlPacketCreate(BTLCAMERA_PACKET_MOVETO, sizeof(BtlCameraPacketMoveTo));

    packet->updateFunc = btlCameraUpdateMoveToPacket;

    work = (BtlCameraPacketMoveTo*)packet->workData;

    work->action = action;
    work->duration = duration;

    if (startPos != NULL && startTarget != NULL)
    {
        work->startPos = *startPos;
        work->startTarget = *startTarget;

        work->currPosAsStart = 0;
    }
    else
    {
        work->currPosAsStart = 1;
    }

    work->endPos = *endPos;
    work->endTarget = *endTarget;

    return packet;
}

/* Measured: invariant motion hoists the target count out of its scan (nd 79 without). */
#pragma push
#pragma opt_loop_invariants on
/* Sets up the framing of an action's units for the camera: clears and sets the units' camera flags, takes their
 * sphere centres and angles and marks which units the camera frames (mode bits select the groups). */
// FUN_002A3E80
void btlCameraSetupActionGeometry(BtlAction* action, const RwV3d* first, const RwV3d* second, f32 radius, u16 mode)
{
    Battle* battle = gBtl;
    BtlAction* entry;
    BtlUnit* unit;
    RwV3d center;
    RwV2d projection;
    RwV2d centerXZ;
    RwV2d toXZ;
    RwV2d fromXZ;
    u32 revealAll;
    u32 revealLeader;
    u32 revealActor;
    u32 revealTargets;
    u32 revealSameGenus;
    u32 retainAlpha;
    u32 unlockGeometry;
    u32 preserveHiddenAlpha;
    f32 distance;
    u16 i;

    if ((battle->scriptFlags & BTL_SCRIPT_FLAG_SKIP_CAMERA_GEOMETRY) != 0) {
        return;
    }
    if (first != NULL && second != NULL) {
        fromXZ.x = first->x;
        fromXZ.y = first->z;
        toXZ.x = second->x;
        toXZ.y = second->z;
    } else {
        radius = 0.0f;
    }
    entry = battle->actionList.tail;
    revealAll = mode & BTLCAMERA_GEOMETRY_REVEAL_ALL;
    retainAlpha = mode & 0x10;
    revealLeader = mode & 4;
    revealActor = mode & BTLCAMERA_GEOMETRY_REVEAL_ACTOR;
    revealTargets = mode & BTLCAMERA_GEOMETRY_REVEAL_TARGETS;
    revealSameGenus = mode & BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS;
    preserveHiddenAlpha = mode & 0x20;
    unlockGeometry = mode & 0x80;

    for (; entry != NULL; entry = entry->prev) {
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
            unit = entry->unit;
            if ((unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0) {
                if (revealAll != 0) {
                    btlUnitClearFlags(unit, BTLUNIT_FLAG_CAMERA_FADE);
                    if (retainAlpha == 0) {
                        unit->cols[1].a = 0xff;
                    }
                    continue;
                }
                if (entry == gBtl->actionList.head && revealLeader != 0) {
                    btlUnitClearFlags(unit, BTLUNIT_FLAG_CAMERA_FADE);
                    btlUnitSetFlags(unit, BTLUNIT_FLAG_OVERRIDE_FADE);
                    if (retainAlpha == 0) {
                        unit->cols[1].a = 0xff;
                    }
                    continue;
                }
                if (action != NULL) {
                    if (entry == action && revealActor != 0) {
                        btlUnitClearFlags(unit, BTLUNIT_FLAG_CAMERA_FADE);
                        btlUnitSetFlags(unit, BTLUNIT_FLAG_OVERRIDE_FADE);
                        if (retainAlpha == 0) {
                            unit->cols[1].a = 0xff;
                        }
                        continue;
                    }
                    if (revealTargets != 0) {
                        for (i = 0; i < action->target.targetedCount; i++) {
                            if (entry == action->target.targetedActions[i]) {
                                btlUnitClearFlags(unit, BTLUNIT_FLAG_CAMERA_FADE);
                                btlUnitSetFlags(unit, BTLUNIT_FLAG_OVERRIDE_FADE);
                                if (retainAlpha == 0) {
                                    unit->cols[1].a = 0xff;
                                }
                                break;
                            }
                        }
                        if (i != action->target.targetedCount) {
                            continue;
                        }
                    }
                    if (unit->genus == action->unit->genus && revealSameGenus != 0) {
                        btlUnitClearFlags(unit, BTLUNIT_FLAG_CAMERA_FADE);
                        if (retainAlpha == 0) {
                            unit->cols[1].a = 0xff;
                        }
                        continue;
                    }
                }
                if (first != NULL && second != NULL) {
                    btlUnitGetSphereWorldCenter(unit, &center);
                    centerXZ.x = center.x;
                    centerXZ.y = center.z;
                    distance = btlTargetPointLineDistance(&fromXZ, &toXZ, &centerXZ, &projection);
                    distance -= unit->sphereRadius * unit->scale;
                    if ((fromXZ.x < projection.x || !(toXZ.x <= projection.x)) &&
                        (!(fromXZ.x <= projection.x) || toXZ.x < projection.x)) {
                        continue;
                    }
                    if ((fromXZ.y < projection.y || !(toXZ.y <= projection.y)) &&
                        (!(fromXZ.y <= projection.y) || toXZ.y < projection.y)) {
                        continue;
                    }
                } else {
                    distance = 0.0f;
                }
                if (distance <= radius) {
                    btlUnitSetFlags(unit, BTLUNIT_FLAG_CAMERA_FADE);
                    if (preserveHiddenAlpha == 0) {
                        unit->cols[1].a = 0;
                    }
                    if (unlockGeometry != 0) {
                        btlUnitClearFlags(unit, BTLUNIT_FLAG_OVERRIDE_FADE);
                    }
                }
            }
        }
    }
}
#pragma pop

// Provisional name: runev2 (bt2-attack / skill / fnight): called at every camera state change (0x1f RESET, 0x1d TARGET, 0x10 SKILLRECITE_P, 0x07 ESCAPE ..) on both unit lists with mask 7; BtlUnit.flags before the clear: 0 at battle start, 4 on attacker and target after the first attack, 1 once, 2 once, all 0 after: bits 0, 1 and 2 were each seen set; only bit 0 is BTLUNIT_FLAG_FADE, bits 1 (0x2) and 2 (0x4) are unnamed, so 'FadeFlags' claims more than bit 0
// FUN_002A42A0
void btlCameraClearUnitFadeFlags(void)
{
  BtlUnit* node;
  s32 index;
  index = 0;
  for (; (index & 0xffff) < 2; index = (u16)(index + 1)) {
    BtlUnitList* list = &gBtl->unitLists[(u16)index];
    node = list->head;
    while (node != NULL) {
      btlUnitClearFlags(node, (BTLUNIT_FLAG_FADE | BTLUNIT_FLAG_CAMERA_FADE | BTLUNIT_FLAG_OVERRIDE_FADE));
      node = node->next;
    }
  }
}
// FUN_002a4330
void btlCameraCheckUnitFade()
{
    RwFrame* cameraFrame;
    RwMatrix* cameraMat;
    BtlUnitList* currUnitList;
    BtlUnit* currUnit;
    u16 i;
    RwV3d sphereCenter;
    RwV3d diff;

    cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
    cameraMat = &cameraFrame->modelling;

    // PC and EC
    for (i = 0; i < UNIT_GENUS_PS; i++)
    {
        currUnitList = &gBtl->unitLists[i];
        currUnit = currUnitList->head;

        while (currUnit != NULL)
        {
            if (currUnit->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
            {
                btlUnitGetSphereWorldCenter(currUnit, &sphereCenter);

                diff.x = cameraMat->pos.x - sphereCenter.x;
                diff.y = cameraMat->pos.y - sphereCenter.y;
                diff.z = cameraMat->pos.z - sphereCenter.z;

                if (RwV3dLength(&diff) <= (currUnit->sphereRadius * currUnit->scale) + 200.0f)
                {
                    btlUnitSetFlags(currUnit, BTLUNIT_FLAG_FADE);
                }
                else
                {
                    btlUnitClearFlags(currUnit, BTLUNIT_FLAG_FADE);
                }
            }

            currUnit = currUnit->next;
        }
    }
}

// FUN_002A4470
void btlCameraKeyFrameCopy(BtlCameraKeyFrame *destination, const BtlCameraKeyFrame *source)
{
    destination->pos = source->pos;
    destination->rot = source->rot;
}

// FUN_002A44B0
void btlCameraKeyFrameCopy2(BtlCameraKeyFrame *destination, const BtlCameraKeyFrame *source)
{
    destination->pos = source->pos;
    destination->rot = source->rot;
}

// FUN_002A44F0
void btlCameraKeyFrameCopy3(BtlCameraKeyFrame *destination, const BtlCameraKeyFrame *source)
{
    destination->pos = source->pos;
    destination->rot = source->rot;
}
// FUN_002A4530


void btlCameraBuildLookAtFrame(RwMatrix* frame, RwV3d* eye, RwV3d* target, const RwV3d* up)
{
  RwV3d diff;
  RwV3d cross1;
  RwV3d cross2;

  frame->pos = *target;
  diff.x = eye->x - target->x;
  diff.y = eye->y - target->y;
  diff.z = eye->z - target->z;
  RwV3dNormalize(&diff,&diff);
  frame->at = diff;
  cross1.x = up->y * diff.z - up->z * diff.y;
  cross1.y = up->z * diff.x - up->x * diff.z;
  cross1.z = up->x * diff.y - up->y * diff.x;
  RwV3dNormalize(&cross1,&cross1);
  frame->right = cross1;
  cross2.x = diff.y * cross1.z - diff.z * cross1.y;
  cross2.y = diff.z * cross1.x - diff.x * cross1.z;
  cross2.z = diff.x * cross1.y - diff.y * cross1.x;
  frame->up = cross2;
  return;
}
// FUN_002A4690
void btlCameraLookAtQuat(void* out, const void* first, const void* second, const RwV3d* config)
{
  u8 matrix[64];

  btlCameraBuildLookAtFrame((RwMatrix*)matrix, (RwV3d*)second, (RwV3d*)first,
               config);
  RtQuatConvertFromMatrix((RtQuat*)out, (const RwMatrix*)matrix);
}
/* Main per-frame battle camera function: selects the boss or default camera state entry, runs the state's update,
 * updates the curve, writes the pose into the main camera frame and FOV, and fades blocking units when the state asks
 * for it. */
// FUN_002a46e0
void btlCameraMain()
{
    const BtlCameraStateEntry* entry;
    u16 state;
    RwMatrix mat;

    if (!(gBtl->camera.flags & BTLCAMERA_FLAG_FREEZE))
    {
        if (gBtl->camera.framesUntilUpdate <= 0)
        {
            state = gBtl->camera.state;
            entry = btlBossGetCameraStateEntry(state);
            if (entry == NULL)
            {
                entry = &sCameraStateEntries[state];
            }

            if (entry->update != NULL)
            {
                entry->update(&gBtl->camera);
            }

            btlCameraUpdate(&gBtl->camera);

            gBtl->camera.updateCounter++;
        }
        else
        {
            gBtl->camera.framesUntilUpdate--;
        }

        RtQuatConvertToMatrix(&gBtl->camera.pose.rot, &mat);
        mat.pos = gBtl->camera.pose.pos;

        RwFrameTransform((RwFrame*)kwlnGetMainCamera()->object.object.parent,
                         &mat,
                         rwCOMBINEREPLACE);
        K_View_SetFov(kwlnGetMainCamera(), gRadToDegFactor2 * gBtl->camera.fovRad);
    }

    if (gBtl->camera.flags & BTLCAMERA_FLAG_UNK02)
    {
        btlCameraCheckUnitFade();
    }
}

// FUN_002a48f0
void btlCameraDebugDraw()
{
    RwMatrix axisMat;
    RwRGBA quadCol;

    if (!(gBtl->flags & BTL_FLAG_UNK04) &&
        !(gBtl->flags2 & BTL_FLAG2_UNK04) &&
         (gBtl->flags2 & BTL_FLAG2_UNK08))
    {
        quadCol.r = 255;
        quadCol.g = 255;
        quadCol.b = 0;
        quadCol.a = 255;

        RtQuatConvertToMatrix(&gBtl->camera.pose.rot, &axisMat);
        axisMat.pos = gBtl->camera.pose.pos;

        primQuad3D(&gBtl->camera.pose.pos, &quadCol, 6.0f, 1);
        primAxisLine3D(&axisMat, 150.0f, 1);
    }
}

// FUN_002A4A70
void btlCameraInit(void)
{
  BtlCamera* cam;
  void* heap;
  u32 stateIdx;
  u16 idx;
  u16* historySlot;
  RwCameraSetNearClipPlane(kwlnGetMainCamera(),35.0f);
  K_View_SetFov(kwlnGetMainCamera(),40.0f);
  cam = &gBtl->camera;
  cam->curve.flags = 1;
  cam->curve.head = 0;
  cam->curve.count = 0;
  cam->curve.tail = 0;
  cam->curve.progress = 0;
  cam->curve.time = 0;
  heap = RwMalloc(0x30,0x40000);
  memset(heap,0,0x30);
  cam->curve.spline = (void*)FUN_0048dab0(4,1,heap);
  RwFree(heap);
  kwlnGetMainCamera();
  gBtl->camera.pose.rot.real = 0.9292f;
  gBtl->camera.pose.rot.imag.x = 0.09328f;
  gBtl->camera.pose.rot.imag.y = 0.35578f;
  gBtl->camera.pose.rot.imag.z = (-0.03572f);
  gBtl->camera.pose.pos.x = (-1025.9f);
  gBtl->camera.pose.pos.y = 510.1f;
  gBtl->camera.pose.pos.z = (-981.2f);
  gBtl->camera.fovRad = 0.6981317f;
  gBtl->camera.state = 0;
  gBtl->camera.sameStateCount = 0;
  for (stateIdx = 0; (u16)stateIdx < 3; stateIdx = (u16)(stateIdx + 1)) {
    idx = stateIdx & 0xffff;
    historySlot = &gBtl->camera.stateHistory[idx]; /* element address as a value: base-first addu, matching-levers E.5 */
    *historySlot = 0;
  }
  gBtl->camera.flags = gBtl->camera.flags | 2;
  btlCameraResetWork(&gBtl->camera.seqWork);
  return;
}

// FUN_002A4C20


void btlCameraFreeCurveSpline(void)



{

  if (gBtl->camera.curve.spline != 0) {

    FUN_0048da30(gBtl->camera.curve.spline);

  }

  return;

}
// FUN_002a4c50
void btlCameraFreeze(void)
{
    gBtl->camera.flags |= BTLCAMERA_FLAG_FREEZE;
}
/* Old-style on purpose: the call sites pass RtQuat*, f32* and the unit-local blend structs (BtlCameraQuatBlend, a work.values array) to the three slerp parameters; rtquat.h and rwplcore.c type them as RtQuat/RtQuatSlerpCache/float*. */
extern void FUN_004be310();
/* This no-argument declaration is caller-specific; the state-table callback uses a camera pointer. */

typedef struct BtlCameraQuatBlend
{
    RtQuat first;
    RtQuat second;
    f32 scalar;
    s32 flag;
} BtlCameraQuatBlend;

extern u32 btlTargetGetGenusMask(BtlTarget* target);

/* Frames the unit of the camera's action: the end position backs away from the unit along its facing, the end rotation is the look-at from there,
 * and when that rotation is farther than TURNDEGREES from the current one it is slerped back (a turn beyond ABORTDEGREES cancels the move in states
 * that do not allow it). The curve then travels there at a speed that makes up the remaining turn. */
/* `half` is the 0.5 of the field of view: retail loads it per arm (`lui 0x3F00; mtc1 $f21` at 0x002A4D18 for the extent < 180 arm and 0x002A4D84 for the other
 * arm) and keeps it in a callee-saved register past the join, where the reach and the sideways offset scale by it, so it is one variable with two
 * reaching definitions. Those two products are two-step in-place updates (`reach *= half`, `side *= 0.21875f`) as in the sibling framings. */
// Provisional name: runev2 (bt1-attack 1977, bt3-visit 3512 / 3771 / 4321): called by the OWN camera state (0x9) at sub-states 0 and 2 with (45.0, 200.0) and building a four-frame key ring; the SKILL_EXEC_EC mode-1 caller was not reached; whether the shot is in front of or behind the actor (forward-axis sign) needs the unit rotation and the first key position logged together
// FUN_002A4C70
void btlCameraBuildActorFacingFrames(BtlCamera* camera, f32 turnDegrees, f32 abortDegrees)
{
    RwV3d candidate;
    RwV3d dir;
    RwV3d eye;
    RwV3d center;
    RwV2d horizontal;
    RtQuat blended;
    BtlCameraQuatBlend blend;
    BtlCameraKeyFrame frames[2];
    BtlUnit* unit;
    f32 distance;
    f32 reach;
    f32 angle;
    f32 ratio;
    f32 w1;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;
    f32 side;
    f32 zoom;
    f32 half;
    f32 extent;

    unit = camera->action->unit;
    extent = unit->sphereRadius * unit->scale;
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    btlUnitGetSphereWorldCenter(unit, &center);
    if (extent < 180.0f)
    {
        center.y = 0.0f + center.y + 0.15f * (unit->height * unit->scale);
        half = 0.5f;
        distance = (1.5f * extent) / tanf(half * camera->fovRad);
    }
    else
    {
        center.y = 0.0f + center.y + 0.25f * (unit->height * unit->scale);
        half = 0.5f;
        distance = (2.5f * extent) / tanf(half * camera->fovRad);
    }
    dir.x = frames[0].pos.x - center.x;
    dir.y = frames[0].pos.y - center.y;
    dir.z = frames[0].pos.z - center.z;
    reach = RwV3dLength(&dir);
    reach *= half;
    if (!(distance <= reach))
    {
        distance = reach;
    }
    RtQuatTransformVectors(&dir, &gBtlAxisZ, 1, &unit->rot);
    candidate.x = dir.x * (0.5f * extent);
    candidate.y = dir.y * (0.5f * extent);
    candidate.z = dir.z * (0.5f * extent);
    eye.x = center.x + candidate.x;
    eye.y = center.y + candidate.y;
    eye.z = center.z + candidate.z;
    candidate.x = dir.x * distance;
    candidate.y = dir.y * distance;
    candidate.z = dir.z * distance;
    candidate.x = candidate.x + center.x;
    candidate.y = candidate.y + center.y;
    candidate.z = candidate.z + center.z;
    candidate.y = 0.0f + candidate.y + 0.35f * (unit->height * unit->scale);
    dir.x = candidate.x - center.x;
    dir.y = candidate.y - center.y;
    dir.z = candidate.z - center.z;
    RwV3dNormalize(&dir, &dir);
    candidate.x = dir.x * distance;
    candidate.y = dir.y * distance;
    candidate.z = dir.z * distance;
    candidate.x = candidate.x + eye.x;
    candidate.y = candidate.y + eye.y;
    candidate.z = candidate.z + eye.z;
    btlCameraLookAtQuat(&frames[1].rot, &candidate, &eye, &gBtlAxisY);
    angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    extent = sBtlCameraDegToRadC * turnDegrees;
    if (!(angle <= extent))
    {
        if (!(angle <= sBtlCameraDegToRadC * abortDegrees))
        {
            if (camera->stateHistory[0] != BTLCAMERA_STATE_ENCOUNT && camera->stateHistory[0] != BTLCAMERA_STATE_CHANGEFORM && camera->stateHistory[0] != BTLCAMERA_STATE_RESET && camera->stateHistory[0] != BTLCAMERA_STATE_TARGET &&
                camera->stateHistory[0] != BTLCAMERA_STATE_COMMAND)
            {
                btlCameraInitStateTargetOnly(camera);
                mdlEffectStartCrossfade(8);
                return;
            }
        }
        ratio = extent / angle;
        FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
        if (ratio <= 0.0f)
        {
            blended = frames[0].rot;
        }
        else if (1.0f <= ratio)
        {
            blended = frames[1].rot;
        }
        else
        {
            w1 = 1.0f - ratio;
            if (blend.flag == 0)
            {
                x = w1 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w1 = x + r * r2;
                x = ratio * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                ratio = x + r * r2;
            }
            blended.imag.x = blend.first.imag.x * w1;
            blended.imag.y = blend.first.imag.y * w1;
            blended.imag.z = blend.first.imag.z * w1;
            blended.imag.x = 0.0f + blended.imag.x + blend.second.imag.x * ratio;
            blended.imag.y = 0.0f + blended.imag.y + blend.second.imag.y * ratio;
            blended.imag.z = 0.0f + blended.imag.z + blend.second.imag.z * ratio;
            blended.real = blend.first.real * w1 + blend.second.real * ratio;
        }
        RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &blended);
        candidate.x = eye.x + dir.x;
        candidate.y = eye.y + dir.y;
        candidate.z = eye.z + dir.z;
        btlCameraLookAtQuat(&frames[1].rot, &candidate, &eye, &gBtlAxisY);
    }
    if (reach < 600.0f)
    {
        reach = 600.0f;
    }
    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &frames[1].rot);
    dir.x = dir.x * reach;
    dir.y = dir.y * reach;
    dir.z = dir.z * reach;
    side = reach * tanf(1.2f * (half * camera->fovRad));
    side *= 0.21875f;
    horizontal.x = dir.x;
    horizontal.y = dir.z;
    RwV2dNormalize(&horizontal, &horizontal);
    eye.x = 0.0f + eye.x + horizontal.y * side;
    eye.z = 0.0f + eye.z - horizontal.x * side;
    frames[1].pos.x = eye.x + dir.x;
    frames[1].pos.y = eye.y + dir.y;
    frames[1].pos.z = eye.z + dir.z;
    if (frames[0].pos.y < 100.0f)
    {
        frames[0].pos.y = 100.0f;
    }
    if (frames[1].pos.y < 100.0f)
    {
        frames[1].pos.y = 100.0f;
    }
    angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    zoom = 2.0f;
    if (!(angle <= 0.0f))
    {
        zoom = extent / angle;
        if (!(zoom <= 1.0f))
        {
            zoom = zoom * 1.25f;
        }
        else
        {
            zoom = 1.25f;
        }
        if (!(zoom <= 2.0f))
        {
            zoom = 2.0f;
        }
    }
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, zoom);
}

// FUN_002A5430
void btlCameraInitStateOwn(BtlCamera* camera)
{
    btlCameraBuildActorFacingFrames(camera, 45.0f, 200.0f);
}

// FUN_002a5460
void btlCameraUpdateStateOwn(BtlCamera* camera)
{
    BtlAction* action;
    BtlUnit* unit;
    RwV3d center;

    action = camera->action;
    if (action != NULL &&
        (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = action->unit;
        btlUnitGetSphereWorldCenter(unit, &center);
        btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &center,
            unit->sphereRadius * unit->scale * 0.5f,
            (BTLCAMERA_GEOMETRY_REVEAL_ACTOR |
             BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
    }
}

/* Retail camera callbacks for the 0x2A4C70-0x2A95D0 window.  The original
 * routines share the same unit framing and look-at path; the callbacks keep
 * that state typed while remaining NONMATCHING until instruction scheduling
 * is tuned against the retail object. */









// FUN_002a54f0
void btlCameraFrameAction(BtlCamera* camera, u32 closeView, s32 nearScale, s32 farScale)
{
    f32 maxY;
    RwV3d scaled;
    RwV3d forward;
    RwV3d sphereCenter;
    RwV3d rotated;
    RwV3d center; // The wide-view blend reads sp+0x150..0x158; only the close-view path stores there.
    RwV3d candidate;
    RwV3d targetCenter;
    RwMatrix rotation;
    RtQuat blendedRot;
    RtQuat quaternion;
    BtlCameraQuatBlend blend;
    BtlCameraKeyFrame frames[2];
    f32 distance;
    f32 fovDistance;
    f32 nearDistance;
    f32 radius;
    f32 half;
    f32 angle;
    f32 nearAngle;
    f32 ratio;
    f32 firstWeight;
    f32 x;
    f32 xSquared;
    f32 r;
    f32 r2;
    f32 adjustedDuration;
    BtlUnit* unit;
    u32 hasNoTargetClass;
    unit = camera->action->unit;
    // Retry with close framing if the wide view exceeds the turn limit.
    if (closeView == 0) do
    {
        btlCameraKeyFrameCopy(&frames[0], &camera->pose);
        distance = unit->sphereRadius * unit->scale;
        btlUnitGetSphereWorldCenter(unit, &sphereCenter);
        RtQuatTransformVectors(&forward, &gBtlAxisZ, 1, &unit->rot);
        half = 0.5f * distance;
        scaled.x = forward.x * half;
        scaled.y = forward.y * half;
        scaled.z = forward.z * half;
        candidate.x = sphereCenter.x + scaled.x;
        candidate.y = sphereCenter.y + scaled.y;
        candidate.z = sphereCenter.z + scaled.z;
        candidate.y += 0.25f * (unit->height * unit->scale);
        btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 0, 0, &maxY, 0, 1);
        scaled = frames[0].pos;
        if (maxY < scaled.y)
        {
            scaled.y = maxY;
        }
        else
        {
            const f32 scale = unit->scale;
            half = unit->height * scale;
            if (half > scaled.y)
            {
                scaled.y = half;
            }
        }
        btlCameraLookAtQuat(&frames[1].rot, &scaled, &candidate, &gBtlAxisY);
        angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
        x = (f32)nearScale;
        nearDistance = sBtlCameraDegToRadA * x;
        if (angle > nearDistance)
        {
            if (!(angle <= sBtlCameraDegToRadA * (f32)farScale))
            {
                break;
            }
            radius = nearDistance / angle;
            FUN_004be310(&frames[0].rot, &frames[1].rot,
                         &blend);
            if (radius <= 0.0f)
            {
                blendedRot = frames[0].rot;
            }
            else if (1.0f <= radius)
            {
                blendedRot = frames[1].rot;
            }
            else
            {
                firstWeight = 1.0f - radius;
                if (blend.flag == 0)
                {
                    x = firstWeight * blend.scalar;
                    xSquared = x * x;
                    r = (-2.505076e-08f) + sBtlCameraSinC13A * xSquared;
                    r = sBtlCameraSinC9A + xSquared * r;
                    r = (-0.0001984127f) + xSquared * r;
                    r = 0.008333334f + xSquared * r;
                    r2 = (-0.16666667f) + xSquared * r;
                    r = xSquared * x;
                    firstWeight = r * r2 + x;
                    x = radius * blend.scalar;
                    xSquared = x * x;
                    r = (-2.505076e-08f) + sBtlCameraSinC13A * xSquared;
                    r = sBtlCameraSinC9A + xSquared * r;
                    r = (-0.0001984127f) + xSquared * r;
                    r = 0.008333334f + xSquared * r;
                    r2 = (-0.16666667f) + xSquared * r;
                    r = xSquared * x;
                    radius = r * r2 + x;
                }
                blendedRot.imag.x = blend.first.imag.x * firstWeight;
                blendedRot.imag.y = blend.first.imag.y * firstWeight;
                blendedRot.imag.z = blend.first.imag.z * firstWeight;
                blendedRot.imag.x = 0.0f + blendedRot.imag.x +
                                    blend.second.imag.x * radius;
                blendedRot.imag.y = 0.0f + blendedRot.imag.y +
                                    blend.second.imag.y * radius;
                blendedRot.imag.z = 0.0f + blendedRot.imag.z +
                                    blend.second.imag.z * radius;
                blendedRot.real = blend.first.real * firstWeight +
                                  blend.second.real * radius;
            }
            RtQuatTransformVectors(&forward, &gBtlAxisNegZ, 1,
                                    &blendedRot);
            scaled.x = center.x + forward.x;
            scaled.y = center.y + forward.y;
            scaled.z = center.z + forward.z;
            btlCameraLookAtQuat(&frames[1].rot, &scaled, &center,
                         &gBtlAxisY);
        }
        forward.x = frames[0].pos.x - candidate.x;
        forward.y = frames[0].pos.y - candidate.y;
        forward.z = frames[0].pos.z - candidate.z;
        radius = RwV3dNormalize(&forward, &forward);
        radius = radius * 0.6f;
        half = 0.5f * camera->fovRad;
        fovDistance = 1.5f * distance / tanf(half);
        if (!(fovDistance <= radius))
        {
            radius = fovDistance;
        }
        if (radius < 550.0f)
        {
            radius = 550.0f;
        }
        RtQuatTransformVectors(&forward, &gBtlAxisNegZ, 1, &frames[1].rot);
        scaled.x = forward.x * radius;
        scaled.y = forward.y * radius;
        scaled.z = forward.z * radius;
        frames[1].pos.x = candidate.x + scaled.x;
        frames[1].pos.y = candidate.y + scaled.y;
        frames[1].pos.z = candidate.z + scaled.z;
        if (frames[0].pos.y < 25.0f)
        {
            frames[0].pos.y = 25.0f;
        }
        if (frames[1].pos.y < 25.0f)
        {
            frames[1].pos.y = 25.0f;
        }
        angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
        radius = 2.0f;
        if (angle > 0.0f)
        {
            ratio = nearDistance / angle;
            radius = 1.0f;
            if (ratio > radius)
            {
                adjustedDuration = ratio * radius;
                radius = adjustedDuration;
            }
            ratio = 2.0f;
            if (radius > ratio)
            {
                radius = ratio;
            }
        }
        btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
        btlCameraSetCurveDuration(camera, radius);
        return;
    } while (0);
    hasNoTargetClass = btlActionHasNoTargetClass(camera->action);
    btlUnitGetSphereWorldCenter(unit, &candidate);
    candidate.y += 0.25f * (unit->height * unit->scale);
    if (camera->action->target.targetedCount == 1 &&
        unit == camera->action->target.targetedActions[0]->unit)
    {
        RtQuatTransformVectors(&rotated, &gBtlAxisZ, 1, &unit->rot);
    }
    else
    {
        if (hasNoTargetClass != 0)
        {
            btlUnitGetSphereWorldCenter(
                camera->action->target.targetedActions[0]->unit,
                &targetCenter);
        }
        else
        {
            btlUnitGetGroupBounds((s32)btlTargetGetGenusMask(&camera->action->target) & 0xffff,
                         1, &targetCenter, 0, 0, 1);
        }
        btlTargetBlendVectors(&quaternion, &candidate, &targetCenter);
        RtQuatTransformVectors(&rotated, &gBtlAxisZ, 1, &quaternion);
    }
    nearAngle = 4.0f * (unit->sphereRadius * unit->scale);
    half = 2.5f * (unit->sphereRadius * unit->scale);
    switch (datCalcRand(3))
    {
    case 0:
        radius = 30.0f;
        break;
    case 1:
        radius = -30.0f;
        break;
    default:
        radius = 0.0f;
        break;
    }
    switch (datCalcRand(3))
    {
    case 0:
        angle = 15.0f;
        break;
    case 1:
        angle = -15.0f;
        break;
    default:
        angle = 0.0f;
        break;
    }
    RwMatrixRotate(&rotation, &gBtlAxisX, angle, 0);
    RwMatrixRotate(&rotation, &gBtlAxisY, radius, rwCOMBINEPOSTCONCAT);
    RwV3dTransformVector(&forward, &rotated, &rotation);
    distance = nearAngle / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    forward.x *= distance;
    forward.y *= distance;
    forward.z *= distance;
    center.x = candidate.x;
    center.y = candidate.y;
    center.z = candidate.z;
    frames[0].pos.x = center.x + forward.x;
    frames[0].pos.y = center.y + forward.y;
    frames[0].pos.z = center.z + forward.z;
    btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &center,
                 &gBtlAxisY);
    distance = half / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    forward.x = rotated.x * distance;
    forward.y = rotated.y * distance;
    forward.z = rotated.z * distance;
    center.x = candidate.x;
    center.y = candidate.y;
    center.z = candidate.z;
    frames[1].pos.x = center.x + forward.x;
    frames[1].pos.y = center.y + forward.y;
    frames[1].pos.z = center.z + forward.z;
    btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &center,
                 &gBtlAxisY);
    btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
    if (frames[0].pos.y < 25.0f)
    {
        frames[0].pos.y = 25.0f;
    }
    if (frames[1].pos.y < 25.0f)
    {
        frames[1].pos.y = 25.0f;
    }
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 3.0f);
}

// FUN_002a5ee0
void btlCameraInitStateSkillReciteP(BtlCamera* camera)
{
    u32 closeView;

    switch (gBtl->camera.stateHistory[0])
    {
    case BTLCAMERA_STATE_TARGET:
        closeView = 1;
        break;
    default:
        closeView = 0;
        break;
    }
    btlCameraFrameAction(camera, closeView, 40, 70);
}

// FUN_002a5f40
void btlCameraUpdateStateSkillReciteP(BtlCamera* camera)
{
    BtlUnit* unit;
    RwV3d center;
    if (camera->action != NULL && (camera->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = camera->action->unit;
        btlUnitGetSphereWorldCenter(unit, &center);
        btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &center,
            unit->sphereRadius * unit->scale * 0.25f,
            (BTLCAMERA_GEOMETRY_REVEAL_ACTOR |
             BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
    }
}

/* Camera SKILL_RECITE_E init: frames the casting enemy unit from the front using its sphere centre, an offset along
 * the normalised direction and a look-at pose. */
// FUN_002a5fd0
void btlCameraInitStateSkillReciteE(BtlCamera* camera)
{
    RwV3d secondPos;
    RwV3d dir;
    RwV3d firstPos;
    RwV3d center1;
    RwV3d center2;
    RtQuat blended;
    BtlCameraQuatBlend blend;
    BtlCameraKeyFrame frames[2];
    RwV2d horizontal[2];
    BtlAction* action;
    BtlUnit* unit;
    BtlUnit* unit2;
    f32 len2;
    f32 ratio;
    f32 w1;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;
    f32 dot;
    f32 angle;

    action = camera->action;
    unit = action->unit;
    unit2 = action->target.targetedActions[0]->unit;
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    btlUnitGetSphereWorldCenter(unit, &center1);
    btlUnitGetSphereWorldCenter(unit2, &center2);
    center1.y = 0.0f + center1.y + 0.15f * (unit->height * unit->scale);
    if (center1.y < 100.0f)
    {
        center1.y = 100.0f;
    }
    dir.x = frames[0].pos.x - center1.x;
    dir.y = frames[0].pos.y - center1.y;
    dir.z = frames[0].pos.z - center1.z;
    len2 = RwV3dLength(&dir);
    len2 = len2 * 0.65f;
    horizontal[1].x = dir.x;
    horizontal[1].y = dir.z;
    RwV2dNormalize(&horizontal[1], &horizontal[1]);
    center2.y = center1.y;
    dir.x = center2.x - center1.x;
    dir.y = center2.y - center1.y;
    dir.z = center2.z - center1.z;
    RwV3dNormalize(&dir, &dir);
    horizontal[0].x = dir.x;
    horizontal[0].y = dir.z;
    dot = dir.x * horizontal[1].x + dir.z * horizontal[1].y;
    if (dot < 0.0f)
    {
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
    }
    secondPos.x = dir.x * (unit2->sphereRadius * unit2->scale);
    secondPos.y = dir.y * (unit2->sphereRadius * unit2->scale);
    secondPos.z = dir.z * (unit2->sphereRadius * unit2->scale);
    firstPos.x = center1.x + secondPos.x;
    firstPos.y = center1.y + secondPos.y;
    firstPos.z = center1.z + secondPos.z;
    dir.x = dir.x * (5.0f * (unit->sphereRadius * unit->scale));
    dir.y = dir.y * (5.0f * (unit->sphereRadius * unit->scale));
    dir.z = dir.z * (5.0f * (unit->sphereRadius * unit->scale));
    secondPos.x = center1.x + dir.x;
    secondPos.y = center1.y + dir.y;
    secondPos.z = center1.z + dir.z;
    secondPos.y = 0.0f + center2.y + 0.5f * (unit2->height * unit2->scale);
    dir.x = secondPos.x - center1.x;
    dir.y = secondPos.y - center1.y;
    dir.z = secondPos.z - center1.z;
    RwV3dNormalize(&dir, &dir);
    btlCameraLookAtQuat(&frames[1].rot, &secondPos, &firstPos, &gBtlAxisY);
    angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    if (angle > 1.0471976f)
    {
        ratio = 1.0471976f / angle;
        FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
        if (ratio <= 0.0f)
        {
            blended = frames[0].rot;
        }
        else if (1.0f <= ratio)
        {
            blended = frames[1].rot;
        }
        else
        {
            w1 = 1.0f - ratio;
            if (blend.flag == 0)
            {
                x = w1 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w1 = x + r * r2;
                x = ratio * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                ratio = x + r * r2;
            }
            blended.imag.x = blend.first.imag.x * w1;
            blended.imag.y = blend.first.imag.y * w1;
            blended.imag.z = blend.first.imag.z * w1;
            blended.imag.x = 0.0f + blended.imag.x +
                             blend.second.imag.x * ratio;
            blended.imag.y = 0.0f + blended.imag.y +
                             blend.second.imag.y * ratio;
            blended.imag.z = 0.0f + blended.imag.z +
                             blend.second.imag.z * ratio;
            blended.real = blend.first.real * w1 +
                           blend.second.real * ratio;
        }
        RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &blended);
        secondPos.x = firstPos.x + dir.x;
        secondPos.y = firstPos.y + dir.y;
        secondPos.z = firstPos.z + dir.z;
        btlCameraLookAtQuat(&frames[1].rot, &secondPos, &firstPos, &gBtlAxisY);
    }
    if (len2 < 600.0f)
    {
        len2 = 600.0f;
    }
    dir.x = dir.x * len2;
    dir.y = dir.y * len2;
    dir.z = dir.z * len2;
    frames[1].pos.x = firstPos.x + dir.x;
    frames[1].pos.y = firstPos.y + dir.y;
    frames[1].pos.z = firstPos.z + dir.z;
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 1.0f);
}

// FUN_002a6560
void btlCameraUpdateStateSkillReciteE(BtlCamera* camera)
{
    BtlUnit* unit;
    RwV3d center;
    if (camera->action != NULL && (camera->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = camera->action->unit;
        btlUnitGetSphereWorldCenter(unit, &center);
        btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &center,
            unit->sphereRadius * unit->scale * 0.25f,
            (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS |
             BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
    }
}

/* Camera MOVE_TARGET init: builds the key frames of a unit moving to its target from sphere centres, normalised
 * directions and the angle to the target, with offset clamping. */
// FUN_002a65f0
void btlCameraInitStateMoveTarget(BtlCamera* camera)
{
    RwV2d horiz;
    RwV3d candidate;
    RwV3d eyeAdj;
    RwV3d direction;
    RwV3d sideDirection;
    RwV3d center;
    RwV3d selectedCenter;
    RwV3d unitPoint;
    RwV3d targetCenter;
    RtQuat blended;
    RtQuat rots[2];
    BtlCameraQuatBlend blend;
    BtlCameraKeyFrame frames[2];
    BtlUnit* unit;
    BtlUnit* target;
    f32 radius;
    f32 sideOffset;
    f32 height;
    f32 angle;
    f32 ratio;
    f32 w1;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;
    f32 dist;
    f32 selectedRadius;
    f32 dot;
    f32 sideLength;
    unit = camera->action->unit;
    target = camera->action->target.targetedActions[0]->unit;
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    unitPoint.x = unit->moveTargetPos.x;
    unitPoint.y = unit->sphereCenter.y * unit->scale;
    unitPoint.z = unit->moveTargetPos.z;
    btlUnitGetSphereWorldCenter(target, &targetCenter);
    {
        f32 targetHeight;
    height = unit->height * unit->scale;
    height = unitPoint.y + 0.15f * height;
    ratio = target->height * target->scale;
    targetHeight = targetCenter.y + 0.15f * ratio;
    height = height + targetHeight;
    radius = unit->stoppingDistance;
    radius += unit->sphereRadius * unit->scale;
    radius += target->sphereRadius * target->scale;
    targetCenter.y = 0.0f;
    unitPoint.y = 0.0f;
    direction.x = unit->moveTargetPos.x - targetCenter.x;
    direction.y = unit->moveTargetPos.y - unitPoint.y;
    direction.z = unit->moveTargetPos.z - targetCenter.z;
    RwV3dNormalize(&direction, &direction);
    targetHeight = 0.25f * radius;
    center.x = direction.x * targetHeight;
    center.y = direction.y * targetHeight;
    center.z = direction.z * targetHeight;
    center.x = targetCenter.x + center.x;
    center.y = targetCenter.y + center.y;
    center.z = targetCenter.z + center.z;
    {
        f32 halfHeight;
    halfHeight = 0.5f * height;
    center.y = halfHeight;
    eyeAdj = frames[0].pos;
    eyeAdj.y = height;
    camera->focus.radius =
        0.5f * unit->stoppingDistance;
    camera->focus.position = center;
    btlCameraLookAtQuat(&frames[1].rot, &eyeAdj, &center, &gBtlAxisY);
    height = radius;
    height += unit->sphereRadius * unit->scale;
    height += target->sphereRadius * target->scale;
    angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    if (angle > 0.5235988f)
    {
        ratio = 0.5235988f / angle;
        FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
        if (ratio <= 0.0f)
        {
            blended = frames[0].rot;
        }
        else if (1.0f <= ratio)
        {
            blended = frames[1].rot;
        }
        else
        {
            w1 = 1.0f - ratio;
            if (blend.flag == 0)
            {
                x = w1 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w1 = x + r * r2;
                x = ratio * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                ratio = x + r * r2;
            }
            blended.imag.x = blend.first.imag.x * w1;
            blended.imag.y = blend.first.imag.y * w1;
            blended.imag.z = blend.first.imag.z * w1;
            blended.imag.x = 0.0f + blended.imag.x + blend.second.imag.x * ratio;
            blended.imag.y = 0.0f + blended.imag.y + blend.second.imag.y * ratio;
            blended.imag.z = 0.0f + blended.imag.z + blend.second.imag.z * ratio;
            blended.real = blend.first.real * w1 + blend.second.real * ratio;
        }
        RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &blended);
        eyeAdj.x = eyeAdj.x + center.x;
        eyeAdj.y = eyeAdj.y + center.y;
        eyeAdj.z = eyeAdj.z + center.z;
        btlCameraLookAtQuat(&frames[1].rot, &eyeAdj, &center, &gBtlAxisY);
    }
    else if (angle < 0.08726646f)
    {
        RtQuatRotate(&frames[1].rot, &gBtlAxisY, 30.000002f, rwCOMBINEPOSTCONCAT);
    }
    if (height < 675.0f)
    {
        height = 675.0f;
    }
    dist = (1.5f * (0.5f * height)) /
           tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &frames[1].rot);
    direction.y = eyeAdj.y;
    RwV3dNormalize(&direction, &direction);
    angle = eyeAdj.x * direction.x +
            eyeAdj.y * direction.y +
            eyeAdj.z * direction.z;
    if (angle >= 0.0f)
    {
        selectedRadius = unit->sphereRadius * unit->scale;
        selectedCenter = unitPoint;
    }
    else
    {
        selectedRadius = target->sphereRadius * target->scale;
        selectedCenter = targetCenter;
    }
    candidate.x = targetCenter.x + direction.z * selectedRadius;
    candidate.y = center.y;
    candidate.z = targetCenter.z - direction.x * selectedRadius;
    sideDirection.x = candidate.x - center.x;
    sideDirection.y = candidate.y - center.y;
    sideDirection.z = candidate.z - center.z;
    RwV3dNormalize(&sideDirection, &sideDirection);
    dot = 0.0f +
          sideDirection.x * direction.x +
          sideDirection.y * direction.y +
          sideDirection.z * direction.z;
    if (fabsf(angle) > fabsf(dot) &&
        dot != 0.0f && angle != 0.0f)
    {
        horiz.x = center.x - selectedCenter.x;
        horiz.y = center.z - selectedCenter.z;
        sideLength = RwV2dLength(&horiz);
        candidate.y = center.y + halfHeight * sideLength / dist;
        candidate.x = selectedCenter.x + direction.z * selectedRadius;
        candidate.z = selectedCenter.z - direction.x * selectedRadius;
        btlCameraLookAtQuat(&rots[0], &candidate, &center, &gBtlAxisY);
        angle = btlTargetQuatAngle(&frames[0].rot, &rots[0]);
        candidate.x = selectedCenter.x - direction.z * selectedRadius;
        candidate.z = selectedCenter.z + direction.x * selectedRadius;
        btlCameraLookAtQuat(&rots[1], &candidate, &center, &gBtlAxisY);
        ratio = btlTargetQuatAngle(&frames[0].rot, &rots[1]);
        if (angle < ratio)
        {
            frames[1].rot = rots[0];
        }
        else
        {
            frames[1].rot = rots[1];
        }
        RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &frames[1].rot);
    }
    eyeAdj.x = eyeAdj.x * dist;
    eyeAdj.y = eyeAdj.y * dist;
    eyeAdj.z = eyeAdj.z * dist;
    sideOffset = dist * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    sideOffset = sideOffset * 0.21875f;
    horiz.x = eyeAdj.x;
    horiz.y = eyeAdj.z;
    RwV2dNormalize(&horiz, &horiz);
    center.x = 0.0f + center.x + horiz.y * sideOffset;
    center.z = 0.0f + center.z - horiz.x * sideOffset;
    frames[1].pos.x = center.x + eyeAdj.x;
    frames[1].pos.y = center.y + eyeAdj.y;
    frames[1].pos.z = center.z + eyeAdj.z;
    btlCameraClampOffsetToLimit(&frames[0], &frames[0].pos);
    btlCameraClampOffsetToLimit(&frames[1], &frames[1].pos);
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 2.0f);
    }
    }
}

// FUN_002a6ed0
void btlCameraUpdateStateMoveTarget(void)
{
}

/* Camera MOVE_TARGET_A init: variant of the move-to-target camera with action geometry set-up and its own key frames. */
// FUN_002a6ee0
void btlCameraInitStateMoveTargetA(BtlCamera* camera)
{
    RwV3d center1;
    RwV3d center2;
    RwV3d eyeBase;
    RwV3d sideDir;
    RwV3d dir;
    RwV3d pos;
    RwV2d eyePt;
    RwV2d out;
    RwV2d rayTo;
    RwV2d rayFrom;
    RwV2d horizontal[2];
    BtlCameraKeyFrame out2;
    BtlAction* action;
    BtlUnit* unit;
    BtlUnit* unit2;
    f32 len;
    f32 framingScale;
    f32 radius1;
    f32 radius2;
    f32 eyeZ;
    f32 eyeY;
    f32 t;
    f32 dot;
    f32 dot2;
    f32 lateralOffset;
    f32 radius;
    f32 ret;
    f32 dist;
    f32 cameraDistance;

    action = camera->action;
    unit = action->unit;
    unit2 = action->target.targetedActions[0]->unit;
    btlUnitGetSphereWorldCenter(unit, &center1);
    btlUnitGetSphereWorldCenter(unit2, &center2);
    radius1 = unit->sphereRadius * unit->scale;
    radius2 = unit2->sphereRadius * unit2->scale;
    dir.x = center1.x - center2.x;
    dir.y = center1.y - center2.y;
    dir.z = center1.z - center2.z;
    len = RwV3dNormalize(&dir, &dir);
    horizontal[1].x = camera->pose.pos.x - center1.x;
    horizontal[1].y = camera->pose.pos.z - center1.z;
    RwV2dNormalize(&horizontal[1], &horizontal[1]);
    t = 0.65f * len;
    sideDir.x = dir.x * t;
    sideDir.y = dir.y * t;
    sideDir.z = dir.z * t;
    sideDir.x += center2.x;
    sideDir.y += center2.y;
    sideDir.z += center2.z;
    horizontal[0].x = dir.x;
    horizontal[0].y = dir.z;
    dot = dir.x * horizontal[1].x + dir.z * horizontal[1].y;
    if (dot >= 0.0f)
    {
        eyeBase = center1;
        radius = unit->sphereRadius * unit->scale;
        lateralOffset = 2.5f * radius;
        framingScale = 2.25f;
        if (eyeBase.y < 125.0f)
        {
            eyeBase.y = 125.0f;
        }
    }
    else
    {
        unit = unit2;
        eyeBase = center2;
        radius = unit2->sphereRadius * unit2->scale;
        lateralOffset = 2.5f * radius;
        framingScale = 2.25f;
    }
    horizontal[0].x = dir.z;
    horizontal[0].y = -dir.x;
    eyeY = eyeBase.y;
    pos.y = 0.0f + eyeY + 0.1f * (unit->height * unit->scale);
    dot2 = horizontal[0].x * horizontal[1].x + horizontal[0].y * horizontal[1].y;
    if (dot2 >= 0.0f)
    {
        pos.x = eyeBase.x + horizontal[0].x * lateralOffset;
        eyeZ = eyeBase.z;
        pos.z = eyeZ - dir.x * lateralOffset;
    }
    else
    {
        pos.x = eyeBase.x - horizontal[0].x * lateralOffset;
        eyeZ = eyeBase.z;
        pos.z = eyeZ + dir.x * lateralOffset;
    }
    btlCameraLookAtQuat(&out2.rot, &pos, &sideDir, &gBtlAxisY);
    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &out2.rot);
    rayFrom.x = sideDir.x;
    rayFrom.y = sideDir.z;
    rayTo.x = pos.x;
    rayTo.y = pos.z;
    eyePt.x = eyeBase.x;
    eyePt.y = eyeZ;
    ret = btlTargetPointLineDistance(&rayFrom, &rayTo, &eyePt, &out);
    dist = 0.0f + ret + framingScale * (unit->sphereRadius * unit->scale);
    pos.x = out.x;
    pos.y = eyeY;
    pos.z = out.y;
    cameraDistance = dist / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    if (cameraDistance < 500.0f)
    {
        cameraDistance = 500.0f;
    }
    dir.x = dir.x * cameraDistance;
    dir.y = dir.y * cameraDistance;
    dir.z = dir.z * cameraDistance;
    out2.pos.x = pos.x + dir.x;
    out2.pos.y = pos.y + dir.y;
    out2.pos.z = pos.z + dir.z;
    if (out2.pos.y < 25.0f)
    {
        out2.pos.y = 25.0f;
    }
    btlCameraKeyFrameCopy2(&camera->pose, &out2);
    btlCameraInitStateAttackShort(camera);
    btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &camera->focus.position,
        0.5f * (radius2 + (len + radius1)), (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
    if (radius1 > radius2) {
        radius = radius1;
    } else {
        radius = radius2;
    }
    action = camera->action;
    btlCameraSetupActionGeometry(action, &center1, &center2, radius,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
}

// FUN_002a7380
void btlCameraUpdateStateMoveTargetA(void)
{
}

/* Camera MOVE_HOME init: builds the key frames of a unit moving back to its home position (look-at poses, angle to
 * the target, unit 0x0027f7c0). */
// FUN_002a7390
void btlCameraInitStateMoveHome(BtlCamera* camera)
{
    RwV2d horiz;
    RwV3d eyeAdj;
    RwV3d center;
    RtQuat blended;
    BtlCameraQuatBlend blend;
    BtlCameraKeyFrame frames[2];
    BtlUnit* unit;
    f32 height;
    f32 angle;
    f32 ratio;
    f32 w1;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;
    f32 dist;
    f32 sideOffset;

    unit = camera->action->unit;
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    btlUnitGetHomeAndFocus(unit, &center, 0, 0);
    height = unit->sphereCenter.y * unit->scale;
    height += 0.15f * (unit->height * unit->scale);
    center.y = height;
    eyeAdj = frames[0].pos;
    eyeAdj.y = height;
    btlCameraLookAtQuat(&frames[1].rot, &eyeAdj, &center, &gBtlAxisY);
    angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    if (angle > 0.5235988f)
    {
        ratio = 0.5235988f / angle;
        FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
        if (ratio <= 0.0f)
        {
            blended = frames[0].rot;
        }
        else if (1.0f <= ratio)
        {
            blended = frames[1].rot;
        }
        else
        {
            w1 = 1.0f - ratio;
            if (blend.flag == 0)
            {
                x = w1 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w1 = x + r * r2;
                x = ratio * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13C * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                ratio = x + r * r2;
            }
            blended.imag.x = blend.first.imag.x * w1;
            blended.imag.y = blend.first.imag.y * w1;
            blended.imag.z = blend.first.imag.z * w1;
            blended.imag.x = 0.0f + blended.imag.x + blend.second.imag.x * ratio;
            blended.imag.y = 0.0f + blended.imag.y + blend.second.imag.y * ratio;
            blended.imag.z = 0.0f + blended.imag.z + blend.second.imag.z * ratio;
            blended.real = blend.first.real * w1 + blend.second.real * ratio;
        }
        RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &blended);
        eyeAdj.x = eyeAdj.x + center.x;
        eyeAdj.y = eyeAdj.y + center.y;
        eyeAdj.z = eyeAdj.z + center.z;
        btlCameraLookAtQuat(&frames[1].rot, &eyeAdj, &center, &gBtlAxisY);
    }
    else if (angle < 0.08726646f)
    {
        RtQuatRotate(&frames[1].rot, &gBtlAxisY, 30.000002f, rwCOMBINEPOSTCONCAT);
    }
    RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &frames[1].rot);
    dist = 375 / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    eyeAdj.x = eyeAdj.x * dist;
    eyeAdj.y = eyeAdj.y * dist;
    eyeAdj.z = eyeAdj.z * dist;
    sideOffset = dist * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    sideOffset = sideOffset * 0.21875f;
    horiz.x = eyeAdj.x;
    horiz.y = eyeAdj.z;
    RwV2dNormalize(&horiz, &horiz);
    center.x = 0.0f + center.x + horiz.y * sideOffset;
    center.z = 0.0f + center.z - horiz.x * sideOffset;
    frames[1].pos.x = center.x + eyeAdj.x;
    frames[1].pos.y = center.y + eyeAdj.y;
    frames[1].pos.z = center.z + eyeAdj.z;
    if (frames[1].pos.y < 25.0f)
    {
        frames[1].pos.y = 25.0f;
    }
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 1.85f);
}

// FUN_002a7820
void btlCameraUpdateStateMoveHome(void)
{
}

/* Chooses the camera mode of a skill action (0, 1, 2 ...): considers boss gating (btlCameraHasSkillFramingException), movement commands,
 * target genus mask and the skill's target class. */
// FUN_002a7830
u32 btlCameraSelectMode(BtlCamera* camera)
{
    s16 commandId;
    u16 targetMask;

    commandId = (s16)camera->action->target.specificId;
    if (btlActionHasNoTargetClass(camera->action) != 0)
    {
        if (camera->action->target.targetedActions[0] == camera->action)
        {
            return 1;
        }
        if (btlCameraHasSkillFramingException(camera) != 0)
        {
            return 2;
        }
        if (btlSkillIsPhysical(commandId) == 0)
        {
            return 2;
        }
        if (camera->action->unit->genus == UNIT_GENUS_PC &&
            btlCommandIsMovement(camera->action->unit->personaUnit,
                        commandId, 1) == 0)
        {
            return 2;
        }
        return 4;
    }

    targetMask = btlTargetGetGenusMask(&camera->action->target);
    if ((targetMask & 3) == 3)
    {
        return 6;
    }
    if (camera->action->unit->genus == UNIT_GENUS_PC && (targetMask & 1) != 0)
    {
        if (btlActionTargetsMultipleOwnSide(camera->action) != 0)
        {
            return 6;
        }
        if (camera->action->target.targetedActions[0] == camera->action)
        {
            return 1;
        }
        if (btlSkillIsPhysical(commandId) != 0)
        {
            return 4;
        }
        return 2;
    }
    if (btlSkillIsPhysical(commandId) == 0)
    {
        return 3;
    }
    return 5;
}



/* Key-frame builder for a targeting shot: from the current pose, the acting unit's sphere centre and the group
 * bounds. The unit's persona becomes the camera animUnit in both framings; btlCameraPrefersSkillSideView /
 * btlCameraAllowsSkillSideView only select the raised framing (distance >= 1000, eye at 1.25 of the group height)
 * over the standard one (distance >= 1200). */
// FUN_002a79f0
void btlCameraFrameActionTargeting(BtlCamera* camera, s32 unused)
{
    f32 top;
    RwV3d unitCenter;
    RwV3d groupCenter;
    RwV3d eye;
    RwV3d direction;
    RwV3d delta;
    RwV3d focus;
    RwV3d branchGroundPoint;
    RwV2d horizontal;
    RwV3d groundPoint;
    RwMatrix matrix;
    BtlCameraKeyFrame frames[2];
    f32 groupRadius;
    f32 cameraDistance;
    f32 halfFov;
    f32 angleToRadians;
    f32 lateralOffset;
    f32 scale;
    f32 x;
    f32 y;
    f32 z;
    BtlUnit* unit;
    BtlUnit* persona;

    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    unit = camera->action->unit;
    btlUnitGetSphereWorldCenter(unit, &unitCenter);
    groupRadius = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 1, &groupCenter, &top, 0, 0);
    if (btlCameraPrefersSkillSideView(camera) != 0 || btlCameraAllowsSkillSideView(camera) != 0) {
        persona = unit->personaUnit;
        if (persona != 0) {
            btlUnitSetPersonaDrawFlag(persona, 0);
            camera->animUnit = unit->personaUnit;
            camera->animId = 1;
        }
        groupCenter.y = 0.75f * top;
        unitCenter.y = groupCenter.y;
        halfFov = 0.5f;
        angleToRadians = gBtlCameraFovDefault;
        cameraDistance = groupRadius / tanf(angleToRadians * (halfFov * camera->fovRad));
        if (cameraDistance < 1000.0f) cameraDistance = 1000.0f;
        if (groupCenter.x == unitCenter.x && groupCenter.z == unitCenter.z) {
            direction = gBtlAxisZ;
        } else {
            direction.x = groupCenter.x - unitCenter.x;
            direction.y = groupCenter.y - unitCenter.y;
            direction.z = groupCenter.z - unitCenter.z;
            RwV3dNormalize(&direction, &direction);
        }
        x = direction.x * groupRadius;
        direction.x = x;
        y = direction.y * groupRadius;
        direction.y = y;
        z = direction.z * groupRadius;
        direction.z = z;
        eye.x = groupCenter.x + x;
        eye.y = groupCenter.y + y;
        eye.z = groupCenter.z + z;
        eye.y = 1.25f * top;
    } else {
        persona = unit->personaUnit;
        if (persona != 0) {
            btlUnitSetPersonaDrawFlag(persona, 0);
            camera->animUnit = unit->personaUnit;
            camera->animId = 1;
        }
        groupCenter.y = 0.75f * top;
        unitCenter.y = groupCenter.y;
        halfFov = 0.5f;
        angleToRadians = gBtlCameraFovDefault;
        cameraDistance = groupRadius / tanf(angleToRadians * (halfFov * camera->fovRad));
        if (cameraDistance < 1200.0f) cameraDistance = 1200.0f;
        if (groupCenter.x == unitCenter.x && groupCenter.z == unitCenter.z) {
            direction = gBtlAxisZ;
        } else {
            direction.x = groupCenter.x - unitCenter.x;
            direction.y = groupCenter.y - unitCenter.y;
            direction.z = groupCenter.z - unitCenter.z;
            RwV3dNormalize(&direction, &direction);
        }
        x = direction.x * groupRadius;
        direction.x = x;
        y = direction.y * groupRadius;
        direction.y = y;
        z = direction.z * groupRadius;
        direction.z = z;
        eye.x = groupCenter.x + x;
        eye.y = groupCenter.y + y;
        eye.z = groupCenter.z + z;
        eye.y = gFldShadowViewScale * top;
        if (!(eye.y <= 200.0f)) eye.y = 200.0f;
        branchGroundPoint = eye;
        branchGroundPoint.y = groupCenter.y;
        delta.x = branchGroundPoint.x - groupCenter.x;
        delta.y = branchGroundPoint.y - groupCenter.y;
        delta.z = branchGroundPoint.z - groupCenter.z;
        scale = gBtlCameraFocusRatio * RwV3dNormalize(&delta, &delta);
        x = delta.x * scale;
        focus.x = x;
        y = delta.y * scale;
        focus.y = y;
        z = delta.z * scale;
        focus.z = z;
        focus.x = x + groupCenter.x;
        focus.y = y + groupCenter.y;
        focus.z = z + groupCenter.z;
    }
    groundPoint = eye;
    groundPoint.y = groupCenter.y;
    delta.x = groundPoint.x - groupCenter.x;
    delta.y = groundPoint.y - groupCenter.y;
    delta.z = groundPoint.z - groupCenter.z;
    scale = gBtlCameraFocusRatio * RwV3dNormalize(&delta, &delta);
    x = delta.x * scale;
    focus.x = x;
    y = delta.y * scale;
    focus.y = y;
    z = delta.z * scale;
    focus.z = z;
    focus.x = x + groupCenter.x;
    focus.y = y + groupCenter.y;
    focus.z = z + groupCenter.z;
    btlCameraLookAtQuat(&frames[1].rot, &eye, &focus, &gBtlAxisY);
    direction.x = eye.x - focus.x;
    direction.y = eye.y - focus.y;
    direction.z = eye.z - focus.z;
    RwV3dNormalize(&direction, &direction);
    lateralOffset = cameraDistance * tanf(angleToRadians * (halfFov * camera->fovRad));
    lateralOffset *= 0.21875f;
    horizontal.x = direction.x;
    horizontal.y = direction.z;
    RwV2dNormalize(&horizontal, &horizontal);
    focus.x = focus.x + horizontal.y * lateralOffset;
    focus.z = focus.z - horizontal.x * lateralOffset;
    x = direction.x * cameraDistance;
    delta.x = x;
    y = direction.y * cameraDistance;
    delta.y = y;
    z = direction.z * cameraDistance;
    delta.z = z;
    frames[1].pos.x = focus.x + x;
    frames[1].pos.y = focus.y + y;
    frames[1].pos.z = focus.z + z;
    if (effMiscRand(NULL) & 1) {
        RwMatrixRotate(&matrix, &gBtlAxisY, -30.0f, rwCOMBINEREPLACE);
    } else {
        RwMatrixRotate(&matrix, &gBtlAxisY, 30.0f, rwCOMBINEREPLACE);
    }
    RwV3dTransformVector(&delta, &direction, &matrix);
    x = delta.x * cameraDistance;
    delta.x = x;
    y = delta.y * cameraDistance;
    delta.y = y;
    z = delta.z * cameraDistance;
    delta.z = z;
    frames[0].pos.x = focus.x + x;
    frames[0].pos.y = focus.y + y;
    frames[0].pos.z = focus.z + z;
    btlCameraLookAtQuat(&frames[0].rot, &frames[0], &focus, &gBtlAxisY);
    mdlEffectStartCrossfade(0xc);
    btlCameraClampOffsetToLimit(&frames[0], &frames[0].pos);
    btlCameraClampOffsetToLimit(&frames[1], &frames[1].pos);
    if (frames[0].pos.y < 25.0f) frames[0].pos.y = 25.0f;
    if (frames[1].pos.y < 25.0f) frames[1].pos.y = 25.0f;
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 10.0f);
}

/* measured: btlCameraFrameActionPersona 11 words -> 0 with opt_lifetimes on and the second distance held in `f` (the first of its two lengths) instead of
 * its own local: `f` then has several webs and b210 numbers the later webs after the shared temporaries (matching-levers F.10/F.14), which is what
 * colours the second distance `$f20` before the re-read midpoint values; a separate local stays one web numbered with the declared locals. The
 * second length of the pair is its own local (`topLength`); `f` is reused by the persona-only arm too. */
#pragma push
#pragma opt_lifetimes on
/* Build a 2.5-second shot. Even items and fusion spells require personaUnit but frame the actor. Otherwise bit 0
 * of the Persona's character flags selects a Persona end view (draw flag 1) over a joint view (0). Zero
 * distinctPoses holds the end pose; notify requests a crossfade. */
// FUN_002a8150
void btlCameraFrameActionPersona(BtlCamera* camera, int notify, int distinctPoses)
{
    RwV3d mid;
    RwV3d center1;
    RwV3d center2;
    RwV3d cand;
    RwV3d dir;
    RwV3d fwd;
    RwV3d base;
    RwV2d horizontal;
    RwV3d anchorB;
    RwV3d anchorC;
    RwV2d axes[2];
    RwMatrix matrix;
    BtlCameraKeyFrame frames[2];
    f32 reach;
    f32 radius2;
    f32 distance;
    f32 offset;
    f32 viewDistance;
    f32 radius1;
    f32 dot;
    f32 top1;
    f32 f;
    f32 top2;
    f32 half;
    f32 startOffset;
    f32 distance1;
    f32 topLength;
    BtlUnit* persona;
    BtlUnit* unit;
    s32 fixedView;

    if (btlCameraActionIsItem(camera) != 0 || btlCameraIsFusionSpell(camera) != 0)
    {
        fixedView = 1;
    }
    else
    {
        fixedView = 0;
    }
    unit = camera->action->unit;
    persona = unit->personaUnit;
    btlUnitGetSphereWorldCenter(unit, &center1);
    btlUnitGetSphereWorldCenter(persona, &center2);
    top1 = center1.y + 0.5f * (unit->height * unit->scale);
    top2 = center2.y + 0.5f * (persona->height * persona->scale);
    radius1 = unit->sphereRadius * unit->scale;
    radius2 = persona->sphereRadius * persona->scale;
    if (fixedView != 0 || (gBtlCharRecords[persona->charId].flags & 1) == 0)
    {
        if (fixedView == 0)
        {
            btlUnitSetPersonaDrawFlag(persona, 0);
            mid.x = center1.x + center2.x;
            mid.y = center1.y + center2.y;
            mid.z = center1.z + center2.z;
            mid.x = mid.x * 0.5f;
            mid.y = mid.y * 0.5f;
            mid.z = mid.z * 0.5f;
            dir.x = center1.x - mid.x;
            dir.y = center1.y - mid.y;
            dir.z = center1.z - mid.z;
            f = RwV3dLength(&dir);
            distance1 = f + radius1;
            cand = center1;
            cand.y = top1;
            dir.x = cand.x - mid.x;
            dir.y = cand.y - mid.y;
            dir.z = cand.z - mid.z;
            f = RwV3dLength(&dir);
            distance1 = (distance1 > f) ? distance1 : f;
            dir.x = center2.x - mid.x;
            dir.y = center2.y - mid.y;
            dir.z = center2.z - mid.z;
            f = RwV3dLength(&dir);
            f = f + radius2;
            cand = center2;
            cand.y = top2;
            dir.x = cand.x - mid.x;
            dir.y = cand.y - mid.y;
            dir.z = cand.z - mid.z;
            topLength = RwV3dLength(&dir);
            f = (f > topLength) ? f : topLength;
            base = mid;
            distance1 = (distance1 > f) ? distance1 : f;
            reach = distance1;
            reach *= 1.75f;
        }
        else
        {
            anchorB = center1;
            mid = anchorB;
            base = anchorB;
            top2 = 1.0f + top1;
            reach = 5.5f * radius1;
        }
        axes[1].x = camera->pose.pos.x - base.x;
        axes[1].y = camera->pose.pos.z - base.z;
        RwV2dNormalize(&axes[1], &axes[1]);
        RtQuatTransformVectors(&fwd, &gBtlAxisZ, 1, &unit->rot);
        axes[0].x = fwd.z;
        axes[0].y = -fwd.x;
        RwV2dNormalize(&axes[0], &axes[0]);
        dot = axes[0].x * axes[1].x + axes[0].y * axes[1].y;
        if (!(dot < 0.0f))
        {
            RwMatrixRotate(&matrix, &gBtlAxisY, 37.5f, rwCOMBINEREPLACE);
        }
        else
        {
            RwMatrixRotate(&matrix, &gBtlAxisY, -37.5f, rwCOMBINEREPLACE);
        }
        RwV3dTransformVector(&dir, &fwd, &matrix);
        dir.x = dir.x * reach;
        dir.y = dir.y * reach;
        dir.z = dir.z * reach;
        cand.x = dir.x + mid.x;
        cand.y = dir.y + mid.y;
        cand.z = dir.z + mid.z;
        if (top1 < top2)
        {
            cand.y = 0.9f * top2;
        }
        dir.x = cand.x - base.x;
        dir.y = cand.y - base.y;
        dir.z = cand.z - base.z;
        RwV3dNormalize(&dir, &dir);
        btlCameraLookAtQuat(&frames[1].rot, &cand, &base, &gBtlAxisY);
        distance = reach / tanf(1.2f * (0.5f * camera->fovRad));
        offset = distance * tanf(1.2f * (0.5f * camera->fovRad));
        offset = offset * 0.21875f;
        horizontal.x = dir.x;
        horizontal.y = dir.z;
        RwV2dNormalize(&horizontal, &horizontal);
        base.x = 0.0f + base.x + horizontal.y * offset;
        base.z = 0.0f + base.z - horizontal.x * offset;
        cand.x = dir.x * distance;
        cand.y = dir.y * distance;
        cand.z = dir.z * distance;
        frames[1].pos.x = base.x + cand.x;
        frames[1].pos.y = base.y + cand.y;
        frames[1].pos.z = base.z + cand.z;
        if (!(dot < 0.0f))
        {
            RwMatrixRotate(&matrix, &gBtlAxisY, 70.0f, rwCOMBINEREPLACE);
        }
        else
        {
            RwMatrixRotate(&matrix, &gBtlAxisY, -70.0f, rwCOMBINEREPLACE);
        }
        RwV3dTransformVector(&dir, &fwd, &matrix);
        dir.x = dir.x * reach;
        dir.y = dir.y * reach;
        dir.z = dir.z * reach;
        cand.x = dir.x + mid.x;
        cand.y = dir.y + mid.y;
        cand.z = dir.z + mid.z;
        if (top1 < top2)
        {
            cand.y = 0.9f * top2;
        }
        dir.x = cand.x - base.x;
        dir.y = cand.y - base.y;
        dir.z = cand.z - base.z;
        RwV3dNormalize(&dir, &dir);
        base = mid;
        btlCameraLookAtQuat(&frames[0].rot, &cand, &base, &gBtlAxisY);
        startOffset = distance * tanf(1.2f * (0.5f * camera->fovRad));
        startOffset = startOffset * 0.21875f;
        horizontal.x = dir.x;
        horizontal.y = dir.z;
        RwV2dNormalize(&horizontal, &horizontal);
        base.x = 0.0f + base.x + horizontal.y * startOffset;
        base.z = 0.0f + base.z - horizontal.x * startOffset;
        cand.x = dir.x * distance;
        cand.y = dir.y * distance;
        cand.z = dir.z * distance;
        frames[0].pos.x = base.x + cand.x;
        frames[0].pos.y = base.y + cand.y;
        frames[0].pos.z = base.z + cand.z;
    }
    else
    {
        btlUnitSetPersonaDrawFlag(persona, 1);
        anchorC = center2;
        mid = anchorC;
        mid.y = 0.25f * top2;
        base = anchorC;
        base.y = 0.325f * top2;
        RtQuatTransformVectors(&fwd, &gBtlAxisZ, 1, &unit->rot);
        dir.x = fwd.x * radius2;
        dir.y = fwd.y * radius2;
        dir.z = fwd.z * radius2;
        cand.x = dir.x + mid.x;
        cand.y = dir.y + mid.y;
        cand.z = dir.z + mid.z;
        cand.y = 0.8f * mid.y;
        dir.x = cand.x - base.x;
        dir.y = cand.y - base.y;
        dir.z = cand.z - base.z;
        RwV3dNormalize(&dir, &dir);
        btlCameraLookAtQuat(&frames[1].rot, &cand, &base, &gBtlAxisY);
        half = 0.5f * top2;
        if (radius2 > half)
        {
            viewDistance = (1.25f * radius2) / tanf(1.2f * (0.5f * camera->fovRad));
        }
        else
        {
            viewDistance = (1.25f * half) / tanf(0.5f * camera->fovRad);
        }
        if (viewDistance - radius2 < 375)
        {
            viewDistance = 375 + radius2;
        }
        cand.x = dir.x * viewDistance;
        cand.y = dir.y * viewDistance;
        cand.z = dir.z * viewDistance;
        frames[1].pos.x = base.x + cand.x;
        frames[1].pos.y = base.y + cand.y;
        frames[1].pos.z = base.z + cand.z;
        base = center1;
        base.y = top1;
        dir.x = fwd.x * radius2;
        dir.y = fwd.y * radius2;
        dir.z = fwd.z * radius2;
        cand.x = dir.x + base.x;
        cand.y = dir.y + base.y;
        cand.z = dir.z + base.z;
        btlCameraLookAtQuat(&frames[0].rot, &cand, &base, &gBtlAxisY);
        f = 0.4f * viewDistance;
        cand.x = fwd.x * f;
        cand.y = fwd.y * f;
        cand.z = fwd.z * f;
        frames[0].pos.x = base.x + cand.x;
        frames[0].pos.y = base.y + cand.y;
        frames[0].pos.z = base.z + cand.z;
    }
    if (frames[0].pos.y < 25.0f)
    {
        frames[0].pos.y = 25.0f;
    }
    if (frames[1].pos.y < 25.0f)
    {
        frames[1].pos.y = 25.0f;
    }
    if (distinctPoses == 0)
    {
        frames[0].pos = frames[1].pos;
        frames[0].rot = frames[1].rot;
    }
    btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 2.5f);
    if (notify != 0)
    {
        mdlEffectStartCrossfade(0xc);
    }
}
#pragma pop

/* Frames the whole group for the SKILL_EXEC_PS camera: group sphere lengths, look-at poses and two key frames;
 * `suppressEffects` skips the model effect crossfade. */
// FUN_002a8d20
void btlCameraFrameActionAll(BtlCamera* camera, u32 suppressEffects)
{
    RwV3d midpoint;
    RwV3d center1;
    RwV3d center2;
    RwV3d candidate;
    RwV3d direction;
    RwV3d transformed;
    RwV3d base;
    f32 work[14];
    BtlUnit* unit;
    BtlUnit* persona;
    f32 radius1;
    f32 radius2;
    f32 height1;
    f32 height2;
    f32 distance1;
    f32 distance2;
    f32 halfHeight;
    f32 scale;
    f32 f;

    unit = camera->action->unit;
    persona = unit->personaUnit;
    btlUnitGetSphereWorldCenter(unit, &center1);
    btlUnitGetSphereWorldCenter(persona, &center2);
    height1 = unit->height * unit->scale;
    height1 = center1.y + 0.5f * height1;
    height2 = persona->height * persona->scale;
    height2 = center2.y + 0.5f * height2;
    radius1 = unit->sphereRadius * unit->scale;
    radius2 = persona->sphereRadius * persona->scale;
    if ((gBtlCharRecords[persona->charId].flags & 1) == 0)
    {
        btlUnitSetPersonaDrawFlag(persona, 0);
        midpoint.x = center1.x + center2.x;
        midpoint.y = center1.y + center2.y;
        midpoint.z = center1.z + center2.z;
        midpoint.x = midpoint.x * 0.5f;
        midpoint.y = midpoint.y * 0.5f;
        midpoint.z = midpoint.z * 0.5f;
        direction.x = center1.x - midpoint.x;
        direction.y = center1.y - midpoint.y;
        direction.z = center1.z - midpoint.z;
        f = RwV3dLength(&direction);
        distance1 = f + radius1;
        candidate = center1;
        candidate.y = height1;
        direction.x = candidate.x - midpoint.x;
        direction.y = candidate.y - midpoint.y;
        direction.z = candidate.z - midpoint.z;
        f = RwV3dLength(&direction);
        distance1 = (distance1 > f) ? distance1 : f;
        direction.x = center2.x - midpoint.x;
        direction.y = center2.y - midpoint.y;
        direction.z = center2.z - midpoint.z;
        f = RwV3dLength(&direction);
        distance2 = f + radius2;
        candidate = center2;
        candidate.y = height2;
        direction.x = candidate.x - midpoint.x;
        direction.y = candidate.y - midpoint.y;
        direction.z = candidate.z - midpoint.z;
        f = RwV3dLength(&direction);
        distance2 = (distance2 > f) ? distance2 : f;
        base = midpoint;
        if (height1 < height2) halfHeight = 0.8f * height2;
        else halfHeight = 0.8f * height1;
        base.y = halfHeight;
        distance1 = (distance1 > distance2) ? distance1 : distance2;
        scale = distance1 * gSflPanelSecondaryScale;
        RtQuatTransformVectors(&transformed, &gBtlAxisZ, 1, &unit->rot);
        direction.x = transformed.x * scale;
        direction.y = transformed.y * scale;
        direction.z = transformed.z * scale;
        candidate.x = direction.x + midpoint.x;
        candidate.y = direction.y + midpoint.y;
        candidate.z = direction.z + midpoint.z;
        if (height1 < height2) halfHeight = 0.5f * height2;
        else halfHeight = 0.5f * height1;
        candidate.y = halfHeight;
        direction.x = candidate.x - base.x;
        direction.y = candidate.y - base.y;
        direction.z = candidate.z - base.z;
        RwV3dNormalize(&direction, &direction);
        btlCameraLookAtQuat((work + 10), &candidate, &base, &gBtlAxisY);
        radius1 = scale / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        candidate.x = direction.x * radius1;
        candidate.y = direction.y * radius1;
        candidate.z = direction.z * radius1;
        work[7] = base.x + candidate.x;
        work[8] = base.y + candidate.y;
        work[9] = base.z + candidate.z;
        base = center1;
        f = 0.75f * height1;
        base.y = f;
        direction.x = transformed.x * radius2;
        direction.y = transformed.y * radius2;
        direction.z = transformed.z * radius2;
        candidate.x = direction.x + base.x;
        candidate.y = direction.y + base.y;
        candidate.z = direction.z + base.z;
        btlCameraLookAtQuat((work + 3), &candidate, &base, &gBtlAxisY);
        f = 0.75f * radius1;
        candidate.x = transformed.x * f;
        candidate.y = transformed.y * f;
        candidate.z = transformed.z * f;
        work[0] = base.x + candidate.x;
        work[1] = base.y + candidate.y;
        work[2] = base.z + candidate.z;
    }
    else
    {
        btlUnitSetPersonaDrawFlag(persona, 1);
        midpoint = center2;
        midpoint.y = 0.4f * height2;
        base = center2;
        base.y = 0.45f * height2;
        RtQuatTransformVectors(&transformed, &gBtlAxisZ, 1, &unit->rot);
        direction.x = transformed.x * radius2;
        direction.y = transformed.y * radius2;
        direction.z = transformed.z * radius2;
        candidate.x = direction.x + midpoint.x;
        candidate.y = direction.y + midpoint.y;
        candidate.z = direction.z + midpoint.z;
        candidate.y = 0.8f * midpoint.y;
        direction.x = candidate.x - base.x;
        direction.y = candidate.y - base.y;
        direction.z = candidate.z - base.z;
        RwV3dNormalize(&direction, &direction);
        btlCameraLookAtQuat((work + 10), &candidate, &base, &gBtlAxisY);
        halfHeight = 0.5f * height2;
        if (radius2 > halfHeight)
            radius1 = (1.25f * radius2) /
                      tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        else
            radius1 = (1.25f * halfHeight) /
                      tanf(0.5f * camera->fovRad);
        if (radius1 - radius2 < 350.0f) radius1 = 350.0f + radius2;
        candidate.x = direction.x * radius1;
        candidate.y = direction.y * radius1;
        candidate.z = direction.z * radius1;
        work[7] = base.x + candidate.x;
        work[8] = base.y + candidate.y;
        work[9] = base.z + candidate.z;
        base = center1;
        base.y = height1;
        direction.x = transformed.x * radius2;
        direction.y = transformed.y * radius2;
        direction.z = transformed.z * radius2;
        candidate.x = direction.x + base.x;
        candidate.y = direction.y + base.y;
        candidate.z = direction.z + base.z;
        btlCameraLookAtQuat((work + 3), &candidate, &base, &gBtlAxisY);
        f = 0.6f * radius1;
        candidate.x = transformed.x * f;
        candidate.y = transformed.y * f;
        candidate.z = transformed.z * f;
        work[0] = base.x + candidate.x;
        work[1] = base.y + candidate.y;
        work[2] = base.z + candidate.z;
    }
    if (work[1] < 25.0f) work[1] = 25.0f;
    if (work[8] < 25.0f) work[8] = 25.0f;
    btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
    btlMainCurveSetPoses(&camera->curve, (BtlCameraKeyFrame *)work, (BtlCameraKeyFrame *)(work + 7), 1);
    btlCameraSetCurveDuration(camera, 2.0f);
    if (suppressEffects != 0) mdlEffectStartCrossfade(0xc);
}

/* Key-frame builder framing the action's result: the actor, the first target and the persona resource, with an
 * alternate mode for item actions and fusion spells and a stationary-boss mode (btlBossActionIsStationary). */
// FUN_002A95D0
void btlCameraFrameActionResult(BtlCamera* camera, int notify, int distinctPoses)
{
    RwV3d unitCenter;
    RwV3d targetCenter;
    RwV3d resourceCenter;
    RwV3d snapshotCenter;
    RwV3d focus;
    RwV3d direction;
    RwV3d eye;
    RwV3d savedDirection;
    RwV2d projectedCenter;
    RwV2d projection;
    RwV2d horizontal;
    struct {
        RwV2d sideDirection;
        RwV2d cameraHorizontal;
        RwV2d focus;
        RwV2d eye;
    } plane;
    BtlCameraKeyFrame frames[2];
    BtlAction* action;
    BtlUnit* target;
    BtlUnit* resource;
    BtlUnit* unit;
    s32 resourceMode;
    s32 alternateMode;
    s32 forceSide;
    f32 centerDistance;
    f32 frameRadius;
    f32 actorTop;
    f32 targetTop;
    f32 resourceTop;
    f32 extentScale;
    f32 radiusScale;
    f32 sideDot;
    f32 lineDistance;

    action = camera->action;
    unit = action->unit;
    target = action->target.targetedActions[0]->unit;
    resource = unit->personaUnit;
    extentScale = 1.0f;
    resourceMode = btlBossActionIsStationary(action, resource) != 0;
    if (btlCameraActionIsItem(camera) != 0 || btlCameraIsFusionSpell(camera) != 0) {
        alternateMode = 1;
    } else {
        alternateMode = 0;
    }
    btlUnitGetSphereWorldCenter(unit, &unitCenter);
    btlUnitGetSphereWorldCenter(resource, &resourceCenter);
    actorTop = unitCenter.y + 0.5f * (unit->height * unit->scale);
    resourceTop = resourceCenter.y + 0.5f * (resource->height * resource->scale);
    if ((resourceMode == 0) && (actorTop < resourceTop) && (alternateMode == 0)) {
        unitCenter.y = 0.25f * (actorTop + resourceTop);
        actorTop = resourceTop;
    }
    frameRadius = unit->sphereRadius * unit->scale;
    {
        f32 resourceRadius = resource->sphereRadius * resource->scale;
        if ((resourceMode == 0) && (frameRadius < resourceRadius) && (alternateMode == 0)) {
            frameRadius = resourceRadius;
        }
    }
    if (frameRadius < 50.0f) frameRadius = 50.0f;
    btlUnitGetSphereWorldCenter(target, &targetCenter);
    {
        targetTop = targetCenter.y + 0.5f * (target->height * target->scale);
        if (!(targetTop < 450.0f)) {
            targetCenter.y = targetCenter.y - 0.3f * (target->height * target->scale);
            targetTop = 450.0f;
        }
    }
    forceSide = btlCameraPrefersSkillSideView(camera);
    if ((alternateMode == 0) && (forceSide == 0) && ((gBtlCharRecords[resource->charId].flags & 1) != 0)) {
        if (resourceTop < (f32)0x2EE) {
            unitCenter.y = 0.65f * resourceTop;
        } else {
            unitCenter.y = 0.55f * resourceTop;
        }
        targetCenter.y = 0.15f * targetTop;
        extentScale = 1.5f;
    }
    direction.x = unitCenter.x - targetCenter.x;
    direction.y = unitCenter.y - targetCenter.y;
    direction.z = unitCenter.z - targetCenter.z;
    centerDistance = RwV3dNormalize(&direction, &direction);
    {
        f32 focusScale = gBtlCameraFocusRatio * centerDistance;
        focus.x = direction.x * focusScale;
        focus.y = direction.y * focusScale;
        focus.z = direction.z * focusScale;
        focus.x = focus.x + targetCenter.x;
        focus.y = focus.y + targetCenter.y;
        focus.z = focus.z + targetCenter.z;
    }
    plane.cameraHorizontal.x = camera->pose.pos.x - focus.x;
    plane.cameraHorizontal.y = camera->pose.pos.z - focus.z;
    RwV2dNormalize(&plane.cameraHorizontal, &plane.cameraHorizontal);
    if ((forceSide != 0) || (((effMiscRand(NULL) & 1) != 0) && (btlCameraAllowsSkillSideView(camera) != 0))) {
        f32 sideRadius;
        f32 targetHeightProduct;
        btlUnitSetPersonaDrawFlag(resource, 1);
        camera->animUnit = resource;
        camera->animId = 0;
        unit = target;
        snapshotCenter = unitCenter;
        sideRadius = 2.25f * frameRadius;
        radiusScale = 1.35f * extentScale;
        plane.sideDirection.x = direction.z;
        plane.sideDirection.y = -direction.x;
        sideDot = plane.sideDirection.x * plane.cameraHorizontal.x + plane.sideDirection.y * plane.cameraHorizontal.y;
        if (actorTop < targetTop) {
            eye.y = snapshotCenter.y + 0.1f * actorTop;
        } else {
            eye.y = snapshotCenter.y - 0.1f * actorTop;
        }
        if (!(sideDot < 0.0f)) {
            eye.x = snapshotCenter.x + direction.z * sideRadius;
            eye.z = snapshotCenter.z - direction.x * sideRadius;
        } else {
            eye.x = snapshotCenter.x - direction.z * sideRadius;
            eye.z = snapshotCenter.z + direction.x * sideRadius;
            {
                f32 halfDistance = 0.5f * centerDistance;
                focus.x = direction.x * halfDistance;
                focus.y = direction.y * halfDistance;
                focus.z = direction.z * halfDistance;
                focus.x = focus.x + targetCenter.x;
                focus.y = focus.y + targetCenter.y;
                focus.z = focus.z + targetCenter.z;
            }
        }
        targetHeightProduct = target->height * target->scale;
        focus.y = focus.y + 0.1f * targetHeightProduct;
        btlCameraLookAtQuat(&frames[0].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[0].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = snapshotCenter.x;
        projectedCenter.y = snapshotCenter.z;
        lineDistance = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        extentScale = lineDistance + frameRadius * radiusScale;
        eye.x = projection.x;
        eye.y = snapshotCenter.y + 0.25f * actorTop;
        eye.z = projection.y;
        extentScale = extentScale / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        direction.x = direction.x * extentScale;
        direction.y = direction.y * extentScale;
        direction.z = direction.z * extentScale;
        if (sideDot < 0.0f) {
            extentScale = extentScale * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
            extentScale *= 0.21875f;
            extentScale *= 1.25f;
            horizontal.x = direction.x;
            horizontal.y = direction.z;
            RwV2dNormalize(&horizontal, &horizontal);
            eye.x = eye.x + horizontal.y * extentScale;
            eye.z = eye.z - horizontal.x * extentScale;
        }
        frames[1].rot = frames[0].rot;
        frames[1].pos.x = eye.x + direction.x;
        frames[1].pos.y = eye.y + direction.y;
        frames[1].pos.z = eye.z + direction.z;
        if (frames[1].pos.y < 25.0f) {
            frames[1].pos.y = 25.0f;
        }
        eye.y = eye.y - 0.15f * actorTop;
        frames[0].pos.x = eye.x + direction.x;
        frames[0].pos.y = eye.y + direction.y;
        frames[0].pos.z = eye.z + direction.z;
        if (frames[0].pos.y < 25.0f) {
            frames[0].pos.y = 25.0f;
        }
        extentScale = 3.0f;
    } else {
        f32 targetRadius;
        f32 targetExtent;
        f32 sideDot;
        if ((gBtlCharRecords[resource->charId].flags & 1) == 0) {
            btlUnitSetPersonaDrawFlag(resource, 0);
        } else {
            btlUnitSetPersonaDrawFlag(resource, 1);
        }
        camera->animUnit = resource;
        camera->animId = 1;
        snapshotCenter = targetCenter;
        targetRadius = 1.25f * (target->sphereRadius * target->scale);
        targetExtent = 1.5f * extentScale;
        if (snapshotCenter.y < 125.0f) {
            snapshotCenter.y = 125.0f;
        }
        plane.sideDirection.x = direction.z;
        plane.sideDirection.y = -direction.x;
        sideDot = plane.sideDirection.x * plane.cameraHorizontal.x + plane.sideDirection.y * plane.cameraHorizontal.y;
        eye.y = snapshotCenter.y;
        if (!(sideDot < 0.0f)) {
            eye.x = snapshotCenter.x + direction.z * targetRadius;
            eye.z = snapshotCenter.z - direction.x * targetRadius;
            savedDirection = direction;
        } else {
            eye.x = snapshotCenter.x - direction.z * targetRadius;
            eye.z = snapshotCenter.z + direction.x * targetRadius;
        }
        btlCameraLookAtQuat(&frames[0].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[0].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = snapshotCenter.x;
        projectedCenter.y = snapshotCenter.z;
        lineDistance = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        targetExtent = lineDistance + targetExtent * (target->sphereRadius * target->scale);
        eye.x = projection.x;
        eye.y = snapshotCenter.y;
        eye.z = projection.y;
        {
            f32 cameraDistance = targetExtent / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
            if (cameraDistance < (f32)0x226) {
                cameraDistance = (f32)0x226;
            }
            direction.x = direction.x * cameraDistance;
            direction.y = direction.y * cameraDistance;
            direction.z = direction.z * cameraDistance;
        }
        if (!(sideDot < 0.0f)) {
            f32 targetHalfRadius = 0.5f * (target->sphereRadius * target->scale);
            eye.x = eye.x - savedDirection.z * targetHalfRadius;
            eye.z = eye.z + savedDirection.x * targetHalfRadius;
        }
        frames[0].pos.x = eye.x + direction.x;
        frames[0].pos.y = eye.y + direction.y;
        frames[0].pos.z = eye.z + direction.z;
        frames[1].rot = frames[0].rot;
        frames[1].pos = frames[0].pos;
        direction.x = unitCenter.x - frames[1].pos.x;
        direction.y = unitCenter.y - frames[1].pos.y;
        direction.z = unitCenter.z - frames[1].pos.z;
        centerDistance = RwV3dNormalize(&direction, &direction);
        btlUnitGetSphereWorldCenter(unit, &snapshotCenter);
        snapshotCenter.y = snapshotCenter.y + 0.25f * (unit->height * unit->scale);
        btlCameraLookAtQuat(&frames[0].rot, &frames[1].pos, &snapshotCenter, &gBtlAxisY);
        {
            f32 approachScale = 0.4f * centerDistance;
            direction.x = direction.x * approachScale;
            direction.y = direction.y * approachScale;
            direction.z = direction.z * approachScale;
            frames[0].pos.x = frames[1].pos.x + direction.x;
            frames[0].pos.y = frames[1].pos.y + direction.y;
            frames[0].pos.z = frames[1].pos.z + direction.z;
        }
        if (frames[0].pos.y < 25.0f) {
            frames[0].pos.y = 25.0f;
        }
        if (frames[1].pos.y < 25.0f) {
            frames[1].pos.y = 25.0f;
        }
        extentScale = 2.25f;
    }
    if (distinctPoses == 0) {
        frames[0].pos = frames[1].pos;
        frames[0].rot = frames[1].rot;
    }
    btlCameraSetupActionGeometry(camera->action, &unit->pos, &frames[0].pos, 50.0f,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, extentScale);
    if (notify != 0) {
        mdlEffectStartCrossfade(0xc);
    }
}



/* Retail camera recovery for the 0x2b02xx-0x2b8cxx slice.  The bodies below
 * retain the complete branch/data flow recovered from the executable; all
 * entries remain NONMATCHING until instruction scheduling is cleaned up. */
typedef u8 undefined1;
typedef u64 undefined8;
typedef void undefined;

#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern void btlMainCurveSetFourPoses(BtlCamera* camera, BtlCameraKeyFrame* first,
                         BtlCameraKeyFrame* second, BtlCameraKeyFrame* third,
                         BtlCameraKeyFrame* fourth, int mode);
/* Broad K&R declarations preserve this function's retail call ABI; typed callers below narrow them locally. */
/* RtQuatTransformVectors is declared by rtquat.h */
extern BtlCameraSeqTable gBtlAttackDownCameraScriptYukari[];
// Provisional name: 'A' stands for variant 1 of the weapon attack variant selector, whose meaning (a held-weapon type of the unit) is not named
extern BtlCameraSeqTable gBtlAttackDownCameraScriptAigisA[];
// Provisional name: 'B' stands for variant 2 of the weapon attack variant selector, whose meaning is not named
extern BtlCameraSeqTable gBtlAttackDownCameraScriptAigisB[];
// Provisional name: 'C' stands for variant 3 of the weapon attack variant selector, whose meaning is not named
extern BtlCameraSeqTable gBtlAttackDownCameraScriptAigisC[];
extern BtlCameraSeqTable gBtlAttackDownCameraScriptMitsuru[];
extern BtlCameraSeqTable gBtlAttackDownCameraScriptJunpei[];
extern BtlCameraSeqTable gBtlAttackDownCameraScriptAkihiko[];
extern BtlCameraSeqTable gBtlAttackDownCameraScriptKen[];
extern BtlCameraSeqTable gBtlAttackDownCameraScriptShinjiroMetis[];
extern BtlCameraSeqTable gBtlAttackDownCameraScriptKoromaru[];
extern RwV3d gBtlAssistCameraPhase1StartPos;
extern f32 gBtlAssistCameraPhase2StartPos[3];
extern RwV3d gBtlAssistCameraPhase1EndPos;
extern RwV3d gBtlAssistCameraPhase2EndPos;
extern u8 gBtlAssistCameraPhase1StartLook[];
extern u8 gBtlAssistCameraPhase2StartLook[];
extern u8 gBtlAssistCameraPhase1EndLook[];
extern u8 gBtlAssistCameraPhase2EndLook[];
extern u32 btlCameraAttackDownPApplyEntry(BtlCamera* camera, struct B64CameraWork* work);
u32 btlCameraIsEnabled(B64CameraWork* work);





/* Removing this loses btlFormationSelectEnemyEntry (MATCH nd0 -> MISMATCH nd81) - measured W161. */






#pragma opt_dead_assignments reset
#pragma opt_lifetimes reset
/* W367 measured: opt_propagation off nd2117 -> 2094, object 3236/3248; baseline object 3248/3248. */



#pragma opt_propagation reset




/* Camera-state work records use the retail 64-bit pair layout. */
#ifndef BTLCAMERA_GHIDRA_PAIR
#define BTLCAMERA_GHIDRA_PAIR
typedef u8 u8;
#endif


// Restored five retail camera-frame quaternion calls omitted by the raw decompilation.
// These calls update the frame orientation in each camera-state path before final setup.
// The surrounding scalar temporaries remain structurally incomplete and are retained.
// The resulting object is intentionally still NONMATCHING while this reconstruction continues.
//
/* Recovered battle-misc harvest: 0x002A32F0-0x002A4690 */
/* Recovered battle-misc harvest: 0x002A3A80-0x002A4C20 */







/* Build the start and end key frames of the SKILL_EXEC_PC camera. */
// Provisional name: which of the SKILL_EXEC_PC shots this builder frames (sub-states 3/5) is read from the call site only; never ran
// FUN_002aa2b0
void btlCameraSkillExecPcBuildFrames(BtlCamera* camera, int notify, int distinctPoses)
{
    f32 top;
    f32 px;
    f32 py;
    f32 pz;
    RwV3d direction;
    RwV3d delta;
    RwV3d actorCenter;
    RwV3d groupCenter;
    RwV3d resourceCenter;
    RwV3d focus;
    RwV3d savedFocus;
    RwV3d secondEye;
    RwV3d firstEye;
    RwV2d horizontal;
    BtlCameraKeyFrame frames[2];
    RwMatrix matrix;
    struct { RwV2d side; RwV2d camera; } bearings;
    BtlUnit* target;
    BtlUnit* singleTarget;
    s32 alternateMode;
    s32 forceSide;
    s32 specialMode;
    s32 directTiming;
    BtlUnit* actor;
    u16 mode;
    s32 chooseSide;
    f32 groupRadius;
    f32 radius;
    f32 cachedAngle;
    f32 sideDot;
    f32 extent;
    f32 tangent;
    f32 scale;
    f32 distance;

    actor = camera->action->unit;
    target = actor->personaUnit;
    if (btlCameraActionIsItem(camera) != 0 || btlCameraIsFusionSpell(camera) != 0) {
        alternateMode = 1;
    } else {
        alternateMode = 0;
    }
    directTiming = 0;
    btlUnitGetSphereWorldCenter(actor, &actorCenter);
    btlUnitGetSphereWorldCenter(target, &resourceCenter);
    distance = actorCenter.y + 0.5f * (actor->height * actor->scale);
    radius = resourceCenter.y + 0.5f * (target->height * target->scale);
    if ((distance < radius) && (alternateMode == 0)) {
        actorCenter.y = (distance + radius) * 0.25f;
        distance = radius;
    }
    scale = target->sphereRadius * target->scale;
    radius = 1.25f * (actor->sphereRadius * actor->scale);
    if ((radius < scale) && (alternateMode == 0)) {
        radius = scale;
    }
    if (distance < (f32)0x113) {
        distance = (f32)0x113;
        actorCenter.y = 137.5f;
    }
    groupRadius = btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 0, &groupCenter, &top, NULL, 1);
    RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &actor->rot);
    groupCenter.y = 0.5f * top;
    delta.x = actorCenter.x - groupCenter.x;
    delta.y = actorCenter.y - groupCenter.y;
    delta.z = actorCenter.z - groupCenter.z;
    scale = gBtlCameraFocusRatio * RwV3dNormalize(&delta, &delta);
    focus.x = delta.x * scale;
    focus.y = delta.y * scale;
    focus.z = delta.z * scale;
    focus.x = focus.x + groupCenter.x;
    focus.y = focus.y + groupCenter.y;
    focus.z = focus.z + groupCenter.z;
    savedFocus = focus;
    bearings.camera.x = camera->pose.pos.x - focus.x;
    bearings.camera.y = camera->pose.pos.z - focus.z;
    RwV2dNormalize(&bearings.camera, &bearings.camera);
    bearings.side.x = delta.z;
    bearings.side.y = -delta.x;
    sideDot = bearings.side.x * bearings.camera.x + bearings.side.y * bearings.camera.y;
    forceSide = btlCameraPrefersSkillSideView(camera);
    specialMode = btlCameraCommandHasFlag4000(camera);
    if ((alternateMode == 1) || ((gBtlCharRecords[target->charId].flags & 0x20) == 0)) {
        chooseSide = (effMiscRand(NULL) & 1) != 0;
    } else {
        chooseSide = 0;
    }
    if ((forceSide != 0) || ((chooseSide == 1) && (btlCameraAllowsSkillSideView(camera) != 0) && (specialMode == 0))) {
        btlUnitSetPersonaDrawFlag(target, 1);
        camera->animUnit = target;
        camera->animId = 0;
        if (!(sideDot < 0.0f)) {
            direction.x = direction.x * radius;
            direction.y = direction.y * radius;
            direction.z = direction.z * radius;
        } else {
            f32 negativeRadius = -radius;
            direction.x = direction.x * negativeRadius;
            direction.y = direction.y * negativeRadius;
            direction.z = direction.z * negativeRadius;
        }
        secondEye.x = actorCenter.x + direction.x;
        secondEye.y = actorCenter.y + direction.y;
        secondEye.z = actorCenter.z + direction.z;
        secondEye.y = 0.85f * distance;
        distance = secondEye.y;
        direction.x = secondEye.x - focus.x;
        direction.y = distance - focus.y;
        direction.z = secondEye.z - focus.z;
        extent = RwV3dNormalize(&direction, &direction);
        cachedAngle = gBtlCameraFovDefault * (0.5f * camera->fovRad);
        tangent = tanf(cachedAngle);
        radius = radius / tangent;
        tangent = tanf(cachedAngle);
        radius = radius > distance / tangent ? radius : distance / tangent;
        extent = extent + radius;
        distance = tanf(cachedAngle);
        extent = extent > groupRadius / distance ? extent : groupRadius / distance;
        distance = extent * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        distance *= 0.21875f;
        horizontal.x = direction.x;
        horizontal.y = direction.z;
        RwV2dNormalize(&horizontal, &horizontal);
        focus.x = focus.x + horizontal.y * distance;
        focus.z = focus.z - horizontal.x * distance;
        px = direction.x * extent;
        py = direction.y * extent;
        pz = direction.z * extent;
        frames[1].pos.x = focus.x + px;
        frames[1].pos.y = focus.y + py;
        frames[1].pos.z = focus.z + pz;
        btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &focus, &gBtlAxisY);
        btlUnitGetSphereWorldCenter(actor, &actorCenter);
        actorCenter.y = actorCenter.y + 0.15f * (actor->height * actor->scale);
        distance = 2.5f * (actor->sphereRadius * actor->scale);
        RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &actor->rot);
        if (!(sideDot < 0.0f)) {
            direction.x = direction.x * -distance;
            direction.y = direction.y * -distance;
            direction.z = direction.z * -distance;
        } else {
            direction.x = direction.x * distance;
            direction.y = direction.y * distance;
            direction.z = direction.z * distance;
        }
        firstEye.x = actorCenter.x + direction.x;
        firstEye.y = actorCenter.y + direction.y;
        firstEye.z = actorCenter.z + direction.z;
        btlCameraLookAtQuat(&frames[0].rot, &firstEye, &savedFocus, &gBtlAxisY);
        extent = 4.0f * (actor->sphereRadius * actor->scale);
        direction.x = firstEye.x - savedFocus.x;
        direction.y = firstEye.y - savedFocus.y;
        direction.z = firstEye.z - savedFocus.z;
        distance = RwV3dNormalize(&direction, &direction);
        radius = tanf(cachedAngle);
        distance = distance + extent / radius;
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[0].rot);
        extent = distance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        extent *= 0.21875f;
        horizontal.x = direction.x;
        horizontal.y = direction.z;
        RwV2dNormalize(&horizontal, &horizontal);
        savedFocus.x = savedFocus.x + horizontal.y * extent;
        savedFocus.z = savedFocus.z - horizontal.x * extent;
        direction.x = direction.x * distance;
        direction.y = direction.y * distance;
        direction.z = direction.z * distance;
        frames[0].pos.x = savedFocus.x + direction.x;
        frames[0].pos.y = savedFocus.y + direction.y;
        frames[0].pos.z = savedFocus.z + direction.z;
        distance = 3.15f;
    } else {
        btlUnitSetPersonaDrawFlag(target, 0);
        camera->animUnit = target;
        camera->animId = 1;
        secondEye = groupCenter;
        secondEye.y = 0.725f * top;
        if (camera->action->target.targetedCount == 1) {
            singleTarget = camera->action->target.targetedActions[0]->unit;
            if (!(sideDot < 0.0f)) {
                extent = singleTarget->sphereRadius * singleTarget->scale;
                direction.x = direction.x * extent;
                direction.y = direction.y * extent;
                direction.z = direction.z * extent;
            } else {
                extent = -(singleTarget->sphereRadius * singleTarget->scale);
                direction.x = direction.x * extent;
                direction.y = direction.y * extent;
                direction.z = direction.z * extent;
            }
            secondEye.x = secondEye.x + direction.x;
            secondEye.y = secondEye.y + direction.y;
            secondEye.z = secondEye.z + direction.z;
        }
        if (secondEye.y < 125.0f) {
            secondEye.y = 125.0f;
        }
        direction.x = secondEye.x - focus.x;
        direction.y = secondEye.y - focus.y;
        direction.z = secondEye.z - focus.z;
        distance = RwV3dNormalize(&direction, &direction);
        if (groupRadius < 300.0f) groupRadius = 300.0f;
        tangent = tanf(0.5f * camera->fovRad);
        distance = distance + groupRadius / tangent;
        extent = distance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        extent *= 0.21875f;
        extent *= 0.5f;
        horizontal.x = direction.x;
        horizontal.y = direction.z;
        RwV2dNormalize(&horizontal, &horizontal);
        focus.x = focus.x + horizontal.y * extent;
        focus.z = focus.z - horizontal.x * extent;
        px = direction.x * distance;
        py = direction.y * distance;
        pz = direction.z * distance;
        frames[1].pos.x = focus.x + px;
        frames[1].pos.y = focus.y + py;
        frames[1].pos.z = focus.z + pz;
        btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &focus, &gBtlAxisY);
        if (specialMode == 0) {
            if (!(sideDot < 0.0f)) {
                RwMatrixRotate(&matrix, &gBtlAxisY, -27.5f, rwCOMBINEREPLACE);
            } else {
                RwMatrixRotate(&matrix, &gBtlAxisY, 27.5f, rwCOMBINEREPLACE);
            }
            RwV3dTransformVector(&delta, &direction, &matrix);
            distance = distance * gBtlCameraWideRadiusScale;
            extent = distance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
            extent *= 0.21875f;
            extent *= 0.5f;
            horizontal.x = delta.x;
            horizontal.y = delta.z;
            RwV2dNormalize(&horizontal, &horizontal);
            focus.x = focus.x + horizontal.y * extent;
            focus.z = focus.z - horizontal.x * extent;
            px = delta.x * distance;
            py = delta.y * distance;
            pz = delta.z * distance;
            frames[0].pos.x = focus.x + px;
            frames[0].pos.y = focus.y + py;
            frames[0].pos.z = focus.z + pz;
            frames[0].pos.y = 0.85f * top;
            delta.x = actorCenter.x - groupCenter.x;
            delta.y = actorCenter.y - groupCenter.y;
            delta.z = actorCenter.z - groupCenter.z;
            extent = 0.25f * RwV3dNormalize(&delta, &delta);
            focus.x = delta.x * extent;
            focus.y = delta.y * extent;
            focus.z = delta.z * extent;
            focus.x = focus.x + groupCenter.x;
            focus.y = focus.y + groupCenter.y;
            focus.z = focus.z + groupCenter.z;
            btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &focus, &gBtlAxisY);
            distance = 3.75f;
        } else {
            mode = camera->action->target.specificId;
            switch (mode) {
            case SKILL_MEGIDOLA:
                focus.y = 500.0f;
                frames[0].pos.y = 200.0f;
                distance = 1.25f;
                directTiming = 1;
                notify = 0;
                camera->framesUntilUpdate = 0xC;
                break;
            case SKILL_MEGIDOLAON:
                focus.y = 600.0f;
                frames[0].pos.y = 200.0f;
                distance = 2.15f;
                directTiming = 0;
                notify = 0;
                camera->framesUntilUpdate = 8;
                break;
            case SKILL_MORNING_STAR:
                focus.y = 800.0f;
                frames[0].pos.y = 500.0f;
                distance = 2.0f;
                directTiming = 1;
                notify = 0;
                camera->framesUntilUpdate = 0xC;
                break;
            case SKILL_DIE_FOR_ME:
                focus.y = 1000.0f;
                frames[0].pos.y = 500.0f;
                distance = 1.5f;
                directTiming = 0;
                notify = 0;
                camera->framesUntilUpdate = 4;
                break;
            default:
                focus.y = 500.0f;
                frames[0].pos.y = 200.0f;
                distance = 1.35f;
                directTiming = 1;
                notify = 0;
                camera->framesUntilUpdate = 0;
                break;
            }
            frames[0].pos.x = frames[1].pos.x;
            frames[0].pos.z = frames[1].pos.z;
            btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &focus, &gBtlAxisY);
        }
    }
    if ((distinctPoses == 0) && (specialMode == 0)) {
        frames[0].rot = frames[1].rot;
        RtQuatTransformVectors(&direction, &gBtlAxisZ, 1, &frames[0].rot);
        direction.x = direction.x * 100.0f;
        direction.y = direction.y * 100.0f;
        direction.z = direction.z * 100.0f;
        frames[0].pos.x = frames[1].pos.x + direction.x;
        frames[0].pos.y = frames[1].pos.y + direction.y;
        frames[0].pos.z = frames[1].pos.z + direction.z;
    }
    if (camera->framesUntilUpdate > 0) {
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
    }
    btlCameraClampOffsetToLimit(&frames[0], &frames[0].pos);
    btlCameraClampOffsetToLimit(&frames[1], &frames[1].pos);
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    if (directTiming == 0) {
        btlCameraSetCurveDuration(camera, distance);
    } else {
        btlCameraSetCurveDurationLinear(camera, distance);
    }
    if (notify != 0) {
        mdlEffectStartCrossfade(0xc);
    }
}


/* Residual: retail loads the animation unit argument one instruction later, after copying the camera pointer into the first argument register; the typed field load is scheduled one slot earlier (nd 8, single instruction placement). */
// Provisional name: 'UpdateAnim': advancing the framed unit's animation is read from callee names; never ran as a function
// FUN_002AB2A0
void btlCameraSkillExecPcUpdateAnim(BtlCamera* camera)
{
  BtlAction* action;
  action = camera->action;
  if ((action != NULL) && ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
    if (camera->framesUntilUpdate == 0) {
      btlCameraSetupActionGeometry(action, NULL, NULL, 0.0f,
          (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
    }
    if (btlCameraUnitAnimFinished(camera,camera->animUnit) != 0) {
      btlUnitSetPersonaDrawFlag(camera->animUnit,camera->animId);
    }
  }
  return;
}

/* W367 measured: opt_lifetimes on + opt_propagation off nd3478 -> 3394, object 4308/4624; baseline object 4464/4624. */
/* measured: the camera distance multiplies radius * distanceScale with the variable first; a literal 3.0f puts the constant first (nd 2 -> 0). */
/* 1.35: retail multiplies the resource radius by it radius-first (madd.s $f20, $f20, $f2); a literal in that product loads
 * constant-first, so this one use keeps the slot as a variable. */
extern f32 gBtlCameraResRadiusScale;
/* Alternative key frame builder of the SKILL_EXEC_PC camera. */
// Provisional name: runev2 (bt1-skill / visit / wheel / fnight): called 6 of 6 times at camera state 0x15 SKILLEXEC_PC sub-state 4 and returning a four-frame key ring; the plain builder (sub-states 3 / 5) never ran, so what makes this one the alternative is not decided
// FUN_002ab330
void btlCameraSkillExecPcBuildFramesAlt(BtlCamera* camera, int notify, int distinctPoses)
{
    RwV3d actorCenter;
    RwV3d targetCenter;
    RwV3d resourceCenter;
    RwV3d snapshotCenter;
    RwV3d focus;
    RwV3d direction;
    RwV3d eye;
    RwV3d savedDirection;
    RwV2d projectedCenter;
    RwV2d projection;
    RwV2d horizontal;
    struct { RwV2d side; RwV2d camera;
             RwV2d focus; RwV2d eye; } plane;
    BtlCameraKeyFrame frames[2];
    BtlAction* action;
    BtlUnit* targetUnit;
    BtlUnit* resourceUnit;
    BtlUnit* selectedUnit;
    s32 sideView;
    f32 initialDistance;
    f32 sideDot;
    f32 duration;
    f32 actorRadius;
    f32 actorTop;
    f32 targetTop;
    f32 resourceTop;
    f32 directionDistance;
    f32 lineDistance;
    f32 resourceRadius;

    action = camera->action;
    selectedUnit = action->unit;
    targetUnit = action->target.targetedActions[0]->unit;
    resourceUnit = selectedUnit->personaUnit;
    btlUnitGetSphereWorldCenter(selectedUnit, &actorCenter);
    btlUnitGetSphereWorldCenter(targetUnit, &targetCenter);
    btlUnitGetSphereWorldCenter(resourceUnit, &resourceCenter);
    actorTop = 0.0f + actorCenter.y + 0.5f * (selectedUnit->height * selectedUnit->scale);
    targetTop = 0.0f + targetCenter.y + 0.5f * (targetUnit->height * targetUnit->scale);
    resourceTop = 0.0f + resourceCenter.y + 0.5f * (resourceUnit->height * resourceUnit->scale);
    actorRadius = selectedUnit->sphereRadius * selectedUnit->scale;
    resourceRadius = resourceUnit->sphereRadius * resourceUnit->scale;
    camera->splitCenter = targetCenter;
    camera->splitAction = camera->action->target.targetedActions[0];
    if (resourceTop < 135.0f) {
        resourceTop = 135.0f;
        resourceCenter.y = 67.5f;
    }
    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) {
        sideView = 1;
    } else {
        sideView = btlCameraPrefersSkillSideView(camera);
        if (!((resourceTop - targetTop) < 125.0f)) {
            sideView = 0;
        } else {
            sideView = (sideView != 0);
            if (sideView == 0) {
                sideView = (effMiscRand(NULL) & 1) != 0;
                if (sideView != 0) {
                    sideView = (btlCameraAllowsSkillSideView(camera) != 0);
                }
            }
        }
    }
    if (sideView != 0) {
        direction.x = resourceCenter.x - targetCenter.x;
        direction.y = resourceCenter.y - targetCenter.y;
        direction.z = resourceCenter.z - targetCenter.z;
        directionDistance = RwV3dNormalize(&direction, &direction);
        initialDistance = directionDistance;
        {
            f32 focusScale = gBtlCameraFocusRatio * directionDistance;
            focus.x = direction.x * focusScale;
            focus.y = direction.y * focusScale;
            focus.z = direction.z * focusScale;
        }
    } else {
        f32 t3;
        f32 t2;
        f32 t1;
        t3 = resourceCenter.x + actorCenter.x;
        snapshotCenter.x = t3;
        t2 = resourceCenter.y + actorCenter.y;
        snapshotCenter.y = t2;
        t1 = resourceCenter.z + actorCenter.z;
        snapshotCenter.z = t1;
        t3 = t3 * 0.5f;
        snapshotCenter.x = t3;
        t2 = t2 * 0.5f;
        snapshotCenter.y = t2;
        t1 = t1 * 0.5f;
        snapshotCenter.z = t1;
        direction.x = t3 - targetCenter.x;
        direction.y = t2 - targetCenter.y;
        direction.z = t1 - targetCenter.z;
        directionDistance = RwV3dNormalize(&direction, &direction);
        initialDistance = directionDistance;
        {
            f32 focusScale = gBtlCameraFocusRatio * directionDistance;
            focus.x = direction.x * focusScale;
            focus.y = direction.y * focusScale;
            focus.z = direction.z * focusScale;
        }
    }
    focus.x = focus.x + targetCenter.x;
    focus.y = focus.y + targetCenter.y;
    focus.z = focus.z + targetCenter.z;
    plane.camera.x = camera->pose.pos.x - focus.x;
    plane.camera.y = camera->pose.pos.z - focus.z;
    RwV2dNormalize(&plane.camera, &plane.camera);
    if (sideView != 0) {
        f32 cameraDistance;
        f32 side;
        f32 tprod;
        btlUnitSetPersonaDrawFlag(resourceUnit, 1);
        camera->animUnit = resourceUnit;
        camera->animId = 0;
        selectedUnit = targetUnit;
        snapshotCenter = resourceCenter;
        side = 1.5f * resourceRadius;
        plane.side.x = direction.z;
        plane.side.y = -direction.x;
        sideDot = plane.side.x * plane.camera.x + plane.side.y * plane.camera.y;
        if (!(sideDot < 0.0f)) {
            eye.x = 0.0f + snapshotCenter.x + direction.z * side;
            eye.z = (0.0f + snapshotCenter.z) - direction.x * side;
        } else {
            eye.x = (0.0f + snapshotCenter.x) - direction.z * side;
            eye.z = 0.0f + snapshotCenter.z + direction.x * side;
            {
                f32 rs = 0.5f * initialDistance;
                focus.x = direction.x * rs;
                focus.y = direction.y * rs;
                focus.z = direction.z * rs;
                focus.x = focus.x + targetCenter.x;
                focus.y = focus.y + targetCenter.y;
                focus.z = focus.z + targetCenter.z;
            }
        }
        if (!(resourceTop < targetTop)) {
            focus.y = 0.0f + focus.y + 0.15f * (targetUnit->height * targetUnit->scale);
            if (!(resourceTop <= focus.y)) {
                eye.y = 0.0f + focus.y + 0.1f * (resourceUnit->height * resourceUnit->scale);
            } else {
                eye.y = snapshotCenter.y;
            }
        } else {
            if (((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) && !(targetTop < 500.0f)) {
                focus.y = 0.0f + focus.y + 0.1f * (targetUnit->height * targetUnit->scale);
                eye.y = 0.0f + snapshotCenter.y + 0.25f * resourceTop;
            } else {
                focus.y = (0.0f + focus.y) - 0.01f * (targetUnit->height * targetUnit->scale);
                eye.y = 0.0f + snapshotCenter.y + 0.25f * resourceTop;
            }
        }
        btlCameraLookAtQuat(&frames[1].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[1].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = snapshotCenter.x;
        projectedCenter.y = snapshotCenter.z;
        lineDistance = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        cameraDistance = 0.0f + lineDistance + resourceRadius * gBtlCameraResRadiusScale;
        if (cameraDistance < (f32)0x113) {
            cameraDistance = (f32)0x113;
        }
        eye.x = projection.x;
        if (!(resourceTop < targetTop)) {
            if (!(resourceTop <= focus.y)) {
                eye.y = 0.0f + focus.y + 0.2f * (resourceUnit->height * resourceUnit->scale);
            } else {
                eye.y = 0.0f + snapshotCenter.y + 0.25f * (resourceUnit->height * resourceUnit->scale);
            }
        } else {
            eye.y = 0.0f + snapshotCenter.y + 0.25f * resourceTop;
        }
        eye.z = projection.y;
        cameraDistance = cameraDistance / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        direction.x = direction.x * cameraDistance;
        direction.y = direction.y * cameraDistance;
        direction.z = direction.z * cameraDistance;
        if (sideDot < 0.0f) {
            cameraDistance = cameraDistance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
            cameraDistance *= 0.21875f;
            cameraDistance *= 1.25f;
            horizontal.x = direction.x;
            horizontal.y = direction.z;
            RwV2dNormalize(&horizontal, &horizontal);
            eye.x = 0.0f + eye.x + horizontal.y * cameraDistance;
            eye.z = (0.0f + eye.z) - horizontal.x * cameraDistance;
        }
        frames[1].pos.x = eye.x + direction.x;
        frames[1].pos.y = eye.y + direction.y;
        frames[1].pos.z = eye.z + direction.z;
        if (frames[1].pos.y < 25.0f) {
            frames[1].pos.y = 25.0f;
        }
        direction.x = actorCenter.x - targetCenter.x;
        direction.y = actorCenter.y - targetCenter.y;
        direction.z = actorCenter.z - targetCenter.z;
        directionDistance = RwV3dNormalize(&direction, &direction);
        {
            f32 focusScale = gBtlCameraFocusRatio * directionDistance;
            focus.x = direction.x * focusScale;
            focus.y = direction.y * focusScale;
            focus.z = direction.z * focusScale;
            focus.x = focus.x + targetCenter.x;
            focus.y = focus.y + targetCenter.y;
            focus.z = focus.z + targetCenter.z;
        }
        snapshotCenter = actorCenter;
        side = 2.0f * actorRadius;
        if (datGetScenarioMode() != 0 && targetCenter.y > 450.0f) {
            side += 150.0f;
            actorTop += 350.0f;
        }
        eye.y = 0.0f + snapshotCenter.y + 0.5f * actorTop;
        if (!(sideDot < 0.0f)) {
            eye.x = 0.0f + snapshotCenter.x + direction.z * side;
            eye.z = (0.0f + snapshotCenter.z) - direction.x * side;
        } else {
            eye.x = (0.0f + snapshotCenter.x) - direction.z * side;
            eye.z = 0.0f + snapshotCenter.z + direction.x * side;
            {
                f32 halfDistance = 0.5f * directionDistance;
                focus.x = direction.x * halfDistance;
                focus.y = direction.y * halfDistance;
                focus.z = direction.z * halfDistance;
                focus.x = focus.x + targetCenter.x;
                focus.y = focus.y + targetCenter.y;
                focus.z = focus.z + targetCenter.z;
            }
        }
        focus.y = 0.0f + focus.y + 0.1f * (targetUnit->height * targetUnit->scale);
        btlCameraLookAtQuat(&frames[0].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[0].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = snapshotCenter.x;
        projectedCenter.y = snapshotCenter.z;
        lineDistance = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        {
        f32 distanceScale = 3.0f;
        cameraDistance = actorRadius * distanceScale + (0.0f + lineDistance);
    }
        eye.x = projection.x;
        eye.y = 0.0f + snapshotCenter.y + 0.25f * actorTop;
        eye.z = projection.y;
        cameraDistance = cameraDistance / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        direction.x = direction.x * cameraDistance;
        direction.y = direction.y * cameraDistance;
        direction.z = direction.z * cameraDistance;
        if (sideDot < 0.0f) {
            cameraDistance = cameraDistance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
            cameraDistance *= 0.21875f;
            cameraDistance *= 1.25f;
            horizontal.x = direction.x;
            horizontal.y = direction.z;
            RwV2dNormalize(&horizontal, &horizontal);
            eye.x = 0.0f + eye.x + horizontal.y * cameraDistance;
            eye.z = (0.0f + eye.z) - horizontal.x * cameraDistance;
        }
        frames[0].pos.x = eye.x + direction.x;
        frames[0].pos.y = eye.y + direction.y;
        frames[0].pos.z = eye.z + direction.z;
        if (frames[0].pos.y < 25.0f) {
            frames[0].pos.y = 25.0f;
        }
        duration = 2.5f;
    } else {
        f32 sideDot;
        f32 cameraDistance;
        f32 side;
        f32 minimumSide;
        btlUnitSetPersonaDrawFlag(resourceUnit, 0);
        camera->animUnit = resourceUnit;
        camera->animId = 1;
        snapshotCenter = targetCenter;
        side = 1.4f * (targetUnit->sphereRadius * targetUnit->scale);
        minimumSide = 0.75f * resourceRadius;
        if (!(minimumSide <= side)) side = minimumSide;
        if (snapshotCenter.y < 125.0f) {
            snapshotCenter.y = 125.0f;
        }
        plane.side.x = direction.z;
        plane.side.y = -direction.x;
        sideDot = plane.side.x * plane.camera.x + plane.side.y * plane.camera.y;
        eye.y = snapshotCenter.y;
        if (!(sideDot < 0.0f)) {
            eye.x = 0.0f + snapshotCenter.x + direction.z * side;
            eye.z = (0.0f + snapshotCenter.z) - direction.x * side;
            savedDirection = direction;
        } else {
            eye.x = (0.0f + snapshotCenter.x) - direction.z * side;
            eye.z = 0.0f + snapshotCenter.z + direction.x * side;
        }
        if (!(resourceTop < targetTop)) {
            focus.y = 0.0f + focus.y + 0.1f * (resourceUnit->height * resourceUnit->scale);
        } else {
            focus.y = 0.0f + focus.y + 0.03f * (resourceUnit->height * resourceUnit->scale);
        }
        btlCameraLookAtQuat(&frames[0].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[0].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = snapshotCenter.x;
        projectedCenter.y = snapshotCenter.z;
        lineDistance = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        cameraDistance = 0.0f + lineDistance + 1.5f * (targetUnit->sphereRadius * targetUnit->scale);
        eye.x = projection.x;
        eye.y = snapshotCenter.y;
        eye.z = projection.y;
        cameraDistance = cameraDistance / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
        if (cameraDistance < (f32)0x226) cameraDistance = (f32)0x226;
        direction.x = direction.x * cameraDistance;
        direction.y = direction.y * cameraDistance;
        direction.z = direction.z * cameraDistance;
        if (!(sideDot < 0.0f)) {
            cameraDistance = cameraDistance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
            cameraDistance *= 0.21875f;
            cameraDistance *= 2.0f;
            horizontal.x = savedDirection.x;
            horizontal.y = savedDirection.z;
            RwV2dNormalize(&horizontal, &horizontal);
            eye.x = (0.0f + eye.x) - horizontal.y * cameraDistance;
            eye.z = 0.0f + eye.z + horizontal.x * cameraDistance;
        }
        frames[0].pos.x = eye.x + direction.x;
        frames[0].pos.y = eye.y + direction.y;
        frames[0].pos.z = eye.z + direction.z;
        frames[1].rot = frames[0].rot;
        frames[1].pos = frames[0].pos;
        direction.x = actorCenter.x - frames[1].pos.x;
        direction.y = actorCenter.y - frames[1].pos.y;
        direction.z = actorCenter.z - frames[1].pos.z;
        cameraDistance = RwV3dNormalize(&direction, &direction);
        btlUnitGetSphereWorldCenter(selectedUnit, &snapshotCenter);
        snapshotCenter.y = 0.0f + snapshotCenter.y + 0.1f * (selectedUnit->height * selectedUnit->scale);
        btlCameraLookAtQuat(&frames[0].rot, &frames[1].pos, &snapshotCenter, &gBtlAxisY);
        {
            f32 focusScale = gBtlCameraFocusRatio * cameraDistance;
            direction.x = direction.x * focusScale;
            direction.y = direction.y * focusScale;
            direction.z = direction.z * focusScale;
            frames[0].pos.x = frames[1].pos.x + direction.x;
            frames[0].pos.y = frames[1].pos.y + direction.y;
            frames[0].pos.z = frames[1].pos.z + direction.z;
        }
        if (frames[0].pos.y < 25.0f) {
            frames[0].pos.y = 25.0f;
        }
        if (frames[1].pos.y < 25.0f) {
            frames[1].pos.y = 25.0f;
        }
        duration = 2.25f;
    }
    if (distinctPoses == 0) {
        frames[0].pos = frames[1].pos;
        frames[0].rot = frames[1].rot;
    }
    btlCameraSetupActionGeometry(camera->action, &selectedUnit->pos, &frames[0].pos, 50.0f,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, duration);
    if (notify != 0) {
        mdlEffectStartCrossfade(0xc);
    }
}


/* Camera SKILL_EXEC_PC init: chooses between the result / persona framing and the key frame builders btlCameraSkillExecPcBuildFrames /
 * btlCameraSkillExecPcBuildFramesAlt according to the action and the boss rule. */
// FUN_002AC540
void btlCameraInitStateSkillExecPc(BtlCamera* camera)
{
  BtlUnit* persona;
  u32 flag1;
  u32 flag2;
  u32 result;
  persona = camera->action->unit->personaUnit;
  flag1 = 1;
  flag2 = flag1;
  camera->subState = btlCameraSelectMode(camera);
  if (camera->stateHistory[0] == BTLCAMERA_STATE_SKILLEXEC_PS) {
    flag1 = 0;
    flag2 = 0;
  }
  if ((persona != NULL) && ((result = btlBossActionIsStationary(camera->action,persona)) != 0)) {
    camera->stationaryCast = 1;
  }
  else {
    camera->stationaryCast = 0;
  }
  switch(camera->subState) {
  case 1:
    btlCameraFrameActionPersona(camera,flag1,flag2);
    break;
  case BTLCAMERA_SKILL_FOCUS:
    btlCameraFrameActionResult(camera, flag1, flag2);
    break;
  case BTLCAMERA_SKILL_GROUP:
    btlCameraSkillExecPcBuildFrames(camera,flag1,flag2);
    break;
  case BTLCAMERA_SKILL_FOCUS_PHYSICAL:
    if (camera->stationaryCast == 0) {
      btlCameraSkillExecPcBuildFramesAlt(camera,flag1,flag2);
    }
    else {
      btlCameraFrameActionResult(camera, flag1, flag2);
    }
    break;
  case BTLCAMERA_SKILL_GROUP_PHYSICAL:
    btlCameraSkillExecPcBuildFrames(camera,flag1,flag2);
    break;
  case BTLCAMERA_SKILL_TARGETING:
    btlCameraFrameActionTargeting(camera, 1);
  }
  return;
}

/* With a unit in substates 2-6, apply animId to the Persona draw flag when btlCameraUnitAnimFinished succeeds.
 * Refresh framing in 3 and 5 at framesUntilUpdate == 0. Nonstationary 4 requires a sole target matching
 * phaseTarget for either the flag update or framing refresh. */
// FUN_002AC6E0
void btlCameraUpdateStateSkillExecPc(BtlCamera* camera)
{
    BtlAction* action;
    u16 state;

    state = camera->subState;

    switch (state)
    {
    case 0:
    case 1:
        break;
    case BTLCAMERA_SKILL_FOCUS:
        action = camera->action;
        if (action != NULL && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            if (btlCameraUnitAnimFinished(camera, camera->animUnit) != 0)
            {
                btlUnitSetPersonaDrawFlag(camera->animUnit, camera->animId);
            }
        }
        break;
    case BTLCAMERA_SKILL_GROUP:
        action = camera->action;
        if (action != NULL && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            if (camera->framesUntilUpdate == 0)
            {
                btlCameraSetupActionGeometry(action, NULL, NULL, 0.0f,
                    (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
            }
            if (btlCameraUnitAnimFinished(camera, camera->animUnit) != 0)
            {
                btlUnitSetPersonaDrawFlag(camera->animUnit, camera->animId);
            }
        }
        break;
    case BTLCAMERA_SKILL_FOCUS_PHYSICAL:
        if (camera->stationaryCast == 0)
        {
            action = camera->action;
            if ((action != NULL) &&
                (action->target.targetedCount == 1) &&
                (camera->phaseTarget == action->target.targetedActions[0]) &&
                ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0))
            {
                if (btlCameraUnitAnimFinished(camera, camera->animUnit) != 0)
                {
                    btlUnitSetPersonaDrawFlag(camera->animUnit, camera->animId);
                }
                btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, (const RwV3d*)camera->unkData7,
                    10.0f,
                    (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS |
                     BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
            }
        }
        else
        {
            action = camera->action;
            if (action != NULL && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                if (btlCameraUnitAnimFinished(camera, camera->animUnit) != 0)
                {
                    btlUnitSetPersonaDrawFlag(camera->animUnit, camera->animId);
                }
            }
        }
        break;
    case BTLCAMERA_SKILL_GROUP_PHYSICAL:
        btlCameraSkillExecPcUpdateAnim(camera);
        break;
    case BTLCAMERA_SKILL_TARGETING:
        action = camera->action;
        if (action != NULL && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            if (btlCameraUnitAnimFinished(camera, camera->animUnit) != 0)
            {
                btlUnitSetPersonaDrawFlag(camera->animUnit, camera->animId);
            }
        }
        break;
    }
}

/* Retail 0x2AC920 recovery: frame slots 0x20-0x158 hold the camera/target
 * poses, six world vectors, four 2-D helper pairs, and scalar intermediates.
 * Restored retail calls are at 0x4d8, 0x514, 0x52c, 0x604, 0x61c, and 0x62c. */




#pragma opt_propagation reset
#pragma opt_lifetimes reset
/* Build the key frames of the SKILL_EXEC_EC camera. */
// FUN_002AC920
void btlCameraSkillExecEcBuildFrames(BtlCamera* camera, s32 unused)
{
    RwV3d actorPosition;
    RwV3d targetPosition;
    RwV3d basePosition;
    RwV3d focus;
    RwV3d direction;
    RwV3d eye;
    RwV3d savedDirection;
    RwV2d baseXZ;
    RwV2d projectionXZ;
    struct {
        RwV2d perpendicular;
        RwV2d horizontal;
        RwV2d focusXZ;
        RwV2d eyeXZ;
    } geometry;
    struct {
        BtlCameraKeyFrame first;
        BtlCameraKeyFrame second;
    } poses;
    BtlAction* action;
    BtlUnit* actor;
    BtlUnit* target;
    BtlUnit* primaryUnit;
    BtlUnit* secondaryUnit;
    f32 length;
    f32 scale;
    f32 crossProduct;
    f32 dotProduct;
    f32 radius;
    f32 radiusScale;
    f32 heightFactor;
    f32 offsetFactor;
    f32 baseZ;
    f32 unitY;
    f32 projDist;
    f32 accumDist;
    f32 tanFov;
    f32 distScale;
    f32 duration;
    u16 command;

    action = camera->action;
    actor = action->unit;
    target = action->target.targetedActions[0]->unit;
    btlUnitGetSphereWorldCenter(actor, &actorPosition);
    btlUnitGetSphereWorldCenter(target, &targetPosition);

    direction.x = actorPosition.x - targetPosition.x;
    direction.y = actorPosition.y - targetPosition.y;
    direction.z = actorPosition.z - targetPosition.z;
    length = RwV3dNormalize(&direction, &direction);

    geometry.horizontal.x = camera->pose.pos.x - actorPosition.x;
    geometry.horizontal.y = camera->pose.pos.z - actorPosition.z;
    RwV2dNormalize(&geometry.horizontal, &geometry.horizontal);

    scale = gBtlCameraFocusRatio * length;
    focus.x = direction.x * scale;
    focus.y = direction.y * scale;
    focus.z = direction.z * scale;
    focus.x += targetPosition.x;
    focus.y += targetPosition.y;
    focus.z += targetPosition.z;

    geometry.perpendicular.x = direction.x;
    geometry.perpendicular.y = direction.z;
    dotProduct = geometry.perpendicular.x * geometry.horizontal.x + geometry.perpendicular.y * geometry.horizontal.y;

    if (!(dotProduct < 0.0f)) {
        primaryUnit = actor;
        secondaryUnit = target;
        basePosition = actorPosition;
        radius = 1.5f * (actor->sphereRadius * actor->scale);
        radiusScale = 1.5f;
        heightFactor = 0.15f;
        offsetFactor = 0.0f;
        if (basePosition.y < 125.0f) {
            basePosition.y = 125.0f;
        }
    } else {
        primaryUnit = target;
        secondaryUnit = actor;
        basePosition = targetPosition;
        if (target->genus == UNIT_GENUS_PC) {
            radius = 1.5f * (target->sphereRadius * target->scale);
            radiusScale = 3.5f;
        } else {
            radius = 1.25f * (target->sphereRadius * target->scale);
            radiusScale = 1.75f;
        }
        heightFactor = 0.25f;
        offsetFactor = heightFactor;
    }

    geometry.perpendicular.x = direction.z;
    geometry.perpendicular.y = -direction.x;
    crossProduct = geometry.perpendicular.x * geometry.horizontal.x + geometry.perpendicular.y * geometry.horizontal.y;
    unitY = basePosition.y;
    eye.y = unitY + offsetFactor * (primaryUnit->height * primaryUnit->scale);

    if (!(crossProduct < 0.0f)) {
        eye.x = basePosition.x + direction.z * radius;
        baseZ = basePosition.z;
        eye.z = baseZ - direction.x * radius;
    } else {
        eye.x = basePosition.x - direction.z * radius;
        baseZ = basePosition.z;
        eye.z = baseZ + direction.x * radius;
    }

    savedDirection = direction;
    btlCameraLookAtQuat(&poses.second.rot, &eye, &focus, &gBtlAxisY);
    RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &poses.second.rot);

    geometry.focusXZ.x = focus.x;
    geometry.focusXZ.y = focus.z;
    geometry.eyeXZ.x = eye.x;
    geometry.eyeXZ.y = eye.z;
    baseXZ.x = basePosition.x;
    baseXZ.y = baseZ;
    projDist = btlTargetPointLineDistance(&geometry.focusXZ, &geometry.eyeXZ, &baseXZ, &projectionXZ);
    accumDist = projDist + radiusScale * (primaryUnit->sphereRadius * primaryUnit->scale);
    eye.x = projectionXZ.x;
    eye.y = unitY;
    eye.z = projectionXZ.y;

    tanFov = tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    distScale = accumDist / tanFov;
    if (distScale < 500.0f) {
        distScale = 500.0f;
    }
    direction.x *= distScale;
    direction.y *= distScale;
    direction.z *= distScale;

    if (!(dotProduct < 0.0f)) {
        if (crossProduct < 0.0f) {
            eye.x += savedDirection.z * (primaryUnit->sphereRadius * primaryUnit->scale);
            eye.z -= savedDirection.x * (primaryUnit->sphereRadius * primaryUnit->scale);
        }
    } else {
        if (!(crossProduct < 0.0f)) {
            eye.x -= savedDirection.z * (primaryUnit->sphereRadius * primaryUnit->scale);
            eye.z += savedDirection.x * (primaryUnit->sphereRadius * primaryUnit->scale);
        }
    }

    eye.y = unitY + heightFactor * (primaryUnit->height * primaryUnit->scale);
    poses.second.pos.x = eye.x + direction.x;
    poses.second.pos.y = eye.y + direction.y;
    poses.second.pos.z = eye.z + direction.z;

    btlCameraKeyFrameCopy(&poses.first, &camera->pose);
    if (!(btlTargetQuatAngle(&poses.first.rot, &poses.second.rot) <= 1.0471976f)) {
        btlCameraKeyFrameCopy3(&poses.first, &poses.second);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &poses.first.rot);
        direction.x *= 150.0f;
        direction.y *= 150.0f;
        direction.z *= 150.0f;
        poses.second.pos.x += direction.x;
        poses.second.pos.y += direction.y;
        poses.second.pos.z += direction.z;
        command = 3;
        mdlEffectStartCrossfade(0xc);
        duration = 1.5f;
    } else {
        command = 0x33;
        duration = 0.725f;
    }

    if (poses.first.pos.y < 25.0f) {
        poses.first.pos.y = 25.0f;
    }
    if (poses.second.pos.y < 25.0f) {
        poses.second.pos.y = 25.0f;
    }

    btlCameraSetupActionGeometry(camera->action, &secondaryUnit->pos, &poses.second.pos, 50.0f, command);
    btlMainCurveSetPoses(&camera->curve, &poses.first, &poses.second, 1);
    btlCameraSetCurveDuration(camera, duration);
}

/* W331: removing the immediately overwritten local store and disabling dead-assignment folding measured 1780B/nd889 baseline; 1772B/nd965 without the pragma; 1768B/nd551 with it (window 1776B). */
#pragma opt_dead_assignments off
#pragma opt_propagation reset
/* measured: btlCameraSkillExecEcBuildFramesAlt MATCH only with opt_loop_invariants on (MISMATCH nd 1 without). */
#pragma opt_loop_invariants on
/* Alternative key frame builder of the SKILL_EXEC_EC camera. */
// Provisional name: runev2 bt3-reaper: one call at camera state 0x16 SKILLEXEC_EC sub-state 3 (flip 12628); the plain builder runs at sub-state 2 in 14 of 14 calls; what makes this one the alternative (which shot differs) is not decided: only one call, no key positions compared
// FUN_002ACF90
void btlCameraSkillExecEcBuildFramesAlt(BtlCamera* camera, s32 unused)
{
    f32 top;
    RwV3d groupCenter;
    RwV3d optionCenter;
    RwV3d delta;
    RwV3d direction;
    RwV3d focus;
    RwV3d actorPos;
    RwV3d farthest;
    RwV2d horizontal;
    RwMatrix matrix;
    BtlCameraKeyFrame frames[2];
    f32 cameraDistance;
    f32 edgeX;
    f32 groupRadius;
    f32 maxLen;
    f32 focusHeight;
    f32 edgeZ;
    f32 lateralOffset;
    f32 angle;
    f32 duration;
    f32 len;
    f32 scale;
    s32 fixedShot;
    s32 group;
    u16 i;
    BtlAction* work;
    BtlAction* entry;

    fixedShot = btlCameraCommandHasFlag4000(camera);
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    work = camera->action;
    if (work->target.targetedCount > 1) {
        group = btlTargetGetGenusMask(&work->target);
    } else {
        group = 3;
    }
    group = group & 0xFFFF;
    groupRadius = btlUnitGetGroupBounds(group, 1, &groupCenter, &top, NULL, 0);
    groupCenter.y = 0.75f * top;
    cameraDistance = groupRadius / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    if (cameraDistance < 1000.0f) {
        cameraDistance = 1000.0f;
    }
    btlUnitGetGroupBounds(group, 1, &optionCenter, NULL, NULL, 1);
    maxLen = 0.0f;
    for (i = 0; i < camera->action->target.targetedCount; i++) {
        entry = camera->action->target.targetedActions[i];
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
            btlUnitGetGridSphereCenter(entry->unit, &actorPos);
            delta.x = optionCenter.x - actorPos.x;
            delta.y = optionCenter.y - actorPos.y;
            delta.z = optionCenter.z - actorPos.z;
            len = RwV3dLength(&delta);
            if (!(len <= maxLen)) {
                farthest = actorPos;
                maxLen = len;
            }
        }
    }
    if (maxLen == 0.0f) {
        btlUnitGetGridSphereCenter(gBtl->actionList.head->unit, &farthest);
    }
    farthest.y = groupCenter.y;
    delta.x = farthest.x - groupCenter.x;
    delta.y = farthest.y - groupCenter.y;
    delta.z = farthest.z - groupCenter.z;
    RwV3dNormalize(&delta, &delta);
    delta.x = delta.x * groupRadius;
    delta.y = delta.y * groupRadius;
    delta.z = delta.z * groupRadius;
    edgeX = groupCenter.x + delta.x;
    edgeZ = groupCenter.z + delta.z;
    focusHeight = 1.5f * top;
    direction.x = edgeX - groupCenter.x;
    direction.z = edgeZ - groupCenter.z;
    direction.y = 0.0f;
    scale = 0.15f * RwV3dNormalize(&direction, &direction);
    direction.x = direction.x * scale;
    direction.y = direction.y * scale;
    direction.z = direction.z * scale;
    focus.x = groupCenter.x + direction.x;
    focus.y = groupCenter.y + direction.y;
    focus.z = groupCenter.z + direction.z;
    focus.y = groupCenter.y;
    if (focusHeight < 250.0f) {
        focusHeight = 250.0f;
    }
    delta.x = edgeX - focus.x;
    delta.y = focusHeight - focus.y;
    delta.z = edgeZ - focus.z;
    RwV3dNormalize(&delta, &delta);
    lateralOffset = cameraDistance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    lateralOffset *= 0.21875f;
    horizontal.x = delta.x;
    horizontal.y = delta.z;
    RwV2dNormalize(&horizontal, &horizontal);
    focus.x = focus.x + horizontal.y * lateralOffset;
    focus.z = focus.z - horizontal.x * lateralOffset;
    if (effMiscRand(NULL) & 1) {
        angle = 7.5f;
    } else {
        angle = -7.5f;
    }
    RwMatrixRotate(&matrix, &gBtlAxisY, angle, rwCOMBINEREPLACE);
    RwV3dTransformVector(&direction, &delta, &matrix);
    direction.x = direction.x * cameraDistance;
    direction.y = direction.y * cameraDistance;
    direction.z = direction.z * cameraDistance;
    frames[1].pos.x = focus.x + direction.x;
    frames[1].pos.y = focus.y + direction.y;
    frames[1].pos.z = focus.z + direction.z;
    btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &focus, &gBtlAxisY);
    if (fixedShot == 0) {
        RwMatrixRotate(&matrix, &gBtlAxisY, -angle, rwCOMBINEREPLACE);
        RwV3dTransformVector(&direction, &delta, &matrix);
        direction.x = direction.x * cameraDistance;
        direction.y = direction.y * cameraDistance;
        direction.z = direction.z * cameraDistance;
        frames[0].pos.x = focus.x + direction.x;
        frames[0].pos.y = focus.y + direction.y;
        frames[0].pos.z = focus.z + direction.z;
        btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &focus, &gBtlAxisY);
        mdlEffectStartCrossfade(0xc);
        duration = 8.0f;
    } else {
        frames[0].pos = frames[1].pos;
        switch (camera->action->target.specificId) {
        case SKILL_MEGIDOLA:
            frames[0].pos.y = 500.0f;
            focus.y = 450.0f;
            duration = 2.75f;
            break;
        case SKILL_MEGIDOLAON:
            frames[0].pos.y = 600.0f;
            focus.y = 550.0f;
            duration = 3.0f;
            break;
        case SKILL_MORNING_STAR:
            frames[0].pos.y = 800.0f;
            focus.y = 700.0f;
            duration = 3.75f;
            break;
        case SKILL_DIE_FOR_ME:
            frames[0].pos.y = 1000.0f;
            focus.y = 750.0f;
            duration = 2.5f;
            break;
        default:
            frames[0].pos.y = 500.0f;
            focus.y = 450.0f;
            duration = 2.75f;
            break;
        }
        btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &focus, &gBtlAxisY);
        mdlEffectStartCrossfade(0xc);
    }
    btlCameraClampOffsetToLimit(&frames[0], &frames[0].pos);
    btlCameraClampOffsetToLimit(&frames[1], &frames[1].pos);
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, duration);
}
#pragma opt_dead_assignments reset
#pragma opt_loop_invariants reset

/* Store the enemy skill camera mode in subState and build the corresponding shot: actor view for 1, standard
 * frames for 2 or 4, alternate frames for 3 or 5, targeting view for 6. */
// FUN_002AD680
void btlCameraInitStateSkillExecEc(BtlCamera* camera)
{
  u16 mode;

  mode = btlCameraSelectMode(camera);
  camera->subState = mode;
  switch(camera->subState) {
  case 1:
    btlCameraBuildActorFacingFrames(camera, 45.0f, 200.0f);
    break;
  case BTLCAMERA_SKILL_FOCUS:
    btlCameraSkillExecEcBuildFrames(camera,1);
    break;
  case BTLCAMERA_SKILL_GROUP:
    btlCameraSkillExecEcBuildFramesAlt(camera,1);
    break;
  case BTLCAMERA_SKILL_FOCUS_PHYSICAL:
    btlCameraSkillExecEcBuildFrames(camera,1);
    break;
  case BTLCAMERA_SKILL_GROUP_PHYSICAL:
    btlCameraSkillExecEcBuildFramesAlt(camera,1);
    break;
  case BTLCAMERA_SKILL_TARGETING:
    btlCameraFrameActionTargeting(camera, 1);
  }
  return;
}

/* Camera SKILL_EXEC_EC update: keeps the action geometry set and advances the unit's animation when the camera's wait
 * finished. */
// FUN_002AD770
void btlCameraUpdateStateSkillExecEc(BtlCamera* camera)
{
  BtlAction* action;
  BtlUnit* unit;
  RwV3d center;
  switch(camera->subState) {
  case BTLCAMERA_SKILL_FOCUS:
  case BTLCAMERA_SKILL_GROUP:
  case BTLCAMERA_SKILL_FOCUS_PHYSICAL:
  case BTLCAMERA_SKILL_GROUP_PHYSICAL:
    break;
  case 1:
    action = camera->action;
    if ((action != NULL) && ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
      unit = action->unit;
      btlUnitGetSphereWorldCenter(unit, &center);
      btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &center,
          unit->sphereRadius * unit->scale * 0.5f,
          (BTLCAMERA_GEOMETRY_REVEAL_ACTOR |
           BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
    }
    break;
  case BTLCAMERA_SKILL_TARGETING:
    if (((camera->action != NULL) && ((camera->action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0))
       && (btlCameraUnitAnimFinished(camera,camera->animUnit) != 0)) {
      btlUnitSetPersonaDrawFlag(camera->animUnit,camera->animId);
    }
  }
  return;
}


/* Builds orbit camera frames around the acting unit: rotates the offset by `angle`, scales the distance and height
 * and sets two key frames. */
// FUN_002AD880
void btlCameraFrameOrbit(BtlCamera *camera, float angle, float distanceScale, float heightScale, float minimumDistance)
{
  RwV3d sphereCenter;
  RwV3d center;
  RwV3d forward;
  RwV3d direction;
  RwV3d candidate;
  RwV3d scaledOffset;
  BtlCameraKeyFrame poses[2];
  RwMatrix rotation;
  BtlUnit *unit;
  float radius;
  float halfHeight;
  float requiredDistance;

  unit = camera->action->unit;
  btlUnitGetSphereWorldCenter(unit, &sphereCenter);
  radius = unit->sphereRadius * unit->scale;
  halfHeight = unit->height * unit->scale * 0.5f;
  center = sphereCenter;
  center.y = halfHeight * heightScale + center.y;
  if (radius > halfHeight) {
    requiredDistance = (radius * distanceScale) /
      tanf(1.2f * (camera->fovRad * 0.5f));
  } else {
    requiredDistance = (halfHeight * distanceScale) /
      tanf(camera->fovRad * 0.5f);
  }
  if (requiredDistance < minimumDistance) {
    requiredDistance = minimumDistance;
  }
  RtQuatTransformVectors(&forward, &gBtlAxisZ, 1, &unit->rot);
  scaledOffset.x = forward.x * radius;
  scaledOffset.y = forward.y * radius;
  scaledOffset.z = forward.z * radius;
  candidate.x = center.x + scaledOffset.x;
  candidate.y = center.y + scaledOffset.y;
  candidate.z = center.z + scaledOffset.z;
  candidate.y = 0.2f * halfHeight + candidate.y;
  direction.x = candidate.x - center.x;
  direction.y = candidate.y - center.y;
  direction.z = candidate.z - center.z;
  RwV3dNormalize(&direction, &direction);
  scaledOffset.x = direction.x * requiredDistance;
  scaledOffset.y = direction.y * requiredDistance;
  scaledOffset.z = direction.z * requiredDistance;
  RwMatrixRotate(&rotation, &gBtlAxisY, angle, 0);
  RwV3dTransformVector(&direction, &scaledOffset, &rotation);
  candidate.x = center.x + direction.x;
  candidate.y = center.y + direction.y;
  candidate.z = center.z + direction.z;
  btlCameraLookAtQuat(&poses[0].rot, &candidate, &center, &gBtlAxisY);
  poses[0].pos.x = center.x + direction.x;
  poses[0].pos.y = center.y + direction.y;
  poses[0].pos.z = center.z + direction.z;
  RwMatrixRotate(&rotation, &gBtlAxisY, -angle, 0);
  RwV3dTransformVector(&direction, &scaledOffset, &rotation);
  candidate.x = center.x + direction.x;
  candidate.y = center.y + direction.y;
  candidate.z = center.z + direction.z;
  btlCameraLookAtQuat(&poses[1].rot, &candidate, &center, &gBtlAxisY);
  poses[1].pos.x = center.x + direction.x;
  poses[1].pos.y = center.y + direction.y;
  poses[1].pos.z = center.z + direction.z;
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
  btlMainCurveSetPoses(&camera->curve, &poses[0], &poses[1], 1);
  btlCameraSetCurveDuration(camera, 3.5f);
}

// FUN_002ADC30

void btlCameraInitStateSkillExecOne(BtlCamera* camera)
{
  btlCameraFrameOrbit(camera,10.0f,2.0f,0.0f,250.0f);
  return;
}

// FUN_002ADC70
void btlCameraUpdateStateSkillExecOne(void)
{
}

// FUN_002ADC80
void btlCameraInitStateSkillExecRec(BtlCamera* camera)

{
  btlCameraFrameOrbit(camera,15.0f,2.0f,0.25f,400.0f);
  return;
}

// FUN_002ADCC0
void btlCameraUpdateStateSkillExecRec(void)
{
}

// FUN_002ADCD0

void btlCameraInitStateSkillExecPs(BtlCamera* camera)
{
  btlCameraFrameActionAll(camera,1);
  return;
}

// FUN_002ADD00

void btlCameraUpdateStateSkillExecPs(void)
{
  return;
}

/* W367 measured: opt_propagation off nd797 -> 635, object 1044/1088; baseline object 1068/1088. */
#pragma opt_propagation off
/* measured: btlCameraBuildCommandFramePair edit instructions 35 -> 11 with opt_pulloutconstants off (the 0.5f for each tanf argument is rebuilt per use). */
#pragma push
#pragma opt_pulloutconstants off
/* measured: btlCameraBuildCommandFramePair nd 14 -> 0 with the extent product and half fov in locals, the sum in its own local, and the floor written as adjusted > min ? adjusted : min. */
// FUN_002ADD10
u32 btlCameraBuildCommandFramePair(BtlCamera* camera, u32 mode, BtlCameraKeyFrame* first, BtlCameraKeyFrame* second)
{
    f32 distance;
    RwV3d direction;
    RwV3d diff;
    RwV3d candidate;
    RwV3d unitPosition;
    RwV3d target;
    BtlCameraKeyFrame frames[2];
    RtQuat position;
    BtlUnit* unit;
    f32 groupRadius;
    f32 scaledRadius;
    f32 normal;
    f32 height;
    f32 minRequired;
    f32 factor;
    f32 reach;
    f32 finalDistance;
    f32 unitHeight;
    f32 halfFov;

    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    groupRadius = btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 0, &target, &distance, NULL, 1);
    target.y = 0.6f * distance;
    unit = camera->action->unit;
    scaledRadius = unit->sphereRadius * unit->scale;
    scaledRadius = scaledRadius * 1.65f;
    btlUnitGetSphereWorldCenter(unit, &unitPosition);
    btlTargetBlendVectors(&position, &unitPosition, &target);
    unitPosition.y = unitPosition.y + 0.45f * (unit->height * unit->scale);
    RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &position);
    direction.x = direction.x * scaledRadius;
    direction.y = direction.y * scaledRadius;
    direction.z = direction.z * scaledRadius;
    unitPosition.x = unitPosition.x + direction.x;
    unitPosition.y = unitPosition.y + direction.y;
    unitPosition.z = unitPosition.z + direction.z;
    diff.x = unitPosition.x - target.x;
    diff.y = unitPosition.y - target.y;
    diff.z = unitPosition.z - target.z;
    normal = RwV3dNormalize(&diff, &diff);
    height = 0.8f * normal;
    candidate.x = diff.x * height;
    candidate.y = diff.y * height;
    candidate.z = diff.z * height;
    candidate.x = candidate.x + target.x;
    candidate.y = candidate.y + target.y;
    candidate.z = candidate.z + target.z;
    direction = unitPosition;
    btlCameraLookAtQuat(&frames[1].rot, &direction, &candidate, &gBtlAxisY);
    if (!(btlTargetQuatAngle(&frames[0].rot, &frames[1].rot) <= 1.5707964f)) {
        mode = 1;
    }
    halfFov = 0.5f * camera->fovRad;
    unitHeight = unit->height * unit->scale;
    reach = unitHeight / tanf(halfFov);
    finalDistance = reach + normal;
    minRequired = (0.875f * groupRadius) / tanf(0.5f * camera->fovRad);
    finalDistance = (finalDistance > minRequired) ? finalDistance : minRequired;
    RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[1].rot);
    factor = finalDistance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    factor = factor * 0.109375f;
    factor = factor * 1.25f;
    target.x = target.x + direction.z * factor;
    target.z = target.z - direction.x * factor;
    direction.x = direction.x * finalDistance;
    direction.y = direction.y * finalDistance;
    direction.z = direction.z * finalDistance;
    frames[1].pos.x = target.x + direction.x;
    frames[1].pos.y = target.y + direction.y;
    frames[1].pos.z = target.z + direction.z;
    if (frames[0].pos.y < 25.0f) {
        frames[0].pos.y = 25.0f;
    }
    if (frames[1].pos.y < 25.0f) {
        frames[1].pos.y = 25.0f;
    }
    if (first != NULL) {
        *first = frames[0];
    }
    if (second != NULL) {
        *second = frames[1];
    }
    return mode;
}
#pragma pop
#pragma opt_propagation reset

/* Ease into the command view over 1.25 seconds from TARGET, ORDER, ENCOUNT or CHANGEFORM if the turn is at most 90
 * degrees. Otherwise request a crossfade and reset the curve to the final pose. */
// FUN_002AE150
void btlCameraInitStateCommand(BtlCamera* camera)
{
  u16 st;
  int flag;
  BtlCameraKeyFrame poses[2];

  st = gBtl->camera.stateHistory[0];
  switch (st) {
  case BTLCAMERA_STATE_TARGET:
  case BTLCAMERA_STATE_ORDER:
  case BTLCAMERA_STATE_ENCOUNT:
  case BTLCAMERA_STATE_CHANGEFORM:
    flag = 0;
    break;
  default:
    flag = 1;
    break;
  }
  if (btlCameraBuildCommandFramePair(camera, flag, &poses[0], &poses[1]) != 0) {
    mdlEffectStartCrossfade(8);
    btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
    btlMainCurveReset(&camera->curve, &poses[1]);
  }
  else {
    btlMainCurveSetPoses(&camera->curve, &poses[0], &poses[1], 1);
    btlCameraSetCurveDuration(camera, 1.25f);
  }
}

// FUN_002ae250
void btlCameraUpdateStateCommand(void)
{
}

// FUN_002AE260

void btlCameraInitStatePersona(BtlCamera* camera)
{
  /* local scratch: three points, two rotations and the rotated unit direction */
  struct {
    RwV3d position;    // 0x00
    RtQuat rotation;   // 0x0c
    RwV3d eye;         // 0x1c
    RtQuat rotation2;  // 0x28
    u8 pad_38[0x08];   // 0x38
    RwV3d target;      // 0x40
    f32 targetW;       // 0x4c
    RwV3d direction;   // 0x50
    f32 directionW;    // 0x5c
    RwV3d center;      // 0x60
    f32 centerW;       // 0x6c
  } work;
  BtlUnit* unit;
  f32 radius;
  f32 height;
  f32 distance;
  f32 dx;
  f32 dy;
  f32 dz;
  f32 scale;
  f32 centerX;
  f32 centerY;
  f32 centerZ;

  unit = camera->action->unit;
  btlUnitGetSphereWorldCenter(unit, &work.center);
  radius = unit->sphereRadius * unit->scale;
  height = unit->height * unit->scale * 0.5f;
  work.center.y = height * 0.25f + work.center.y;
  if (radius > height) {
    distance = (1.25f * radius) /
      tanf(gBtlCameraFovDefault * (camera->fovRad * 0.5f));
  }
  else {
    distance = (1.25f * height) /
      tanf(camera->fovRad * 0.5f);
  }
  RtQuatTransformVectors(&work.direction, &gBtlAxisZ, 1, &unit->rot);
  scale = distance + 125.0f;
  dx = work.direction.x * scale;
  dy = work.direction.y * scale;
  dz = work.direction.z * scale;
  work.target.x = work.center.x + dx;
  work.target.y = work.center.y + dy;
  work.target.z = work.center.z + dz;
  btlCameraLookAtQuat(&work.rotation, &work.target, &work.center, &gBtlAxisY);
  centerX = work.center.x;
  work.position.x = centerX + dx;
  centerY = work.center.y;
  work.position.y = centerY + dy;
  centerZ = work.center.z;
  work.position.z = centerZ + dz;
  work.rotation2 = work.rotation;
  work.eye.x = work.direction.x * distance + centerX;
  work.eye.y = work.direction.y * distance + centerY;
  work.eye.z = work.direction.z * distance + centerZ;
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
  btlMainCurveSetPoses(&camera->curve, (BtlCameraKeyFrame *)&work.position, (BtlCameraKeyFrame *)&work.eye, 1);
  btlCameraSetCurveDuration(camera, 2.5f);
}

// FUN_002AE4C0
void btlCameraUpdateStatePersona(void)
{
}
// FUN_002AE4D0

void btlCameraInitStateOverlimit(BtlCamera* camera)
{
  /* same scratch as the non-mirrored pose frame, with the eye and target swapped */
  struct {
    RwV3d position;    // 0x00
    RtQuat rotation;   // 0x0c
    RwV3d eye;         // 0x1c
    RtQuat rotation2;  // 0x28
    u8 pad_38[0x08];   // 0x38
    RwV3d target;      // 0x40
    f32 targetW;       // 0x4c
    RwV3d direction;   // 0x50
    f32 directionW;    // 0x5c
    RwV3d center;      // 0x60
    f32 centerW;       // 0x6c
  } work;
  BtlUnit* unit;
  f32 radius;
  f32 height;
  f32 distance;
  f32 dx;
  f32 dy;
  f32 dz;
  f32 scale;
  f32 centerX;
  f32 centerY;
  f32 centerZ;

  unit = camera->action->unit;
  btlUnitGetSphereWorldCenter(unit, &work.center);
  radius = unit->sphereRadius * unit->scale;
  height = unit->height * unit->scale * 0.5f;
  work.center.y = height * 0.25f + work.center.y;
  if (radius > height) {
    distance = (1.5f * radius) /
      tanf(gBtlCameraFovDefault * (camera->fovRad * 0.5f));
  }
  else {
    distance = (1.5f * height) /
      tanf(camera->fovRad * 0.5f);
  }
  RtQuatTransformVectors(&work.direction, &gBtlAxisZ, 1, &unit->rot);
  scale = distance + 125.0f;
  dx = work.direction.x * scale;
  dy = work.direction.y * scale;
  dz = work.direction.z * scale;
  work.target.x = work.center.x + dx;
  work.target.y = work.center.y + dy;
  work.target.z = work.center.z + dz;
  btlCameraLookAtQuat(&work.rotation, &work.target, &work.center, &gBtlAxisY);
  centerX = work.center.x;
  work.position.x = centerX + dx;
  centerY = work.center.y;
  work.position.y = centerY + dy;
  centerZ = work.center.z;
  work.position.z = centerZ + dz;
  work.rotation2 = work.rotation;
  work.eye.x = work.direction.x * distance + centerX;
  work.eye.y = work.direction.y * distance + centerY;
  work.eye.z = work.direction.z * distance + centerZ;
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
  btlMainCurveSetPoses(&camera->curve, (BtlCameraKeyFrame *)&work.eye, (BtlCameraKeyFrame *)&work.position, 1);
  btlCameraSetCurveDuration(camera, 2.5f);
}


// FUN_002AE730
void btlCameraUpdateStateOverlimit(void)
{
}

/* Frames the tracked action's unit: the end pose looks at the unit's grid center from a point
 * beside the camera line, or, when the track already follows another unit, blends 85 percent of
 * that pose with 15 percent of the new one. SNAPTOTARGET restarts the curve at the end pose
 * instead of travelling to it. */
// Provisional name: runev2 bt3-skill / fnight: the TARGET camera (state 0x1d) picks the builder by camera->track.mode = btlEffectCollectGenusMask(selection): all 11 A calls had mode 1 and all 17 B calls mode 2 (28 of 28; btlCamera.c:5390-5424 switch); the A calls were one skill-list window and ten boss-fight windows, so a party-target window (Dia on a member) was not separated from other mode-1 cases and 'A' is still only 'mode 1'
// FUN_002AE740
void btlCameraTargetBuildFramesA(BtlCamera* camera, int snapToTarget)
{
    f32 top;
    f32 bottom;
    RwV2d horizontal;
    RwV3d eye;
    RwV3d center;
    RwV3d look;
    RwV3d dir;
    RwV3d gridCenter;
    BtlCameraKeyFrame poses[2];
    BtlCameraKeyFrame frames[2];
    BtlCameraQuatBlend blend;
    BtlAction* action;
    BtlAction* found;
    BtlUnit* unit;
    f32 distance;
    f32 offset;
    f32 sideOffset;
    f32 altOffset;
    f32 length;
    f32 scale;
    f32 w1;
    f32 w2;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;

    action = camera->action;
    unit = action->unit;
    found = btlFormationCurrentEntry(&action->selection);
    btlCameraKeyFrameCopy(&poses[0], &camera->pose);
    distance = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, !btlCameraAnyTargetIsDead(camera), &center, &top, &bottom, 1);
    center.y = 0.0f + bottom + 0.5f * (top - bottom);
    distance = (0.95f * distance) / tanf(1.2f * (0.5f * camera->fovRad));
    btlUnitGetGridSphereCenter(unit, &gridCenter);
    look.x = gridCenter.x;
    look.y = center.y;
    look.z = gridCenter.z;
    dir.x = look.x - center.x;
    dir.y = look.y - center.y;
    dir.z = look.z - center.z;
    length = RwV3dNormalize(&dir, &dir);
    scale = 0.5f * length;
    dir.x = dir.x * scale;
    dir.y = dir.y * scale;
    dir.z = dir.z * scale;
    eye.x = center.x + dir.x;
    eye.y = center.y + dir.y;
    eye.z = center.z + dir.z;
    look.x = gridCenter.x;
    look.y = 2.0f * top;
    look.z = gridCenter.z;
    btlCameraLookAtQuat(&frames[0].rot, &look, &eye, &gBtlAxisY);
    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &frames[0].rot);
    dir.x = dir.x * distance;
    dir.y = dir.y * distance;
    dir.z = dir.z * distance;
    offset = distance * tanf(1.2f * (0.5f * camera->fovRad));
    offset = offset * 0.21875f;
    horizontal.x = dir.x;
    horizontal.y = dir.z;
    RwV2dNormalize(&horizontal, &horizontal);
    eye.x = 0.0f + eye.x + horizontal.y * offset;
    eye.z = 0.0f + eye.z - horizontal.x * offset;
    frames[0].pos.x = eye.x + dir.x;
    frames[0].pos.y = eye.y + dir.y;
    frames[0].pos.z = eye.z + dir.z;
    if (action == found)
    {
        if (camera->track.flag == 0)
        {
            look.x = gridCenter.x;
            look.y = center.y;
            look.z = gridCenter.z;
            dir.x = look.x - center.x;
            dir.y = look.y - center.y;
            dir.z = look.z - center.z;
            length = RwV3dNormalize(&dir, &dir);
            scale = 0.95f * length;
            look.x = dir.x * scale;
            look.y = dir.y * scale;
            look.z = dir.z * scale;
            eye.x = center.x + look.x;
            eye.y = center.y + look.y;
            eye.z = center.z + look.z;
            scale = 0.5f * length;
            look.x = dir.x * scale;
            look.y = dir.y * scale;
            look.z = dir.z * scale;
            look.x = look.x + gridCenter.x;
            look.y = 1.5f * top;
            look.z = look.z + gridCenter.z;
            btlCameraLookAtQuat(&poses[1].rot, &look, &eye, &gBtlAxisY);
            RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &poses[1].rot);
            dir.x = dir.x * distance;
            dir.y = dir.y * distance;
            dir.z = dir.z * distance;
            sideOffset = distance * tanf(1.2f * (0.5f * camera->fovRad));
    sideOffset = sideOffset * 0.21875f;
            horizontal.x = dir.x;
            horizontal.y = dir.z;
            RwV2dNormalize(&horizontal, &horizontal);
            eye.x = 0.0f + eye.x + horizontal.y * sideOffset;
            eye.z = 0.0f + eye.z - horizontal.x * sideOffset;
            poses[1].pos.x = eye.x + dir.x;
            poses[1].pos.y = eye.y + dir.y;
            poses[1].pos.z = eye.z + dir.z;
        }
        else
        {
            btlCameraKeyFrameCopy3(&poses[1], &frames[0]);
        }
    }
    else
    {
        btlUnitGetGridSphereCenter(found->unit, &eye);
        btlCameraLookAtQuat(&frames[1].rot, &look, &eye, &gBtlAxisY);
        RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &frames[1].rot);
        dir.x = dir.x * distance;
        dir.y = dir.y * distance;
        dir.z = dir.z * distance;
        altOffset = distance * tanf(1.2f * (0.5f * camera->fovRad));
    altOffset = altOffset * 0.21875f;
        horizontal.x = dir.x;
        horizontal.y = dir.z;
        RwV2dNormalize(&horizontal, &horizontal);
        eye.x = 0.0f + eye.x + horizontal.y * altOffset;
        eye.z = 0.0f + eye.z - horizontal.x * altOffset;
        frames[1].pos.x = eye.x + dir.x;
        frames[1].pos.y = eye.y + dir.y;
        frames[1].pos.z = eye.z + dir.z;
        if (camera->track.flag == 0)
        {
            FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
            w1 = 0.85f;
            w2 = 0.15f;
            if (blend.flag == 0)
            {
                x = w1 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13B * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w1 = x + r * r2;
                x = w2 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13B * x2;
                r = sBtlCameraSinC9B + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w2 = x + r * r2;
            }
            poses[1].rot.imag.x = blend.first.imag.x * w1;
            poses[1].rot.imag.y = blend.first.imag.y * w1;
            poses[1].rot.imag.z = blend.first.imag.z * w1;
            poses[1].rot.imag.x = 0.0f + poses[1].rot.imag.x + blend.second.imag.x * w2;
            poses[1].rot.imag.y = 0.0f + poses[1].rot.imag.y + blend.second.imag.y * w2;
            poses[1].rot.imag.z = 0.0f + poses[1].rot.imag.z + blend.second.imag.z * w2;
            poses[1].rot.real = blend.first.real * w1 + blend.second.real * w2;
            frames[0].pos.x = frames[0].pos.x * 0.85f;
            frames[0].pos.y = frames[0].pos.y * 0.85f;
            frames[0].pos.z = frames[0].pos.z * 0.85f;
            frames[1].pos.x = frames[1].pos.x * 0.15f;
            frames[1].pos.y = frames[1].pos.y * 0.15f;
            frames[1].pos.z = frames[1].pos.z * 0.15f;
            poses[1].pos.x = frames[0].pos.x + frames[1].pos.x;
            poses[1].pos.y = frames[0].pos.y + frames[1].pos.y;
            poses[1].pos.z = frames[0].pos.z + frames[1].pos.z;
        }
        else
        {
            btlCameraKeyFrameCopy3(&poses[1], &frames[0]);
        }
    }
    btlCameraClampOffsetToLimit(&poses[1], &poses[1].pos);
    if (snapToTarget != 0)
    {
        btlMainCurveReset(&camera->curve, &poses[1]);
    }
    else
    {
        btlMainCurveSetPoses(&camera->curve, &poses[0], &poses[1], 1);
        btlCameraSetCurveDuration(camera, 0.75f);
    }
}

/* Frames the tracked action's unit from the side of the unit the track switches to: both end poses look at the grid center of the unit
 * (raised to its body top), the camera backs off to a distance that fits the group, and a track that already follows another unit blends
 * 82.5 percent of the first pose with 17.5 percent of the second. SNAPTOTARGET restarts the curve at the end pose instead of travelling to it. */
// Provisional name: runev2 bt3-attack / visit / reaper / skill: all 17 B calls (every Attack target window) had track.mode 2 (enemy-side selection by the genus mask), A calls mode 1 (28 of 28); the poses of A and B were not compared
// FUN_002AEF80
void btlCameraTargetBuildFramesB(BtlCamera* camera, int snapToTarget)
{
    f32 top;
    f32 bottom;
    RwV3d center;
    RwV3d look;
    RwV3d dir;
    RwV3d eye;
    RwV3d unitPos;
    RwV3d foundPos;
    RwV2d horizontal;
    RwV3d look3;
    RwV3d look2;
    BtlCameraKeyFrame poses[2];
    BtlCameraKeyFrame frames[2];
    BtlCameraQuatBlend blend;
    BtlAction* action;
    BtlAction* found;
    BtlUnit* unit;
    u16 groupMask;
    f32 extent;
    f32 unitHeight;
    f32 radius;
    f32 minDistance;
    f32 distance;
    f32 bodyTop;
    f32 scale;
    f32 offset;
    f32 w1;
    f32 w2;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;

    action = camera->action;
    found = btlFormationCurrentEntry(&action->selection);
    unit = action->unit;
    btlCameraKeyFrameCopy(&poses[0], &camera->pose);
    groupMask = 1 << found->unit->genus;
    extent = btlUnitGetGroupBounds(groupMask, 1, &center, &top, &bottom, 1);
    btlUnitGetGridSphereCenter(unit, &unitPos);
    unitHeight = unit->height * unit->scale;
    radius = unit->sphereRadius * unit->scale;
    btlUnitGetGridSphereCenter(found->unit, &foundPos);
    scale = 0.5f * unitHeight;
    bodyTop = unitPos.y + scale;
    if (center.y < bodyTop)
    {
        center.y = 0.5f * bodyTop;
    }
    if (top < bodyTop)
    {
        top = bodyTop;
    }
    look = unitPos;
    look.y = center.y;
    dir.x = look.x - center.x;
    dir.y = look.y - center.y;
    dir.z = look.z - center.z;
    RwV3dNormalize(&dir, &dir);
    scale = 0.3f * extent;
    dir.x = dir.x * scale;
    dir.y = dir.y * scale;
    dir.z = dir.z * scale;
    center.x = center.x + dir.x;
    center.y = center.y + dir.y;
    center.z = center.z + dir.z;
    look2 = unitPos;
    look2.y = center.y;
    dir.x = look2.x - center.x;
    dir.y = look2.y - center.y;
    dir.z = look2.z - center.z;
    RwV3dNormalize(&dir, &dir);
    scale = radius + center.y / tanf(0.5f * camera->fovRad);
    dir.x = dir.x * scale;
    dir.y = dir.y * scale;
    dir.z = dir.z * scale;
    eye.x = look2.x + dir.x;
    eye.y = look2.y + dir.y;
    eye.z = look2.z + dir.z;
    eye.y = 1.6f * top;
    btlCameraLookAtQuat(&frames[0].rot, &eye, &center, &gBtlAxisY);
    distance = btlTargetGetPointDistance(&eye, &center);
    minDistance = (1.15f * extent) / tanf(1.2f * (0.5f * camera->fovRad));
    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &frames[0].rot);
    distance = (distance > minDistance) ? distance : minDistance;
    if (distance < 1100)
    {
        distance = 1100;
    }
    dir.x = dir.x * distance;
    dir.y = dir.y * distance;
    dir.z = dir.z * distance;
    offset = distance * tanf(1.2f * (0.5f * camera->fovRad));
    offset = offset * 0.21875f;
    horizontal.x = dir.x;
    horizontal.y = dir.z;
    RwV2dNormalize(&horizontal, &horizontal);
    center.x = 0.0f + center.x + horizontal.y * offset;
    center.z = 0.0f + center.z - horizontal.x * offset;
    frames[0].pos.x = center.x + dir.x;
    frames[0].pos.y = center.y + dir.y;
    frames[0].pos.z = center.z + dir.z;
    look3 = unitPos;
    look3.y = center.y;
    dir.x = look3.x - foundPos.x;
    dir.y = look3.y - foundPos.y;
    dir.z = look3.z - foundPos.z;
    RwV3dNormalize(&dir, &dir);
    scale = radius + center.y / tanf(0.5f * camera->fovRad);
    dir.x = dir.x * scale;
    dir.y = dir.y * scale;
    dir.z = dir.z * scale;
    eye.x = look3.x + dir.x;
    eye.y = look3.y + dir.y;
    eye.z = look3.z + dir.z;
    eye.y = 1.6f * top;
    btlCameraLookAtQuat(&frames[1].rot, &eye, &foundPos, &gBtlAxisY);
    distance = btlTargetGetPointDistance(&eye, &foundPos);
    minDistance = (1.1f * extent) / tanf(1.2f * (0.5f * camera->fovRad));
    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &frames[1].rot);
    distance = (distance > minDistance) ? distance : minDistance;
    if (distance < 1100)
    {
        distance = 1100;
    }
    dir.x = dir.x * distance;
    dir.y = dir.y * distance;
    dir.z = dir.z * distance;
    offset = distance * tanf(1.2f * (0.5f * camera->fovRad));
    offset = offset * 0.21875f;
    horizontal.x = dir.x;
    horizontal.y = dir.z;
    RwV2dNormalize(&horizontal, &horizontal);
    center.x = 0.0f + center.x + horizontal.y * offset;
    /* retail repeats the center adjustment of the first pose here, although this pose is built from foundPos */
    center.z = 0.0f + center.z - horizontal.x * offset;
    frames[1].pos.x = foundPos.x + dir.x;
    frames[1].pos.y = foundPos.y + dir.y;
    frames[1].pos.z = foundPos.z + dir.z;
    if (camera->track.flag == 0)
    {
        FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
        w1 = 0.825f;
        w2 = 0.175f;
        if (blend.flag == 0)
        {
            x = w1 * blend.scalar;
            x2 = x * x;
            r = (-2.505076e-08f) + sBtlCameraSinC13B * x2;
            r = sBtlCameraSinC9B + x2 * r;
            r = (-0.0001984127f) + x2 * r;
            r = 0.008333334f + x2 * r;
            r2 = (-0.16666667f) + x2 * r;
            r = x2 * x;
            w1 = x + r * r2;
            x = w2 * blend.scalar;
            x2 = x * x;
            r = (-2.505076e-08f) + sBtlCameraSinC13B * x2;
            r = sBtlCameraSinC9B + x2 * r;
            r = (-0.0001984127f) + x2 * r;
            r = 0.008333334f + x2 * r;
            r2 = (-0.16666667f) + x2 * r;
            r = x2 * x;
            w2 = x + r * r2;
        }
        poses[1].rot.imag.x = blend.first.imag.x * w1;
        poses[1].rot.imag.y = blend.first.imag.y * w1;
        poses[1].rot.imag.z = blend.first.imag.z * w1;
        poses[1].rot.imag.x = 0.0f + poses[1].rot.imag.x + blend.second.imag.x * w2;
        poses[1].rot.imag.y = 0.0f + poses[1].rot.imag.y + blend.second.imag.y * w2;
        poses[1].rot.imag.z = 0.0f + poses[1].rot.imag.z + blend.second.imag.z * w2;
        poses[1].rot.real = blend.first.real * w1 + blend.second.real * w2;
        frames[0].pos.x = frames[0].pos.x * 0.825f;
        frames[0].pos.y = frames[0].pos.y * 0.825f;
        frames[0].pos.z = frames[0].pos.z * 0.825f;
        frames[1].pos.x = frames[1].pos.x * 0.175f;
        frames[1].pos.y = frames[1].pos.y * 0.175f;
        frames[1].pos.z = frames[1].pos.z * 0.175f;
        poses[1].pos.x = frames[0].pos.x + frames[1].pos.x;
        poses[1].pos.y = frames[0].pos.y + frames[1].pos.y;
        poses[1].pos.z = frames[0].pos.z + frames[1].pos.z;
    }
    else
    {
        btlCameraKeyFrameCopy3(&poses[1], &frames[0]);
    }
    if (snapToTarget != 0)
    {
        btlMainCurveReset(&camera->curve, &poses[1]);
    }
    else
    {
        btlMainCurveSetPoses(&camera->curve, &poses[0], &poses[1], 1);
        btlCameraSetCurveDuration(camera, 0.75f);
    }
}


// FUN_002AF7F0
void btlCameraInitStateTarget(BtlCamera* camera)
{
  BtlAction* action;
  u16 id;
  u16 value;
  action = camera->action;
  id = action->target.specificId;
  value = btlTargetSelectionCollectForSkill(action,0,id,0);
  camera->track.flag = value;
  value = btlEffectCollectGenusMask(&action->selection);
  camera->track.mode = value;
  camera->track.action = NULL;
  return;
}

/* Camera TARGET update: re-frames with btlCameraTargetBuildFramesA or btlCameraTargetBuildFramesB for the current selection entry. */
// FUN_002AF850
void btlCameraUpdateStateTarget(BtlCamera* camera)
{
  BtlAction* found;
  BtlAction* current;
  int armed;
  found = btlFormationCurrentEntry(&camera->action->selection);
  if (found == 0 || (current = camera->track.action) == found || (current != 0 && camera->track.flag != 0)) {
    return;
  }
  if (current == 0) {
    switch (gBtl->camera.stateHistory[0]) {
    case BTLCAMERA_STATE_COMMAND:
    case BTLCAMERA_STATE_ORDER:
    case BTLCAMERA_STATE_ENCOUNT:
    case BTLCAMERA_STATE_CHANGEFORM:
      armed = 0;
      break;
    default:
      armed = 1;
      break;
    }
  }
  else {
    armed = 0;
  }
  camera->track.action = found;
  switch (camera->track.mode) {
  case 2:
    btlCameraTargetBuildFramesB(camera, armed);
    break;
  case 1:
  default:
    btlCameraTargetBuildFramesA(camera, armed);
    break;
  }
}


#pragma opt_propagation reset
/* Camera ATTACK_SHORT init: builds the close attack frames from the sphere centres, the angle to the target and the
 * unit direction (key frames for the curve). */
// FUN_002AF960
void btlCameraInitStateAttackShort(BtlCamera* camera)
{
    RwV2d horiz;
    RwV3d candidate;
    RwV3d eyeAdj;
    RwV3d direction;
    RwV3d sideDirection;
    RwV3d center;
    RwV3d selectedCenter;
    RwV3d unitPoint;
    RwV3d targetCenter;
    RtQuat blended;
    RtQuat rots[2];
    BtlCameraQuatBlend blend;
    BtlCameraKeyFrame frames[2];
    BtlUnit* unit;
    BtlUnit* target;
    f32 radius;
    f32 sideOffset;
    f32 height;
    f32 angle;
    f32 ratio;
    f32 w1;
    f32 x;
    f32 x2;
    f32 r;
    f32 r2;
    f32 dist;
    f32 selectedRadius;
    f32 dot;
    f32 sideLength;
    unit = camera->action->unit;
    target = camera->action->target.targetedActions[0]->unit;
    camera->attackShortTarget = camera->action->target.targetedActions[0];
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    unitPoint.x = unit->moveTargetPos.x;
    unitPoint.y = unit->sphereCenter.y * unit->scale;
    unitPoint.z = unit->moveTargetPos.z;
    btlUnitGetSphereCenterTowardTarget(target, unit, &targetCenter);
    {
        f32 targetHeight;
    height = unit->height * unit->scale;
    height = unitPoint.y + 0.15f * height;
    ratio = target->height * target->scale;
    targetHeight = targetCenter.y + 0.15f * ratio;
    height = height + targetHeight;
    radius = unit->stoppingDistance;
    radius += unit->sphereRadius * unit->scale;
    radius += target->sphereRadius * target->scale;
    targetCenter.y = 0.0f;
    unitPoint.y = 0.0f;
    direction.x = unit->moveTargetPos.x - targetCenter.x;
    direction.y = unit->moveTargetPos.y - unitPoint.y;
    direction.z = unit->moveTargetPos.z - targetCenter.z;
    RwV3dNormalize(&direction, &direction);
    targetHeight = 0.25f * radius;
    center.x = direction.x * targetHeight;
    center.y = direction.y * targetHeight;
    center.z = direction.z * targetHeight;
    center.x = targetCenter.x + center.x;
    center.y = targetCenter.y + center.y;
    center.z = targetCenter.z + center.z;
    {
        f32 halfHeight;
    halfHeight = 0.5f * height;
    center.y = halfHeight;
    eyeAdj = frames[0].pos;
    eyeAdj.y = height;
    camera->focus.radius =
        0.5f * unit->stoppingDistance;
    camera->focus.position = center;
    btlCameraLookAtQuat(&frames[1].rot, &eyeAdj, &center, &gBtlAxisY);
    height = radius;
    height += unit->sphereRadius * unit->scale;
    height += target->sphereRadius * target->scale;
    angle = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    if (angle > 0.5235988f)
    {
        ratio = 0.5235988f / angle;
        FUN_004be310(&frames[0].rot, &frames[1].rot, &blend);
        if (ratio <= 0.0f)
        {
            blended = frames[0].rot;
        }
        else if (1.0f <= ratio)
        {
            blended = frames[1].rot;
        }
        else
        {
            w1 = 1.0f - ratio;
            if (blend.flag == 0)
            {
                x = w1 * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13A * x2;
                r = sBtlCameraSinC9A + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                w1 = x + r * r2;
                x = ratio * blend.scalar;
                x2 = x * x;
                r = (-2.505076e-08f) + sBtlCameraSinC13A * x2;
                r = sBtlCameraSinC9A + x2 * r;
                r = (-0.0001984127f) + x2 * r;
                r = 0.008333334f + x2 * r;
                r2 = (-0.16666667f) + x2 * r;
                r = x2 * x;
                ratio = x + r * r2;
            }
            blended.imag.x = blend.first.imag.x * w1;
            blended.imag.y = blend.first.imag.y * w1;
            blended.imag.z = blend.first.imag.z * w1;
            blended.imag.x = 0.0f + blended.imag.x + blend.second.imag.x * ratio;
            blended.imag.y = 0.0f + blended.imag.y + blend.second.imag.y * ratio;
            blended.imag.z = 0.0f + blended.imag.z + blend.second.imag.z * ratio;
            blended.real = blend.first.real * w1 + blend.second.real * ratio;
        }
        RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &blended);
        eyeAdj.x = eyeAdj.x + center.x;
        eyeAdj.y = eyeAdj.y + center.y;
        eyeAdj.z = eyeAdj.z + center.z;
        btlCameraLookAtQuat(&frames[1].rot, &eyeAdj, &center, &gBtlAxisY);
    }
    else if (angle < 0.08726646f)
    {
        RtQuatRotate(&frames[1].rot, &gBtlAxisY, 30.000002f, rwCOMBINEPOSTCONCAT);
    }
    if (height < 450.0f)
    {
        height = 450.0f;
    }
    dist = (0.5f * height) /
           tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &frames[1].rot);
    direction.y = eyeAdj.y;
    RwV3dNormalize(&direction, &direction);
    angle = eyeAdj.x * direction.x +
            eyeAdj.y * direction.y +
            eyeAdj.z * direction.z;
    if (angle >= 0.0f)
    {
        selectedRadius = unit->sphereRadius * unit->scale;
        selectedCenter = unitPoint;
    }
    else
    {
        selectedRadius = target->sphereRadius * target->scale;
        selectedCenter = targetCenter;
    }
    candidate.x = targetCenter.x + direction.z * selectedRadius;
    candidate.y = center.y;
    candidate.z = targetCenter.z - direction.x * selectedRadius;
    sideDirection.x = candidate.x - center.x;
    sideDirection.y = candidate.y - center.y;
    sideDirection.z = candidate.z - center.z;
    RwV3dNormalize(&sideDirection, &sideDirection);
    dot = 0.0f +
          sideDirection.x * direction.x +
          sideDirection.y * direction.y +
          sideDirection.z * direction.z;
    if (fabsf(angle) > fabsf(dot) &&
        dot != 0.0f && angle != 0.0f)
    {
        horiz.x = center.x - selectedCenter.x;
        horiz.y = center.z - selectedCenter.z;
        sideLength = RwV2dLength(&horiz);
        candidate.y = center.y + halfHeight * sideLength / dist;
        candidate.x = selectedCenter.x + direction.z * selectedRadius;
        candidate.z = selectedCenter.z - direction.x * selectedRadius;
        btlCameraLookAtQuat(&rots[0], &candidate, &center, &gBtlAxisY);
        angle = btlTargetQuatAngle(&frames[0].rot, &rots[0]);
        candidate.x = selectedCenter.x - direction.z * selectedRadius;
        candidate.z = selectedCenter.z + direction.x * selectedRadius;
        btlCameraLookAtQuat(&rots[1], &candidate, &center, &gBtlAxisY);
        ratio = btlTargetQuatAngle(&frames[0].rot, &rots[1]);
        if (angle < ratio)
        {
            frames[1].rot = rots[0];
        }
        else
        {
            frames[1].rot = rots[1];
        }
        RtQuatTransformVectors(&eyeAdj, &gBtlAxisNegZ, 1, &frames[1].rot);
    }
    eyeAdj.x = eyeAdj.x * dist;
    eyeAdj.y = eyeAdj.y * dist;
    eyeAdj.z = eyeAdj.z * dist;
    sideOffset = dist * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    sideOffset = sideOffset * 0.21875f;
    horiz.x = eyeAdj.x;
    horiz.y = eyeAdj.z;
    RwV2dNormalize(&horiz, &horiz);
    center.x = 0.0f + center.x + horiz.y * sideOffset;
    center.z = 0.0f + center.z - horiz.x * sideOffset;
    frames[1].pos.x = center.x + eyeAdj.x;
    frames[1].pos.y = center.y + eyeAdj.y;
    frames[1].pos.z = center.z + eyeAdj.z;
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, 1.0f);
    }
    }
}
#pragma opt_dead_assignments off
#pragma opt_lifetimes on
// FUN_002B0210
void btlCameraUpdateStateAttackShort(int cameraAddress)
{
  BtlCamera* camera;
  BtlAction* action;

  camera = (BtlCamera*)cameraAddress;
  action = camera->action;
  if (((action != NULL) && (action->target.targetedCount == 1)) &&
      (camera->attackShortTarget == action->target.targetedActions[0]) &&
      ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
    btlCameraSetupActionGeometry(action, &camera->pose.pos, &camera->focus.position,
        camera->focus.radius,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS |
         BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
  }
  return;
}


#pragma opt_lifetimes reset
#pragma opt_dead_assignments reset
/* Frames the acting unit against its first target: picks the side of the pair the camera is on, places the eye beside
 * the nearer unit and either cuts there (no limit, or the turn is larger than the limit in degrees) or blends to it at a
 * speed scaled by how much of the limit the turn uses.
 * The angle limit is the second parameter: retail saves f12 between a0 and a1 (mov.s f26,f12 at 002b02c4).
 * The float locals are declared in the order that gives retail's callee-saved registers (f20 targetTop / baseY / speed,
 * f21 distance / baseZ, f22 forwardDot / viewRadius, f23 targetRadius, f24 actorRadius, f25 geometry, f26 limit,
 * f27 side / reach, f28 liftedY / angleScale); the order was derived with the colouring model, not by search. */
// FUN_002B0280
void btlCameraAttackLongBuildFrames(BtlCamera* camera, float angleLimit, s32 reverse, s32 preserveSide)
{
    RwV3d actorCenter;
    RwV3d targetCenter;
    RwV3d center;
    RwV3d focus;
    RwV3d direction;
    RwV3d eye;
    RwV3d savedDirection;
    RwV2d projectedCenter;
    RwV2d projection;
    struct { RwV2d horizontal; RwV2d camera;
             RwV2d focus; RwV2d eye; } plane;
    BtlCameraKeyFrame frames[2];
    BtlAction* action;
    BtlUnit* actor;
    BtlUnit* target;
    BtlUnit* otherUnit;
    BtlUnit* viewUnit;
    f32 geometry;
    f32 actorRadius;
    f32 scale;
    f32 distance;
    f32 targetRadius;
    f32 tangent;
    f32 angleScale;
    f32 forwardDot;
    f32 baseZ;
    f32 speed;
    f32 viewRadius;
    f32 heightBonus;
    f32 side;
    f32 baseY;
    f32 limit;
    f32 liftedY;
    f32 reach;
    f32 targetTop;
    f32 difference;

    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    action = camera->action;
    actor = action->unit;
    target = action->target.targetedActions[0]->unit;
    btlUnitGetSphereWorldCenter(actor, &actorCenter);
    btlUnitGetSphereWorldCenter(target, &targetCenter);
    targetTop = targetCenter.y + 0.5f * (target->height * target->scale);
    if (targetCenter.y < 125.0f) targetCenter.y = 125.0f;
    actorRadius = actor->sphereRadius * actor->scale;
    targetRadius = target->sphereRadius * target->scale;
    direction.x = actorCenter.x - targetCenter.x;
    direction.y = actorCenter.y - targetCenter.y;
    direction.z = actorCenter.z - targetCenter.z;
    distance = RwV3dNormalize(&direction, &direction);
    scale = 0.35f * distance;
    focus.x = direction.x * scale;
    focus.y = direction.y * scale;
    focus.z = direction.z * scale;
    focus.x += targetCenter.x;
    focus.y += targetCenter.y;
    focus.z += targetCenter.z;
    plane.camera.x = camera->pose.pos.x - focus.x;
    plane.camera.y = camera->pose.pos.z - focus.z;
    RwV2dNormalize(&plane.camera, &plane.camera);
    plane.horizontal.x = direction.x;
    plane.horizontal.y = direction.z;
    forwardDot = plane.horizontal.x * plane.camera.x + plane.horizontal.y * plane.camera.y;
    if ((!(forwardDot < 0.0f) || preserveSide == 1) && reverse == 0) {
        viewUnit = actor;
        otherUnit = target;
        center = actorCenter;
        side = 2.5f * (actor->sphereRadius * actor->scale);
        if (actor->genus == UNIT_GENUS_PC && (actor->charId == PC_AIGIS || btlTargetIsAnswerLeader(actor) != 0) && datCalcGetWeaponAttackVariant(actor->datUnit) == 2 &&
            btlCameraHasSkillFramingException(camera) == 0) {
            heightBonus = 85.0f;
        } else {
            heightBonus = 0.0f;
        }
        if (targetTop <= 400.0f) {
            focus.y = focus.y + 0.3f * (target->height * target->scale);
        } else {
            focus.y = focus.y + 0.05f * (target->height * target->scale);
        }
        plane.horizontal.x = direction.z;
        plane.horizontal.y = -direction.x;
        geometry = plane.horizontal.x * plane.camera.x + plane.horizontal.y * plane.camera.y;
        baseY = center.y;
        liftedY = heightBonus + baseY;
        eye.y = liftedY + 0.5f * (actor->height * actor->scale);
        if (!(geometry < 0.0f)) {
            eye.x = center.x + direction.z * side;
            baseZ = center.z;
            eye.z = baseZ - direction.x * side;
        } else {
            eye.x = center.x - direction.z * side;
            baseZ = center.z;
            eye.z = baseZ + direction.x * side;
            savedDirection = direction;
        }
        btlCameraLookAtQuat(&frames[1].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[1].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = center.x;
        projectedCenter.y = baseZ;
        reach = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        reach = reach + 2.0f * (actor->sphereRadius * actor->scale);
        eye.x = projection.x;
        eye.y = liftedY + 0.25f * (actor->height * actor->scale);
        eye.z = projection.y;
        angleScale = 1.2f;
        scale = reach / tanf(angleScale * (0.5f * camera->fovRad));
        direction.x *= scale;
        direction.y *= scale;
        direction.z *= scale;
        if (geometry < 0.0f) {
            side = 2.0f * (actor->sphereRadius * actor->scale);
            eye.x = eye.x + savedDirection.z * side;
            eye.z = eye.z - savedDirection.x * side;
        }
        frames[1].pos.x = eye.x + direction.x;
        frames[1].pos.y = eye.y + direction.y;
        frames[1].pos.z = eye.z + direction.z;
    } else {
        f32 side;
        viewUnit = target;
        otherUnit = actor;
        scale = 0.5f * distance;
        focus.x = direction.x * scale;
        focus.y = direction.y * scale;
        focus.z = direction.z * scale;
        focus.x += targetCenter.x;
        focus.y += targetCenter.y;
        focus.z += targetCenter.z;
        center = targetCenter;
        side = 1.25f * (target->sphereRadius * target->scale);
        plane.horizontal.x = direction.z;
        plane.horizontal.y = -direction.x;
        geometry = plane.horizontal.x * plane.camera.x + plane.horizontal.y * plane.camera.y;
        baseY = center.y;
        eye.y = baseY;
        if (baseY < actorCenter.y) eye.y = actorCenter.y;
        if (!(geometry < 0.0f)) {
            eye.x = center.x + direction.z * side;
            baseZ = center.z;
            eye.z = baseZ - direction.x * side;
            savedDirection = direction;
        } else {
            eye.x = center.x - direction.z * side;
            baseZ = center.z;
            eye.z = baseZ + direction.x * side;
        }
        btlCameraLookAtQuat(&frames[1].rot, &eye, &focus, &gBtlAxisY);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[1].rot);
        plane.focus.x = focus.x;
        plane.focus.y = focus.z;
        plane.eye.x = eye.x;
        plane.eye.y = eye.z;
        projectedCenter.x = center.x;
        projectedCenter.y = baseZ;
        reach = btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
        reach = reach + 1.5f * (target->sphereRadius * target->scale);
        eye.x = projection.x;
        eye.y = baseY;
        eye.z = projection.y;
        angleScale = 1.2f;
        scale = reach / tanf(angleScale * (0.5f * camera->fovRad));
        if (scale < 550.0f) scale = 550.0f;
        direction.x *= scale;
        direction.y *= scale;
        direction.z *= scale;
        if (!(geometry < 0.0f)) {
            side = 0.5f * (target->sphereRadius * target->scale);
            eye.x = eye.x - savedDirection.z * side;
            eye.z = eye.z + savedDirection.x * side;
        }
        frames[1].pos.x = eye.x + direction.x;
        frames[1].pos.y = eye.y + direction.y;
        frames[1].pos.z = eye.z + direction.z;
    }
    difference = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    if (angleLimit <= 0.0f || !(difference <= (limit = sBtlCameraDegToRadB * angleLimit))) {
        if (forwardDot < 0.0f) {
            btlMainCurveReset(&camera->curve, &frames[1]);
            RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[1].rot);
            direction.x *= 200.0f;
            direction.y *= 200.0f;
            direction.z *= 200.0f;
            frames[0].pos.x = frames[1].pos.x + direction.x;
            frames[0].pos.y = frames[1].pos.y + direction.y;
            frames[0].pos.z = frames[1].pos.z + direction.z;
            frames[0].rot = frames[1].rot;
            if (frames[0].pos.y < 25.0f) frames[0].pos.y = 25.0f;
            if (frames[1].pos.y < 25.0f) frames[1].pos.y = 25.0f;
            btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
            btlCameraSetCurveDuration(camera, 1.15f);
        } else {
            viewRadius = viewUnit->sphereRadius * viewUnit->scale;
            direction.x = actorCenter.x - targetCenter.x;
            direction.y = actorCenter.y - targetCenter.y;
            direction.z = actorCenter.z - targetCenter.z;
            RwV3dNormalize(&direction, &direction);
            eye.y = baseY + 0.6f * (viewUnit->height * viewUnit->scale);
            if (!(geometry < 0.0f)) {
                eye.x = center.x - direction.z * viewRadius;
                eye.z = baseZ + direction.x * viewRadius;
            } else {
                eye.x = center.x + direction.z * viewRadius;
                eye.z = baseZ - direction.x * viewRadius;
            }
            btlCameraLookAtQuat(&frames[0].rot, &eye, &focus, &gBtlAxisY);
            RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &frames[0].rot);
            plane.focus.x = focus.x;
            plane.focus.y = focus.z;
            plane.eye.x = eye.x;
            plane.eye.y = eye.z;
            projectedCenter.x = center.x;
            projectedCenter.y = baseZ;
            btlTargetPointLineDistance(&plane.focus, &plane.eye, &projectedCenter, &projection);
            eye.x = projection.x;
            eye.y = baseY + 0.6f * (viewUnit->height * viewUnit->scale);
            eye.z = projection.y;
            tangent = tanf(angleScale * (0.5f * camera->fovRad));
            scale = (4.0f * (viewUnit->sphereRadius * viewUnit->scale)) / tangent;
            direction.x *= scale;
            direction.y *= scale;
            direction.z *= scale;
            frames[0].pos.x = eye.x + direction.x;
            frames[0].pos.y = eye.y + direction.y;
            frames[0].pos.z = eye.z + direction.z;
            if (frames[0].pos.y < 25.0f) frames[0].pos.y = 25.0f;
            if (frames[1].pos.y < 25.0f) frames[1].pos.y = 25.0f;
            btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
            btlCameraSetCurveDuration(camera, 1.15f);
        }
        actorRadius = actorRadius > targetRadius ? actorRadius : targetRadius;
        btlCameraSetupActionGeometry(camera->action, &otherUnit->pos, &frames[1].pos, actorRadius,
            (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
        return;
    }
    actorRadius = actorRadius > targetRadius ? actorRadius : targetRadius;
    btlCameraSetupActionGeometry(camera->action, &otherUnit->pos, &frames[1].pos, actorRadius,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS |
         BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
    if (frames[0].pos.y < 25.0f) frames[0].pos.y = 25.0f;
    if (frames[1].pos.y < 25.0f) frames[1].pos.y = 25.0f;
    difference = btlTargetQuatAngle(&frames[0].rot, &frames[1].rot);
    speed = 1.25f;
    if (!(difference <= 0.0f)) {
        scale = limit / difference;
        if (!(scale <= 1.0f)) {
            scale *= 0.85f;
            speed = scale;
        } else speed = 0.85f;
        if (!(speed <= 1.25f)) speed = 1.25f;
    }
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, speed);
}

// FUN_002b1020

void btlCameraInitStateAttackLong(BtlCamera* camera)
{
  btlCameraAttackLongBuildFrames(camera, 50.0f, 0, 0);
  return;
}

// FUN_002b1050
void btlCameraUpdateStateAttackLong(void)
{
}

#pragma opt_propagation reset
/* Builds the sweeping key frames of the ATTACK_COMB camera: rotates the offset by sweepAngle around the target over
 * `duration`. */
// FUN_002b1060
void btlCameraFrameSweep(BtlCamera* camera, f32 sweepAngle, f32 duration)
{
    RwV2d xz;
    RwV3d alternateEye;
    RwV3d viewDirection;
    RwV3d direction;
    RwV3d alternateDirection;
    RwV3d focus;
    RwV3d basePosition;
    RwV3d actorPosition;
    RwV3d targetPosition;
    struct
    {
        RwV2d perp;
        RwV2d horiz;
    } horizontal;
    RtQuat secondRotation;
    RtQuat firstRotation;
    RwMatrix matrix;
    BtlCameraKeyFrame frames[2];
    BtlUnit* actor;
    BtlUnit* target;
    f32 distance;
    f32 height;
    f32 extent;
    f32 sideDot;
    f32 alignmentDot;
    f32 alternateDot;
    f32 tanHalfFov;
    f32 finalTanHalfFov;
    f32 halfHeight;
    f32 lateralOffset;
    f32 firstAngle;
    f32 secondAngle;
    f32 horizontalLength;
    f32 baseZ;
    f32 srcProd;

    actor = camera->action->unit;
    target = camera->action->target.targetedActions[0]->unit;
    btlCameraKeyFrameCopy(&frames[0], &camera->pose);
    actorPosition.x = actor->moveTargetPos.x;
    actorPosition.y = actor->sphereCenter.y * actor->scale;
    actorPosition.z = actor->moveTargetPos.z;
    btlUnitGetSphereWorldCenter(target, &targetPosition);
    srcProd = actor->height * actor->scale;
    height = 0.0f + actorPosition.y + 0.15f * srcProd;
    srcProd = target->height * target->scale;
    height += 0.0f + targetPosition.y + 0.15f * srcProd;
    extent = 0.0f + actor->stoppingDistance;
    extent += actor->sphereRadius * actor->scale;
    extent += target->sphereRadius * target->scale;
    targetPosition.y = 0.0f;
    actorPosition.y = 0.0f;
    direction.x = actor->moveTargetPos.x - targetPosition.x;
    direction.y = actor->moveTargetPos.y - targetPosition.y;
    direction.z = actor->moveTargetPos.z - targetPosition.z;
    RwV3dNormalize(&direction, &direction);
    focus.x = direction.x * (0.25f * extent);
    focus.y = direction.y * (0.25f * extent);
    focus.z = direction.z * (0.25f * extent);
    focus.x = focus.x + targetPosition.x;
    focus.y = focus.y + targetPosition.y;
    focus.z = focus.z + targetPosition.z;
    halfHeight = 0.5f * height;
    focus.y = halfHeight;
    camera->focus.radius = 0.5f * actor->stoppingDistance;
    camera->focus.position = focus;
    horizontal.perp.x = direction.z;
    horizontal.perp.y = -direction.x;
    horizontal.horiz.x = frames[0].pos.x - focus.x;
    horizontal.horiz.y = frames[0].pos.z - focus.z;
    RwV2dNormalize(&horizontal.perp, &horizontal.perp);
    RwV2dNormalize(&horizontal.horiz, &horizontal.horiz);
    viewDirection.x = frames[0].pos.x - focus.x;
    viewDirection.y = frames[0].pos.y - focus.y;
    viewDirection.z = frames[0].pos.z - focus.z;
    sideDot = horizontal.perp.x * horizontal.horiz.x + horizontal.perp.y * horizontal.horiz.y;
    if (!(sideDot < 0.0f)) {
        RwMatrixRotate(&matrix, &gBtlAxisY, sweepAngle, rwCOMBINEREPLACE);
    } else {
        RwMatrixRotate(&matrix, &gBtlAxisY, -sweepAngle, rwCOMBINEREPLACE);
    }
    RwV3dTransformVector(&viewDirection, &viewDirection, &matrix);
    viewDirection.x = viewDirection.x + focus.x;
    viewDirection.y = viewDirection.y + focus.y;
    viewDirection.z = viewDirection.z + focus.z;
    btlCameraLookAtQuat(&frames[1].rot, &viewDirection, &focus, &gBtlAxisY);
    if (extent < 400.0f) {
        extent = 400.0f;
    }
    tanHalfFov = tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    distance = (0.5f * extent) / tanHalfFov;
    RtQuatTransformVectors(&viewDirection, &gBtlAxisNegZ, 1, &frames[1].rot);
    direction.y = viewDirection.y;
    RwV3dNormalize(&direction, &direction);
    alignmentDot = viewDirection.x * direction.x + viewDirection.y * direction.y + viewDirection.z * direction.z;
    if (!(alignmentDot < 0.0f)) {
        extent = actor->sphereRadius * actor->scale;
        basePosition = actorPosition;
    } else {
        extent = target->sphereRadius * target->scale;
        basePosition = targetPosition;
    }
    alternateEye.x = 0.0f + targetPosition.x + direction.z * extent;
    alternateEye.y = focus.y;
    alternateEye.z = 0.0f + targetPosition.z - direction.x * extent;
    alternateDirection.x = alternateEye.x - focus.x;
    alternateDirection.y = focus.y - focus.y;
    alternateDirection.z = alternateEye.z - focus.z;
    RwV3dNormalize(&alternateDirection, &alternateDirection);
    alternateDot = alternateDirection.x * direction.x + alternateDirection.y * direction.y + alternateDirection.z * direction.z;
    if (!(fabsf(alignmentDot) <= fabsf(alternateDot)) && (alternateDot != 0.0f) && (alignmentDot != 0.0f)) {
        xz.x = focus.x - basePosition.x;
        baseZ = basePosition.z;
        xz.y = focus.z - baseZ;
        horizontalLength = RwV2dLength(&xz);
        alternateEye.y = focus.y + (halfHeight * horizontalLength) / distance;
        alternateEye.x = 0.0f + basePosition.x + direction.z * extent;
        alternateEye.z = 0.0f + baseZ - direction.x * extent;
        btlCameraLookAtQuat(&firstRotation, &alternateEye, &focus, &gBtlAxisY);
        firstAngle = btlTargetQuatAngle(&frames[0].rot, &firstRotation);
        alternateEye.x = 0.0f + basePosition.x - direction.z * extent;
        alternateEye.z = 0.0f + baseZ + direction.x * extent;
        btlCameraLookAtQuat(&secondRotation, &alternateEye, &focus, &gBtlAxisY);
        secondAngle = btlTargetQuatAngle(&frames[0].rot, &secondRotation);
        if (firstAngle < secondAngle) {
            frames[1].rot = firstRotation;
        } else {
            frames[1].rot = secondRotation;
        }
        RtQuatTransformVectors(&viewDirection, &gBtlAxisNegZ, 1, &frames[1].rot);
    }
    viewDirection.x = viewDirection.x * distance;
    viewDirection.y = viewDirection.y * distance;
    viewDirection.z = viewDirection.z * distance;
    finalTanHalfFov = tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    lateralOffset = distance * finalTanHalfFov;
    lateralOffset *= 0.21875f;
    xz.x = viewDirection.x;
    xz.y = viewDirection.z;
    RwV2dNormalize(&xz, &xz);
    focus.x = 0.0f + focus.x + xz.y * lateralOffset;
    focus.z = 0.0f + focus.z - xz.x * lateralOffset;
    frames[1].pos.x = focus.x + viewDirection.x;
    frames[1].pos.y = focus.y + viewDirection.y;
    frames[1].pos.z = focus.z + viewDirection.z;
    btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
    btlCameraSetCurveDuration(camera, duration);
}

#pragma opt_dead_assignments reset
/* Builds a four-pose camera curve for the ATTACK_COMB camera: rotated start offsets and the target centre as four key
 * frames. */
// FUN_002b17a0
void btlCameraFrameFourPoseCurve(BtlCamera* camera, f32 sweepAngle, f32 duration)
{
    struct
    {
        BtlCameraKeyFrame frames[4];
        RwMatrix matrix;
        RwV2d pair[2];
        RwV3d center;
        f32 pad_center;
        RwV3d difference;
        f32 pad_difference;
        RwV3d transformed;
        f32 pad_transformed;
        RwV3d scaled;
        f32 pad_scaled;
        RwV3d normalized;
    } work;
    BtlUnit* actor;
    BtlUnit* targetUnit;
    f32 prod;
    f32 srcProd;
    f32 height;
    f32 dot;
    f32 len;
    f32 angle;
    f32 step;
    u16 i;
    BtlCameraKeyFrame* base;

    actor = camera->action->unit;
    targetUnit = camera->action->target.targetedActions[0]->unit;
    btlCameraKeyFrameCopy(&work.frames[0], &camera->pose);
    prod = actor->sphereCenter.y * actor->scale;
    btlUnitGetSphereWorldCenter(targetUnit, &work.center);
    srcProd = actor->height * actor->scale;
    height = 0.0f + prod + 0.15f * srcProd;
    srcProd = targetUnit->height * targetUnit->scale;
    height += 0.0f + work.center.y + 0.15f * srcProd;
    work.center.y = 0.0f;
    work.normalized.x = actor->moveTargetPos.x - work.center.x;
    work.normalized.y = actor->moveTargetPos.y - work.center.y;
    work.normalized.z = actor->moveTargetPos.z - work.center.z;
    len = RwV3dNormalize(&work.normalized, &work.normalized);
    work.scaled.x = work.normalized.x * (0.5f * len);
    work.scaled.y = work.normalized.y * (0.5f * len);
    work.scaled.z = work.normalized.z * (0.5f * len);
    work.scaled.x = work.scaled.x + work.center.x;
    work.scaled.y = work.scaled.y + work.center.y;
    work.scaled.z = work.scaled.z + work.center.z;
    work.scaled.y = 0.5f * height;
    height = work.scaled.y;
    work.pair[0].x = work.normalized.z;
    work.pair[0].y = -work.normalized.x;
    work.pair[1].x = work.frames[0].pos.x - work.scaled.x;
    work.pair[1].y = work.frames[0].pos.z - work.scaled.z;
    RwV2dNormalize(&work.pair[0], &work.pair[0]);
    RwV2dNormalize(&work.pair[1], &work.pair[1]);
    dot = work.pair[0].x * work.pair[1].x + work.pair[0].y * work.pair[1].y;
    if (!(dot < 0.0f)) {
        work.scaled.x = work.normalized.x * (0.15f * len);
        work.scaled.y = work.normalized.y * (0.15f * len);
        work.scaled.z = work.normalized.z * (0.15f * len);
    } else {
        work.scaled.x = work.normalized.x * (0.5f * len);
        work.scaled.y = work.normalized.y * (0.5f * len);
        work.scaled.z = work.normalized.z * (0.5f * len);
    }
    work.scaled.x = work.scaled.x + work.center.x;
    work.scaled.y = work.scaled.y + work.center.y;
    work.scaled.z = work.scaled.z + work.center.z;
    work.scaled.y = height;
    camera->focus.radius = 0.5f * actor->stoppingDistance;
    camera->focus.position = work.scaled;
    work.difference.x = work.frames[0].pos.x - work.scaled.x;
    work.difference.y = work.frames[0].pos.y - work.scaled.y;
    work.difference.z = work.frames[0].pos.z - work.scaled.z;
    angle = sweepAngle / 3.0f;
    step = angle;
    i = 1;
    while (i < 4) {
        if (!(dot < 0.0f)) {
            RwMatrixRotate(&work.matrix, &gBtlAxisY, angle, rwCOMBINEREPLACE);
        } else {
            RwMatrixRotate(&work.matrix, &gBtlAxisY, -angle, rwCOMBINEREPLACE);
        }
        RwV3dTransformVector(&work.transformed, &work.difference, &work.matrix);
        base = &work.frames[i];
        base->pos.x = work.transformed.x + work.scaled.x;
        base->pos.y = work.transformed.y + work.scaled.y;
        base->pos.z = work.transformed.z + work.scaled.z;
        btlCameraLookAtQuat(&base->rot, &base->pos, &work.scaled, &gBtlAxisY);
        angle = angle + step;
        i++;
    }
    btlMainCurveSetFourPoses(camera, &work.frames[0], &work.frames[1],
                 &work.frames[2], &work.frames[3], 1);
    btlCameraSetCurveDuration(camera, duration);
}

/* Camera ATTACK_COMB init: builds the combination attack curve with btlCameraFrameSweep and
 * btlCameraFrameFourPoseCurve. */
// FUN_002B1BC0
void btlCameraInitStateAttackComb(int cameraAddress)
{
  BtlCamera* camera;
  u32 fl;
  Battle* work;
  camera = (BtlCamera*)cameraAddress;
  if (camera->action->unit->genus == UNIT_GENUS_PC) {
    work = gBtl;
    fl = work->flags;
    if ((fl & 0x200000) == 0 || work->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS) {
      camera->attackCombTarget = camera->action->target.targetedActions[0];
      work = gBtl;
      fl = work->flags;
      if ((fl & 0x200000) == 0) {
        switch (work->camera.sameStateCount) {
        case 0:
          btlCameraFrameSweep(camera, 40.0f, 2.0f);
          break;
        case 1:
          btlCameraFrameFourPoseCurve(camera, 100.0f, 3.0f);
          break;
        }
      }
      else {
        switch (work->camera.sameStateCount) {
        case 0:
          btlCameraFrameSweep(camera, 20.0f, 2.0f);
          break;
        case 1:
          btlCameraFrameFourPoseCurve(camera, 50.0f, 3.0f);
          break;
        }
      }
    }
  }
}


/* Camera ATTACK_COMB update: keeps the action geometry set while the combination attack plays. */
// FUN_002B1CF0
void btlCameraUpdateStateAttackComb(BtlCamera* camera)
{
  BtlAction* action;
  u16 flags;

  action = camera->action;
  if (((action != NULL) && (action->target.targetedCount == 1)) &&
      (camera->attackCombTarget == action->target.targetedActions[0])) {
    flags = action->activeFlags;
    if (((flags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && (action->unit->genus == UNIT_GENUS_PC)) {
      if (((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0) ||
          (gBtl->startInfo.enmUnits->encountId != BTLENCOUNT_EREBUS)) {
        switch (gBtl->camera.sameStateCount) {
        case 0:
          if ((action != NULL) && ((flags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
            btlCameraSetupActionGeometry(action, &camera->pose.pos, &camera->focus.position,
                camera->focus.radius,
                (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS |
                 BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
          }
          break;
        case 1:
        default:
          if ((action != NULL) && ((flags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
            btlCameraSetupActionGeometry(action, &camera->pose.pos, &camera->focus.position,
                camera->focus.radius,
                (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS |
                 BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
          }
          break;
        }
      }
    }
  }
}

extern BtlCameraSeqTable gBtlAttackDownCameraScriptsHero[];

/* Camera ATTACK_DOWN_P init: picks the B64 camera script of the acting party member (hero by weapon, per character
 * tables), starts it and frames the first entry. */
// FUN_002b1e00
void btlCameraInitStateAttackDownP(BtlCamera* camera)
{
  BtlUnit* unit;
  B64CameraScript* script;
  B64CameraEntry* record;
  u16 kind;
  u8 personaRow;

  camera->phaseTarget = camera->action->target.targetedActions[0];
  unit = camera->action->unit;
  if (unit->genus == UNIT_GENUS_PC) {
    kind = btlTargetIsAnswerLeader(unit) ? 3 : unit->charId;
    switch (kind) {
    case PC_HERO:
      personaRow = datCalcGetHeldWeaponType(unit->datUnit);
      script = (B64CameraScript*)&gBtlAttackDownCameraScriptsHero[personaRow];
      break;
    case PC_YUKARI:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptYukari;
      break;
    case PC_AIGIS:
      switch (datCalcGetWeaponAttackVariant(unit->datUnit)) {
      case 1:
        script = (B64CameraScript*)gBtlAttackDownCameraScriptAigisA;
        break;
      case 2:
        script = (B64CameraScript*)gBtlAttackDownCameraScriptAigisB;
        break;
      case 3:
        script = (B64CameraScript*)gBtlAttackDownCameraScriptAigisC;
        break;
      }
      break;
    case PC_MITSURU:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptMitsuru;
      break;
    case PC_JUNPEI:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptJunpei;
      break;
    case PC_AKIHIKO:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptAkihiko;
      break;
    case PC_KEN:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptKen;
      break;
    case PC_SHINJIRO_OR_METIS:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptShinjiroMetis;
      break;
    case PC_KOROMARU:
      script = (B64CameraScript*)gBtlAttackDownCameraScriptKoromaru;
    }
    btlCameraB64InitWork(&camera->seqWork, camera->action, camera->action->target.targetedActions[0], script, 3);
    record = (B64CameraEntry*)btlCameraB64GetCurrentEntry(&camera->seqWork);
    if (record != NULL) {
      if (record->targetMode == 1) {
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS);
        camera->subStateWord = 1;
      }
      else {
        btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f,
            (BTLCAMERA_GEOMETRY_REVEAL_TARGETS | BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS));
        camera->subStateWord = 0;
      }
    }
    camera->stationaryCast = 0;
  }
  return;
}

/* Camera ATTACK_DOWN_P update: follows the B64 script entries (btlCameraB64GetCurrentEntry), applies each one with btlCameraAttackDownPApplyEntry and
 * keeps the action geometry set; checks datCalcIsDead for the target. */
// FUN_002b2060
void btlCameraUpdateStateAttackDownP(BtlCamera* camera)
{
  BtlAction* action;
  B64CameraEntry* record;
  u16 mode;

  action = camera->action;
  if (((action != NULL) && (action->target.targetedCount == 1)) &&
      (camera->phaseTarget != NULL) &&
      (camera->phaseTarget == action->target.targetedActions[0]) &&
      ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
    if (btlCameraIsEnabled(&camera->seqWork) != 0) {
      btlCameraAttackDownPApplyEntry(camera, &camera->seqWork);
    }
    record = (B64CameraEntry*)btlCameraB64GetCurrentEntry(&camera->seqWork);
    if (record != NULL) {
      if (record->targetMode == 1) {
        if (camera->stationaryCast != 0) {
          btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f,
              (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_CLEAR_HIDDEN_OVERRIDE));
        }
        camera->subStateWord = 1;
      }
      else {
        mode = camera->subStateWord == 1 ? 3 : 0x33;
        if (camera->stationaryCast == 0) {
          if (datCalcIsDead(camera->phaseTarget->unit->datUnit, 0) == 0) {
            BtlUnit* target = camera->phaseTarget->unit;
            btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &target->pos,
                50.0f, mode);
          }
        }
        else {
          btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, mode);
        }
        camera->subStateWord = 0;
      }
    }
  }
}

/* Build the key frames of the ATTACK_DOWN_E camera. */
// FUN_002B21F0
void btlCameraAttackDownEBuildFrames(BtlCamera *camera, f32 duration, int initialize)
{
    RwV3d actorPosition;
    RwV3d targetPosition;
    RwV3d basePosition;
    RwV3d focus;
    RwV3d direction;
    RwV3d eye;
    RwV2d baseXZ;
    RwV2d projectedXZ;
    struct {
        f32 perpendicular[2];
        RwV2d horizontal;
        RwV2d focusXZ;
        RwV2d eyeXZ;
    } geometry;
    BtlCameraKeyFrame poses[2];
    BtlUnit *actor;
    BtlUnit *target;
    BtlUnit *selectedUnit;
    BtlUnit *otherUnit;
    f32 length;
    f32 focusScale;
    f32 sideRadius;
    f32 radiusFactor;
    f32 firstDot;
    f32 secondDot;
    f32 projectedRadius;
    f32 tanHalfFov;
    f32 distance;
    f32 baseZ;
    f32 baseY;
    u16 mode;
    BtlAction *action;

    action = camera->action;
    actor = action->unit;
    target = action->target.targetedActions[0]->unit;
    btlUnitGetAnimBoundsWorldCenter(actor, &actorPosition);
    btlUnitGetAnimBoundsWorldCenter(target, &targetPosition);
    direction.x = actorPosition.x - targetPosition.x;
    direction.y = actorPosition.y - targetPosition.y;
    direction.z = actorPosition.z - targetPosition.z;
    length = RwV3dNormalize(&direction, &direction);
    geometry.horizontal.x = camera->pose.pos.x - actorPosition.x;
    geometry.horizontal.y = camera->pose.pos.z - actorPosition.z;
    RwV2dNormalize(&geometry.horizontal, &geometry.horizontal);
    geometry.perpendicular[0] = direction.x;
    geometry.perpendicular[1] = direction.z;
    firstDot = geometry.perpendicular[0] * geometry.horizontal.x + geometry.perpendicular[1] * geometry.horizontal.y;
    if (initialize != 0) {
        if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) {
            camera->orbit.firstSide = 0;
        } else {
            camera->orbit.firstSide = firstDot >= 0.0f;
        }
    }
    if (camera->orbit.firstSide == 1) {
        selectedUnit = actor;
        otherUnit = target;
        basePosition = actorPosition;
        sideRadius = 1.25f * (actor->sphereRadius * actor->scale);
        radiusFactor = 1.35f;
        focusScale = gBtlCameraFocusRatio * length;
        focus.x = direction.x * focusScale;
        focus.y = direction.y * focusScale;
        focus.z = direction.z * focusScale;
        if (basePosition.y < 100.0f) basePosition.y = 100.0f;
        baseY = basePosition.y;
        eye.y = baseY;
    } else {
        selectedUnit = target;
        otherUnit = actor;
        basePosition = targetPosition;
        sideRadius = gBtlCameraFocusRatio * (target->sphereRadius * target->scale);
        radiusFactor = 2.5f;
        actorPosition.y = (actorPosition.y + 0.0f) - 0.25f * (target->height * target->scale);
        if (actorPosition.y < 100.0f) actorPosition.y = 100.0f;
        direction.x = actorPosition.x - targetPosition.x;
        direction.y = actorPosition.y - targetPosition.y;
        direction.z = actorPosition.z - targetPosition.z;
        length = RwV3dNormalize(&direction, &direction);
        focusScale = 0.25f * length;
        focus.x = direction.x * focusScale;
        focus.y = direction.y * focusScale;
        focus.z = direction.z * focusScale;
        baseY = basePosition.y;
        eye.y = baseY;
    }
    focus.x += targetPosition.x;
    focus.y += targetPosition.y;
    focus.z += targetPosition.z;
    geometry.perpendicular[0] = direction.z;
    geometry.perpendicular[1] = -direction.x;
    secondDot = geometry.perpendicular[0] * geometry.horizontal.x + geometry.perpendicular[1] * geometry.horizontal.y;
    if (initialize != 0) {
        camera->orbit.secondSide = secondDot >= 0.0f;
    }
    if (camera->orbit.secondSide == 1) {
        eye.x = (basePosition.x + 0.0f) + direction.z * sideRadius;
        baseZ = basePosition.z;
        eye.z = (baseZ + 0.0f) - direction.x * sideRadius;
    } else {
        eye.x = (basePosition.x + 0.0f) - direction.z * sideRadius;
        baseZ = basePosition.z;
        eye.z = (baseZ + 0.0f) + direction.x * sideRadius;
    }
    btlCameraLookAtQuat(&poses[1].rot, &eye, &focus, &gBtlAxisY);
    RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &poses[1].rot);
    geometry.focusXZ.x = focus.x;
    geometry.focusXZ.y = focus.z;
    geometry.eyeXZ.x = eye.x;
    geometry.eyeXZ.y = eye.z;
    baseXZ.x = basePosition.x;
    baseXZ.y = baseZ;
    projectedRadius = btlTargetPointLineDistance(&geometry.focusXZ, &geometry.eyeXZ, &baseXZ, &projectedXZ);
    projectedRadius = projectedRadius + 0.0f + radiusFactor * (selectedUnit->sphereRadius * selectedUnit->scale);
    eye.x = projectedXZ.x;
    eye.y = baseY;
    eye.z = projectedXZ.y;
    tanHalfFov = tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    distance = projectedRadius / tanHalfFov;
    if (distance < 500.0f) distance = 500.0f;
    direction.x *= distance;
    direction.y *= distance;
    direction.z *= distance;
    poses[1].pos.x = eye.x + direction.x;
    poses[1].pos.y = eye.y + direction.y;
    poses[1].pos.z = eye.z + direction.z;
    if (poses[1].pos.y < 12.5f) poses[1].pos.y = 12.5f;
    btlCameraKeyFrameCopy(&poses[0], &camera->pose);
    if (initialize != 0) {
        if (!(btlTargetQuatAngle(&poses[0].rot, &poses[1].rot) <= 0.7853982f)) {
            btlCameraKeyFrameCopy3(&poses[0], &poses[1]);
            mode = 3;
        } else {
            mode = 0x23;
        }
        btlCameraSetupActionGeometry(camera->action, &otherUnit->pos, &poses[1].pos, 50.0f, mode);
    }
    btlMainCurveSetPoses(&camera->curve, &poses[0], &poses[1], 1);
    btlCameraSetCurveDuration(camera, duration);
}

// FUN_002b2800
void btlCameraInitStateAttackDownE(BtlCamera *camera)
{
  s64 result;
  u16 frames;
  BtlAction *action;
  s16 targetId;

  action = camera->action;
  targetId = (s16)action->target.specificId;
  result = btlBossGetAttackAnimationByElement(action->unit, targetId);
  if (result == -1) {
    result = 4;
  }
  frames = btlUnitGetAnimFrameCount(camera->action->unit, (u16)result, 1.0f);
  camera->phaseFrames = frames;
  camera->phaseTarget = camera->action->target.targetedActions[0];
  camera->phaseTimer = 0;
  return;
}
// FUN_002b2880
void btlCameraUpdateStateAttackDownE(BtlCamera* camera)
{
  BtlAction* action;
  f32 speed;

  action = camera->action;
  if ((((action != NULL) && (action->target.targetedCount == 1)) &&
      (camera->phaseTarget == action->target.targetedActions[0])) &&
      ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
     ) {
    if (camera->phaseFrames <= camera->phaseTimer) {
      speed = (camera->unk_108 != 0) ? 0.415f : 0.3f;
    }
    else {
      speed = 1.15f;
    }
    btlCameraAttackDownEBuildFrames(camera, speed, camera->phaseTimer == 0);
    camera->phaseTimer = camera->phaseTimer + 1;
  }
  return;
}

/* W414: this is a genuine adjacent stack-load order residual, not independent
 * call-argument scheduling: retail reads targetCenter.x/y/z (sp+0xf0/f4/f8)
 * before sourceCenter.x/y/z (sp+0xe0/e4/e8).  Staging each target component
 * through the existing targetHeight local before the corresponding source
 * read produces 1372/1376 and normalized_diff 0.  Volatile-cast staging was
 * also tested (1384/1376, normalized_diff 653) and is over-window; do not
 * reintroduce it. */
/* Reset the stumble shot to one pose, aiming 40 percent of the way from the first target's adjusted sphere center
 * toward the attacker's adjusted sphere center. Use target radius and camera FOV for distance and keep eye Y at
 * least 25. */
// FUN_002b2940
void btlCameraInitStateAttackSlip(BtlCamera* camera)
{
    struct
    {
        BtlCameraKeyFrame pose;
        u8 pad_1c[4];
        RwV2d from;
        RwV2d to;
        RwV2d eyeDirection;
        RwV2d viewDirection;
        u8 pad_40[8];
        RwV2d eye2;
        RwV3d direction;
        u8 pad_bc[4];
        RwV3d center;
        u8 pad_cc[4];
        RwV3d endpoint;
        u8 pad_dc[4];
        RwV3d sourceCenter;
        u8 pad_ec[4];
        RwV3d targetCenter;
        u8 pad_fc[4];
    } scratch;
    BtlAction *action;
    BtlUnit *unit;
    BtlUnit *target;
    u16 genus;
    f32 radius;
    f32 distance;
    f32 facing;
    f32 targetHeight;
    action = camera->action;
    unit = action->unit;
    genus = unit->genus;
    target = action->target.targetedActions[0]->unit;
    radius = target->sphereRadius * target->scale;
    btlUnitGetSphereWorldCenter(target, &scratch.targetCenter);
    btlUnitGetSphereWorldCenter(unit, &scratch.sourceCenter);
    if (!(scratch.targetCenter.y <= scratch.sourceCenter.y))
    {
        targetHeight = target->height * target->scale;
        scratch.targetCenter.y =
            scratch.targetCenter.y - 0.15f * targetHeight;
        scratch.sourceCenter.y =
            (scratch.sourceCenter.y) +
            0.05f * (unit->height * unit->scale);
    }
    else
    {
        targetHeight = target->height * target->scale;
        scratch.targetCenter.y =
            scratch.targetCenter.y + 0.15f * targetHeight;
        scratch.sourceCenter.y =
            (scratch.sourceCenter.y) -
            0.15f * (unit->height * unit->scale);
    }
    if (scratch.targetCenter.y < 65.0f)
    {
        scratch.targetCenter.y = 65.0f;
    }
    targetHeight = scratch.targetCenter.x;
    scratch.direction.x = scratch.sourceCenter.x - targetHeight;
    targetHeight = scratch.targetCenter.y;
    scratch.direction.y = scratch.sourceCenter.y - targetHeight;
    targetHeight = scratch.targetCenter.z;
    scratch.direction.z = scratch.sourceCenter.z - targetHeight;
    scratch.direction.x = scratch.direction.x * 0.4f;
    scratch.direction.y = scratch.direction.y * 0.4f;
    scratch.direction.z = scratch.direction.z * 0.4f;
    scratch.center.x = scratch.targetCenter.x + scratch.direction.x;
    scratch.center.y = scratch.targetCenter.y + scratch.direction.y;
    scratch.center.z = scratch.targetCenter.z + scratch.direction.z;

    scratch.direction.x = scratch.targetCenter.x - camera->pose.pos.x;
    scratch.direction.y = scratch.targetCenter.y - camera->pose.pos.y;
    scratch.direction.z = scratch.targetCenter.z - camera->pose.pos.z;
    scratch.viewDirection.x = scratch.direction.x;
    scratch.viewDirection.y = scratch.direction.z;
    RwV2dNormalize(&scratch.viewDirection, &scratch.viewDirection);
    RtQuatTransformVectors(&scratch.direction, &gBtlAxisX, 1, &target->rot);
    scratch.eyeDirection.x = scratch.direction.x;
    scratch.eyeDirection.y = scratch.direction.z;
    RwV2dNormalize(&scratch.eyeDirection, &scratch.eyeDirection);
    facing = scratch.eyeDirection.x * scratch.viewDirection.x +
             scratch.eyeDirection.y * scratch.viewDirection.y;

    if (genus == UNIT_GENUS_PC)
    {
        scratch.direction.x = scratch.direction.x * (radius * 0.5f);
        scratch.direction.y = scratch.direction.y * (radius * 0.5f);
        scratch.direction.z = scratch.direction.z * (radius * 0.5f);
        scratch.endpoint.x = scratch.targetCenter.x - scratch.direction.x;
        scratch.endpoint.y = scratch.targetCenter.y - scratch.direction.y;
        scratch.endpoint.z = scratch.targetCenter.z - scratch.direction.z;
    }
    else
    {
        scratch.direction.x = scratch.direction.x * (radius * 1.5f);
        scratch.direction.y = scratch.direction.y * (radius * 1.5f);
        scratch.direction.z = scratch.direction.z * (radius * 1.5f);
        if (facing < 0.0f)
        {
            scratch.endpoint.x = scratch.targetCenter.x + scratch.direction.x;
            scratch.endpoint.y = scratch.targetCenter.y + scratch.direction.y;
            scratch.endpoint.z = scratch.targetCenter.z + scratch.direction.z;
        }
        else
        {
            scratch.endpoint.x = scratch.targetCenter.x - scratch.direction.x;
            scratch.endpoint.y = scratch.targetCenter.y - scratch.direction.y;
            scratch.endpoint.z = scratch.targetCenter.z - scratch.direction.z;
        }
    }

    btlCameraLookAtQuat(&scratch.pose.rot, &scratch.endpoint, &scratch.center,
                 &gBtlAxisY);
    scratch.from.x = scratch.center.x;
    scratch.from.y = scratch.center.z;
    scratch.to.x = scratch.endpoint.x;
    scratch.to.y = scratch.endpoint.z;
    scratch.eye2.x = scratch.targetCenter.x;
    scratch.eye2.y = scratch.targetCenter.z;
    distance = btlTargetPointLineDistance(&scratch.from, &scratch.to, &scratch.eye2, NULL);
    if (genus == UNIT_GENUS_PC)
    {
        radius = (radius > 100.0f) ? radius : 100.0f;
        distance = distance + radius;
    }
    else
    {
        radius = (radius > 125.0f) ? radius : 125.0f;
        distance = distance + radius;
    }
    if (distance < 160.0f)
    {
        distance = 160.0f;
    }
    scratch.direction.x = scratch.center.x - scratch.endpoint.x;
    scratch.direction.y = scratch.center.y - scratch.endpoint.y;
    scratch.direction.z = scratch.center.z - scratch.endpoint.z;
    radius = RwV3dLength(&scratch.direction);
    distance = radius +
               distance / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    distance = (distance > 0.0f) ? distance : 0.0f;
    RtQuatTransformVectors(&scratch.direction, &gBtlAxisNegZ, 1, &scratch.pose.rot);
    scratch.direction.x = scratch.direction.x * distance;
    scratch.direction.y = scratch.direction.y * distance;
    scratch.direction.z = scratch.direction.z * distance;
    scratch.pose.pos.x = scratch.center.x + scratch.direction.x;
    scratch.pose.pos.y = scratch.center.y + scratch.direction.y;
    scratch.pose.pos.z = scratch.center.z + scratch.direction.z;
    if (scratch.pose.pos.y < 25.0f)
    {
        scratch.pose.pos.y = 25.0f;
    }
    btlCameraSetupActionGeometry(camera->action, &scratch.pose.pos, &scratch.center,
        400.0f, (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_TARGETS));
    btlMainCurveReset(&camera->curve, &scratch.pose);
}

// FUN_002b2ea0
void btlCameraUpdateStateAttackSlip(void)
{
}

/* Builds a camera frame that slerps toward the target using its group centre and the angle to the target (FREE
 * camera). */
// FUN_002b2eb0

void btlCameraFrameSlerpTarget(BtlCamera* camera, BtlCameraCurveFrame* frame)
{
  struct {
    f32 values[9];
    s32 flag;
    f32 extra[2];
    RtQuat blend;
    RwV2d scale;
    RwV3d helper;
    f32 pad94;
    RwV3d transformed;
    f32 padA4;
    f32 output[3];
    f32 padb4;
    f32 bottom; // 0x78. btlUnitGetGroupBounds outBottom, never read
    f32 result;
  } work;
  f32 initial;
  f32 ratio;
  f32 angle;
  f32 factor;
  f32 inverse;
  f32 curve;
  f32 poly;
  f32 product;
  ratio = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 1, &work.helper, &work.result, &work.bottom, 1);
  initial = ratio / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
  work.output[0] = 0.0f;
  work.output[1] = work.result;
  work.output[2] = -ratio;
  btlCameraLookAtQuat(&frame->rotation, work.output, &work.helper, &gBtlAxisY);
  angle = btlTargetQuatAngle(&camera->pose.rot, &frame->rotation);
  if (!(angle <= 0.7853982f)) {
    factor = 0.7853982f / angle;
    FUN_004be310(&camera->pose.rot, &frame->rotation, work.values);
    if (factor <= 0.0f) {
      work.blend = camera->pose.rot;
    } else if (1.0f <= factor) {
      work.blend = frame->rotation;
    } else {
      inverse = 1.0f - factor;
      if (work.flag == 0) {
        inverse = inverse * work.values[8];
        curve = inverse * inverse;
        poly = sBtlCameraSinC13B * curve + (-2.505076e-08f);
        poly = curve * poly + sBtlCameraSinC9B;
        poly = curve * poly + (-0.0001984127f);
        poly = curve * poly + 0.008333334f;
        poly = curve * poly + (-0.16666667f);
        product = curve * inverse;
        inverse = product * poly + inverse;
        factor = factor * work.values[8];
        curve = factor * factor;
        poly = sBtlCameraSinC13B * curve + (-2.505076e-08f);
        poly = curve * poly + sBtlCameraSinC9B;
        poly = curve * poly + (-0.0001984127f);
        poly = curve * poly + 0.008333334f;
        poly = curve * poly + (-0.16666667f);
        product = curve * factor;
        factor = product * poly + factor;
      }
      work.blend.imag.x = work.values[0] * inverse;
      work.blend.imag.y = work.values[1] * inverse;
      work.blend.imag.z = work.values[2] * inverse;
      work.blend.imag.x = work.blend.imag.x + work.values[4] * factor;
      work.blend.imag.y = work.blend.imag.y + work.values[5] * factor;
      work.blend.imag.z = work.blend.imag.z + work.values[6] * factor;
      work.blend.real = work.values[3] * inverse + work.values[7] * factor;
    }
    RtQuatTransformVectors(&work.transformed, &gBtlAxisNegZ, 1, &work.blend);
    work.output[0] = work.helper.x + work.transformed.x;
    work.output[1] = work.helper.y + work.transformed.y;
    work.output[2] = work.helper.z + work.transformed.z;
    btlCameraLookAtQuat(&frame->rotation, work.output, &work.helper, &gBtlAxisY);
  }
  if (initial < 700.0f) {
    initial = 700.0f;
  }
  RtQuatTransformVectors(&work.transformed, &gBtlAxisNegZ, 1, &frame->rotation);
  work.transformed.x = work.transformed.x * initial;
  work.transformed.y = work.transformed.y * initial;
  work.transformed.z = work.transformed.z * initial;
  factor = initial * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
  factor = factor * 0.21875f;
  work.scale.x = work.transformed.x;
  work.scale.y = work.transformed.z;
  RwV2dNormalize(&work.scale, &work.scale);
  work.helper.x = work.helper.x + work.scale.y * factor;
  work.helper.z = work.helper.z - work.scale.x * factor;
  frame->position.x = work.helper.x + work.transformed.x;
  frame->position.y = work.helper.y + work.transformed.y;
  frame->position.z = work.helper.z + work.transformed.z;
}

// FUN_002b32c0

void btlCameraInitStateFree(BtlCamera* camera)
{
  struct {
    BtlCameraKeyFrame first;
    undefined1 second[36];
  } scratch;

  btlCameraKeyFrameCopy(&scratch.first, &camera->pose);
  btlCameraFrameSlerpTarget(camera, (BtlCameraCurveFrame*)scratch.second);
  btlMainCurveSetPoses(&camera->curve, &scratch.first, (BtlCameraKeyFrame *)scratch.second, 1);
  btlCameraSetCurveDuration(camera, 10.0f);
  return;
}

// FUN_002b3330
void btlCameraUpdateStateFree(void)
{
}

/* Reset the curve and current pose to a grid view of both sides. Use the actor or, without an action, the leader.
 * If centered, take the viewing direction from the leader. Apply the X/Z limit check and request all units be
 * shown. */
// FUN_002b3340
void btlCameraInitStateReset(BtlCamera* camera)
{
    BtlUnit* unit;
    f32 distance;
    f32 minDistance;
    f32 norm;
    f32 height;
    f32 candidate;
    struct {
        BtlCameraKeyFrame pose;
        f32 pad0;
        RwV3d diff;
        f32 pad1;
        RwV3d pos;
        f32 posPad;
        RwV3d target;
    } scratch;

    if (camera->action != NULL)
    {
        unit = camera->action->unit;
    }
    else
    {
        unit = gBtl->actionList.head->unit;
    }
    distance = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 1, &scratch.target, &height, 0, 1);
    btlUnitGetGridSphereCenter(unit, &scratch.pos);
    scratch.target.y = 0.0f;
    scratch.pos.y = 0.0f;
    if ((scratch.pos.x == scratch.target.x) &&
        (scratch.pos.z == scratch.target.z))
    {
        btlUnitGetGridSphereCenter(gBtl->actionList.head->unit,
                     &scratch.pos);
        scratch.pos.y = 0.0f;
    }
    scratch.diff.x = scratch.pos.x - scratch.target.x;
    scratch.diff.y = scratch.pos.y - scratch.target.y;
    scratch.diff.z = scratch.pos.z - scratch.target.z;
    RwV3dNormalize((RwV3d*)&scratch.diff.x,(RwV3d*) &scratch.diff.x);
    scratch.diff.x = scratch.diff.x * distance;
    scratch.diff.y = scratch.diff.y * distance;
    scratch.diff.z = scratch.diff.z * distance;
    scratch.pos.x = scratch.target.x + scratch.diff.x;
    scratch.pos.y = scratch.target.y + scratch.diff.y;
    scratch.pos.z = scratch.target.z + scratch.diff.z;
    minDistance = 0.75f *
                  (unit->height *
                   unit->scale);
    norm = 0.6f * height;
    norm = (!(norm > minDistance)) ? minDistance : norm;
    scratch.pos.y = norm;
    btlCameraLookAtQuat(&scratch.pose.rot, &scratch.pos, &scratch.target, &gBtlAxisY);
    minDistance = (0.75f * distance) /
                  tanf(gBtlCameraFovDefault *
                               (0.5f * camera->fovRad));
    scratch.diff.x = scratch.pos.x - scratch.target.x;
    scratch.diff.y = scratch.pos.y - scratch.target.y;
    scratch.diff.z = scratch.pos.z - scratch.target.z;
    norm = RwV3dNormalize((RwV3d*)&scratch.diff.x,(RwV3d*) &scratch.diff.x);
    distance = tanf(gBtlCameraFovDefault *
                            (0.5f * camera->fovRad));
    candidate = norm +
                (unit->sphereRadius *
                 unit->scale * 2.0f) /
                distance;
    if (!(minDistance <= candidate))
    {
        minDistance = minDistance;
    }
    else
    {
        minDistance = candidate;
    }
    scratch.diff.x = scratch.diff.x * minDistance;
    scratch.diff.y = scratch.diff.y * minDistance;
    scratch.diff.z = scratch.diff.z * minDistance;
    scratch.pose.pos.x = scratch.diff.x + scratch.target.x;
    scratch.pose.pos.y = scratch.diff.y + scratch.target.y;
    scratch.pose.pos.z = scratch.diff.z + scratch.target.z;
    btlCameraClampOffsetToLimit(&scratch.pose, &scratch.pose.pos);
    btlCameraSetupActionGeometry(NULL, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
    btlMainCurveReset(&camera->curve, &scratch.pose);
    btlCameraKeyFrameCopy2(&camera->pose, &scratch.pose);
}

// FUN_002b3680
void btlCameraUpdateStateReset(void)
{
}

/* Build a 1.725-second opening shot looking at the enemy group from the leader's side. Rotate the start by 30
 * degrees for a group or increase the final distance for a solo party. */
// FUN_002b3690
void btlCameraInitStateEncount(BtlCamera* camera)
{
    BtlUnit* unit;
    f32 firstScale;
    f32 secondScale;
    struct
    {
        RwV3d firstPos;
        RtQuat firstRot;
        RwV3d secondPos;
        RtQuat secondRot;
        u8 pad_38[8];
        RwV3d direction;
        u8 pad_4c[4];
        RwV3d base;
        u8 pad_5c[4];
        RwV3d center;
        f32 scalar;
    } work;

    unit = gBtl->actionList.head->unit;
    firstScale = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 0, 0, &work.scalar, 0, 1);
    btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 0, &work.base, 0, 0, 1);
    work.base.y = 0.5f * work.scalar;
    btlUnitGetGridSphereCenter(unit, &work.center);
    work.center.y = work.center.y + 0.75f * (unit->height * unit->scale);
    btlCameraLookAtQuat(&work.firstRot, &work.center, &work.base, &gBtlAxisY);
    work.secondRot = work.firstRot;
    secondScale = 250.0f / tanf(0.5f * camera->fovRad);
    if (gBtl->partyCount > 1)
    {
        RtQuatRotate(&work.firstRot, &gBtlAxisY,
                     30.0f, rwCOMBINEPOSTCONCAT);
    }
    RtQuatTransformVectors(&work.direction, &gBtlAxisNegZ, 1,
                           &work.firstRot);
    work.direction.x = work.direction.x * secondScale;
    work.direction.y = work.direction.y * secondScale;
    work.direction.z = work.direction.z * secondScale;
    work.firstPos.x = work.base.x + work.direction.x;
    work.firstPos.y = work.base.y + work.direction.y;
    work.firstPos.z = work.base.z + work.direction.z;
    firstScale = (0.875f * firstScale) /
                 tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    if (gBtl->partyCount == 1)
    {
        firstScale +=
            (0.5f * (unit->height * unit->scale)) /
            tanf(0.5f * camera->fovRad);
    }
    RtQuatTransformVectors(&work.direction, &gBtlAxisNegZ, 1,
                           &work.secondRot);
    work.direction.x = work.direction.x * firstScale;
    work.direction.y = work.direction.y * firstScale;
    work.direction.z = work.direction.z * firstScale;
    work.secondPos.x = work.base.x + work.direction.x;
    work.secondPos.y = work.base.y + work.direction.y;
    work.secondPos.z = work.base.z + work.direction.z;
    btlMainCurveSetPoses(&camera->curve, (BtlCameraKeyFrame *)&work.firstPos, (BtlCameraKeyFrame *)&work.secondPos, 1);
    btlCameraSetCurveDuration(camera, 1.725f);
}

/* measured: btlCameraInitStateWin MATCH only with opt_loop_invariants on (MISMATCH nd 560 without). */
#pragma opt_loop_invariants on
/* Frame the winner on a six-second, four-pose curve. Randomly start at +60 or -60 degrees, turn 30 degrees per
 * pose across the unit's front and increase distance by 37.5 units each step. */
// FUN_002b3980
void btlCameraInitStateWin(BtlCamera* camera)
{
    struct B3980Scratch {
        BtlCameraKeyFrame records[4];
        RwMatrix matrix;
        RwV3d view;
        u32 viewPad;
        RwV3d transformed;
        u32 transformedPad;
        RwV3d center;
        u32 centerPad;
        f32 output[3];
    };
    f32 temp_f1;
    f32 var_f25;
    f32 var_f24;
    f32 var_f23;
    f32 temp_f22;
    f32 temp_f21_2;
    f32 temp_f20_2;
    f32 temp_f20;
    f32 temp_f21;
    s32 recordIndex;
    BtlUnit* temp_16;
    struct B3980Scratch scratch;
    temp_16 = camera->action->unit;
    btlUnitGetSphereWorldCenter(temp_16, &scratch.center);
    temp_f1 = temp_16->scale;
    temp_f20 = temp_16->sphereRadius * temp_f1;
    temp_f21 = 0.5f * (temp_16->height * temp_f1);
    scratch.center.y = 0.2f * temp_f21 + scratch.center.y;
    if (!(temp_f20 <= temp_f21)) {
        var_f25 = (1.25f * temp_f20) /
                  tanf(gBtlCameraFovDefault * (camera->fovRad * 0.5f));
    } else {
        var_f25 = (1.25f * temp_f21) /
                  tanf(camera->fovRad * 0.5f);
    }
    if (datCalcRand(DATCALC_RAND_PERCENT) > 0x32) {
        var_f24 = 60.0f;
        var_f23 = -30.0f;
    } else {
        var_f24 = -60.0f;
        var_f23 = 30.0f;
    }
    recordIndex = 0;
    while ((recordIndex & 0xffff) < 4) {
        RwMatrixRotate(&scratch.matrix, &gBtlAxisY, var_f24, 0);
        RwV3dTransformVector(&scratch.view, &gBtlAxisZ, &scratch.matrix);
        RtQuatTransformVectors(&scratch.transformed, &scratch.view, 1, &temp_16->rot);
        temp_f22 = scratch.transformed.x * var_f25;
        temp_f21_2 = scratch.transformed.y * var_f25;
        temp_f20_2 = scratch.transformed.z * var_f25;
        scratch.output[0] = scratch.center.x + temp_f22;
        scratch.output[1] = scratch.center.y + temp_f21_2;
        scratch.output[2] = scratch.center.z + temp_f20_2;
        btlCameraLookAtQuat(&scratch.records[(u16)recordIndex].rot,
                     scratch.output, &scratch.center, &gBtlAxisY);
        scratch.records[(u16)recordIndex].pos.x = scratch.center.x + temp_f22;
        scratch.records[(u16)recordIndex].pos.y = scratch.center.y + temp_f21_2;
        scratch.records[(u16)recordIndex].pos.z = scratch.center.z + temp_f20_2;
        var_f24 = var_f24 + var_f23;
        var_f25 = var_f25 + 37.5f;
        recordIndex = (recordIndex + 1) & 0xffff;
    }
    btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
    btlMainCurveSetFourPoses(camera, &scratch.records[0],
                 &scratch.records[1],
                 &scratch.records[2],
                 &scratch.records[3], 1);
    btlCameraSetCurveDuration(camera, 6.0f);
}
#pragma opt_loop_invariants reset

/* Frame the unit whose physical condition changed on a ten-second curve. The four poses turn from 65 to -10
 * degrees in 25-degree steps. Increase the offset length by 25 units per step before flooring eye Y at 5. */
// FUN_002b3c60
void btlCameraInitStateCondition(BtlCamera* camera)
{
  RwV3d center;
  RwV3d transformed;
  struct {
    u8 frameBytes[0x70];
    RwMatrix matrix;
    f32 directionX;
    f32 directionY;
    f32 directionZ;
  } scratch;
  BtlUnit* unit;
  f32 radius;
  f32 halfHeight;
  f32 distance;
  f32 angle;
  s32 i;

  unit = camera->action->unit;
  btlUnitGetSphereWorldCenter(unit, &center);
  radius = unit->sphereRadius * unit->scale;
  halfHeight = 0.5f * (unit->height * unit->scale);
  center.y = 0.0f + center.y + 0.2f * halfHeight;
  RtQuatTransformVectors(&transformed, &gBtlAxisZ, 1, &unit->rot);
  scratch.directionX = 350.0f * transformed.x;
  scratch.directionY = 350.0f * transformed.y;
  scratch.directionZ = 350.0f * transformed.z;
  distance = (center.y + scratch.directionY) - 35.0f;
  transformed.x = (center.x + scratch.directionX) - center.x;
  transformed.y = distance - center.y;
  transformed.z = (center.z + scratch.directionZ) - center.z;
  RwV3dNormalize(&transformed, &transformed);
  if (!(radius < halfHeight))
  {
    distance = 1.75f * radius /
               tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
  }
  else
  {
    distance = gBtlCameraFovDefault * halfHeight /
               tanf(0.5f * camera->fovRad);
  }
  angle = 65.0f;
  i = 0;
  while ((i & 0xffff) < 4)
  {
    RwMatrixRotate(&scratch.matrix, &gBtlAxisY, angle,
                   rwCOMBINEREPLACE);
    RwV3dTransformVector((RwV3d*)&scratch.directionX, &transformed,
                 &scratch.matrix);
    ((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].pos.x =
        0.0f + center.x + scratch.directionX * distance;
    ((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].pos.y =
        0.0f + center.y + scratch.directionY * distance;
    ((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].pos.z =
        0.0f + center.z + scratch.directionZ * distance;
    if (((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].pos.y < 5.0f)
    {
      ((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].pos.y = 5.0f;
    }
    btlCameraLookAtQuat(&((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].rot,
                 &((BtlCameraKeyFrame*)scratch.frameBytes)[(u16)i].pos,
                 &center, &gBtlAxisY);
    angle = angle + -25.0f;
    distance = distance + 25.0f;
    i = (i + 1) & 0xffff;
  }
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
  btlMainCurveSetFourPoses(camera, (BtlCameraKeyFrame*)&scratch.frameBytes[0],
               (BtlCameraKeyFrame*)&scratch.frameBytes[0x1c],
               (BtlCameraKeyFrame*)&scratch.frameBytes[0x38],
               (BtlCameraKeyFrame*)&scratch.frameBytes[0x54], 1);
  btlCameraSetCurveDuration(camera, 10.0f);
}

/* Ease from the current pose to an elevated turn-order view over 0.75 seconds. Bias the group focus toward the
 * acting unit's grid position and apply the camera limits to both endpoints. */
// FUN_002b3f80
void btlCameraInitStateOrder(BtlCamera* camera)
{
  struct Scratch {
    BtlCameraKeyFrame matrix;
    BtlCameraKeyFrame next;
    RwV3d center;
    u8 pad_0044[4];
    RwV3d direction;
    u8 pad_0054[4];
    RwV3d target;
    u8 pad_0064[4];
    RwV3d endpoint;
    u8 pad_0074[4];
    RwV3d candidate;
    u8 pad_0084[4];
    f32 halfA;
    f32 halfB;
  } scratch;
  BtlUnit* unit;
  f32 scale;
  f32 length;
  f32 factor;
  f32 midpoint;

  unit = camera->action->unit;
  btlCameraKeyFrameCopy(&scratch.matrix, &camera->pose);
  scale = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 1, &scratch.endpoint, &scratch.halfB, &scratch.halfA, 1);
  midpoint = scratch.halfB - scratch.halfA;
  scratch.endpoint.y = midpoint * 0.5f + scratch.halfA;
  scale = scale / tanf(gBtlCameraFovDefault * (camera->fovRad * 0.5f));
  btlUnitGetGridSphereCenter(unit, &scratch.center);
  scratch.target.x = scratch.center.x;
  scratch.target.y = scratch.endpoint.y;
  scratch.target.z = scratch.center.z;
  scratch.direction.x = scratch.center.x - scratch.endpoint.x;
  scratch.direction.y = scratch.target.y - scratch.target.y;
  scratch.direction.z = scratch.center.z - scratch.endpoint.z;
  length = RwV3dNormalize(&scratch.direction, &scratch.direction);
  factor = gBtlCameraFocusRatio;
  factor = factor * length;
  length = factor;
  scratch.direction.x = scratch.direction.x * length;
  scratch.direction.y = scratch.direction.y * length;
  scratch.direction.z = scratch.direction.z * length;
  scratch.candidate.x = scratch.endpoint.x + scratch.direction.x;
  scratch.candidate.y = scratch.endpoint.y + scratch.direction.y;
  scratch.candidate.z = scratch.endpoint.z + scratch.direction.z;
  scratch.target.x = scratch.center.x;
  scratch.target.y = scratch.halfB * 2.5f;
  scratch.target.z = scratch.center.z;
  btlCameraLookAtQuat(&scratch.next.rot, &scratch.target, &scratch.candidate, &gBtlAxisY);
  RtQuatTransformVectors(&scratch.direction, &gBtlAxisNegZ, 1, &scratch.next.rot);
  scratch.direction.x = scratch.direction.x * scale;
  scratch.direction.y = scratch.direction.y * scale;
  scratch.direction.z = scratch.direction.z * scale;
  scratch.next.pos.x = scratch.candidate.x + scratch.direction.x;
  scratch.next.pos.y = scratch.candidate.y + scratch.direction.y;
  scratch.next.pos.z = scratch.candidate.z + scratch.direction.z;
  btlCameraClampOffsetToLimit(&scratch.matrix, &scratch.matrix.pos);
  btlCameraClampOffsetToLimit(&scratch.next, &scratch.next.pos);
  btlMainCurveSetPoses(&camera->curve, &scratch.matrix, &scratch.next, 1);
  btlCameraSetCurveDuration(camera, 0.75f);
}

/* Camera REINFORCE init: builds the key frames for reinforcement arrival from the grid sphere centres and lengths. */
// FUN_002b41e0
void btlCameraInitStateReinforce(BtlCamera* camera)
{
    struct B41Work
    {
        BtlCameraKeyFrame current;
        RwV3d target;
        RtQuat targetRot;
        u8 pad_38[8];
        BtlCameraQuatBlend blend;
        u8 pad_68[8];
        RtQuat blendedRot;
        u8 pad_80[8];
        RwV2d horizontal;
        RwV3d center;
        u8 pad_9c[4];
        RwV3d pointNear;
        u8 pad_ac[4];
        RwV3d delta;
        u8 pad_bc[4];
        RwV3d candidate;
        u8 pad_cc[4];
    } work;
    BtlUnit* unit;
    f32 halfDistance;
    f32 desiredDistance;
    f32 radius;
    f32 angle;
    f32 ratio;
    f32 sideOffset;
    f32 x;
    f32 xSquared;
    f32 cube;

    unit = camera->action->unit;
    radius = unit->sphereRadius * unit->scale;
    btlCameraKeyFrameCopy(&work.current, &camera->pose);
    btlUnitGetGridSphereCenter(unit, &work.center);

    work.delta.x = work.current.pos.x - work.center.x;
    work.delta.y = work.current.pos.y - work.center.y;
    work.delta.z = work.current.pos.z - work.center.z;
    halfDistance = RwV3dLength(&work.delta);
    halfDistance = halfDistance * 0.5f;
    desiredDistance = (1.5f * radius) /
                      tanf(0.5f * camera->fovRad);

    RtQuatTransformVectors(&work.delta, &gBtlAxisZ, 1, &unit->rot);
    x = 0.5f * radius;
    work.candidate.x = work.delta.x * x;
    work.candidate.y = work.delta.y * x;
    work.candidate.z = work.delta.z * x;
    work.pointNear.x = work.center.x + work.candidate.x;
    work.pointNear.y = work.center.y + work.candidate.y;
    work.pointNear.z = work.center.z + work.candidate.z;

    work.candidate.x = work.delta.x * desiredDistance;
    work.candidate.y = work.delta.y * desiredDistance;
    work.candidate.z = work.delta.z * desiredDistance;
    work.candidate.x = work.candidate.x + work.pointNear.x;
    work.candidate.y = work.candidate.y + work.pointNear.y;
    work.candidate.z = work.candidate.z + work.pointNear.z;
    work.candidate.y = work.candidate.y +
        0.8f * (unit->height * unit->scale);

    btlCameraLookAtQuat(&work.targetRot, &work.candidate,
                 &work.pointNear, &gBtlAxisY);
    angle = btlTargetQuatAngle(&work.current.rot,
                         &work.targetRot);
    if (angle > 0.7853982f)
    {
        ratio = 0.7853982f / angle;
        FUN_004be310(&work.current.rot,
                     &work.targetRot,
                     &work.blend);
        if (ratio <= 0.0f)
        {
            work.blendedRot = work.current.rot;
        }
        else if (1.0f <= ratio)
        {
            work.blendedRot = work.targetRot;
        }
        else
        {
            f32 firstWeight;

            firstWeight = 1.0f - ratio;
            if (work.blend.flag == 0)
            {
                x = firstWeight * work.blend.scalar;
                xSquared = x * x;
                cube = xSquared * x;
                firstWeight = sBtlCameraSinC13C * xSquared + (-2.505076e-08f);
                firstWeight = xSquared * firstWeight + sBtlCameraSinC9B;
                firstWeight = xSquared * firstWeight + (-0.0001984127f);
                firstWeight = xSquared * firstWeight + 0.008333334f;
                firstWeight = xSquared * firstWeight + (-0.16666667f);
                firstWeight = cube * firstWeight + x;

                x = ratio * work.blend.scalar;
                xSquared = x * x;
                ratio =
                    xSquared * x *
                    (xSquared *
                     (xSquared *
                      (xSquared *
                       (xSquared *
                        (sBtlCameraSinC13C * xSquared +
                         (-2.505076e-08f)) +
                        sBtlCameraSinC9B) +
                       (-0.0001984127f)) +
                      0.008333334f) +
                     (-0.16666667f)) +
                    x;
            }

            work.blendedRot.imag.x =
                work.blend.first.imag.x * firstWeight;
            work.blendedRot.imag.y =
                work.blend.first.imag.y * firstWeight;
            work.blendedRot.imag.z =
                work.blend.first.imag.z * firstWeight;
            work.blendedRot.imag.x = work.blendedRot.imag.x +
                work.blend.second.imag.x * ratio;
            work.blendedRot.imag.y = work.blendedRot.imag.y +
                work.blend.second.imag.y * ratio;
            work.blendedRot.imag.z = work.blendedRot.imag.z +
                work.blend.second.imag.z * ratio;
            work.blendedRot.real =
                work.blend.first.real * firstWeight +
                work.blend.second.real * ratio;
        }

        RtQuatTransformVectors(&work.delta, &gBtlAxisNegZ, 1,
                               &work.blendedRot);
        work.candidate.x = work.pointNear.x + work.delta.x;
        work.candidate.y = work.pointNear.y + work.delta.y;
        work.candidate.z = work.pointNear.z + work.delta.z;
        btlCameraLookAtQuat(&work.targetRot, &work.candidate,
                     &work.pointNear, &gBtlAxisY);
    }

    if (halfDistance < 600.0f)
    {
        halfDistance = 600.0f;
    }
    RtQuatTransformVectors(&work.delta, &gBtlAxisNegZ, 1,
                           &work.targetRot);
    work.delta.x *= halfDistance;
    work.delta.y *= halfDistance;
    work.delta.z *= halfDistance;

    sideOffset = halfDistance *
                 tanf(gBtlCameraFovDefault *
                              (0.5f * camera->fovRad));
    sideOffset = sideOffset * 0.21875f;
    work.horizontal.x = work.delta.x;
    work.horizontal.y = work.delta.z;
    RwV2dNormalize(&work.horizontal, &work.horizontal);
    work.pointNear.x += work.horizontal.y * sideOffset;
    work.pointNear.z -= work.horizontal.x * sideOffset;

    work.target.x = work.pointNear.x + work.delta.x;
    work.target.y = work.pointNear.y + work.delta.y;
    work.target.z = work.pointNear.z + work.delta.z;
    btlMainCurveSetPoses(&camera->curve, &work.current, (BtlCameraKeyFrame *)&work.target, 1);
    btlCameraSetCurveDuration(camera, 1.25f);
}

// FUN_002b4720
void btlCameraUpdateStateReinforce(int cameraAddress)
{
  BtlCamera* camera;
  BtlAction* action;
  BtlUnit* unit;
  RwV3d center;
  camera = (BtlCamera*)cameraAddress;
  action = camera->action;
  if ((action != NULL) && ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)) {
    unit = action->unit;
    btlUnitGetSphereWorldCenter(unit,&center);
    btlCameraSetupActionGeometry(camera->action, &camera->pose.pos, &center,
        unit->sphereRadius * unit->scale * 0.5f,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR |
         BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA | BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA));
  }
  return;
}

// FUN_002b47b0
void btlCameraInitStateAnalyze(BtlCamera* camera)
{
  typedef struct B47Scratch {
    BtlCameraKeyFrame first;
    BtlCameraKeyFrame last;
    u8 pad0[8];
    RwV3d transformed;
    u8 pad1[4];
    RwV3d worldSecond;
    u8 pad2[4];
    RwV3d worldFirst;
    u8 pad3[4];
    RwV3d sourceSecond;
    u8 pad4[4];
    RwV3d sourceFirst;
    u8 pad5[4];
  } B47Scratch;
  BtlAction* action;
  BtlUnit* unit;
  s16 state;
  B47Scratch scratch;
  /* Caller-specific typed ABI: this path supplies the vector and mode arguments explicitly. */

  action = camera->action;
  if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
    return;
  }
  unit = action->unit;
  if (unit->genus != UNIT_GENUS_EC) {
    return;
  }

  state = unit->idleAnimId;
  switch (state) {
  case BTLUNIT_ANIM_IDLE_AILMENT:
    scratch.sourceFirst = gBtlPartyRecords[unit->charId].analyzeIdleAnim3First;
    scratch.sourceSecond = gBtlPartyRecords[unit->charId].analyzeIdleAnim3Second;
    break;
  case 9:
    scratch.sourceFirst = gBtlPartyRecords[unit->charId].analyzeIdleAnim9First;
    scratch.sourceSecond = gBtlPartyRecords[unit->charId].analyzeIdleAnim9Second;
    break;
  case BTLUNIT_ANIM_IDLE_LOWHP:
    if (datCalcEnemyHasTableFlag(unit->datUnit) != 0) {
      scratch.sourceFirst = gBtlPartyRecords[unit->charId].analyzeIdleAnim3First;
      scratch.sourceSecond = gBtlPartyRecords[unit->charId].analyzeIdleAnim3Second;
      break;
    }
  default:
    scratch.sourceFirst = gBtlPartyRecords[unit->charId].analyzeDefaultFirst;
    scratch.sourceSecond = gBtlPartyRecords[unit->charId].analyzeDefaultSecond;
    break;
  }

  RtQuatTransformVectors(&scratch.sourceFirst, &scratch.sourceFirst, 1, &unit->rot);
  RtQuatTransformVectors(&scratch.sourceSecond, &scratch.sourceSecond, 1, &unit->rot);
  scratch.worldFirst.x = unit->pos.x + scratch.sourceFirst.x;
  scratch.worldFirst.y = unit->pos.y + scratch.sourceFirst.y;
  scratch.worldFirst.z = unit->pos.z + scratch.sourceFirst.z;
  scratch.worldSecond.x = unit->pos.x + scratch.sourceSecond.x;
  scratch.worldSecond.y = unit->pos.y + scratch.sourceSecond.y;
  scratch.worldSecond.z = unit->pos.z + scratch.sourceSecond.z;

  btlCameraLookAtQuat(&scratch.last.rot, &scratch.worldFirst, &scratch.worldSecond, &gBtlAxisY);
  scratch.last.pos = scratch.worldFirst;
  scratch.first.rot = scratch.last.rot;
  RtQuatTransformVectors(&scratch.transformed, &gBtlAxisNegZ, 1, &scratch.last.rot);
  scratch.transformed.x = scratch.transformed.x * 100.0f;
  scratch.transformed.y = scratch.transformed.y * 100.0f;
  scratch.transformed.z = scratch.transformed.z * 100.0f;
  scratch.first.pos.x = scratch.last.pos.x + scratch.transformed.x;
  scratch.first.pos.y = scratch.last.pos.y + scratch.transformed.y;
  scratch.first.pos.z = scratch.last.pos.z + scratch.transformed.z;
  if (scratch.first.pos.y < 25.0f) {
    scratch.first.pos.y = 25.0f;
  }
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 1);
  btlMainCurveSetPoses(&camera->curve, &scratch.first, &scratch.last, 1);
  btlCameraSetCurveDuration(camera, 2.0f);
}

// FUN_002b4bc0

void btlCameraInitStateAssist(BtlCamera* camera)
{
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, 0);
}


/* Camera ASSIST update: sets two look-at poses and the curve duration for the assist movement. */
// FUN_002B4C00
void btlCameraUpdateStateAssist(int cameraAddress)
{
  struct {
    RwV3d first;
    u8 firstTransform[16];
    RwV3d second;
    u8 secondTransform[16];
  } scratch;
  BtlCamera* cameraData;

  if (((BtlCamera*)cameraAddress)->updateCounter == 0) {
    btlCameraLookAtQuat(scratch.firstTransform, &gBtlAssistCameraPhase1StartPos, gBtlAssistCameraPhase1StartLook, &gBtlAxisY);
    scratch.first = gBtlAssistCameraPhase1StartPos;
    btlCameraLookAtQuat(scratch.secondTransform, &gBtlAssistCameraPhase1EndPos, gBtlAssistCameraPhase1EndLook, &gBtlAxisY);
    scratch.second = gBtlAssistCameraPhase1EndPos;
    btlMainCurveSetPoses(&gBtl->camera.curve, (BtlCameraKeyFrame *)&scratch.first, (BtlCameraKeyFrame *)&scratch.second, 1);
    cameraData = &gBtl->camera;
    btlCameraSetCurveDuration(cameraData, 1.2333333f);
  } else if (((BtlCamera*)cameraAddress)->updateCounter == 0x25) {
    btlCameraLookAtQuat(scratch.firstTransform, gBtlAssistCameraPhase2StartPos, gBtlAssistCameraPhase2StartLook, &gBtlAxisY);
    scratch.first = *(RwV3d*)gBtlAssistCameraPhase2StartPos;
    btlCameraLookAtQuat(scratch.secondTransform, &gBtlAssistCameraPhase2EndPos, gBtlAssistCameraPhase2EndLook, &gBtlAxisY);
    scratch.second = gBtlAssistCameraPhase2EndPos;
    btlMainCurveSetPoses(&gBtl->camera.curve, (BtlCameraKeyFrame *)&scratch.first, (BtlCameraKeyFrame *)&scratch.second, 1);
    cameraData = &gBtl->camera;
    btlCameraSetCurveDuration(cameraData, 0.7f);
  }
}

/* Per-frame view update of the ROUNDUP camera. */
// FUN_002B4DB0
void btlCameraRoundupUpdateFrame(BtlCamera* camera, f32 scaleFactor)
{
  float scale;
  float tanHalf;
  struct {
    RwMatrix matrix;
    BtlCameraKeyFrame pose;
    u8 pad_5c[4];
    RwV3d direction;
    u8 pad_6c[4];
    RwV3d focus;
    u8 pad_7c[4];
  } scratch;
  scale = (float)btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,0,&scratch.focus,0,0,1);
  scratch.focus.y = 0.0f;
  RwMatrixRotate(&scratch.matrix,&gBtlAxisX,-17.5f,0);
  RwMatrixRotate(&scratch.matrix,&gBtlAxisY,camera->focus.position.x,rwCOMBINEPOSTCONCAT);
  RwV3dTransformVector(&scratch.direction, &gBtlAxisZ, &scratch.matrix);
  tanHalf = tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
  tanHalf = (scale * scaleFactor) / tanHalf;
  scratch.pose.pos.x = scratch.direction.x * tanHalf;
  scratch.pose.pos.y = scratch.direction.y * tanHalf;
  scratch.pose.pos.z = scratch.direction.z * tanHalf;
  btlCameraLookAtQuat(&scratch.pose.rot,&scratch.pose.pos,&scratch.focus,&gBtlAxisY);
  if (scratch.pose.pos.y < 25.0f) {
    scratch.pose.pos.y = 25.0f;
  }
  camera->focus.position.x = camera->focus.position.x + 0.25f;
  if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0) {
    btlCameraClampOffsetToLimit(&scratch.pose, &scratch.pose.pos);
  }
  btlMainCurveReset(&camera->curve, &scratch.pose);
}

// FUN_002b4f40
void btlCameraInitStateRoundup(int cameraAddress)
{
  BtlCamera* camera;
  camera = (BtlCamera*)cameraAddress;
  camera->focus.position.x = (float)datCalcRand(0x168);
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
}

// FUN_002b4fd0
void btlCameraUpdateStateRoundup(int cameraAddress)
{
  btlCameraRoundupUpdateFrame((BtlCamera*)cameraAddress, 0.85f);
}

/* Camera ESCAPE init: frames the party for the escape from the grid sphere centres and the group centre. */
// FUN_002B5000
void btlCameraInitStateEscape(int cameraAddress)
{
  BtlCamera* camera;
  BtlUnit* unit;
  float scale;
  float tanHalf;
  float length;
  RwV3d mat;
  RwV3d pos;
  RwV3d diff;
  struct {
    BtlCameraKeyFrame out;
    f32 end [3];
    RtQuat endRot; // 0x28. end[3] + endRot is the second BtlCameraKeyFrame (end pose)
  } pkt;
  camera = (BtlCamera*)cameraAddress;
  unit = camera->action->unit;
  btlCameraKeyFrameCopy(&pkt.out, &camera->pose);
  scale = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,1,&mat,0,0,1);
  mat.y = 0.0f;
  btlUnitGetGridSphereCenter(unit,&pos);
  pos.y = pos.y + 0.8f * (unit->height * unit->scale);
  btlCameraLookAtQuat(&pkt.endRot,&pos,&mat,&gBtlAxisY);
  tanHalf = tanf(1.2f * (0.5f * camera->fovRad));
  scale = scale / tanHalf;
  diff.x = pos.x - mat.x;
  diff.y = pos.y - mat.y;
  diff.z = pos.z - mat.z;
  length = RwV3dNormalize(&diff,&diff);
  tanHalf = tanf(1.2f * (0.5f * camera->fovRad));
  length = length + (5.0f * (unit->sphereRadius * unit->scale)) / tanHalf;
  if (!(scale <= length)) {
    scale = scale;
  }
  else {
    scale = length;
  }
  diff.x = diff.x * scale;
  diff.y = diff.y * scale;
  diff.z = diff.z * scale;
  pkt.end[0] = diff.x + mat.x;
  pkt.end[1] = diff.y + mat.y;
  pkt.end[2] = diff.z + mat.z;
  if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0) {
    btlCameraClampOffsetToLimit((BtlCameraKeyFrame *)pkt.end, (RwV3d *)pkt.end);
  }
  btlMainCurveSetPoses(&camera->curve,&pkt.out,(BtlCameraKeyFrame *)pkt.end,1);
  btlCameraSetCurveDuration(camera,1.0f);
}

// FUN_002B5240
void btlCameraInitStateEscapeMes(BtlCamera* camera)
{
    BtlUnit* actor;
    BtlUnit* target;
    RwV3d actorCenter;
    RwV3d targetCenter;
    RwV3d separation;
    RwV3d levelDirection;
    RwV3d focus;
    RwV3d eye;
    RwV2d horizontal;
    BtlCameraKeyFrame pose;
    f32 radius;
    f32 fraction;
    f32 offset;
    f32 range;
    f32 distance;
    f32 side;
    f32 x;
    f32 y;
    f32 z;

    actor = camera->action->unit;
    target = gBtl->actionList.head->unit;
    btlUnitGetSphereWorldCenter(actor, &actorCenter);
    radius = actor->sphereRadius * actor->scale;
    btlUnitGetSphereWorldCenter(target, &targetCenter);

    separation.x = actorCenter.x - targetCenter.x;
    separation.y = actorCenter.y - targetCenter.y;
    separation.z = actorCenter.z - targetCenter.z;
    fraction = 0.1f * RwV3dNormalize(&separation, &separation);
    RwV3dScale(&focus, &separation, fraction);
    focus.x += targetCenter.x;
    focus.y += targetCenter.y;
    focus.z += targetCenter.z;

    /* Use the target's height for both endpoints of the lateral direction. */
    eye = actorCenter;
    eye.y = targetCenter.y;
    levelDirection.x = eye.x - targetCenter.x;
    levelDirection.y = eye.y - targetCenter.y;
    levelDirection.z = eye.z - targetCenter.z;
    RwV3dNormalize(&levelDirection, &levelDirection);
    offset = 1.5f * radius;
    eye.x -= levelDirection.z * offset;
    eye.z += levelDirection.x * offset;
    eye.y = actorCenter.y + 0.15f * (actor->height * actor->scale);
    btlCameraLookAtQuat(&pose.rot, &eye, &focus, &gBtlAxisY);

    range = 5.0f * radius / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    RwV3dScale(&separation, &separation, range);
    y = eye.y + separation.y;
    z = eye.z + separation.z;
    x = eye.x + separation.x;
    separation.x = x - focus.x;
    separation.y = y - focus.y;
    separation.z = z - focus.z;

    distance = RwV3dNormalize(&separation, &separation);
    RwV3dScale(&separation, &separation, distance);
    side = distance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    side *= 0.1328125f;
    horizontal.x = separation.x;
    horizontal.y = separation.z;
    RwV2dNormalize(&horizontal, &horizontal);
    focus.x -= horizontal.y * side;
    focus.z += horizontal.x * side;
    pose.pos.x = focus.x + separation.x;
    pose.pos.y = focus.y + separation.y;
    pose.pos.z = focus.z + separation.z;
    if (pose.pos.y < 25.0f) {
        pose.pos.y = 25.0f;
    }
    btlMainCurveReset(&camera->curve, &pose);
    btlCameraSetupActionGeometry(camera->action, &actorCenter, &targetCenter, 50.0f,
        (BTLCAMERA_GEOMETRY_REVEAL_ACTOR | BTLCAMERA_GEOMETRY_REVEAL_LIST_HEAD));
}

// FUN_002b55d0

void btlCameraInitStateChangeForm(void)

{
  mdlEffectStartCrossfade(8);
  return;
}


// FUN_002b5600
void btlCameraUpdateStateChangeForm(void* work)

{
  BtlCamera* camera = work;
  BtlCameraKeyFrame pose;

  btlCameraBuildCommandFramePair(camera, 0, NULL, &pose);
  btlMainCurveReset(&camera->curve, &pose);
  return;
}

// FUN_002b5650
void btlCameraInitStateNyxFeather(int cameraAddress)
{
  BtlCamera* camera;
  camera = (BtlCamera*)cameraAddress;
  camera->focus.position.x = (float)datCalcRand(0x168);
  btlCameraSetupActionGeometry(camera->action, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
}

/* Camera NYX FEATHER update: rotates the offset around the unit and sets the action geometry for the feather effect. */
// FUN_002b56e0
void btlCameraUpdateStateNyxFeather(u8* cameraBytes)
{
  BtlCamera* camera;
  BtlUnit* unit;
  RwV3d spB0;
  RwV3d spA0;
  RwV3d sp90;
  BtlCameraKeyFrame pose;
  RwMatrix sp30;
  f32 scale;
  camera = (BtlCamera*)cameraBytes;
  unit = gBtl->actionList.head->unit;
  btlUnitGetSphereWorldCenter(unit, &spB0);
  spB0.y = 0.0f;
  RtQuatTransformVectors(&sp90, &gBtlAxisZ, 1, &unit->rot);
  RwMatrixRotate(&sp30, &gBtlAxisY, -52.5f, rwCOMBINEREPLACE);
  RwV3dTransformVector(&spA0, &sp90, &sp30);
  spA0.x = spA0.x * 80.0f;
  spA0.y = spA0.y * 80.0f;
  spA0.z = spA0.z * 80.0f;
  spB0.x = spB0.x + spA0.x;
  spB0.y = spB0.y + spA0.y;
  spB0.z = spB0.z + spA0.z;
  RwMatrixRotate(&sp30, &gBtlAxisX, -30.0f, rwCOMBINEREPLACE);
  RwMatrixRotate(&sp30, &gBtlAxisY, camera->focus.position.x, rwCOMBINEPOSTCONCAT);
  RwV3dTransformVector(&spA0, &gBtlAxisZ, &sp30);
  scale = 400.0f;
  pose.pos.x = spB0.x + spA0.x * scale;
  pose.pos.y = spB0.y + spA0.y * scale;
  pose.pos.z = spB0.z + spA0.z * scale;
  btlCameraLookAtQuat(&pose.rot, &pose.pos, &spB0, &gBtlAxisY);
  if (pose.pos.y < 25.0f) {
    pose.pos.y = 25.0f;
  }
  camera->focus.position.x = camera->focus.position.x + 0.25f;
  btlCameraSetupActionGeometry(NULL, NULL, NULL, 0.0f, 4);
  btlMainCurveReset(&camera->curve, &pose);
}

// FUN_002b58f0
void btlCameraInitStateAll(BtlCamera* camera)
{
    BtlUnit* unit;
    f32 radius;
    f32 distance;
    f32 aimOffset;
    f32 sideOffset;
    struct {
        RwMatrix matrix __attribute__((aligned(16)));
        u8 pad[8]; /* The matrix and the horizontal offset occupy separate 16-byte slots. */
        RwV2d offset;
        RwV3d source __attribute__((aligned(16)));
        RwV3d center __attribute__((aligned(16)));
        RwV3d direction __attribute__((aligned(16)));
        RwV3d delta __attribute__((aligned(16)));
        RwV3d unitCenter __attribute__((aligned(16)));
    } work;
    BtlCameraCurveFrame poses[2];

    unit = gBtl->actionList.head->unit;
    radius = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, 1, &work.source, NULL, NULL, 1);
    if (radius < 550.0f) {
        radius = 550.0f;
    }
    btlUnitGetGridSphereCenter(unit, &work.unitCenter);
    work.delta.x = work.unitCenter.x - work.source.x;
    work.delta.y = work.unitCenter.y - work.source.y;
    work.delta.z = work.unitCenter.z - work.source.z;
    aimOffset = 0.25f * RwV3dNormalize(&work.delta, &work.delta);
    work.direction.x = work.delta.x * aimOffset;
    work.direction.y = work.delta.y * aimOffset;
    work.direction.z = work.delta.z * aimOffset;
    work.center.x = work.source.x + work.direction.x;
    work.center.y = work.source.y + work.direction.y;
    work.center.z = work.source.z + work.direction.z;
    radius *= 0.9f;
    distance = radius / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    RwMatrixRotate(&work.matrix, &gBtlAxisX, 32.5f, rwCOMBINEREPLACE);
    RwV3dTransformVector(&work.direction, &gBtlAxisNegZ, &work.matrix);
    RtQuatTransformVectors(&work.delta, &work.direction, 1, &unit->rot);
    work.unitCenter.x = work.delta.x * radius;
    work.unitCenter.y = work.delta.y * radius;
    work.unitCenter.z = work.delta.z * radius;
    work.unitCenter.x += work.source.x;
    work.unitCenter.y += work.source.y;
    work.unitCenter.z += work.source.z;
    btlCameraLookAtQuat(&poses[1].rotation, &work.unitCenter, &work.center, &gBtlAxisY);
    RtQuatTransformVectors(&work.direction, &gBtlAxisNegZ, 1, &poses[1].rotation);
    work.delta.x = work.direction.x * distance;
    work.delta.y = work.direction.y * distance;
    work.delta.z = work.direction.z * distance;
    sideOffset = distance * tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    sideOffset *= 0.21875f;
    sideOffset *= 0.9f;
    work.offset.x = work.delta.x;
    work.offset.y = work.delta.z;
    RwV2dNormalize(&work.offset, &work.offset);
    work.center.x = work.center.x + work.offset.y * sideOffset;
    work.center.z = work.center.z - work.offset.x * sideOffset;
    poses[1].position.x = work.center.x + work.delta.x;
    poses[1].position.y = work.center.y + work.delta.y;
    poses[1].position.z = work.center.z + work.delta.z;
    poses[0].rotation = poses[1].rotation;
    distance -= 100.0f;
    work.delta.x = work.direction.x * distance;
    work.delta.y = work.direction.y * distance;
    work.delta.z = work.direction.z * distance;
    poses[0].position.x = work.center.x + work.delta.x;
    poses[0].position.y = work.center.y + work.delta.y;
    poses[0].position.z = work.center.z + work.delta.z;
    btlCameraSetupActionGeometry(NULL, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
    btlCameraClampOffsetToLimit((BtlCameraKeyFrame *)&poses[0].position.x, (RwV3d *)&poses[0].position.x);
    btlCameraClampOffsetToLimit((BtlCameraKeyFrame *)&poses[1].position.x, (RwV3d *)&poses[1].position.x);
    btlMainCurveSetPoses(&camera->curve, (BtlCameraKeyFrame *)&poses[0], (BtlCameraKeyFrame *)&poses[1], 1);
    btlCameraSetCurveDuration(camera, 3.0f);
}

/* Camera ENEMY_ALL init: frames the enemy group from the grid sphere centres and the group centre. */
// FUN_002b5cd0
void btlCameraInitStateEnemyAll(BtlCamera* camera)
{
    struct {
        f32 sp40;
        f32 sp44;
        f32 sp48;
        RtQuat sp4C;
        f32 sp5C;
        f32 sp60;
        f32 sp64;
        RtQuat sp68;
        u8 pad_to_80[8];
        RwMatrix sp80;
        u8 pad_to_C8[8];
        RwV2d horizontal;
        RwV3d partyCenter;
        f32 pad_to_E0_2[1];
        f32 spE0;
        f32 spE4;
        f32 spE8;
        f32 pad_to_F0[1];
        f32 spF0;
        f32 spF4;
        f32 spF8;
        f32 pad_to_100[1];
        f32 sp100;
        f32 sp104;
        f32 sp108;
        f32 pad_to_110[1];
        RwV3d actorCenter;
        f32 pad_tail;
    } stack;
#define sp40 stack.sp40
#define sp44 stack.sp44
#define sp48 stack.sp48
#define sp4C stack.sp4C
#define sp5C stack.sp5C
#define sp60 stack.sp60
#define sp64 stack.sp64
#define sp68 stack.sp68
#define sp80 stack.sp80
#define spE0 stack.spE0
#define spE4 stack.spE4
#define spE8 stack.spE8
#define spF0 stack.spF0
#define spF4 stack.spF4
#define spF8 stack.spF8
#define sp100 stack.sp100
#define sp104 stack.sp104
#define sp108 stack.sp108
    f32 var_f21;
    f32 temp_f0;
    f32 temp_f0_2;
    f32 temp_f1;
    f32 temp_f1_2;
    f32 temp_f1_3;
    f32 temp_f1_4;
    f32 temp_f1_5;
    f32 temp_f20;
    f32 temp_f2;
    f32 temp_f2_2;
    f32 temp_f3;
    f32 temp_f3_2;
    f32 temp_f5;
    f32 temp_f6;
    BtlUnit* work;
    f32 temp_e4;

    work = gBtl->actionList.head->unit;
    var_f21 = btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 1, &stack.partyCenter, 0, 0, 1);
    btlUnitGetGridSphereCenter(work, &stack.actorCenter);
    sp100 = stack.actorCenter.x - stack.partyCenter.x;
    sp104 = stack.actorCenter.y - stack.partyCenter.y;
    sp108 = stack.actorCenter.z - stack.partyCenter.z;
    temp_f1 = 0.2f * RwV3dNormalize((RwV3d*)&sp100, (RwV3d*)&sp100);
    temp_f3 = sp100 * temp_f1;
    spF0 = temp_f3;
    temp_f2 = sp104 * temp_f1;
    spF4 = temp_f2;
    temp_f1_2 = sp108 * temp_f1;
    spF8 = temp_f1_2;
    spE0 = stack.partyCenter.x + temp_f3;
    spE4 = stack.partyCenter.y + temp_f2;
    spE8 = stack.partyCenter.z + temp_f1_2;
    if (var_f21 < 450.0f)
    {
        var_f21 = 450.0f;
    }
    temp_f20 = var_f21 / tanf(1.2f * (0.5f * camera->fovRad));
    RwMatrixRotate(&sp80, &gBtlAxisX, 35.0f, rwCOMBINEREPLACE);
    RwV3dTransformVector((RwV3d*)&spF0, &gBtlAxisNegZ, &sp80);
    RtQuatTransformVectors((RwV3d*)&sp100, (RwV3d*)&spF0, 1,
                           &work->rot);
    stack.actorCenter.x = sp100 * var_f21;
    stack.actorCenter.y = sp104 * var_f21;
    stack.actorCenter.z = sp108 * var_f21;
    btlCameraLookAtQuat(&sp68, &stack.actorCenter.x, &spE0, &gBtlAxisY);
    RtQuatTransformVectors((RwV3d*)&spF0, &gBtlAxisNegZ, 1, &sp68);
    temp_f1_3 = 50.0f + temp_f20;
    temp_f0 = spF0 * temp_f1_3;
    sp100 = temp_f0;
    sp104 = spF4 * temp_f1_3;
    temp_f0_2 = spF8 * temp_f1_3;
    sp108 = temp_f0_2;
    temp_f1_4 = temp_f20 * tanf(1.2f * (0.5f * camera->fovRad));
    temp_f1_4 *= 0.21875f;
    temp_f1_4 *= 0.9f;
    stack.horizontal.x = sp100;
    stack.horizontal.y = sp108;
    RwV2dNormalize(&stack.horizontal, &stack.horizontal);
    temp_f6 = (spE0) + stack.horizontal.y * temp_f1_4;
    spE0 = temp_f6;
    temp_f5 = (spE8) - stack.horizontal.x * temp_f1_4;
    spE8 = temp_f5;
    sp5C = temp_f6 + sp100;
    temp_e4 = spE4;
    sp60 = temp_e4 + sp104;
    sp64 = temp_f5 + sp108;
    sp4C = sp68;
    temp_f1_5 = temp_f20 - 50.0f;
    temp_f3_2 = spF0 * temp_f1_5;
    sp100 = temp_f3_2;
    temp_f2_2 = spF4 * temp_f1_5;
    sp104 = temp_f2_2;
    temp_f0_2 = spF8 * temp_f1_5;
    sp108 = temp_f0_2;
    sp40 = temp_f6 + temp_f3_2;
    sp44 = temp_e4 + temp_f2_2;
    sp48 = temp_f5 + temp_f0_2;
    btlCameraSetupActionGeometry(NULL, NULL, NULL, 0.0f, BTLCAMERA_GEOMETRY_REVEAL_ALL);
    btlMainCurveSetPoses(&camera->curve, (BtlCameraKeyFrame *)&sp40, (BtlCameraKeyFrame *)&sp5C, 1);
    btlCameraSetCurveDuration(camera, 3.5f);
}
#undef sp40
#undef sp44
#undef sp48
#undef sp4C
#undef sp5C
#undef sp60
#undef sp64
#undef sp68
#undef sp80
#undef spE0
#undef spE4
#undef spE8
#undef spF0
#undef spF4
#undef spF8
#undef sp100
#undef sp104
#undef sp108
void btlCameraBuildTargetOnlyFrames(BtlCamera* camera, f32 firstScale, f32 secondScale);
// FUN_002B6070
void btlCameraBuildTargetOnlyFrames(BtlCamera* camera, f32 firstScale, f32 secondScale)
{
    BtlUnit* unit;
    u32 down;
    RwV3d offset;
    RwV3d heading;
    RwV3d center;
    RwMatrix rotation;
    BtlCameraKeyFrame poses[2];
    f32 firstDistance;
    f32 secondDistance;
    f32 radius;
    f32 angle;
    f32 distance;
    RwV3d lookPoint;

    unit = camera->action->unit;
    down = datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN);
    btlUnitGetAnimBoundsWorldCenter(unit, &center);
    if (down == 0) {
        center.y += 0.05f * (unit->height * unit->scale);
    } else {
        center.y -= 0.05f * (unit->height * unit->scale);
    }

    RtQuatTransformVectors(&heading, &gBtlAxisZ, 1, &unit->rot);
    offset.x = 200.0f * heading.x;
    offset.y = 200.0f * heading.y;
    offset.z = 200.0f * heading.z;
    /* Raise the world-space look point, then get the direction from the center. */
    lookPoint.y = center.y + offset.y;
    lookPoint.x = center.x + offset.x;
    lookPoint.z = center.z + offset.z;
    lookPoint.y += 75.0f;
    heading.x = lookPoint.x - center.x;
    heading.y = lookPoint.y - center.y;
    heading.z = lookPoint.z - center.z;
    RwV3dNormalize(&heading, &heading);
    radius = unit->sphereRadius * unit->scale;
    if (radius < 75.0f) {
        radius = 75.0f;
    }
    firstDistance = radius * firstScale;
    secondDistance = radius * secondScale;
    switch (datCalcRand(2)) {
    case 0:
        angle = 30.0f;
        break;
    default:
    case 1:
        angle = -30.0f;
        break;
    }

    RwMatrixRotate(&rotation, &gBtlAxisY, 0.5f * -angle, rwCOMBINEREPLACE);
    RwV3dTransformVector(&offset, &heading, &rotation);
    distance = firstDistance / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    RwV3dScale(&offset, &offset, distance);
    poses[0].pos.x = center.x + offset.x;
    poses[0].pos.y = center.y + offset.y;
    poses[0].pos.z = center.z + offset.z;
    btlCameraLookAtQuat(&poses[0].rot, &poses[0].pos, &center, &gBtlAxisY);

    RwMatrixRotate(&rotation, &gBtlAxisY, 0.5f * angle, rwCOMBINEREPLACE);
    RwV3dTransformVector(&offset, &heading, &rotation);
    distance = secondDistance / tanf(gBtlCameraFovDefault * (0.5f * camera->fovRad));
    RwV3dScale(&offset, &offset, distance);
    poses[1].pos.x = center.x + offset.x;
    poses[1].pos.y = center.y + offset.y;
    poses[1].pos.z = center.z + offset.z;
    btlCameraLookAtQuat(&poses[1].rot, &poses[1].pos, &center, &gBtlAxisY);

    if (poses[0].pos.y < 25.0f) {
        poses[0].pos.y = 25.0f;
    }
    if (poses[1].pos.y < 25.0f) {
        poses[1].pos.y = 25.0f;
    }
    btlMainCurveSetPoses(&camera->curve, &poses[0], &poses[1], 1);
    btlCameraSetCurveDuration(camera, 3.0f);
}

// FUN_002b6460

void btlCameraInitStateTargetOnly(BtlCamera* camera)
{
  btlCameraBuildTargetOnlyFrames(camera, 3.15f, 2.85f);
  return;
}

// FUN_002b6490

void btlCameraRestoreSeqTable(void)

{
  memcpy(gBtlAttackDownCameraScriptShinjiroMetis, gBtlAttackDownCameraScriptShinjiroMetisDefault, sizeof(BtlCameraSeqTable));
  return;
}

/* Camera script player: when the current preset has run its frames (or none has started), start the next one: place the
 * two key frames and look-at targets relative to the two actions' units, hand them to the curve, and step the index and counters.
 * `next` starts as the current index and is stepped to the following preset (compared with the count, then the subscript). `unitScale` is read once
 * per target arm before the reach radius (retail loads the scale first and multiplies radius * scale); measured: reusing `length` for the
 * scale swaps the mul operands (2 words). */
// Provisional name: runev2 (bt1-attack 2734, bt1-fnight 3602 / 3694 / 6207): ApplyEntry returns 1 each flip while the B64 work's elapsedFrames and frame advance by 1 per call (script 693d10 for the hero, 6944b0 in the guardian fight, camera state 0xc ATTACK_DOWN_P); the entry format (preset index, reach, curve duration) is code-only (poses not logged) and the numbering 'B64' is unexplained
// FUN_002B64D0
u32 btlCameraAttackDownPApplyEntry(BtlCamera* camera, B64CameraWork* work)
{
    RwV3d dir;
    RwV3d scaled;
    RwV3d position;
    RwV3d offsetA;
    RwV3d offsetB;
    RwV3d config;
    RwV3d unitA;
    RwV3d unitB;
    BtlCameraKeyFrame frames[2];
    RwMatrix roll;
    RtQuat rotation;
    RwV3d rotated[2];
    RwV3d target[2];
    B64CameraScript* script;
    B64CameraEntry* entry;
    BtlActorGeometry* geometry;
    BtlUnit* unit;
    f32 length;
    f32 unitScale;
    s16 index;
    s16 next;

    if (btlCameraIsEnabled(work) == 0)
    {
        return 0;
    }
    script = work->script;
    index = work->index;
    if (script == NULL)
    {
        return 0;
    }
    if (index >= 4)
    {
        return 0;
    }
    if (index == -1 || !(work->frame < script->entries[index].duration))
    {
        next = index;
        next++;
        if (next < script->count && work->firstAction != NULL && btlActionFindByUnit(work->firstAction->unit) != 0 &&
            work->secondAction != NULL && btlActionFindByUnit(work->secondAction->unit) != 0)
        {
            entry = &script->entries[next];
            if (!(work->flags & BTLCAMERA_B64_FLAG_SPHERE_AXIS))
            {
                btlTargetBlendVectors(&rotation, &work->firstAction->unit->pos, &work->secondAction->unit->pos);
            }
            else
            {
                btlUnitGetSphereCenterTowardTarget(work->firstAction->unit, work->secondAction->unit, &unitA);
                btlUnitGetSphereCenterTowardTarget(work->secondAction->unit, work->firstAction->unit, &unitB);
                btlTargetBlendVectors(&rotation, &unitA, &unitB);
            }
            offsetA = entry->start[0];
            offsetB = entry->start[1];
            if (work->flags & BTLCAMERA_B64_FLAG_MIRROR_LOCAL_X)
            {
                offsetA.x *= -1.0f;
                offsetB.x *= -1.0f;
            }
            switch (entry->mode)
            {
            case 1:
                unit = work->firstAction->unit;
                RtQuatTransformVectors(&rotated[0], &offsetA, 1, &rotation);
                RtQuatTransformVectors(&rotated[1], &offsetB, 1, &rotation);
                frames[0].pos.x = unit->pos.x + rotated[0].x;
                frames[0].pos.y = unit->pos.y + rotated[0].y;
                frames[0].pos.z = unit->pos.z + rotated[0].z;
                frames[1].pos.x = unit->pos.x + rotated[1].x;
                frames[1].pos.y = unit->pos.y + rotated[1].y;
                frames[1].pos.z = unit->pos.z + rotated[1].z;
                break;
            }
            offsetA = entry->target[0];
            offsetB = entry->target[1];
            if (work->flags & BTLCAMERA_B64_FLAG_MIRROR_LOCAL_X)
            {
                offsetA.x *= -1.0f;
                offsetB.x *= -1.0f;
            }
            switch (entry->targetMode)
            {
            case 1:
                unit = work->firstAction->unit;
                RtQuatTransformVectors(&rotated[0], &offsetA, 1, &rotation);
                RtQuatTransformVectors(&rotated[1], &offsetB, 1, &rotation);
                target[0].x = unit->pos.x + rotated[0].x;
                target[0].y = unit->pos.y + rotated[0].y;
                target[0].z = unit->pos.z + rotated[0].z;
                target[1].x = unit->pos.x + rotated[1].x;
                target[1].y = unit->pos.y + rotated[1].y;
                target[1].z = unit->pos.z + rotated[1].z;
                break;
            case 2:
                unit = work->secondAction->unit;
                if ((geometry = btlBossGetAnimRecordBounds(unit)) == NULL)
                {
                    btlUnitGetAnimBoundsWorldCenter(unit, &position);
                    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &rotation);
                    unitScale = unit->scale;
                    length = unit->sphereRadius * unitScale;
                    scaled.x = dir.x * length;
                    scaled.y = dir.y * length;
                    scaled.z = dir.z * length;
                    target[0].x = position.x + scaled.x;
                    target[0].y = position.y + scaled.y;
                    target[0].z = position.z + scaled.z;
                }
                else
                {
                    btlUnitModelOffsetToWorld(unit, (s16*)geometry, &position);
                    RtQuatTransformVectors(&dir, &gBtlAxisNegZ, 1, &rotation);
                    unitScale = unit->scale;
                    length = (f32)geometry->radius * unitScale;
                    scaled.x = dir.x * length;
                    scaled.y = dir.y * length;
                    scaled.z = dir.z * length;
                    target[0].x = position.x + scaled.x;
                    target[0].y = position.y + scaled.y;
                    target[0].z = position.z + scaled.z;
                }
                if (target[0].y < 100.0f)
                {
                    target[0].y = 100.0f;
                }
                else if (work->flags & BTLCAMERA_B64_FLAG_CAP_Y_250)
                {
                    if (!(target[0].y <= 250.0f))
                    {
                        target[0].y = 250.0f;
                    }
                }
                else if (work->flags & BTLCAMERA_B64_FLAG_CAP_Y_150)
                {
                    if (!(target[0].y <= 150.0f))
                    {
                        target[0].y = 150.0f;
                    }
                }
                target[1] = target[0];
                break;
            }
            btlCameraLookAtQuat(&frames[0].rot, &frames[0].pos, &target[0], &gBtlAxisY);
            if (entry->angle != 0.0f)
            {
                RwMatrixRotate(&roll, &gBtlAxisZ, entry->angle, rwCOMBINEREPLACE);
                RwV3dTransformVector(&config, &gBtlAxisY, &roll);
            }
            else
            {
                config = gBtlAxisY;
            }
            btlCameraLookAtQuat(&frames[1].rot, &frames[1].pos, &target[1], &config);
            btlMainCurveSetPoses(&camera->curve, &frames[0], &frames[1], 1);
            btlCameraSetCurveDuration(camera, (f32)entry->duration / 30.0f);
            work->index = index + 1;
            work->frame = 0;
        }
        else
        {
            work->flags &= (u16)~BTLCAMERA_B64_FLAG_RUNNING;
        }
    }
    else
    {
        work->frame = work->frame + 1;
    }
    work->elapsedFrames = work->elapsedFrames + 1;
    return 1;
}

// FUN_002B6BD0
u32 btlCameraIsEnabled(B64CameraWork* work)
{
    return (work->flags & BTLCAMERA_B64_FLAG_RUNNING) != 0;
}

/* Start a B64 camera script (hero weapon camera) for an action pair. */
// Provisional name: runev2 (bt1-attack 2734, bt1-fnight): InitWork(camera + 0xec, firstAction, secondAction, script, 3) at the start of the ATTACK_DOWN_P camera stores both actions, elapsed 0, index -1, flags 5 (script 693d10 hero, 6944b0 guardian fight); 'B64' (the numbering of the camera script tables) is still unexplained
// FUN_002b6bf0
void btlCameraB64InitWork(B64CameraWork *seq,BtlAction *owner,BtlAction *target,B64CameraScript *script,u16 mask)
{
  seq->firstAction = owner;
  seq->secondAction = target;
  seq->script = script;
  seq->elapsedFrames = 0;
  seq->index = -1;
  seq->frame = 0;
  seq->flags = seq->flags | BTLCAMERA_B64_FLAG_RUNNING;
  seq->flags = seq->flags & (u16)~BTLCAMERA_B64_FLAG_MIRROR_LOCAL_X;
  if (((mask & BTLCAMERA_B64_INIT_RANDOM_MIRROR_LOCAL_X) != 0) && !(datCalcRand(DATCALC_RAND_PERCENT) < 0x32)) {
    seq->flags = seq->flags | BTLCAMERA_B64_FLAG_MIRROR_LOCAL_X;
  }
  if ((mask & BTLCAMERA_B64_INIT_CAP_Y_150) != 0) {
    seq->flags = seq->flags | BTLCAMERA_B64_FLAG_CAP_Y_150;
  }
  if ((mask & BTLCAMERA_B64_INIT_CAP_Y_250) != 0) {
    seq->flags = seq->flags | BTLCAMERA_B64_FLAG_CAP_Y_250;
  }
  if ((mask & BTLCAMERA_B64_INIT_SPHERE_AXIS) != 0) {
    seq->flags = seq->flags | BTLCAMERA_B64_FLAG_SPHERE_AXIS;
  }
  return;
}

// Provisional name: runev2 (bt1-attack, bt1-fnight): returns script + 4 (entries[0], e.g. 693d14) on every flip of the ATTACK_DOWN_P camera in the 40 logged calls; the NULL-at-the-end case was never reached and 'B64' is unexplained
// FUN_002b6cd0
u8* btlCameraB64GetCurrentEntry(B64CameraWork* work)
{
  B64CameraScript* script;
  s16 index;

  if ((work->flags & BTLCAMERA_B64_FLAG_RUNNING) == 0) {
    return NULL;
  }
  script = work->script;
  index = work->index;
  if (script == NULL) {
    return NULL;
  }
  if ((index == -1) || (work->frame >= script->entries[index].duration)) {
    index++;
  }
  if (script->count <= index) {
    return NULL;
  }
  if (index >= 4) {
    return NULL;
  }
  return (u8*)&script->entries[index];
}

// FUN_002b6db0

void btlCameraResetWork(void* work)
{
  memset(work,0,0x14);
  return;
}

#include "Kosaka/k_assert.h"
#include "Battle/battle.h"
#include "Battle/btlCastMessage.h"
#include "Battle/btlPacketCreators.h"
#include "include_asm.h"
#include "Battle/btlAction.h"
#include "Battle/btlEffect.h"
#include "Battle/btlCallsCommon.h"
#include "Battle/btlMain.h"
#include "pcId.h"
#include "Battle/btlMain.h"
#include "Battle/btlOrder.h"
#include "Battle/btlUnit.h"
#include "Battle/btlPacket.h"
#include "Battle/btlFormation.h"
#include "Battle/btlSkillData.h"
#include "Battle/btlBoss.h"
#include "Battle/btlSound.h"
#include "Battle/btlVoice.h"
#include "Graphics/Effect/effMisc.h"
#include "Graphics/Model/mdlManager.h"
#include "Scene/mt_scene.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datBuffIds.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Main/g_data.h"
#include "temporary.h"
#include "h_pad.h"
#include "h_snd.h"
#include "Battle/btlEfficacy.h"
#include "Battle/btlSupport.h"
#include "Battle/btlAICommand.h"
#include "Battle/btlAIScript.h"
#include "Battle/btlBossElizabeth.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Battle/btlActorRecord.h"
#include "Battle/btlTarget.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "Battle/btlCamera.h"
#include "GameIds/charIds.h"
#include "GameIds/hitIds.h"
#include "GameIds/btlCommandIds.h"
#include "g_flags.h"
#include "GameIds/elementIds.h"
#include "Battle/btlMessageIds.h"
#include "GameIds/itemIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "hsndIds.h"

extern u32 btlSkillGetUnusableReasonCommand(BtlAction* action, s32 skillId, u32 unusedItemMode);



#define BTLACTION_IDMAX 0xFFFFFFF
/* Retail action scratch remains intentionally opaque until packet-result layouts are named. */
#define ACTION_U64(action, offset) (*(u64*)((u8*)(action) + (offset)))
#define BATTLE_U16(offset) (*(u16*)((u8*)gBtl + (offset)))
/* Packet constructors not yet assigned public subsystem names. */
/* u16 on purpose: retail's callers here pass the pose with lhu, unnarrowed (a u16 parameter); the definition in btlUnit.c
 * takes s16 and normalises it itself. */
u32 btlVoiceSelectAnalyzeLine(BtlUnit* unit);
/* Old-style on purpose: retail passes the survivor count to btlFormationSelectEnemyEntry, which btlFormation.c defines with no parameter (config/defuse_allowlist.txt). */
extern s16 btlFormationSelectEnemyEntry();
s16 btlUnitGetModelAnimFrameCount(BtlUnit* unit, u16 animation, f32 speed);

/* The "formation change pending" test shared by btlActionInitStateStart and btlActionInitStateRoundUpMes: both
 * inline it with the same early-exit value chain (a materialized 0/1 result). */
static inline u32 btlActionFormationChangePending(BtlAction* action)
{
    u16 survivors;

    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return 0;
    }
    if (gBtl->formSelected != -1)
    {
        survivors = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
        if ((u32)(gBtl->aliveEnemyCountAtPlacement >> 1) >= survivors && gBtl->formSelected != (s16)btlFormationSelectEnemyEntry(survivors))
        {
            return 1;
        }
    }
    return 0;
}

/* The "counter voice would end the formation" test shared by btlActionUpdateStateAttack and btlActionUpdateStateSkill:
 * retail carries an inlined copy of it in each function's counter-voice choice. */
static inline u32 btlActionCounterEndsFormation(BtlAction* action, s32 survivors, s32 counter)
{
    s16 remaining;
    u16 alive;

    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return 0;
    }
    if (gBtl->formSelected != -1)
    {
        remaining = survivors - counter;
        if (remaining <= 0)
        {
            alive = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
            if ((u32)(gBtl->aliveEnemyCountAtPlacement >> 1) >= alive && gBtl->formSelected != (s16)btlFormationSelectEnemyEntry(alive))
            {
                return 1;
            }
        }
        else if ((gBtl->aliveEnemyCountAtPlacement >> 1) >= remaining)
        {
            return 1;
        }
    }
    return 0;
}

void btlVoiceStartAnalyzeVoice(u16 result);
extern f32 gBtlMoveSpeeds[];
s16 btlActionGetPoisonDamage(BtlAction* action);
BtlPacket* btlMainCreateUnitFadeInPacket(s32 arg);


void btlActionLookAtIdleUnits(BtlAction* action);
void btlActionUpdateIdlePartyMovement(BtlAction* action);
u32 btlActionShouldMoveToTarget(BtlAction* action);
u32 btlActionUsesRangedAttack(BtlAction* action);
u32 btlActionCanRoundUp(BtlAction* action);
u32 btlActionHasKnockdownOrStumble(BtlAction* action);
void btlActionGetAttackEffectFormations(BtlAction* action, u16 id, s16* outHitForm, s16* outCriticalForm, s16* outFinishForm, s16* outCriticalFinishForm);


void btlActionInitStateNon(BtlAction* action);
void btlActionUpdateStateNon(BtlAction* action);
void btlActionInitStateStandBy(BtlAction* action);
void btlActionUpdateStateStandBy(BtlAction* action);
void btlActionInitStateStart(BtlAction* action);
void btlActionUpdateStateStart(BtlAction* action);
u32 btlActionRollEntersBadState(BtlAction* action);
void btlActionInitStateStartHome(BtlAction* action);
void btlActionUpdateStateStartHome(BtlAction* action);
void btlActionInitStateChangeFormation(BtlAction* action);
void btlActionUpdateStateChangeFormation(BtlAction* action);
void btlActionInitStateCommand(BtlAction* action);
void btlActionUpdateStateCommand(BtlAction* action);
void btlActionInitStateTarget(BtlAction* action);
void btlActionUpdateStateTarget(BtlAction* action);
void btlActionInitStateAnalyze(BtlAction* action);
void btlActionUpdateStateAnalyze(BtlAction* action);
void btlActionInitStateAI(BtlAction* action);
void btlActionUpdateStateAI(BtlAction* action);
void btlActionInitStateAuto(BtlAction* action);
void btlActionUpdateStateAuto(BtlAction* action);
void btlActionInitStateSupport(BtlAction* action);
void btlActionUpdateStateSupport(BtlAction* action);
void btlActionInitStateBad(BtlAction* action);
void btlActionUpdateStateBad(BtlAction* action);
void btlActionInitStateReady(BtlAction* action);
void btlActionUpdateStateReady(BtlAction* action);
extern void btlTargetSavePair(BtlTarget* target);
extern void btlTargetCalcActionResults(BtlAction* action);
void btlActionInitStateMoveTarget(BtlAction* action);
void btlActionUpdateStateMoveTarget(BtlAction* action);
void btlActionInitStateMoveHome(BtlAction* action);
void btlActionUpdateStateMoveHome(BtlAction* action);
void btlActionInitStateAttack(BtlAction* action);
void btlActionUpdateStateAttack(BtlAction* action);
void btlActionInitStateSkill(BtlAction* action);
void btlActionUpdateStateSkill(BtlAction* action);
void btlActionInitStateReinforce(BtlAction* action);
void btlActionUpdateStateReinforce(BtlAction* action);
void btlActionInitStateSummon(BtlAction* action);
void btlActionUpdateStateSummon(BtlAction* action);
void btlActionInitStateAssist(BtlAction* action);
void btlActionUpdateStateAssist(BtlAction* action);
void btlActionInitStateEvent(BtlAction* action);
void btlActionUpdateStateEvent(BtlAction* action);
void btlActionInitStateError(BtlAction* action);
void btlActionUpdateStateError(BtlAction* action);
void btlActionInitStateEndure(BtlAction* action);
void btlActionUpdateStateEndure(BtlAction* action);
void btlActionInitStateWait(BtlAction* action);
void btlActionUpdateStateWait(BtlAction* action);
void btlActionInitStatePersona(BtlAction* action);
void btlActionUpdateStatePersona(BtlAction* action);
void btlActionInitStateBadDamage(BtlAction* action);
void btlActionUpdateStateBadDamage(BtlAction* action);
void btlActionInitStateEscapeMes(BtlAction* action);
void btlActionUpdateStateEscapeMes(BtlAction* action);
void btlActionInitStateEscape(BtlAction* action);
void btlActionUpdateStateEscape(BtlAction* action);
void btlActionInitStateRoundUpMes(BtlAction* action);
void btlActionUpdateStateRoundUpMes(BtlAction* action);
void btlActionInitStateRoundUp(BtlAction* action);
void btlActionUpdateStateRoundUp(BtlAction* action);
void btlActionInitStatePacket(BtlAction* action);
void btlActionUpdateStatePacket(BtlAction* action);
void btlActionInitStateEnd(BtlAction* action);
void btlActionUpdateStateEnd(BtlAction* action);
void btlActionInitStateEndHome(BtlAction* action);
void btlActionUpdateStateEndHome(BtlAction* action);
void btlActionInitStateDead(BtlAction* action);
void btlActionUpdateStateDead(BtlAction* action);
void btlActionInitStateExit(BtlAction* action);
void btlActionUpdateStateExit(BtlAction* action);
void btlActionInitStateTest(BtlAction* action);
void btlActionUpdateStateTest(BtlAction* action);

void btlActionDisableUpdate(BtlAction* action);
void btlSupportBumpBadStatusTurns(BtlAction* action);
u32 btlVoiceStartActionEndEvent(BtlAction* action);
BtlAction* btlTargetSelectionFindActionByUid(BtlTargetSelection* selection);
u16 datCalcGetAttackSkillId(DatUnit* unit);
extern void btlVoiceFadeOutStream(void);

// 12 bytes
typedef struct
{
    void (*init)(BtlAction* action);   // 0x00
    void (*update)(BtlAction* action); // 0x04
    const char* name;                  // 0x08
} BtlActionStateEntry;

// 00693410
static const BtlActionStateEntry sActionStateTable[] =
{
    {btlActionInitStateNon, btlActionUpdateStateNon, "NON"},
    {btlActionInitStateStandBy, btlActionUpdateStateStandBy, "STANDBY"},
    {btlActionInitStateStart, btlActionUpdateStateStart, "START"},
    {btlActionInitStateStartHome, btlActionUpdateStateStartHome, "START HOME"},
    {btlActionInitStateChangeFormation, btlActionUpdateStateChangeFormation, "CHANGE FORMATION"},
    {btlActionInitStateCommand, btlActionUpdateStateCommand, "COMMAND"},
    {btlActionInitStateTarget, btlActionUpdateStateTarget, "TARGET"},
    {btlActionInitStateAnalyze, btlActionUpdateStateAnalyze, "ANALYZE"},
    {btlActionInitStateAI, btlActionUpdateStateAI, "AI"},
    {btlActionInitStateAuto, btlActionUpdateStateAuto, "AUTO"},
    {btlActionInitStateSupport, btlActionUpdateStateSupport, "SUPPORT"},
    {btlActionInitStateBad, btlActionUpdateStateBad, "BAD"},
    {btlActionInitStateReady, btlActionUpdateStateReady, "READY"},
    {btlActionInitStateMoveTarget, btlActionUpdateStateMoveTarget, "MOVE TARGET"},
    {btlActionInitStateMoveHome, btlActionUpdateStateMoveHome, "MOVE HOME"},
    {btlActionInitStateAttack, btlActionUpdateStateAttack, "ATTACK"},
    {btlActionInitStateSkill, btlActionUpdateStateSkill, "SKILL"},
    {btlActionInitStateReinforce, btlActionUpdateStateReinforce, "REINFORCE"},
    {btlActionInitStateSummon, btlActionUpdateStateSummon, "SUMMON"},
    {btlActionInitStateAssist, btlActionUpdateStateAssist, "ASSIST"},
    {btlActionInitStateEvent, btlActionUpdateStateEvent, "EVENT"},
    {btlActionInitStateError, btlActionUpdateStateError, "ERROR"},
    {btlActionInitStateEndure, btlActionUpdateStateEndure, "ENDURE"},
    {btlActionInitStateWait, btlActionUpdateStateWait, "WAIT"},
    {btlActionInitStatePersona, btlActionUpdateStatePersona, "PERSONA"},
    {btlActionInitStateBadDamage, btlActionUpdateStateBadDamage, "BAD DAMAGE"},
    {btlActionInitStateEscapeMes, btlActionUpdateStateEscapeMes, "ESCAPE_MES"},
    {btlActionInitStateEscape, btlActionUpdateStateEscape, "ESCAPE"},
    {btlActionInitStateRoundUpMes, btlActionUpdateStateRoundUpMes, "ROUNDUP_MES"},
    {btlActionInitStateRoundUp, btlActionUpdateStateRoundUp, "ROUNDUP"},
    {btlActionInitStatePacket, btlActionUpdateStatePacket, "PACKET"},
    {btlActionInitStateEnd, btlActionUpdateStateEnd, "END"},
    {btlActionInitStateEndHome, btlActionUpdateStateEndHome, "END HOME"},
    {btlActionInitStateDead, btlActionUpdateStateDead, "DEAD"},
    {btlActionInitStateExit, btlActionUpdateStateExit, "EXIT"},
    {btlActionInitStateTest, btlActionUpdateStateTest, "TEST"}
};

static u32 sNextId = 1; // 007cc530

/* Create a party (0) or enemy (1) unit and return its update-enabled STANDBY action. The hero becomes list head
 * with state, not currState, set to COMMAND. NULL datUnit defers character setup. Turn-order insertion can fail or
 * be undone by a boss hook. */
// FUN_00289650
BtlAction* btlActionCreateWithUnit(u16 kind, u16 charId, DatUnit* datUnit)
{
  BtlAction* action;
  BtlUnit* unit;

  action = NULL;
  switch (kind) {
  case 0:
    unit = btlUnitCreate(UNIT_GENUS_PC);
    action = btlActionCreate();
    btlActionSetUnit(action, unit);
    btlOrderAddAction(action);
    btlActionEnableUpdate(action);
    btlActionSetState(action, BTLACTION_STATE_STANDBY);
    if (charId == 1) {
      action->state = 5;
      gBtl->actionList.head = action;
    }
    {
      u16 pid;
      pid = datPersonaGetByPcId(charId)->id;
      btlUnitInitPersona(unit, pid);
    }
    action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
    break;
  case 1:
    unit = btlUnitCreate(UNIT_GENUS_EC);
    action = btlActionCreate();
    btlActionSetUnit(action, unit);
    btlOrderAddAction(action);
    btlActionEnableUpdate(action);
    btlActionSetState(action, BTLACTION_STATE_STANDBY);
    break;
  }

  if (datUnit != NULL) {
    unit->datUnit = datUnit;
    btlUnitInitFromCharId(unit, charId);
    if (datCalcIsDead(datUnit, 0) != 0) {
      unit->flags3 |= BTLUNIT_FLAG3_DEAD;
    }
  }
  action->unit->flags3 |= BTLUNIT_FLAG3_IN_BATTLE;
  action->activeFlags |= BTLACTION_ACTIVE_IN_BATTLE;
  switch (kind) {
  case 0:
    unit->flags3 |= BTLUNIT_FLAG3_DEAD_POSE;
    unit->flags3 |= BTLUNIT_FLAG3_UNK40;
    unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
    unit->flags3 |= BTLUNIT_FLAG3_USE_REVIVE_ANIM_19;
    break;
  case 1:
    break;
  }
  btlBossOnActionCreate(action);
  return action;
}

// FUN_00289860
u32 btlActionIdleWeaponAnim(BtlAction* action)
{
    BtlPacket* animPacket;

    if (action->idleWeaponAnimTimer < 0)
    {
        action->idleWeaponAnimTimer = (effMiscRand(NULL) % 240) + 120; // [120;359]
    }

    if (action->idleWeaponAnimTimer == 0)
    {
        if (!btlUnitMatchesIdleAnimId(action->unit))
        {
            return false;
        }
        if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DOWN))
        {
            return false;
        }
        if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_STATUS_MASK))
        {
            return false;
        }
        if (datCalcIsLowHp(action->unit->datUnit) || datCalcIsDead(action->unit->datUnit, 0))
        {
            return false;
        }

        if (btlUnitGetAnimFrame(action->unit) < 4)
        {
            animPacket = btlUnitCreateAnimPacket(action->unit,
                                                 BTLUNIT_ANIM_IDLEWEAPON,
                                                 4,
                                                 1.0f,
                                                 BTLUNIT_ANIM_MODE_ONCE);
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);

            action->idleWeaponAnimTimer = -1;
        }

        return true;
    }
    else
    {
        action->idleWeaponAnimTimer--;
    }

    return false;
}

/* Make the idle units of the other actions turn to face their look-at target when a command or target selection starts. */
// FUN_002899e0
void btlActionLookAtIdleUnits(BtlAction* action)
{
    BtlAction* current;
    BtlUnit* unit;
    RwV3d target;

    for (current = gBtl->actionList.tail; current != NULL; current = current->prev)
    {
        if ((current->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
        {
            continue;
        }

        unit = current->unit;
        if ((unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) == 0 ||
            btlUnitMatchesIdleAnimId(unit) == 0 ||
            btlUnitIsMoving(unit) != 0 ||
            datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) != 0 ||
            datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_STATUS_MASK) != 0 ||
            datCalcIsLowHp(unit->datUnit) != 0 ||
            datCalcIsDead(unit->datUnit, 0) != 0)
        {
            continue;
        }

        switch (current->currState)
        {
            case BTLACTION_STATE_STANDBY:
            case BTLACTION_STATE_COMMAND:
            case BTLACTION_STATE_TARGET:
                break;
            default:
                continue;
        }
        if (action == current)
        {
            continue;
        }

        btlUnitGetHomeAndFocus(unit, NULL, NULL, &target);
        btlPacketRegister(btlUnitCreateLookAtPacket(unit, &target, 0), BTLPACKET_TYPE_1);
    }
}

extern f32 sBtlIdleMoveSpeedYukari;
extern f32 sBtlIdleMoveSpeedJunpei;

/* Per flip while a command/target menu is open: idle party members shuffle around the target on a random timer. */
// FUN_00289B50
void btlActionUpdateIdlePartyMovement(BtlAction* action)
{
    BtlPacket* movePacket;
    BtlAction* current;
    BtlUnit* unit;
    BtlPacket* rotatePacket;
    RwV3d destination;
    RwV3d home;
    RwV3d target;
    RwV3d direction;
    RwMatrix rotation;
    f32 distance;
    f32 angle;
    f32 speed;

    for (current = gBtl->actionList.tail; current != NULL; current = current->prev)
    {
        if ((current->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
        {
            continue;
        }

        unit = current->unit;
        if (unit->genus != UNIT_GENUS_PC)
        {
            btlBossUpdateIdleWeaponAnim(current);
            continue;
        }

        if ((unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) == 0 ||
            btlUnitMatchesIdleAnimId(unit) == 0 ||
            btlUnitIsMoving(unit) != 0 ||
            datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) != 0 ||
            datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_STATUS_MASK) != 0 ||
            datCalcIsLowHp(unit->datUnit) != 0 ||
            datCalcIsDead(unit->datUnit, 0) != 0)
        {
            continue;
        }
        switch (current->currState)
        {
        case BTLACTION_STATE_STANDBY:
        case BTLACTION_STATE_COMMAND:
        case BTLACTION_STATE_TARGET:
            if (btlActionIdleWeaponAnim(current) != 0 ||
                (gBtl->flags & BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED) == 0)
            {
                continue;
            }
            break;
        default:
            continue;
        }
        if (current->idleMoveDelay > 0)
        {
            current->idleMoveDelay--;
            continue;
        }

        if (action == current || unit->charId == PC_MITSURU)
        {
            continue;
        }
        btlUnitGetHomeAndFocus(unit, &home, NULL, &target);
        direction.x = home.x - target.x;
        direction.y = home.y - target.y;
        direction.z = home.z - target.z;
        distance = RwV3dNormalize(&direction, &direction);

        if ((++current->idleTurnCount & 1) != 0)
        {
            angle = effMiscRandFloat(NULL) * 10.0f + 5.0f;
        }
        else
        {
            angle = -(effMiscRandFloat(NULL) * 10.0f + 5.0f);
        }
        RwMatrixRotate(&rotation, &gBtlAxisY, angle, rwCOMBINEREPLACE);
        RwV3dTransformVector(&direction, &direction, &rotation);

        direction.x *= distance;
        direction.y *= distance;
        direction.z *= distance;
        destination.x = target.x + direction.x;
        destination.y = target.y + direction.y;
        destination.z = target.z + direction.z;

        switch (unit->charId)
        {
        case PC_JUNPEI:
            speed = sBtlIdleMoveSpeedJunpei;
            break;
        case PC_AKIHIKO:
            speed = 0.4f;
            break;
        case PC_YUKARI:
            speed = sBtlIdleMoveSpeedYukari;
            break;
        default:
            speed = 0.4f;
            break;
        }

        movePacket = btlUnitCreateMovePacket(unit, &destination, speed, MOVE_PACKET_DIRECT);
        movePacket->actionUID = current->uid;
        btlPacketRegister(movePacket, BTLPACKET_TYPE_1);

        rotatePacket = btlUnitCreateRotatePacket(unit, &target, 0);
        rotatePacket->waitType = 4;
        rotatePacket->parentUID = movePacket->uid;
        rotatePacket->actionUID = current->uid;
        btlPacketRegister(rotatePacket, BTLPACKET_TYPE_1);

        current->idleMoveDelay = datCalcRand(0xb4) + 0x3c;
    }
}

/* Does the action need the user to walk up to its target (melee) rather than act from where it stands. */
// FUN_00289f40
u32 btlActionShouldMoveToTarget(BtlAction* action)
{
    u16 specificId;
    u16 unitId;
    u16 validationResult;
    u8 allowed;

    specificId = action->target.specificId;
    validationResult = btlTargetSelectionCollectForSkill(action, NULL, specificId, 0);
    unitId = action->unit->datUnit->id;
    if (validationResult == 0)
    {
        allowed = gBtlSkillTable[(u32)specificId].flags;
        if ((allowed & 2) != 0)
        {
            switch (action->unit->genus)
            {
            case UNIT_GENUS_EC:
                if (gBtlEnemyActorRecordTable[unitId].anim[2].first == 1)
                {
                    return false;
                }
                break;
            default:
                break;
            }
            return true;
        }

        if (btlSkillIsPhysical(specificId) != 0)
        {
            if ((gBtlCommandRecords[specificId].flags & BTL_COMMAND_FLAG_PAIRED_PLACEMENT_2) == 0)
            {
                return false;
            }
            switch (action->unit->genus)
            {
            case UNIT_GENUS_PC:
            default:
                break;
            case UNIT_GENUS_EC:
                if (gBtlEnemyActorRecordTable[unitId].anim[3].first == 1)
                {
                    return false;
                }
                break;
            }
            return true;
        }
    }

    return false;
}

/* Is this action's attack a ranged one (bow/gun/ranged enemy animation): long attack camera. */
// FUN_0028a0f0
u32 btlActionUsesRangedAttack(BtlAction* action)
{
    u16 unitId = action->unit->datUnit->id;
    u8 genus = action->unit->genus;
    u8 weaponType;

    switch (genus)
    {
    case UNIT_GENUS_PC:
        if (unitId == 2 || unitId == 3 || btlTargetIsAnswerLeader(action->unit) != 0)
        {
            return 1;
        }
        weaponType = (u8)datCalcGetHeldWeaponType(action->unit->datUnit);
        if (unitId == 1 && (weaponType == WEAPON_TYPE_BOW || weaponType == WEAPON_TYPE_GUN))
        {
            return 1;
        }
        break;
    case UNIT_GENUS_EC:
        if (gBtlEnemyActorRecordTable[unitId].anim[2].first == 1)
        {
            return 1;
        }
        break;
    }
    return 0;
}

/* Reject a dead enemy actor or a dead or status-blocked leader before resetting roundUpCount. Fill roundUpActions
 * with other living in-battle allies; mask 0x100261 bars both leader and allies. Require one or more allies and
 * living in-battle enemies, all such enemies down. Failure may leave a partial list. */
// FUN_0028a200
u32 btlActionCanRoundUp(BtlAction* action)
{
    BtlAction* root = gBtl->actionList.head;
    BtlAction* current;
    BtlUnit* unit;
    u16 enemyCount;

    if (datCalcIsDead(root->unit->datUnit, 0) != 0 ||
        datCalcChkBadStatus(root->unit->datUnit,
                            (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK |
                             UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_DOWN)) != 0)
    {
        return false;
    }
    if (action->unit->genus == UNIT_GENUS_EC &&
        datCalcIsDead(action->unit->datUnit, 0) != 0)
    {
        return false;
    }

    gBtl->roundUpCount = 0;
    enemyCount = 0;
    for (current = gBtl->actionList.tail; current != NULL; current = current->prev)
    {
        if ((current->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
        {
            continue;
        }

        unit = current->unit;
        if ((unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) == 0 ||
            datCalcIsDead(unit->datUnit, 0) != 0)
        {
            continue;
        }

        if (unit->genus == UNIT_GENUS_EC)
        {
            if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) == 0)
            {
                return false;
            }
            enemyCount++;
        }
        else if (datCalcChkBadStatus(unit->datUnit,
                                     (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK |
                                      UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_DOWN)) == 0 && root != current)
        {
            BtlAction** slot = &gBtl->roundUpActions[gBtl->roundUpCount];
            *slot = current;
            gBtl->roundUpCount++;
        }
    }

    if (enemyCount == 0)
    {
        return false;
    }
    return gBtl->roundUpCount >= 1;
}

/* W306: opt_loop_invariants on is required for btlActionHasKnockdownOrStumble (with nd66, without nd66 -> nd0); measured against the fresh W306 baseline. */
#pragma opt_loop_invariants on
/* Did the action knock a target down (party) or make the attacker stumble after a miss (enemy): sets action flag 8, which leads to the
 * all-out attack check. */
// FUN_0028a3e0
u32 btlActionHasKnockdownOrStumble(BtlAction* action)
{
    switch (action->unit->genus)
    {
    case UNIT_GENUS_PC:
    {
        BtlAction* target;
        s32 targetedCount;
        u16 i;
        u16 j;
        s32 count;

        for (i = 0, targetedCount = action->target.targetedCount; i < targetedCount; i++)
        {
            target = action->target.targetedActions[i];
            count = target->resolution.resultCount;
            for (j = 0; j < count; j++)
            {
                if (target->results[j].statusFlags & UNIT_BADSTATUS_DOWN)
                {
                    return true;
                }
            }
        }
        break;
    }
    case UNIT_GENUS_EC:
    {
        BtlAction* target;
        u16 i;
        u16 j;
        s32 count;
        s32 targetedCount;

        i = 0;
        targetedCount = action->target.targetedCount;
        for (; i < targetedCount; i++)
        {
            target = action->target.targetedActions[i];
            count = target->resolution.resultCount;
            for (j = 0; j < count; j++)
            {
                if (target->results[j].flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES)
                {
                    return true;
                }
            }
        }
        break;
    }
    default:
        break;
    }

    return false;
}
#pragma opt_loop_invariants reset

/* Pick the effect formations of an attack's hit, critical hit, finishing blow and critical finishing blow. */
// FUN_0028a540
void btlActionGetAttackEffectFormations(BtlAction* action, u16 id, s16* outHitForm, s16* outCriticalForm, s16* outFinishForm, s16* outCriticalFinishForm)
{
    s16 type;
    u8 variant;
    BtlUnit* unit;

    *outHitForm = 0;
    *outCriticalForm = 1;
    *outFinishForm = 7;
    *outCriticalFinishForm = 9;

    if ((gBtlSkillTable[id].flags & BTL_SKILL_FLAG_WEAPON) == 0)
    {
        return;
    }

    unit = action->unit;
    if (unit->genus == UNIT_GENUS_PC &&
        (unit->datUnit->id == PC_AIGIS || btlTargetIsAnswerLeader(unit) != 0))
    {
        variant = datCalcGetWeaponAttackVariant(unit->datUnit);
        switch (variant)
        {
        case 2:
            *outHitForm = 0xf;
            *outCriticalForm = 0x12;
            *outFinishForm = 0x15;
            *outCriticalFinishForm = 0x18;
            break;
        case 3:
            *outHitForm = 0x10;
            *outCriticalForm = 0x13;
            *outFinishForm = 0x16;
            *outCriticalFinishForm = 0x19;
            break;
        case 1:
        default:
            *outHitForm = 0xe;
            *outCriticalForm = 0x11;
            *outFinishForm = 0x14;
            *outCriticalFinishForm = 0x17;
            break;
        }
        return;
    }

    type = datCalcGetSkillAttribute(unit->datUnit, id);
    switch (type)
    {
    case ELEMENT_SLASH:
    case ELEMENT_FIRE:
        *outHitForm = 2;
        *outCriticalForm = 3;
        *outFinishForm = 6;
        *outCriticalFinishForm = 8;
        break;
    case ELEMENT_PIERCE:
    case ELEMENT_WIND:
        *outHitForm = 4;
        *outCriticalForm = 5;
        *outFinishForm = 7;
        *outCriticalFinishForm = 9;
        break;
    case ELEMENT_STRIKE:
    case ELEMENT_ICE:
    case ELEMENT_ELEC:
    default:
        *outHitForm = 0;
        *outCriticalForm = 1;
        *outFinishForm = 7;
        *outCriticalFinishForm = 9;
        break;
    }
}

/* Queue the resets that earlier code asked for (pendingResetFlags) and clear the request. */
// FUN_0028a780
void btlActionFlushPendingResets(BtlAction* action)
{
    BtlAction* current;
    BtlPacket* packet;

    if ((gBtl->flags & BTL_FLAG_RESET_PENDING) == 0)
    {
        return;
    }
    if (gBtl->pendingResetFlags & BTL_RESET_LOOKAT_OFF)
    {
        packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    if (gBtl->pendingResetFlags & BTL_RESET_FORMATION)
    {
        packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
    }
    if (gBtl->pendingResetFlags & BTL_RESET_UNIT_IDLE)
    {
        for (current = gBtl->actionList.tail; current != NULL; current = current->prev)
        {
            if ((current->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) && datCalcIsDead(current->unit->datUnit, 0) == 0)
            {
                packet = btlUnitCreateReturnToIdleAnimPacket(current->unit, 0);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
        }
    }
    if (gBtl->pendingResetFlags & BTL_RESET_UNIT_FADE_IN)
    {
        packet = btlMainCreateUnitFadeInPacket(0);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    if (gBtl->pendingResetFlags & BTL_RESET_CROSSFADE)
    {
        packet = btlEffectCreateCrossfadePacket(BTL_CROSSFADE_SLOT);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    if (gBtl->pendingResetFlags & BTL_RESET_CAMERA)
    {
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_RESET);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
    }
    gBtl->pendingResetFlags = 0;
    gBtl->flags &= ~BTL_FLAG_RESET_PENDING;
}

// FUN_0028a990
void btlActionInitStateNon(BtlAction* action)
{
    // nothing
}
// FUN_0028a9a0
void btlActionUpdateStateNon(BtlAction* action)
{
    // nothing
}

// FUN_0028a9b0
void btlActionInitStateStandBy(BtlAction* action)
{
    // nothing
}
// FUN_0028a9c0
void btlActionUpdateStateStandBy(BtlAction* action)
{
    BtlUnit* unit;

    unit = action->unit;

    if (unit->flags3 & BTLUNIT_FLAG3_ENDURE)
    {
        btlActionSetState(action, BTLACTION_STATE_ENDURE);
        return;
    }

    if (unit->flags3 & BTLUNIT_FLAG3_DEAD)
    {
        btlActionSetState(action, BTLACTION_STATE_DEAD);
    }
}

/* W373 pragma sweep nd/obj: base 1392/2044; singles LI=1392/2044 CS=1377/2060 LT=1339/1984 PR=1392/2044 SR=1392/2044 DA=1392/2044. */
/* Pair nd/obj: LI+CS=1377/2060 LI+LT=1339/1984 LI+PR=1392/2044 LI+SR=1392/2044 LI+DA=1392/2044 CS+LT=1334/2000 CS+PR=1377/2060 CS+SR=1377/2060 CS+DA=1377/2060 LT+PR=1339/1984 LT+SR=1339/1984 LT+DA=1339/1984 PR+SR=1392/2044 PR+DA=1392/2044 SR+DA=1392/2044; retain CS+LT. */
extern s32 btlVoiceStartActionStartEvent(BtlAction* action);
extern s32 btlTargetCanToggleRush(void);
/* Init of the START state of an action: ends the action when flagged (0x8000), hands over to the EVENT state when a
 * script event is pending or to CHANGEFORMA when a formation change is queued; otherwise plays the extra-action voice,
 * applies passive skills, builds the skill-name message, the effect formation and colour/tint packets of the command,
 * and sets the camera. */
// FUN_0028aa20
void btlActionInitStateStart(BtlAction* action)
{
    s32 delay;
    BtlPacket* movePacket;
    BtlTargetResult argBlock;
    s32 seId;
    BtlPacket* soundPacket;
    u32 seValue;
    u32 seCount;
    char buffer[0x80];
    BtlPacket* statePacket;
    BtlPacket* childPacket;
    BtlPacket* animPacket;
    BtlPacket* packet;
    BtlPacket* formPacket;
    s32 castMessage;
    BtlUnit* unit;
    s32 ready;
    s32 animTime;
    struct BtlFormationState* formation;
    BtlUnit* animUnit;

    if (action->flags & BTLACTION_FLAG_SKIP_TURN)
    {
        btlActionSetState(action, BTLACTION_STATE_END);
        return;
    }
    btlTargetClearResolutionMessageId(&action->resolution);
    if (btlVoiceStartActionStartEvent(action) != 0)
    {
        action->evtFunc = btlVoicePollBossEventAtActionStart;
        action->stateAfterEvt = BTLACTION_STATE_START;
        btlActionSetState(action, BTLACTION_STATE_EVENT);
        return;
    }
    if (btlActionFormationChangePending(action) && datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DOWN | UNIT_BADSTATUS_DEAD) == 0)
    {
        btlActionSetStateWithDelay(action, BTLACTION_STATE_CHANGEFORMA, 1);
        return;
    }
    ready = 1;
    if (gBtl->flags & BTL_FLAG_80000)
    {
        ready = 0;
    }
    if (bpRootIsAnyTutorialPending() == 0 && btlTargetCanToggleRush() == 1)
    {
        gBtl->flags |= BTL_FLAG_RUSH_TOGGLE_ENABLED;
    }
    else
    {
        gBtl->flags &= ~0x4000;
        btlTargetStopRush();
    }
    if (action->oneMoreCount > 0)
    {
        if (!(gBtl->scriptFlags & BTL_SCRIPT_FLAG_NO_ONE_MORE_POPUP))
        {
            bpRootStartTurnPopup(action->unit->genus != UNIT_GENUS_PC);
            btlPacketRegister(btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ONE_MORE, 0, 0, 0), BTLPACKET_TYPE_1);
        }
    }
    else
    {
        action->flags |= BTLACTION_FLAG_PERSONA_COMMAND_ENABLED;
        action->activeFlags &= ~0x40;
    }
    if (action->oneMoreCount == 0 && action->rageActionsLeft == 0)
    {
        action->pendingRecoveryPassiveFlags = datCalcGetRecoveryPassiveFlags(action->unit->datUnit);
    }
    else
    {
        action->pendingRecoveryPassiveFlags = 0;
    }
    if (action->pendingRecoveryPassiveFlags != 0)
    {
        ready = 0;
    }
    unit = action->unit;
    if (unit->genus == UNIT_GENUS_PC)
    {
        if (unit->datUnit->aiTactic == AI_TACTIC_ORGIA_MODE && datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_ORGIA | UNIT_BADSTATUS_OVERHEAT) == 0)
        {
            btlActionFlushPendingResets(action);
            formation = btlFormationAllocState(0);
            btlEffectFormatSkillBedPath(SKILL_ORGIA_MODE, buffer);
            formPacket = btlFormationCreateNamedPacket(formation, buffer, 0);
            formPacket->actionUID = action->uid;
            btlPacketRegister(formPacket, BTLPACKET_TYPE_1);
            soundPacket = btlSoundCreateSkillSEPacket(SKILL_ORGIA_MODE, 0);
            soundPacket->waitType = 4;
            soundPacket->parentUID = formPacket->uid;
            soundPacket->actionUID = action->uid;
            btlPacketRegister(soundPacket, BTLPACKET_TYPE_1);
            btlMainGetCommandFieldColors(0x156, &seValue, &seCount);
            packet = btlMainCreateColorLerpPacket(seValue, seCount, 0x10);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            seId = btlMainGetCommandLightColor(0x156);
            btlMainGetCommandCharColors(0x156, &seValue, &seCount);
            packet = btlMainCreateColorWorkPacket(seId, seValue, seCount, 0x10, 0);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(0x156), 0x10);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            animUnit = action->unit;
            if (animUnit->genus == UNIT_GENUS_PC)
            {
                castMessage = 0x88;
            }
            else
            {
                castMessage = 0x89;
            }
            packet = btlPacketCreateCastMessage(animUnit, castMessage);
            packet->preUpdateDelay += 0x12;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            animTime = btlUnitGetModelAnimFrameCount(action->unit, BTLUNIT_ANIM_CAST_START, 1.0f);
            packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_START_CAST, 0, 0, 0);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            animPacket = btlUnitCreateAnimPacket(action->unit, BTLUNIT_ANIM_CAST_START, 6, 1.0f, BTLUNIT_ANIM_MODE_ONCE_THEN_13);
            animPacket->postUpdateDelay = animTime + 6;
            animPacket->actionUID = action->uid;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            animUnit = action->unit;
            movePacket = btlFormationCreatePacket(formation, animUnit, animUnit, 1, 0);
            movePacket->waitType = 4;
            movePacket->parentUID = soundPacket->uid;
            movePacket->preUpdateWait.type = 4;
            movePacket->preUpdateWait.value = animPacket->uid;
            movePacket->actionUID = action->uid;
            btlPacketRegister(movePacket, BTLPACKET_TYPE_3D);
            childPacket = btlSoundCreateDynamicCuePacket(1);
            childPacket->waitType = 5;
            childPacket->parentUID = movePacket->uid;
            btlPacketRegister(childPacket, BTLPACKET_TYPE_1);
            btlTargetResultReset(&argBlock);
            argBlock.statusFlags = 0x100;
            childPacket = btlTargetCreateResultPacket(action, action, &argBlock, 1, 1);
            childPacket->waitType = 5;
            childPacket->parentUID = movePacket->uid;
            childPacket->actionUID = action->uid;
            btlPacketRegister(childPacket, BTLPACKET_TYPE_1);
            statePacket = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OVERLIMIT);
            delay = animTime + 6;
            statePacket->preUpdateDelay = delay - (delay >> 2);
            statePacket->actionUID = action->uid;
            btlPacketRegister(statePacket, BTLPACKET_TYPE_0);
            childPacket = btlUnitCreateReturnToIdleAnimPacket(action->unit, 6);
            childPacket->waitType = 4;
            childPacket->parentUID = movePacket->uid;
            childPacket->postUpdateDelay = 0x18;
            childPacket->actionUID = action->uid;
            btlPacketRegister(childPacket, BTLPACKET_TYPE_0);
            childPacket = btlMainCreateFieldLightBlendPacket(0x10);
            childPacket->waitType = 4;
            childPacket->parentUID = movePacket->uid;
            childPacket->actionUID = action->uid;
            btlPacketRegister(childPacket, BTLPACKET_TYPE_1);
            childPacket = btlMainCreateFadePacket(0x10, 0);
            childPacket->waitType = 4;
            childPacket->parentUID = movePacket->uid;
            childPacket->actionUID = action->uid;
            btlPacketRegister(childPacket, BTLPACKET_TYPE_1);
            childPacket = btlMainCreateColorFadePacket(0x10);
            childPacket->waitType = 4;
            childPacket->parentUID = movePacket->uid;
            childPacket->actionUID = action->uid;
            btlPacketRegister(childPacket, BTLPACKET_TYPE_1);
            btlFormationReleaseState(formation);
            gBtl->flags |= BTL_FLAG_RESET_PENDING;
            gBtl->pendingResetFlags |= BTL_RESET_CAMERA;
            ready = 0;
        }
    }
    if (ready != 0)
    {
        if ((s8)datCalcFindExpiredBuff(action->unit->datUnit) >= 0)
        {
            btlActionSetState(action, BTLACTION_STATE_SUPPORT);
            return;
        }
        if (btlActionRollEntersBadState(action) != 0)
        {
            btlActionSetState(action, BTLACTION_STATE_BAD);
            return;
        }
        btlActionSetState(action, action->state);
    }
}
// FUN_0028b230
void btlActionUpdateStateStart(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* chain;
    BtlPacket* result;
    BtlTargetResult work;
    u16 maxHp;
    u32 passiveSkills;
    u16 messageId;
    u16 formationIndex;
    s16 voice;

    if (gBtl->flags & BTL_FLAG_80000)
        return;
    if (btlPacketCountById(BTLTARGET_PACKET_RESULT))
        return;
    if (btlPacketCountById(BTLMESSAGE_PACKET_SKILLNAME))
        return;
    if (btlPacketCountById(BTLMESSAGE_PACKET_CAST))
        return;
    if (btlPacketCountById(BTLEFFECT_PACKET_FORMATION))
        return;
    if (btlPacketCountById(BTLUNIT_PACKET_RETURNTOIDLEANIM))
        return;
    if (action->pendingRecoveryPassiveFlags != 0)
    {
        btlActionFlushPendingResets(action);
        btlTargetResultReset(&work);
        messageId = 0;
        formationIndex = 0;
        maxHp = datCalcGetMaxHp(action->unit->datUnit);
        /* Retail queries max SP here but only uses max HP (0028b314). */
        datCalcGetMaxSp(action->unit->datUnit);
        voice = -1;
        passiveSkills = action->pendingRecoveryPassiveFlags;
        if (passiveSkills & PASSIVESKILL_FLAG_REGENERATE1)
        {
            messageId = 0x223;
            voice = 0xb;
            formationIndex = 0x2f;
            work.hpDelta = maxHp * 100 / 5000;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_REGENERATE1;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_REGENERATE2)
        {
            messageId = 0x224;
            voice = 0xb;
            formationIndex = 0x2f;
            work.hpDelta = maxHp * 100 / 0x9c4;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_REGENERATE2;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_REGENERATE3)
        {
            messageId = 0x225;
            voice = 0xb;
            formationIndex = 0x2f;
            work.hpDelta = maxHp * 100 / 0x682;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_REGENERATE3;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_INVIGORATE1)
        {
            messageId = 0x226;
            voice = 0xb;
            formationIndex = 0x30;
            work.spDelta = 3;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_INVIGORATE1;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_INVIGORATE2)
        {
            messageId = 0x227;
            voice = 0xb;
            formationIndex = 0x30;
            work.spDelta = 5;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_INVIGORATE2;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_INVIGORATE3)
        {
            messageId = 0x228;
            voice = 0xb;
            formationIndex = 0x30;
            work.spDelta = 7;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_INVIGORATE3;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_SPRINGOFLIFE1)
        {
            messageId = 0x25f;
            voice = 10;
            formationIndex = 0x39;
            work.hpDelta = maxHp * 100 / 0x4e2;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_SPRINGOFLIFE1;
        }
        else if (passiveSkills & PASSIVESKILL_FLAG_SPRINGOFLIFE2)
        {
            messageId = 0x260;
            voice = 10;
            formationIndex = 0x39;
            work.hpDelta = maxHp * 100 / 0x4e2;
            action->pendingRecoveryPassiveFlags = passiveSkills & ~PASSIVESKILL_FLAG_SPRINGOFLIFE2;
        }
        if (work.hpDelta != 0 || work.spDelta != 0)
        {
            packet = btlEffectCreateSkillNameMessagePacket(action->unit, messageId);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            packet = btlPacketCreateHpRatio(action->unit);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            chain = btlFormationCreatePacket(gBtl->effectFormations[formationIndex],
                                 action->unit, action->unit, 1, 0);
            chain->preUpdateDelay = 3;
            chain->actionUID = action->uid;
            btlPacketRegister(chain, BTLPACKET_TYPE_3D);
            if (voice != -1)
            {
                packet = btlSoundCreateChannelCuePacket(0xc, 2, (u16)voice);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            result = btlTargetCreateResultPacket(action, action, &work, 1, 1);
            result->waitType = 0xb;
            result->parentUID = chain->uid;
            result->actionUID = action->uid;
            btlPacketRegister(result, BTLPACKET_TYPE_1);
            packet = btlFormationCreate050aPacket(action->unit, action->unit, -1, 0, 0, 0, 1, &work);
            packet->waitType = 4;
            packet->parentUID = result->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            if (work.hpDelta != 0)
            {
                packet = btlPacketCreateUnitCounter(action->unit, 0, 0);
                packet->waitType = 4;
                packet->parentUID = result->uid;
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            return;
        }
    }
    if ((s8)datCalcFindExpiredBuff(action->unit->datUnit) >= 0)
    {
        btlActionSetState(action, BTLACTION_STATE_SUPPORT);
    }
    else if (btlActionRollEntersBadState(action))
    {
        btlActionSetState(action, BTLACTION_STATE_BAD);
    }
    else
    {
        btlActionSetState(action, BTLACTION_STATE_STARTHOME);
    }
}

/* Init of the STARTHOME state: when the unit stands more than 75 units from its home cell it walks back there (move
 * packet at a speed taken from the enemy actor record), otherwise it continues straight to the pending state. */
// FUN_0028b800
void btlActionInitStateStartHome(BtlAction* action)
{
    BtlPacket* packet;
    BtlUnit* unit = action->unit;
    RwV3d homePos;
    u16 allowMove;
    u16 speedIndex;
    const BtlEnemyActorRecord* enemyRecords;
    u16 unitId;
    u8 genus;
    BtlUnit* moveUnit;

    if ((gBtl->flags & BTL_FLAG_AUTO_BATTLE) && (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) && unit->genus == UNIT_GENUS_PC)
    {
        action->state = BTLACTION_STATE_AUTO;
    }
    if (btlOrderActionSkipsStartHome(action) != 0)
    {
        btlActionSetState(action, action->state);
        return;
    }
    btlUnitGetHomeAndFocus(unit, &homePos, NULL, NULL);
    if (btlTargetGetHorizontalDistance(&unit->pos, &homePos) > 75.0f)
    {
        speedIndex = 2;
        allowMove = !(gBtlSkillTable[(u32)action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON);
        moveUnit = action->unit;
        unitId = moveUnit->datUnit->id;
        genus = moveUnit->genus;
        switch (genus)
        {
        case UNIT_GENUS_PC:
            break;
        case UNIT_GENUS_EC:
            enemyRecords = gBtlEnemyActorRecordTable;
            speedIndex = enemyRecords[unitId].anim[2 + allowMove].second;
            break;
        default:
            break;
        }
        packet = btlUnitCreateMovePacket(moveUnit, &homePos, gBtlMoveSpeeds[speedIndex], 0);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    else
    {
        btlActionSetState(action, action->state);
    }

}
// FUN_0028b9c0
void btlActionUpdateStateStartHome(BtlAction* action)
{
    RwV3d rot;
    BtlPacket* rotPacket;

    if (!btlUnitIsMoving(action->unit))
    {
        btlUnitGetHomeAndFocus(action->unit, NULL, NULL, &rot);

        rotPacket = btlUnitCreateRotatePacket(action->unit, &rot, 0);
        rotPacket->actionUID = action->uid;
        btlPacketRegister(rotPacket, BTLPACKET_TYPE_1);

        btlActionSetState(action, action->state);
    }
}

/* Init of the CHANGEFORMA state: resets the formation, plays the formation-change voice (not on an extra action), moves
 * each usable party member and the enemies' formation to the new places and points the camera at them. */
// FUN_0028ba50
void btlActionInitStateChangeFormation(BtlAction* action)
{
    BtlPacket* formPacket1;
    BtlPacket* voicePacket;
    BtlUnit* currUnit;
    u32 hasBadStatus;
    BtlPacket* unitMovePacket;
    BtlPacket* formPacket2;
    BtlPacket* unitPacket1;
    BtlPacket* rotateTowardUnitPacket;
    BtlPacket* cameraStatePacket;

    btlActionFlushPendingResets(action);

    formPacket1 = btlFormationCreateReformPacket(1);
    formPacket1->actionUID = action->uid;
    btlPacketRegister(formPacket1, BTLPACKET_TYPE_0);

    if (!action->oneMoreCount)
    {
        voicePacket = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_CHANGE_FORMATION, 0, 0, 0);
        btlPacketRegister(voicePacket, BTLPACKET_TYPE_1);
    }

    currUnit = gBtl->unitLists[UNIT_GENUS_PC].head;
    while (currUnit != NULL)
    {
        hasBadStatus = datCalcChkBadStatus(currUnit->datUnit, (UNIT_BADSTATUS_DOWN     |
                                                               UNIT_BADSTATUS_DEAD     |
                                                               UNIT_BADSTATUS_OVERHEAT |
                                                               UNIT_BADSTATUS_SHOCK    |
                                                               UNIT_BADSTATUS_FREEZE   |
                                                               UNIT_BADSTATUS_RAGE     |
                                                               UNIT_BADSTATUS_CHARM));

        if (!hasBadStatus && !datCalcIsDead(currUnit->datUnit, 0))
        {
            unitMovePacket = btlUnitCreateMovePacket(currUnit, NULL, gFloat0p7, MOVE_PACKET_DIRECT | MOVE_PACKET_USE_ANCHOR);
            unitMovePacket->waitType = 4;
            unitMovePacket->parentUID = formPacket1->uid;
            unitMovePacket->actionUID = action->uid;
            btlPacketRegister(unitMovePacket, BTLPACKET_TYPE_1);
        }

        currUnit = currUnit->next;
    }

    formPacket2 = btlFormationCreateResetPacket(UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_POSITION);
    formPacket2->waitType = 4;
    formPacket2->parentUID = formPacket1->uid;
    formPacket2->actionUID = action->uid;
    btlPacketRegister(formPacket2, BTLPACKET_TYPE_0);
    
    currUnit = gBtl->unitLists[UNIT_GENUS_EC].head;
    while (currUnit != NULL)
    {
        if (datCalcIsDead(currUnit->datUnit, 0))
        {
            unitPacket1 = btlUnitCreateClearEffectFlagsPacket(currUnit);
            unitPacket1->waitType = 4;
            unitPacket1->parentUID = formPacket1->uid;
            unitPacket1->actionUID = action->uid;
            btlPacketRegister(unitPacket1, BTLPACKET_TYPE_0);
        }
        else
        {
            rotateTowardUnitPacket = btlUnitCreateRotateTowardUnitPacket(
                currUnit, action->unit, (BTLUNIT_ROTATE_FLAG_SNAP | BTLUNIT_ROTATE_TOWARD_FLAG_TARGET_HOME));
            rotateTowardUnitPacket->waitType = 4;
            rotateTowardUnitPacket->parentUID = formPacket1->uid;
            rotateTowardUnitPacket->actionUID = action->uid;
            btlPacketRegister(rotateTowardUnitPacket, BTLPACKET_TYPE_0);
        }

        currUnit = currUnit->next;
    }

    cameraStatePacket = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_CHANGEFORM);
    cameraStatePacket->waitType = 4;
    cameraStatePacket->parentUID = formPacket1->uid;
    cameraStatePacket->actionUID = action->uid;
    btlPacketRegister(cameraStatePacket, BTLPACKET_TYPE_0);
}
// FUN_0028bca0
void btlActionUpdateStateChangeFormation(BtlAction* action)
{
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        btlActionSetState(action, BTLACTION_STATE_START);
    }
}

/* Init of the COMMAND state: resets pending packets, turns the unit to face its target, shows the command wheel (bpRoot
 * panels, command-calc task), points the camera at the party leader and makes idle units look at the target. */
// FUN_0028bd10
void btlActionInitStateCommand(BtlAction* action)
{
    BtlPacket* packet;
    BtlUnit* unit;
    RwV3d rot;

    btlActionFlushPendingResets(action);
    if (action->oldState != BTLACTION_STATE_CHANGEFORMA && action->oldState != BTLACTION_STATE_TARGET &&
        action->oldState != BTLACTION_STATE_COMMAND && gBtl->camera.state != BTLCAMERA_STATE_ENCOUNT)
    {
        btlUnitGetHomeAndFocus(action->unit, NULL, NULL, &rot);
        packet = btlUnitCreateRotatePacket(action->unit, &rot, BTLUNIT_ROTATE_FLAG_SNAP);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        for (unit = gBtl->unitLists[UNIT_GENUS_EC].tail; unit != NULL; unit = unit->prev)
        {
            if (!btlUnitIsMoving(unit))
            {
                btlUnitGetHomeAndFocus(unit, NULL, NULL, &rot);
                packet = btlUnitCreateRotatePacket(unit, &rot, BTLUNIT_ROTATE_FLAG_SNAP);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
        }
        packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_POSITION | BTLFORMATION_RESET_SKIP_MOVING);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        if (bpRootIsAnyTutorialPending() == 0)
        {
            packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_COMMAND_OPEN, 0, 0, 0);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    }
    if (action->unit->genus == UNIT_GENUS_PC)
    {
        packet = btlUnitCreateLookAtUnitPacket(NULL, action->unit, BTLUNIT_LOOKAT_FLAG_ALLENEMY);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    else
    {
        packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLENEMY);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    btlPacketRegister(btlUnitCreateLookAtDeactivatePacket(action->unit, 0), BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_COMMAND);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlTargetReset(&action->target);
    btlEffectCreateBattleCommandCalcTask(action);
    btlActionLookAtIdleUnits(action);
    action->commandErrorDelay = 0;
    action->stateStep = 0;
}

void bpRootEnableDownMarkers(void);
void bpRootResumeCommandPanels(void);
void bpRootSuspendCommandPanels(void);
void bpRootDisableDownMarkers(void);
void bpRootHideActionNameBanner(void);
u32 btlSkillGetUnusableReasonCommand(BtlAction* action, s32 skillId, u32 unusedItemMode);
u32 btlSkillGetUnusableMessageId(u16 id);
void btlTargetStartRush(void);

/* The command calculator reports a task state, not the chosen command. Only TARGET needs
 * the inner commandId dispatch; validation can still send the player back to input. */
// FUN_0028BF80
void btlActionUpdateStateCommand(BtlAction* action)
{
    u16 calcState;
    s32 messageId;
    u16 voiceId;
    BtlPacket* packet;
    BtlAction* iter;

    btlActionUpdateIdlePartyMovement(action);
    bpRootEnableDownMarkers();
    if (action->stateStep == 1)
    {
        if (action->commandErrorDelay == 0)
        {
            btlEffectReturnToCommandInput();
            action->stateStep = 0;
        }
        else
        {
            action->commandErrorDelay--;
        }
        return;
    }
    if ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R1) != 0 || (gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_R1) != 0)
    {
        if (bpRootIsInputReady())
        {
            if ((gBtl->flags & BTL_FLAG_ORDER_VIEW) == 0)
            {
                bpRootSuspendCommandPanels();
                gBtl->flags |= BTL_FLAG_ORDER_VIEW;
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ORDER);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            return;
        }
    }
    else if (gBtl->flags & BTL_FLAG_ORDER_VIEW)
    {
        bpRootResumeCommandPanels();
        gBtl->flags &= ~BTL_FLAG_ORDER_VIEW;
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_COMMAND);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
    }
    calcState = btlEffectGetBattleCommandCalcState();
    switch (calcState)
    {
    case BTL_CMD_CALC_TARGET:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_ATTACK:
        case BTL_COMMAND_SKILL:
            voiceId = (u16)btlSkillGetUnusableReasonCommand(action, action->target.specificId, 0);
            break;
        case BTL_COMMAND_ITEM:
            voiceId = (u16)btlSkillGetUnusableReasonCommand(action, action->target.specificId, 1);
            break;
        default:
            voiceId = 0;
            break;
        }
        messageId = (s16)btlSkillGetUnusableMessageId(voiceId);
        if (messageId != 0)
        {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0xf, 0, NMUI_SOUND_ERROR);
            btlEffectShowSkillCastMessage(action->unit, messageId);
            action->commandErrorDelay = 0x18;
            action->stateStep = 1;
        }
        else
        {
            btlActionSetState(action, BTLACTION_STATE_TARGET);
        }
        break;
    case BTL_CMD_CALC_READY:
        action->flags |= BTLACTION_FLAG_COMMAND_DECIDED;
        bpRootDisableDownMarkers();
        bpRootHideActionNameBanner();
        btlEffectDestroyBattleCommandCalcTaskByName();
        /* Retail retains the empty traversals at 0028c238 and 0028c2c0. */
        for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev)
        {
        }
        btlActionSetState(action, BTLACTION_STATE_READY);
        break;
    case BTL_CMD_CALC_ANALYZE:
        btlActionDisarmTurnTimer(2);
        btlActionSetState(action, BTLACTION_STATE_ANALYZE);
        break;
    case BTL_CMD_CALC_AUTO:
        btlTargetStartRush();
        bpRootDisableDownMarkers();
        bpRootHideActionNameBanner();
        btlEffectDestroyBattleCommandCalcTaskByName();
        for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev)
        {
        }
        btlActionSetState(action, BTLACTION_STATE_AUTO);
        break;
    }
}


/* Measured: btlActionInitStateTarget nd 2 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0028C310
void btlActionInitStateTarget(BtlAction* action)
{
    s32 skillId;
    u16 i;
    BtlPacket* packet;
    BtlAction* selected;

    switch (action->target.commandId) {
    case BTL_COMMAND_TACTICS:
        btlTargetSelectionCollectUnits(action, &action->selection, BTL_TARGET_SIDE_OPPOSING, 0, 0);
        {
            s32 selectedSkill = action->target.specificId;
            if (selectedSkill == 0) {
                selectedSkill = -1;
            }
            // Publish the panel selection after translating its missing-skill marker.
            skillId = selectedSkill;
        }
        break;
    default:
        skillId = action->target.specificId;
        switch (gBtlSkillTable[skillId].kind) {
        case BTL_SKILL_KIND_ALL_CANDIDATES_1:
        case BTL_SKILL_KIND_ALL_CANDIDATES_2:
            btlTargetSelectionCollectUnits(action, &action->selection, gBtlSkillTable[skillId].targetKind, gBtlSkillTable[skillId].targetFilterFlags, 0);
            break;
        default:
            btlTargetSelectionCollectForSkill(action, &action->selection, (u16)skillId, 0);
            break;
        }
        break;
    }
    btlTargetSelectionSelectByUid(&action->selection);
    switch (gBtlSkillTable[action->target.specificId].kind) {
    case BTL_SKILL_KIND_ALL_CANDIDATES_1:
    case BTL_SKILL_KIND_ALL_CANDIDATES_2:
        for (i = 0; i < action->selection.count; i++) {
            bpRootAddSelectedUnit(action->selection.entries[i]->unit->id);
        }
        selected = NULL;
        break;
    default:
        btlTargetSelectionChooseDefault(action, &action->selection);
        selected = btlTargetSelectionCurrentAction(&action->selection);
        bpRootAddSelectedUnit(selected->unit->id);
        break;
    }
    bpRootBeginTargetSelection(skillId);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_TARGET);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    bpRootEnableDownMarkers();
    btlActionLookAtIdleUnits(action);
    if (selected != NULL) {
        btlPacketRegister(btlUnitCreateLookAtUnitPacket(NULL, selected->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER), BTLPACKET_TYPE_1);
        btlPacketRegister(btlUnitCreateLookAtDeactivatePacket(selected->unit, 0), BTLPACKET_TYPE_1);
    }
}
#pragma pop
/* W417 negative: target input-branch inversion measured nd666 -> 693, object 1084/1120; retained source. */
/* measured: btlActionUpdateStateTarget nd 2 -> 0 with scoped loop invariants;
 * reuse the target count read by the loop test when publishing the list. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0028C590
void btlActionUpdateStateTarget(BtlAction* action)
{
    BtlAction* selected;
    u32 unitId;
    BtlPacket* packet;
    u16 voiceId;
    s32 messageId;
    u32 buttons;
    u32 emulatedButtons;
    BtlAction* iter;

    btlActionUpdateIdlePartyMovement(action);
    if ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R1) != 0 || (gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_R1) != 0) {
        if (bpRootIsInputReady()) {
            if ((gBtl->flags & BTL_FLAG_ORDER_VIEW) == 0) {
                bpRootSuspendCommandPanels();
                gBtl->flags |= BTL_FLAG_ORDER_VIEW;
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ORDER);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            return;
        }
    } else if (gBtl->flags & BTL_FLAG_ORDER_VIEW) {
        bpRootResumeCommandPanels();
        gBtl->flags &= ~BTL_FLAG_ORDER_VIEW;
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_TARGET);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
    }
    switch (gBtlSkillTable[action->target.specificId].kind) {
    case BTL_SKILL_KIND_ALL_CANDIDATES_1:
    case BTL_SKILL_KIND_ALL_CANDIDATES_2: {
        u16 i;
        for (i = 0; i < action->selection.count; i++) {
            action->target.targetedActions[i] = action->selection.entries[i];
        }
        action->target.targetedCount = action->selection.count;
        break;
    }
    default:
        btlTargetSelectionStepWithDpad(action, &action->selection);
        selected = btlTargetSelectionCurrentAction(&action->selection);
        action->target.targetedActions[0] = selected;
        action->target.targetedCount = 1;
        btlTargetSelectionSaveUid(&action->selection, selected);
        unitId = selected->unit->id;
        if (unitId != bpRootGetSelectedTargetUnitId()) {
            bpRootSelectTargetUnit(unitId);
            btlPacketRegister(btlUnitCreateLookAtUnitPacket(NULL, selected->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER), BTLPACKET_TYPE_1);
            btlPacketRegister(btlUnitCreateLookAtDeactivatePacket(selected->unit, 0), BTLPACKET_TYPE_1);
        }
        break;
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if ((buttons & HPAD_BTN_CIRCLE) != 0 ||
        ((emulatedButtons = gPads[HPAD_PORT_1].virtualBtn.justPressed) & HPAD_BTN_CIRCLE) != 0) {
        btlPacketRegister(btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER), BTLPACKET_TYPE_1);
        bpRootCancelTargetSelection();
        btlEffectReturnToCommandInput();
        btlActionSetState(action, BTLACTION_STATE_COMMAND);
        return;
    }
    // The emulated button snapshot is read on every path that did not cancel.
    if ((buttons & HPAD_BTN_CROSS) == 0 && (emulatedButtons & HPAD_BTN_CROSS) == 0) {
        return;
    }
    switch (action->target.commandId) {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_SKILL:
        voiceId = btlSkillGetUnusableReasonTargets(action, action->target.specificId, 0);
        break;
    case BTL_COMMAND_ITEM:
        voiceId = btlSkillGetUnusableReasonTargets(action, action->target.specificId, 1);
        break;
    default:
        voiceId = 0;
        break;
    }
    messageId = (s16)btlSkillGetUnusableMessageId(voiceId);
    if (messageId != 0) {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0xf, 0, NMUI_SOUND_ERROR);
        btlEffectShowSkillCastMessage(action->unit, messageId);
        return;
    }
    switch (action->target.commandId) {
    case BTL_COMMAND_TACTICS:
        bpRootConfirmTargetSelection();
        btlEffectResumeAfterTargetConfirm(action->target.targetedActions[0]);
        btlActionSetState(action, BTLACTION_STATE_COMMAND);
        break;
    default:
        action->flags |= BTLACTION_FLAG_COMMAND_DECIDED;
        bpRootDisableDownMarkers();
        bpRootHideActionNameBanner();
        bpRootConfirmTargetSelection();
        btlEffectDestroyBattleCommandCalcTaskByName();
        /* Retail keeps this list traversal at 0028c990..0028c9b8. */
        for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev) {
        }
        btlActionSetState(action, BTLACTION_STATE_READY);
        break;
    }
}
#pragma pop

// FUN_0028c9f0
void btlActionInitStateAnalyze(BtlAction* action)
{
    action->stateLatch = true;
}
/* W415 negatives: moving the terminal state call before the two helpers measured nd229/896 and branch inversion nd234/896 versus nd227/896. */
extern void bpRootCompleteAnalyze(void);
extern void btlVoiceStopAnalyzeVoice(void);
/* Update of the ANALYZE state: runs the analysis panel for the unit picked as preload target, selects the analysis
 * line, queues the target packet and ends in PACKET when the panel is complete. */
// FUN_0028CA00
void btlActionUpdateStateAnalyze(BtlAction* action)
{
    BtlPacket* packet;
    BtlUnit* unit;
    BtlUnit* unit2;
    BtlAction* targetAction;
    u32 unitId;
    s32 result;

    if (btlPacketCountById(BTLSOUND_PACKET_REQUEST_RECORD) != 0)
    {
        return;
    }
    switch (action->analyzeStep)
    {
        case 1:
            unitId = btlGetAnalyzeTargetUnitId();
            unit = btlUnitFindFromId(unitId);
            if (unit != NULL && datCalcIsDead(unit->datUnit, 0) == 0 &&
                (unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE))
            {
                if (datGetFlag(FLG_NAVI_FUUKA) != 0)
                {
                    bpRootBeginFullAnalysis(unitId);
                }
                else if (datGetFlag(FLG_NAVI_MITSURU) != 0)
                {
                    bpRootBeginAnalyze(unitId);
                }

                targetAction = btlActionFindByUnit(unit);
                btlActionFlushPendingResets(action);
                packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
                packet = btlCameraCreateSetStatePacket(targetAction, BTLCAMERA_STATE_ANALYZE);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
                btlSoundStopRecord();
                btlVoiceFadeOutStream();
                if (btlTargetCanToggleRush() == 1)
                {
                    gBtl->flags &= ~0x4000;
                    bpRootRequestRushSecondaryHide();
                }
                action->analyzeStep = 2;
            }
            else
            {
                btlSoundStopRecord();
                action->analyzeStep = 4;
            }
            break;
        case BTL_ANALYZE_STEP_WAIT_OPEN:
            if (bpRootIsAnalyzeTransitioning() == 0)
            {
                unit2 = btlUnitFindFromId(btlGetAnalyzeTargetUnitId());
                if (unit2 != NULL)
                {
                    result = btlVoiceSelectAnalyzeLine(unit2);
                    if (result >= 0)
                    {
                        btlVoiceStartAnalyzeVoice(result);
                    }
                }
                action->analyzeStep = 3;
            }
            break;
        case BTL_ANALYZE_STEP_WAIT_DISMISS:
        {
            u16 justPressed = gPads[HPAD_PORT_1].btn.justPressed;
            if ((justPressed & HPAD_BTN_CROSS) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) ||
                (justPressed & HPAD_BTN_CIRCLE) ||
                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE))
            {
                bpRootEndAnalyze();
                if (btlTargetCanToggleRush() == 1)
                {
                    gBtl->flags |= BTL_FLAG_RUSH_TOGGLE_ENABLED;
                    bpRootClearRushSecondaryHideRequest();
                }
                action->analyzeStep = 5;
            }
            break;
        }
        case BTL_ANALYZE_STEP_REQUEST_SOUND:
            packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ANALYZE, 0, 0, 0);
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            action->analyzeStep = 6;
            break;
        case BTL_ANALYZE_STEP_WAIT_CLOSE:
            if (bpRootIsAnalyzeTransitioning() == 0 && bpRootIsAnalyzeActive() == 0)
            {
                action->analyzeStep = 6;
            }
            break;
        case BTL_ANALYZE_STEP_FINISH:
            btlVoiceStopAnalyzeVoice();
            if ((action->flags & BTLACTION_FLAG_QUEUED_TURN) != 0)
            {
                gBtl->flags |= BTL_FLAG_RESET_PENDING;
                gBtl->pendingResetFlags |= (BTL_RESET_CAMERA | BTL_RESET_CROSSFADE);
                btlActionSetState(action, BTLACTION_STATE_PACKET);
            }
            else
            {
                bpRootCompleteAnalyze();
                btlEffectReturnToCommandInput();
                btlActionSetState(action, action->state);
            }
            action->analyzeStep = 0;
            break;
    }
}

// FUN_0028cda0
void btlActionInitStateAI(BtlAction* action)
{
    if (action->unit->genus == UNIT_GENUS_PC &&
        action->unit->datUnit->aiTactic == AI_TACTIC_ASSIGN_TARGET &&
        btlTargetSelectionFindActionByUid(&action->selection) == NULL)
    {
        action->unit->datUnit->aiTactic = AI_TACTIC_ACT_FREELY;
        btlPacketRegister(btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_TACTIC_LOST, 0, 0, 0), BTLPACKET_TYPE_1);
    }

    btlTargetReset(&action->target);
}
// FUN_0028ce50
void btlActionUpdateStateAI(BtlAction* action)
{
    if (btlAICommandHasProcedure(&action->target) == 0)
    {
        btlAICommandSetUnitAction(action, &action->target);
    }

    if (btlAICommandTryReleaseProc(&action->target) != 0)
    {
        if ((gBtl->flags & BTL_FLAG_AUTO_BATTLE) &&
            (gBtl->flags & BTL_FLAG_COMBO_ATTACKS) &&
            action->unit->genus == UNIT_GENUS_EC &&
            action->target.commandId == BTL_COMMAND_ATTACK)
        {
            action->flags |= BTLACTION_FLAG_COMBO_ATTACK;
        }

        /* AI completion marks flags mask 2 on the way to READY. This is not activeFlags FINISHED. */
        action->flags |= BTLACTION_FLAG_COMMAND_DECIDED;
        btlActionSetState(action, BTLACTION_STATE_READY);
    }
}

// FUN_0028cf20
void btlActionInitStateAuto(BtlAction* action)
{
    btlTargetReset(&action->target);
    btlTargetSelectionCollectForSkill(action, &action->selection, 0, 0);
    btlTargetSelectionSelectByUid(&action->selection);
}
// FUN_0028cf80
void btlActionUpdateStateAuto(BtlAction* action)
{
    BtlPacket* packet;

    action->target.commandId = BTL_COMMAND_ATTACK;
    action->target.specificId = datCalcGetAttackSkillId(action->unit->datUnit);
    action->target.targetedActions[0] = btlTargetSelectionCurrentAction(&action->selection);
    action->target.targetedCount = 1;
    btlTargetSelectionSaveUid(&action->selection, action->target.targetedActions[0]);

    if (action->unit->genus == UNIT_GENUS_PC && action->unit->charId == 1)
    {
        packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_AUTO, 0, 0, 0);
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }

    if (gBtl->flags & BTL_FLAG_COMBO_ATTACKS)
    {
        action->flags |= BTLACTION_FLAG_COMBO_ATTACK;
    }

    action->flags |= BTLACTION_FLAG_COMMAND_DECIDED;
    btlActionSetState(action, BTLACTION_STATE_READY);
}

// FUN_0028d070
void btlActionInitStateSupport(BtlAction* action)
{
    // nothing
}
/* W373 pragma sweep nd/obj: base 846/1228; singles LI=846/1228 CS=846/1228 LT=846/1228 PR=839/1232 SR=846/1228 DA=846/1228; retain PR off. */
u32 btlActionRollEntersBadState(BtlAction* action);

// FUN_0028D080
void btlActionUpdateStateSupport(BtlAction* action)
{
    BtlPacket* packet;
    s32 messageId;
    s32 drainOnExpiry;
    BtlTargetResult work;
    u8 status;
    BtlUnit* unit;

    if (btlPacketCountById(BTLMESSAGE_PACKET_CAST) != 0)
    {
        return;
    }
    unit = action->unit;
    status = datCalcFindExpiredBuff(unit->datUnit);
    drainOnExpiry = 0;
    // Retail stores the result in a byte, so the negative-result guard cannot fire.
    if (status >= 0)
    {
        switch (status)
        {
        case 0:
        case 1:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x16 : 0x17;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_PHYSICAL_ATTACK);
            datCalcClearBuff(unit->datUnit, DAT_BUFF_MAGIC_ATTACK);
            break;
        case DAT_BUFF_EVASION:
        case DAT_BUFF_HIT_RATE:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x18 : 0x19;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_HIT_RATE);
            datCalcClearBuff(unit->datUnit, DAT_BUFF_EVASION);
            break;
        case DAT_BUFF_DEFENSE:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x1a : 0x1b;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_DEFENSE);
            break;
        case DAT_BUFF_CRITICAL_UP:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x1c : 0x1d;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_CRITICAL_UP);
            break;
        case DAT_BUFF_CRITICAL_WAY_UP:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x1e : 0x1f;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_CRITICAL_WAY_UP);
            break;
        case DAT_BUFF_AILMENT_RATE_UP:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x20 : 0x21;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_AILMENT_RATE_UP);
            break;
        case DAT_BUFF_INFINITY:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x22 : 0x23;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_INFINITY);
            break;
        case DAT_BUFF_VALHALLA:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x24 : 0x25;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_VALHALLA);
            drainOnExpiry = 1;
            break;
        case DAT_BUFF_CADENZA:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x26 : 0x27;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_CADENZA);
            break;
        case DAT_BUFF_MOONLESS_GOWN:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x46 : 0x47;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_MOONLESS_GOWN);
            break;
        case DAT_BUFF_FIRE_BREAK:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x5a : 0x5b;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_FIRE_BREAK);
            break;
        case DAT_BUFF_ICE_BREAK:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x5c : 0x5d;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_ICE_BREAK);
            break;
        case DAT_BUFF_WIND_BREAK:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x5e : 0x5f;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_WIND_BREAK);
            break;
        case DAT_BUFF_ELEC_BREAK:
            messageId = unit->genus == UNIT_GENUS_PC ? 0x60 : 0x61;
            datCalcClearBuff(unit->datUnit, DAT_BUFF_ELEC_BREAK);
            break;
        default:
            messageId = 0;
            break;
        }
        if (messageId != 0)
        {
            btlActionFlushPendingResets(action);
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            packet = btlPacketCreateCastMessage(action->unit, messageId);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            if (drainOnExpiry)
            {
                btlTargetResultReset(&work);
                work.hpDelta = -((u16)datCalcGetHp(action->unit->datUnit) - 1);
                if (work.hpDelta >= 0)
                {
                    work.hpDelta = 0;
                }
                work.spDelta = -((u16)datCalcGetSp(action->unit->datUnit) - 1);
                if (work.spDelta >= 0)
                {
                    work.spDelta = 0;
                }
                packet = btlTargetCreateResultPacket(action, action, &work, 1, 1);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            return;
        }
    }
    if (btlActionRollEntersBadState(action))
    {
        btlActionSetState(action, BTLACTION_STATE_BAD);
    }
    else
    {
        btlActionSetState(action, BTLACTION_STATE_STARTHOME);
    }
}

// FUN_0028d560
void btlActionInitStateBad(BtlAction* action)
{
    btlSupportBumpBadStatusTurns(action);
    action->stateLatch = true;
    action->stateStep = 0;
}
BtlPacket* btlUnitCreateWaitIdleAnimPacket(BtlUnit* unit);
u32 btlActionRollBadStatusCures(BtlAction* action);
s32 btlActionGetBadStatusCureMessageId(BtlAction* action);
s32 btlActionGetBadStatusCommandMessageId(BtlAction* action);

/* Update of the BAD state: plays the bad-status turn of a unit: the knocked-down wake-up animation, the roll for
 * statuses wearing off with their cure message, the forced command of charm/fear/rage/freeze/shock/overheat and the
 * poison/damage result, then goes to READY, BADDMG or STARTHOME. */
// FUN_0028D5A0
void btlActionUpdateStateBad(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* cameraPacket;
    BtlPacket* animPacket;
    u32 badStatus;
    BtlTargetResult work;
    s32 result;
    s32 playAnim;
    s32 threshold;
    BtlUnit* unit;
    s32 messageId;

    if (btlPacketCountById(BTLMESSAGE_PACKET_CAST) != 0)
    {
        return;
    }
    if (btlPacketCountById(BTLUNIT_PACKET_WAITIDLEANIM) != 0)
    {
        return;
    }
    btlActionFlushPendingResets(action);
    badStatus = datCalcGetBadStatus(action->unit->datUnit);
    if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DOWN) != 0 && action->stateStep == 0)
    {
        playAnim = 1;
        if ((u16)datCalcGetUnitPhysicalCondition(action->unit->datUnit) == 3)
        {
            if (datGetFlag(FLG_DIFFICULTY_HARD) != 0)
            {
                threshold = 10;
            }
            else
            {
                threshold = 0x1e;
            }
            if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < threshold)
            {
                playAnim = 0;
            }
        }
        cameraPacket = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
        cameraPacket->actionUID = action->uid;
        btlPacketRegister(cameraPacket, BTLPACKET_TYPE_0);
        if (playAnim != 0)
        {
            animPacket = btlUnitCreateAnimPacket(action->unit, BTLUNIT_ANIM_GET_UP, 0, 1.0f, BTLUNIT_ANIM_MODE_ONCE);
            animPacket->waitType = 4;
            animPacket->parentUID = cameraPacket->uid;
            animPacket->preUpdateDelay = 0x1e;
            animPacket->actionUID = action->uid;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_BAD_STATUS, 0, 0, 0);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            btlTargetResultReset(&work);
            work.clearStatusFlags = UNIT_BADSTATUS_DOWN;
            packet = btlTargetCreateResultPacket(action, action, &work, 1, 1);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlUnitCreateWaitIdleAnimPacket(action->unit);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            packet->postUpdateDelay = 0xc;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_BAD, 0, 0, 0);
            packet->waitType = 4;
            packet->parentUID = animPacket->uid;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        else
        {
            unit = action->unit;
            if (unit->genus == UNIT_GENUS_PC)
            {
                messageId = 0xa2;
            }
            else
            {
                messageId = 0xa3;
            }
            packet = btlPacketCreateCastMessage(unit, messageId);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_BAD_LEADER, 0, 0, 0);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        btlPacketRegister(btlUnitCreateLookAtUnitPacket(NULL, action->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER), BTLPACKET_TYPE_1);
        btlPacketRegister(btlUnitCreateLookAtDeactivatePacket(action->unit, 0), BTLPACKET_TYPE_1);
        action->flags |= BTLACTION_FLAG_RESET_LOOKAT_ON_END;
        action->stateLatch = 0;
        action->stateStep = 1;
        return;
    }
    result = btlActionRollBadStatusCures(action);
    if (result != 0)
    {
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        btlTargetResultReset(&work);
        if (result & 0x100)
        {
            work.statusFlags = UNIT_BADSTATUS_OVERHEAT;
            packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_BAD_OVERHEAT, 0, 0, 0);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        work.clearStatusFlags = result;
        packet = btlTargetCreateResultPacket(action, action, &work, 1, 1);
        packet->preUpdateDelay = 0x12;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        if (result & 0x200)
        {
            action->unit->datUnit->aiTactic = AI_TACTIC_ACT_FREELY;
        }
        messageId = btlActionGetBadStatusCureMessageId(action);
        if (messageId > 0)
        {
            packet = btlPacketCreateCastMessage(action->unit, messageId);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        }
        return;
    }
    if (action->stateLatch != 0)
    {
        if ((badStatus & (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_FEAR | UNIT_BADSTATUS_RAGE |
                          UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_OVERHEAT)) != 0)
        {
            btlTargetPickBadStatusCommand(action, &action->target, badStatus);
            action->flags |= BTLACTION_FLAG_COMMAND_DECIDED;
            result = btlActionGetBadStatusCommandMessageId(action);
            if (result > 0)
            {
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
                packet = btlPacketCreateCastMessage(action->unit, result);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_CHARM, 0, 0, 0);
            packet->preUpdateDelay = 0x25;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            switch (badStatus)
            {
            case UNIT_BADSTATUS_RAGE:
                if (action->oneMoreCount == 0 && action->rageActionsLeft == 0)
                {
                    action->rageActionsLeft = datCalcRand(1) + 2;
                }
                break;
            }
            btlActionSetState(action, BTLACTION_STATE_READY);
            return;
        }
        else
        {
            btlActionSetStateWithDelay(action, BTLACTION_STATE_STARTHOME, 1);
            return;
        }
    }
    if (btlActionShouldTickPoison(action) != 0)
    {
        btlActionSetState(action, BTLACTION_STATE_BADDMG);
    }
    else
    {
        btlActionSetState(action, BTLACTION_STATE_PACKET);
    }
}

// FUN_0028dbe0
void btlActionInitStateReady(BtlAction* action)
{
    // nothing
}
// FUN_0028dbf0
void btlActionUpdateStateReady(BtlAction* action)
{
    BtlAction* target;
    u16 slot;
    s32 checkTargetResults;

    if (btlPacketCountById(BTLMESSAGE_PACKET_CAST) != 0) {
        return;
    }
    for (slot = 0; slot < action->target.targetedCount; slot++) {
        /* Retail forms the target slot as a pointer value, base first. */
        BtlAction** entry = &action->target.targetedActions[slot];

        target = *entry;
        if (action == target) {
            continue;
        }
        if ((target->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 &&
            datCalcIsDead(target->unit->datUnit, 0) == 0 &&
            target->currState != BTLACTION_STATE_STANDBY) {
            break;
        }
    }
    if (slot != action->target.targetedCount) {
        return;
    }
    /* After the waits, save command and specific ID unless interrupted. Clear mask 2 either way. Result
     * calculation can subsequently change the skill and repick without changing this history pair. */
    if ((action->flags & BTLACTION_FLAG_QUEUED_TURN) == 0) {
        btlTargetSavePair(&action->target);
    }
    action->flags &= ~2;
    checkTargetResults = 0;
    switch (action->target.commandId) {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_SKILL:
    case BTL_COMMAND_ITEM:
        checkTargetResults = 1;
        /* fall through */
    case BTL_COMMAND_SUMMON:
        btlTargetCalcActionResults(action);
        if (gBtlSkillTable[action->target.specificId].specialRule == BTL_SKILL_RULE_GREAT_SEAL) {
            btlActionSetState(action, BTLACTION_STATE_PACKET);
        } else if (action->resolution.skillUnusable == 0) {
            if (btlActionShouldMoveToTarget(action) != 0) {
                action->flags &= ~BTLACTION_FLAG_SKIP_APPROACH;
                btlActionSetState(action, BTLACTION_STATE_MOVETARGET);
            } else {
                action->flags |= BTLACTION_FLAG_SKIP_APPROACH;
                btlActionSetState(action, BTLACTION_STATE_MOVEHOME);
            }
        } else {
            btlActionSetState(action, BTLACTION_STATE_ERROR);
        }
        break;
    case BTL_COMMAND_WAIT:
    case BTL_COMMAND_WAIT_08:
    case BTL_COMMAND_WAIT_0B:
        btlActionSetState(action, BTLACTION_STATE_WAIT);
        break;
    case BTL_COMMAND_ESCAPE:
        if (action->unit->genus == UNIT_GENUS_PC && action->unit->charId != 1) {
            btlActionSetState(action, BTLACTION_STATE_ESCAPEMES);
        } else {
            btlActionSetState(action, BTLACTION_STATE_ESCAPE);
        }
        break;
    case BTL_COMMAND_ESCAPE_0C:
        btlActionSetState(action, BTLACTION_STATE_ESCAPE);
        break;
    case BTL_COMMAND_PERSONA_CHANGED:
        btlActionSetState(action, BTLACTION_STATE_PERSONA);
        break;
    case BTL_COMMAND_ANALYZE:
        btlActionSetState(action, BTLACTION_STATE_ANALYZE);
        break;
    default:
        K_ASSERT(false, 0xaec);
        break;
    }
    if (checkTargetResults && btlActionHasKnockdownOrStumble(action) != 0) {
        action->flags |= BTLACTION_FLAG_ROUNDUP_READY;
    } else {
        action->flags &= ~BTLACTION_FLAG_ROUNDUP_READY;
    }
}

/* measured: btlActionInitStateMoveTarget needs opt_lifetimes on (51 edits without it, 0 edits with it: unit/targetUnit webs recolour per branch as in retail). */
#pragma push
#pragma opt_lifetimes on
extern s32 func_002d63b0(BtlUnit* persona, s16 id, s32 mode); /* retail alias of btlSkillAllowsPersonaApproach (same address): this caller's prototype keeps the narrower argument setup */
extern void func_0027f940(BtlUnit* persona, BtlUnit* unit, BtlUnit* target, s16 id, RwV3d* out, s32 first, s32 second);
/* Init of the MOVETARGET state: works out the point in front of the target (reach of the animation, placement category,
 * grid and sphere centres), sets the camera for the move and starts the move/move-to-unit packet. */
// FUN_0028df00
void btlActionInitStateMoveTarget(BtlAction* action)
{
    u16 speedIndex;
    u16 unitId;
    RwV3d homePos;
    s32 special;
    f32 distance;
    f32 reach;
    BtlUnit* personaUnit;
    BtlPacket* movePacket;
    BtlPacket* packet;
    BtlUnit* unit;
    s32 doMove;
    s32 closeIn;
    f32 scale;
    s32 usesUnit;
    f32 speed;
    u16 specific;
    RwV3d moveTarget;
    f32 gap;
    s16 id;
    u32 moveFlags;
    RwV3d offset;
    RwV3d delta;
    u16 moveSlot;
    s32 canReach;
    u16 reachKind;
    s32 mode;
    RwV3d center;
    RwV3d targetCenter;
    u16 estimate;
    BtlUnit* targetUnit;
    BtlAction* targetAction;

    specific = action->target.specificId;
    doMove = 1;
    usesUnit = 1;
    closeIn = 0;
    special = 0;
    packet = btlUnitCreateLookAtUnitPacket(NULL, action->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlUnitCreateLookAtDeactivatePacket(action->unit, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    action->flags |= BTLACTION_FLAG_RESET_LOOKAT_ON_END;
    if (gBtlSkillTable[specific].flags & BTL_SKILL_FLAG_WEAPON)
    {
        switch (action->unit->genus)
        {
        case UNIT_GENUS_PC:
            if (btlActionUsesRangedAttack(action) != 0)
            {
                if (btlBossIsNotBossBattle() == 0)
                {
                    doMove = 0;
                }
                else
                {
                    targetAction = action->target.targetedActions[0];
                    unit = action->unit;
                    targetUnit = targetAction->unit;
                    btlUnitGetSphereWorldCenter(unit, &center);
                    btlUnitGetGridSphereCenterTowardTarget(targetUnit, unit, &targetCenter);
                    if (btlTargetGetHorizontalDistance(&center, &targetCenter) < 500.0f)
                    {
                        closeIn = 1;
                        doMove = 0;
                    }
                    else
                    {
                        reach = 500.0f;
                    }
                }
                break;
            }
        default:
            if (action->unit->genus == UNIT_GENUS_EC && btlBossGetMovePosition(action, &homePos.x) != 0)
            {
                usesUnit = 0;
            }
            else
            {
                reachKind = btlActionAnyTargetResultHasStumble(action) != 0 ? 0xb : 4;
                targetAction = action->target.targetedActions[0];
                reach = btlUnitGetAnimReach(action->unit, targetAction->unit, reachKind);
            }
            break;
        }
        if (action->flags & BTLACTION_FLAG_COMBO_ATTACK)
        {
            special = 1;
        }
    }
    else
    {
        switch (action->unit->genus)
        {
        case UNIT_GENUS_PC:
            unit = action->unit;
            targetAction = action->target.targetedActions[0];
            targetUnit = targetAction->unit;
            personaUnit = unit->personaUnit;
            mode = btlActionUsesSingleTargetKind(action);
            id = specific;
            estimate = btlSkillGetPersonaAnimAndPlacementKind(personaUnit, unit, id, mode);
            canReach = func_002d63b0(personaUnit, id, mode);
            btlUnitGetSphereWorldCenter(unit, &center);
            btlUnitGetGridSphereCenterTowardTarget(targetUnit, unit, &targetCenter);
            distance = btlTargetGetHorizontalDistance(&center, &targetCenter);
            gap = distance - unit->sphereRadius * unit->scale;
            gap -= targetUnit->sphereRadius * targetUnit->scale;
            if (canReach == 0 || btlBossIsNotBossBattle2() == 0 || gap < 300.0f || gap - 300.0f < 200.0f)
            {
                action->flags |= BTLACTION_FLAG_SKIP_APPROACH;
                doMove = 0;
            }
            else
            {
                gap += unit->sphereRadius * unit->scale;
                gap += targetUnit->sphereRadius * targetUnit->scale;
                func_0027f940(personaUnit, unit, targetUnit, estimate, &moveTarget, 0, 2);
                reach = btlTargetGetHorizontalDistance(&moveTarget, &targetCenter);
                scale = 300.0f;
                scale += unit->sphereRadius * unit->scale;
                scale += targetUnit->sphereRadius * targetUnit->scale;
                if (reach < scale)
                {
                    reach = scale;
                }
                func_0027f940(personaUnit, unit, NULL, -1, &moveTarget, 0, 0);
                delta.x = moveTarget.x - center.x;
                delta.z = moveTarget.z - center.z;
                delta.y = 0.0f;
                reach = reach + RwV3dLength(&delta);
                if (gap < reach)
                {
                    action->flags |= BTLACTION_FLAG_SKIP_APPROACH;
                    doMove = 0;
                }
            }
            break;
        case UNIT_GENUS_EC:
            reachKind = btlActionAnyTargetResultHasStumble(action) != 0 ? 0xb : 4;
            targetAction = action->target.targetedActions[0];
            reach = btlUnitGetAnimReach(action->unit, targetAction->unit, reachKind);
            break;
        }
    }
    if (doMove != 0)
    {
        btlActionFlushPendingResets(action);
        movePacket = NULL;
        moveFlags = 0;
        speedIndex = 2;
        moveSlot = !(gBtlSkillTable[action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON);
        unit = action->unit;
        unitId = unit->datUnit->id;
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            break;
        case UNIT_GENUS_EC:
            speedIndex = gBtlEnemyActorRecordTable[unitId].anim[2 + moveSlot].second;
            break;
        }
        speed = gBtlMoveSpeeds[speedIndex];
        if (special == 1)
        {
            if (closeIn == 0)
            {
                targetAction = action->target.targetedActions[0];
                targetUnit = targetAction->unit;
                btlUnitGetSphereWorldCenter(unit, &center);
                btlUnitGetGridSphereCenterTowardTarget(targetUnit, unit, &targetCenter);
                offset.x = center.x - targetCenter.x;
                offset.z = center.z - targetCenter.z;
                offset.y = 0.0f;
                RwV3dNormalize(&offset, &offset);
                scale = unit->sphereRadius * unit->scale;
                scale += targetUnit->sphereRadius * targetUnit->scale;
                scale += reach;
                scale += 50.0f;
                offset.x *= scale;
                offset.y *= scale;
                offset.z *= scale;
                moveTarget.x = targetCenter.x + offset.x;
                moveTarget.y = targetCenter.y + offset.y;
                moveTarget.z = targetCenter.z + offset.z;
                moveTarget.y = unit->pos.y;
                packet = btlUnitCreatePosRotColPacket(unit, &moveTarget, NULL, NULL);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
                speed *= 1.4f;
                moveFlags |= 8;
            }
            else
            {
                speed *= 1.25f;
            }
        }
        if (usesUnit == 1)
        {
            targetAction = action->target.targetedActions[0];
            movePacket = btlUnitCreateMoveToUnitPacket(action->unit, targetAction->unit, reach, speed, moveFlags | 0x40);
            movePacket->actionUID = action->uid;
            btlPacketRegister(movePacket, BTLPACKET_TYPE_0);
        }
        else if (btlTargetGetHorizontalDistance(&action->unit->pos, &homePos) > 75.0f)
        {
            movePacket = btlUnitCreateMovePacket(action->unit, &homePos, speed, moveFlags);
            movePacket->actionUID = action->uid;
            btlPacketRegister(movePacket, BTLPACKET_TYPE_0);
        }
        if (movePacket != NULL && closeIn == 0)
        {
            if (special == 0)
            {
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_MOVETARGET);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            else
            {
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_MOVETARGET_A);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
        }
        action->flags &= ~BTLACTION_FLAG_SKIP_APPROACH;
    }
}
#pragma pop
/* Wait until the unit stops moving, then enter ATTACK, SKILL (also for items), SUMMON or NON according to the
 * pending command. */
// FUN_0028E740
void btlActionUpdateStateMoveTarget(BtlAction* action)
{
    u16 nextState;
    u16 commandId;

    if (btlUnitIsMoving(action->unit) == 0)
    {
        commandId = action->target.commandId;
        switch (commandId)
        {
        case BTL_COMMAND_ATTACK:
            nextState = BTLACTION_STATE_ATTACK;
            break;
        case BTL_COMMAND_SKILL:
        case BTL_COMMAND_ITEM:
            nextState = BTLACTION_STATE_SKILL;
            break;
        case BTL_COMMAND_SUMMON:
            nextState = BTLACTION_STATE_SUMMON;
            break;
        default:
            nextState = BTLACTION_STATE_NON;
            break;
        }
        btlActionSetState(action, nextState);
    }
}

/* W111: reconstructed MoveHome, RoundUpMes, and RoundUp packet/state paths from retail. */

/* If a formation reset is pending or the unit is within 75 horizontal units of home, enter the command state
 * immediately. Otherwise flush resets and queue the return move and camera change. */
// FUN_0028e7f0
void btlActionInitStateMoveHome(BtlAction* action)
{
    BtlUnit* unit = action->unit;
    BtlPacket* packet;
    RwV3d homePos;
    u16 commandId;
    u16 nextState;
    u16 allowMove;
    u16 unitDatId;
    u16 speedIdx;
    u8 genus;
    f32 speed;
    BtlUnit* moveUnit;
    const BtlEnemyActorRecord* enemyRecords;

    if ((gBtl->flags & BTL_FLAG_RESET_PENDING) && (gBtl->pendingResetFlags & BTL_RESET_FORMATION))
    {
        commandId = action->target.commandId;
        switch (commandId)
        {
        case BTL_COMMAND_ATTACK:
            nextState = BTLACTION_STATE_ATTACK;
            break;
        case BTL_COMMAND_SKILL:
        case BTL_COMMAND_ITEM:
            nextState = BTLACTION_STATE_SKILL;
            break;
        case BTL_COMMAND_SUMMON:
            nextState = BTLACTION_STATE_SUMMON;
            break;
        default:
            nextState = BTLACTION_STATE_NON;
            break;
        }
        btlActionSetState(action, nextState);
        return;
    }

    btlUnitGetHomeAndFocus(unit, &homePos, NULL, NULL);
    if (btlTargetGetHorizontalDistance(&unit->pos, &homePos) > 75.0f)
    {
        btlActionFlushPendingResets(action);
        speedIdx = 2;
        allowMove = !(gBtlSkillTable[(u32)action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON);
        moveUnit = action->unit;
        unitDatId = moveUnit->datUnit->id;
        genus = moveUnit->genus;
        switch (genus)
        {
        case UNIT_GENUS_PC:
            break;
        case UNIT_GENUS_EC:
            enemyRecords = gBtlEnemyActorRecordTable;
            speedIdx = enemyRecords[unitDatId].anim[2 + allowMove].second;
            break;
        default:
            break;
        }
        speed = gBtlMoveSpeeds[speedIdx];
        speed *= 1.075f;
        packet = btlUnitCreateMovePacket(moveUnit, &homePos, speed, 0);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_MOVEHOME);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
    }
    else
    {
        commandId = action->target.commandId;
        switch (commandId)
        {
        case BTL_COMMAND_ATTACK:
            nextState = BTLACTION_STATE_ATTACK;
            break;
        case BTL_COMMAND_SKILL:
        case BTL_COMMAND_ITEM:
            nextState = BTLACTION_STATE_SKILL;
            break;
        case BTL_COMMAND_SUMMON:
            nextState = BTLACTION_STATE_SUMMON;
            break;
        default:
            nextState = BTLACTION_STATE_NON;
            break;
        }
        btlActionSetState(action, nextState);
    }
}
/* Update of the MOVEHOME state: once the unit has stopped moving, goes to ATTACK for command 1, SKILL for 2 and 3,
 * SUMMON for 9 and NON otherwise. */
// FUN_0028EA90
void btlActionUpdateStateMoveHome(BtlAction* action)
{
    u16 nextState;
    u16 commandId;

    if (btlUnitIsMoving(action->unit) == 0)
    {
        commandId = action->target.commandId;
        switch (commandId)
        {
        case BTL_COMMAND_ATTACK:
            nextState = BTLACTION_STATE_ATTACK;
            break;
        case BTL_COMMAND_SKILL:
        case BTL_COMMAND_ITEM:
            nextState = BTLACTION_STATE_SKILL;
            break;
        case BTL_COMMAND_SUMMON:
            nextState = BTLACTION_STATE_SUMMON;
            break;
        default:
            nextState = BTLACTION_STATE_NON;
            break;
        }
        btlActionSetState(action, nextState);
    }
}

// FUN_0028eb40
void btlActionInitStateAttack(BtlAction* action)
{
    (void)action;
}

/* Attack timing tables: two entries (first and second hit) per weapon type, per party character and for enemies. */
extern BtlAttackTiming gBtlDefaultAttackTimings[2];
extern s16 gBtlWeaponHitCues[];
extern s16 btlUnitGetAnimHoldFrames(BtlUnit* unit, u16 animationId, f32 speed);
extern s16 btlUnitGetAttackPartCount(BtlUnit* unit, u16 animation);
extern s16 btlUnitGetAttackPartInterval(BtlUnit* unit, u16 animation);
extern s16* btlUnitGetMitsuruAttackHitFrames(BtlUnit* unit, u16 animation);
extern s16 btlBossGetAttackAnimationByElement(BtlUnit* unit, s16 id);
extern struct BtlFormationState* btlBossGetAttackFormation(BtlAction* action);
extern s32 datCalcGetWeaponId(DatUnit* unit, u16 id);
/* measured: btlActionUpdateStateAttack opt_lifetimes on 528 -> 0 (each packet keeps its own register), opt_loop_invariants on 93 -> 0. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the ATTACK state: builds the whole attack as packets: skill name message, the unit's approach and turn, the
 * attack animation timing per hit and part (weapon tables), the hit effect formations, damage numbers and reactions of
 * every target, the camera states (short, long, combo, down, slip) and the results/record packets; ends in PACKET or
 * BADDMG. */
// FUN_0028eb50
void btlActionUpdateStateAttack(BtlAction* action)
{
    s16 hitForm;
    s16 critForm;
    s16 finishForm;
    s16 critFinishForm;
    BtlAction* hitAction;
    BtlAction* targetAction;
    BtlTargetResult scratch;
    s32 mainDuration;
    BtlPacket* animPacket;
    BtlAttackTiming* timing;
    u64 hitUID;
    u64 firstHitUID;
    s32 part;
    s32 resultIndex;
    s32 nextDelay;
    s32 partCount;
    s32 resultCount;
    s32 animMode;
    f32 damagePerHit;
    s32 hitFrames;
    BtlUnit* actionUnit;
    s32 combo;
    f32 damageAcc;
    s32 critical;
    s16 recoverAnim;
    s32 hit;
    s32 damageAnim;
    s16 mainDelay;
    s32 partDuration;
    s32 counter;
    BtlPacket* packet;
    f32 timeScale;
    s32 hitDuration;
    s16 hitDelay;
    s16 totalDelay;
    s32 hitCountAlt;
    BtlPacket* hitPacket;
    s32 hitCount;
    s16 resultDelay;
    s32 knockdown;
    s16 formIndexA;
    s16 unitCue;
    s32 survivors;
    u16 state;
    struct BtlFormationState* formation;
    s16 unitCueGroup;
    u64 actionUID;
    s32 anim;
    BtlUnit* effectUnit;
    s16 recoverDelay;
    s16 cueGroup;
    s16 cueId;
    s16* hitTiming;
    s32 reaction;
    u8 weaponType;


    btlActionFlushPendingResets(action);
    actionUID = action->uid;
    hitUID = 0;
    resultDelay = 0;
    firstHitUID = 0;
    cueGroup = -1;
    cueId = -1;
    combo = (action->flags & BTLACTION_FLAG_COMBO_ATTACK) != 0;
    if (combo != 0) {
        timeScale = 1.75f;
    } else {
        timeScale = 1.0f;
    }
    actionUnit = action->unit;
    targetAction = action->target.targetedActions[0];
    if (targetAction->resolution.repelled != 0) {
        hitAction = action;
    } else {
        hitAction = targetAction;
    }
    if (targetAction->resolution.lethalResult != 0 && actionUnit->genus != hitAction->unit->genus) {
        counter = 1;
    } else {
        counter = 0;
    }
    btlPacketRegister(btlEffectCreateSkillNameMessagePacket(actionUnit, action->target.specificId), BTLPACKET_TYPE_2D);
    packet = btlUnitCreateRotateTowardUnitPacket(action->unit, targetAction->unit, 0);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    totalDelay = 0;
    resultCount = targetAction->resolution.resultCount;
    if (combo != 0) {
        hitCount = 1;
    } else {
        hitCount = targetAction->resolution.strikeCount;
    }
    if (combo != 0) {
        hitCountAlt = 1;
    } else {
        hitCountAlt = datCalcGetWeaponHitCount(actionUnit->datUnit) & 0xff;
    }
    damagePerHit = (f32)targetAction->results[0].hpDelta / (f32)hitCount;
    damageAcc = 0.0f;
    if (targetAction->resolution.hitKind & (BTL_HIT_KIND_CRITICAL | BTL_HIT_KIND_WEAK)) {
        damagePerHit *= 0.8f;
    }
    packet = btlPacketCreateHpRatio(hitAction->unit);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    weaponType = datCalcGetHeldWeaponType(actionUnit->datUnit);
    if (actionUnit->genus == UNIT_GENUS_PC) {
        if (actionUnit->charId == PC_HERO) {
            timing = gBtlWeaponAttackTimings[weaponType];
        } else {
            timing = gBtlPartyAttackTimings[actionUnit->charId - 2];
        }
    } else {
        timing = gBtlDefaultAttackTimings;
    }
    knockdown = (targetAction->results[0].statusFlags & UNIT_BADSTATUS_DOWN) != 0;
    critical = (targetAction->resolution.hitKind & (BTL_HIT_KIND_CRITICAL | BTL_HIT_KIND_WEAK)) != 0;
    if (btlActionUsesRangedAttack(action) != 0 && (combo == 1 || (critical == 0 && knockdown == 0))) {
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKLONG);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
    }
    packet = btlUnitCreateLookAtUnitPacket(NULL, targetAction->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    if (!(targetAction->results[0].flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES)) {
        packet = btlUnitCreateLookAtUnitPacket(targetAction->unit, action->unit, 0);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    packet = btlUnitCreateLookAtDeactivatePacket(action->unit, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    action->flags |= BTLACTION_FLAG_RESET_LOOKAT_ON_END;
    for (resultIndex = 0; resultIndex < resultCount; resultIndex++) {
        nextDelay = 4;
        for (hit = 0; hit < hitCount; hit++) {
            reaction = 1;
            if (!(targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES)) {
                if (actionUnit->genus == UNIT_GENUS_PC) {
                    if (weaponType != WEAPON_TYPE_GUN) {
                        anim = gBtlWeaponTable->animation[weaponType][hit];
                        if (targetAction->resolution.hitOutcome & BTL_HIT_OUTCOME_MISS) {
                            switch (actionUnit->charId) {
                            case PC_HERO:
                                if ((datCalcGetHeldWeaponType(actionUnit->datUnit) & 0xff) == 3) {
                                    anim = 5;
                                }
                                break;
                            case PC_MITSURU:
                                anim = 6;
                                break;
                            case PC_AKIHIKO:
                                anim = 5;
                                break;
                            case PC_KEN:
                                anim = 5;
                                break;
                            }
                        }
                    } else {
                        cueGroup = 2;
                        switch (datCalcGetWeaponAttackVariant(actionUnit->datUnit) & 0xff) {
                        case 2:
                            anim = 5;
                            cueId = 0xd;
                            break;
                        case 3:
                            anim = 6;
                            cueId = 0xe;
                            break;
                        default:
                        case 1:
                            anim = 4;
                            cueId = 0xc;
                            break;
                        }
                    }
                } else {
                    anim = btlBossGetAttackAnimationByElement(action->unit, action->target.specificId);
                    if (anim == -1) {
                        anim = 4;
                    }
                }
            } else {
                anim = 0xb;
            }
            switch (anim) {
            case BTLUNIT_ANIM_ATTACK_1:
            case BTLUNIT_ANIM_ATTACK_2:
            case BTLUNIT_ANIM_ATTACK_3:
                hitTiming = btlUnitGetMitsuruAttackHitFrames(actionUnit, anim);
                if (hitTiming == NULL) {
                    hitFrames = btlUnitGetAttackPartInterval(actionUnit, anim);
                } else {
                    hitFrames = 0;
                }
                partCount = btlUnitGetAttackPartCount(actionUnit, anim);
                break;
            default:
                hitTiming = NULL;
                hitFrames = 0;
                partCount = 1;
                break;
            }
            if (hitTiming == NULL) {
                hitDuration = btlUnitGetAnimFrameCount(action->unit, anim, timeScale);
            } else {
                hitDuration = hitTiming[0];
            }
            hitDuration += nextDelay;
            switch (anim) {
            case 0xb:
                animMode = 2;
                break;
            default:
                animMode = 0;
                break;
            }
            animPacket = btlUnitCreateAnimPacket(action->unit, anim, nextDelay, timeScale, animMode);
            animPacket->preUpdateDelay = totalDelay;
            animPacket->actionUID = actionUID;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            if (resultIndex == 0 && hit == 0 && (critical == 1 || knockdown == 1) && combo == 0) {
                if (actionUnit->genus == UNIT_GENUS_PC) {
                    if (knockdown != 0) {
                        packet = btlFormationCreateMovePacket(actionUnit, targetAction->unit, 400.0f, 3);
                        packet->waitType = 5;
                        packet->parentUID = animPacket->uid;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_0);
                    }
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKDOWN_P);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                } else if (knockdown != 0) {
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKDOWN_E);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                    gBtl->flags = gBtl->flags | BTL_FLAG_RESET_PENDING;
                    gBtl->pendingResetFlags = gBtl->pendingResetFlags | (BTL_RESET_FORMATION | BTL_RESET_CAMERA | BTL_RESET_CROSSFADE);
                } else if (btlActionUsesRangedAttack(action) != 0) {
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKLONG);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                } else {
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKSHORT);
                    packet->waitType = 5;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                }
            }
            btlActionGetAttackEffectFormations(action, action->target.specificId, &hitForm, &critForm, &finishForm, &critFinishForm);
            packet = btlFormationCreatePacket(gBtl->effectFormations[hitForm], action->unit, targetAction->unit, 0, 0);
            packet->waitType = 5;
            packet->parentUID = animPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            if (resultIndex == 0 && hit == 0 && btlActionUsesRangedAttack(action) == 0 && critical == 0 && knockdown == 0 && combo == 0) {
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKSHORT);
                packet->waitType = 5;
                packet->parentUID = animPacket->uid;
                packet->preUpdateDelay = hitDuration < 0xf ? 0 : hitDuration - 0xf;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            if (hit == hitCount - 1 || (mainDuration = timing[hit].duration) == -1) {
                mainDuration = btlUnitGetModelAnimFrameCount(action->unit, anim, timeScale);
            }
            mainDelay = mainDuration + (s16)nextDelay;
            totalDelay += mainDelay;
            if (hit == hitCount - 1 || (nextDelay = timing[hit].delay) == -1) {
                nextDelay = 4;
            }
            if (hitDuration < mainDelay) {
                hitDelay = (0.8f * (f32)(mainDelay - hitDuration));
            } else {
                hitDelay = 0;
            }
            if (targetAction->resolution.lethalResult != 0 || targetAction->resolution.repelled != 0) {
                hitDelay += 0xc;
            }
            if (targetAction->resolution.repelled != 0 && targetAction->resolution.hitOutcome != BTL_HIT_OUTCOME_ABSORB) {
                partCount = 1;
            } else if (targetAction->resolution.hitOutcome == BTL_HIT_OUTCOME_ABSORB) {
                partCount = 1;
                reaction = 0;
            }
            if ((targetAction->resolution.hitOutcome & BTL_HIT_OUTCOME_MISS) || (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES)) {
                reaction = 0;
            }
            if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES) {
                recoverDelay = hitDuration > 6 ? hitDuration - 6 : 0;
                recoverAnim = btlUnitGetAnimHoldFrames(action->unit, anim, timeScale);
                if (actionUnit->genus == UNIT_GENUS_PC) {
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKSLIP);
                    packet->waitType = 4;
                    packet->parentUID = animPacket->uid;
                    packet->preUpdateDelay = recoverDelay;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                }
                packet = btlSoundCreateChannelCuePacket(0xc, 2, 9);
                packet->waitType = 4;
                packet->parentUID = animPacket->uid;
                packet->preUpdateDelay = recoverAnim > 8 ? recoverAnim - 8 : 0;
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                effectUnit = action->unit;
                packet = btlFormationCreatePacket(gBtl->effectFormations[0x35], effectUnit, effectUnit, 1, 0);
                packet->waitType = 4;
                packet->parentUID = animPacket->uid;
                packet->preUpdateDelay = recoverAnim;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                effectUnit = action->unit;
                packet = btlFormationCreatePacket(gBtl->effectFormations[0x33], effectUnit, effectUnit, 1, 0);
                packet->waitType = 4;
                packet->parentUID = animPacket->uid;
                packet->preUpdateDelay = recoverDelay;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                btlTargetResultReset(&scratch);
                scratch.statusFlags = 0x100000;
                packet = btlTargetCreateResultPacket(action, action, &scratch, 1, 1);
                packet->waitType = 4;
                packet->parentUID = animPacket->uid;
                packet->preUpdateDelay = mainDelay - (mainDelay >> 2);
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                if (action->unit->genus == UNIT_GENUS_EC && combo == 0) {
                    BtlPacket* voicePacket;

                    voicePacket = btlSoundCreateRecordRequestPacket(targetAction, BTLSOUND_EVENT_MISS, 0, 0, 0);
                    voicePacket->waitType = 4;
                    voicePacket->parentUID = packet->uid;
                    voicePacket->actionUID = actionUID;
                    btlPacketRegister(voicePacket, BTLPACKET_TYPE_1);
                }
                packet = btlPacketCreatePostUpdatePacket();
                packet->waitType = 5;
                packet->parentUID = animPacket->uid;
                packet->preUpdateDelay = mainDelay;
                packet->postUpdateDelay = 0xc;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                if (combo == 0) {
                    BtlPacket* voicePacket;

                    voicePacket = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ATTACK_START, 0, 0, 0);
                    voicePacket->waitType = 4;
                    voicePacket->parentUID = packet->uid;
                    btlPacketRegister(voicePacket, BTLPACKET_TYPE_1);
                }
                gBtl->flags = gBtl->flags | BTL_FLAG_RESET_PENDING;
                gBtl->pendingResetFlags = gBtl->pendingResetFlags | (BTL_RESET_UNIT_IDLE | BTL_RESET_FORMATION | BTL_RESET_CAMERA | BTL_RESET_CROSSFADE);
            }
            for (part = 0; part < partCount; part++) {
                damageAnim = targetAction->results[resultIndex].reactionAnimId;
                switch (damageAnim) {
                case 8:
                case BTLUNIT_ANIM_DEAD:
                    if (hit != hitCount - 1 || part != partCount - 1) {
                        damageAnim = 2;
                    }
                    break;
                }
                hitPacket = btlUnitCreateAnimPacket(hitAction->unit, damageAnim, 0, 1.0f, 0);
                hitPacket->waitType = 4;
                hitPacket->parentUID = animPacket->uid;
                switch (damageAnim) {
                case 0x16:
                case -3:
                    hitPacket->preUpdateDelay = hitDuration > 6 ? hitDuration - 6 : 0;
                    break;
                default:
                    hitPacket->preUpdateDelay = hitDuration;
                    break;
                }
                if (targetAction->resolution.repelled != 0) {
                    hitPacket->preUpdateDelay += 5;
                }
                hitPacket->actionUID = actionUID;
                btlPacketRegister(hitPacket, BTLPACKET_TYPE_1);
                hitUID = hitPacket->uid;
                if (resultIndex == 0 && hit == 0 && part == 0) {
                    firstHitUID = hitUID;
                }
                if ((targetAction->resolution.hitOutcome & BTL_HIT_OUTCOME_MISS) && !(targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_ATTACKER_STUMBLES) && combo == 0) {
                    packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ATTACK_MISS, 0, 0, 0);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
                if (part != partCount - 1 || hit != hitCount - 1) {
                    if (gBtl->flags & BTL_FLAG_APPLY_HP_SP) {
                        damageAcc += damagePerHit / (f32)partCount;
                    }
                    packet = btlPacketCreateUnitCounter(hitAction->unit, 0, damageAcc);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                }
                if (targetAction->resolution.repelled != 0) {
                    formation = btlBossGetAttackFormation(targetAction);
                    if (formation == NULL) {
                        formation = gBtl->effectFormations[0x1a];
                    }
                    packet = btlFormationCreatePacket(formation, action->unit, targetAction->unit, 1, 0);
                    packet->waitType = 4;
                    packet->parentUID = animPacket->uid;
                    packet->preUpdateDelay = hitDuration;
                    packet->preUpdateDelay += 5;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    packet = btlSoundCreateChannelCuePacket(0xd, 2, 6);
                    packet->waitType = 4;
                    packet->parentUID = animPacket->uid;
                    packet->preUpdateDelay = hitDuration;
                    packet->preUpdateDelay += 5;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
                if (targetAction->resolution.hitOutcome == BTL_HIT_OUTCOME_ABSORB) {
                    packet = btlFormationCreatePacket(gBtl->effectFormations[0x1b], action->unit, hitAction->unit, 1, 0);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    packet = btlSoundCreateChannelCuePacket(0xc, 2, 7);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    resultDelay = 0xa;
                }
                if (cueGroup >= 0 && cueId >= 0) {
                    packet = btlSoundCreateChannelCuePacket(0xc, cueGroup, cueId);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    cueGroup = -1;
                    cueId = -1;
                }
                if (reaction != 0) {
                    if ((knockdown == 1 || critical == 1) && hitCount == hitCountAlt && part == partCount - 1 && hit == hitCount - 1) {
                        packet = btlFormationCreatePacket(gBtl->effectFormations[0xd], action->unit, hitAction->unit, 1, 0);
                        packet->waitType = 5;
                        packet->parentUID = hitPacket->uid;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                    } else if (hitCount > 1 && (hit != 0 || part != 0)) {
                        packet = btlFormationCreatePacket(gBtl->effectFormations[0xc], action->unit, hitAction->unit, 1, 0);
                        packet->waitType = 5;
                        packet->parentUID = hitPacket->uid;
                        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                        if (knockdown != 1 && critical != 1) {
                            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ATTACKCOMB);
                            packet->waitType = 5;
                            packet->parentUID = hitPacket->uid;
                            btlPacketRegister(packet, BTLPACKET_TYPE_0);
                        }
                    }
                    packet = btlFormationCreatePacket(gBtl->effectFormations[hitForm], action->unit, hitAction->unit, 1, 0);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                    if (actionUnit->genus == UNIT_GENUS_PC) {
                        unitCueGroup = 0;
                        unitCue = 0;
                        switch (actionUnit->charId) {
                        case PC_MITSURU:
                            if (hit == 2 && part == partCount - 1) {
                                unitCue = 4;
                            }
                            break;
                        case PC_KEN:
                            if (hit == 1 && part == partCount - 1) {
                                unitCue = 4;
                            }
                            break;
                        case PC_SHINJIRO_OR_METIS:
                            if (hit == 1 && part == partCount - 1) {
                                unitCue = 4;
                            }
                            break;
                        }
                        if (unitCue == 0) {
                            /* Index by equipment ID, not held weapon type. A negative sequence skips the cue.
                             * See hit-cues in docs/bindings.md. */
                            unitCue = gBtlWeaponHitCues[datCalcGetWeaponId(actionUnit->datUnit, actionUnit->charId) & 0xffff];
                        }
                    } else {
                        unitCueGroup = 0;
                        unitCue = 0;
                    }
                    if (unitCueGroup >= 0 && unitCue >= 0) {
                        packet = btlSoundCreateChannelCuePacket(0xa, unitCueGroup, unitCue);
                        packet->waitType = 5;
                        packet->parentUID = hitPacket->uid;
                        btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    }
                    packet = btlFormationCreatePacket(gBtl->effectFormations[0xa], action->unit, hitAction->unit, 1, 0);
                    packet->waitType = 5;
                    packet->parentUID = hitPacket->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                    if (hit == hitCount - 1 && part == partCount - 1 && (targetAction->resolution.hitKind & (BTL_HIT_KIND_CRITICAL | BTL_HIT_KIND_WEAK))) {
                        packet = btlFormationCreatePacket(gBtl->effectFormations[critForm], action->unit, hitAction->unit, 1, 0);
                        packet->waitType = 5;
                        packet->parentUID = hitPacket->uid;
                        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                        packet = btlSoundCreateChannelCuePacket(0xc, 0, 9);
                        packet->waitType = 5;
                        packet->parentUID = hitPacket->uid;
                        btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    }
                    if (part == partCount - 1 && hit == hitCount - 1) {
                        formIndexA = -1;
                        if (targetAction->resolution.hitKind & (BTL_HIT_KIND_CRITICAL | BTL_HIT_KIND_WEAK)) {
                            formIndexA = critFinishForm;
                        } else if (hitCount > 1 || (action->unit->genus == UNIT_GENUS_PC && btlActionUsesRangedAttack(action) != 0)) {
                            formIndexA = finishForm;
                        }
                        if (formIndexA >= 0) {
                            packet = btlFormationCreatePacket(gBtl->effectFormations[formIndexA], action->unit, hitAction->unit, 1, 0);
                            packet->waitType = 5;
                            packet->parentUID = hitPacket->uid;
                            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                        }
                    }
                }
                packet = btlUnitCreateRotateTowardUnitPacket(targetAction->unit, action->unit, BTLUNIT_ROTATE_FLAG_SNAP);
                packet->waitType = 5;
                packet->parentUID = hitUID;
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                if (part != partCount - 1) {
                    if (hitTiming != NULL) {
                        partDuration = hitTiming[part + 1] - hitTiming[part];
                    } else {
                        partDuration = hitFrames;
                    }
                    if (timeScale != 1.0f) {
                        partDuration = (f32)partDuration / timeScale;
                    }
                    hitDuration += partDuration;
                    if (partDuration < hitDelay) {
                        hitDelay -= partDuration;
                    } else {
                        hitDelay = 0;
                    }
                }
            }
        }
        if ((targetAction->results[resultIndex].statusFlags & UNIT_BADSTATUS_DOWN) && combo == 0) {
            BtlPacket* recoverPacket;

            recoverPacket = btlUnitCreateBackstepPacket(hitAction->unit, 0x10);
            recoverPacket->waitType = 5;
            recoverPacket->parentUID = hitUID;
            recoverPacket->preUpdateDelay = 1;
            recoverPacket->postUpdateDelay = 0xc;
            recoverPacket->actionUID = actionUID;
            btlPacketRegister(recoverPacket, BTLPACKET_TYPE_1);
            if (targetAction->resolution.lethalResult == 0) {
                effectUnit = hitAction->unit;
                packet = btlFormationCreatePacket(gBtl->effectFormations[0x34], effectUnit, effectUnit, 1, 0);
                packet->waitType = 5;
                packet->parentUID = recoverPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            }
            packet = btlUnitCreateWaitIdleAnimPacket(hitAction->unit);
            packet->waitType = 5;
            packet->parentUID = recoverPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        packet = btlTargetCreateResultPacket(action, hitAction, &targetAction->results[resultIndex], targetAction->resolution.hitOutcome, targetAction->resolution.hitKind);
        packet->waitType = 5;
        packet->parentUID = hitUID;
        packet->preUpdateDelay = resultDelay;
        packet->postUpdateDelay = hitDelay;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlTargetCreateBuffClearPacket(targetAction);
        packet->waitType = 5;
        packet->parentUID = hitUID;
        packet->preUpdateDelay = resultDelay;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        if (resultIndex == resultCount - 1) {
            packet = btlTargetCreateBuffClearPacket(action);
            packet->waitType = 5;
            packet->parentUID = hitUID;
            packet->preUpdateDelay = resultDelay;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        if (resultIndex == 0 && !(action->flags & BTLACTION_FLAG_QUEUED_TURN)) {
            packet = btlTargetCreateOneMoreCountPacket(action, action->resolution.resultFlags);
            packet->waitType = 5;
            packet->parentUID = hitUID;
            packet->preUpdateDelay = resultDelay;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        if (resultIndex == resultCount - 1) {
            if (action->resolution.messageId != 0) {
                packet = btlPacketCreateCastMessage(action->unit, action->resolution.messageId);
                packet->waitType = 5;
                packet->parentUID = hitUID;
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            } else if (targetAction->resolution.messageId != 0) {
                packet = btlPacketCreateCastMessage(targetAction->unit, targetAction->resolution.messageId);
                packet->waitType = 5;
                packet->parentUID = hitUID;
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
        }
        packet = btlFormationCreate050aPacket(action->unit, hitAction->unit, action->target.specificId, targetAction->resolution.hitOutcome,
                               targetAction->resolution.hitKind, 0, 1, &targetAction->results[resultIndex]);
        packet->waitType = 5;
        packet->parentUID = hitPacket->uid;
        packet->preUpdateDelay = resultDelay;
        packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        if (resultIndex == 0 && targetAction->results[resultIndex].hpDelta != 0) {
            packet = btlPacketCreateUnitCounter(hitAction->unit, 0, 0);
            packet->waitType = 5;
            packet->parentUID = hitPacket->uid;
            packet->preUpdateDelay = resultDelay;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        }
        if (combo == 0 && hitAction->unit->genus == UNIT_GENUS_EC) {
            if (counter > 0) {
                if (action->unit->genus == UNIT_GENUS_PC) {
                    survivors = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
                    if (action->oneMoreCount > 0 || action->unit->charId == PC_HERO || datCalcRand(DATCALC_RAND_PERCENT) >= 50 ||
                        btlActionCounterEndsFormation(action, survivors, counter) != 0) {
                        packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ENEMIES_LEFT, counter, 0, 0);
                        packet->waitType = 5;
                        packet->parentUID = hitUID;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    } else {
                        packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ENEMIES_LEFT, counter, 0, 0);
                        packet->waitType = 5;
                        packet->parentUID = hitUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    }
                }
            } else if (targetAction->results[resultIndex].statusFlags & UNIT_BADSTATUS_DOWN) {
                packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_KNOCK_DOWN, targetAction->resolution.hitKind, 0, 0);
                packet->waitType = 5;
                packet->parentUID = hitUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            } else if (counter == 0) {
                if (btlActionDamagesUnblocked(action) != 0) {
                    packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_HIT_LANDED, 0, 0, 0);
                    packet->waitType = 5;
                    packet->parentUID = hitUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                } else if (btlActionAnyTargetNullifiedAbsorbedOrRepelled(action) == 1 && btlActionAnyTargetRepelled(action) == 0) {
                    packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_HIT_BLOCKED, datCalcGetSkillAttribute(action->unit->datUnit, action->target.specificId), 0, 0);
                    packet->waitType = 5;
                    packet->parentUID = hitUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
            }
        }
        if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_CLEAR_DOWN) {
            btlTargetResultReset(&scratch);
            scratch.clearStatusFlags = 0x100000;
            packet = btlTargetCreateResultPacket(targetAction, targetAction, &scratch, 1, 1);
            packet->waitType = 4;
            packet->parentUID = firstHitUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_ANIMATE_CLEAR_DOWN) {
                packet = btlUnitCreateAnimPacket(targetAction->unit, BTLUNIT_ANIM_GET_UP, 0, 1.0f, 0);
                packet->waitType = 4;
                packet->parentUID = firstHitUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                packet = btlUnitCreateWaitIdleAnimPacket(targetAction->unit);
                packet->waitType = 4;
                packet->parentUID = firstHitUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
        }
    }
    if (btlActionShouldTickPoison(action) != 0) {
        btlActionSetState(action, BTLACTION_STATE_BADDMG);
        return;
    }
    switch (action->target.commandId) {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_ITEM:
    case BTL_COMMAND_SKILL:
        state = BTLACTION_STATE_PACKET;
        break;
    default:
        state = BTLACTION_STATE_PACKET;
        break;
    }
    btlActionSetState(action, state);
}
#pragma pop
// FUN_00290bd0
void btlActionInitStateSkill(BtlAction* action)
{
    (void)action;
}


/* This skill path keeps the u32 argument live; other callers intentionally use u16. */


/* Skill state externs. */
extern BtlPacket* btlUnitCreateAnimBlendPacket(BtlUnit* unit, s32 first, s32 second, f32 speed);
extern BtlPacket* btlUnitCreateResReleasePacket(BtlUnit* unit);
extern BtlPacket* btlUnitCreateShowWeaponsPacket(BtlUnit* unit);
extern BtlPacket* btlUnitCreateHideWeaponsPacket(BtlUnit* unit);
extern s32 func_002b9640(u8* resultCount);
extern BtlPacket* btlTargetCreateCommandCostPacket(BtlAction* action);
/* Old-style on purpose: btlTargetGetGenusMask (btlTarget.c, u16) has no header prototype yet because btlCamera.c's
 * btlCameraSkillExecEcBuildGroupFrames needs the wider return view (retail masks only after its if/else join). */
extern u16 btlTargetGetGenusMask();
extern struct BtlFormationState* btlBossGetSkillFormation(BtlAction* action);
/* Typed port of the whole skill state (cast, weapon and persona variants, per-target packet chains, the voice selection and the
 * survive-at-1-HP tail).
 * measured: btlActionUpdateStateSkill opt_lifetimes on 1696 -> 0 (each packet keeps its own register), opt_loop_invariants on 447 -> 0. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00290BE0
void btlActionUpdateStateSkill(BtlAction* action)
{
    struct BtlFormationState* castFormation[3];
    BtlTargetResult scratch;
    s32 buildup;
    char buffer[0x80];
    RwV3d lookPoint;
    BtlPacket* leadPacket;
    s16 castDelay;
    u16 mode2;
    u16 hitSpacing;
    struct BtlFormationState* formation2;
    u16 state;
    BtlPacketUpdateFunc gateCallback;
    BtlAction* targetAction;
    f32 distance;
    u16 kind;
    BtlPacket* packet2;
    u64 parentUID;
    BtlAction* firstTarget;
    BtlUnit* personaUnit;
    s32 rollIndex;
    BtlPacket* effectPacket;
    BtlPacket* soundPacket;
    BtlPacket* cameraPacket;
    s32 guardFlag;
    BtlAction* hitAction;
    BtlPacket* contactPacket;
    BtlPacket* tailPacket;
    BtlPacket* modelPacket;
    BtlPacket* rowPacket;
    s32 work;
    struct BtlFormationState* formation;
    u64 personaUID;
    u64 castUID;
    u64 hitUID;
    u64 leadUID;
    u64 chainUID;
    s32 cameraState;
    s16 animId;
    s8 actorKind;
    s16 hitStepDelay;
    s16 resultDelay;
    s16 maxDelay;
    s32 weaponAnim;
    s16 cutInVoice;
    s32 waitFrames;
    BtlPacket* cutInEffect;
    s32 counter;
    s32 downCount;
    u16 targetIndex;
    u32 seValue;
    BtlPacket* formPacket;
    u16 resultIndex;
    u16 resultCount;
    u16 resultDelay2;
    u16 hitAccum;
    s16 skillId;
    u16 playedMask;
    u16 mode;
    s32 animMode;
    u16 pose;
    s32 hasCharge;
    s32 usesWeapon;
    u16 mask;
    s32 delay;
    s32 skillFlag;
    s16 selfDelay;
    s32 hasTarget;
    s32 forceCamera;
    s32 hitFlag20;
    s32 weaponFlag;
    u32 seCount;
    s32 stepFrames;
    s32 totalFrames;
    BtlPacket* cutInPacket;
    s32 noWeapon;
    s32 hitFlag40;
    u64 actionUID;
    s32 lastFlag;
    s32 revive;
    s32 formationFlags;
    s32 skillClass;
    BtlUnit* unit;
    u64 chargeUID;
    u64 waitUID;
    s32 isMagic;
    s32 isItemCommand;
    BtlPacket* packet;
    s16 blendFrames;
    s32 survivors;


    unit = action->unit;
    actorKind = unit->genus;
    personaUnit = unit->personaUnit;
    /* s16: retail keeps it in $s7 from an lh and passes it unnarrowed to s16 parameters (btlSkillIsPhysical), masking it only for
     * u16 ones (btlFormationCreatePlacePersonaPacket). */
    skillId = action->target.specificId;
    firstTarget = action->target.targetedActions[0];
    castUID = 0;
    chainUID = 0;
    counter = 0;
    downCount = 0;
    playedMask = 0;
    resultDelay = 0;
    waitFrames = 0;
    hasCharge = 0;
    forceCamera = 0;
    hitFlag20 = 0;
    weaponFlag = 0;
    noWeapon = 0;
    hitFlag40 = 0;
    lastFlag = 0;
    revive = 0;
    pose = 6;
    usesWeapon = (gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_WEAPON) != 0;
    isMagic = (action->activeFlags & BTLACTION_ACTIVE_HAS_PERSONA) != 0 && usesWeapon == 0;
    isItemCommand = action->target.commandId == BTL_COMMAND_ITEM;
    hasTarget = btlActionUsesSingleTargetKind(action);
    skillFlag = btlSkillIsPhysical(skillId);
    /* skillId is the executed ID. Fusion spell classification uses originalSpecificId, saved by
     * btlTargetCalcActionResults before it can replace 0x112 or 0x115 with a random variant. */
    skillClass = datCalcInFusionSpellIdRange(action->target.originalSpecificId);
    contactPacket = NULL;
    actionUID = action->uid;
    btlActionFlushPendingResets(action);
    formation = btlFormationAllocState(1);
    if (action->flags & BTLACTION_FLAG_ASSIST_READY) {
        actorKind = -1;
    }
    mode = 1;
    if (actorKind == 0) {
        unit = action->unit;
        switch (unit->charId) {
        case PC_AIGIS:
        case PC_KOROMARU:
            mode = 0x10;
            break;
        }
        if (btlTargetIsAnswerLeader(unit) != 0 || btlTargetIsAnswerMetis(action->unit) != 0) {
            mode = 0x10;
        }
    } else if (actorKind == 1) {
        switch (action->unit->charId) {
        case CHAR_TAKAYA:
        case CHAR_TAKAYA_110:
        case CHAR_ELIZABETH:
        case CHAR_METIS:
        case CHAR_KOROMARU:
            mode = 0x10;
            break;
        }
    }
    if (actorKind >= 0) {
        if (hasTarget != 0) {
            packet = btlUnitCreateRotateTowardUnitPacket(action->unit, action->target.targetedActions[0]->unit, 0);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        } else if (actorKind == 0) {
            btlUnitGetGroupBounds(btlTargetGetGenusMask(&action->target), 1, &lookPoint, NULL, NULL, 1);
            packet = btlUnitCreateRotatePacket(action->unit, &lookPoint, 0);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        } else if (btlBossIsBossBattleEnemy(action->unit) != 0) {
            btlBossGetPositiveZOffsetPosition(action->unit, &lookPoint);
            packet = btlUnitCreateRotatePacket(action->unit, &lookPoint, 0);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
        packet = btlUnitCreateLookAtUnitPacket(NULL, action->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlUnitCreateLookAtDeactivatePacket(action->unit, 0);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        action->flags |= BTLACTION_FLAG_RESET_LOOKAT_ON_END;
        packet = btlTargetCreateCommandCostPacket(action);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SKIP_RECITE_ANIMATION) {
        delay = 3;
    } else {
        delay = 1;
    }
    castDelay = delay;
    if (isItemCommand == 0) {
        packet = btlEffectCreateSkillNameMessagePacket(action->unit, skillId);
        packet->preUpdateDelay = castDelay;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    } else {
        packet = btlEffectCreateTextMessagePacket(action->unit, action->target.itemId);
        packet->preUpdateDelay = castDelay;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    }
    if (isMagic == 1 && actorKind != -1) {
        if (isItemCommand == 0 && skillClass == 0) {
            if (actorKind == 0) {
                if (!(action->flags & BTLACTION_FLAG_SUPPRESS_CUT_IN_VOICE)) {
                    rollIndex = btlVoiceIsFirstPersonaSummonVoicePending(action->unit->charId);
                    if (btlActionAnyTargetResultHasDownStatus(action) != 0 || rollIndex != 0) {
                        cutInVoice = btlVoiceGetVoiceCharId(action);
                        if (cutInVoice != -1 && (datCalcRand(DATCALC_RAND_PERCENT) < 0x14 || rollIndex != 0)) {
                            hasCharge = 1;
                            action->flags |= BTLACTION_FLAG_SUPPRESS_CUT_IN_VOICE;
                        }
                    }
                }
            } else if (actorKind == 1 && !(action->flags & BTLACTION_FLAG_SUPPRESS_CUT_IN_VOICE)) {
                cutInVoice = btlVoiceGetVoiceCharId(action);
                if (cutInVoice != -1) {
                    hasCharge = 1;
                    action->flags |= BTLACTION_FLAG_SUPPRESS_CUT_IN_VOICE;
                }
            }
            if (btlBossGetSkillFormationSlots(action, &castFormation[0]) == 0) {
                castFormation[0] = gBtl->effectFormations[0x1c];
                castFormation[1] = gBtl->effectFormations[0x1d];
                castFormation[2] = gBtl->effectFormations[0x1e];
            }
            if (btlSkillIsPhysical(skillId) == 0 && btlActionAnyTargetRepelled(action) == 0) {
                mask = btlTargetGetGenusMask(&action->target);
                if (actorKind == 0 && mask == 2) {
                    forceCamera = (effMiscRand(NULL) & 1) != 0;
                } else if (actorKind == 1 && mask == 1) {
                    forceCamera = 1;
                }
            }
            if (btlBossActionIsStationary(action, personaUnit) != 0 || (gBtl->scriptFlags & BTL_SCRIPT_FLAG_FORCE_SKILL_CAMERA_PATH)) {
                forceCamera = 1;
            }
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_FIXED_CAMERA) {
                forceCamera = 1;
                waitFrames = 0xc;
            }
            if (actorKind == 0 && btlActionTargetsMultipleOwnSide(action) != 0 && skillId != SKILL_TRAFURI) {
                lastFlag = 1;
                forceCamera = 1;
                hasCharge = 0;
                packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                gBtl->flags = gBtl->flags | BTL_FLAG_RESET_PENDING;
                gBtl->pendingResetFlags = gBtl->pendingResetFlags | (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
            }
            if (actorKind == 0 && btlActionHealsOtherSameSide(action) != 0) {
                btlPacketRegister(btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_HEAL_OTHER, 0, 0, 0), BTLPACKET_TYPE_1);
            } else if (hasCharge != 0) {
                packet = btlSoundCreateClearCueFlag20Packet(action->unit);
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (actorKind == 1) {
                blendFrames = btlBossGetEnemySkillLeadBlendFrames(action->unit);
                if (blendFrames == -1) {
                    blendFrames = 6;
                }
            } else {
                blendFrames = 6;
            }
            leadPacket = btlUnitCreateAnimPacket(action->unit, BTLUNIT_ANIM_CAST_START, blendFrames, 1.0f, BTLUNIT_ANIM_MODE_ONCE_THEN_13);
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            leadUID = leadPacket->uid;
            if (actorKind == 0) {
                packet = btlUnitCreateHideWeaponsPacket(action->unit);
                packet->waitType = 4;
                packet->parentUID = leadUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                packet = btlUnitCreateShowWeaponsPacket(action->unit);
                packet->waitType = 4;
                packet->parentUID = leadUID;
                packet->preUpdateDelay = 6;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            stepFrames = btlUnitGetModelAnimFrameCount(action->unit, BTLUNIT_ANIM_CAST_START, 1.0f) + 6;
            if (actorKind == 0) {
                cameraState = 0x10;
            } else {
                cameraState = 0x11;
            }
            packet = btlCameraCreateSetStatePacket(action, cameraState);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            hitUID = packet->uid;
            if (hasCharge != 0) {
                packet = btlVoiceCreatePerEfect0Packet(cutInVoice, personaUnit->charId);
                packet->waitType = 4;
                packet->parentUID = leadUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                cutInPacket = btlVoiceCreatePerEfect0PlayPacket();
                cutInPacket->waitType = 4;
                cutInPacket->parentUID = packet->uid;
                cutInPacket->actionUID = actionUID;
                btlPacketRegister(cutInPacket, BTLPACKET_TYPE_1);
                packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_PERSONA_SUMMON, personaUnit->charId, 0, 0);
                packet->waitType = 5;
                packet->parentUID = cutInPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                packet = btlSoundCreateChannelCuePacket(0xa, 2, 0x12);
                packet->waitType = 5;
                packet->parentUID = cutInPacket->uid;
                packet->preUpdateDelay = 5;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                packet = btlSoundCreateSetCueFlag20Packet(action->unit);
                packet->waitType = 4;
                packet->parentUID = cutInPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                leadUID = cutInPacket->uid;
                chainUID = leadUID;
                stepFrames = 0;
                packet = btlVoiceCreatePerEfect0EndPacket();
                packet->waitType = 4;
                packet->parentUID = leadUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            packet = btlFormationCreateStepPacket(action, (action->flags & BTLACTION_FLAG_SKIP_APPROACH) != 0, 1);
            packet->waitType = 4;
            packet->parentUID = leadUID;
            packet->preUpdateDelay = stepFrames - (stepFrames >> 3);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            castUID = packet->uid;
            if (hasTarget != 0) {
                hitAction = action->target.targetedActions[0];
            } else {
                hitAction = NULL;
            }
            packet = btlFormationCreatePlacePersonaPacket(personaUnit, action, hitAction, skillId);
            packet->waitType = 5;
            packet->parentUID = castUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            if (hasCharge != 0) {
                modelPacket = btlUnitCreateModelPacket(personaUnit, personaUnit->charId,
                    (BTLUNIT_MODEL_LOAD_SPECIAL_TRANSPARENCY | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
                    BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST));
                modelPacket->waitType = 5;
                modelPacket->parentUID = chainUID;
                modelPacket->postUpdateWaits[0].type = 5;
                modelPacket->postUpdateWaits[0].value = castUID;
            } else {
                modelPacket = btlUnitCreateModelPacket(personaUnit, personaUnit->charId, 0xd);
                modelPacket->preUpdateDelay = stepFrames;
            }
            modelPacket->actionUID = actionUID;
            btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
            packet = btlPacketCreatePostUpdatePacket();
            packet->waitType = 4;
            packet->parentUID = modelPacket->uid;
            packet->preUpdateDelay = 0xc;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlFormationCreateSelfEffectPacket(castFormation[0], action->unit, 0, packet->uid, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateChannelCuePacket(0xa, 2, 0);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            unit = action->unit;
            animId = btlSkillGetPersonaAnimAndPlacementKind(unit->personaUnit, unit, skillId, hasTarget);
            weaponAnim = btlUnitGetAnimFrameCount(action->unit->personaUnit, animId, 1.0f);
            pose = btlUnitGetAnimBlendFrames(action->unit, 0xf);
            parentUID = modelPacket->uid;
            buildup = weaponAnim + 0x12;
            if (waitFrames < buildup) {
                totalFrames = buildup - waitFrames;
            } else {
                totalFrames = 0;
            }
            packet = btlUnitCreateAnimPacket(action->unit, 0xe, 0, 1.0f, BTLUNIT_ANIM_MODE_ONCE_THEN_15);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            work = btlUnitGetAnimFrameCount(action->unit, 0xe, 1.0f);
            packet = btlFormationCreateSelfEffectPacket(castFormation[1], action->unit, 0, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->preUpdateDelay = work;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateChannelCuePacket(0xc, 2, mode);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->preUpdateDelay = work;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlFormationCreateSelfEffectPacket(castFormation[2], action->unit, 0, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateChannelCuePacket(0xd, 2, 2);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlUnitCreateColorFadePacket(action->unit, 0xff808080, 0, 0xc, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            leadPacket = btlUnitCreateAnimPacket(personaUnit, animId, 0, 1.0f, 2);
            leadPacket->waitType = 4;
            leadPacket->parentUID = parentUID;
            leadPacket->preUpdateDelay = 0xf;
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            packet = btlUnitCreateColorFadePacket(personaUnit, btlUnitGetPersonaAlphaColor(personaUnit), 8, 0, BTLUNIT_COLORFADE_PARALLEL_3, 1);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (forceCamera == 1 && lastFlag == 0 && !(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SKIP_DEFAULT_SKILL_CAMERA)) {
                if (actorKind == 0) {
                    cameraState = 0x15;
                } else {
                    cameraState = 0x16;
                }
                packet = btlCameraCreateSetStatePacket(action, cameraState);
                packet->waitType = 4;
                packet->parentUID = leadPacket->uid;
                packet->preUpdateDelay = weaponAnim >= waitFrames ? weaponAnim - waitFrames : 0;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            personaUID = leadPacket->uid;
        } else if (isItemCommand == 0 && skillClass == 1) {
            leadPacket = btlUnitCreateAnimPacket(action->unit, BTLUNIT_ANIM_CAST_START, 6, 1.0f, BTLUNIT_ANIM_MODE_ONCE_THEN_13);
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            parentUID = leadPacket->uid;
            work = btlUnitGetModelAnimFrameCount(action->unit, BTLUNIT_ANIM_CAST_START, 1.0f);
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLRECITE_P);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            hitUID = packet->uid;
            cutInPacket = btlVoiceCreateMixRaidPacket(action->unit->charId, action->target.originalSpecificId);
            cutInPacket->waitType = 4;
            cutInPacket->parentUID = parentUID;
            cutInPacket->preUpdateDelay = work + 6;
            cutInPacket->actionUID = actionUID;
            btlPacketRegister(cutInPacket, BTLPACKET_TYPE_1);
            cutInEffect = btlVoiceCreateMixRaidPlayPacket();
            cutInEffect->waitType = 4;
            cutInEffect->parentUID = cutInPacket->uid;
            cutInEffect->preUpdateDelay = 0x17;
            cutInEffect->actionUID = actionUID;
            btlPacketRegister(cutInEffect, BTLPACKET_TYPE_1);
            packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "SK_FLASH.ADX");
            packet->waitType = 5;
            packet->parentUID = cutInEffect->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (action->target.originalSpecificId != SKILL_SHADOW_HOUND && action->target.originalSpecificId != SKILL_BEST_FRIENDS &&
                action->target.originalSpecificId != SKILL_CADENZA && action->target.originalSpecificId != SKILL_VALHALLA &&
                action->target.originalSpecificId != SKILL_INFINITY) {
                sprintf(buffer, "SK_%03X.ADX", action->target.originalSpecificId);
                packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, buffer);
                packet->waitType = 0xa;
                packet->waitPacketId = 0x400;
                packet->preUpdateWait.type = 0xa;
                packet->preUpdateWait.packetId = 0x903;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            chainUID = cutInPacket->uid;
            hasCharge = 1;
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SELECT_CAST_ANIM_24) {
                animMode = 2;
                animId = 0x18;
            } else {
                animMode = 2;
                animId = 0x19;
            }
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_FUSION_TARGET_STAGING) {
                revive = btlActionTargetsMultipleOwnSide(action);
                if (revive != 0) {
                    lastFlag = 1;
                }
                packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                gBtl->flags = gBtl->flags | BTL_FLAG_RESET_PENDING;
                gBtl->pendingResetFlags = gBtl->pendingResetFlags | (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
            }
            packet = btlUnitCreateAnimPacket(action->unit, 0x17, 0, 1.0f, animMode);
            packet->waitType = 4;
            packet->parentUID = chainUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet2 = btlPacketCreatePostUpdatePacket();
            packet2->waitType = 4;
            packet2->parentUID = packet->uid;
            packet2->preUpdateDelay = 0xc;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_1);
            packet2 = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x1c], action->unit, 0, packet2->uid, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_3D);
            packet2 = btlSoundCreateChannelCuePacket(0xa, 2, 0);
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_1);
            packet2 = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x1d], action->unit, 0, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet2->waitType = 4;
            packet2->parentUID = packet->uid;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_3D);
            packet2 = btlSoundCreateChannelCuePacket(0xc, 2, mode);
            packet2->waitType = 4;
            packet2->parentUID = packet->uid;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_1);
            packet2 = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x1e], action->unit, 0, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet2->waitType = 4;
            packet2->parentUID = packet->uid;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_3D);
            packet2 = btlSoundCreateChannelCuePacket(0xd, 2, 2);
            packet2->waitType = 4;
            packet2->parentUID = packet->uid;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_1);
            leadPacket = btlUnitCreateAnimPacket(action->unit, animId, 0, 1.0f, 2);
            leadPacket->waitType = 4;
            /* The btlVoiceCreateMixRaidPlayPacket packet, not the btlVoiceCreateMixRaidPacket one: 0x00292004 reads 0x58 of $s2 (set at 0x00291c44). */
            leadPacket->parentUID = cutInEffect->uid;
            leadPacket->preUpdateDelay = btlUnitGetModelAnimFrameCount(action->unit, 0x17, 1.0f);
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            parentUID = leadPacket->uid;
            totalFrames = 0;
            totalFrames += btlUnitGetAnimFrameCount(action->unit, animId, 1.0f);
            packet = btlPacketCreatePostUpdatePacket();
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = 0xc;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x1c], action->unit, 0, packet->uid, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->waitType = 4;
            packet->parentUID = chainUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateChannelCuePacket(0xa, 2, 0);
            packet->waitType = 4;
            packet->parentUID = chainUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x3a], action->unit, 0, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = 0;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateChannelCuePacket(0xe, 2, 3);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = 0;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlUnitCreateColorFadePacket(action->unit, 0xff808080, 0, 0xc, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if ((gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_FUSION_TARGET_STAGING) && revive == 0) {
                firstTarget = action->target.targetedActions[0];
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLEXEC_PC);
                packet->waitType = 4;
                packet->parentUID = parentUID;
                packet->preUpdateDelay = totalFrames;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
                packet = btlUnitCreateRotateTowardUnitPacket(firstTarget->unit, action->unit, BTLUNIT_ROTATE_FLAG_SNAP);
                packet->waitType = 4;
                packet->parentUID = parentUID;
                packet->preUpdateDelay = totalFrames;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            castUID = leadPacket->uid;
        } else if (isItemCommand == 1 && skillClass == 0) {
            if (actorKind == 0 && btlActionTargetsMultipleOwnSide(action) != 0 && skillId != SKILL_TRAFURI) {
                lastFlag = 1;
                forceCamera = 1;
                packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                gBtl->flags = gBtl->flags | BTL_FLAG_RESET_PENDING;
                gBtl->pendingResetFlags = gBtl->pendingResetFlags | (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
            }
            leadPacket = btlUnitCreateAnimPacket(action->unit, 0x15, 6, 1.0f, 0);
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            hitUID = leadPacket->uid;
            parentUID = 0;
            totalFrames = btlUnitGetModelAnimFrameCount(action->unit, 0x15, 1.0f) + 6;
            if (!(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SKIP_DEFAULT_SKILL_CAMERA)) {
                if (btlActionUsesSingleTargetKind(action) == 1) {
                    packet = btlFormationCreateStepPacket(action, 0, 1);
                    packet->waitType = 4;
                    packet->parentUID = leadPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                }
                if (forceCamera == 0) {
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLEXEC_PC);
                    packet->waitType = 4;
                    packet->parentUID = leadPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                } else {
                    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLEXEC_ONE);
                    packet->waitType = 4;
                    packet->parentUID = leadPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                }
            }
            /* Through the scratch local: retail computes $a2 (0x0029247c) before it loads gBtl (0x00292480). */
            work = totalFrames + 6;
            packet = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x38], action->unit, work, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    } else if (isMagic == 0 && actorKind != -1) {
        weaponFlag = 1;
        if (usesWeapon == 1 || btlSkillIsPhysical(skillId) != 0) {
            if (usesWeapon == 1 || (animId = btlBossGetCommandAnimationOverride(action->unit, skillId)) == -1) {
                animId = 4;
            }
            mode2 = 2;
        } else {
            animId = btlBossGetCommandAnimationOverride(action->unit, skillId);
            if (animId == -1) {
                animId = 7;
            }
            mode2 = 3;
        }
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC && (gBtlEnemyActorRecordTable[unit->charId].modelFlags & 1)) {
            mode2 = 0;
            noWeapon = 1;
            weaponFlag = 0;
        }
        if (!(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SKIP_RECITE_ANIMATION)) {
            leadPacket = btlUnitCreateAnimPacket(unit, animId, 6, 1.0f, mode2);
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLRECITE_E);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        } else {
            leadPacket = btlPacketCreatePostUpdatePacket();
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
        }
        hitUID = leadPacket->uid;
        parentUID = 0;
        totalFrames = btlUnitGetAnimFrameCount(action->unit, animId, 1.0f) + 6;
        if (!(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SKIP_DEFAULT_SKILL_CAMERA)) {
            packet = btlFormationCreateStepPacket(action, (action->flags & BTLACTION_FLAG_SKIP_APPROACH) != 0, 1);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = totalFrames > 0xc ? totalFrames - 0xc : 0;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            castUID = packet->uid;
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLEXEC_EC);
            packet->waitType = 4;
            packet->parentUID = castUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
        if (usesWeapon == 0) {
            formation2 = btlBossGetSkillFormation(action);
            if (formation2 == NULL) {
                formation2 = gBtl->effectFormations[0x21];
            }
            packet = btlFormationCreateSelfEffectPacket(formation2, action->unit, totalFrames + 6, 0, BTLFORMATION_WORK_FOLLOW_SOURCE);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateChannelCuePacket(0xa, 2, 5);
            packet->waitType = 4;
            packet->parentUID = leadPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    } else {
        hitUID = 0;
        parentUID = 0;
        totalFrames = 0;
        if (action->flags & BTLACTION_FLAG_ASSIST_READY) {
            packet = btlVoiceCreatePerEfect0Packet(6, datPersonaGetByPcId(PC_FUUKA)->id);
            packet->waitType = 4;
            /* Retail bug: leadUID is only assigned in the persona arms, so the cut-in packet gets a stale parent uid here.
             * 0x00292838 stores $s3 unextended (sd $s3,8($v0): a u64 local, not the packet pointer), and this block is entered
             * only from 0x002924c8/0x002924d4, reached from 0x00291048/0x00291054 before $s3's first definition at 0x002913dc. */
            packet->parentUID = leadUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            cutInPacket = btlVoiceCreatePerEfect0PlayPacket();
            cutInPacket->waitType = 4;
            cutInPacket->parentUID = packet->uid;
            cutInPacket->actionUID = actionUID;
            btlPacketRegister(cutInPacket, BTLPACKET_TYPE_1);
            packet = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "SK_145.ADX");
            packet->waitType = 5;
            packet->parentUID = cutInPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            parentUID = cutInPacket->uid;
            packet = btlVoiceCreatePerEfect0EndPacket();
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ASSIST);
            packet->waitType = 4;
            packet->parentUID = parentUID;
            packet->preUpdateDelay = 4;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            lastFlag = 1;
            packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            gBtl->flags = gBtl->flags | BTL_FLAG_RESET_PENDING;
            gBtl->pendingResetFlags = gBtl->pendingResetFlags | (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
        } else {
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ALL);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
    }
    btlMainGetCommandFieldColors(skillId, &seValue, &seCount);
    packet = btlMainCreateColorLerpPacket(seValue, seCount, 0x10);
    packet->waitType = 4;
    packet->parentUID = hitUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    /* The colour reuses the scratch local: retail homes it at 0x1fc, below every other spilled local, the slot of a later live
     * range of an already used variable (slots follow the live-range numbering). */
    work = btlMainGetCommandLightColor(skillId);
    btlMainGetCommandCharColors(skillId, &seValue, &seCount);
    packet = btlMainCreateColorWorkPacket(work, seValue, seCount, 0x10, (gBtlCommandRecords[skillId].flags & 2) ? 1 : 0);
    packet->waitType = 4;
    packet->parentUID = hitUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(skillId), 0x10);
    packet->waitType = 4;
    packet->parentUID = hitUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateOtherUnitsFadeOutPacket(action, skillId, 8);
    packet->waitType = 4;
    packet->parentUID = hitUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    /* btlPacketRegister calls initFunc. The named packet requests the file there in mode 0, or on its first
     * update in mode 1. UID wait 4 passes when the parent leaves the wait-target set, not necessarily when
     * freed. Wait 5 passes if the parent is updating or absent; it is not a completion test. */
    /* specificId names skill/%03X.se. The sound packet loads it into bank slot 2 without playing it. With
     * charge: flags 1, wait type 5 (BTLPACKET_WAIT_PACKET_UID_UPDATING_OR_ABSENT: parent absent or updating) on
     * chainUID. Otherwise: flags 0, wait type 4 (BTLPACKET_WAIT_PACKET_UID_ABSENT) on the effect packet.
     * Cue queue state 0 follows the cast formation packet, state 1 an ordinary hit formation. */
    btlEffectFormatSkillBedPath(skillId, buffer);
    if (hasCharge != 0) {
        packet = btlPacketCreatePostUpdatePacket();
        packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        packet->parentUID = parentUID;
        packet->preUpdateDelay = totalFrames;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        effectPacket = btlFormationCreateNamedPacket(formation, buffer, 1);
        effectPacket->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING_OR_ABSENT;
        effectPacket->parentUID = chainUID;
        effectPacket->postUpdateWaits[0].type = BTLPACKET_WAIT_PACKET_UID_UPDATING_OR_ABSENT;
        effectPacket->postUpdateWaits[0].value = packet->uid;
        effectPacket->actionUID = actionUID;
        btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
        soundPacket = btlSoundCreateSkillSEPacket(skillId, 1);
        soundPacket->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING_OR_ABSENT;
        soundPacket->parentUID = chainUID;
        btlPacketRegister(soundPacket, BTLPACKET_TYPE_1);
    } else {
        effectPacket = btlFormationCreateNamedPacket(formation, buffer, 0);
        effectPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        effectPacket->parentUID = parentUID;
        effectPacket->preUpdateDelay = totalFrames;
        effectPacket->actionUID = actionUID;
        btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
        soundPacket = btlSoundCreateSkillSEPacket(skillId, 0);
        soundPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        soundPacket->parentUID = effectPacket->uid;
        btlPacketRegister(soundPacket, BTLPACKET_TYPE_1);
    }
    if (action->target.targetedCount == 1) {
        unit = firstTarget->unit;
    } else {
        unit = action->unit;
    }
    formPacket = btlFormationCreatePacket(formation, action->unit, unit, 0, 0);
    formPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    formPacket->parentUID = effectPacket->uid;
    formPacket->preUpdateWait.type = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    formPacket->preUpdateWait.value = soundPacket->uid;
    if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_BIND_FORMATION_TO_ACTION) {
        formPacket->actionUID = actionUID;
    }
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    waitUID = formPacket->uid;
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    gateCallback = btlBossSelectActionPacketCallback(skillId);
    if (gateCallback != 0) {
        packet = btlPacketCreateCallbackPacket(gateCallback, action);
        packet->waitType = 5;
        packet->parentUID = formPacket->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    cameraPacket = NULL;
    hitStepDelay = 0x1e;
    hitAccum = 0;
    hitSpacing = btlCommandGetHitSpacing(skillId);
    maxDelay = 0;
    resultDelay2 = 0;
    for (targetIndex = 0; targetIndex < action->target.targetedCount; targetIndex++) {
        targetAction = action->target.targetedActions[targetIndex];
        resultCount = targetAction->resolution.resultCount;
        resultDelay2 = 0;
        /* func_002b9640 (btlFormationGetFlags) reads a BtlFormationDescriptor starting at resultCount, not just
         * that byte. It packs survival, repel, outcome and option bits. Normal side-1 hits and the extra
         * reflected first-target hit add 0x1000. With 0xc00, btlFormationUpdatePacket skips creating formation
         * work but keeps the packet timing and waits. */
        formationFlags = func_002b9640(&targetAction->resolution.resultCount);
        hitAction = targetAction->resolution.repelled != 0 ? action : targetAction;
        if (targetAction->resolution.lethalResult != 0 && action->unit->genus != hitAction->unit->genus) {
            counter += 1;
        }
        if (targetAction->results[resultCount - 1].statusFlags & UNIT_BADSTATUS_DOWN) {
            downCount += 1;
            playedMask |= targetAction->resolution.hitKind;
        }
        unit = hitAction->unit;
        guardFlag = unit->genus == UNIT_GENUS_EC ? !(gBtlPartyRecords[unit->charId].flags & 1) : 1;
        if (targetAction->resolution.lethalResult != 0 || targetAction->resolution.repelled != 0) {
            hitStepDelay = 0x2d;
        }
        packet = btlPacketCreateHpRatio(unit);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        if (targetAction->resolution.hitOutcome != BTL_HIT_OUTCOME_ABSORB && targetAction->resolution.repelled != 1) {
            formPacket = btlFormationCreatePacket(formation, action->unit, hitAction->unit, 1, formationFlags | BTLFORMATION_WORK_REFRESH_AT_DURATION);
            if (cameraPacket == NULL) {
                if (!(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_CHAIN_HIT_FORMATION)) {
                    formPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
                    formPacket->parentUID = effectPacket->uid;
                    formPacket->preUpdateWait.type = BTLPACKET_WAIT_PACKET_UID_ABSENT;
                    formPacket->preUpdateWait.value = soundPacket->uid;
                } else {
                    formPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
                    formPacket->parentUID = waitUID;
                }
                formPacket->preUpdateDelay = hitAccum;
            } else {
                formPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
                formPacket->parentUID = cameraPacket->uid;
            }
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_BIND_FORMATION_TO_ACTION) {
                formPacket->actionUID = actionUID;
            }
            btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateDynamicCuePacket(1);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING_OR_ABSENT;
            packet->parentUID = formPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        } else {
            formPacket = btlFormationCreatePacket(formation, action->unit, hitAction->unit, 1, formationFlags |
                (BTLFORMATION_WORK_SKIP_DRAW | BTLFORMATION_WORK_SKIP_UPDATE));
            formPacket->waitType = 4;
            formPacket->parentUID = effectPacket->uid;
            formPacket->preUpdateWait.type = 4;
            formPacket->preUpdateWait.value = soundPacket->uid;
            formPacket->preUpdateDelay = hitAccum;
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_BIND_FORMATION_TO_ACTION) {
                formPacket->actionUID = actionUID;
            }
            btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
            if (targetAction->resolution.hitOutcome != BTL_HIT_OUTCOME_ABSORB && targetAction->resolution.repelled == 1 && targetIndex == 0) {
                rowPacket = btlFormationCreatePacket(formation, action->unit, hitAction->unit, 1, formationFlags | BTLFORMATION_WORK_REFRESH_AT_DURATION);
                rowPacket->waitType = 5;
                rowPacket->parentUID = formPacket->uid;
                if (targetAction->resolution.repelled != 0 && (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_DELAY_REPEL_PACKETS)) {
                    rowPacket->preUpdateDelay = 8;
                }
                rowPacket->actionUID = actionUID;
                btlPacketRegister(rowPacket, BTLPACKET_TYPE_3D);
                packet2 = btlSoundCreateDynamicCuePacket(1);
                packet2->waitType = 5;
                packet2->parentUID = rowPacket->uid;
                btlPacketRegister(packet2, BTLPACKET_TYPE_1);
            }
        }
        if (hasTarget != 0) {
            packet = btlUnitCreateLookAtUnitPacket(NULL, hitAction->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
            packet->waitType = 5;
            packet->parentUID = formPacket->uid;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (hitAction != action) {
                packet = btlUnitCreateLookAtUnitPacket(hitAction->unit, action->unit, 0);
                packet->waitType = 5;
                packet->parentUID = formPacket->uid;
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            } else {
                packet = btlUnitCreateLookAtDeactivatePacket(hitAction->unit, 0);
                packet->waitType = 5;
                packet->parentUID = formPacket->uid;
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            action->flags |= BTLACTION_FLAG_RESET_LOOKAT_ON_END;
        } else if (targetIndex == 0 && actorKind == 0) {
            mask = btlTargetGetGenusMask(&action->target);
            if (mask == 2) {
                btlUnitGetGroupBounds(mask, 1, &lookPoint, NULL, NULL, 1);
                packet = btlUnitCreateLookAtPacket(NULL, &lookPoint, 1);
                packet->waitType = 5;
                packet->parentUID = formPacket->uid;
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
        }
        if (lastFlag == 1) {
            if (cameraPacket == NULL && actorKind != -1) {
                if (isMagic == 1 && skillClass == 0 && isItemCommand == 0) {
                    packet = btlUnitCreateColorFadePacket(personaUnit, 0, 0, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
                    packet->waitType = 5;
                    packet->parentUID = formPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_0);
                }
                if (weaponFlag == 0) {
                    packet = btlUnitCreateReturnToIdleAnimPacket(action->unit, pose);
                } else {
                    packet = btlUnitCreateAnimBlendPacket(action->unit, 0, 0, 1.0f);
                }
                packet->waitType = 5;
                packet->parentUID = formPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                packet = btlUnitCreateColorFadePacket(action->unit, -1, 0, 0, BTLUNIT_COLORFADE_PARALLEL_3, 0);
                packet->waitType = 5;
                packet->parentUID = formPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (hitAction != action) {
                packet = btlUnitCreateRotateTowardUnitPacket(hitAction->unit, action->unit, BTLUNIT_ROTATE_FLAG_SNAP);
                packet->waitType = 5;
                packet->parentUID = formPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            cameraPacket = btlCameraCreateSetStatePacket(hitAction, BTLCAMERA_STATE_SKILLEXEC_REC);
            cameraPacket->waitType = 5;
            cameraPacket->parentUID = formPacket->uid;
            cameraPacket->postUpdateWaits[0].type = 0xb;
            cameraPacket->postUpdateWaits[0].value = formPacket->uid;
            cameraPacket->postUpdateDelay = 0x12;
            cameraPacket->actionUID = actionUID;
            btlPacketRegister(cameraPacket, BTLPACKET_TYPE_0);
        }
        if (targetAction->resolution.repelled != 0) {
            formation2 = btlBossGetAttackFormation(targetAction);
            if (formation2 == NULL) {
                formation2 = gBtl->effectFormations[0x1a];
            }
            contactPacket = btlFormationCreatePacket(formation2, action->unit, targetAction->unit, 1, 0);
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_CONTACT_WAIT_FORMATION) {
                contactPacket->waitType = 0xb;
                contactPacket->parentUID = formPacket->uid;
            } else {
                contactPacket->waitType = 5;
                contactPacket->parentUID = waitUID;
            }
            btlPacketRegister(contactPacket, BTLPACKET_TYPE_1);
            packet = btlSoundCreateChannelCuePacket(0xd, 2, 6);
            packet->waitType = 5;
            packet->parentUID = contactPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        if (targetAction->resolution.hitOutcome == BTL_HIT_OUTCOME_ABSORB) {
            contactPacket = btlFormationCreatePacket(gBtl->effectFormations[0x1b], action->unit, hitAction->unit, 1, 0);
            if (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_CONTACT_WAIT_FORMATION) {
                contactPacket->waitType = 0xb;
                contactPacket->parentUID = formPacket->uid;
            } else {
                contactPacket->waitType = 5;
                contactPacket->parentUID = waitUID;
            }
            btlPacketRegister(contactPacket, BTLPACKET_TYPE_1);
            packet = btlSoundCreateChannelCuePacket(0xc, 2, 7);
            packet->waitType = 5;
            packet->parentUID = contactPacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            resultDelay = 0xa;
        }
        for (resultIndex = 0; resultIndex < resultCount; resultIndex++) {
            leadPacket = btlUnitCreateAnimPacket(hitAction->unit, targetAction->results[resultIndex].reactionAnimId, 0, 1.0f, 0);
            leadPacket->waitType = 0xb;
            leadPacket->parentUID = formPacket->uid;
            leadPacket->preUpdateDelay = resultDelay2;
            if (targetAction->resolution.repelled != 0 && (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_DELAY_REPEL_PACKETS)) {
                leadPacket->preUpdateDelay += 8;
            }
            leadPacket->actionUID = actionUID;
            btlPacketRegister(leadPacket, BTLPACKET_TYPE_1);
            if (resultIndex == resultCount - 1 && (targetAction->results[resultIndex].statusFlags & UNIT_BADSTATUS_DOWN)) {
                if (guardFlag != 0) {
                    if (hasTarget != 0) {
                        if (castUID != 0) {
                            distance = 100.0f * btlFormationGetScale(hitAction->unit);
                            if (btlSkillIsPhysical(skillId) != 0) {
                                kind = 3;
                            } else {
                                kind = 2;
                            }
                            packet = btlFormationCreateMovePacket(action->unit, hitAction->unit, distance, kind);
                            packet->waitType = 5;
                            packet->parentUID = castUID;
                            packet->actionUID = actionUID;
                            btlPacketRegister(packet, BTLPACKET_TYPE_0);
                        }
                        unit = hitAction->unit;
                        packet = btlFormationCreatePacket(gBtl->effectFormations[0x37], unit, unit, 1, 0);
                        packet->waitType = 5;
                        packet->parentUID = leadPacket->uid;
                        packet->preUpdateDelay = 1;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                    } else {
                        unit = hitAction->unit;
                        packet = btlFormationCreatePacket(gBtl->effectFormations[0x36], unit, unit, 1, 0);
                        packet->waitType = 5;
                        packet->parentUID = leadPacket->uid;
                        packet->preUpdateDelay = 1;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                    }
                    if (targetAction->resolution.lethalResult == 0) {
                        unit = hitAction->unit;
                        packet = btlFormationCreatePacket(gBtl->effectFormations[0x35], unit, unit, 1, 0);
                        packet->waitType = 5;
                        packet->parentUID = leadPacket->uid;
                        packet->preUpdateDelay = 0x10;
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                    }
                }
                packet = btlUnitCreateWaitIdleAnimPacket(hitAction->unit);
                packet->waitType = 5;
                packet->parentUID = leadPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (lastFlag == 0 && (targetAction->results[resultIndex].reactionAnimId != -1 || targetAction->unit->genus != action->unit->genus) &&
                datCalcChkBadStatus(targetAction->unit->datUnit, UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN) == 0) {
                packet = btlUnitCreateRotateTowardUnitPacket(targetAction->unit, action->unit, BTLUNIT_ROTATE_FLAG_SNAP);
                if (targetAction->resolution.repelled != 0 && contactPacket != NULL) {
                    packet->waitType = 5;
                    packet->parentUID = contactPacket->uid;
                } else {
                    packet->waitType = 5;
                    packet->parentUID = leadPacket->uid;
                }
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            packet = btlTargetCreateResultPacket(action, hitAction, &targetAction->results[resultIndex], targetAction->resolution.hitOutcome, targetAction->resolution.hitKind);
            packet->waitType = 5;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = resultDelay;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlTargetCreateBuffClearPacket(targetAction);
            packet->waitType = 5;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = resultDelay;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (targetIndex == action->target.targetedCount - 1 && resultIndex == targetAction->resolution.resultCount - 1) {
                packet = btlTargetCreateBuffClearPacket(action);
                packet->waitType = 5;
                packet->parentUID = leadPacket->uid;
                packet->preUpdateDelay = resultDelay;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (targetIndex == 0 && resultIndex == 0 && !(action->flags & BTLACTION_FLAG_QUEUED_TURN)) {
                packet = btlTargetCreateOneMoreCountPacket(action, action->resolution.resultFlags);
                packet->waitType = 5;
                packet->parentUID = leadPacket->uid;
                packet->preUpdateDelay = resultDelay;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (resultIndex == targetAction->resolution.resultCount - 1) {
                if (action->resolution.messageId != 0) {
                    packet = btlPacketCreateCastMessage(action->unit, action->resolution.messageId);
                    packet->waitType = 5;
                    packet->parentUID = leadPacket->uid;
                    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                } else if (targetAction->resolution.messageId != 0) {
                    packet = btlPacketCreateCastMessage(targetAction->unit, targetAction->resolution.messageId);
                    packet->waitType = 5;
                    packet->parentUID = leadPacket->uid;
                    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                }
            }
            if (resultIndex == 0 && targetAction->results[resultIndex].hpDelta != 0) {
                packet = btlPacketCreateUnitCounter(hitAction->unit, 0, 0);
                packet->waitType = 5;
                packet->parentUID = leadPacket->uid;
                packet->preUpdateDelay = resultDelay;
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_CLEAR_DOWN) {
                btlTargetResultReset(&scratch);
                scratch.clearStatusFlags = 0x100000;
                packet = btlTargetCreateResultPacket(targetAction, targetAction, &scratch, 1, 1);
                packet->waitType = 4;
                packet->parentUID = leadPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_ANIMATE_CLEAR_DOWN) {
                    packet = btlUnitCreateAnimPacket(targetAction->unit, BTLUNIT_ANIM_GET_UP, 0, 1.0f, 0);
                    packet->waitType = 4;
                    packet->parentUID = leadPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
                packet = btlUnitCreateWaitIdleAnimPacket(targetAction->unit);
                packet->waitType = 4;
                packet->parentUID = leadPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_TRAFURI) {
                hitFlag20 = 1;
                gBtl->endMode = 3;
            }
            if (targetAction->results[resultIndex].flags & BTL_RESULT_FLAG_USER_HP_SACRIFICE) {
                hitFlag40 = 1;
            }
            packet = btlFormationCreate050aPacket(action->unit, hitAction->unit, skillId, targetAction->resolution.hitOutcome, targetAction->resolution.hitKind, resultIndex,
                                   resultCount, &targetAction->results[resultIndex]);
            packet->waitType = 5;
            packet->parentUID = leadPacket->uid;
            packet->preUpdateDelay = resultDelay;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            if (targetAction->results[resultIndex].drainHp > 0 || targetAction->results[resultIndex].drainSp > 0) {
                selfDelay = resultDelay + 0x2b;
                btlTargetResultReset(&scratch);
                scratch.hpDelta = targetAction->results[resultIndex].drainHp;
                scratch.spDelta = targetAction->results[resultIndex].drainSp;
                packet = btlTargetCreateResultPacket(action, action, &scratch, 1, 1);
                packet->waitType = 4;
                packet->parentUID = leadPacket->uid;
                packet->preUpdateDelay = selfDelay;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                unit = action->unit;
                packet = btlFormationCreate050aPacket(unit, unit, -1, 1, 1, resultIndex, resultCount, &scratch);
                packet->waitType = 4;
                packet->parentUID = leadPacket->uid;
                packet->preUpdateDelay = selfDelay;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                if (scratch.hpDelta != 0) {
                    if (resultIndex == 0) {
                        packet = btlPacketCreateHpRatio(action->unit);
                        packet->actionUID = actionUID;
                        btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    }
                    packet = btlPacketCreateUnitCounter(action->unit, 0, 0);
                    packet->waitType = 4;
                    packet->parentUID = leadPacket->uid;
                    packet->preUpdateDelay = selfDelay;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
                }
            }
            resultDelay2 += 7;
        }
        if (maxDelay < resultDelay2) {
            maxDelay = resultDelay2;
        }
        hitAccum += hitSpacing;
    }
    chargeUID = leadPacket->uid;
    if (action->resolution.voiceEventId != -1) {
        packet = btlSoundCreateRecordRequestPacket(action, action->resolution.voiceEventId, 0, 0, 0);
        packet->waitType = 5;
        packet->parentUID = chargeUID;
        packet->preUpdateDelay = maxDelay;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    } else if (counter > 0) {
        if (actorKind == 0) {
            survivors = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
            if (action->oneMoreCount > 0 || action->unit->charId == PC_HERO || datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ||
                btlActionCounterEndsFormation(action, survivors, counter) != 0) {
                packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ENEMIES_LEFT, counter, 0, 0);
                packet->waitType = 5;
                packet->parentUID = chargeUID;
                packet->preUpdateDelay = maxDelay;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            } else {
                packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ENEMIES_LEFT, counter, 0, 0);
                packet->waitType = 5;
                packet->parentUID = chargeUID;
                packet->preUpdateDelay = maxDelay;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
        }
    } else if (downCount > 0 && (action->resolution.resultFlags & 1) != 0 && !(action->resolution.resultFlags & 2)) {
        packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_KNOCK_DOWN, playedMask, 0, 0);
        packet->waitType = 5;
        packet->parentUID = chargeUID;
        packet->preUpdateDelay = maxDelay;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    } else if (hasTarget != 0 && action->unit->charId == PC_HERO && actorKind == 0 && btlActionHealsOtherSameSide(action) != 0 && btlActionAnyTargetRevived(action) == 0) {
        packet = btlVoiceCreateRequestPacket(action->target.targetedActions[0], BTLVOICE_SELECT_HEALED, 0, 0, 0);
        packet->waitType = 5;
        packet->parentUID = chargeUID;
        packet->preUpdateDelay = maxDelay;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    } else if (counter == 0) {
        if (btlActionDamagesUnblocked(action) != 0) {
            packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_HIT_LANDED, 0, 0, 0);
            packet->waitType = 5;
            packet->parentUID = chargeUID;
            packet->preUpdateDelay = maxDelay;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        } else if (btlActionAnyTargetNullifiedAbsorbedOrRepelled(action) == 1 && btlActionAnyTargetRepelled(action) == 0 && hitFlag40 == 0) {
            packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_HIT_BLOCKED, datCalcGetSkillAttribute(action->unit->datUnit, skillId), 0, 0);
            packet->waitType = 5;
            packet->parentUID = chargeUID;
            packet->preUpdateDelay = maxDelay;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    }
    if (hitFlag40 != 0) {
        if (lastFlag == 1) {
            cameraPacket = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLEXEC_ONE);
            cameraPacket->waitType = 0xb;
            cameraPacket->parentUID = formPacket->uid;
            cameraPacket->preUpdateDelay = 0x18;
            cameraPacket->actionUID = actionUID;
            btlPacketRegister(cameraPacket, BTLPACKET_TYPE_0);
        }
        if (action->unit->genus == UNIT_GENUS_PC) {
            btlTargetResultReset(&scratch);
            scratch.hpDelta = -((datCalcGetHp(action->unit->datUnit) & 0xffff) - 1);
            tailPacket = btlTargetCreateResultPacket(action, action, &scratch, 1, 1);
            if (lastFlag == 1) {
                tailPacket->waitType = 4;
                tailPacket->parentUID = cameraPacket->uid;
            } else {
                tailPacket->waitType = 0xb;
                tailPacket->parentUID = formPacket->uid;
            }
            tailPacket->actionUID = actionUID;
            btlPacketRegister(tailPacket, BTLPACKET_TYPE_1);
            unit = action->unit;
            packet = btlFormationCreate050aPacket(unit, unit, -1, 0, 0, 0, 1, &scratch);
            packet->waitType = 4;
            packet->parentUID = tailPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            packet = btlPacketCreateUnitCounter(action->unit, 0, 0);
            packet->waitType = 4;
            packet->parentUID = tailPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        } else {
            btlTargetResultReset(&scratch);
            scratch.statusFlags = 0x80000;
            tailPacket = btlTargetCreateResultPacket(action, action, &scratch, 1, 1);
            if (lastFlag == 1) {
                tailPacket->waitType = 4;
                tailPacket->parentUID = cameraPacket->uid;
            } else {
                tailPacket->waitType = 0xb;
                tailPacket->parentUID = formPacket->uid;
            }
            tailPacket->actionUID = actionUID;
            btlPacketRegister(tailPacket, BTLPACKET_TYPE_1);
        }
        if (noWeapon == 0) {
            if (weaponFlag == 0) {
                modelPacket = btlUnitCreateReturnToIdleAnimPacket(action->unit, pose);
            } else {
                modelPacket = btlUnitCreateAnimBlendPacket(action->unit, 0, 0, 1.0f);
            }
            modelPacket->waitType = 4;
            modelPacket->parentUID = tailPacket->uid;
            modelPacket->actionUID = actionUID;
            btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
        } else {
            modelPacket = btlUnitCreateWaitIdleAnimPacket(action->unit);
            modelPacket->waitType = 4;
            modelPacket->parentUID = tailPacket->uid;
            modelPacket->actionUID = actionUID;
            btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
        }
        unit = action->unit;
        if (unit->flags3 & BTLUNIT_FLAG3_DEAD_POSE) {
            packet = btlPacketCreatePostUpdatePacket();
            packet->waitType = 4;
            packet->parentUID = tailPacket->uid;
            packet->postUpdateDelay = 0x3c;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        } else {
            packet = btlUnitCreateColorFadePacket(unit, 0xffffff, 6, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            packet->waitType = 4;
            packet->parentUID = tailPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            unit = action->unit;
            packet = btlFormationCreatePacket(gBtl->effectFormations[0x23], unit, unit, 0, 0);
            packet->waitType = 4;
            packet->parentUID = tailPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_3D);
            packet = btlSoundCreateChannelCuePacket(0xa, 2, 8);
            packet->waitType = 4;
            packet->parentUID = tailPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            action->unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
        }
    } else if (noWeapon == 0) {
        if (weaponFlag == 0) {
            modelPacket = btlUnitCreateReturnToIdleAnimPacket(action->unit, pose);
        } else {
            modelPacket = btlUnitCreateAnimBlendPacket(action->unit, 0, 0, 1.0f);
        }
        modelPacket->waitType = 0xb;
        modelPacket->parentUID = formPacket->uid;
        if (actorKind == 0) {
            modelPacket->preUpdateDelay = hitStepDelay;
        } else {
            modelPacket->preUpdateDelay = 8;
            modelPacket->postUpdateDelay = hitStepDelay;
        }
        modelPacket->actionUID = actionUID;
        btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
    } else {
        modelPacket = btlUnitCreateWaitIdleAnimPacket(action->unit);
        modelPacket->waitType = 0xb;
        modelPacket->parentUID = formPacket->uid;
        modelPacket->preUpdateDelay = hitStepDelay;
        modelPacket->actionUID = actionUID;
        btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
    }
    packet = btlMainCreateFieldLightBlendPacket(0x10);
    packet->waitType = 4;
    packet->parentUID = modelPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFadePacket(0x10, hitFlag20 != 0 ? 2 : 0);
    packet->waitType = 4;
    packet->parentUID = modelPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateColorFadePacket(0x10);
    packet->waitType = 4;
    packet->parentUID = modelPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateUnitFadeInPacket(8);
    packet->waitType = 4;
    packet->parentUID = formPacket->uid;
    packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    if (isMagic == 1 && actorKind != -1 && isItemCommand == 0) {
        if (forceCamera == 0) {
            if (!(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_SKIP_DEFAULT_SKILL_CAMERA)) {
                if (actorKind == 0) {
                    cameraState = 0x15;
                } else {
                    cameraState = 0x16;
                }
                packet = btlCameraCreateSetStatePacket(action, cameraState);
                packet->waitType = 5;
                packet->parentUID = castUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
        } else {
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLEXEC_PS);
            packet->waitType = 5;
            packet->parentUID = castUID;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
        if (hitFlag20 == 0) {
            packet = btlUnitCreateColorFadePacket(action->unit, -1, 0, 0xc, BTLUNIT_COLORFADE_PARALLEL_3, 0);
            packet->waitType = 0xb;
            packet->parentUID = formPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        if (skillClass == 0) {
            packet = btlUnitCreateColorFadePacket(personaUnit, 0xffffff, 8, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            packet->waitType = 0xb;
            packet->parentUID = formPacket->uid;
            packet->preUpdateDelay = hasTarget != 0 && skillFlag != 0 ? 7 : 0xf;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet2 = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x32], personaUnit, weaponAnim, 0, 0x2100);
            packet2->waitType = 4;
            packet2->parentUID = personaUID;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_3D);
            packet2 = btlUnitCreateResReleasePacket(personaUnit);
            packet2->waitType = 4;
            packet2->parentUID = packet->uid;
            packet2->preUpdateDelay = 1;
            packet2->actionUID = actionUID;
            btlPacketRegister(packet2, BTLPACKET_TYPE_1);
        }
    }
    if (hitFlag20 == 1) {
        packet = btlCreateSetFlagsPacket(BTL_FLAG_ENDING);
        packet->waitType = 4;
        packet->parentUID = formPacket->uid;
        packet->preUpdateDelay = 0xc;
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    btlFormationReleaseState(formation);
    if (btlActionShouldTickPoison(action) != 0) {
        btlActionSetState(action, BTLACTION_STATE_BADDMG);
        return;
    }
    switch (action->target.commandId) {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_ITEM:
    case BTL_COMMAND_SKILL:
        state = BTLACTION_STATE_PACKET;
        break;
    default:
        state = BTLACTION_STATE_PACKET;
        break;
    }
    btlActionSetState(action, state);
}
#pragma pop
/* Warning: struct Model is not defined (only forward-declared) */

// FUN_00294d10
void btlActionInitStateReinforce(BtlAction* action)
{
    action->unit->flags3 |= BTLUNIT_FLAG3_IN_BATTLE;
    gBtl->reinforceQueued &= ~(1 << 0);
}
extern void btlFormationPlaceNewUnit(BtlUnit* unit);
/* Update of the REINFORCE state: loads and places the reinforcement unit's model (resource packet, formation slot,
 * fade-in), plays its arrival voice and sound record and moves it to its cell, then goes to PACKET. */
// FUN_00294d40
void btlActionUpdateStateReinforce(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* voice;
    BtlUnit* unit;
    u16 charId;
    u64 parentUID = 0;
    RwV3d home, target, spawn;
    u16 state;

    unit = action->unit;
    charId = unit->charId;
    voice = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_REINFORCE, 0, 0, 0);
    btlPacketRegister(voice, BTLPACKET_TYPE_1);
    packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_REINFORCE, 0, 0, BTLSOUND_REQUEST_INTERRUPT);
    packet->waitType = 4;
    packet->parentUID = voice->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_REINFORCE);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);

    unit->mdl = mdlSearch(unit->genus + 1, charId, 0);
    if (unit->mdl == NULL) {
        BtlPacket* model = btlUnitCreateModelPacket(unit, charId,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST |
            BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME | BTLUNIT_MODEL_LOAD_ADD_OBSTACLE));
        BtlPacket* resource;
        model->actionUID = action->uid;
        btlPacketRegister(model, BTLPACKET_TYPE_1);
        resource = btlUnitCreateCueLoadPacket(unit, charId, BTLUNIT_CUE_LOAD_DEFER_REQUEST);
        resource->waitType = 4;
        resource->parentUID = model->uid;
        btlPacketRegister(resource, BTLPACKET_TYPE_1);
        parentUID = resource->uid;
    } else {
        unit->flags2 |= BTLUNIT_FLAG2_UPDATE;
        unit->flags2 |= BTLUNIT_FLAG2_REUSE_MODEL;
        unit->resTypeId = MT_Scene_CreateResModelCharDefault(charId, unit->mdl);
        SceneDraw_SetDirectionalOnly(unit->resTypeId, 1);
        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_FULL_SHADOW);
        btlUnitUpdateIdleAnimFromStatus(unit, 0);
        btlUnitAnimate(unit, unit->idleAnimId, 0, unit->idleAnimSpeed, unit->idleAnimMode);
        btlUnitSetRandomAnimFrame(unit);
        if (unit->mdl->runtimeData.cueAndEffectState.owner.cue == NULL) {
            BtlPacket* resource = btlUnitCreateCueLoadPacket(unit, charId, BTLUNIT_CUE_LOAD_DEFER_REQUEST);
            resource->actionUID = action->uid;
            btlPacketRegister(resource, BTLPACKET_TYPE_1);
            parentUID = resource->uid;
        }
        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_ENABLE_ANIM_CUES);
        btlTargetAddUnitObstacle(unit, 0);
        unit->cols[0].a = 0;
        btlUnitShowModel(unit);
    }
    packet = btlUnitCreateColorFadePacket(unit, -1, 0xc, 0, BTLUNIT_COLORFADE_PARALLEL_3, 1);
    packet->waitType = 4;
    packet->parentUID = parentUID;
    packet->preUpdateDelay = 1;
    packet->postUpdateDelay = 0x2d;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);

    btlFormationPlaceNewUnit(unit);
    btlUnitGetHomeAndFocus(unit, &home, NULL, &target);
    spawn.x = home.x - target.x;
    spawn.z = home.z - target.z;
    spawn.y = 0.0f;
    RwV3dNormalize(&spawn, &spawn);
    spawn.x *= 300.0f;
    spawn.y *= 300.0f;
    spawn.z *= 300.0f;
    spawn.x += home.x;
    spawn.y += home.y;
    spawn.z += home.z;
    btlUnitSetPos(unit, &spawn);
    packet = btlUnitCreateMovePacket(unit, &home, 0.5f, 0);
    packet->waitType = 4;
    packet->parentUID = parentUID;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    switch (action->target.commandId) {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_ITEM:
    case BTL_COMMAND_SKILL:
        state = BTLACTION_STATE_PACKET;
        break;
    default:
        state = BTLACTION_STATE_PACKET;
        break;
    }
    btlActionSetState(action, state);
}

// FUN_00295150
void btlActionInitStateSummon(BtlAction* action)
{
    (void)action;
}
/* W373 pragma sweep nd/obj: base 1255/2180; singles LI=1253/2180 CS=1324/2188 LT=1210/2172 PR=1503/2188 SR=1255/2180 DA=1254/2180. */
/* Pair nd/obj: LI+CS=1324/2188 LI+LT=1210/2172 LI+PR=1531/2196 LI+SR=1253/2180 LI+DA=1252/2180 CS+LT=1270/2180 CS+PR=1325/2188 CS+SR=1324/2188 CS+DA=1324/2188 LT+PR=1446/2180 LT+SR=1210/2172 LT+DA=1210/2172 PR+SR=1503/2188 PR+DA=1503/2188 SR+DA=1254/2180; retain LT on. */
#pragma opt_loop_invariants on /* measured: FUN_00295160 edits 107 -> 8 (the command-record stride multiply is hoisted out of the spawn loop), then 0 with the source forms below */
extern BtlPacket* btlTargetCreateCommandCostPacket(BtlAction* action);
/* Update of the SUMMON state: builds the summon sequence for the summoned enemies: skill name message, formation and
 * colour/tint packets, summon animation, camera, the new units' creation (btlActionCreateWithUnit) and the cue/hold
 * packets; ends in PACKET or BADDMG. */
// FUN_00295160
void btlActionUpdateStateSummon(BtlAction* action)
{
    u16 state;
    BtlAction* summonAction;
    BtlPacket* animPacket;
    u64 animUid;
    BtlPacket* movePacket;
    char buffer[0x80];
    BtlPacket* effectPacket;
    BtlPacket* spawnPacket;
    BtlPacket* loadPacket;
    BtlPacket* packet;
    BtlPacket* lightPacket;
    u16 i;
    BtlPacket* sePacket;
    u64 actionUID;
    BtlPacket* modelPacket;
    u64 parentUID;
    s32 specific;
    BtlPacket* lastMove;
    BtlUnit* summonUnit;
    BtlPacket* castPacket;
    BtlPacket* childPacket;
    BtlPacket* waitPacket;
    struct BtlFormationState* formation;
    s32 firstSpawn;
    BtlPacket* formPacket;
    u16 summonId;
    BtlUnit* actionUnit;
    u16 skillId;
    u32 seValue;
    u32 seCount;
    s32 seId;
    s32 animTime;

    specific = (s16)action->target.specificId;
    actionUID = action->uid;
    btlActionFlushPendingResets(action);
    formation = btlFormationAllocState(1);
    skillId = specific & 0xffff;
    packet = btlEffectCreateSkillNameMessagePacket(action->unit, skillId);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    packet = btlTargetCreateCommandCostPacket(action);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlTargetCreateOneMoreCountPacket(action, 0);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    animPacket = btlUnitCreateAnimPacket(action->unit, 7, 6, 1.0f, 0);
    animPacket->actionUID = actionUID;
    btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_SKILLRECITE_E);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    animUid = animPacket->uid;
    animTime = btlUnitGetAnimFrameCount(action->unit, 7, 1.0f);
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
    btlEffectFormatSkillBedPath(specific, buffer);
    effectPacket = btlFormationCreateNamedPacket(formation, buffer, 0);
    effectPacket->waitType = 4;
    effectPacket->parentUID = 0;
    effectPacket->preUpdateDelay = animTime + 6;
    effectPacket->actionUID = actionUID;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
    sePacket = btlSoundCreateSkillSEPacket(skillId, 0);
    sePacket->waitType = 4;
    sePacket->parentUID = effectPacket->uid;
    btlPacketRegister(sePacket, BTLPACKET_TYPE_1);
    actionUnit = action->unit;
    formPacket = btlFormationCreatePacket(formation, actionUnit, actionUnit, 0, 0);
    formPacket->waitType = 4;
    formPacket->parentUID = effectPacket->uid;
    formPacket->preUpdateWait.type = 4;
    formPacket->preUpdateWait.value = sePacket->uid;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateDynamicCuePacket(0);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    parentUID = effectPacket->uid;
    waitPacket = btlPacketCreatePostUpdatePacket();
    waitPacket->waitType = 4;
    waitPacket->parentUID = parentUID;
    waitPacket->preUpdateDelay = 0x18;
    waitPacket->actionUID = actionUID;
    btlPacketRegister(waitPacket, BTLPACKET_TYPE_1);
    lastMove = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[0x21], action->unit, 0, waitPacket->uid, BTLFORMATION_WORK_FOLLOW_SOURCE);
    lastMove->waitType = 4;
    lastMove->parentUID = animPacket->uid;
    lastMove->actionUID = actionUID;
    btlPacketRegister(lastMove, BTLPACKET_TYPE_1);
    packet = btlSoundCreateChannelCuePacket(0xa, 2, 5);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);

    firstSpawn = 0;
    for (i = 0; i < 3; i++)
    {
        summonId = action->target.summonIds[i];
        if (summonId == 0)
        {
            break;
        }
        summonAction = btlActionCreateWithUnit(1, summonId, NULL);
        summonUnit = summonAction->unit;
        summonUnit->datUnit = datUnitEcAddEnemy(gBtl->startInfo.enmUnits, summonId);
        btlUnitInitFromCharId(summonUnit, summonId & 0xffff);
        if (firstSpawn == 0)
        {
            spawnPacket = btlFormationCreateReformPacket(0);
            spawnPacket->waitType = 4;
            spawnPacket->parentUID = parentUID;
            spawnPacket->actionUID = actionUID;
            btlPacketRegister(spawnPacket, BTLPACKET_TYPE_0);
            if (!(gBtlCommandRecords[(s16)specific].flags & BTL_COMMAND_FLAG_SKIP_DEFAULT_SKILL_CAMERA))
            {
                packet = btlEffectCreateCrossfadePacket(BTL_CROSSFADE_SLOT);
                packet->waitType = 4;
                packet->parentUID = parentUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
                packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ENEMYALL);
                packet->waitType = 4;
                packet->parentUID = parentUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_0);
            }
            firstSpawn = 1;
        }
        modelPacket = btlUnitCreateModelPacket(summonUnit, summonId,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST |
            BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME | BTLUNIT_MODEL_LOAD_ADD_OBSTACLE));
        modelPacket->waitType = 4;
        modelPacket->parentUID = parentUID;
        modelPacket->actionUID = actionUID;
        btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
        loadPacket = btlUnitCreateCueLoadPacket(summonUnit, summonId, BTLUNIT_CUE_LOAD_DEFER_REQUEST);
        loadPacket->waitType = 4;
        loadPacket->parentUID = modelPacket->uid;
        btlPacketRegister(loadPacket, BTLPACKET_TYPE_1);
        lastMove = btlFormationCreatePacket(formation, action->unit, summonAction->unit, 1, BTLFORMATION_WORK_FOLLOW_SOURCE);
        lastMove->waitType = 4;
        lastMove->parentUID = loadPacket->uid;
        lastMove->preUpdateWait.type = 4;
        lastMove->preUpdateWait.value = sePacket->uid;
        lastMove->actionUID = actionUID;
        btlPacketRegister(lastMove, BTLPACKET_TYPE_3D);
        packet = btlSoundCreateDynamicCuePacket(1);
        packet->waitType = 5;
        packet->parentUID = lastMove->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        childPacket = btlUnitCreateColorFadePacket(summonUnit, 0xe0ffffff, 0xc, 0, BTLUNIT_COLORFADE_PARALLEL_3, 1);
        childPacket->waitType = 4;
        childPacket->parentUID = loadPacket->uid;
        childPacket->preUpdateWait.type = 0xb;
        childPacket->preUpdateWait.value = lastMove->uid;
        childPacket->preUpdateDelay = 1;
        childPacket->actionUID = actionUID;
        btlPacketRegister(childPacket, BTLPACKET_TYPE_1);
        parentUID = loadPacket->uid;
    }
    packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ENEMIES_TWO_TO_FIVE, 0, 0, 0);
    packet->waitType = 0xb;
    packet->parentUID = lastMove->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    bpRootRebuildPartyPanels();
    lightPacket = btlMainCreateFieldLightBlendPacket(0x10);
    lightPacket->waitType = 4;
    lightPacket->parentUID = animPacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_1);
    lightPacket = btlMainCreateFadePacket(0x10, 0);
    lightPacket->waitType = 4;
    lightPacket->parentUID = animPacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_1);
    lightPacket = btlMainCreateColorFadePacket(0x10);
    lightPacket->waitType = 4;
    lightPacket->parentUID = animPacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_1);
    lightPacket = btlMainCreateUnitFadeInPacket(8);
    lightPacket->waitType = 4;
    lightPacket->parentUID = lastMove->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_0);
    btlFormationReleaseState(formation);
    if (btlActionShouldTickPoison(action) != 0)
    {
        btlActionSetState(action, BTLACTION_STATE_BADDMG);
        return;
    }
    switch (action->target.commandId)
    {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_ITEM:
    case BTL_COMMAND_SKILL:
        state = BTLACTION_STATE_PACKET;
        break;
    default:
        state = BTLACTION_STATE_PACKET;
        break;
    }
    btlActionSetState(action, state);
}
#pragma opt_loop_invariants reset

// FUN_00295a10
void btlActionInitStateAssist(BtlAction* action)
{
    BtlPacket* packet;

    btlActionFlushPendingResets(action);
    btlTargetReset(&action->target);
    action->target.commandId = BTL_COMMAND_SKILL;
    action->target.specificId = btlSkillPickRandomOracle();
    datSetFlag(FLG_ORACLE_USED, 1);
    btlAICommandPickAi(action, 0);
    btlActionFlushPendingResets(action);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ALL);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ASSIST, 0, 0, BTLSOUND_REQUEST_INTERRUPT);
    packet->postUpdateDelay = 100;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    action->flags |= BTLACTION_FLAG_COMMAND_DECIDED;
}
// FUN_00295b20
void btlActionUpdateStateAssist(BtlAction* action)
{
    if (btlPacketCountById(BTLMESSAGE_PACKET_CAST) == 0 && btlPacketCountById(BTLSOUND_PACKET_REQUEST_RECORD) == 0)
    {
        action->flags |= BTLACTION_FLAG_ASSIST_READY;
        btlActionSetState(action, BTLACTION_STATE_READY);
    }
}

// FUN_00295b90
void btlActionInitStateEvent(BtlAction* action)
{
    // nothing
}
/* Poll until zero, then re-enter the saved state. START can defer to events, formation,
 * SUPPORT, BAD or STARTHOME; an enemy need not enter TARGET. */
// FUN_00295ba0
void btlActionUpdateStateEvent(BtlAction* action)
{
    if (!action->evtFunc())
    {
        btlActionSetState(action, action->stateAfterEvt);
    }
}

// FUN_00295bf0
void btlActionInitStateError(BtlAction* action)
{
    (void)action;
}

// FUN_00295C00
void btlActionUpdateStateError(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* animPacket;
    u16 animation;
    u16 formationIndex;
    u16 cameraState;
    u16 duration;
    u16 state;
    u32 itemCommand;
    u64 actionUID;
    f32 speed;
    btlActionFlushPendingResets(action);
    itemCommand = action->target.commandId == BTL_COMMAND_ITEM;
    actionUID = action->uid;
    if (!itemCommand)
    {
        packet = btlEffectCreateSkillNameMessagePacket(action->unit, action->target.specificId);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    }
    else
    {
        packet = btlEffectCreateTextMessagePacket(action->unit, action->target.itemId);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    }

    if (action->unit->genus == UNIT_GENUS_PC)
    {
        if (!itemCommand)
        {
            animation = 0xc;
            formationIndex = 0x1c;
        }
        else
        {
            animation = 0x15;
            formationIndex = 0x38;
        }
        cameraState = BTLCAMERA_STATE_SKILLRECITE_P;
        speed = 1.0f;
        duration = btlUnitGetModelAnimFrameCount(action->unit, animation, speed);
    }
    else
    {
        animation = btlSkillIsPhysical(action->target.specificId) != 0 ? 4 : 7;
        formationIndex = 0x21;
        cameraState = BTLCAMERA_STATE_SKILLRECITE_E;
        speed = 1.0f;
        duration = btlUnitGetAnimFrameCount(action->unit, animation, speed);
    }

    animPacket = btlUnitCreateAnimPacket(action->unit, animation, 6, speed, BTLUNIT_ANIM_MODE_ONCE);
    animPacket->actionUID = actionUID;
    animPacket->postUpdateDelay = duration + 6;
    btlPacketRegister(animPacket, BTLPACKET_TYPE_1);

    packet = btlFormationCreateSelfEffectPacket(gBtl->effectFormations[formationIndex], action->unit, 0, animPacket->uid, BTLFORMATION_WORK_FOLLOW_SOURCE);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_3D);

    packet = btlCameraCreateSetStatePacket(action, cameraState);
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);

    packet = btlPacketCreateCastMessage(action->unit, action->resolution.messageId);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);

    packet = btlTargetCreateOneMoreCountPacket(action, 0);
    packet->waitType = 4;
    packet->parentUID = animPacket->uid;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);

    if (btlActionShouldTickPoison(action))
    {
        btlActionSetState(action, BTLACTION_STATE_BADDMG);
        return;
    }
    // Retail dispatches active commands separately; both paths now wait for packets.
    switch (action->target.commandId)
    {
    case BTL_COMMAND_ATTACK:
    case BTL_COMMAND_ITEM:
    case BTL_COMMAND_SKILL:
        state = BTLACTION_STATE_PACKET;
        break;
    default:
        state = BTLACTION_STATE_PACKET;
        break;
    }
    btlActionSetState(action, state);
}

// FUN_00295f00
void btlActionInitStateEndure(BtlAction* action)
{
    u16 skillId;

    action->unit->flags3 &= ~BTLUNIT_FLAG3_ENDURE;

    skillId = action->endureSkillId;
    switch (skillId)
    {
        case SKILL_ENDURE:
            action->unit->datUnit->flags |= UNIT_FLAG_ENDURE_USED;
            break;
        case SKILL_ENDURING_SOUL:
            action->unit->datUnit->flags |= UNIT_FLAG_ENDURING_SOUL_USED;
            break;
    }

    if (action->endureSkillId == 0)
    {
        btlActionSetState(action, BTLACTION_STATE_STANDBY);
    }
}
/* W212: template 00297760 suggested restoring actionUID writes after two packet constructors; the honest probe grew 788 to 804 bytes but regressed nd507 to nd548 (window 880), so it was reverted. Residual starts at frame 0x50 versus retail 0x80, confirming broader missing packet-chain structure. */
// FUN_00295fa0
void btlActionUpdateStateEndure(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* root;
    BtlPacket* barrier;
    BtlPacket* animPacket;
    BtlPacket* messagePacket;
    BtlUnit* unit;
    BtlTargetResult work;
    s32 messageId;
    u64 messageUID;
    u64 animUID;
    s32 count;

    unit = action->unit;

    if (btlPacketCountById(BTLBATTLE_PACKET_REMOVEFLAGS) != 0)
    {
        return;
    }
    barrier = btlCreateSetFlagsPacket(BTL_FLAG_80000);
    barrier->actionUID = action->uid;
    btlPacketRegister(barrier, BTLPACKET_TYPE_0);
    switch (action->endureSkillId)
    {
    case SKILL_ENDURING_SOUL:
        messageId = (s16)(unit->genus == UNIT_GENUS_PC ? 0x42 : 0x43);
        break;
    case SKILL_HOMUNCULUS:
        messageId = (s16)0xdf;
        break;
    default:
        messageId = (s16)(unit->genus == UNIT_GENUS_PC ? 0x40 : 0x41);
    }
    messagePacket = btlPacketCreateCastMessage(action->unit, (s16)messageId);
    messagePacket->preUpdateDelay = 8;
    messagePacket->actionUID = action->uid;
    btlPacketRegister(messagePacket, BTLPACKET_TYPE_2D);
    messageUID = messagePacket->uid;
    animPacket = btlUnitCreateWaitIdleAnimPacket(unit);
    animPacket->actionUID = action->uid;
    btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
    animUID = animPacket->uid;
    if (action->endureSkillId == SKILL_HOMUNCULUS)
    {
        count = datGetItemCount((s16)unit->datUnit->id, ITEM_HOMUNCULUS);
        if (count > 0)
        {
            datSetItemCount((s16)unit->datUnit->id, 0xfc7, count - 1);
        }
    }
    if (action->endureSkillId == SKILL_ENDURING_SOUL)
    {
        btlTargetResultReset(&work);
        work.hpDelta = (datCalcGetMaxHp(unit->datUnit) & 0xffff) -
                  (datCalcGetHp(unit->datUnit) & 0xffff);
        root = btlTargetCreateResultPacket(action, action, &work, 1, 1);
        root->waitType = 4;
        root->parentUID = animUID;
        root->actionUID = action->uid;
        btlPacketRegister(root, BTLPACKET_TYPE_1);
        packet = btlPacketCreateHpRatio(unit);
        packet->waitType = 4;
        packet->parentUID = animUID;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlFormationCreate050aPacket(unit, unit, -1, 0, 0, 0, 1, &work);
        packet->waitType = 4;
        packet->parentUID = animUID;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        packet = btlPacketCreateUnitCounter(unit, 0, 0);
        packet->waitType = 4;
        packet->parentUID = animUID;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        packet = btlFormationCreatePacket(gBtl->effectFormations[0x2f], unit, unit, 1, 0);
        packet->waitType = 4;
        packet->parentUID = animUID;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_3D);
    }
    barrier = btlCreateRemoveFlagsPacket(BTL_FLAG_80000);
    barrier->waitType = 4;
    barrier->parentUID = messageUID;
    barrier->actionUID = action->uid;
    btlPacketRegister(barrier, BTLPACKET_TYPE_0);
    btlActionSetState(action, BTLACTION_STATE_STANDBY);
}

// FUN_00296310
void btlActionInitStateWait(BtlAction* action)
{
    (void)action;
}
/* Update of the WAIT state: looks away, shows the command name (or a cast message when the unit is poisoned or ill),
 * plays the wait voice and ends the action in PACKET. */
// FUN_00296320
void btlActionUpdateStateWait(BtlAction* action)
{
    BtlPacket* packet;

    switch (action->target.commandId)
    {
        case BTL_COMMAND_WAIT:
            btlActionFlushPendingResets(action);
            packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_OWN);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
            if (action->resolution.messageId != 0)
            {
                packet = btlPacketCreateCastMessage(action->unit, action->resolution.messageId);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            else
            {
                packet = btlEffectCreateCommandNameMessagePacket(action->unit, action->target.commandId);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_WAIT, 0, 0, 0);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            break;
        case BTL_COMMAND_WAIT_08:
        case BTL_COMMAND_WAIT_0B:
            break;
        default:
            K_Assert("btlAction.c", 0x1bae);
            break;
    }
    btlPacketRegister(btlTargetCreateOneMoreCountPacket(action, 0), BTLPACKET_TYPE_1);
    if (btlActionShouldTickPoison(action) != 0 && action->target.commandId != BTL_COMMAND_WAIT_08)
    {
        btlActionSetState(action, BTLACTION_STATE_BADDMG);
    }
    else
    {
        btlActionSetState(action, BTLACTION_STATE_PACKET);
    }
}

/* Init of the ESCAPEMES state: resets pending packets, turns the leader to the others, sets the ESCAPEMES camera and
 * the message panel. */
// FUN_002964f0
void btlActionInitStateEscapeMes(BtlAction* action)
{
    BtlPacket* packet;

    btlActionFlushPendingResets(action);
    packet = btlUnitCreateRotateTowardUnitPacket(action->unit, gBtl->actionList.head->unit, BTLUNIT_ROTATE_FLAG_SNAP);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlUnitCreateLookAtUnitPacket(gBtl->actionList.head->unit, action->unit, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlUnitCreateLookAtUnitPacket(action->unit, gBtl->actionList.head->unit, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    action->flags |= BTLACTION_FLAG_RESET_LOOKAT_ON_END;
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ESCAPEMES);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlVoiceCreateEscEfectPacket(action->unit->charId);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    if (btlTargetCanToggleRush() == 1)
    {
        gBtl->flags &= ~0x4000;
        bpRootRequestRushSecondaryHide();
    }
    action->stateLatch = 0;
    action->stateStep = 0;
    action->escapeTimer = 0xc;
}
/* Update of the ESCAPEMES state: shows the escape prompt, plays the prompt voice, waits for the answer and goes to
 * ESCAPE, or back to the previous state with the cancel voice. */
// FUN_00296660
void btlActionUpdateStateEscapeMes(BtlAction* action)
{
    BtlPacket* packet;
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) != NULL)
    {
        return;
    }
    if (action->stateLatch == 0)
    {
        btlPacketRegister(btlVoiceCreateEscEfectPlayPacket(), BTLPACKET_TYPE_1);
        btlPacketRegister(btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ESCAPE_PROMPT, 0, 0, 0), BTLPACKET_TYPE_1);
        btlPacketRegister(btlSoundCreateChannelCuePacket(10, 6, 0xb), BTLPACKET_TYPE_1);
        action->stateLatch = 1;
    }
    if (action->stateLatch == 1)
    {
        if (action->escapeTimer == 0)
        {
            bpRootShowEscapeDialog(action->unit->charId);
            action->escapeTimer = -1;
        }
        else if (action->escapeTimer > 0)
        {
            action->escapeTimer -= 1;
        }
    }
    if (action->stateStep == 0)
    {
        if (action->escapeTimer != -1)
        {
            return;
        }
        if (bpRootIsEscapeDialogAnswered() == 0)
        {
            return;
        }
        bpRootCloseEscapeDialog();
        packet = btlVoiceCreateEscEfectEndPacket();
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        if (btlTargetCanToggleRush() == 1)
        {
            gBtl->flags |= BTL_FLAG_RUSH_TOGGLE_ENABLED;
            bpRootClearRushSecondaryHideRequest();
        }
        action->stateStep = 1;
        return;
    }
    if (bpRootGetEscapeDialogSelection() == 0)
    {
        btlActionSetState(action, BTLACTION_STATE_ESCAPE);
    }
    else
    {
        btlPacketRegister(btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ESCAPE_CANCEL, 0, 0, 0), BTLPACKET_TYPE_1);
        action->flags |= BTLACTION_FLAG_ESCAPE_CANCELLED;
        btlActionSetState(action, action->state);
    }
}

// FUN_00296880
void btlActionInitStateEscape(BtlAction* action)
{
    (void)action;
}
extern BtlPacket* func_002bfb50(void);
extern void btlUnitGetGridSphereCenter(BtlUnit* unit, RwV3d* out);
/* measured: btlActionUpdateStateEscape nd 0 needs both; without opt_loop_invariants on it is 43 edits, without opt_lifetimes on 97. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Saved-register colours follow the order the declared locals are numbered in (docs/matching-levers.md F.10): `iter`, `count`
 * and `allDown` are declared in the order retail colours them ($s2, $s1, $s0), `allDown` is set where the party escape
 * starts (its constant is the one the genus switch compares with), and the last scan's first packet is `packet`
 * (retail: $s2) with `movePacket` the second ($s6). measured: nd 20 edits -> 0. */
/* Update of the ESCAPE state: counts the escape attempt, decides the outcome (no escape allowed, party escape or enemy
 * retreat), shows the messages, plays the voices and sound records and moves the escaping units away with a fade, then
 * ends in PACKET. */
/* Update of the ESCAPE state: counts the escape attempt (the leader's, charId 1) and decides the outcome (the party
 * escape succeeds when datCalcRollEscape rolls success, all enemies are down, or the party opened the battle;
 * otherwise it fails and the other party members lose their turn); shows the messages, plays the voices and sound
 * records, moves the escaping units away with a fade and, on success, ends the battle (flag 0x80, endMode 3); a party
 * member or enemy that escapes alone takes the single-unit path. Then ends in PACKET. */
// FUN_00296890
void btlActionUpdateStateEscape(BtlAction* action)
{
    BtlAction* escapees[12];
    BtlPacket* fadePacket;
    s32 escapeSucceeded;
    s32 retreat;
    BtlPacket* rootPacket;
    u64 lastUid;
    BtlPacket* rotPacket;
    s32 partyEscape;
    RwV3d target;
    BtlPacket* movePacket;
    BtlUnit* unit;
    RwV3d center;
    BtlPacket* voicePacket;
    u16 i;
    BtlUnit* escapeUnit;
    RtQuat facing;
    BtlPacket* packet;
    BtlAction* iter;
    u16 count;
    s32 allDown;
    RwV3d direction;
    BtlAction* member;

    btlActionFlushPendingResets(action);
    rootPacket = btlEffectCreateCommandNameMessagePacket(action->unit, action->target.commandId);
    rootPacket->actionUID = action->uid;
    btlPacketRegister(rootPacket, BTLPACKET_TYPE_2D);
    partyEscape = 0;
    retreat = 0;
    escapeSucceeded = 0;
    count = 0;
    lastUid = 0;
    unit = action->unit;
    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        if (unit->charId == 1)
        {
            gBtl->escapeAttempts++;
            allDown = 1;
            for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev)
            {
                if ((iter->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) && iter->unit->genus == UNIT_GENUS_EC && iter->unit->datUnit != NULL &&
                    datCalcChkBadStatus(iter->unit->datUnit, UNIT_BADSTATUS_DOWN) == 0)
                {
                    allDown = 0;
                    break;
                }
            }
            if (datCalcRollEscape(action->unit->datUnit) != 0 || allDown != 0 || gBtl->openingSide == 1)
            {
                escapeSucceeded = 1;
            }
            else
            {
                retreat = 1;
            }
            for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev)
            {
                if (iter->activeFlags & BTLACTION_ACTIVE_HAS_UNIT)
                {
                    escapeUnit = iter->unit;
                    if (escapeUnit->genus == UNIT_GENUS_PC && datCalcIsDead(escapeUnit->datUnit, 0) == 0)
                    {
                        if (retreat != 0 && action != iter)
                        {
                            iter->flags |= BTLACTION_FLAG_SKIP_TURN;
                        }
                        escapees[count] = iter;
                        count++;
                    }
                }
            }
            if (gBtl->order.flags & BTLORDER_FLAG_REROLL_AT_ENEMY_TURN)
            {
                btlOrderRebuild();
                gBtl->order.flags &= ~BTLORDER_FLAG_REROLL_AT_ENEMY_TURN;
            }
            partyEscape = 1;
        }
        else
        {
            escapees[0] = action;
            count = 1;
            action->flags |= BTLACTION_FLAG_ESCAPED;
            action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
        }
        break;
    case UNIT_GENUS_EC:
        escapees[0] = action;
        count = 1;
        action->flags |= BTLACTION_FLAG_ESCAPED;
        action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
        break;
    }
    if (retreat == 0)
    {
        if (partyEscape == 0)
        {
            packet = btlCameraCreateSetStatePacket(escapees[0], BTLCAMERA_STATE_OWN);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
        else
        {
            packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ESCAPE);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
        if (action->unit->genus == UNIT_GENUS_PC)
        {
            packet = btlSoundCreateCuePacket(0xf, 2, 0);
            packet->waitType = 5;
            packet->parentUID = rootPacket->uid;
            packet->preUpdateDelay = 0x20;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (escapeSucceeded != 1)
            {
                if (action->oldState == BTLACTION_STATE_ESCAPEMES)
                {
                    voicePacket = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_ESCAPE, 0, 0, 0);
                    voicePacket->actionUID = action->uid;
                    btlPacketRegister(voicePacket, BTLPACKET_TYPE_1);
                    packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ESCAPE, 0, 0, 0);
                    packet->waitType = 4;
                    packet->parentUID = voicePacket->uid;
                    packet->actionUID = action->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
            }
            else
            {
                packet = func_002bfb50();
                packet->waitType = 5;
                packet->parentUID = rootPacket->uid;
                packet->preUpdateDelay = 0x16;
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
        }
        else
        {
            packet = btlSoundCreateChannelCuePacket(0xc, 2, 0x16);
            packet->waitType = 5;
            packet->parentUID = rootPacket->uid;
            packet->preUpdateDelay = 0x1c;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ENEMIES_ONE_TO_FOUR, 0, 0, 0);
            packet->actionUID = action->uid;
            packet->preUpdateDelay = 0xc;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        for (i = 0; i < count; i++)
        {
            member = escapees[i];
            btlUnitGetSphereWorldCenter(member->unit, &center);
            btlUnitGetHomeAndFocus(member->unit, NULL, &facing, NULL);
            RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &facing);
            if (action->unit->genus == UNIT_GENUS_PC)
            {
                direction.x *= 500.0f;
                direction.y *= 500.0f;
                direction.z *= 500.0f;
                target.x = center.x + direction.x;
                target.y = center.y + direction.y;
                target.z = center.z + direction.z;
                movePacket = btlUnitCreateMovePacket(member->unit, &target, 0.5f, 0);
            }
            else
            {
                if (gBtlEnemyActorRecordTable[member->unit->charId].anim[2].first != 1)
                {
                    direction.x *= 129.6f;
                    direction.y *= 129.6f;
                    direction.z *= 129.6f;
                    target.x = center.x + direction.x;
                    target.y = center.y + direction.y;
                    target.z = center.z + direction.z;
                }
                else
                {
                    target = center;
                }
                movePacket = btlUnitCreateMovePacket(member->unit, &target, 0.2f, MOVE_PACKET_DOUBLE_WALK_ANIM_SPEED);
            }
            movePacket->waitType = 5;
            movePacket->parentUID = rootPacket->uid;
            movePacket->preUpdateDelay = 0x16;
            movePacket->actionUID = action->uid;
            btlPacketRegister(movePacket, BTLPACKET_TYPE_1);
            fadePacket = btlUnitCreateColorFadePacket(member->unit, 0xffffff, 8, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            fadePacket->waitType = 5;
            fadePacket->parentUID = movePacket->uid;
            fadePacket->preUpdateDelay = 0xc;
            fadePacket->actionUID = action->uid;
            btlPacketRegister(fadePacket, BTLPACKET_TYPE_1);
            lastUid = fadePacket->uid;
        }
        if (escapeSucceeded != 0)
        {
            packet = btlCreateSetFlagsPacket(BTL_FLAG_ENDING);
            packet->waitType = 4;
            packet->parentUID = lastUid;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            gBtl->endMode = 3;
        }
    }
    else
    {
        packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ESCAPE);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        packet = func_002bfb50();
        packet->waitType = 5;
        packet->parentUID = rootPacket->uid;
        packet->preUpdateDelay = 0x16;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        for (i = 0; i < count; i++)
        {
            member = escapees[i];
            btlUnitGetSphereWorldCenter(member->unit, &center);
            btlUnitGetHomeAndFocus(member->unit, NULL, &facing, NULL);
            RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &facing);
            direction.x *= 500.0f;
            direction.y *= 500.0f;
            direction.z *= 500.0f;
            target.x = center.x + direction.x;
            target.y = center.y + direction.y;
            target.z = center.z + direction.z;
            movePacket = btlUnitCreateMovePacket(member->unit, &target, 0.5f, MOVE_PACKET_DIRECT);
            movePacket->waitType = 5;
            movePacket->parentUID = rootPacket->uid;
            movePacket->preUpdateDelay = 0xb;
            movePacket->actionUID = action->uid;
            btlPacketRegister(movePacket, BTLPACKET_TYPE_1);
            fadePacket = btlUnitCreateColorFadePacket(member->unit, 0xffffff, 8, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            fadePacket->waitType = 5;
            fadePacket->parentUID = movePacket->uid;
            fadePacket->preUpdateDelay = 0xc;
            fadePacket->actionUID = action->uid;
            btlPacketRegister(fadePacket, BTLPACKET_TYPE_1);
        }
        packet = btlEffectCreateShowPartyPanelsPacket();
        packet->waitType = 4;
        packet->parentUID = rootPacket->uid;
        packet->preUpdateDelay = 0xc;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlPacketCreateCastMessage(action->unit, BTLMSG_ESCAPE_FAILURE);
        packet->waitType = 4;
        packet->parentUID = rootPacket->uid;
        packet->preUpdateDelay = 4;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        packet = btlSoundCreateRecordRequestPacket(action, BTLSOUND_EVENT_ESCAPE_FAILED, 0, 0, BTLSOUND_REQUEST_INTERRUPT);
        packet->waitType = 4;
        packet->parentUID = rootPacket->uid;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        for (i = 0; i < count; i++)
        {
            member = escapees[i];
            btlUnitGetGridSphereCenter(member->unit, &center);
            btlUnitGetHomeAndFocus(member->unit, NULL, &facing, NULL);
            RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &facing);
            direction.x *= 250.0f;
            direction.y *= 250.0f;
            direction.z *= 250.0f;
            target.x = center.x + direction.x;
            target.y = center.y + direction.y;
            target.z = center.z + direction.z;
            packet = btlUnitCreateMovePacket(member->unit, &target, 1.0f, MOVE_PACKET_TELEPORT | MOVE_PACKET_DIRECT);
            packet->waitType = 4;
            packet->parentUID = rootPacket->uid;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            movePacket = btlUnitCreateMovePacket(member->unit, &target, 0.5f, MOVE_PACKET_DIRECT | MOVE_PACKET_USE_ANCHOR);
            movePacket->waitType = 4;
            movePacket->parentUID = packet->uid;
            movePacket->actionUID = action->uid;
            btlPacketRegister(movePacket, BTLPACKET_TYPE_1);
            rotPacket = btlUnitCreateRotatePacket(member->unit, NULL, BTLUNIT_ROTATE_FLAG_DEFAULT_FOCUS);
            rotPacket->waitType = 4;
            rotPacket->parentUID = movePacket->uid;
            rotPacket->actionUID = action->uid;
            btlPacketRegister(rotPacket, BTLPACKET_TYPE_1);
            fadePacket = btlUnitCreateColorFadePacket(member->unit, 0xffffffff, 4, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
            fadePacket->waitType = 4;
            fadePacket->parentUID = rootPacket->uid;
            fadePacket->preUpdateDelay = 0xc;
            fadePacket->actionUID = action->uid;
            btlPacketRegister(fadePacket, BTLPACKET_TYPE_1);
        }
    }
    packet = btlTargetCreateOneMoreCountPacket(action, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlActionSetState(action, BTLACTION_STATE_PACKET);
}
#pragma pop
/* Init of the PERSONA state: shows the command name, the camera and the unit's persona-change animation, plays the
 * voice and sets up the persona unit (btlUnitInitPersona) and its formation effect. */
// FUN_00297480
void btlActionInitStatePersona(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* root;
    struct BtlFormationState* table;

    btlActionFlushPendingResets(action);
    packet = btlEffectCreateCommandNameMessagePacket(action->unit, action->target.commandId);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_PERSONA);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    if (action->unit->genus == UNIT_GENUS_PC)
    {
        packet = btlUnitCreateReturnToIdleAnimPacket(action->unit, 6);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    else
    {
        packet = btlUnitCreateAnimPacket(action->unit, 0x17, 0, 1.0f, BTLUNIT_ANIM_MODE_ONCE);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
    }
    packet = btlVoiceCreateRequestPacket(action, BTLVOICE_SELECT_PERSONA_CHANGE, 0, 0, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    if (action->unit->genus == UNIT_GENUS_PC)
    {
        u32 personaId;

        datPersonaEquipHeroPersonaById(action->target.personaId);
        personaId = action->target.personaId;
        btlUnitInitPersona(action->unit, personaId);
    }
    table = btlBossGetPersonaFormation(action);
    if (table == 0)
    {
        table = gBtl->effectFormations[0x20];
    }
    root = btlFormationCreatePacket(table, action->unit, action->unit, 0, 0);
    root->preUpdateDelay = 0xf;
    root->actionUID = action->uid;
    btlPacketRegister(root, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateChannelCuePacket(10, 2, 4);
    packet->waitType = 5;
    packet->parentUID = root->uid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    if (action->unit->genus == UNIT_GENUS_PC)
    {
        packet = btlEffectCreateFusionSpellMessagePacket();
        packet->waitType = 4;
        packet->parentUID = root->uid;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    }
    gBtl->flags |= BTL_FLAG_RESET_PENDING;
    gBtl->pendingResetFlags |= BTL_RESET_CAMERA;
}

// FUN_002976d0
void btlActionUpdateStatePersona(BtlAction* action)
{
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        if (action->unit->genus == UNIT_GENUS_PC)
        {
            action->flags &= ~0x400;
        }

        btlActionSetState(action, action->state);
    }
}
// FUN_00297750
void btlActionInitStateBadDamage(BtlAction* action)
{
    (void)action;
}


/* Wait for result, cast, command-name and formation packets to clear. Queue a self-hit and its visual and sound
 * effects for a negative poison HP delta, then enter PACKET even if no damage was due. */
// FUN_00297760
void btlActionUpdateStateBadDamage(BtlAction* action)
{
    BtlPacket* root;
    BtlPacket* packet;
    BtlUnit* unit;
    BtlTargetResult work;
    s32 damage;
    u32 badStatus;
    s64 actionUID;
    u16 state;

    if (btlPacketCountById(BTLTARGET_PACKET_RESULT))
    {
        return;
    }
    if (btlPacketCountById(BTLMESSAGE_PACKET_CAST))
    {
        return;
    }
    if (btlPacketCountById(BTLMESSAGE_PACKET_COMMANDNAME))
    {
        return;
    }
    if (btlPacketCountById(BTLEFFECT_PACKET_FORMATION))
    {
        return;
    }

    unit = action->unit;
    badStatus = datCalcGetBadStatus(unit->datUnit);
    actionUID = action->uid;
    switch (badStatus & UNIT_BADSTATUS_STATUS_MASK)
    {
    case UNIT_BADSTATUS_POISON:
        btlTargetResultReset(&work);
        damage = btlActionGetPoisonDamage(action);
        work.hpDelta = damage;
        if (damage < 0)
        {
            root = btlTargetCreateResultPacket(action, action, &work, 1, 1);
            btlPacketRegister(root, BTLPACKET_TYPE_1);
            packet = btlPacketCreateHpRatio(unit);
            packet->waitType = 4;
            packet->parentUID = root->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlFormationCreate050aPacket(unit, unit, -1, 0, 0, 0, 1, &work);
            packet->waitType = 4;
            packet->parentUID = root->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            packet = btlPacketCreateUnitCounter(unit, 0, 0);
            packet->waitType = 4;
            packet->parentUID = root->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            packet = btlUnitCreateAnimPacket(action->unit, BTLUNIT_ANIM_SIDE_SHAKE, 0, 1.0f, BTLUNIT_ANIM_MODE_ONCE);
            packet->waitType = 4;
            packet->parentUID = root->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateChannelCuePacket(10, 6, 0xc);
            packet->waitType = 4;
            packet->parentUID = root->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        switch (action->target.commandId)
        {
        case BTL_COMMAND_ATTACK:
        case BTL_COMMAND_ITEM:
        case BTL_COMMAND_SKILL:
            state = BTLACTION_STATE_PACKET;
            break;
        default:
            state = BTLACTION_STATE_PACKET;
            break;
        }
        btlActionSetState(action, state);
        break;
    default:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_ATTACK:
        case BTL_COMMAND_ITEM:
        case BTL_COMMAND_SKILL:
            state = BTLACTION_STATE_PACKET;
            break;
        default:
            state = BTLACTION_STATE_PACKET;
            break;
        }
        btlActionSetState(action, state);
        break;
    }
}
/* W373 pragma sweep nd/obj: base 1683/3052; singles LI=1672/3052 CS=2244/3188(over) LT=1677/3052 PR=1683/3052 SR=1683/3052 DA=1683/3052. */
/* Pair nd/obj: LI+CS=2224/3188(over) LI+LT=1674/3052 LI+PR=2320/3124(over) LI+SR=1672/3052 LI+DA=1673/3052 CS+LT=2248/3188(over) CS+PR=2244/3188(over) CS+SR=2244/3188(over) CS+DA=2244/3188(over) LT+PR=1677/3052 LT+SR=1677/3052 LT+DA=1677/3052 PR+SR=1683/3052 PR+DA=1683/3052 SR+DA=1683/3052; retain LI on. */
// FUN_00297a50
u32 btlActionIsRoundUpPromptDone(void* actionWork)
{
    BtlAction* action = actionWork;
    return action->roundUpPromptDone;
}

/* W373 pragma sweep nd/obj: base 1024/1492; singles LI=907/1488 CS=1073/1532 LT=1024/1492 PR=1024/1492 SR=1024/1492 DA=1024/1492; retain LI on. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on /* measured: FUN_00297a60 edits 95 -> 16 with opt_lifetimes on (then 0 with the helper and declaration order below) */
// FUN_00297a60
void btlActionInitStateRoundUpMes(BtlAction* action)
{
    const BtlEnemyActorRecord* enemyRecords;
    BtlPacket* formPacket;
    BtlPacket* unitPacket;
    BtlUnit* unit;
    BtlAction* party;
    u16 speedIndex;
    BtlPacket* packet;
    u16 unitId;
    BtlPacket* movePacket;
    u16 i;
    u8 genus;
    RwV3d targetPos;
    u16 allowMove;
    BtlPacket* rotatePacket;
    BtlPacket* lookPacket;
    BtlPacket* lookOffPacket;
    BtlUnit* moveUnit;
    BtlAction* lead;
    RwV3d targetRot;
    BtlAction* iter;
    BtlPacket* voicePacket;

    lead = NULL;
    if (action->unit->genus == UNIT_GENUS_PC)
    {
        party = action;
    }
    else
    {
        party = action->target.targetedActions[0];
    }
    if (party != NULL)
    {
        i = 0;
        while (i < gBtl->roundUpCount)
        {
            if (gBtl->roundUpActions[i] == party)
            {
                lead = party;
                break;
            }
            i++;
        }
    }
    if (lead == NULL)
    {
        i = datCalcRand(gBtl->roundUpCount);
        lead = gBtl->roundUpActions[i];
    }

    voicePacket = btlVoiceCreatePerEfect1Packet(lead->unit->charId);
    voicePacket->actionUID = action->uid;
    btlPacketRegister(voicePacket, BTLPACKET_TYPE_1);

    if (gBtl->actionList.head != NULL)
    {
        lookPacket = btlUnitCreateLookAtUnitPacket(NULL, gBtl->actionList.head->unit, BTLUNIT_LOOKAT_FLAG_ALLPLAYER);
        lookPacket->actionUID = action->uid;
        btlPacketRegister(lookPacket, BTLPACKET_TYPE_1);
        lookOffPacket = btlUnitCreateLookAtDeactivatePacket(gBtl->actionList.head->unit, 0);
        lookOffPacket->actionUID = action->uid;
        btlPacketRegister(lookOffPacket, BTLPACKET_TYPE_1);
    }

    if (btlActionFormationChangePending(action))
    {
        formPacket = btlFormationCreateReformPacket(1);
        formPacket->actionUID = action->uid;
        btlPacketRegister(formPacket, BTLPACKET_TYPE_0);
        for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next)
        {
            if (!datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN | UNIT_BADSTATUS_DEAD) && !datCalcIsDead(unit->datUnit, 0))
            {
                movePacket = btlUnitCreateMovePacket(unit, NULL, gFloat0p7, MOVE_PACKET_DIRECT | MOVE_PACKET_USE_ANCHOR);
                movePacket->waitType = 4;
                movePacket->parentUID = formPacket->uid;
                movePacket->actionUID = action->uid;
                btlPacketRegister(movePacket, BTLPACKET_TYPE_1);
            }
        }
    }
    else
    {
        formPacket = btlFormationCreateResetPacket(UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
        formPacket->actionUID = action->uid;
        btlPacketRegister(formPacket, BTLPACKET_TYPE_0);
        if ((gBtl->flags & BTL_FLAG_RESET_PENDING) && (gBtl->pendingResetFlags & BTL_RESET_FORMATION))
        {
            packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC, BTLFORMATION_RESET_LOW_12);
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
        else
        {
            btlUnitGetHomeAndFocus(action->unit, &targetPos, NULL, &targetRot);
            if (btlTargetGetHorizontalDistance(&action->unit->pos, &targetPos) > 75.0f &&
                !datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DOWN | UNIT_BADSTATUS_DEAD))
            {
                speedIndex = 2;
                allowMove = !(gBtlSkillTable[(u32)action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON);
                moveUnit = action->unit;
                unitId = moveUnit->datUnit->id;
                genus = moveUnit->genus;
                switch (genus)
                {
                case UNIT_GENUS_PC:
                    break;
                case UNIT_GENUS_EC:
                    enemyRecords = gBtlEnemyActorRecordTable;
                    speedIndex = enemyRecords[unitId].anim[2 + allowMove].second;
                    break;
                }
                movePacket = btlUnitCreateMovePacket(moveUnit, &targetPos, gBtlMoveSpeeds[speedIndex], 0);
                movePacket->actionUID = action->uid;
                btlPacketRegister(movePacket, BTLPACKET_TYPE_1);
                rotatePacket = btlUnitCreateRotatePacket(action->unit, &targetRot, 0);
                rotatePacket->waitType = 4;
                rotatePacket->parentUID = movePacket->uid;
                rotatePacket->actionUID = action->uid;
                btlPacketRegister(rotatePacket, BTLPACKET_TYPE_1);
            }
        }
    }

    if ((gBtl->flags & BTL_FLAG_RESET_PENDING) && (gBtl->pendingResetFlags & BTL_RESET_FORMATION))
    {
        for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev)
        {
            if ((iter->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) && !datCalcIsDead(iter->unit->datUnit, 0))
            {
                unitPacket = btlUnitCreateReturnToIdleAnimPacket(iter->unit, 0);
                unitPacket->actionUID = action->uid;
                btlPacketRegister(unitPacket, BTLPACKET_TYPE_1);
            }
        }
    }

    packet = btlMainCreateUnitFadeInPacket(0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_ROUNDUP);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);

    gBtl->flags &= ~BTL_FLAG_RESET_PENDING;
    gBtl->pendingResetFlags = 0;
    if (btlTargetCanToggleRush() == 1)
    {
        gBtl->flags &= ~0x4000;
        bpRootRequestRushSecondaryHide();
    }
    action->roundUpLead = lead;
    action->stateStep = 0;
    action->roundUpPromptDone = 0;
    action->roundUpTimer = 0x12;
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
/* measured: FUN_00298060 nd 65 -> 0 with loop invariants enabled for the party scan. */
#pragma push
#pragma opt_loop_invariants on
/* Update of the ROUNDUPMES state (all-out attack prompt): starts the all-out voice and effect formation 59, waits for
 * the answer and either queues the ROUNDUP action of the leader or plays the decline voice, then goes to ROUNDUP or
 * PACKET. */
// FUN_00298060
void btlActionUpdateStateRoundUpMes(BtlAction* action)
{
    BtlPacket* packet;
    BtlPacket* wait;
    RwV3d origin;
    u16 partyIds[3];
    RwMatrix matrix;

    if (action->stateStep == 0) {
        u16 i;
        if (btlPacketCountById(BTLMOVIE_PACKET_PEREFECT1) != 0) {
            return;
        }
        for (i = 0; i < gBtl->roundUpCount; ++i) {
            BtlAction** member = &gBtl->roundUpActions[i];
            partyIds[i] = (*member)->unit->charId;
        }
        for (; i < 3u; ++i) {
            partyIds[i] = 0;
        }
        btlPacketRegister(btlVoiceCreatePerEfect2Packet(partyIds[0], partyIds[1], partyIds[2]), BTLPACKET_TYPE_1);
        packet = btlVoiceCreatePerEfect1PlayPacket();
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        btlPacketRegister(btlVoiceCreateRequestPacket(action->roundUpLead, BTLVOICE_SELECT_ROUNDUP_PROMPT, 0, 0, 0), BTLPACKET_TYPE_1);
        btlPacketRegister(btlSoundCreateChannelCuePacket(10, 2, 0x12), BTLPACKET_TYPE_1);
        wait = btlPacketCreateCallbackPacket(btlActionIsRoundUpPromptDone, action);
        btlPacketRegister(wait, BTLPACKET_TYPE_1);
        matrix.right.x = 0.999967992f;
        matrix.right.y = 1.9141371e-05f;
        matrix.right.z = 0.00800270587f;
        matrix.up.x = -0.000380767859f;
        matrix.up.y = 0.998978376f;
        matrix.up.z = 0.0451889448f;
        matrix.at.x = -0.00799366459f;
        matrix.at.y = -0.0451905467f;
        matrix.at.z = 0.998946428f;
        matrix.pos.x = 0.0f;
        matrix.pos.y = 0.0f;
        matrix.pos.z = 0.0f;
        matrix.flags = 3;
        origin.x = 202.570007f;
        origin.y = 469.880005f;
        origin.z = -832.570007f;
        matrix.pos = origin;
        btlFormationSetDrawMatrix(&matrix);
        btlPacketRegister(btlFormationCreateSelfEffectPacket(gBtl->effectFormations[59], action->unit, 0, wait->uid, 0xc000), BTLPACKET_TYPE_3D);
        action->stateStep = 1;
    }
    if (action->stateStep == 1) {
        s16 timer = action->roundUpTimer;
        if (timer == 0) {
            bpRootShowRoundUpDialog(action->roundUpLead->unit->charId);
            action->roundUpTimer = -1;
        } else if (timer > 0) {
            action->roundUpTimer = timer - 1;
        }
    }
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL) {
        if (action->roundUpPromptDone == 0) {
            if (bpRootIsRoundUpDialogAnswered() != 0) {
                s32 special;
                if (bpRootGetRoundUpDialogSelection() == 0) {
                    packet = btlTargetCreateOneMoreCountPacket(action, 2);
                    packet->actionUID = action->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    gBtl->actionList.head->roundUpVoiceLead = action->roundUpLead;
                    gBtl->actionList.head->queuedState = BTLACTION_STATE_ROUNDUP;
                    btlOrderAppendAction2(gBtl->actionList.head);
                    special = 0;
                } else {
                    btlPacketRegister(btlVoiceCreateRequestPacket(action->roundUpLead, BTLVOICE_SELECT_ROUNDUP_CANCEL, 0, 0, 0), BTLPACKET_TYPE_1);
                    packet = btlVoiceCreateEndMovie2Packet();
                    packet->waitType = BTLPACKET_WAIT_ID_ABSENT;
                    packet->waitPacketId = 0xc06;
                    packet->actionUID = action->uid;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    special = 1;
                }
                bpRootCloseRoundUpDialog();
                {
                    BtlPacket* stopVoice = btlVoiceCreatePerEfect1EndPacket();
                    if (special != 0) {
                        stopVoice->actionUID = action->uid;
                    }
                    btlPacketRegister(stopVoice, BTLPACKET_TYPE_1);
                }
                packet = btlUnitCreateLookAtDeactivatePacket(NULL, BTLUNIT_LOOKAT_FLAG_ALLPLAYER);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                action->flags &= ~BTLACTION_FLAG_ROUNDUP_READY;
                if (btlTargetCanToggleRush() == 1) {
                    gBtl->flags |= BTL_FLAG_RUSH_TOGGLE_ENABLED;
                    bpRootClearRushSecondaryHideRequest();
                }
                action->roundUpPromptDone = 1;
            }
        } else {
            btlActionSetState(action, BTLACTION_STATE_PACKET);
        }
    }
}
#pragma pop

/* Select all-out attack targets and calculate results with skill 0x13f + roundUpCount. If every target's
 * lethalResult field is clear, switch to 0x14b + roundUpCount and set roundUpNoLethalResults without recalculating. */
// FUN_002984e0
void btlActionInitStateRoundUp(BtlAction* action)
{
    u16 i;

    btlTargetReset(&action->target);
    action->target.commandId = BTL_COMMAND_SKILL;
    action->target.specificId = gBtl->roundUpCount + 0x13f;
    btlTargetSelectionCollectForSkill(action, &action->selection, action->target.specificId, 0);
    i = 0;
    while (i < action->selection.count)
    {
        BtlAction** slot = &action->selection.entries[i];
        action->target.targetedActions[i] = *slot;
        i++;
    }
    action->target.targetedCount = action->selection.count;
    btlTargetCalcActionResults(action);
    {
        u32 allInactive = 1;
        u16 j = 0;
        int count = action->target.targetedCount;

        while (j < count)
        {
            BtlAction** slot = &action->target.targetedActions[j];
            BtlAction* target = *slot;
            if (target->resolution.lethalResult != 0)
            {
                allInactive = 0;
                break;
            }
            j++;
        }
        if (allInactive != 0)
        {
            action->target.specificId = gBtl->roundUpCount + 0x14b;
            action->roundUpNoLethalResults = 1;
            return;
        }
        action->roundUpNoLethalResults = 0;
    }
}
/* Round-up (all-out attack) state: camera/voice/area packet chain, per-target loops, final wait packet. The result entry is read in
 * place (`&targetAction->results[k]`, no `result` pointer local: that fixes the spill slots), and btlEffectFormatSkillBedPath takes a u16 (its
 * retail callers pass the command id that the earlier u16 argument already masked in place, so the call re-uses `$s3`). */
#pragma push
#pragma opt_loop_invariants on /* measured: FUN_00298610 edits 182 -> 108 (then 8 with the source forms below) */
extern s32 func_002b9640(u8* resultCount);
/* Update of the ROUNDUP state: the all-out attack itself: the cut-in and stream, the formation and colour packets,
 * every unit's attack animation and the hit results of all enemies, then the record packet; ends in PACKET. */
// FUN_00298610
void btlActionUpdateStateRoundUp(BtlAction* action)
{
    BtlTargetResult statusResult;
    u32 seValue;
    u16 hitDelay;
    BtlPacket* effectPacket;
    u64 actionUID;
    BtlPacket* formPacket;
    BtlPacket* voicePacket;
    BtlAction* iter;
    u64 parentUID;
    BtlPacket* lightPacket;
    BtlUnit* roundUpUnits[3];
    BtlPacket* linkPacket;
    char buffer[0x80];
    BtlAction* leader;
    u16 skillId;
    s32 resultFlags;
    u16 skillIndex;
    BtlAction* resultAction;
    BtlPacket* movePacket;
    struct BtlFormationState* formation;
    BtlPacket* waitFormPacket;
    s32 effectId;
    s16 specific;
    BtlPacket* packet;
    u32 seCount;
    BtlPacket* animPacket;
    u16 i;
    BtlPacket* waitPacket;
    BtlPacket* childPacket;
    u16 k;
    BtlPacket* hitPacket;
    u16 delay;
    BtlAction* targetAction;
    u16 j;

    actionUID = action->uid;
    formation = btlFormationAllocState(1);
    for (iter = gBtl->actionList.tail; iter != NULL; iter = iter->prev)
    {
        if (iter->oneMoreCount != 0)
        {
            packet = btlTargetCreateOneMoreCountPacket(iter, 2);
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    }
    specific = action->target.specificId;
    leader = action->target.targetedActions[0];
    i = 0;
    while (i < gBtl->roundUpCount)
    {
        roundUpUnits[i] = gBtl->roundUpActions[i]->unit;
        i++;
    }
    while (i < 3U)
    {
        roundUpUnits[i] = NULL;
        i++;
    }
    packet = btlFormationDispatchPacketNew(roundUpUnits[0], roundUpUnits[1], roundUpUnits[2]);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    waitPacket = btlVoiceCreatePerEfect2EndPacket();
    waitPacket->waitType = 0xa;
    waitPacket->waitPacketId = 0xc06;
    waitPacket->preUpdateWait.type = 0xa;
    waitPacket->preUpdateWait.packetId = 0xc05;
    waitPacket->actionUID = actionUID;
    btlPacketRegister(waitPacket, BTLPACKET_TYPE_1);
    voicePacket = btlVoiceCreateRequestPacket(action->roundUpVoiceLead, BTLVOICE_SELECT_ROUNDUP_GO, 0, 0, 0);
    voicePacket->waitType = 5;
    voicePacket->parentUID = waitPacket->uid;
    voicePacket->actionUID = action->uid;
    btlPacketRegister(voicePacket, BTLPACKET_TYPE_1);
    linkPacket = btlSoundCreateStreamPacket(HSND_CHANNEL_EVENT_ADX, "BOKO.ADX");
    linkPacket->waitType = 5;
    linkPacket->parentUID = waitPacket->uid;
    linkPacket->actionUID = actionUID;
    btlPacketRegister(linkPacket, BTLPACKET_TYPE_1);
    parentUID = waitPacket->uid;
    skillId = specific;
    btlMainGetCommandFieldColors(skillId, &seValue, &seCount);
    packet = btlMainCreateColorLerpPacket(seValue, seCount, 0x10);
    packet->waitType = 4;
    packet->parentUID = parentUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    effectId = btlMainGetCommandLightColor(skillId);
    btlMainGetCommandCharColors(skillId, &seValue, &seCount);
    packet = btlMainCreateColorWorkPacket(effectId, seValue, seCount, 0x10, (gBtlCommandRecords[specific].flags & 2) ? 1 : 0);
    packet->waitType = 4;
    packet->parentUID = parentUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(specific), 0x10);
    packet->waitType = 4;
    packet->parentUID = parentUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateOtherUnitsFadeOutPacket(action, specific, 0x10);
    packet->waitType = 4;
    packet->parentUID = parentUID;
    packet->actionUID = actionUID;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlEffectFormatSkillBedPath(specific, buffer);
    effectPacket = btlFormationCreateNamedPacket(formation, buffer, 0);
    effectPacket->waitType = 4;
    effectPacket->parentUID = parentUID;
    effectPacket->actionUID = actionUID;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);
    formPacket = btlFormationCreatePacket(formation, action->unit, leader->unit, 0, 0);
    formPacket->waitType = 4;
    formPacket->parentUID = effectPacket->uid;
    formPacket->actionUID = actionUID;
    btlPacketRegister(formPacket, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateChannelCuePacket(0xc, 2, action->roundUpNoLethalResults != 0 ? 0x13 : 0x14);
    packet->waitType = 5;
    packet->parentUID = formPacket->uid;
    packet->preUpdateDelay = 0xf;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);

    delay = 0;
    hitDelay = btlCommandGetHitSpacing(skillId);
    for (j = 0; j < action->target.targetedCount; j++)
    {
        targetAction = action->target.targetedActions[j];
        resultFlags = func_002b9640(&targetAction->resolution.resultCount);
        if (targetAction->resolution.repelled != 0)
        {
            resultAction = action;
        }
        else
        {
            resultAction = targetAction;
        }
        packet = btlPacketCreateHpRatio(resultAction->unit);
        packet->actionUID = actionUID;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        movePacket = btlFormationCreatePacket(formation, action->unit, resultAction->unit, 1, resultFlags | 0x1000);
        movePacket->waitType = 4;
        movePacket->parentUID = effectPacket->uid;
        movePacket->preUpdateDelay = delay;
        movePacket->actionUID = actionUID;
        btlPacketRegister(movePacket, BTLPACKET_TYPE_3D);
        packet = btlSoundCreateChannelCuePacket(0xa, 0, 4);
        packet->waitType = 0xb;
        packet->parentUID = movePacket->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        if (targetAction->resolution.repelled != 0)
        {
            packet = btlFormationCreatePacket(gBtl->effectFormations[0x1a], action->unit, targetAction->unit, 1, 0);
            packet->waitType = 0xb;
            packet->parentUID = movePacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        if (targetAction->resolution.hitOutcome == BTL_HIT_OUTCOME_ABSORB)
        {
            packet = btlFormationCreatePacket(gBtl->effectFormations[0x1b], action->unit, resultAction->unit, 1, 0);
            packet->waitType = 0xb;
            packet->parentUID = movePacket->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        for (k = 0; k < targetAction->resolution.resultCount; k++)
        {
            animPacket = btlUnitCreateAnimPacket(resultAction->unit, targetAction->results[k].reactionAnimId, 0, 1.0f, 0);
            animPacket->waitType = 0xb;
            animPacket->parentUID = movePacket->uid;
            animPacket->actionUID = actionUID;
            btlPacketRegister(animPacket, BTLPACKET_TYPE_1);
            packet = btlUnitCreateRotateTowardUnitPacket(targetAction->unit, action->unit, BTLUNIT_ROTATE_FLAG_SNAP);
            packet->waitType = 5;
            packet->parentUID = animPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            hitPacket = btlTargetCreateResultPacket(action, resultAction, &targetAction->results[k], targetAction->resolution.hitOutcome, targetAction->resolution.hitKind);
            hitPacket->waitType = 5;
            hitPacket->parentUID = animPacket->uid;
            hitPacket->actionUID = actionUID;
            btlPacketRegister(hitPacket, BTLPACKET_TYPE_1);
            packet = btlTargetCreateBuffClearPacket(targetAction);
            packet->waitType = 5;
            packet->parentUID = animPacket->uid;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            if (j == action->target.targetedCount - 1 && k == targetAction->resolution.resultCount - 1)
            {
                packet = btlTargetCreateBuffClearPacket(action);
                packet->waitType = 5;
                packet->parentUID = animPacket->uid;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
            if (k == 0 && targetAction->results[k].hpDelta != 0)
            {
                packet = btlPacketCreateUnitCounter(resultAction->unit, 0, 0);
                packet->waitType = 5;
                packet->parentUID = animPacket->uid;
                packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_2D);
            }
            if (targetAction->results[k].flags & BTL_RESULT_FLAG_CLEAR_DOWN)
            {
                btlTargetResultReset(&statusResult);
                statusResult.clearStatusFlags = 0x100000;
                packet = btlTargetCreateResultPacket(targetAction, targetAction, &statusResult, 1, 1);
                packet->waitType = 4;
                packet->parentUID = parentUID;
                packet->actionUID = actionUID;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                if (targetAction->results[k].flags & BTL_RESULT_FLAG_ANIMATE_CLEAR_DOWN)
                {
                    packet = btlUnitCreateAnimPacket(targetAction->unit, BTLUNIT_ANIM_GET_UP, 0, 1.0f, 0);
                    packet->waitType = 4;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                    packet = btlUnitCreateWaitIdleAnimPacket(targetAction->unit);
                    packet->waitType = 4;
                    packet->parentUID = animPacket->uid;
                    packet->actionUID = actionUID;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
            }
            packet = btlFormationCreate050aPacket(action->unit, resultAction->unit, specific, targetAction->resolution.hitOutcome, targetAction->resolution.hitKind, k, targetAction->resolution.resultCount, &targetAction->results[k]);
            packet->waitType = 5;
            packet->parentUID = animPacket->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            packet->actionUID = actionUID;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        }
        delay += hitDelay;
    }
    lightPacket = btlMainCreateFieldLightBlendPacket(0x10);
    lightPacket->waitType = 4;
    lightPacket->parentUID = animPacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_1);
    lightPacket = btlMainCreateFadePacket(0x10, 0);
    lightPacket->waitType = 4;
    lightPacket->parentUID = animPacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_1);
    lightPacket = btlMainCreateColorFadePacket(0x10);
    lightPacket->waitType = 4;
    lightPacket->parentUID = animPacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_1);
    lightPacket = btlMainCreateUnitFadeInPacket(8);
    lightPacket->waitType = 4;
    lightPacket->parentUID = movePacket->uid;
    lightPacket->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
    lightPacket->actionUID = actionUID;
    btlPacketRegister(lightPacket, BTLPACKET_TYPE_0);
    waitFormPacket = btlFormationDispatchPacketNew(NULL, NULL, NULL);
    waitFormPacket->waitType = 4;
    waitFormPacket->parentUID = movePacket->uid;
    waitFormPacket->preUpdateWait.type = 4;
    waitFormPacket->preUpdateWait.value = formPacket->uid;
    waitFormPacket->actionUID = actionUID;
    btlPacketRegister(waitFormPacket, BTLPACKET_TYPE_1);
    btlFormationReleaseState(formation);
    btlActionSetState(action, BTLACTION_STATE_PACKET);
}
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_common_subs reset

// FUN_002990f0
void btlActionInitStatePacket(BtlAction* action)
{
    (void)action;
}
// FUN_00299100
void btlActionUpdateStatePacket(BtlAction* action)
{
    if (btlPacketFindFirstWaitTargetByActionUID(action->uid, BTL_UIDMAX) == NULL)
    {
        btlActionSetState(action, BTLACTION_STATE_END);
    }
}

/* Init of the END state: starts the end-of-turn event scene when one is pending, otherwise stays in END. */
// FUN_00299170
void btlActionInitStateEnd(BtlAction* action)
{
    if (action->flags & BTLACTION_FLAG_COMBO_ATTACK)
    {
        gBtl->flags |= BTL_FLAG_RESET_PENDING;
        gBtl->pendingResetFlags |= (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
        action->flags &= ~BTLACTION_FLAG_COMBO_ATTACK;
    }
    action->flags &= ~0x100;

    if (action->flags & BTLACTION_FLAG_RESET_LOOKAT_ON_END)
    {
        gBtl->flags |= BTL_FLAG_RESET_PENDING;
        gBtl->pendingResetFlags |= BTL_RESET_LOOKAT_OFF;
        action->flags &= ~0x200;
    }

    if (btlVoiceStartActionEndEvent(action) != 0)
    {
        action->evtFunc = btlVoiceUpdateActionEndEvent;
        action->stateAfterEvt = BTLACTION_STATE_END;
        btlActionSetState(action, BTLACTION_STATE_EVENT);
    }
    else
    {
        action->flags &= (u16)~(BTL_ACTION_FLAG_HIT_WEAK | BTL_ACTION_FLAG_HIT_CRITICAL | BTL_ACTION_FLAG_DOWN);
    }
}
/* Update of the END state: waits for the packets, counts the turn, decides with btlCheckBattleEnd whether the battle is
 * over, passes the turn or keeps it (extra actions), advances the turn timers, applies poison and the all-out attack
 * check, and goes to ENDHOME, ROUNDUPMES, EXIT or STANDBY. */
// FUN_00299270
void btlActionUpdateStateEnd(BtlAction* action)
{
    if ((gBtl->flags & BTL_FLAG_ENDING) == 0)
    {
        if ((action->flags & BTLACTION_FLAG_ROUNDUP_READY) && btlActionCanRoundUp(action) != 0)
        {
            if (btlPacketCountById(BTLMESSAGE_PACKET_SKILLNAME) != 0)
            {
                return;
            }
            if (btlPacketCountById(BTLMESSAGE_PACKET_CAST) != 0)
            {
                return;
            }
            btlActionSetState(action, BTLACTION_STATE_ROUNDUPMES);
            return;
        }

        if ((action->flags & (0x8000 | BTLACTION_FLAG_QUEUED_TURN)) == 0)
        {
            action->turnCount++;
        }

        if (btlCheckBattleEnd() == 0)
        {
            if ((action->flags & (0x8000 | BTLACTION_FLAG_QUEUED_TURN)) == 0)
            {
                if (action->rageActionsLeft > 0)
                {
                    if (action->oneMoreCount == 0 && datCalcIsDead(action->unit->datUnit, 0) == 0)
                    {
                        action->rageActionsLeft--;
                    }
                    else
                    {
                        action->rageActionsLeft = 0;
                    }
                }

                if (action->oneMoreCount == 0 && action->rageActionsLeft == 0)
                {
                    datCalcAdvanceBuffTurns(action->unit->datUnit);
                    btlActionUpdateTurnTimers(1);
                    btlOrderFinishAction(action);
                }
                else
                {
                    btlOrderFinishExtraTurnStep(action);
                    btlActionUpdateTurnTimers(0);
                }
            }
            else
            {
                btlOrderFinishAction(action);
            }
        }
        else
        {
            gBtl->flags |= BTL_FLAG_ENDING;
        }

        action->flags &= 0x7fff;
        if ((gBtl->flags & BTL_FLAG_ENDING) == 0)
        {
            if ((action->flags & BTLACTION_FLAG_ESCAPED) == 0)
            {
                btlActionSetState(action, BTLACTION_STATE_ENDHOME);
            }
            else
            {
                btlOrderRemoveActionAll(action);
                if (action->unit->genus == UNIT_GENUS_EC)
                {
                    datCalcSetBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DEAD);
                    datCalcSetHp(action->unit->datUnit, 0);
                }

                if (btlCheckBattleEnd() != 0)
                {
                    gBtl->flags |= BTL_FLAG_ENDING;
                }
                btlActionSetState(action, BTLACTION_STATE_EXIT);
            }
        }
        else
        {
            if (datCalcIsDead(action->unit->datUnit, 0) != 0)
            {
                btlTargetAddEnemyRewards(action);
                btlActionSetState(action, BTLACTION_STATE_STANDBY);
            }
        }
    }
}

/* Init of the ENDHOME state: moves a live, able unit back to its home cell when it stands away from it (move packet),
 * otherwise goes straight to STANDBY. */
// FUN_00299520
void btlActionInitStateEndHome(BtlAction* action)
{
    BtlPacket* packet;
    BtlUnit* unit = action->unit;
    BtlUnit* moveUnit;
    RwV3d homePos;
    u16 allowMove;
    u16 unitId;
    u16 speedIndex;
    const BtlEnemyActorRecord* enemyRecords;

    action->stateLatch = 0;
    if (datCalcIsDead(unit->datUnit, 0) != 0)
    {
        if ((unit->flags3 & BTLUNIT_FLAG3_UNK40) != 0)
        {
            gBtl->flags |= BTL_FLAG_RESET_PENDING;
            gBtl->pendingResetFlags |= (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
        }
        btlActionSetState(action, BTLACTION_STATE_STANDBY);
        return;
    }
    if (action == btlOrderGetActionPlaying())
    {
        btlActionSetState(action, BTLACTION_STATE_STANDBY);
        return;
    }
    if ((gBtl->flags & BTL_FLAG_RESET_PENDING) != 0 && (gBtl->pendingResetFlags & BTL_RESET_FORMATION) != 0)
    {
        return;
    }
    if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN) != 0)
    {
        return;
    }
    btlUnitGetHomeAndFocus(unit, &homePos, NULL, NULL);
    if (action->unit->genus == UNIT_GENUS_PC)
    {
        action->stateLatch = 1;
    }
    if (btlTargetGetHorizontalDistance(&unit->pos, &homePos) > 75.0f)
    {
        speedIndex = 2;
        allowMove = !(gBtlSkillTable[(u32)action->target.specificId].flags & BTL_SKILL_FLAG_WEAPON);
        moveUnit = action->unit;
        unitId = moveUnit->datUnit->id;
        switch (moveUnit->genus)
        {
        case UNIT_GENUS_PC:
            break;
        case UNIT_GENUS_EC:
            enemyRecords = gBtlEnemyActorRecordTable;
            speedIndex = enemyRecords[unitId].anim[2 + allowMove].second;
            break;
        default:
            break;
        }
        packet = btlUnitCreateMovePacket(moveUnit, &homePos, gBtlMoveSpeeds[speedIndex], 0);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        action->stateLatch = 1;
    }
}
// FUN_00299760
void btlActionUpdateStateEndHome(BtlAction* action)
{
    RwV3d rot;
    BtlPacket* rotPacket;

    if (!btlUnitIsMoving(action->unit))
    {
        if (action->stateLatch == true)
        {
            btlUnitGetHomeAndFocus(action->unit, NULL, NULL, &rot);

            rotPacket = btlUnitCreateRotatePacket(action->unit, &rot, 0);
            rotPacket->actionUID = action->uid;
            btlPacketRegister(rotPacket, BTLPACKET_TYPE_1);
        }

        btlActionSetState(action, BTLACTION_STATE_STANDBY);
    }
}

/* Init of the DEAD state: removes the action from the order, plays the unit's fade-out and death effect packet and
 * sound, and updates the panels. */
// FUN_00299800
void btlActionInitStateDead(BtlAction* action)
{
    BtlPacket* packet;
    BtlUnit* unit;
    u32 flags;

    unit = action->unit;
    btlOrderRemoveActionAll(action);
    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        datCalcClearAllBuffs(unit->datUnit);
        if (unit->datUnit->aiTactic == AI_TACTIC_ORGIA_MODE)
        {
            unit->datUnit->aiTactic = AI_TACTIC_ACT_FREELY;
        }
        break;
    case UNIT_GENUS_EC:
        datRequestCountEnemyDefeat((s16)unit->charId);
        btlTargetAddEnemyRewards(action);
        flags = unit->flags3;
        if ((flags & BTLUNIT_FLAG3_DEAD_POSE) == 0)
        {
            if ((flags & BTLUNIT_FLAG3_SKIP_DEATH_FADE) == 0)
            {
                packet = btlUnitCreateColorFadePacket(unit, 0xffffff, 6, 0, BTLUNIT_COLORFADE_PARALLEL_4, 0);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                packet = btlFormationCreatePacket(gBtl->effectFormations[0x23], unit, unit, 0, 0);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_3D);
                packet = btlSoundCreateChannelCuePacket(10, 2, 8);
                packet->actionUID = action->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
            }
        }
        flags = unit->flags3;
        if ((flags & BTLUNIT_FLAG3_UNK40) == 0 && (flags & BTLUNIT_FLAG3_IN_BATTLE) != 0)
        {
            unit->flags3 = flags & ~8;
            bpRootRebuildPartyPanels();
        }
        break;
    }
}
/* Update of the DEAD state: goes to EXIT when the unit is dead, otherwise puts the action back into the order and
 * returns it to STANDBY. */
// FUN_00299990
void btlActionUpdateStateDead(BtlAction* action)
{
    BtlUnit* unit;

    unit = action->unit;
    switch (unit->genus)
    {
        case UNIT_GENUS_PC:
            if (!datCalcIsDead(unit->datUnit, 0))
            {
                unit->flags3 &= ~BTLUNIT_FLAG3_DEAD;

                btlOrderAddAction(action);
                btlActionSetState(action, BTLACTION_STATE_STANDBY);
            }
            break;

        case UNIT_GENUS_EC:
            if (!(unit->flags3 & BTLUNIT_FLAG3_UNK40))
            {
                btlActionSetState(action, BTLACTION_STATE_EXIT);
            }
            else
            {
                if (!datCalcIsDead(unit->datUnit, 0))
                {
                    unit->flags3 &= ~BTLUNIT_FLAG3_DEAD;

                    btlOrderAddAction(action);
                    btlActionSetState(action, BTLACTION_STATE_STANDBY);
                }
            }
    }
}

// FUN_00299aa0
void btlActionInitStateExit(BtlAction* action)
{
    if (action->activeFlags & (1 << 0))
    {
        if (action->unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
        {
            action->unit->flags3 &= ~BTLUNIT_FLAG3_IN_BATTLE;
            bpRootRebuildPartyPanels();
        }
    }
}
/* measured: btlActionUpdateStateExit nd 298 -> 0 with loop invariants and lifetimes enabled (loop invariants alone: nd 42). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the EXIT state: when the action's unit has no pending packets, finishes a dead enemy or an escaped party
 * member (removes it from the start info, clears its statuses), releases the unit and marks the action finished. */
// FUN_00299b00
void btlActionUpdateStateExit(BtlAction* action)
{
    BtlUnit* unit;

    if (action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) {
        unit = action->unit;
        if (unit->packetCount != 0) {
            return;
        }
        switch (unit->genus) {
        case UNIT_GENUS_PC:
            if (action->flags & BTLACTION_FLAG_ESCAPED) {
                DatUnitPc* found = NULL;
                u16 i;

                for (i = 0; i < 4u; i++) {
                    DatUnitPc* current = gBtl->startInfo.partyUnits[i];

                    if (current != NULL && current->base.unit == unit->datUnit) {
                        found = gBtl->startInfo.partyUnits[i];
                        break;
                    }
                }
                if (found == NULL) {
                    for (i = 0; i < 3u; i++) {
                        DatUnitGenusBase* group = gBtl->startInfo.extraUnits[i].genus;

                        if (group != NULL && group->unit == unit->datUnit) {
                            found = (DatUnitPc*)group;
                            break;
                        }
                    }
                }
                if (found != NULL) {
                    found->battleParticipationFlags &= ~DATUNITPC_PARTICIPATING;
                }
                datCalcClearBadStatus(unit->datUnit, ~(UNIT_BADSTATUS_POISON | UNIT_BADSTATUS_DEAD));
                datCalcClearAllBuffs(unit->datUnit);
                if (unit->datUnit->aiTactic == AI_TACTIC_ORGIA_MODE) {
                    unit->datUnit->aiTactic = AI_TACTIC_ACT_FREELY;
                }
            }
            break;
        case UNIT_GENUS_EC:
            if (datCalcIsDead(unit->datUnit, 0) != 0) {
                datUnitEcRemoveEnemy(gBtl->startInfo.enmUnits, action->unit->datUnit);
            }
            break;
        }
        btlUnitRelease(action->unit);
        action->unit = NULL;
        action->activeFlags &= ~BTLACTION_ACTIVE_HAS_UNIT;
        bpRootRebuildPartyPanels();
    }
    btlActionDisableUpdate(action);
    btlCameraClearActionRefs(action);
    action->activeFlags |= BTLACTION_ACTIVE_FINISHED;
}
#pragma pop

// FUN_00299d20
void btlActionInitStateTest(BtlAction* action)
{
    // nothing
}
// FUN_00299d30
void btlActionUpdateStateTest(BtlAction* action)
{
    btlActionSetState(action, BTLACTION_STATE_COMMAND);
}

// FUN_00299d60
void btlActionSetState(BtlAction* action, u16 btlState)
{
    action->oldState = action->currState;
    action->currState = btlState;
    action->stateTimer = 0;

    sActionStateTable[btlState].init(action);
}

// FUN_00299db0. 'delay' = number of frames
void btlActionSetStateWithDelay(BtlAction* action, u16 btlState, u16 delay)
{
    if (delay == 0)
    {
        action->pendingState = BTLACTION_STATE_NON;
        action->pendingStateTimer = 0;

        action->oldState = action->currState;
        action->currState = btlState;
        action->stateTimer = 0;

        sActionStateTable[btlState].init(action);

        return;
    }

    action->pendingState = btlState;
    action->pendingStateTimer = delay;
}

// FUN_00299e30
void btlActionEnableUpdate(BtlAction* action)
{
    action->flags |= BTLACTION_FLAG_UPDATE_ENABLED;
}

// FUN_00299e50
void btlActionDisableUpdate(BtlAction* action)
{
    action->flags &= ~BTLACTION_FLAG_UPDATE_ENABLED;
}

// FUN_00299e70
void btlActionSetUnit(BtlAction* action, BtlUnit* unit)
{
    action->unit = unit;
    action->activeFlags |= BTLACTION_ACTIVE_HAS_UNIT;
}

/* The selection/packet uid is independent of id (cycles from 1 to 0x0ffffffe), rand and the unit data key
 * charId. pendingState waits on its timer; queuedState is the entry state for the priority queue. */
// FUN_00299e90
BtlAction* btlActionCreate()
{
    BtlAction* action;
    u32 id;

    action = RwMalloc(sizeof(BtlAction), rwMEMHINTDUR_GLOBAL);
    memset(action, 0, sizeof(BtlAction));

    btlTargetInit(&action->target);

    action->pendingState = BTLACTION_STATE_NON;
    action->state = 8;
    action->uid = btlGetUID();

    if (sNextId >= BTLACTION_IDMAX)
    {
        sNextId = 1;
    }

    id = sNextId;
    sNextId++;
    action->id = id;
    action->idleWeaponAnimTimer = -1;
    action->idleMoveDelay = datCalcRand(60);
    action->next = NULL;

    if (gBtl->actionList.tail != NULL)
    {
        gBtl->actionList.tail->next = action;
        action->prev = gBtl->actionList.tail;
    }
    else 
    {
        action->prev = NULL;
    }
    
    gBtl->actionList.tail = action;

    action->oldState = action->currState;
    action->currState = BTLACTION_STATE_NON;
    action->stateTimer = 0;

    sActionStateTable[BTLACTION_STATE_NON].init(action);

    return action;
}

/* For a pending state with a positive timer, decrement first. Skip the pass if time remains; on expiry run
 * init and clear pending. Then activeFlags mask 4 suppresses both update and removal. Otherwise
 * update-enabled actions run update and add two ticks; only the disabled branch checks FINISHED for unlink. */
// FUN_00299fb0
void btlActionUpdateAll()
{
    BtlAction* curr;
    BtlAction* prev;
    u32 canUpdateAction;
    u32 currState;
    u32 pendingState;
    const BtlActionStateEntry* stateEntry;

    curr = gBtl->actionList.tail;
    while (curr != NULL)
    {
        prev = curr->prev;
        canUpdateAction = true;

        if (curr->pendingState != BTLACTION_STATE_NON &&
            curr->pendingStateTimer > 0)
        {
            if (--curr->pendingStateTimer == 0)
            {
                currState = curr->currState;
                pendingState = curr->pendingState;
                curr->oldState = currState;
                curr->currState = pendingState;
                curr->stateTimer = 0;

                sActionStateTable[pendingState].init(curr);

                curr->pendingState = BTLACTION_STATE_NON;
            }
            else 
            {
                canUpdateAction = false;
            }
        }

        if (canUpdateAction && !(curr->activeFlags & (1 << 2)))
        {
            if (curr->flags & BTLACTION_FLAG_UPDATE_ENABLED)
            {
                stateEntry = &sActionStateTable[curr->currState];
                stateEntry->update(curr);

                curr->stateTimer += 2;
            }
            else if (curr->activeFlags & BTLACTION_ACTIVE_FINISHED)
            {
                if (curr->prev != NULL)
                {
                    curr->prev->next = curr->next;
                }

                if (curr->next != NULL)
                {
                    curr->next->prev = curr->prev;
                }
                else 
                {
                    gBtl->actionList.tail = curr->prev;
                }

                RwFree(curr);
            }
        }

        curr = prev;
    }
}

/* Free the action list from the tail backward without releasing units or clearing the separate head pointer.
 * Battle teardown releases the units next. */
// FUN_0029a140
void btlActionDestroyAll()
{
    BtlAction* currAction;
    BtlAction* prevAction;

    currAction = gBtl->actionList.tail;
    while (currAction != NULL)
    {   
        prevAction = currAction->prev;
        if (prevAction != NULL)
        {
            prevAction->next = currAction->next;
        }

        if (currAction->next != NULL)
        {
            currAction->next->prev = currAction->prev;
        }
        else
        {
            gBtl->actionList.tail = currAction->prev;
        }

        RwFree(currAction);

        currAction = prevAction;
    }
}

// FUN_0029a1d0
BtlAction* btlActionFindByUnit(BtlUnit* unit)
{
    BtlAction* action;

    action = gBtl->actionList.tail;
    while (action != NULL)
    {
        if (action->unit == unit)
        {
            return action;
        }

        action = action->prev;
    }

    return NULL;
}

// FUN_0029a210
BtlAction* btlActionFindById(u32 id)
{
    BtlAction* action;

    action = gBtl->actionList.tail;
    while (action != NULL)
    {
        if (action->id == id)
        {
            return action;
        }

        action = action->prev;
    }

    return NULL;
}

#include "Battle/battle.h"
#include "Battle/btlSkillData.h"
#include "Battle/btlBoss.h"
#include "include_asm.h"
#include "PackedRgba.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/btlFade.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Scene/mt_scene.h"
#include "Graphics/Model/mdlFile.h"
#include "Graphics/Model/mdlEffectLightState.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_fade.h"
#include "temporary.h"
#include "Battle/btlAction.h"
#include "Battle/btlFormation.h"
#include "Battle/btlUnit.h"
#include "Battle/btlPacketCreators.h"
#include "rw/rwcore.h"
#include "rw/rtquat.h"
#include "Battle/btlMainTwinTypes.h"
#include "h_pad.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Kernel/Kwln/kwln.h"
#include "Battle/btlEfficacy.h"
#include "Battle/btlCamera.h"
#include "Battle/btlEffect.h"
#include "Battle/btlSound.h"
#include "Battle/btlSupport.h"
#include "Battle/btlBossElizabeth.h"
#include "Battle/btlVoice.h"
#include "h_snd.h"
#include "Main/Battle/Result/br_root.h"
#include "Battle/btlCallsCommon.h"
#include "Battle/btlMain.h"
#include "GameIds/elementIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "GameIds/equipEffectIds.h"
#include "g_flags.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/Battle/Data/datBuffIds.h"
#include "GameIds/itemIds.h"
#include "Battle/btlStartInfo.h"
#include "rw/rwResourceStream.h"


/* Result of the quaternion pair preparation FUN_004be310: the two endpoints, the angle between them
 * and whether they are close enough to blend linearly. */
typedef struct BtlMainSlerpResult
{
  f32 current0;
  f32 current1;
  f32 current2;
  f32 current3;
  f32 next0;
  f32 next1;
  f32 next2;
  f32 next3;
  f32 angle;
  s32 mode;
} BtlMainSlerpResult;
void FUN_004be310(RtQuat* first, RtQuat* second, BtlMainSlerpResult* cache);
void FUN_0048d370(void* spline, s32 index, RwV3d* position);

/* Recovered battle-misc support prelude */
typedef struct BtlMainColorWork BtlMainColorWork;
typedef struct BtlMainFadeWork BtlMainFadeWork;
typedef struct BtlUnitTintWork BtlUnitTintWork;
typedef struct BtlMainLerpWork
{
    RwRGBAReal value;
    RwRGBAReal target;
    u32 totalFrames;
    u32 currentFrame;
} BtlMainLerpWork;
typedef struct BtlMainTintFadeWork
{
    RwRGBAReal start; // 0x00
    u32 duration;     // 0x10
    u32 counter;      // 0x14
} BtlMainTintFadeWork;
#define CONCAT13(a, b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
u32 btlMainFieldColorFadePacketUpdate(void *workData);
u32 btlMainUpdateFieldLightBlendPacket(void* work);
u32 btlMainUpdateColorWorkPacket(void* workData);
u32 btlMainUpdateFadePacket(void* workData);
u32 btlMainUpdateTintPacket(void* workData);
u32 btlMainUpdateColorFadePacket(void* workData);
u32 btlMainUpdateOtherUnitsFadeOutPacket(void* workData);
u32 btlMainUpdateUnitFadeInPacket(void* work);
void btlMainBlendCameraKeyFrames(BtlCameraKeyFrame* out, BtlCameraKeyFrame* first, BtlCameraKeyFrame* second, f32 weight);
void btlMainEvalBezierPosition(BtlCameraCurve* curve, f32* outPos, f32 t);
void btlMainEvalLinearPosition(BtlCameraCurve* curve, RwV3d* outPos, f32 t);
void btlMainEvalSlerpRotation(BtlCameraCurve* curve, RtQuat* rotation, f32 time);
extern f32 gSinPolyC13A;
extern f32 gSinPolyC13B;
extern f32 gSinPolyC3B;
extern RwRGBA gBtlCharTint;
/* Skill effect table, 0x2c bytes per selector. */

#define BTL_U16(offset) (*(u16*)((u8*)gBtl + (offset)))
#define BTL_U32(offset) (*(u32*)((u8*)gBtl + (offset)))
#define BTL_PACKET_U16(packet, offset) (*(u16*)((u8*)(packet) + (offset)))


/* Work of the scene color packet (0x6c bytes): per light a target color and the scene's value
 * captured on the first frame. */
struct BtlMainColorWork
{
    RwRGBAReal target0;     // 0x00
    RwRGBAReal current0;    // 0x10
    RwRGBAReal target1;     // 0x20
    RwRGBAReal current1;    // 0x30
    RwRGBAReal target2;     // 0x40
    RwRGBAReal current2;    // 0x50
    u32 totalFrames;        // 0x60
    u32 currentFrame;       // 0x64
    u16 flags;              // 0x68
    u16 pad_6a;
};

/* Work of the light fade packet (0x5c bytes): the five colours it started from (scene tint, field ambient, field directional, character
 * ambient, character directional), then the counters. */
struct BtlMainFadeWork
{
    RwRGBAReal start[5];    // 0x00
    u32 totalFrames;        // 0x50
    u32 currentFrame;       // 0x54
    u16 flags;              // 0x58
    u8 pad_5a[2];
};

/* Work of the unit tint packet (0x10 bytes). */
struct BtlUnitTintWork
{
    BtlAction* action;      // 0x00
    u32 totalFrames;        // 0x04
    u32 currentFrame;       // 0x08
    u16 selector;           // 0x0c
    u8 pad_0e[2];
};

extern RwRGBAReal gBtlUnitLightColorA;
extern RwRGBAReal gBtlUnitLightColorB;
/* The battle-effect light state (0x00957270, MdlEffectLightState in mdlEffect.c): the published matrix, the two scene light colours and the update
 * flag. The flag is declared unsized: a sized word would be gp-relative, retail stores it with lui/sw. */

RwRGBAReal* K_Scene_GetCharAmbLightColor(void);
void* K_Scene_GetResAmbLightColor(u16 resTypeId);
void* K_Scene_GetResDirLightMat(u16 resTypeId);
void K_Scene_SetFieldColorScale(const RwRGBAReal* color);

extern char sBtlRevivalMessageBmd[];

void bpRootStartIntroEffect();



void btlMainInitLightSetsFromScene(void);
extern s32 btlFadeIsActive(void);
void btlBossOnUnitLoad();
void btlOrderStop();
u32 btlTargetRollShuffleTime();
u32 btlCanReviveOnDefeat();
void nmMesWindowOpenCurrent(void* message);
void nmMesWindowRequestCurrentMessage();
void nmMesWindowSetCurrentDefaultChoice();
void nmMesWindowQueueCurrentChoice();
void FUN_0048d480(void* curve,s32 mode,f32 time,RwV3d* dst,void* aux);





void btlSoundStopBgmFade(u16 fadeDuration);
void btlBossInitEncounter();
u32 btlBossStart();
u32 btlSoundIsRecordPlaying(void);
void btlSoundStopBattleBgm(void);
void btlMainDestroySceneAndDisableLights(void);
void btlTimeLimitSetFrozen(s32 frozen);

u32 btlVoiceStartBattleStartEvent(BtlAction* action);
void btlOrderStart();
void bpRootCreatePartyPanels();
void nmMesWindowUpdateCurrentAndRelease();
void btlMainInitStateNon(BtlStateWork* work);
u32 btlMainUpdateStateNon(BtlStateWork* work);
void btlMainInitStateInit(BtlStateWork* work);
u32 btlMainUpdateStateInit(BtlStateWork* work);
void btlMainInitStateSceneSet(BtlStateWork* work);
u32 btlMainUpdateStateSceneSet(BtlStateWork* work);
void btlMainInitStateUnitCreate(BtlStateWork* work);
u32 btlMainUpdateStateUnitCreate(BtlStateWork* work);
void btlMainInitStateUnitLoad(BtlStateWork* work);
u32 btlMainUpdateStateUnitLoad(BtlStateWork* work);
void btlMainInitStateStart(BtlStateWork* work);
u32 btlMainUpdateStateStart(BtlStateWork* work);
void btlMainInitStateAction(BtlStateWork* work);
BtlPacket* btlVoiceCreateIdPacket(u16 voiceId);
u32 btlMainUpdateStateAction(BtlStateWork* work);
void btlMainInitStateRevivalMes(BtlStateWork* work);
u32 btlMainUpdateStateRevivalMes(BtlStateWork* work);
void btlMainInitStateRevival(BtlStateWork* work);
u32 btlMainUpdateStateRevival(BtlStateWork* work);
void btlMainInitStateWin(BtlStateWork* work);
u32 btlMainUpdateStateWin(BtlStateWork* work);
void btlMainInitStateEnemyDead(BtlStateWork* work);
u32 btlMainUpdateStateEnemyDead(BtlStateWork* work);
void btlMainInitStateCondition(BtlStateWork* work);
u32 btlMainUpdateStateCondition(BtlStateWork* work);
void btlMainInitStateLose(BtlStateWork* work);
u32 btlMainUpdateStateLose(BtlStateWork* work);
void btlMainInitStateFadeOut(BtlStateWork* work);
u32 btlMainUpdateStateFadeOut(BtlStateWork* work);
void btlMainInitStateEnd(BtlStateWork* work);
u32 btlMainUpdateStateEnd(BtlStateWork* work);
void btlMainInitStateResult(BtlStateWork* work);
u32 btlMainUpdateStateResult(BtlStateWork* work);
void btlMainInitStateExit(BtlStateWork* work);
u32 btlMainUpdateStateExit(BtlStateWork* work);
void btlMainInitStateTest(BtlStateWork* work);
u32 btlMainUpdateStateTest(BtlStateWork* work);
void btlMainInitStateMc(BtlStateWork* work);
u32 btlMainUpdateStateMc(BtlStateWork* work);

// 12 bytes
typedef struct 
{
    void (*init)(BtlStateWork* work);  // 0x00
    u32 (*update)(BtlStateWork* work); // 0x04
    const char* name;                  // 0x08
} BtlStateEntry;

// 00693760
static const BtlStateEntry sBtlStateTable[] =
{
    {NULL, NULL, "NULL"},
    {btlMainInitStateNon, btlMainUpdateStateNon, "NON"},
    {btlMainInitStateInit, btlMainUpdateStateInit, "INIT"},
    {btlMainInitStateSceneSet, btlMainUpdateStateSceneSet, "SCENE_SET"},
    {btlMainInitStateUnitCreate, btlMainUpdateStateUnitCreate, "UNIT_CREATE"},
    {btlMainInitStateUnitLoad, btlMainUpdateStateUnitLoad, "UNIT_LOAD"},
    {btlMainInitStateStart, btlMainUpdateStateStart, "START"},
    {btlMainInitStateAction, btlMainUpdateStateAction, "ACTION"},
    {btlMainInitStateRevivalMes, btlMainUpdateStateRevivalMes, "REVIVAL_MES"},
    {btlMainInitStateRevival, btlMainUpdateStateRevival, "REVIVAL"},
    {btlMainInitStateWin, btlMainUpdateStateWin, "WIN"},
    {btlMainInitStateEnemyDead, btlMainUpdateStateEnemyDead, "ENEMY DEAD"},
    {btlMainInitStateCondition, btlMainUpdateStateCondition, "CONDITION"},
    {btlMainInitStateLose, btlMainUpdateStateLose, "LOSE"},
    {btlMainInitStateFadeOut, btlMainUpdateStateFadeOut, "FADE_OUT"},
    {btlMainInitStateEnd, btlMainUpdateStateEnd, "END"},
    {btlMainInitStateResult, btlMainUpdateStateResult, "RESULT"},
    {btlMainInitStateExit, btlMainUpdateStateExit, "EXIT"},
    {btlMainInitStateTest, btlMainUpdateStateTest, "TEST"},
    {btlMainInitStateMc, btlMainUpdateStateMc, "MC"}
};

// FUN_0029b0e0
void btlMainInitStateNon(BtlStateWork* work)
{
}
// FUN_0029b0f0
u32 btlMainUpdateStateNon(BtlStateWork* work)
{
    return BTL_STATE_NULL;
}

// FUN_0029b100
void btlMainInitStateInit(BtlStateWork* work)
{
    btlSoundFadeOutChannel(3, 0);
    btlSoundFadeOutChannel(4, 0);
    btlSoundStopBgmFade(0);
    btlBossInitEncounter();
    datAddBattleCount(1);
}
// FUN_0029b160
u32 btlMainUpdateStateInit(BtlStateWork* work)
{
    return BTL_STATE_SCENESET;
}

// FUN_0029b170
void btlMainInitStateSceneSet(BtlStateWork* work)
{
    btlMainLoadScene();
}
/* Update of the SCENESET state: waits for the finish scene, creates the sound-bank and voice load packets (and the boss
 * pak), then goes to UNITCREATE. */
// FUN_0029b190
u32 btlMainUpdateStateSceneSet(BtlStateWork* work)
{
    BtlPacket* scenePacket;
    BtlPacket* soundPacket;
    s32 loadSound;
    if (btlMainTryLoadFinishScene() != 0 && btlPacketCount() == 0)
    {
        K_Scene_SetShouldSortChars(1);
        btlMainInitLightSetsFromScene();
        switch (datGetFlag(FLG_NAVI_MITSURU))
        {
        default:
            loadSound = 0;
            break;
        case 0:
            loadSound = 1;
            break;
        }
        scenePacket = btlVoiceCreateIdPacket(loadSound);
        btlPacketRegister(scenePacket, BTLPACKET_TYPE_1);
        soundPacket = btlVoiceCreateLoadPacket();
        soundPacket->waitType = 4;
        soundPacket->parentUID = scenePacket->uid;
        btlPacketRegister(soundPacket, BTLPACKET_TYPE_1);
        btlPacketRegister(btlBossCreateLoadPakPacket(), BTLPACKET_TYPE_1);
        return BTL_STATE_UNITCREATE;
    }
    return BTL_STATE_NULL;
}

#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Init of the UNITCREATE state: creates an action and a BtlUnit for every party member and enemy of the start info
 * (model, resource, formation slot), places the units, decides the opening side (btlTargetGetOpeningSide) and builds
 * the first turn order (btlOrderRebuild or the genus-first sorts). */
// FUN_0029B280
void btlMainInitStateUnitCreate(BtlStateWork* work)
{
    u32 slot;
    BtlUnit* unit;
    u64 parentUid;
    u32 partyCount;
    DatUnit* enemy;
    Battle* battle;

    parentUid = 0;
    partyCount = 0;
    for (; partyCount < 4; partyCount++) {
        Battle* currentBattle = gBtl;
        DatUnitPc* party = currentBattle->startInfo.partyUnits[partyCount];
        DatUnit* member;
        u16 id;
        if (party == NULL) {
            break;
        }
        member = party->base.unit;
        id = member->id;
        unit = btlActionCreateWithUnit(UNIT_GENUS_PC, id, member)->unit;
        unit->mdl = mdlSearch(unit->genus + 1, id, 0);
        if (unit->mdl == NULL) {
            BtlPacket* packet = btlUnitCreateModelPacket(unit, id,
                (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
                BTLUNIT_MODEL_LOAD_DEFER_REQUEST | BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME));
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
            packet->parentUID = parentUid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            parentUid = packet->uid;
        } else {
            u32 flags = unit->flags2 | BTLUNIT_FLAG2_UPDATE;
            unit->flags2 = flags;
            unit->flags2 = flags | BTLUNIT_FLAG2_REUSE_MODEL;
            unit->resTypeId = MT_Scene_CreateResModelCharDefault(id, unit->mdl);
            SceneDraw_SetDirectionalOnly(unit->resTypeId, 1);
            btlUnitApplyModelMode(unit, BTLUNIT_MODEL_FULL_SHADOW);
            btlUnitUpdateIdleAnimFromStatus(unit, 0);
            btlUnitAnimate(unit, unit->idleAnimId, 0, unit->idleAnimSpeed, unit->idleAnimMode);
            btlUnitSetRandomAnimFrame(unit);
            if (unit->mdl->runtimeData.cueState.owner.cue == NULL) {
                mdlFileRequestModelCue(unit->mdl);
            }
            btlUnitApplyModelMode(unit, BTLUNIT_MODEL_CUE_HOLD);
            btlUnitShowModel(unit);
        }
    }
    gBtl->partyCount = partyCount;
    enemy = gBtl->startInfo.enmUnits->base.unit;
    for (slot = 0; slot < 6; slot++, enemy++) {
        if (enemy->id != 0 && !datCalcIsDead(enemy, 0)) {
            s32 enemyId = enemy->id;
            btlActionCreateWithUnit(UNIT_GENUS_EC, enemyId, enemy);
        }
    }

    btlFormationPlaceUnits();
    battle = gBtl;
    if (battle->flags & BTL_FLAG_OPENING_ORDER) {
        s32 applyDistress = 0;
        const BtlEncountTable* encounter = &gEncountTbl[battle->startInfo.enmUnits->encountId];
        u32 flags = encounter->flags;
        if (flags & BTLENCOUNT_FLAG_20) {
            if (flags & BTLENCOUNT_FLAG_ENEMY_FIRST) {
                btlOrderMoveGenusFirst(UNIT_GENUS_EC);
            } else {
                btlBossReorderTurnOrder();
                gBtl->openingSide = 0;
            }
        } else {
            gBtl->openingSide = btlTargetGetOpeningSide();
            switch (gBtl->openingSide) {
            case 0:
                btlOrderRebuild();
                if (gBtl->startInfo.openingFlags & BTL_OPENING_EXISTING_SKIRMISH) {
                    u16 rotations = datCalcRand(12);
                    u32 j;
                    for (j = 0; j < rotations; j++) {
                        btlOrderFinishAction(btlOrderGetActionPlaying());
                    }
                }
                break;
            case 1:
                btlOrderMoveGenusFirst(UNIT_GENUS_PC);
                btlOrderMoveActionToFront(gBtl->actionList.head);
                gBtl->order.flags |= BTLORDER_FLAG_REROLL_AT_ENEMY_TURN;
                if (!(encounter->flags & BTLENCOUNT_FLAG_200)) {
                    bpRootSetIntroMode(0);
                    gBtl->flags |= BTL_FLAG_INTRO_EFFECT_PENDING;
                }
                applyDistress = 1;
                break;
            case 2:
                btlOrderMoveGenusFirst(UNIT_GENUS_EC);
                gBtl->order.flags |= BTLORDER_FLAG_REROLL_AT_PARTY_TURN;
                if (!(encounter->flags & BTLENCOUNT_FLAG_200)) {
                    bpRootSetIntroMode(1);
                    gBtl->flags |= BTL_FLAG_INTRO_EFFECT_PENDING;
                }
                break;
            }
        }
        if (gBtl->startInfo.openingFlags & BTL_OPENING_ENEMY_WILL_NOT_ENGAGE) {
            applyDistress = 1;
        }
        if (applyDistress && !(encounter->flags & BTLENCOUNT_FLAG_NO_OPENING_DISTRESS)) {
            u16 partyLevel = btlTargetGetAverageLevel(1, 0);
            s16 element = datCalcBadStatusFlagToElement(-1, UNIT_BADSTATUS_DISTRESS);
            for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next) {
                if (unit->datUnit != NULL && !(datCalcGetUnitAffinity(unit->datUnit, element) & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_UNK_29)) &&
                    partyLevel >= datCalcGetLevel(unit->datUnit) + 2) {
                    s32 roll = datCalcRand(DATCALC_RAND_PERCENT);
                    if (roll < 33) {
                        datCalcSetBadStatus(unit->datUnit, UNIT_BADSTATUS_DISTRESS);
                    }
                }
            }
        }
    }
}
#pragma pop
#pragma opt_loop_invariants reset

/* Waits for the unit packets and the panel, then starts the round: battle music, the face-off flag, every unit turned
 * to its formation facing, dead party members laid down and the living ones walked in from 150 units behind their
 * place, the passive auto-buffs of both sides (one skill or accessory per buff, or a party-wide skill), the fixed
 * reward of the encounter and the opening camera. */
/* measured: btlMainUpdateStateUnitCreate nd 70 -> 0 with opt_lifetimes on: the unit cursor and the side counter take a
 * register per loop (s1/s0 and s0/s1 in retail). */
// FUN_0029b760
#pragma push
#pragma opt_lifetimes on
u32 btlMainUpdateStateUnitCreate(BtlStateWork* work)
{
    RwV3d gridPos;
    RwV3d targetPos;
    RwV3d center;
    RwV3d start;
    RtQuat facing;
    BtlUnitList* list;
    BtlUnit* unit;
    BtlPacket* move;
    BtlPacket* packet;
    const BtlEncountTable* encounter;
    u16 genus;
    s32 hasAttack;
    s32 hasGuard;
    s32 hasEvasion;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the count is read unmasked (jal then bnez v0 at 0029bc58, 0029bca8, 0029bcf8). */
    extern s32 datCalcCountEquipmentWithEffect();

    if (btlPacketCount() == 0 && bpRootReturn0() == 0) {
        btlSoundPlayBgm();
        if (bpRootIsAnyTutorialPending() == 0 && btlTargetCanToggleRush() == 1) {
            gBtl->flags |= BTL_FLAG_RUSH_TOGGLE_ENABLED;
            bpRootClearRushSecondaryHideRequest();
        } else {
            gBtl->flags &= ~0x4000;
            btlTargetStopRush();
        }
        for (genus = 0; genus < 2; genus++) {
            list = &gBtl->unitLists[genus];
            for (unit = list->head; unit != NULL; unit = unit->next) {
                btlTargetAddUnitObstacle(unit, NULL);
                btlUnitGetHomeAndFocus(unit, NULL, &facing, NULL);
                btlUnitSetRot(unit, &facing);
            }
        }
        btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 0, &center, NULL, NULL, 1);
        for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
            btlUnitShowModel(unit);
            if (datCalcIsDead(unit->datUnit, 0) != 0) {
                datCalcSetBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD);
                datCalcSetHp(unit->datUnit, 0);
                unit->flags3 |= BTLUNIT_FLAG3_DEAD;
                btlUnitUpdateIdleAnimFromStatus(unit, 0);
                btlPacketRegister(btlSoundCreateClearCueFlag20Packet(unit), BTLPACKET_TYPE_1);
                btlPacketRegister(btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_DEAD, 0, 1.0f, 2), BTLPACKET_TYPE_1);
                btlPacketRegister(btlUnitCreateSetAnimFramePacket(unit, btlUnitGetModelAnimFrameCount(unit, BTLUNIT_ANIM_DEAD, 1.0f)), BTLPACKET_TYPE_1);
                btlPacketRegister(btlSoundCreateSetCueFlag20Packet(unit), BTLPACKET_TYPE_1);
            } else if (gBtl->partyCount > 1 && (gBtl->scriptFlags & BTL_SCRIPT_FLAG_BOSS_START) == 0) {
                btlUnitGetHomeAndFocus(unit, &gridPos, NULL, &targetPos);
                center.y = gridPos.y;
                start.x = gridPos.x - center.x;
                start.y = gridPos.y - center.y;
                start.z = gridPos.z - center.z;
                RwV3dNormalize(&start, &start);
                start.x *= 150.0f;
                start.y *= 150.0f;
                start.z *= 150.0f;
                start.x += center.x;
                start.y += center.y;
                start.z += center.z;
                btlUnitSetPos(unit, &start);
                move = btlUnitCreateMovePacket(unit, &gridPos, 0.4f, MOVE_PACKET_DIRECT);
                btlPacketRegister(move, BTLPACKET_TYPE_1);
                packet = btlUnitCreateRotatePacket(unit, &targetPos, 0);
                packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
                packet->parentUID = move->uid;
                btlPacketRegister(packet, BTLPACKET_TYPE_1);
                if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_STATUS_MASK) == 0 && datCalcIsLowHp(unit->datUnit) == 0) {
                    packet = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_IDLEWEAPON, 4, 1.0f, 0);
                    packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
                    packet->parentUID = move->uid;
                    packet->preUpdateDelay = 4;
                    btlPacketRegister(packet, BTLPACKET_TYPE_1);
                }
            }
        }
        for (genus = 0; genus < 2; genus++) {
            hasAttack = 0;
            hasGuard = 0;
            hasEvasion = 0;
            list = &gBtl->unitLists[genus];
            for (unit = list->head; unit != NULL; unit = unit->next) {
                if (unit->datUnit != NULL) {
                    if (datCalcHasSkill(unit->datUnit, SKILL_AUTO_MARAKU) != 0) {
                        hasAttack = 1;
                    }
                    if (datCalcHasSkill(unit->datUnit, SKILL_AUTO_MATARU) != 0) {
                        hasGuard = 1;
                    }
                    if (datCalcHasSkill(unit->datUnit, SKILL_AUTO_MASUKU) != 0) {
                        hasEvasion = 1;
                    }
                }
            }
            list = &gBtl->unitLists[genus];
            for (unit = list->head; unit != NULL; unit = unit->next) {
                if (unit->datUnit != NULL) {
                    if (datCalcHasSkill(unit->datUnit, SKILL_AUTO_TARUKAJA) != 0 || datCalcCountEquipmentWithEffect(unit->datUnit, EQUIP_EFFECT_AUTO_TARUKAJA) != 0 ||
                        hasGuard == 1) {
                        datCalcAddBuffLevelsByMask(unit->datUnit, DAT_BUFFMASK_ATTACK_UP, 1);
                    }
                    if (datCalcHasSkill(unit->datUnit, SKILL_AUTO_RAKUKAJA) != 0 || datCalcCountEquipmentWithEffect(unit->datUnit, EQUIP_EFFECT_AUTO_RAKUKAJA) != 0 ||
                        hasAttack == 1) {
                        datCalcAddBuffLevelsByMask(unit->datUnit, DAT_BUFFMASK_DEFENSE_UP, 1);
                    }
                    if (datCalcHasSkill(unit->datUnit, SKILL_AUTO_SUKUKAJA) != 0 || datCalcCountEquipmentWithEffect(unit->datUnit, EQUIP_EFFECT_AUTO_SUKUKAJA) != 0 ||
                        hasEvasion == 1) {
                        datCalcAddBuffLevelsByMask(unit->datUnit, DAT_BUFFMASK_HIT_EVASION_UP, 1);
                    }
                    unit->datUnit->flags &= 0xfbf7;
                }
            }
        }
        encounter = &gEncountTbl[gBtl->startInfo.enmUnits->encountId];
        if (encounter->rewardId != 0 && encounter->rewardCount > 0) {
            gBtl->result.rewards[0].personaId = encounter->rewardId;
            gBtl->result.rewards[0].count = encounter->rewardCount;
            gBtl->result.rewardCount = 1;
        }
        btlPacketRegister(btlCameraCreateSetStatePacket(NULL, BTLCAMERA_STATE_ENCOUNT), BTLPACKET_TYPE_0);
        if ((gBtl->scriptFlags & BTL_SCRIPT_FLAG_BOSS_START) == 0) {
            btlFadeStartImmediate();
        }
        btlTimeLimitSetPaused(0);
        btlTimeLimitSetFrozen(0);
        return BTL_STATE_UNITLOAD;
    }
    return BTL_STATE_NULL;
}
#pragma pop

// FUN_0029be40
void btlMainInitStateUnitLoad(BtlStateWork* work)
{
    BtlPacket* modelPacket;
    BtlPacket* formationPacket;
    u64 modelUID;
    u64 formationUID;
    BtlUnit* unit;
    BtlUnit* next;
    BtlPacket* effectPacket;
    BtlPacket* initPacket;
    BtlPacket* supportPacket;
    u32 firstUnit;
    u16 unitCount;
    s32 staggerMode;
    s32 loadSupport;

    firstUnit = 1;
    modelUID = 0;
    formationUID = 0;
    unitCount = 0;
    unit = gBtl->unitLists[UNIT_GENUS_EC].head;
    for (next = unit; next != NULL; next = next->next) {
        unitCount++;
    }
    // Retail 0029bea8..0029beac adds 1 to the comparison, so this mode is always nonzero.
    staggerMode = (unitCount < 4) + 1;
    for (; unit != NULL; unit = unit->next) {
        modelPacket = btlUnitCreateModelPacket(unit, unit->charId,
            (BTLUNIT_MODEL_LOAD_FULL_SHADOW | BTLUNIT_MODEL_LOAD_REGISTER_SCENE |
            BTLUNIT_MODEL_LOAD_START_INVISIBLE | BTLUNIT_MODEL_LOAD_DEFER_REQUEST |
            BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME));
        modelPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        modelPacket->parentUID = modelUID;
        btlPacketRegister(modelPacket, BTLPACKET_TYPE_1);
        modelUID = modelPacket->uid;

        if (!(gBtl->scriptFlags & BTL_SCRIPT_FLAG_BOSS_START)) {
            BtlPacket* tintPacket;

            formationPacket = btlFormationCreateSelfEffectPacket(gBtlShadowFormations[0], unit, 0, 0, 0);
            formationPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
            formationPacket->parentUID = modelPacket->uid;
            if (firstUnit == 1) {
                formationPacket->preUpdateDelay = 1;
            } else {
                formationPacket->preUpdateWait.type = BTLPACKET_WAIT_PACKET_UID_UPDATING;
                formationPacket->preUpdateWait.value = formationUID;
                formationPacket->preUpdateDelay = staggerMode ? 8 : 4;
            }
            btlPacketRegister(formationPacket, BTLPACKET_TYPE_3D);
            formationUID = formationPacket->uid;

            tintPacket = btlUnitCreateColorFadePacket(unit, -1, 8, 0, BTLUNIT_COLORFADE_PARALLEL_3, 1);
            tintPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
            tintPacket->parentUID = modelPacket->uid;
            tintPacket->preUpdateWait.type = BTLPACKET_WAIT_PACKET_UID_UPDATING;
            tintPacket->preUpdateWait.value = formationUID;
            tintPacket->preUpdateDelay = 29;
            btlPacketRegister(tintPacket, BTLPACKET_TYPE_1);
        } else {
            BtlPacket* tintPacket = btlUnitCreateColorFadePacket(unit, -1, 0, 0, BTLUNIT_COLORFADE_PARALLEL_3, 1);
            tintPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
            tintPacket->parentUID = modelPacket->uid;
            tintPacket->preUpdateDelay = 2;
            btlPacketRegister(tintPacket, BTLPACKET_TYPE_1);
            formationUID = tintPacket->uid;
        }
        firstUnit = 0;
    }

    effectPacket = btlEffectCreateLoadPacket();
    effectPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    effectPacket->parentUID = modelUID;
    btlPacketRegister(effectPacket, BTLPACKET_TYPE_1);

    initPacket = btlEffectCreateBattlePanelLoadPacket();
    initPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    initPacket->parentUID = effectPacket->uid;
    btlPacketRegister(initPacket, BTLPACKET_TYPE_1);

    switch (datGetFlag(FLG_NAVI_MITSURU)) {
    default:
        loadSupport = 0;
        break;
    case 0:
        loadSupport = 1;
        break;
    }
    supportPacket = btlSoundCreateBankLoadPacket(loadSupport);
    supportPacket->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    supportPacket->parentUID = initPacket->uid;
    btlPacketRegister(supportPacket, BTLPACKET_TYPE_1);
}
/* Update of the UNITLOAD state: waits for the fade and the unit packets, requests the first sound record, shows the
 * units and goes to START. */
// FUN_0029c110
u32 btlMainUpdateStateUnitLoad(BtlStateWork* work)
{
    BtlUnit* unit;
    u32 state;
    if ((gBtl->flags & BTL_FLAG_INTRO_EFFECT_PENDING) != 0 && btlFadeIsActive() != 1)
    {
        bpRootStartIntroEffect();
        gBtl->flags &= ~BTL_FLAG_INTRO_EFFECT_PENDING;
    }
    if (btlPacketCount() == 0 && (gBtl->flags & BTL_FLAG_INTRO_EFFECT_PENDING) == 0)
    {
        if (bpRootIsAnyTutorialPending() == 0)
        {
            btlPacketRegister(btlTargetCreateTargetPacket(gBtl->actionList.head, BTLSOUND_EVENT_BATTLE_START, 0, 0, 0), BTLPACKET_TYPE_1);
        }
        for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != ((void*)0); unit = unit->next)
        {
            if ((unit->flags3 & (1 << 3)) != 0)
            {
                btlUnitShowModel(unit);
            }
            else
            {
                btlUnitHideModel(unit);
            }
        }
        btlBossOnUnitLoad();
        state = BTL_STATE_START;
    }
    else
    {
        state = BTL_STATE_NULL;
    }
    return state;
}

// FUN_0029c250
void btlMainInitStateStart(BtlStateWork* work)
{
    if (gBtl->scriptFlags & BTL_SCRIPT_FLAG_BOSS_START)
    {
        btlFadeStart(3);
        btlBossStart();
    }
}
/* Update of the START state: when the panel, the packets and the battle-start event are idle, starts the battle-start
 * voice event; if none runs it starts the turn order (btlOrderStart) and goes to the ACTION state. */
// FUN_0029c290
u32 btlMainUpdateStateStart(BtlStateWork* work)
{
    u32 ret;

    if (bpRootIsIntroEffectActive() == 0 && btlPacketCount() == 0 && btlVoiceIsBattleStartEventRunning() == 0)
    {
        if (btlVoiceStartBattleStartEvent(gBtl->actionList.head) != 0)
        {
            ret = BTL_STATE_NULL;
        }
        else
        {
            btlOrderStart();
            bpRootCreatePartyPanels();
            gBtl->flags |= BTL_FLAG_COMBAT_ACTIVE;
            ret = BTL_STATE_ACTION;
        }
    }
    else
    {
        ret = BTL_STATE_NULL;
    }

    return ret;
}

// FUN_0029c330
void btlMainInitStateAction(BtlStateWork* work)
{
}
// FUN_0029C340
u32 btlMainUpdateStateAction(BtlStateWork* work)
{
    BtlUnit* unit;
    u16 aliveCount;
    u16 unitCount;
    BtlUnit* unit2;
    u16 battleMode;
    if ((gBtl->flags & BTL_FLAG_ENDING) != 0)
    {
        btlOrderStop();
        bpRootHidePartyPanelsForAction();
        bpRootRequestRushSecondaryHide();
        {
            battleMode = gBtl->endMode;
            switch (battleMode)
            {
            case BTL_END_WON:
            case BTL_END_ESCAPED:
                if (battleMode != BTL_END_ESCAPED)
                {
                    if (btlTargetRollShuffleTime(btlOrderGetActionPlaying()) == 1)
                    {
                        gBtl->result.flags |= 1;
                    }
                }
                else
                {
                    memset(&gBtl->result, 0, 0x44);
                }
                unitCount = 0;
                aliveCount = 0;
                for (unit = gBtl->unitLists[UNIT_GENUS_PC].tail; unit != NULL; unit = unit->prev)
                {
                    if (datCalcIsDead(unit->datUnit, 0) != 0)
                    {
                        unitCount++;
                    }
                    else
                    {
                        u16* idSlot = &gBtl->result.aliveIds[aliveCount]; /* element address as a value: scaled index before the battle pointer load, matching-levers E.5 */
                        *idSlot = unit->datUnit->id;
                        aliveCount++;
                        unitCount++;
                    }
                }
                gBtl->result.aliveCount = aliveCount;
                gBtl->result.unitCount = unitCount;
                gBtl->result.killCount = gBtl->killCount;
                if ((s32)gBtl->killCount > 0)
                {
                    gBtl->result.levelSum = (u32)((s32)gBtl->result.levelSum / (s32)gBtl->killCount);
                }
                gBtl->result.encountId = btlGetEncountId();
                for (unit2 = gBtl->unitLists[UNIT_GENUS_PC].tail; unit2 != NULL; unit2 = unit2->prev)
                {
                    if (unit2->datUnit != NULL)
                    {
                        datCalcClearBadStatus(unit2->datUnit, ~(UNIT_BADSTATUS_POISON | UNIT_BADSTATUS_DEAD));
                    }
                }
                gBtl->resultHandle = brRootStartBattleResult(&gBtl->result);
                battleMode = gBtl->endMode;
                if (battleMode == BTL_END_WON)
                {
                    return (gBtl->scriptFlags & BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE) != 0 ? BTL_STATE_ENEMYDEAD : BTL_STATE_WIN;
                }
            case BTL_END_LOST:
                if (battleMode == BTL_END_LOST)
                {
                    return btlCanReviveOnDefeat() != 0 ? BTL_STATE_REVIVALMES : BTL_STATE_LOSE;
                }
                return BTL_STATE_FADEOUT;
            }
        }
    }
    return BTL_STATE_NULL;
}
// FUN_0029c5d0
void btlMainInitStateRevivalMes(BtlStateWork* work)
{
    BtlPacket* packet;
    BtlAction* action;
    action = gBtl->actionList.head;
    nmMesWindowOpenCurrent(sBtlRevivalMessageBmd);
    nmMesWindowRequestCurrentMessage(1);
    nmMesWindowSetCurrentDefaultChoice(0);
    nmMesWindowQueueCurrentChoice(0);
    packet = btlFormationCreateResetPacket(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC, BTLFORMATION_RESET_LOW_12);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    btlPacketRegister(btlCameraCreateSetStatePacket(((void*)0), BTLCAMERA_STATE_NYXFEATHER), BTLPACKET_TYPE_0);
}
/* Update of the REVIVALMES state: updates the revival confirmation window; choice 0 (yes) goes to REVIVAL, any other
 * choice clears gBtl->flags bit 0x800000 and returns to ACTION. */
// FUN_0029c680
u32 btlMainUpdateStateRevivalMes(BtlStateWork* work)
{
    u32 ret;

    nmMesWindowUpdateCurrentAndRelease();
    if (nmMesWindowCurrentOpenState() == 0)
    {
        if (nmMesWindowGetCurrentChoice() == 0)
        {
            bpRootShowPartyPanelsAfterAction();
            ret = BTL_STATE_REVIVAL;
        }
        else
        {
            gBtl->flags &= ~0x800000;
            ret = BTL_STATE_ACTION;
        }
    }
    else
    {
        ret = BTL_STATE_NULL;
    }

    return ret;
}

/* Keep the saved packet and action lifetimes through the per-unit loop
 * (measured: scoped lifetimes nd 915 -> 0, after staging the stack objects). */
#pragma push
#pragma opt_lifetimes on
/* Init of the REVIVAL state: plays the revival effect on the party (formation, colour/tint packets, results that
 * restore HP and SP of every unit) and sets the SKILLEXEC_ONE camera. */
// FUN_0029c700
void btlMainInitStateRevival(BtlStateWork* work)
{
    u32 ambientColor;
    u32 fogColor;
    BtlTargetResult result;
    char formationName[128];
    BtlPacket* sound;
    s32 lightColor;
    BtlUnit* leader;
    BtlAction* unitAction;
    u16 maxHp;
    u16 maxSp;
    BtlPacket* impact;
    BtlAction* action;
    BtlPacket* packet;
    BtlUnit* unit;
    BtlPacket* move;
    u64 lastUid;
    struct BtlFormationState* formation;

    action = gBtl->actionList.head;
    lastUid = 0;
    formation = btlFormationAllocState(0);
    btlEffectFormatSkillBedPath(SKILL_PLUME_OF_DUSK_1B7, formationName);
    packet = btlFormationCreateNamedPacket(formation, formationName, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    sound = btlSoundCreateSkillSEPacket(SKILL_PLUME_OF_DUSK_1B7, 0);
    sound->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    sound->parentUID = packet->uid;
    sound->actionUID = action->uid;
    btlPacketRegister(sound, BTLPACKET_TYPE_1);
    btlMainGetCommandFieldColors(0x1b7, &ambientColor, &fogColor);
    packet = btlMainCreateColorLerpPacket(ambientColor, fogColor, 16);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    lightColor = btlMainGetCommandLightColor(0x1b7);
    btlMainGetCommandCharColors(0x1b7, &ambientColor, &fogColor);
    packet = btlMainCreateColorWorkPacket(lightColor, ambientColor, fogColor, 16, 0);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateTintPacket(btlMainGetCommandCharTint(0x1b7), 16);
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    leader = action->unit;
    move = btlFormationCreatePacket(formation, leader, leader, 0, 0);
    move->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    move->parentUID = sound->uid;
    move->actionUID = action->uid;
    btlPacketRegister(move, BTLPACKET_TYPE_3D);
    packet = btlSoundCreateCueQueuePacket(0);
    packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
    packet->parentUID = move->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
        unitAction = btlActionFindByUnit(unit);
        btlTargetResultReset(&result);
        maxHp = datCalcGetMaxHp(unit->datUnit);
        maxSp = datCalcGetMaxSp(unit->datUnit);
        result.hpDelta = maxHp - datCalcGetHp(unit->datUnit);
        result.spDelta = maxSp - datCalcGetSp(unit->datUnit);
        if (datCalcIsDead(unit->datUnit, 0)) {
            result.otherStatusFlags = 0x80000;
        }
        packet = btlPacketCreateHpRatio(unit);
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        move = btlFormationCreatePacket(formation, unit, unit, 1, 0);
        move->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        move->parentUID = sound->uid;
        move->preUpdateWait.type = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        move->preUpdateWait.value = lastUid;
        move->actionUID = action->uid;
        btlPacketRegister(move, BTLPACKET_TYPE_3D);
        packet = btlSoundCreateCueQueuePacket(1);
        packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
        packet->parentUID = move->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_1);
        packet = btlCameraCreateSetStatePacket(unitAction, BTLCAMERA_STATE_SKILLEXEC_ONE);
        packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
        packet->parentUID = move->uid;
        packet->postUpdateWaits[0].type = BTLPACKET_WAIT_PACKET_UID_CALLBACK;
        packet->postUpdateWaits[0].value = move->uid;
        packet->postUpdateDelay = 18;
        packet->actionUID = action->uid;
        btlPacketRegister(packet, BTLPACKET_TYPE_0);
        lastUid = packet->uid;
        if ((result.otherStatusFlags & UNIT_BADSTATUS_DEAD) && (unit->flags3 & BTLUNIT_FLAG3_USE_REVIVE_ANIM_19)) {
            packet = btlUnitCreateAnimPacket(unit, BTLUNIT_ANIM_REVIVE, 0, 1.0f, 0);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_CALLBACK;
            packet->parentUID = move->uid;
            packet->actionUID = action->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
        impact = btlTargetCreateResultPacket(unitAction, unitAction, &result, 1, 1);
        impact->waitType = BTLPACKET_WAIT_PACKET_UID_CALLBACK;
        impact->parentUID = move->uid;
        impact->actionUID = action->uid;
        btlPacketRegister(impact, BTLPACKET_TYPE_1);
        if (result.hpDelta != 0) {
            packet = btlPacketCreateUnitCounter(unit, 0, 0);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
            packet->parentUID = impact->uid;
            packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
            btlPacketRegister(packet, BTLPACKET_TYPE_2D);
        }
        packet = btlFormationCreate050aPacket(unit, unit, -1, 0, 0, 0, 1, &result);
        packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
        packet->parentUID = impact->uid;
        packet->flags &= ~BTLPACKET_FLAG_WAIT_TARGET;
        btlPacketRegister(packet, BTLPACKET_TYPE_2D);
    }
    packet = btlCreateTimingPacket(16);
    packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    packet->parentUID = lastUid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateFadePacket(16, 0);
    packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    packet->parentUID = lastUid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlMainCreateColorFadePacket(16);
    packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
    packet->parentUID = lastUid;
    packet->actionUID = action->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    btlFormationReleaseState(formation);
}
#pragma pop
// FUN_0029ccd0
u32 btlMainUpdateStateRevival(BtlStateWork* work)
{
    BtlAction* action;
    u16 revivalCount;
    action = gBtl->actionList.head;
    if (btlPacketFindFirstByActionUID(action->uid, BTL_UIDMAX) == ((void*)0))
    {
        revivalCount = datGetItemCount((s16)action->unit->datUnit->id, ITEM_PLUME_OF_DUSK);
        datSetItemCount((s16)action->unit->datUnit->id, 0xfc8, revivalCount - 1);
        btlTimeLimitSetFrozen(0);
        btlOrderStart();
        if (btlBossAllowsRush() == 1)
        {
            bpRootClearRushSecondaryHideRequest();
        }
        gBtl->flags &= ~BTL_FLAG_ENDING;
        btlPacketRegister(btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_RESET), BTLPACKET_TYPE_0);
        return BTL_STATE_ACTION;
    }
    return BTL_STATE_NULL;
}
// FUN_0029cde0
void btlMainInitStateEnemyDead(BtlStateWork* work)
{
    btlBossRunEnemyDeadHook();
    gBtl->flags |= BTL_FLAG_80000;
}
// FUN_0029ce20
u32 btlMainUpdateStateEnemyDead(BtlStateWork* work)
{
    u32 state;

    if (btlPacketCount() == 0)
    {
        gBtl->flags &= ~BTL_FLAG_80000;
        state = (gBtl->flags & BTL_FLAG_ENDING) != 0 ? BTL_STATE_FADEOUT : BTL_STATE_ACTION;
    }
    else
    {
        state = BTL_STATE_NULL;
    }

    return state;
}
/* Init of the WIN state: picks the winning unit, plays the win animation, voice and record and the WIN camera, and
 * queues the packets that follow. */
// FUN_0029ce90
void btlMainInitStateWin(BtlStateWork* work)
{
    BtlAction* winner;
    BtlAction* action;
    BtlPacket* packet;

    winner = btlOrderGetActionPlaying();
    if ((winner->flags & BTLACTION_FLAG_INTERRUPT) != 0)
    {
        winner = btlOrderGetPrevActionPlaying();
    }
    if (winner == NULL || winner->unit->genus == UNIT_GENUS_EC)
    {
        winner = gBtl->actionList.head;
    }

    work->winPacketFrame = 0x18;
    work->winAnimFrame = btlUnitGetModelAnimFrameCount(winner->unit, BTLUNIT_ANIM_WIN, 1.0f);
    work->winInputSeen = 0;
    work->winWaitFrames = winner == gBtl->actionList.head ? 0x30 : 0x18;

    for (action = gBtl->actionList.tail; action != NULL; action = action->prev)
    {
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && action->unit->genus == UNIT_GENUS_EC &&
            datCalcIsDead(action->unit->datUnit, 0) != 0)
        {
            packet = btlUnitCreateClearEffectFlagsPacket(action->unit);
            packet->actionUID = winner->uid;
            packet->preUpdateDelay = work->winPacketFrame;
            btlPacketRegister(packet, BTLPACKET_TYPE_0);
        }
    }

    packet = btlTargetCreateTargetPacket(winner, BTLSOUND_EVENT_WIN, 0, 0, (BTLSOUND_REQUEST_INTERRUPT | BTLSOUND_REQUEST_WAIT));
    packet->preUpdateDelay = work->winPacketFrame;
    packet->actionUID = winner->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlVoiceCreateRequestPacket(winner, BTLVOICE_SELECT_WIN, 0, 0, 0);
    packet->preUpdateDelay = work->winPacketFrame;
    packet->actionUID = winner->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_1);
    packet = btlUnitCreateAnimPacket(winner->unit, BTLUNIT_ANIM_WIN, 0, 1.0f, 2);
    packet->preUpdateDelay = work->winPacketFrame;
    packet->actionUID = winner->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
    packet = btlCameraCreateSetStatePacket(winner, BTLCAMERA_STATE_WIN);
    packet->preUpdateDelay = work->winPacketFrame;
    packet->actionUID = winner->uid;
    btlPacketRegister(packet, BTLPACKET_TYPE_0);
}
/* Update of the WIN state: after the win packets' frames it waits for Triangle or Cross on pad 1 (real or virtual)
 * before leaving the state. */
// FUN_0029d0d0
u32 btlMainUpdateStateWin(BtlStateWork* work)
{
    BtlPacket* packet;
    if (work->stateTimer > work->winPacketFrame + work->winWaitFrames &&
        work->winInputSeen == 0)
    {
        if ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) != 0 ||
            (gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_TRIANGLE) != 0 ||
            (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 ||
            (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0)
        {
            packet = btlTargetCreateEmptyPacket();
            packet->postUpdateDelay = 0xc;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            btlVoiceFadeOutStream();
            work->winInputSeen = 1;
        }
    }
    if (btlPacketCount() == 0 &&
        (work->winInputSeen != 0 ||
         work->stateTimer >= work->winPacketFrame + work->winAnimFrame))
    {
        return BTL_STATE_CONDITION;
    }
    return BTL_STATE_NULL;
}

/* After a won battle: every living party member loses a point of stamina unless tired or sick already, then at most
 * one member's condition changes (to tired when the stamina counter is used up, or to sick: by a 10% roll when someone
 * is sick already, weighted by the member's condition, and always possible from condition 4), and that member gets the
 * camera, animation, cue, voice and message packets for it. */
/* measured: btlMainInitStateCondition nd 70 -> 0 with opt_lifetimes on (the unit cursor and the pc id of the two party
 * loops, the second action pointer and the packets share s0-s4 by lifetime). */
#pragma push
#pragma opt_lifetimes on
// FUN_0029d1f0
void btlMainInitStateCondition(BtlStateWork* work)
{
    BtlUnit* changed;
    u16 id;
    BtlAction* action;
    s32 chance;
    BtlUnit* unit;
    BtlPacket* voice;
    BtlPacket* packet;
    s16 pcId;
    u16 odds;
    s32 condition;
    s32 worsen;
    u16 next;
    u16 sickCount;
    u16 rate;
    s32 message;
    s16 memberId;
    s32 cue;
    BtlPacket* camera;
    u16 partyCondition;

    changed = NULL;
    worsen = 0;
    if (datGetFlag(FLG_SKIP_BATTLE_CONDITION_CHECK) == 0) {
        sickCount = 0;
        for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
            id = unit->datUnit->id;
            pcId = id;
            partyCondition = datGetPhysicalCondition(pcId);
            if (datGetScenarioMode() == 0) {
                if (partyCondition != PHYSICAL_CONDITION_SICK && partyCondition != PHYSICAL_CONDITION_SLIGHTLY_SICK &&
                    partyCondition != PHYSICAL_CONDITION_TIRED) {
                    datAddFatigueCounter(pcId, -1);
                }
            }
            if (datCalcIsDead(unit->datUnit, 0) == 0 && partyCondition == PHYSICAL_CONDITION_SICK) {
                sickCount++;
            }
        }
        if (sickCount > 0 && (s32)datCalcRand(DATCALC_RAND_PERCENT) < 10) {
            datCalcRand(sickCount);
            worsen = 1;
        }
        for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
            id = unit->datUnit->id;
            memberId = id;
            next = datGetPhysicalCondition(memberId);
            if (datCalcIsDead(unit->datUnit, 0) == 0) {
                condition = next;
                switch (condition) {
                case PHYSICAL_CONDITION_NORMAL:
                case PHYSICAL_CONDITION_GOOD:
                case PHYSICAL_CONDITION_GREAT:
                    if (datGetFatigueCounter(memberId) == 0) {
                        next = PHYSICAL_CONDITION_TIRED;
                    }
                    /* fallthrough */
                case PHYSICAL_CONDITION_TIRED:
                    if (worsen != 0) {
                        switch (condition) {
                        case PHYSICAL_CONDITION_NORMAL:
                            rate = 25;
                            break;
                        case PHYSICAL_CONDITION_GOOD:
                            rate = 10;
                            break;
                        case PHYSICAL_CONDITION_GREAT:
                            rate = 5;
                            break;
                        case PHYSICAL_CONDITION_TIRED:
                            rate = 60;
                            break;
                        default:
                            rate = 0;
                            break;
                        }
                        chance = rate;
                        if (chance > 0 && (s32)datCalcRand(DATCALC_RAND_PERCENT) < chance && id != 3) {
                            next = PHYSICAL_CONDITION_SICK;
                        }
                    }
                    break;
                case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                    odds = 10;
                    odds += datGetTotalBtl();
                    if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < odds && id != 3) {
                        next = PHYSICAL_CONDITION_SICK;
                    }
                    break;
                case PHYSICAL_CONDITION_SICK:
                    break;
                }
                if (next != condition) {
                    changed = unit;
                    datSetPhysicalCondition(memberId, next);
                    break;
                }
            }
        }
        if (changed != NULL) {
            action = btlActionFindByUnit(changed);
            camera = btlCameraCreateSetStatePacket(action, BTLCAMERA_STATE_CONDITION);
            camera->actionUID = action->uid;
            camera->preUpdateDelay = 8;
            btlPacketRegister(camera, BTLPACKET_TYPE_0);
            packet = btlEffectCreateCrossfadePacket(BTL_CROSSFADE_SLOT);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
            packet->parentUID = camera->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlUnitCreateAnimPacket(changed, BTLUNIT_ANIM_IDLE_AILMENT, 0, 1.0f, 1);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
            packet->parentUID = camera->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            packet = btlSoundCreateChannelCuePacket(14, 2, 9);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
            packet->parentUID = camera->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
            switch (next) {
            case PHYSICAL_CONDITION_NORMAL:
            case PHYSICAL_CONDITION_GOOD:
            case PHYSICAL_CONDITION_GREAT:
                break;
            case PHYSICAL_CONDITION_TIRED:
                message = 0x12;
                cue = BTLVOICE_SELECT_CONDITION_TIRED;
                break;
            case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                message = 0x10;
                cue = BTLVOICE_SELECT_CONDITION_SICK;
                break;
            case PHYSICAL_CONDITION_SICK:
                message = 0x10;
                cue = BTLVOICE_SELECT_CONDITION_SICK;
                break;
            }
            voice = btlVoiceCreateRequestPacket(action, (u16)cue, 0, 0, 0);
            voice->waitType = BTLPACKET_WAIT_PACKET_UID_UPDATING;
            voice->parentUID = camera->uid;
            btlPacketRegister(voice, BTLPACKET_TYPE_1);
            packet = btlTargetCreateTargetPacket(action, (u16)message, 0, 0, 1);
            packet->waitType = BTLPACKET_WAIT_PACKET_UID_ABSENT;
            packet->parentUID = voice->uid;
            btlPacketRegister(packet, BTLPACKET_TYPE_1);
        }
    }
}
#pragma pop
// FUN_0029D6E0
u32 btlMainUpdateStateCondition(BtlStateWork* work)
{
    if (btlPacketCount() == 0)
    {
        return BTL_STATE_FADEOUT;
    }
    return BTL_STATE_NULL;
}

// FUN_0029d720
void btlMainInitStateLose(BtlStateWork* work)
{
}
// FUN_0029d730
u32 btlMainUpdateStateLose(BtlStateWork* work)
{
    if (work->stateTimer > 30)
    {
        return BTL_STATE_FADEOUT;
    }

    return BTL_STATE_NULL;
}

// FUN_0029d760
void btlMainInitStateFadeOut(BtlStateWork* work)
{
    gBtl->flags &= ~0x800;
    if (gBtl->endMode != BTL_END_LOST)
    {
        if (gBtl->flags & BTL_FLAG_SHOW_RESULT)
        {
            brRootBeginFadeOut(gBtl->resultHandle);
        }
    }
    else
    {
        H_Fade_FadeOut();
        H_Fade_SetType(HFADE_CUSTOM);
        H_Fade_SetCustomColor(0, 0, 0);
        H_Fade_SetDuration(30);
    }
}
// FUN_0029d800
u32 btlMainUpdateStateFadeOut(BtlStateWork* work)
{
    if (gBtl->endMode != BTL_END_LOST)
    {
        if (brRootIsFadeOutPending(gBtl->resultHandle) == 0)
        {
            return BTL_STATE_END;
        }
    }
    else if (H_Fade_IsFadeOutDone() == 1)
    {
        return BTL_STATE_END;
    }
    return BTL_STATE_NULL;
}

// FUN_0029d870
void btlMainInitStateEnd(BtlStateWork* work)
{
    BtlUnit* unit;
    BtlAction* action;
    DatUnit* data;
    u16 value;
    u16 index;
    u32 flags;
    /* Retail's views in this function (config/retail_view_allowlist.txt): the u16 maximum HP goes to datCalcSetHp as the returned word, with no andi 0xFFFF. */
    extern u32 datCalcGetMaxHp();
    extern void datCalcSetHp();

    if (gBtl->endMode == BTL_END_WON)
    {
        for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next)
        {
            if (unit->datUnit == NULL)
            {
                continue;
            }
            if (datCalcHasSkill(unit->datUnit, SKILL_VICTORY_CRY) != 0)
            {
                datCalcSetHp(unit->datUnit, datCalcGetMaxHp(unit->datUnit));
                datCalcSetSp(unit->datUnit, datCalcGetMaxSp(unit->datUnit));
            }
            else if (datCalcHasSkill(unit->datUnit, SKILL_COOL_BREEZE) != 0)
            {
                value = datCalcGetMaxHp(unit->datUnit);
                datCalcAddHp(unit->datUnit, value * 100 / 0x4e2);
                value = datCalcGetMaxSp(unit->datUnit);
                datCalcAddSp(unit->datUnit, value * 100 / 0x4e2);
            }
        }
    }

    btlCameraFreeze();
    btlEffectDestroyBattleCommandCalcTaskByName();
    flags = gBtl->resultBonusFlags;
    if (flags != 0)
    {
        value = gBtl->endMode;
        if (value == 1)
        {
            if ((flags & 1) != 0)
            {
                datSetFlag(FLG_BTL_KILLED_REAPER, 1);
            }
            if ((gBtl->resultBonusFlags & BTL_RESULT_BONUS_KILLED_0C2) != 0)
            {
                datSetFlag(FLG_BTL_KILLED_0C2, 1);
            }
            if ((gBtl->resultBonusFlags & BTL_RESULT_BONUS_KILLED_0C3) != 0)
            {
                datSetFlag(FLG_BTL_KILLED_0C3, 1);
            }
            if ((gBtl->resultBonusFlags & BTL_RESULT_BONUS_KILLED_0C4) != 0)
            {
                datSetFlag(FLG_BTL_KILLED_0C4, 1);
            }
        }
    }

    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next)
    {
        if (unit->datUnit != NULL)
        {
            datCalcClearAllBuffs(unit->datUnit);
        }
    }

    index = 1;
    while (index <= 10)
    {
        data = datGetUnit(index);
        switch (data->aiTactic)
        {
        case AI_TACTIC_ASSIGN_TARGET:
        case AI_TACTIC_ORGIA_MODE:
            data->aiTactic = AI_TACTIC_ACT_FREELY;
            break;
        default:
            if (datGetFlag(FLG_OPT_TACTICS_MEMORY) == 0)
            {
                data->aiTactic = AI_TACTIC_ACT_FREELY;
            }
            break;
        }
        index++;
    }

    for (action = gBtl->actionList.tail; action != NULL; action = action->prev)
    {
        u16 state = action->currState;
        if (state != BTLACTION_STATE_EXIT)
        {
            btlActionSetState(action, BTLACTION_STATE_EXIT);
        }
    }
    btlPacketRequestDestroyAutoDestroy();
}

// FUN_0029db60
u32 btlMainUpdateStateEnd(BtlStateWork* work)
{
    if (gBtl->actionList.tail != ((void*)0))
    {
        return BTL_STATE_NULL;
    }
    btlMainDestroySceneAndDisableLights();
    kwlnTaskDestroyWithHierarchy(gBtl->btlPanelTask);
    btlTimeLimitSetFrozen(1);
    if ((gBtl->flags & BTL_FLAG_SHOW_RESULT) && gBtl->endMode != BTL_END_LOST)
    {
        return BTL_STATE_RESULT;
    }
    return BTL_STATE_EXIT;
}

// FUN_0029dbf0
void btlMainInitStateResult(BtlStateWork* work)
{
    brRootBeginResult(gBtl->resultHandle);
}
// FUN_0029dc20
u32 btlMainUpdateStateResult(BtlStateWork* work)
{
    if (!(gBtl->flags & (1 << 27)) && brRootCanPrefetchFieldArchives() == 1)
    {
        K_Fldrc_RequestArchives();
        gBtl->flags |= (1 << 27);
    }
    if (brRootIsResultActive(gBtl->resultHandle) != 0)
    {
        return BTL_STATE_NULL;
    }
    brRootDestroyBattleResult(gBtl->resultHandle);
    gBtl->resultHandle = ((void*)0);
    if (gBtl->hasNoStartInfo == 1 && (gBtl->flags & BTL_FLAG_SHOW_RESULT))
    {
        H_Fade_FadeIn();
    }
    return BTL_STATE_EXIT;
}

// FUN_0029dcf0
void btlMainInitStateExit(BtlStateWork* work)
{
    btlPacketRequestDestroyAutoDestroy();
    if (!(gBtl->flags & (1 << 27)))
    {
        K_Fldrc_RequestArchives();
        gBtl->flags |= (1 << 27);
    }
}
// FUN_0029dd50
u32 btlMainUpdateStateExit(BtlStateWork* work)
{
    if (btlPacketCount() == 0 && btlSoundIsRecordPlaying() == 0)
    {
        btlSoundStopBattleBgm();
        gBtl->flags &= ~(1 << 0);
    }
    return BTL_STATE_NULL;
}

// FUN_0029ddb0
void btlMainInitStateTest(BtlStateWork* work)
{
}
// FUN_0029ddc0
u32 btlMainUpdateStateTest(BtlStateWork* work)
{
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, HSND_COMSE_GROUP_BATTLE_ENTRY, 0);
    btlFadeCreateTask(0);

    return BTL_STATE_INIT;
}

// FUN_0029de00
void btlMainInitStateMc(BtlStateWork* work)
{
}
// FUN_0029de10
u32 btlMainUpdateStateMc(BtlStateWork* work)
{
    return BTL_STATE_NULL;
}

// FUN_0029de20
void btlMainSetState(u32 state)
{
    gBtl->stateWork.currState = state;
    gBtl->stateWork.stateTimer = 0;
    
    sBtlStateTable[gBtl->stateWork.currState].init(&gBtl->stateWork);
}

// FUN_0029de80
void btlMainUpdateState()
{
    u32 newState;

    if (gBtl->stateWork.stateToSet != BTL_STATE_NULL)
    {
        gBtl->stateWork.currState = gBtl->stateWork.stateToSet;
        gBtl->stateWork.stateTimer = 0;
        sBtlStateTable[gBtl->stateWork.currState].init(&gBtl->stateWork);

        gBtl->stateWork.stateToSet = BTL_STATE_NULL;
    }

    newState = sBtlStateTable[gBtl->stateWork.currState].update(&gBtl->stateWork);

    if (newState != BTL_STATE_NULL)
    {
        gBtl->stateWork.stateToSet = newState;
    }

    gBtl->stateWork.stateTimer++;
}

// FUN_0029df40. Called when 'btlCtx' is allocated
void btlMainSetStateNon()
{
    gBtl->stateWork.currState = BTL_STATE_NON;
    gBtl->stateWork.stateTimer = 0;
    sBtlStateTable[gBtl->stateWork.currState].init(&gBtl->stateWork);

    gBtl->stateWork.stateToSet = BTL_STATE_NULL;
}

// Provisional name: Which resource the empty teardown hook once released is unknown; the name states only position and empty body
// FUN_0029dfb0
void btlMainTeardownNoop(void)
{
}
/* Load the battle light sets and tints from the scene's field and character lighting. */
// FUN_0029dfc0
void btlMainInitLightSetsFromScene(void)
{
    RwRGBAReal* color;
    RwMatrix* matrix;

    color = K_Scene_GetFldAmbLightColor();
    gBtl->lightSets[0].ambient = *color;
    color = K_Scene_GetFldDirLightColor();
    gBtl->lightSets[0].directional = *color;
    matrix = K_Scene_GetFldDirLightMat();
    RtQuatConvertFromMatrix(&gBtl->lightSets[0].direction, matrix);

    gBtl->tints[0].r = 0.003921569f * (f32)gBtlWhite.r;
    gBtl->tints[0].g = 0.003921569f * (f32)gBtlWhite.g;
    gBtl->tints[0].b = 0.003921569f * (f32)gBtlWhite.b;
    gBtl->tints[0].a = 0.003921569f * (f32)gBtlWhite.a;

    color = K_Scene_GetCharAmbLightColor();
    gBtl->lightSets[1].ambient = *color;
    color = K_Scene_GetCharDirLightColor();
    gBtl->lightSets[1].directional = *color;
    matrix = K_Scene_GetCharDirLightMat();
    RtQuatConvertFromMatrix(&gBtl->lightSets[1].direction, matrix);
    memcpy(&gBtl->lightSets[2], &gBtl->lightSets[1], sizeof(BtlLightSet));

    gBtl->tints[1].r = 0.003921569f * (f32)gBtlCharTint.r;
    gBtl->tints[1].g = 0.003921569f * (f32)gBtlCharTint.g;
    gBtl->tints[1].b = 0.003921569f * (f32)gBtlCharTint.b;
    gBtl->tints[1].a = 0.003921569f * (f32)gBtlCharTint.a;
    RwCameraSetNearClipPlane(kwlnGetMainCamera(), 35.0f);
    gBtl->flags |= 0x2000000 | BTL_FLAG_LIGHT_OVERRIDE;
}


// FUN_0029e370
void btlMainDestroyScene(void)
{
    MT_Scene_Destroy();
}

// FUN_0029e390
void btlMainLoadScene()
{
    MT_Scene_Load(gBtl->fldMajorId, gBtl->fldMinorId);
}
// FUN_0029e3c0
void btlMainDestroySceneAndDisableLights(void)
{
    gBtl->flags &= ~BTL_FLAG_LIGHT_OVERRIDE;
    MT_Scene_Destroy();
}

// FUN_0029e400
u32 btlMainTryLoadFinishScene()
{
    return MT_Scene_TryLoadFinish();
}
// FUN_0029e420
void btlMainUpdateSceneLights(void)
{
    Battle* battle;
    RwRGBAReal* color;
    battle = gBtl;
    if ((battle->flags & BTL_FLAG_LIGHT_OVERRIDE) != 0)
    {
        color = K_Scene_GetCharAmbLightColor();
        *color = battle->lightSets[1].ambient;
        battle = gBtl;
        color = K_Scene_GetCharDirLightColor();
        *color = battle->lightSets[1].directional;
    }
}

/* Draw the full-screen colour overlay of the character tint (tints[1]) as a quad when its alpha is above 0. */
// FUN_0029e4b0
void btlMainDrawColorOverlay(void)
{
    RwSky2DVertex vertices[5];
    u32 red;
    u32 green;
    u32 blue;
    u32 alpha;
    if (gBtl->tints[1].a <= 0.0f)
    {
        return;
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    {
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(0xe, 0);
        RwRenderStateSet(1, 0);
        RwRenderStateSet(6, 0);
        RwRenderStateSet(8, 0);
        RwRenderStateSet(7, 2);
    }
    red = ((s32)(gBtl->tints[1].r * 255.0f + 0.5f)) & 0xff;
    green = ((s32)(gBtl->tints[1].g * 255.0f + 0.5f)) & 0xff;
    blue = ((s32)(gBtl->tints[1].b * 255.0f + 0.5f)) & 0xff;
    alpha = ((s32)(gBtl->tints[1].a * 255.0f + 0.5f)) & 0xff;
    vertices[0].u.els.scrVertex.x = 0.0f;
    vertices[0].u.els.scrVertex.y = 0.0f;
    vertices[1].u.els.scrVertex.x = 0.0f;
    vertices[1].u.els.scrVertex.y = 448.0f;
    vertices[2].u.els.scrVertex.x = 640.0f;
    vertices[2].u.els.scrVertex.y = 0.0f;
    vertices[3].u.els.scrVertex.x = 640.0f;
    vertices[3].u.els.scrVertex.y = 448.0f;
    vertices[0].u.els.color.r = (f32)red;
    vertices[0].u.els.color.g = (f32)green;
    vertices[0].u.els.color.b = (f32)blue;
    vertices[0].u.els.color.a = (f32)alpha;
    vertices[1].u.els.color.r = (f32)red;
    vertices[1].u.els.color.g = (f32)green;
    vertices[1].u.els.color.b = (f32)blue;
    vertices[1].u.els.color.a = (f32)alpha;
    vertices[2].u.els.color.r = (f32)red;
    vertices[2].u.els.color.g = (f32)green;
    vertices[2].u.els.color.b = (f32)blue;
    vertices[2].u.els.color.a = (f32)alpha;
    vertices[3].u.els.color.r = (f32)red;
    vertices[3].u.els.color.g = (f32)green;
    vertices[3].u.els.color.b = (f32)blue;
    vertices[3].u.els.color.a = (f32)alpha;
    RwIm2DRenderPrimitive(4, vertices, 4);
}
// FUN_0029ea20
BtlLightSet* btlMainGetFieldLightSet(void)
{
    return &gBtl->lightSets[0];
}

// FUN_0029ea30
BtlLightSet* btlMainGetCharLightSet(void)
{
    return &gBtl->lightSets[1];
}

// FUN_0029ea40
BtlLightSet* btlMainGetCharLightSetBackup(void)
{
    return &gBtl->lightSets[2];
}

// FUN_0029ea50
RwRGBAReal* btlMainGetFieldTint(void)
{
    return &gBtl->tints[0];
}

/* Get the field colours of a command record (colour A and B, or the field light set) packed to RGBA8. */
// FUN_0029EA60
void btlMainGetCommandFieldColors(u16 index, u32* colorA, u32* colorB)
{
    PackedRgba color;

    if ((gBtlCommandRecords[index].fieldColorA & 0xff000000) != 0)
    {
        *colorA = gBtlCommandRecords[index].fieldColorA;
    }
    else
    {
        color.rgba.r = (u8)(s32)(gBtl->lightSets[0].ambient.r * 255.0f + 0.5f);
        color.rgba.g = (u8)(s32)(gBtl->lightSets[0].ambient.g * 255.0f + 0.5f);
        color.rgba.b = (u8)(s32)(gBtl->lightSets[0].ambient.b * 255.0f + 0.5f);
        color.rgba.a = (u8)(s32)(gBtl->lightSets[0].ambient.a * 255.0f + 0.5f);
        *colorA = color.word;
    }

    if ((gBtlCommandRecords[index].fieldColorB & 0xff000000) != 0)
    {
        *colorB = gBtlCommandRecords[index].fieldColorB;
    }
    else
    {
        color.rgba.r = (u8)(s32)(gBtl->lightSets[0].directional.r * 255.0f + 0.5f);
        color.rgba.g = (u8)(s32)(gBtl->lightSets[0].directional.g * 255.0f + 0.5f);
        color.rgba.b = (u8)(s32)(gBtl->lightSets[0].directional.b * 255.0f + 0.5f);
        color.rgba.a = (u8)(s32)(gBtl->lightSets[0].directional.a * 255.0f + 0.5f);
        *colorB = color.word;
    }
}

// FUN_0029ec00
u32 btlMainGetCommandLightColor(u16 index)
{
    u32 value;

    if ((gBtlCommandRecords[index].lightColor & 0xff000000) != 0)
    {
        value = (gBtlCommandRecords[index].lightColor & 0xffffff) | 0xff000000;
    }
    else
    {
        value = 0xffffffff;
    }
    return value;
}

// FUN_0029EC50
u32 btlMainGetCommandCharTint(u16 index)
{
    BtlCommandRecord* record;
    record = (BtlCommandRecord*)gBtlCommandRecords;
    return record[index].charTint;
}

/* Reads the command record's two character colours; when a colour's alpha byte is 0 it is replaced by the scene's
 * character light set ambient (lightSets[2]) colour. */
// FUN_0029EC80
void btlMainGetCommandCharColors(u16 index, u32* colorA, u32* colorB)
{
    PackedRgba color;

    if ((gBtlCommandRecords[index].charColorA & 0xff000000) != 0)
    {
        *colorA = gBtlCommandRecords[index].charColorA;
    }
    else
    {
        color.rgba.r = (u8)(s32)(gBtl->lightSets[2].ambient.r * 255.0f + 0.5f);
        color.rgba.g = (u8)(s32)(gBtl->lightSets[2].ambient.g * 255.0f + 0.5f);
        color.rgba.b = (u8)(s32)(gBtl->lightSets[2].ambient.b * 255.0f + 0.5f);
        color.rgba.a = (u8)(s32)(gBtl->lightSets[2].ambient.a * 255.0f + 0.5f);
        *colorA = color.word;
    }

    if ((gBtlCommandRecords[index].charColorB & 0xff000000) != 0)
    {
        *colorB = gBtlCommandRecords[index].charColorB;
    }
    else
    {
        color.rgba.r = (u8)(s32)(gBtl->lightSets[2].directional.r * 255.0f + 0.5f);
        color.rgba.g = (u8)(s32)(gBtl->lightSets[2].directional.g * 255.0f + 0.5f);
        color.rgba.b = (u8)(s32)(gBtl->lightSets[2].directional.b * 255.0f + 0.5f);
        color.rgba.a = (u8)(s32)(gBtl->lightSets[2].directional.a * 255.0f + 0.5f);
        *colorB = color.word;
    }
}

/* Recovered battle-misc harvest: 0x0029EE20-0x002A3160 */
/* measured: retail keeps values in their own registers instead of propagating copies. */
#pragma push
#pragma opt_propagation off
/* Per flip, for one unit while the battle light override is on (gBtl->flags bit 2) and the unit has a scene resource:
 * builds the unit's own directional light matrix (position lightPos clamped to 5 units above its sphere centre, at =
 * toward the centre, right/up from the world Y axis) and writes it with unit->lightColor into the character light
 * resource (party/enemy), or, for genus 2 units, sets the fixed ambient and directional light of the scene resource
 * from gBtlUnitLightColorA / gBtlUnitLightColorB. */
// FUN_0029EE20
void btlMainUpdateUnitLight(BtlUnit* unit)
{
    RwMatrix light;
    RwV3d at;
    RwV3d right;
    RwV3d up;
    RwV3d position;
    RwV3d center;
    f32 red, green, blue, alpha;
    f32 adjusted;
    u8 mode;

    if (((gBtl->flags & BTL_FLAG_LIGHT_OVERRIDE) != 0) && (unit->resTypeId != 0))
    {
        mode = unit->genus;
        switch (mode)
        {
        case 0:
        case 1:
        {
            RwRGBAReal* color;
            position = unit->lightPos;
            btlUnitGetSphereWorldCenter(unit, &center);
            adjusted = center.y + 5.0f;
            if (!(adjusted < position.y))
            {
                position.y = adjusted;
            }
            light.pos = position;
            at.x = center.x - position.x;
            at.y = center.y - position.y;
            at.z = center.z - position.z;
            RwV3dNormalize(&at, &at);
            light.at = at;
            right.x = gBtlAxisY.y * at.z - gBtlAxisY.z * at.y;
            right.y = gBtlAxisY.z * at.x - gBtlAxisY.x * at.z;
            right.z = gBtlAxisY.x * at.y - gBtlAxisY.y * at.x;
            RwV3dNormalize(&right, &right);
            light.right = right;
            up.x = at.y * right.z - at.z * right.y;
            up.y = at.z * right.x - at.x * right.z;
            up.z = at.x * right.y - at.y * right.x;
            light.up = up;
            color = K_Scene_GetResDirLightColor(unit->resTypeId);
            *color = unit->lightColor;
            *(RwMatrix*)K_Scene_GetResDirLightMat(unit->resTypeId) = light;
            break;
        }
        case 2:
        {
            f32* dstf;
            RwRGBAReal* color;

            RwMatrixRotate(&light, &gBtlAxisX, -90.0f, rwCOMBINEREPLACE);
            dstf = (f32*)K_Scene_GetResAmbLightColor(unit->resTypeId);
            red = gBtlUnitLightColorA.r;
            green = gBtlUnitLightColorA.g;
            blue = gBtlUnitLightColorA.b;
            alpha = gBtlUnitLightColorA.a;
            dstf[0] = red;
            dstf[1] = green;
            dstf[2] = blue;
            dstf[3] = alpha;
            color = K_Scene_GetResDirLightColor(unit->resTypeId);
            red = gBtlUnitLightColorB.r;
            green = gBtlUnitLightColorB.g;
            blue = gBtlUnitLightColorB.b;
            alpha = gBtlUnitLightColorB.a;
            color->r = red;
            color->g = green;
            color->b = blue;
            color->a = alpha;
            *(RwMatrix*)K_Scene_GetResDirLightMat(unit->resTypeId) = light;
            break;
        }
        default:
            break;
        }
    }
}
#pragma pop

/* Packet work of the field color fade: two target colors, their products with the snapshots,
 * the snapshots themselves, then the frame counters. */
typedef struct BtlMainColorFadeWork
{
  RwRGBAReal colorA;
  RwRGBAReal colorB;
  RwRGBAReal prodA;
  RwRGBAReal prodB;
  RwRGBAReal snapA;
  RwRGBAReal snapB;
  u32 totalFrames;
  u32 currentFrame;
} BtlMainColorFadeWork;

/* Snapshot both field colors, form componentwise products, and blend to them over the packet
 * duration; both colors share the product locals. */
// FUN_0029F150
u32 btlMainFieldColorFadePacketUpdate(void* workData)
{
  BtlMainColorFadeWork* work;
  u32 flags;
  u32 totalFrames;
  u32 currentFrame;
  f32 currentFloat;
  f32 totalFloat;
  f32 ratio;
  f32 inverse;
  f32 firstX;
  f32 firstY;
  f32 firstZ;
  f32 firstW;
  f32 secondX;
  f32 secondY;
  f32 secondZ;
  f32 secondW;
  RwRGBAReal result;
  RwRGBAReal* tmp;

  work = (BtlMainColorFadeWork*)workData;
  flags = gBtl->flags;
  if ((flags & BTL_FLAG_LIGHT_OVERRIDE) == 0) {
    return 1;
  }
  if ((flags & 0x2000000) == 0) {
    return 1;
  }
  if (work->currentFrame == 0) {
    tmp = (RwRGBAReal*)K_Scene_GetFldAmbLightColor();
    work->snapA = *tmp;
    tmp = K_Scene_GetFldDirLightColor();
    work->snapB = *tmp;
    work->prodA.r = work->snapA.r * work->colorA.r;
    work->prodA.g = work->snapA.g * work->colorA.g;
    work->prodA.b = work->snapA.b * work->colorA.b;
    work->prodA.a = work->snapA.a * work->colorA.a;
    work->prodB.r = work->snapB.r * work->colorB.r;
    work->prodB.g = work->snapB.g * work->colorB.g;
    work->prodB.b = work->snapB.b * work->colorB.b;
    work->prodB.a = work->snapB.a * work->colorB.a;
  }
  totalFrames = work->totalFrames;
  currentFrame = work->currentFrame;
  if (currentFrame < totalFrames) {
    currentFloat = (f32)currentFrame;
    totalFloat = (f32)totalFrames;
    ratio = currentFloat / totalFloat;
    inverse = 1.0f - ratio;
    firstX = work->snapA.r * inverse;
    firstY = work->snapA.g * inverse;
    firstZ = work->snapA.b * inverse;
    firstW = work->snapA.a * inverse;
    secondX = work->prodA.r * ratio;
    secondY = work->prodA.g * ratio;
    secondZ = work->prodA.b * ratio;
    secondW = work->prodA.a * ratio;
    result.r = firstX + secondX;
    result.g = firstY + secondY;
    result.b = firstZ + secondZ;
    result.a = firstW + secondW;
    *(RwRGBAReal*)K_Scene_GetFldAmbLightColor() = result;
    firstX = work->snapB.r * inverse;
    firstY = work->snapB.g * inverse;
    firstZ = work->snapB.b * inverse;
    firstW = work->snapB.a * inverse;
    secondX = work->prodB.r * ratio;
    secondY = work->prodB.g * ratio;
    secondZ = work->prodB.b * ratio;
    secondW = work->prodB.a * ratio;
    result.r = firstX + secondX;
    result.g = firstY + secondY;
    result.b = firstZ + secondZ;
    result.a = firstW + secondW;
    *K_Scene_GetFldDirLightColor() = result;
  } else {
    tmp = (RwRGBAReal*)K_Scene_GetFldAmbLightColor();
    *tmp = work->prodA;
    tmp = K_Scene_GetFldDirLightColor();
    *tmp = work->prodB;
    return 1;
  }
  work->currentFrame = work->currentFrame + 1;
  return 0;
}

// FUN_0029F4B0
BtlPacket* btlMainCreateColorLerpPacket(u32 startColor, u32 targetColor, u32 duration)
{
    BtlMainColorFadeWork *work;
    BtlPacket *packet;
    PackedRgba packed;

    packet = btlPacketCreate(BTLMAIN_PACKET_COLORLERP, 0x68);
    packet->updateFunc = btlMainFieldColorFadePacketUpdate;
    work = packet->workData;
    packed.word = startColor;
    work->colorA.r = 0.003921569f * (float)packed.rgba.r;
    work->colorA.g = 0.003921569f * (float)packed.rgba.g;
    work->colorA.b = 0.003921569f * (float)packed.rgba.b;
    work->colorA.a = 0.003921569f * (float)packed.rgba.a;
    packed.word = targetColor;
    work->colorB.r = 0.003921569f * (float)packed.rgba.r;
    work->colorB.g = 0.003921569f * (float)packed.rgba.g;
    work->colorB.b = 0.003921569f * (float)packed.rgba.b;
    work->colorB.a = 0.003921569f * (float)packed.rgba.a;
    work->totalFrames = duration;
    return packet;
}

/* W389 measured: opt_lifetimes on nd852->804, object 1408/1456 -> 1408/1456. */
#pragma push
/* measured: retail keeps values in their own registers instead of propagating copies. */
#pragma opt_propagation off
/* Update of the timing packet created by btlCreateTimingPacket: while gBtl->flags bit 2 is set it lerps the field
 * ambient and directional light colours (K_Scene_GetFldAmbLightColor / DirLightColor) from the packet's saved start
 * colours to the target over totalFrames, then ends. */
// Provisional name: runev2 bt4-attack / bt3-attack: btlCreateTimingPacket(0x10, ..) at flip 1820 creates the packet; the update runs one call per flip from 1908 with currentFrame 1 .. 0x10 and returns 1 at 0x10 (flip 1924): a 16-frame two-colour lerp; the work colours (0.246, 0.345, 0.155) / (0.314, 0.378, 0.205) are the getters' values at the packet's first update (btlMain.c:2112-2116 copies K_Scene_GetFldAmbLightColor / DirLightColor at currentFrame 0) and were not compared with the getters in the same flip: the getter hooks were capped off before the packet (raw log 'EVH 1800 K_Scene_GetFldAmbLightColor disabled after 8000 hits' in bt4-attack, 'EVH 1315 ... after 4000 hits' in bt3-attack), and the light colours differ per run and over time ((0.3, 0.5) at bt3-attack flip 781, (0.1, 0.3, 0.35) / (0.1, 0.4, 0.1) at bt4-attack flips 819-860)
// FUN_0029F760
u32 btlMainUpdateFieldLightBlendPacket(void* work)
{
    BtlMainLerpWork* lerpWork;
    u32 flags;
    u32 totalFrames;
    u32 currentFrame;
    f32 currentFloat;
    f32 totalFloat;
    f32 ratio;
    f32 inverse;
    f32 firstX;
    f32 firstY;
    f32 firstZ;
    f32 firstW;
    f32 secondX;
    f32 secondY;
    f32 secondZ;
    f32 secondW;
    RwRGBAReal result;

    lerpWork = (BtlMainLerpWork*)work;
    flags = gBtl->flags;
    if ((flags & BTL_FLAG_LIGHT_OVERRIDE) == 0)
    {
        return 1;
    }
    if ((flags & 0x2000000) == 0)
    {
        return 1;
    }

    if (lerpWork->currentFrame == 0)
    {
        lerpWork->value = *K_Scene_GetFldAmbLightColor();
        lerpWork->target = *K_Scene_GetFldDirLightColor();
    }

    totalFrames = lerpWork->totalFrames;
    currentFrame = lerpWork->currentFrame;
    if (currentFrame < totalFrames)
    {
        currentFloat = (f32)currentFrame;
        totalFloat = (f32)totalFrames;
        ratio = currentFloat / totalFloat;
        inverse = 1.0f - ratio;

        firstX = lerpWork->value.r * inverse;
        firstY = lerpWork->value.g * inverse;
        firstZ = lerpWork->value.b * inverse;
        firstW = lerpWork->value.a * inverse;
        secondX = gBtl->lightSets[0].ambient.r * ratio;
        secondY = gBtl->lightSets[0].ambient.g * ratio;
        secondZ = gBtl->lightSets[0].ambient.b * ratio;
        secondW = gBtl->lightSets[0].ambient.a;
        result.r = firstX + secondX;
        result.g = firstY + secondY;
        result.b = firstZ + secondZ;
        result.a = firstW + secondW * ratio;
        *K_Scene_GetFldAmbLightColor() = result;

        result.r = lerpWork->target.r * inverse + gBtl->lightSets[0].directional.r * ratio;
        result.g = lerpWork->target.g * inverse + gBtl->lightSets[0].directional.g * ratio;
        result.b = lerpWork->target.b * inverse + gBtl->lightSets[0].directional.b * ratio;
        result.a = lerpWork->target.a * inverse + gBtl->lightSets[0].directional.a * ratio;
        *K_Scene_GetFldDirLightColor() = result;
    }
    else
    {
        *K_Scene_GetFldAmbLightColor() = gBtl->lightSets[0].ambient;
        *K_Scene_GetFldDirLightColor() = gBtl->lightSets[0].directional;
        return 1;
    }

    lerpWork->currentFrame++;
    return 0;
}
#pragma pop
/* W389 measured: opt_loop_invariants on + opt_propagation off with existing opt_common_subs on nd2367->2325, object 3088/3136 -> 3000/3136. */
// FUN_0029FA50
BtlPacket* btlCreateTimingPacket(u32 value)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMAIN_PACKET_TIMING, (s32)0x28);
    packet->updateFunc = btlMainUpdateFieldLightBlendPacket;
    ((BtlMainLerpWork *)packet->workData)->totalFrames = value;
    return packet;
}
/* measured: btlMainUpdateColorWorkPacket nd 355 -> 0 with these three: retail hoists the unit loop's constants (opt_loop_invariants), keeps first/second as named
 * values so only one component per colour is a multiply-accumulate (opt_propagation off) and loads the two model float constants after the integer
 * ones (opt_pulloutconstants off). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Update of the colour-work packet: blends the field tint, the character ambient/directional lights and the unit
 * light colours toward their targets over totalFrames while the battle light override (gBtl->flags bit 2) is on; at
 * the end writes the targets and, unless flagged, resets the unit tints and shadow settings. */
// FUN_0029FAA0
u32 btlMainUpdateColorWorkPacket(void* workData)
{
    BtlMainColorWork* work = workData;
    RwMatrix matrix;
    RwRGBAReal color;
    BtlUnit* unit;
    u32 flags;
    u32 genus;
    u32 totalFrames;
    u32 currentFrame;
    f32 ratio;
    f32 inverse;
    f32 firstR;
    f32 firstG;
    f32 firstB;
    f32 firstA;
    f32 secondR;
    f32 secondG;
    f32 secondB;
    f32 secondA;

    flags = gBtl->flags;
    if ((flags & BTL_FLAG_LIGHT_OVERRIDE) == 0)
    {
        return 1;
    }
    if ((flags & 0x2000000) == 0)
    {
        return 1;
    }

    if (work->currentFrame == 0)
    {
        work->target0.a = 1.0f;
        work->current0 = gBtl->tints[0];
        work->current1 = gBtl->lightSets[1].ambient;
        work->current2 = gBtl->lightSets[1].directional;
        gEffectLightState.colors[0] = gBtl->lightSets[0].ambient;
        gEffectLightState.colors[1] = gBtl->lightSets[0].directional;
        RtQuatConvertToMatrix(&gBtl->lightSets[0].direction, &matrix);
        gEffectLightState.matrix = matrix;
        gEffectLightState.updated = 1;
        if ((work->flags & 4) == 0)
        {
            for (genus = 0; genus < 4; genus++)
            {
                for (unit = gBtl->unitLists[genus].head; unit != NULL; unit = unit->next)
                {
                    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
                    {
                        unit->mdl->shadowFlags |= (MDL_SHADOW_FLAG_SMOOTH_LIGHT | MDL_SHADOW_FLAG_STRAIGHT_DOWN);
                        unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_SKIP_FADE_IN_SETUP;
                        if ((work->flags & 1) != 0)
                        {
                            unit->mdl->shadowAlphaTarget = 0;
                            unit->mdl->shadowAlphaStep = 6;
                        }
                        else
                        {
                            unit->mdl->shadowAlphaTarget = 0x50;
                            unit->mdl->shadowAlphaStep = 4;
                        }
                        unit->mdl->shadowLightBlend = 0.025f;
                        unit->mdl->shadowLightMaxAngle = 6.2831855f;
                    }
                }
            }
        }
    }

    totalFrames = work->totalFrames;
    currentFrame = work->currentFrame;
    if (currentFrame < totalFrames)
    {
        ratio = (f32)currentFrame / (f32)totalFrames;
        inverse = 1.0f - ratio;

        firstR = work->current0.r * inverse;
        firstG = work->current0.g * inverse;
        firstB = work->current0.b * inverse;
        secondR = work->target0.r * ratio;
        secondG = work->target0.g * ratio;
        secondB = work->target0.b;
        color.r = firstR + secondR;
        color.g = firstG + secondG;
        color.b = firstB + secondB * ratio;
        color.a = 1.0f;
        gBtl->tints[0] = color;
        K_Scene_SetFieldColorScale(&color);

        firstR = work->current1.r * inverse;
        firstG = work->current1.g * inverse;
        firstB = work->current1.b * inverse;
        firstA = work->current1.a * inverse;
        secondR = work->target1.r * ratio;
        secondG = work->target1.g * ratio;
        secondB = work->target1.b * ratio;
        secondA = work->target1.a;
        gBtl->lightSets[1].ambient.r = firstR + secondR;
        gBtl->lightSets[1].ambient.g = firstG + secondG;
        gBtl->lightSets[1].ambient.b = firstB + secondB;
        gBtl->lightSets[1].ambient.a = firstA + secondA * ratio;

        firstG = work->current2.g * inverse;
        firstB = work->current2.b * inverse;
        firstA = work->current2.a * inverse;
        secondG = work->target2.g * ratio;
        secondB = work->target2.b * ratio;
        secondA = work->target2.a * ratio;
        firstR = work->current2.r;
        gBtl->lightSets[1].directional.r = firstR * inverse + work->target2.r * ratio;
        gBtl->lightSets[1].directional.g = firstG + secondG;
        gBtl->lightSets[1].directional.b = firstB + secondB;
        gBtl->lightSets[1].directional.a = firstA + secondA;
    }
    else
    {
        K_Scene_SetFieldColorScale(&work->target0);
        gBtl->tints[0] = work->target0;
        gBtl->lightSets[1].ambient = work->target1;
        gBtl->lightSets[1].directional = work->target2;
        return 1;
    }

    work->currentFrame++;
    return 0;
}
#pragma pop













/* W323 measured: opt_common_subs off nd423->35, object 684/704; default nd423, 684/704. */
// FUN_002A0050
BtlPacket* btlMainCreateColorWorkPacket(u32 lightColor, u32 ambientColor, u32 fogColor, u32 duration, u16 flags)
{
    BtlMainColorWork *work;
    BtlPacket *packet;
    PackedRgba packed;

    packet = btlPacketCreate(BTLMAIN_PACKET_COLORWORK, 0x6c);
    packet->updateFunc = btlMainUpdateColorWorkPacket;
    work = packet->workData;

    packed.word = lightColor;
    work->target0.r = 0.003921569f * (float)packed.rgba.r;
    work->target0.g = 0.003921569f * (float)packed.rgba.g;
    work->target0.b = 0.003921569f * (float)packed.rgba.b;
    work->target0.a = 0.003921569f * (float)packed.rgba.a;

    packed.word = ambientColor;
    work->target1.r = 0.003921569f * (float)packed.rgba.r;
    work->target1.g = 0.003921569f * (float)packed.rgba.g;
    work->target1.b = 0.003921569f * (float)packed.rgba.b;
    work->target1.a = 0.003921569f * (float)packed.rgba.a;

    packed.word = fogColor;
    work->target2.r = 0.003921569f * (float)packed.rgba.r;
    work->target2.g = 0.003921569f * (float)packed.rgba.g;
    work->target2.b = 0.003921569f * (float)packed.rgba.b;
    work->target2.a = 0.003921569f * (float)packed.rgba.a;

    work->totalFrames = duration;
    work->flags = flags;
    return packet;
}

/* W389 measured: opt_common_subs off + opt_dead_assignments off nd680->592, object 952/1008 -> 1008/1008. */
/* measured: btlMainUpdateFadePacket nd 1900 -> 0 with these two: retail hoists the unit loop's constants (opt_loop_invariants) and keeps the named
 * first/second values live across the blend (opt_lifetimes), like the other fade update above. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the light fade packet. */
// FUN_002A0440
u32 btlMainUpdateFadePacket(void* workData)
{
    BtlMainFadeWork* work = workData;
    RwRGBAReal color;
    RwRGBAReal target;
    BtlUnit* unit;
    u32 flags;
    u32 genus;
    u32 totalFrames;
    u32 currentFrame;
    f32 ratio;
    f32 inverse;
    f32 firstR;
    f32 firstG;
    f32 firstB;
    f32 firstA;
    f32 secondR;
    f32 secondG;
    f32 secondB;
    f32 secondA;

    flags = gBtl->flags;
    if ((flags & BTL_FLAG_LIGHT_OVERRIDE) == 0)
    {
        return 1;
    }
    if ((flags & 0x2000000) == 0)
    {
        return 1;
    }

    if (work->currentFrame == 0)
    {
        work->start[0] = gBtl->tints[0];
        work->start[3] = gBtl->lightSets[1].ambient;
        work->start[4] = gBtl->lightSets[1].directional;
        work->start[1] = *K_Scene_GetFldAmbLightColor();
        work->start[2] = *K_Scene_GetFldDirLightColor();
        for (genus = 0; genus < 4; genus++)
        {
            for (unit = gBtl->unitLists[genus].head; unit != NULL; unit = unit->next)
            {
                unit->cols[2] = unit->cols[3];
                unit->startLightColor = unit->lightColor;
                if ((work->flags & BTL_LIGHT_FADE_SKIP_SHADOW) == 0 && (unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
                {
                    unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_SMOOTH_LIGHT;
                    unit->mdl->shadowFlags &= 0xeb;
                    unit->mdl->shadowAlphaTarget = 0;
                    unit->mdl->shadowAlphaStep = unit->mdl->shadowAlpha;
                    if (work->totalFrames != 0)
                    {
                        unit->mdl->shadowAlphaStep = unit->mdl->shadowAlphaStep / work->totalFrames;
                    }
                }
            }
        }
    }

    target.r = 0.003921569f * (f32)gBtlWhite.r;
    target.g = 0.003921569f * (f32)gBtlWhite.g;
    target.b = 0.003921569f * (f32)gBtlWhite.b;
    target.a = 0.003921569f * (f32)gBtlWhite.a;

    totalFrames = work->totalFrames;
    currentFrame = work->currentFrame;
    if (currentFrame < totalFrames)
    {
        ratio = (f32)currentFrame / (f32)totalFrames;
        inverse = 1.0f - ratio;

        firstR = work->start[0].r * inverse;
        firstG = work->start[0].g * inverse;
        firstB = work->start[0].b * inverse;
        secondR = target.r * ratio;
        secondG = target.g * ratio;
        secondB = target.b;
        color.r = firstR + secondR;
        color.g = firstG + secondG;
        color.b = firstB + secondB * ratio;
        color.a = 1.0f;
        gBtl->tints[0] = color;
        K_Scene_SetFieldColorScale(&color);

        firstR = work->start[1].r * inverse;
        firstG = work->start[1].g * inverse;
        firstB = work->start[1].b * inverse;
        firstA = work->start[1].a * inverse;
        secondR = gBtl->lightSets[0].ambient.r * ratio;
        secondG = gBtl->lightSets[0].ambient.g * ratio;
        secondB = gBtl->lightSets[0].ambient.b * ratio;
        secondA = gBtl->lightSets[0].ambient.a;
        color.r = firstR + secondR;
        color.g = firstG + secondG;
        color.b = firstB + secondB;
        color.a = firstA + secondA * ratio;
        *K_Scene_GetFldAmbLightColor() = color;

        firstR = work->start[2].r * inverse;
        firstG = work->start[2].g * inverse;
        firstB = work->start[2].b * inverse;
        firstA = work->start[2].a * inverse;
        secondR = gBtl->lightSets[0].directional.r * ratio;
        secondG = gBtl->lightSets[0].directional.g * ratio;
        secondB = gBtl->lightSets[0].directional.b * ratio;
        secondA = gBtl->lightSets[0].directional.a;
        color.r = firstR + secondR;
        color.g = firstG + secondG;
        color.b = firstB + secondB;
        color.a = firstA + secondA * ratio;
        *K_Scene_GetFldDirLightColor() = color;

        firstR = work->start[3].r * inverse;
        firstG = work->start[3].g * inverse;
        firstB = work->start[3].b * inverse;
        firstA = work->start[3].a * inverse;
        secondR = gBtl->lightSets[2].ambient.r * ratio;
        secondG = gBtl->lightSets[2].ambient.g * ratio;
        secondB = gBtl->lightSets[2].ambient.b * ratio;
        secondA = gBtl->lightSets[2].ambient.a;
        gBtl->lightSets[1].ambient.r = firstR + secondR;
        gBtl->lightSets[1].ambient.g = firstG + secondG;
        gBtl->lightSets[1].ambient.b = firstB + secondB;
        gBtl->lightSets[1].ambient.a = firstA + secondA * ratio;

        firstR = work->start[4].r * inverse;
        firstG = work->start[4].g * inverse;
        firstB = work->start[4].b * inverse;
        firstA = work->start[4].a * inverse;
        secondR = gBtl->lightSets[2].directional.r * ratio;
        secondG = gBtl->lightSets[2].directional.g * ratio;
        secondB = gBtl->lightSets[2].directional.b * ratio;
        secondA = gBtl->lightSets[2].directional.a;
        gBtl->lightSets[1].directional.r = firstR + secondR;
        gBtl->lightSets[1].directional.g = firstG + secondG;
        gBtl->lightSets[1].directional.b = firstB + secondB;
        gBtl->lightSets[1].directional.a = firstA + secondA * ratio;

        if ((work->flags & BTL_LIGHT_FADE_SKIP_UNIT_TINT) == 0)
        {
            for (genus = 0; genus < 4; genus++)
            {
                for (unit = gBtl->unitLists[genus].head; unit != NULL; unit = unit->next)
                {
                    firstR = 0.003921569f * (f32)unit->cols[2].r * inverse;
                    firstG = 0.003921569f * (f32)unit->cols[2].g * inverse;
                    firstB = 0.003921569f * (f32)unit->cols[2].b * inverse;
                    firstA = 0.003921569f * (f32)unit->cols[2].a * inverse;
                    secondR = target.r * ratio;
                    secondG = target.g * ratio;
                    secondB = target.b * ratio;
                    secondA = target.a * ratio;
                    color.r = firstR + secondR;
                    color.g = firstG + secondG;
                    color.b = firstB + secondB;
                    color.a = firstA + secondA;
                    unit->cols[3].r = (u8)(s32)(color.r * 255.0f + 0.5f);
                    unit->cols[3].g = (u8)(s32)(color.g * 255.0f + 0.5f);
                    unit->cols[3].b = (u8)(s32)(color.b * 255.0f + 0.5f);
                    unit->cols[3].a = (u8)(s32)(color.a * 255.0f + 0.5f);
                    unit->lightColor.r = unit->startLightColor.r * inverse;
                    unit->lightColor.g = unit->startLightColor.g * inverse;
                    unit->lightColor.b = unit->startLightColor.b * inverse;
                    unit->lightColor.a = unit->startLightColor.a * inverse;
                }
            }
        }
    }
    else
    {
        K_Scene_SetFieldColorScale(&target);
        gBtl->tints[0] = target;
        *K_Scene_GetFldAmbLightColor() = gBtl->lightSets[0].ambient;
        *K_Scene_GetFldDirLightColor() = gBtl->lightSets[0].directional;
        gBtl->lightSets[1].ambient = gBtl->lightSets[2].ambient;
        gBtl->lightSets[1].directional = gBtl->lightSets[2].directional;
        if ((work->flags & BTL_LIGHT_FADE_SKIP_UNIT_TINT) == 0)
        {
            color.r = 0.003921569f * (f32)gBtlCharTint.r;
            color.g = 0.003921569f * (f32)gBtlCharTint.g;
            color.b = 0.003921569f * (f32)gBtlCharTint.b;
            color.a = 0.003921569f * (f32)gBtlCharTint.a;
            for (genus = 0; genus < 4; genus++)
            {
                for (unit = gBtl->unitLists[genus].head; unit != NULL; unit = unit->next)
                {
                    unit->cols[3] = gBtlWhite;
                    unit->lightColor = color;
                }
            }
        }
        if ((work->flags & BTL_LIGHT_FADE_SKIP_SHADOW) == 0)
        {
            for (genus = 0; genus < 4; genus++)
            {
                for (unit = gBtl->unitLists[genus].head; unit != NULL; unit = unit->next)
                {
                    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0 && (unit->mdl->shadowFlags & MDL_SHADOW_FLAG_SKIP_FADE_IN_SETUP) == 0)
                    {
                        unit->mdl->shadowFlags &= ~(MDL_SHADOW_FLAG_DIRECTIONAL_LIGHT | MDL_SHADOW_FLAG_STRAIGHT_DOWN);
                        unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_SMOOTH_LIGHT;
                        unit->mdl->shadowMinDirY = 1.25f * unit->mdl->shadowMinDirYTarget;
                        unit->mdl->shadowMinDirYBlend = 0.1f;
                        unit->mdl->shadowAlpha = 0;
                        unit->mdl->shadowAlphaTarget = 0xa0;
                        unit->mdl->shadowAlphaStep = 6;
                        unit->mdl->shadowLightBlend = 1.0f;
                        unit->mdl->shadowLightMaxAngle = 6.2831855f;
                        if (unit->mdl->shadowMinDirY > 1.0f)
                        {
                            unit->mdl->shadowMinDirY = 1.0f;
                        }
                    }
                }
            }
        }
        return 1;
    }
    work->currentFrame++;
    return 0;
}
#pragma pop

// FUN_002A1080
BtlPacket* btlMainCreateFadePacket(s32 duration, u16 flags)
{
    BtlMainFadeWork* work;
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMAIN_PACKET_FADE, 0x5c);
    packet->updateFunc = btlMainUpdateFadePacket;
    work = packet->workData;
    work->totalFrames = duration;
    work->flags = flags;
    return packet;
}

/* W389 measured: opt_common_subs off with existing opt_loop_invariants on nd356->309, object 544/576 -> 556/576. */
// FUN_002A10E0
u32 btlMainUpdateTintPacket(void* workData)
{
    BtlMainLerpWork* work = workData;
    f32 currentFloat;
    f32 totalFloat;
    f32 ratio;
    f32 inverse;
    RwRGBAReal results;
    u32 totalFrames;
    u32 currentFrame;

    if (work->currentFrame == 0)
    {
        work->target = gBtl->tints[1];
    }

    totalFrames = work->totalFrames;
    currentFrame = work->currentFrame;
    if (currentFrame < totalFrames)
    {
        currentFloat = (f32)currentFrame;
        totalFloat = (f32)totalFrames;
        ratio = currentFloat / totalFloat;
        inverse = 1.0f - ratio;
        results.r = work->target.r * inverse + work->value.r * ratio;
        results.g = work->target.g * inverse + work->value.g * ratio;
        results.b = work->target.b * inverse + work->value.b * ratio;
        results.a = work->target.a * inverse + work->value.a * ratio;
        gBtl->tints[1] = results;
    }
    else
    {
        gBtl->tints[1] = work->value;
        return 1;
    }
    work->currentFrame++;
    return 0;
}

// FUN_002A1280
BtlPacket* btlMainCreateTintPacket(u32 color, u32 duration)
{
    BtlMainLerpWork* work;
    BtlPacket* packet;
    PackedRgba packed;

    packet = btlPacketCreate(BTLMAIN_PACKET_TINT, 0x28);
    packet->updateFunc = btlMainUpdateTintPacket;
    work = packet->workData;
    packed.word = color;
    work->value.r = 0.003921569f * (float)packed.rgba.r;
    work->value.g = 0.003921569f * (float)packed.rgba.g;
    work->value.b = 0.003921569f * (float)packed.rgba.b;
    work->value.a = 0.003921569f * (float)packed.rgba.a;
    work->totalFrames = duration;
    return packet;
}

/* Removing this loses btlMainUpdateColorFadePacket (MATCH nd0 -> MISMATCH nd432) - measured. */
#pragma opt_common_subs off
/* Update of the character tint fade packet: blends gBtl->tints[1] from its start colour toward gBtlCharTint over the
 * packet's duration. */
// FUN_002A1400
u32 btlMainUpdateColorFadePacket(void* workData)
{
    BtlMainTintFadeWork* work = workData;
    f32 ratio;
    f32 inverse;
    u32 duration;
    u32 counter;
    RwRGBAReal output;
    RwRGBAReal target;
    if (work->counter == 0)
    {
        work->start = gBtl->tints[1];
    }
    target.r = 0.003921569f * (f32)gBtlCharTint.r;
    target.g = 0.003921569f * (f32)gBtlCharTint.g;
    target.b = 0.003921569f * (f32)gBtlCharTint.b;
    target.a = 0.003921569f * (f32)gBtlCharTint.a;
    duration = work->duration;
    counter = work->counter;
    if (counter < duration)
    {
        ratio = (f32)counter / (f32)duration;
        inverse = 1.0f - ratio;
        output.r = work->start.r * inverse + target.r * ratio;
        output.g = work->start.g * inverse + target.g * ratio;
        output.b = work->start.b * inverse + target.b * ratio;
        output.a = work->start.a * inverse + target.a * ratio;
        gBtl->tints[1] = output;
    }
    else
    {
        gBtl->tints[1] = target;
        return 1;
    }
    work->counter = work->counter + 1;
    return 0;
}
#pragma opt_common_subs reset

// FUN_002A16C0
BtlPacket* btlMainCreateColorFadePacket(s32 duration)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMAIN_PACKET_COLORFADE, 0x18);
    packet->updateFunc = btlMainUpdateColorFadePacket;
    ((BtlMainTintFadeWork*)packet->workData)->duration = duration;
    return packet;
}

/* Hoist invariant tint-mask bookkeeping out of the target loop (nd 104 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Update of the other-units fade-out packet: during a skill that is not the all-out attack it fades the alpha of the
 * units of the target mask that are neither the user nor targeted down to 0 and keeps the targets opaque. */
// FUN_002a1710
u32 btlMainUpdateOtherUnitsFadeOutPacket(void* workData)
{
    BtlUnitTintWork* work = workData;
    BtlAction* action;
    BtlUnit* unit;
    u32 result;
    u16 selector;
    u16 targetMask;
    u16 targetIndex;
    u16 index;
    s32 playersOnly;
    u8 fade;
    u32 current;
    u32 total;
    f32 ratio;

    result = 1;
    action = work->action;
    selector = work->selector;
    if (gBtl->scriptFlags & BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS) {
        return result;
    }
    if (gBtlSkillTable[selector].effectKind == BTL_SKILL_EFFECT_ALL_OUT) {
        return result;
    }
    if (action->target.targetedCount < 2 && action->unit->genus != UNIT_GENUS_PC) {
        return result;
    }
    if (btlActionHasNoTargetClass(action) != 0) {
        targetMask = 1u << action->unit->genus;
    } else {
        targetMask = (1u << UNIT_GENUS_PC) | (1u << UNIT_GENUS_EC);
    }
    if (action->unit->genus == UNIT_GENUS_PC) {
        u16 count;
        playersOnly = 1;
        targetIndex = 0;
        count = action->target.targetedCount;
        for (; targetIndex < count; targetIndex++) {
            BtlAction* target = action->target.targetedActions[targetIndex];
            if (target->unit->genus != UNIT_GENUS_PC) {
                playersOnly = 0;
                break;
            }
        }
        if (playersOnly != 0) {
            return 1;
        }
    }
    total = work->totalFrames;
    current = work->currentFrame;
    if (current < total) {
        f32 opacity;
        ratio = (f32)current / (f32)total;
        opacity = 1.0f - ratio;
        fade = 255.0f * opacity;
        result = 0;
    } else {
        fade = 0;
    }
    for (index = 0; index < 2; index++) {
        BtlUnitList* list = &gBtl->unitLists[index];
        for (unit = list->head; unit != NULL; unit = unit->next) {
            if ((targetMask & (1u << unit->genus)) && unit->resTypeId != 0 &&
                !(unit->flags3 & BTLUNIT_FLAG3_DEAD) && unit != action->unit) {
                RwRGBA color = unit->cols[0];
                color.a = fade;
                btlUnitSetColor(unit, color);
            }
        }
    }
    for (index = 0; index < action->target.targetedCount; index++) {
        BtlAction* target = action->target.targetedActions[index];
        BtlUnit* targetUnit = target->unit;
        RwRGBA color = targetUnit->cols[0];
        color.a = 0xff;
        btlUnitSetColor(targetUnit, color);
    }
    work->currentFrame++;
    return result;
}
#pragma pop

// FUN_002A1B00
BtlPacket* btlMainCreateOtherUnitsFadeOutPacket(BtlAction* action, u16 selector, s32 duration)
{
    BtlUnitTintWork* work;
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMAIN_PACKET_OTHERUNITSFADEOUT, 0x10);
    packet->updateFunc = btlMainUpdateOtherUnitsFadeOutPacket;
    work = packet->workData;
    work->action = action;
    work->totalFrames = duration;
    work->selector = selector;
    work->currentFrame = 0;
    /* Callers use the packet: retail leaves it in v0 and returns through jr $31. */
    return packet;
}

/* Update of the unit fade-in packet: raises the alpha of every live party and enemy unit up to a threshold that rises
 * over the packet's frames (fades the units back in). */
// FUN_002A1B70
u32 btlMainUpdateUnitFadeInPacket(void* work)
{
    BtlUnitList* list;
    RwRGBA color;
    f32 scaledAlpha;
    f32 totalFloat;
    f32 currentFloat;
    BtlUnit* unit;
    s32 index;
    s32 result;
    s32 compareThreshold;
    u8 threshold;
    u32 current;
    u32 total;
    u32* fadeWork;

    fadeWork = (u32*)work;
    if (((gBtl->flags & BTL_FLAG_RESET_PENDING) != 0) &&
        ((gBtl->pendingResetFlags & BTL_RESET_UNIT_FADE_IN) != 0))
    {
        return 1;
    }

    result = 1;
    total = fadeWork[0];
    current = fadeWork[1];
    if (current < total)
    {
        currentFloat = (f32)(u32)current;
        totalFloat = (f32)(u32)total;
        scaledAlpha = 255.0f * (currentFloat / totalFloat);
        threshold = (u8)scaledAlpha;
        result = 0;
    }
    else
    {
        threshold = 0xFF;
    }

    index = 0;
    compareThreshold = threshold & 0xFF;
    while ((index & 0xFFFF) < 2)
    {
        list = &gBtl->unitLists[(u16)index];
        unit = list->head;
        while (unit != NULL)
        {
            if ((unit->resTypeId != 0) && ((unit->flags3 & BTLUNIT_FLAG3_DEAD) == 0))
            {
                color = unit->cols[0];
                if ((s32)color.a < compareThreshold)
                {
                    color.a = threshold;
                    btlUnitSetColor(unit, color);
                }
            }
            unit = unit->next;
        }
        index = (index + 1) & 0xFFFF;
    }

    fadeWork[1] = fadeWork[1] + 1;
    return result;
}

// FUN_002A1DB0
BtlPacket* btlMainCreateUnitFadeInPacket(s32 arg)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMAIN_PACKET_UNITFADEIN, (s32)8);
    packet->updateFunc = btlMainUpdateUnitFadeInPacket;
    *(s32*)packet->workData = arg;
    return packet;
}

/* Blend two key frames: positions linearly, rotations by the prepared spherical/linear weights. */
// FUN_002A1E00
void btlMainBlendCameraKeyFrames(BtlCameraKeyFrame* out, BtlCameraKeyFrame* first, BtlCameraKeyFrame* second, f32 weight)
{
  f32 inverse;
  f32 firstY;
  f32 firstZ;
  f32 secondY;
  f32 secondZ;
  f32 angle;
  f32 angleSquared;
  f32 polynomial;
  f32 cube;
  BtlMainSlerpResult slerp;

  inverse = 1.0f - weight;
  firstY = first->pos.y * inverse;
  firstZ = first->pos.z * inverse;
  secondY = second->pos.y * weight;
  secondZ = second->pos.z * weight;
  out->pos.x = first->pos.x * inverse + second->pos.x * weight;
  out->pos.y = firstY + secondY;
  out->pos.z = firstZ + secondZ;
  FUN_004be310(&first->rot, &second->rot, &slerp);
  if (weight <= 0.0f) {
    out->rot = first->rot;
  }
  else if (1.0f <= weight) {
    out->rot = second->rot;
  }
  else {
    if (slerp.mode == 0) {
      inverse = inverse * slerp.angle;
      angleSquared = inverse * inverse;
      polynomial = gSinPolyC13A * angleSquared + (-2.505076e-08f);
      polynomial = angleSquared * polynomial + sBtlCameraSinC9A;
      polynomial = angleSquared * polynomial + (-0.0001984127f);
      polynomial = angleSquared * polynomial + 0.008333334f;
      polynomial = angleSquared * polynomial + gSinPolyC3A;
      cube = angleSquared * inverse;
      inverse = cube * polynomial + inverse;
      weight = weight * slerp.angle;
      angleSquared = weight * weight;
      polynomial = gSinPolyC13A * angleSquared + (-2.505076e-08f);
      polynomial = angleSquared * polynomial + sBtlCameraSinC9A;
      polynomial = angleSquared * polynomial + (-0.0001984127f);
      polynomial = angleSquared * polynomial + 0.008333334f;
      polynomial = angleSquared * polynomial + gSinPolyC3A;
      cube = angleSquared * weight;
      weight = cube * polynomial + weight;
    }
    out->rot.imag.x = slerp.current0 * inverse;
    out->rot.imag.y = slerp.current1 * inverse;
    out->rot.imag.z = slerp.current2 * inverse;
    out->rot.imag.x = slerp.next0 * weight + out->rot.imag.x;
    out->rot.imag.y = slerp.next1 * weight + out->rot.imag.y;
    out->rot.imag.z = slerp.next2 * weight + out->rot.imag.z;
    out->rot.real = slerp.current3 * inverse + slerp.next3 * weight;
  }
}

/* Queue one key at the ring's write index. The position also goes to the spline unless bit 0 of the
 * curve flags is set. */
static inline void btlMainCurvePushKey(BtlCameraCurve* curve, RwV3d* position, RtQuat* rotation)
{
    u16 index;

    index = curve->tail;
    if (position != NULL)
    {
        curve->key[index].pos = *position;
        if ((curve->flags & BTLCAMERA_CURVE_FLAG_NO_KEYS) == 0)
        {
            FUN_0048d370(curve->spline, index, position);
        }
    }
    if (rotation != NULL)
    {
        curve->key[index].rot = *rotation;
    }
    index++;
    if (index >= 4)
    {
        index = 0;
    }
    curve->tail = index;
    curve->count++;
}

// FUN_002A2050
u32 btlMainCurveAppendKeyframe(BtlCameraCurve* curve, RwV3d* position, RtQuat* rotation)
{
    if (curve->count >= 4)
    {
        return 0;
    }
    btlMainCurvePushKey(curve, position, rotation);
    return 1;
}

// FUN_002A2170
void btlMainCurveReset(BtlCameraCurve* curve, BtlCameraKeyFrame* pose)
{
    curve->flags = 0;
    curve->head = 0;
    curve->count = 0;
    curve->tail = 0;
    curve->progress = 0;
    curve->time = 0;
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &pose->pos, &pose->rot);
    }
}

extern f32 gBtlCurveStartBlend;

/* Resets a camera curve and fills it with the key frames first, a blend of first and last, and last (four-key ring
 * buffer) for the given mode. */
// FUN_002A2290
void btlMainCurveSetPoses(BtlCameraCurve* curve, BtlCameraKeyFrame* first, BtlCameraKeyFrame* last, u16 mode)
{
    BtlCameraKeyFrame blend;

    curve->flags = mode;
    curve->head = 0;
    curve->count = 0;
    curve->tail = 0;
    curve->progress = 0;
    curve->time = 0;
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &first->pos, &first->rot);
    }
    btlMainBlendCameraKeyFrames(&blend, first, last, gBtlCurveStartBlend);
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &blend.pos, &blend.rot);
    }
    btlMainBlendCameraKeyFrames(&blend, first, last, 0.6666667f);
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &blend.pos, &blend.rot);
    }
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &last->pos, &last->rot);
    }
}

/* Reset the curve and queue four explicit poses in order. */
// FUN_002A2660
void btlMainCurveSetFourPoses(BtlCameraCurve* curve, BtlCameraKeyFrame* first, BtlCameraKeyFrame* second,
                              BtlCameraKeyFrame* third, BtlCameraKeyFrame* fourth, u16 mode)
{
    curve->flags = mode;
    curve->head = 0;
    curve->count = 0;
    curve->tail = 0;
    curve->progress = 0;
    curve->time = 0;
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &first->pos, &first->rot);
    }
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &second->pos, &second->rot);
    }
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &third->pos, &third->rot);
    }
    if (curve->count < 4)
    {
        btlMainCurvePushKey(curve, &fourth->pos, &fourth->rot);
    }
}

/* measured: scoped locals and explicit value caches do not reproduce retail's loop shape; keep
 * loop invariants on and propagation off. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Evaluate cubic Bezier position weights across the four-key ring. */
// FUN_002A2A20
void btlMainEvalBezierPosition(BtlCameraCurve* curve, f32* outPos, f32 t)
{
  f32 weights[4];
  f32 f0;
  f32 f1;
  f32 f2;
  f32 f3;
  f32 f4;
  f32 coefficient;
  u16 i;
  s32 index;
  BtlCameraKeyFrame* key;
  f32* weight;

  f3 = 1.0f - t;
  f1 = f3 * f3;
  weights[0] = f3 * f1;
  f0 = t * f1;
  f2 = 3.0f;
  weights[1] = f2 * f0;
  f1 = t * t;
  f0 = f3 * f1;
  weights[2] = f2 * f0;
  weights[3] = t * f1;
  index = curve->head;
  *(RwV3d*)outPos = gZeroVector3;
  i = 0;
  while (i < 4) {
    weight = &weights[i];
    coefficient = *weight;
    key = &curve->key[(u16)index];
    f4 = key->pos.y * coefficient;
    f3 = key->pos.z * coefficient;
    outPos[0] = (outPos[0] + 0.0f) + key->pos.x * coefficient;
    outPos[1] += f4;
    outPos[2] += f3;
    index = (u16)(index + 1);
    if (index >= 4) {
      index = 0;
    }
    i++;
  }
}
#pragma pop

/* Recovered battle-misc harvest: 0x0029F4B0-0x002A16C0 */




















/* Evaluates the camera curve's position at time t by linear interpolation between two neighbouring keys of the
 * four-key ring buffer. */
// FUN_002A2B50
void btlMainEvalLinearPosition(BtlCameraCurve* curve, RwV3d* outPos, f32 t)
{
    u16 currentIndex;
    u16 nextIndex;
    f32 blend;
    f32 period;
    f32 currentY;
    f32 currentZ;
    f32 nextY;
    f32 nextZ;

    currentIndex = curve->head;
    period = gBtlCurveKeyPeriod;
    while (t >= period)
    {
        currentIndex++;
        t -= period;
    }
    t /= period;
    if (currentIndex >= 4)
    {
        currentIndex &= 3;
    }
    nextIndex = currentIndex + 1;
    if (nextIndex >= 4)
    {
        nextIndex &= 3;
    }
    blend = 1.0f - t;
    currentY = curve->key[currentIndex].pos.y;
    currentY = currentY * blend;
    currentZ = curve->key[currentIndex].pos.z;
    currentZ = currentZ * blend;
    nextY = curve->key[nextIndex].pos.y;
    nextY = nextY * t;
    nextZ = curve->key[nextIndex].pos.z;
    nextZ = nextZ * t;
    outPos->x = curve->key[currentIndex].pos.x * blend + curve->key[nextIndex].pos.x * t;
    outPos->y = currentY + nextY;
    outPos->z = currentZ + nextZ;
}

/* Select neighboring ring quaternions and blend them using the prepared spherical/linear mode and
 * sine approximation. */
// FUN_002A2C40
void btlMainEvalSlerpRotation(BtlCameraCurve* curve, RtQuat* rotation, f32 time)
{
  u16 index;
  u16 nextIndex;
  RtQuat* current;
  RtQuat* next;
  f32 period;
  f32 blend;
  f32 inverse;
  f32 f0;
  f32 f1;
  f32 f3;
  f32 f4;
  BtlMainSlerpResult result;

  blend = time;
  index = curve->head;
  period = gBtlCurveKeyPeriod;
  while (blend >= period) {
    index++;
    blend -= period;
  }
  blend = blend / period;

  if (index >= 4)
    index &= 3;
  nextIndex = (u16)((index + 1) & 0xffff);
  if (nextIndex >= 4)
    nextIndex &= 3;

  next = &curve->key[nextIndex].rot;
  current = &curve->key[index].rot;
  FUN_004be310(current, next, &result);

  if (blend <= 0.0f) {
    *rotation = *current;
    return;
  }
  if (1.0f <= blend) {
    *rotation = *next;
    return;
  }

  inverse = 1.0f - blend;
  if (result.mode == 0) {
    f4 = inverse * result.angle;
    f3 = f4 * f4;
    f0 = gSinPolyC13B * f3 + (-2.505076e-08f);
    f0 = f3 * f0 + 2.7557314e-06f;
    f0 = f3 * f0 + (-0.0001984127f);
    f0 = f3 * f0 + 0.008333334f;
    f1 = f3 * f0 + gSinPolyC3B;
    f0 = f3 * f4;
    inverse = f0 * f1 + f4;

    f4 = blend * result.angle;
    f3 = f4 * f4;
    f1 = gSinPolyC13B * f3 + (-2.505076e-08f);
    f1 = f3 * f1 + 2.7557314e-06f;
    f1 = f3 * f1 + (-0.0001984127f);
    f1 = f3 * f1 + 0.008333334f;
    f0 = f3 * f1 + gSinPolyC3B;
    f1 = f3 * f4;
    blend = f1 * f0 + f4;
  }

  rotation->imag.x = result.current0 * inverse;
  rotation->imag.y = result.current1 * inverse;
  rotation->imag.z = result.current2 * inverse;
  rotation->imag.x = result.next0 * blend + rotation->imag.x;
  rotation->imag.y = result.next1 * blend + rotation->imag.y;
  rotation->imag.z = result.next2 * blend + rotation->imag.z;
  rotation->real = result.current3 * inverse + result.next3 * blend;
}





























/* Sample the camera key frame curve (position by line or Bezier, rotation by slerp) at its current time. */
// FUN_002A2ED0
u32 btlCameraSampleKeyframes(BtlCameraCurve* curve, RwV3d* position, RtQuat* rotation)
{
    u16 frame;

    frame = curve->count;
    if (frame <= 0)
    {
        return 0;
    }
    if (frame < 2)
    {
        *position = curve->key[curve->head].pos;
        *rotation = curve->key[curve->head].rot;
        return 0;
    }
    if (frame < 4)
    {
        btlMainEvalLinearPosition(curve, position, curve->time);
    }
    else if ((curve->flags & BTLCAMERA_CURVE_FLAG_NO_KEYS) != 0)
    {
        btlMainEvalBezierPosition(curve, (f32*)position, curve->time);
    }
    else
    {
        FUN_0048d480(curve->spline, SPLINE_TIME_LINEAR, curve->time, position, NULL);
    }
    btlMainEvalSlerpRotation(curve, rotation, curve->time);
    return 1;
}

/* Advance the camera curve time by a delta and drop key frames that have been passed. */
// FUN_002A3010
u32 btlCameraAdvanceKeyframes(BtlCameraCurve* curve, f32 deltaTime)
{
    u16 frame;
    u16 counter;
    u32 result;
    f32 value;

    frame = curve->count;
    if (frame < 2)
    {
        curve->time = 0;
        return 0;
    }
    value = curve->time + deltaTime;
    if (frame < 3)
    {
        if (!(value < gBtlCurveKeyPeriod))
        {
            value = 0.0f;
            curve->count = frame - 1;
            curve->head = curve->head + 1;
        }
    }
    else if (frame < 4)
    {
        if (!(value < 0.6666667f))
        {
            value = 0.0f;
            curve->count = frame - 2;
            curve->head = curve->head + 2;
        }
    }
    else if (!(value < 0.9999f))
    {
        value = value - 1.0f;
        curve->count = frame - 3;
        curve->head = curve->head + 3;
    }
    counter = curve->head;
    if (counter >= 4)
    {
        curve->head = counter & 3;
    }
    curve->time = value;
    result = 1;
    return result;
}













// FUN_002A3110
void btlCameraSetCurveDuration(BtlCamera* camera, float duration)
{
    camera->curve.speed = (duration * 2.0f * 60.0f) / 2.0f;
    camera->curve.easeT = 0.5f;
    camera->curve.flags = camera->curve.flags & (u16)~BTLCAMERA_CURVE_FLAG_SMOOTHSTEP;
    camera->curve.flags = camera->curve.flags | BTLCAMERA_CURVE_FLAG_EASE;
}

// FUN_002A3160
void btlCameraSetCurveDurationLinear(BtlCamera* camera, float duration)
{
    camera->curve.speed = (duration * 60.0f) / 2.0f;
    camera->curve.flags = camera->curve.flags & (u16)~BTLCAMERA_CURVE_FLAG_SMOOTHSTEP;
    camera->curve.flags = camera->curve.flags & (u16)~BTLCAMERA_CURVE_FLAG_EASE;
}

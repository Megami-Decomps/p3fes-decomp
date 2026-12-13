#include "Battle/battle.h"
#include "h_cdvd.h"
#include "Battle/btlUnit.h"
#include "Battle/btlPacket.h"
#include "itfMesManager.h"
#include "Battle/btlAction.h"
#include "Battle/btlFade.h"
#include "Battle/btlVoice.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/k_misc.h"
#include "Kernel/Kwln/kwln.h"
#include "Graphics/Model/mdlEffect.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Script/scrTraceCode.h"
#include "Script/scrScriptProcess.h"
#include "Yajima/y_timeLimit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Main/admini.h"
#define datGetLevel datGetLevel_u8
#define datSetFatigueCounter datSetFatigueCounter_u16
#define datSetOldFatigueCounter datSetOldFatigueCounter_u16
#include "Main/g_data.h"
#include "Battle/btlEffect.h"
#include "Battle/btlEfficacy.h"
#include "Battle/btlSupport.h"
#include "Battle/btlBossElizabeth.h"
#include "Main/Battle/Result/br_root.h"
#include "GameIds/skillIds.h"
#include "Graphics/Model/mdlEffectIds.h"
#undef datGetLevel
#undef datSetFatigueCounter
#undef datSetOldFatigueCounter
extern s32 datGetLevel(s16 pcId);
extern void datSetFatigueCounter(s16 pcId, s64 fatigueCounter);
extern void datSetOldFatigueCounter(s16 pcId, s64 fatigueCounter);
#include "g_flags.h"
#include "temporary.h"
#include "Battle/btlActorRecord.h"
#include "Graphics/Model/mdlCueTypes.h"

#define BTL_CHAR_RESID_BASE 0x100
#define BTL_CHAR_RESID_MAX  0x200

static u64 sUID = 1;                             // 007cc510
static u16 sCurrCharResId = BTL_CHAR_RESID_BASE; // 007cc518

BtlEncountTable* gEncountTbl; // 007ce4a8
static u32 sTartarusHeroDeathHandled;           // 007ce3f0
Battle* gBtl;                 // 007ce3ec. NULL when not in a battle

u32 btlDestroy();
void btlMainTeardownNoop(void);
void btlMainDestroyScene(void);
void btlUnitReleaseAll(void);
void btlEffectReleaseAllNodes(void);
void btlReleaseSoundBank(void);
void btlSupportTeardownNoop(void);
void btlBossReleasePak(void);
extern u8 gBtlResPool[];
/* One battle resource-pack description: the retail and scenario file names,
 * followed by the destinations the unpacked blobs are copied to. */
typedef struct BtlResSlot
{
    void** output;      /* 0x00. NULL terminates the list */
    u32 pad_0004;
} BtlResSlot;

typedef struct BtlResDesc
{
    const char* path[2];    /* 0x00 */
    BtlResSlot slot[20];    /* 0x08 */
} BtlResDesc;

/* SLUS 0x692d40: eight 0xa8 descriptors. Path 0/1 selects the file. Each non-null slot
 * receives one length-prefixed block; the file supplies the size, not the slot's second word.
 * Reload replaces the pointers. See docs/data-tables-battle.md. */
/* Descriptor 4 loads ENCOUNT or ENCOUNT_F. Block 0 supplies 1024 rows at file +4; +0x16 in each is a selector
 * for btlSoundPlayBgm, not the music ID. See docs/bindings.md. */
extern const BtlResDesc gBtlResDescs[];
extern u32 gBtlResPoolUsed;
extern HCdvd* gBtlResCdvd;
extern u32 gBtlResLoadIndex;
/* The clamp range of the starting fatigue counter of one party member (btlRollPartyFatigue). */
typedef struct BtlFatigueRange
{
    u16 lower;
    u16 upper;
} BtlFatigueRange;
extern BtlFatigueRange* gBtlFatigueRanges;
extern u32 btlLoadResourceDesc(const BtlResDesc* descriptor, u32 synchronous);
extern void btlInitAnswerPlayerRecord(void);
extern void* btlUpdateTableReloadTask(KwlnTask* task);
extern void btlCameraRestoreShinjiroMetisAttackDownScript(void);
extern void btlEffectLoadShadowFormations(void);
extern void btlVoiceLoadAfs(void);
extern void datPersonaNoOp(void);

// FUN_0027cb80
u64 btlGetUID()
{
    sUID++;

    if (sUID >= BTL_UIDMAX)
    {
        sUID = 1;
    }

    return sUID;
}

// FUN_0027cbd0
u16 btlFindFreeCharResId(void)
{
    do
    {
        if (++sCurrCharResId >= BTL_CHAR_RESID_MAX)
        {
            sCurrCharResId = BTL_CHAR_RESID_BASE;
        }
    } while (MT_Scene_GetRes(RESRC_MAKE_TYPEID(sCurrCharResId, RESRC_TYPE_MODELCHAR)) != NULL);

    return sCurrCharResId;
}

/* Update task of the battle: while Battle flag 1 is set runs the per-flip chain (packets, state, actions, order,
 * lights, units, sound, formation, camera, voice); otherwise stops the battle. */
// FUN_0027cc30
void* btlUpdateTask(KwlnTask* btlTask)
{
    if (gBtl->flags & BTL_FLAG_ACTIVE)
    {
        kwlnSetDrawLayer(MDL_EFFECT_LAYER_3D);
        btlTargetUpdateRushToggle();
        btlPacketUpdateList(BTLPACKET_TYPE_0);
        btlMainUpdateState();
        btlActionUpdateAll();
        btlOrderUpdate();
        btlMainUpdateSceneLights();
        btlUnitUpdateAll();
        btlSoundUpdateRecords();
        btlEffectUpdateNoop();
        btlCameraMain();
        btlVoiceUpdateNoop();
        btlSoundUpdate();
        btlPacketUpdateList(BTLPACKET_TYPE_1);
    }
    else
    {
        btlStop();
    }

    return KWLNTASK_CONTINUE;
}

// FUN_0027ccf0
void* btlUpdateDraw3DTask(KwlnTask* btlDraw3DTask)
{
    if (kwlnCameraBeginUpdate() != NULL)
    {
        kwlnSetDrawLayer(MDL_EFFECT_LAYER_3D);
        btlPacketUpdateList(BTLPACKET_TYPE_3D);
        btlUnitDrawAll();
        btlEffectDrawAll();
        btlCameraDebugDraw();
        kwlnCameraEndUpdate();
    }

    return KWLNTASK_CONTINUE;
}

// FUN_0027cd70
void* btlUpdateDraw3DFrontTask(KwlnTask* btlDraw3DFrontTask)
{
    kwlnSetDrawLayer(MDL_EFFECT_LAYER_FRONT);
    btlUnitDrawFrontModels();

    return KWLNTASK_CONTINUE;
}

// FUN_0027cda0
void* btlUpdateDraw2DTask(KwlnTask* btlDraw2DTask)
{
    kwlnSetDrawLayer(MDL_EFFECT_LAYER_2D);
    btlPacketUpdateList(BTLPACKET_TYPE_2D);
    btlMainDrawColorOverlay();
    btlEffectDrawNoop();

    return KWLNTASK_CONTINUE;
}

// FUN_0027cdf0
void btlDestroyTask(KwlnTask* btlTask)
{
    btlDestroy();
}

// FUN_0027ce10
void btlStop()
{
    if (kwlnTaskGetTaskByName("battle") != NULL)
    {
        kwlnTaskDestroyWithHierarchy(gBtl->btlTask);
    }
}

// FUN_0027CE50
void btlClearDatFlagBlock(void)
{
    s32 i;

    for (i = 0x1540; i <= 0x15bf; i++)
    {
        datClearFlag(i);
    }
    for (i = 0x15c0; i <= 0x15ff; i++)
    {
        datClearFlag(i);
    }
}

/* Allocate and zero gBtl, reset battle IDs and subsystems, open the message handle, clear flags 0x1540-0x15ff and
 * hide the date HUD. Activation follows in btlStart. */
// FUN_0027ced0
void btlCreate()
{
    s32 i;

    sUID = 1;
    sCurrCharResId = BTL_CHAR_RESID_BASE;

    gBtl = RwMalloc(sizeof(Battle), rwMEMHINTDUR_GLOBAL);
    memset(gBtl, 0, sizeof(Battle));

    gBtl->mesHandleIdx = itfMesMngInitialize(gBtlMessageBmd);

    for (i = 0x1540; i <= 0x15bf; i++)
    {
        datClearFlag(i);
    }

    for (i = 0x15c0; i <= 0x15ff; i++)
    {
        datClearFlag(i);
    }

    btlTargetResetRouteSearch();
    btlPacketInitNoop();
    btlCameraInit();
    btlSoundReset();
    btlVoiceInit();
    btlEffectCreateNoop();
    btlOrderInit();
    btlMainSetStateNon();
    btlEfficacyReset();
    btlEffectInitNoop();
    datSetFlag(FLG_HIDE_DATE_HUD, true);

    /* Includes BTL_FLAG_UNK40 (0x40). The battle BGM helpers (play, stop, fade to stop and stop battle
     * BGM) act only while it is set. */
    gBtl->flags |= (BTL_FLAG_UNK04 | BTL_FLAG_UNK08 | BTL_FLAG_APPLY_HP_SP | BTL_FLAG_APPLY_STATUS |
        BTL_FLAG_UNK40 | BTL_FLAG_OPENING_ORDER | BTL_FLAG_ACTION_NAME_BANNERS | BTL_FLAG_SHOW_RESULT |
        BTL_FLAG_IDLE_PARTY_MOVEMENT_ENABLED | BTL_FLAG_REVIVAL_OFFER | BTL_FLAG_COMBO_ATTACKS);
}

#pragma push
// measured: opt_propagation off retains the battle-base load before each slot index, nd 20 -> 0.
#pragma opt_propagation off
/* Destroy callback of the battle: destroys the actions and units, scene, lights, sound bank, boss pak and packets,
 * frees the message handle and, when flag 0x8000 is set, the start-info units, then frees the Battle. */
// FUN_0027d020
u32 btlDestroy()
{
    u16 i;
    DatUnitGenusBase* genus;
    void* unkTask;

    btlActionDestroyAll();
    btlUnitReleaseAll();
    btlMainDestroyScene();
    btlMainTeardownNoop();
    btlEffectReleaseAllNodes();
    btlVoiceFreePlaybackBuffers();
    btlSupportTeardownNoop();
    btlCameraFreeCurveSpline();
    btlReleaseSoundBank();
    btlEffectDestroyNoop();
    btlBossReleasePak();
    btlPacketDestroyQueueHeads();
    itfMesMngDestroyHandle(gBtl->mesHandleIdx);
    datSetFlag(FLG_HIDE_DATE_HUD, false);

    unkTask = gBtl->resultHandle;
    if (unkTask != NULL)
    {
        brRootDestroyBattleResult(unkTask);
    }

    if (gBtl->flags & BTL_FLAG_UNK8000)
    {
        for (i = 0; i < UNIT_GENUS_MAX; i++)
        {
            Battle* battle = gBtl;
            DatUnitPc** partyUnit = &battle->startInfo.partyUnits[i];
            genus = &(*partyUnit)->base;
            if (genus != NULL)
            {
                datUnitDestroyGenus(genus);
            }
        }

        for (i = 0; i < 3U; i++)
        {
            Battle* battle = gBtl;
            DatUnitGenusBase** extraGenus = &battle->startInfo.extraUnits[i].genus;
            genus = *extraGenus;
            if (genus != NULL)
            {
                datUnitDestroyGenus(genus);
            }
        }
        datUnitDestroyGenus(&gBtl->startInfo.enmUnits->base);
    }

    if (kwlnTaskGetTaskByName("battle") != NULL)
    {
        kwlnTaskDestroyWithHierarchy(gBtl->btlTask);
    }

    RwFree(gBtl);
    gBtl = NULL;

    return false;
}
#pragma opt_propagation reset
#pragma pop

/* Create the battle, draw and panel tasks, mark the battle active and return its root task. Shallow-copy non-NULL
 * startInfo for INIT, retaining its unit pointers. With NULL, select MC if FLG_BATTLE_MC is set, otherwise TEST. */
// FUN_0027d1d0
KwlnTask* btlStart(BtlStartInfo* startInfo)
{
    KwlnTask* btlTask;

    btlCreate();

    gBtl->btlTask = kwlnTaskCreate(NULL,
                                   "battle",
                                   KWLN_PRIO_GAME_ROOT_BASE,
                                   btlUpdateTask,
                                   btlDestroyTask,
                                   NULL);

    kwlnTaskCreate(gBtl->btlTask,
                   "battle_draw_3d",
                   KWLN_PRIO_BATTLE_DRAW_3D,
                   btlUpdateDraw3DTask,
                   NULL,
                   NULL);
    kwlnTaskCreate(gBtl->btlTask,
                   "battle_draw_3d_front",
                   KWLN_PRIO_BATTLE_DRAW_3D_FRONT,
                   btlUpdateDraw3DFrontTask,
                   NULL,
                   NULL);
    kwlnTaskCreate(gBtl->btlTask,
                   "battle_draw_2d",
                   KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                   btlUpdateDraw2DTask,
                   NULL,
                   NULL);

    gBtl->btlPanelTask = bpRootCreateTasks(gBtl->btlTask);
    bpRootRequestRushSecondaryHide();

    btlTask = gBtl->btlTask;

    if (startInfo != NULL)
    {
        gBtl->hasNoStartInfo = false;

        memcpy(&gBtl->startInfo, startInfo, sizeof(BtlStartInfo));

        gBtl->fldMajorId = gBtl->startInfo.fldMajorId;
        gBtl->fldMinorId = gBtl->startInfo.fldMinorId;

        btlMainSetState(BTL_STATE_INIT);
    }
    else
    {
        gBtl->hasNoStartInfo = true;

        if (!datGetFlag(FLG_BATTLE_MC))
        {
            btlMainSetState(BTL_STATE_TEST);
        }
        else
        {
            btlMainSetState(BTL_STATE_MC);
        }
    }

    gBtl->flags |= BTL_FLAG_ACTIVE;

    return btlTask;
}

/* Removing this loses btlScrCmd_CHK_HERO_DIED_TARTAROS (MATCH nd0 -> MISMATCH nd7) - measured W161. */
// FUN_0027D380
u32 btlCheckBattleEnd(void)
{
    BtlAction* action;
    BtlUnit* unit;
    u8 genus;
    s32 alivePc;
    s32 aliveEc;
    s32 deadCount;
    s32 heroAlive;

    gBtl->endMode = 0;
    alivePc = 0;
    aliveEc = 0;
    deadCount = 0;
    heroAlive = 1;

    if (btlTimeLimitGetSeconds() == 0)
    {
        gBtl->endMode = 2;
        return true;
    }

    for (action = gBtl->actionList.tail; action != NULL; action = action->prev)
    {
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && (action->flags & BTLACTION_FLAG_ESCAPED) == 0)
        {
            unit = action->unit;
            if (datCalcIsDead(unit->datUnit, 0) != 0)
            {
                if (unit->genus == UNIT_GENUS_PC && unit->datUnit->id == PC_HERO)
                {
                    heroAlive = 0;
                }
                deadCount++;
            }
            else
            {
                genus = unit->genus;
                switch (genus)
                {
                case UNIT_GENUS_PC:
                    alivePc++;
                    break;
                case UNIT_GENUS_EC:
                    aliveEc++;
                    break;
                }
            }
        }
    }
    if (heroAlive == 0 || (alivePc == 0 && deadCount != 0))
    {
        gBtl->endMode = 2;
        return true;
    }

    if (alivePc == 0)
    {
        gBtl->endMode = 3;
        return true;
    }

    if (btlBossCheckDefeat() != 0)
    {
        gBtl->endMode = 1;
        return true;
    }

    if (aliveEc == 0)
    {
        gBtl->endMode = 1;
        return true;
    }

    return false;
}
// FUN_0027D560
u32 btlCanReviveOnDefeat(void)
{
    if ((gBtl->flags & BTL_FLAG_REVIVAL_OFFER) == 0)
    {
        return false;
    }
    if (btlTimeLimitGetSeconds() == 0)
    {
        return false;
    }
    return datCalcUnitHasItem(gBtl->actionList.head->unit->datUnit, 0xfc8);
}

/* Script command CALL_BATTLE: reads the encounter id, builds the start info (party and enemy units from the encounter
 * table), creates the battle fade task and changes the sequence to battle. */
// FUN_0027d5e0
u32 btlScrCmd_CALL_BATTLE()
{
    BtlEncountTable* encount;
    BtlStartInfo startInfo;
    u16 i;
    u16 currPcId;
    u16 encountId;

    btlFadeCreateTask(1);

    encountId = scrGetIntPara(0);
    encount = &gEncountTbl[encountId];

    memset(&startInfo, 0, sizeof(BtlStartInfo));

    startInfo.partyUnits[0] = datUnitCreatePc(PC_HERO);
    /* Hazard: this scans all four stored party ids (g_data.h partyIds[4]) but partyUnits holds the hero plus three companions: a nonzero
     * id in slot 3 is written to partyUnits[4], one past the array (it aliases enmUnits, assigned below). Retail only ever fills slots 0..2. */
    for (i = 0; i < 4; i++)
    {
        currPcId = datGetPartyId(i);
        if (currPcId != PC_NONE)
        {
            startInfo.partyUnits[i + 1] = datUnitCreatePc(currPcId);
        }
    }

    startInfo.enmUnits = datUnitCreateEc(encountId);
    
    if (encount->fldMajorId == 0 && encount->fldMinorId == 0)
    {
        startInfo.fldMajorId = FLD_MAJOR_THEBEL + FLD_MAJOR_BATTLE_FIELD_BASE;
        startInfo.fldMinorId = 1;
    }
    else
    {
        startInfo.fldMajorId = encount->fldMajorId;
        startInfo.fldMinorId = encount->fldMinorId;
    }

    adminiChangeSeq(ADMINI_SEQ_BATTLE, &startInfo, sizeof(BtlStartInfo), false);

    return true;
}

/* Script command CHK_HERO_DIED_TARTAROS: checks whether the hero is dead and, if so, sets the flag, stops the time
 * limit and starts the Tartarus game-over script shutdown. */
// FUN_0027d730
u32 btlScrCmd_CHK_HERO_DIED_TARTAROS()
{
    u32 scrSize;
    if ((s32)scrGetCmdTimer() > 10)
    {
        if (gBtl != NULL)
        {
            sTartarusHeroDeathHandled = false;
            return false;
        }

        if (!sTartarusHeroDeathHandled)
        {
            if (datCalcIsDead(datGetUnit(PC_HERO), 0))
            {
                datSetFlag(FLG_SUPPRESS_DATE_HUD, true);

                Y_TimeLimit_Stop();

                scrSize = gFldScrSize;
                scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, scrSize, FLDSCR_DIED_IN_TARTAROS);
                K_Misc_CreateScrShutdownTask(scrGetCurrent()->task);

                sTartarusHeroDeathHandled = true;
            }
            else
            {
                return true;
            }
        }
    }

    return false;
}

#pragma optimization_level 2

// FUN_0027d810
u32 btlScrCmd_ENCOUNT_FADE()
{
    btlFadeCreateTask(1);

    return true;
}

// FUN_0027D840
u32 btlScriptHasCmdTimer(void)
{
    if ((s32)scrGetCmdTimer() > 0)
    {
        return btlFadeAllowsBattleTransition() != 0;
    }
    return false;
}

/* Removing this loses btlUpdateRemoveFlagsPacket (MATCH nd0 -> MISMATCH nd13) - measured W161. */
// FUN_0027d880
KwlnTask* btlGetTask()
{
    if (gBtl != NULL)
    {
        return gBtl->btlTask;
    }

    return NULL;
}
// FUN_0027d8b0
void btlSetOwnsStartInfoUnits()
{
    gBtl->flags |= BTL_FLAG_UNK8000;
}
/* Roll each party member's fatigue counter for the new day. */
// FUN_0027D8D0
void btlRollPartyFatigue(void)
{
    DatUnit* unit;
    s32 i;
    s32 bonus;
    s32 value;
    s64 result;
    u16 temp;
    u16 lower;
    u16 upper;
    u32 random;
    s32 index;
    BtlFatigueRange* range;

    for (i = 1; i < 0xb; i++)
    {
        {
            f32 levelFloat;
            f32 fatigue;

            levelFloat = (f32)(u32)datGetLevel((s16)i);
            fatigue = gFloat1p2 * levelFloat + 0.5f * levelFloat;
            temp = (u16)fatigue;
            value = temp;
        }
        random = datCalcRand(8) & 0xffff;
        random = (random + 1) & 0xffff;
        value = (value + random) & 0xffff;
        range = gBtlFatigueRanges;
        range += i;
        lower = range->lower;
        upper = range->upper;
        if (value < lower)
        {
            value = lower;
        }
        else if (upper < value)
        {
            value = upper;
        }

        if (datGetFlag(FLG_FATIGUE_DOUBLE) != 0)
        {
            f32 fatigue;

            fatigue = 2.0f;
            fatigue *= (f32)(u32)value;
            temp = (u16)fatigue;
            value = temp;
        }

        unit = datGetUnit((s16)i);
        bonus = 0;
        if (datCalcHasSkill(unit, SKILL_STAMINA_UP_1) != 0)
        {
            bonus += ((value & 0xffff) * 0x14) / 100;
        }
        if (datCalcHasSkill(unit, SKILL_STAMINA_UP_2) != 0)
        {
            bonus += ((value & 0xffff) * 0x32) / 100;
        }
        if (datCalcHasSkill(unit, SKILL_STAMINA_UP_3) != 0)
        {
            bonus += ((value & 0xffff) * 0x64) / 100;
        }

        result = (s64)(s16)((value + (bonus & 0xffff)) & 0xffff);
        datSetFatigueCounter((s16)i, result);
        datSetOldFatigueCounter((s16)i, result);
    }
}

// FUN_0027dbe0
u32 btlUpdateSetFlagsPacket(void* work)
{
    BtlBattleFlagPacket* packet;

    packet = (BtlBattleFlagPacket*)work;

    gBtl->flags |= packet->flags;

    return true;
}

// FUN_0027dc00
BtlPacket* btlCreateSetFlagsPacket(u32 flags)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLBATTLE_PACKET_SETFLAGS, sizeof(BtlBattleFlagPacket));

    packet->updateFunc = btlUpdateSetFlagsPacket;

    ((BtlBattleFlagPacket*)packet->workData)->flags = flags;

    return packet;
}

/* measured: btlUpdateRemoveFlagsPacket nd 13 -> 0 */
// FUN_0027dc50
#pragma optimization_level 1
u32 btlUpdateRemoveFlagsPacket(void* work)
{
    BtlBattleFlagPacket* packet;
    Battle* btl;

    btl = gBtl;
    packet = (BtlBattleFlagPacket*)work;

    btl->flags &= ~packet->flags;

    return true;
}

#pragma optimization_level 2
#pragma optimization_level 2

// FUN_0027dc80
BtlPacket* btlCreateRemoveFlagsPacket(u32 flags)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLBATTLE_PACKET_REMOVEFLAGS, sizeof(BtlBattleFlagPacket));

    packet->updateFunc = btlUpdateRemoveFlagsPacket;

    ((BtlBattleFlagPacket*)packet->workData)->flags = flags;

    return packet;
}
/* Load one battle resource descriptor's file (the Answer path in scenario mode 1) and copy its blobs into the resource
 * pool. */
// FUN_0027DCD0
u32 btlLoadResourceDesc(const BtlResDesc* descriptor, u32 synchronous)
{
    u8* source;
    u32 i;
    u32 size;
    void** output;

    if (gBtlResCdvd == NULL)
    {
        if (datGetScenarioMode() != 0)
        {
            gBtlResCdvd = H_Cdvd_Request(descriptor->path[1], HCDVD_FILENORMAL);
        }
        else
        {
            gBtlResCdvd = H_Cdvd_Request(descriptor->path[0], HCDVD_FILENORMAL);
        }
    }
    if (synchronous != 0)
    {
        H_Cdvd_ReadSync(gBtlResCdvd);
    }
    else if (H_Cdvd_IsFileLoaded(gBtlResCdvd) == 0)
    {
        return false;
    }
    source = (u8*)gBtlResCdvd->request.fileMemory;
    for (i = 0; (output = ((const BtlResSlot*)descriptor)[i + 1].output) != NULL; i++)
    {
        size = *(u32*)source;
        *output = gBtlResPool + gBtlResPoolUsed;
        gBtlResPoolUsed += ((size >> 4) + ((size & 0xf) != 0)) * 0x10;
        memcpy(*output, source + 4, size);
        source += (((size + 4) >> 4) + (((size + 4) & 0xf) != 0)) * 0x10;
    }
    H_Cdvd_Destroy(gBtlResCdvd);
    gBtlResCdvd = NULL;
    return true;
}

/* Load the battle resource descriptor files (all at once, or one per call). */
// FUN_0027DE40
u32 btlLoadResourceDescs(u32 all)
{
    s32 temp_3;
    u32 i;

    if (all != 0)
    {
        i = 0;
        while (i < 8)
        {
            btlLoadResourceDesc(&gBtlResDescs[i], 1);
            i++;
        }
        return true;
    }

    if (btlLoadResourceDesc(&gBtlResDescs[gBtlResLoadIndex], 0) != 0)
    {
        temp_3 = gBtlResLoadIndex + 1;
        gBtlResLoadIndex = temp_3;
        if (temp_3 == 8)
        {
            return true;
        }
    }

    return false;
}


/* In The Answer, build the player's actor record from Aigis's party record. */
// FUN_0027DF20
void btlInitAnswerPlayerRecord(void)
{
    u32 i;

    if (datGetScenarioMode() != 0)
    {
        memcpy(&gBtlPlayerActorRecords[7].geometry, &gBtlPartyActorRecords[3].geometry, 10);
        memcpy(&gBtlPlayerActorRecords[7].geometry9, &gBtlPartyActorRecords[3].geometry9, 10);
        gBtlPlayerActorRecords[7].scale = gBtlPartyActorRecords[3].scale;
        gBtlPlayerActorRecords[7].unused0016 = gBtlPartyActorRecords[3].unk_16;
        memcpy(&gBtlPlayerActorRecords[7].anim[0], &gBtlPartyActorRecords[3].anim[0], 4);
        memcpy(&gBtlPlayerActorRecords[7].anim[1], &gBtlPartyActorRecords[3].anim[1], 4);
        memcpy(&gBtlPlayerActorRecords[7].anim[2], &gBtlPartyActorRecords[3].anim[2], 4);
        for (i = 0; i < 23; i++)
        {
            memcpy(&gBtlPlayerActorRecords[7].table[i], &gBtlPartyActorRecords[3].table[i], 10);
            memcpy(&gMdlWeaponCueRows[7][i], &gMdlVoiceCueRows[10][i], sizeof(MdlCueRow));
        }

        memcpy(&gBtlPartyActorRecords[9], &gBtlPartyActorRecords[0], sizeof(BtlPartyActorRecord));
        memcpy(gBtlPartyAttackTimings[7], gBtlWeaponAttackTimings[5], sizeof(*gBtlPartyAttackTimings));
        btlCameraRestoreShinjiroMetisAttackDownScript();

        for (i = 0; i < 0x17; i++)
        {
            memcpy(&gMdlVoiceCueRows[7][i], &gMdlWeaponCueRows[5][i], sizeof(MdlCueRow));
        }
        memcpy(&gMdlWeaponCueRows[7][20], &gMdlWeaponCueRows[7][22], sizeof(MdlCueRow));
        for (i = 0; i < 0x12; i++)
        {
            memcpy(&gMdlVoiceCueRows[i][20], &gMdlVoiceCueRows[i][22], sizeof(MdlCueRow));
        }
    }

    datPersonaNoOp();
}

// FUN_0027E180
void btlBootInit(void)
{
    gBtlResPoolUsed = 0;
    gBtlResCdvd = NULL;
    gBtlResLoadIndex = 0;
    btlLoadResourceDescs(1);
    btlInitAnswerPlayerRecord();
    btlEffectLoadShadowFormations();
    btlVoiceLoadAfs();
}

// FUN_0027E1D0
void* btlUpdateTableReloadTask(KwlnTask* task)
{
    s32 allLoaded;

    if ((btlLoadResourceDesc(&gBtlResDescs[gBtlResLoadIndex], 0) != 0) && (++gBtlResLoadIndex == 8))
    {
        allLoaded = 1;
    }
    else
    {
        allLoaded = 0;
    }

    if (allLoaded != 0)
    {
        btlInitAnswerPlayerRecord();
        return KWLNTASK_STOP;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_0027E270
KwlnTask* btlCreateTableReloadTask(KwlnTask* parent)
{
    gBtlResPoolUsed = 0;
    gBtlResCdvd = NULL;
    gBtlResLoadIndex = 0;
    return kwlnTaskCreate(parent, "btlTableReload", KWLN_PRIO_GAME_ROOT_BASE, btlUpdateTableReloadTask, NULL, NULL);
}

// FUN_0027E2C0
KwlnTask* btlCreateAnswerTableReloadTask(KwlnTask* parent)
{
    gBtlResPoolUsed = 0;
    gBtlResCdvd = NULL;
    gBtlResLoadIndex = 0;
    return kwlnTaskCreate(parent, "btlTableReload", KWLN_PRIO_GAME_ROOT_BASE, btlUpdateTableReloadTask, NULL, NULL);
}


#include "rw/rwcore.h"
#include "Main/datAuxData.h"
#include "h_pad.h"
#include "include_asm.h"
#include "Yajima/y_misc.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/k_support.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldObject.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "temporary.h"
#include "Graphics/Model/mdlEffect.h"
#include "Graphics/Model/mdlManager.h"
#include "Yajima/y_misc_internal.h"
#include "Yajima/y_misc_callees.h"
#include "nmQuat.h"
#include "Scene/mt_scene.h"
#include "Script/scrScriptProcess.h"
#include "h_fade.h"
#include "Kosaka/Field/k_field.h"
#include "rw/rprandom.h"
#include "Script/scrTraceCode.h"
#include "Main/g_data.h"
#include "Main/datSkill.h"
#include "uttmx.h"
#include "h_dbprt.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_battle.h"
#include "Main/Game/game_support.h"
#include "h_cdvd.h"
#include "Yajima/y_lmap.h"
#include "h_sfd_async.h"

#include "Kosaka/k_vpad.h"
#include "h_cutin.h"
#include "Yajima/y_timeLimit.h"
#include "Yajima/y_stparts.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/gc_model.h"
#include "h_permixefc.h"
#include "Main/Battle/Panel/sfl_data.h"
#include "Main/admini.h"
#include "GameIds/skillIds.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "Scene/resrcManager.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "g_flags.h"
typedef struct YajimaPackedRow {
    u8 pad[0x8c0];
    YajimaVec2 value;
} __attribute__((packed)) YajimaPackedRow;
typedef struct YajimaPackedEntry {
    u8 pad[0x8d8];
    s8 counter;
    u8 pad_8d9[0xe];
    s8 delay;
} __attribute__((packed)) YajimaPackedEntry;
typedef struct YPositionWork {
    u8 pad_000[4];
    u32 resource;
    u8 pad_008[0xe6];
    s16 counter0;
    u8 pad_0f0[4];
    s16 counter1;
} YPositionWork;
s8 gSmapDrawReady; /* 007ce6dc */
extern f32 sinf(f32 value);

/* FUSION_EXACT_PROTOS */
KwlnTask *Y_Misc_CreateLmapProcTask(s8 location, s8, s8, s8, s8);
void *Y_Misc_UpdateLmapModelProcTask(KwlnTask *task);
void Y_Misc_DestroyLmapModelProcTask(KwlnTask *task);
void *Y_Misc_UpdateLmapModelMoveTask(KwlnTask *task);
void Y_Misc_DestroyLmapModelMoveTask(KwlnTask *task);
KwlnTask *Y_Misc_CreateLmapModelMoveTask(KwlnTask *parent, s8 target);
void* Y_Misc_UpdateTmxDispProcTask(KwlnTask* task);
void Y_Misc_DestroyTmxDispProcTask(KwlnTask *task);
void Y_Misc_DestroySmapDrawProcTask(KwlnTask *task);
f32 Y_Misc_GetSmapPartyCellOffsetX(f32 cellSize, s8 slot);
f32 Y_Misc_GetSmapPartyCellOffsetZ(f32 size, s8 slot);
f32 Y_Misc_GetSmapPosCellOffsetX(f32 size, const RwV3d *position);
f32 Y_Misc_GetSmapPosCellOffsetZ(f32 size, const RwV3d *position);
f32 Y_Misc_GetSmapEnemyCellOffsetX(f32 cellSize, s8 enemySlot);
f32 Y_Misc_GetSmapEnemyCellOffsetZ(f32 cellSize, s8 slot);
f32 Y_Misc_GetSmapPosCellOffsetXExact(f32 size, const RwV3d *position);
f32 Y_Misc_GetSmapPosCellOffsetZExact(f32 size, const RwV3d *position);
void Y_Misc_LoadSmapFloorTextures(KwlnTask *task, s32 id, s32 minorId);
void Y_Misc_CreateSmapFloorCursor(KwlnTask *task);
void Y_Misc_DrawSmapPartySparkles(KwlnTask *task);
void Y_Misc_CreateSmapCursor(KwlnTask *task);

/* FUSION_GLOBALS */
/* Retail pulse rates, float words 0x3da0d97c and 0x3e20d97c. */
static const f32 sPartyPulseScaleRate = 0.07853981852531433f;
static const f32 sPartyPulseShadeRate = 0.15707963705062866f;
YScrCmdState *gYScrCmdState;
u32 gSmapTask;
s8 gYLmapQuitRequest;
/* The lmap model the minimap is showing: indexes gLmapModelsB, set from the model index of the lmap work. */
static s8 sLmapModelIdx;
KwlnTask *gLmapMoveTask;
// Provisional name: none of the three flags was ever observed: the follower pickup route does not exist among the traces; the sibling flags gYFollower2HasCollected / gYFollower3HasCollected share the doubt
extern s8 gYFollower1HasCollected;
// Provisional name: none of the three flags was observed set: the follower pickup route does not exist among the traces; an earlier proposal read them as once-per-event report latches (gYFollowerReported)
extern s8 gYFollower2HasCollected;
// Provisional name: none of the three flags was observed set: the follower pickup route does not exist among the traces; an earlier proposal read them as once-per-event report latches (gYFollowerReported)
extern s8 gYFollower3HasCollected;
MaestroBlobNode* gSmapMiniMapSprites;
extern u32 K_Support_FieldHasMinimap(void);
extern void* Y_Misc_UpdateSmapDrawProcTask(KwlnTask* task);
extern RwTexture *gSmapTexture[9];

// Provisional name: the single-file formation (mode 1) was not selected: the bytes read 0x030201 (ids 1,2,3 in slot order) from floor entry in the default formation and 0 at floor exit, so the filler did run; that the ids are a single-file queue order is still read from the leader tests (==1 / ==2) only
extern s8 gYFollowerQueue[3];
KwlnTask* gYTimerTask;
extern Model* gLmapModelsA[];
extern Model* gLmapModelsB[];
/* Path buffers of the floor map sections: the texture file Y_Misc_RequestSmapFloorFiles requests (0x0095bee0) and the texture name
   Y_Misc_LoadSmapFloorTextures reads (0x0095bfe0). */
extern char sSmapFloorFilePath[0x100];
extern char sSmapFloorTexturePath[0x100];
/* Prototypes for the callees of the script bindings and the combine-effect player. */
KwlnTask **Y_Misc_GetLmapProcTaskSlot(void);
HCdvd *Y_Misc_GetLmapProcDataRequest(KwlnTask *task);
RwV3d FUN_004311f0(u32 x, u32 y);
void Y_StParts_RequestReportEndGather();
s8 Y_Misc_RequestSmapFloorFiles(KwlnTask *task, s32 major, s32 minor);
void Y_Misc_DrawSmapFloorPartyArrows(KwlnTask *task);
void Y_Misc_DrawSmapFloorEnemyArrows(KwlnTask *task);
void Y_Misc_CreateSmapFloorTileSprites(KwlnTask *task);
void Y_Misc_CreateSmapCellTileSprites(KwlnTask *task);
void Y_Misc_DrawSmapPartySymbol(KwlnTask *task, s8 slot, s16 column, s16 row, s32 x, s32 y);
void Y_Misc_DrawSmapEnemySymbols(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
void Y_Misc_DrawSmapMarkers(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
void Y_Misc_DrawSmapObjects(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
void Y_Misc_DrawSmapTeleportMarker(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
s32 FUN_00530da0(f32 value);
/* FUSION_PROTOS */
#include "sce/eeregs.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "h_snd.h"
#include "Main/Social/sfl_result.h"

/* FldEvent_HasLineOfSight, K_FldFrame_AddMovePoint and K_FldFrame_AddTurnPoint take a `const RwV3d*` (k_event.h, k_fldFrame.h); every call here passes the address of
 * the position (a by-value view of the position, which this unit once carried, compiles to the same bytes: no block-scope
 * declarations are needed). */



/* declarations hoisted from between function bodies */
extern f32 sqrtf(f32 value);

extern u8 FUN_0016c470(s16 id);

extern void K_FldDungeon_GetCellMarkerPos(void *dst, u16 x, u16 y);









extern u8 FUN_0016c470(s16 id);

void Y_StParts_RequestReportEndGather();
void Y_StParts_RequestReportEndGather();






























































// FUN_004241d0
u32 Y_Misc_GetT0Count()
{
    return DGET_T0_COUNT();
}


// FUN_004241E0
void Y_Misc_SeqCallMap(s32 isRestored, void* seqData)
{
    s8* args;

    // HARVESTED 3D-42FF
    args = (s8*)seqData;
    *Y_Misc_GetLmapProcTaskSlot() = Y_Misc_CreateLmapProcTask(args[0], args[1], args[2], args[3], args[4]);
}

// FUN_00424230
s32 Y_Misc_SeqExitMap(void)
{
    if (*Y_Misc_GetLmapProcTaskSlot() != 0) {
        if (Y_Misc_IsLmapProcDone(*Y_Misc_GetLmapProcTaskSlot()) == 1) {
            kwlnTaskDestroyWithHierarchy(*Y_Misc_GetLmapProcTaskSlot());
            *Y_Misc_GetLmapProcTaskSlot() = 0;
            return 0;
        }
    }
    return -1;
}

// FUN_004242B0
s32 Y_Misc_SeqCheckMap(void)
{
    if (kwlnTaskExists(*Y_Misc_GetLmapProcTaskSlot()) == 1) {
        return 0;
    }
    *Y_Misc_GetLmapProcTaskSlot() = 0;
    return 1;
}

// FUN_00424310
u32 Y_Misc_ScrCmd_CALL_LMAP(void)
{
    u8 seqData[8];

    seqData[0] = scrGetIntPara(0);
    H_Snd_StopChannelNow(4, 0);
    adminiChangeSeq(ADMINI_SEQ_MAP, seqData, 5, 0);
    return 1;
}

// FUN_00424370
u32 Y_Misc_ScrCmd_LMAP_START_MODEL_MOVE(void)
{
    gYScrCmdState->moveTarget = scrGetIntPara(0);
    *Y_Misc_GetLmapMoveTaskSlot() = Y_Misc_CreateLmapModelMoveTask(0, gYScrCmdState->moveTarget);
    return 1;
}

// FUN_004243D0
u32 Y_Misc_ScrCmd_LMAP_SET_AVAILABLE_PLACES(void)
{
    gYScrCmdState->param[0] = scrGetIntPara(0);
    gYScrCmdState->param[1] = scrGetIntPara(1);
    gYScrCmdState->param[2] = scrGetIntPara(2);
    gYScrCmdState->param[3] = scrGetIntPara(3);
    gYScrCmdState->param[4] = scrGetIntPara(4);
    gYScrCmdState->param[5] = scrGetIntPara(5);
    gYLmapQuitRequest = 0;
    return 1;
}

// FUN_00424470
u32 Y_Misc_ScrCmd_LMAP_REQUEST_QUIT(void)
{
    gYLmapQuitRequest = 1;
    return 1;
}

// FUN_00424480
u32 Y_Misc_ScrCmd_LMAP_WAIT_MODEL_MOVE(void)
{
    return gYScrCmdState->moveDone == 1;
}

// Provisional name: No shipped script was found calling cmd 206 (never ran)
// FUN_004244A0
u32 Y_Misc_ScrCmd_LMAP_QUEUE_PLACE_CHOICE(void)
{
    gYScrCmdState->queuedPlaceId = scrGetIntPara(0);
    gYScrCmdState->flag_09 = 1;
    return 1;
}

// FUN_004244E0
u32 Y_Misc_ScrCmd_COUNT_MEMBER_COLLECTED_ITEMS(void)
{
    s32 i;
    s32 pcId;
    s32 count;

    pcId = scrGetIntPara(0);
    if (0 < pcId && pcId < 0xc) {
        count = datCountEquipments(pcId + 0x100);
        for (i = 0; i < 0x14; i++) {
            if (0 < datGetEquipPairValue(pcId, i)) {
                count++;
            }
        }
        scrSetIntReturnVal(count);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

/* Script command 335: id of the index-th thing the party member has collected (its equipment records first, then
 * the item rows). */
// FUN_004245C0
u32 Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_ID(void)
{
    s32 memberId;
    s32 index;
    s32 count;
    s32 i;
    u32 result;

    result = -1;
    memberId = scrGetIntPara(0);
    index = scrGetIntPara(1);
    if (0 < memberId && memberId < 0xc) {
        count = datCountEquipments(memberId + 0x100);
        if (index < count && 0 < count) {
            scrSetIntReturnVal(datGetEquipmentId(memberId + 0x100, index));
            return 1;
        } else {
            for (i = 0; i < 0x14; i++) {
                if (0 < datGetEquipPairValue(memberId, i)) {
                    if (index == count) {
                        result = datGetEquipPairId(memberId, i);
                    }
                    count++;
                }
            }
            scrSetIntReturnVal(result);
        }
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

/* Script command 336. */
/* For a nonnegative index, report 1 per equipment entry, then the quantity of each nonempty item stack. Report -1
 * past the end or 0 for an invalid member. Return 1 to the VM. */
// FUN_00424730
u32 Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_COUNT(void)
{
  s32 result = -1;
  s32 memberId = scrGetIntPara(0);
  s32 index = scrGetIntPara(1);
  s32 count;
  s32 i;

  if ((memberId > 0) && (memberId < 12)) {
    count = datCountEquipments((s16)(memberId + 0x100));
    if ((index < count) && (count > 0)) {
      scrSetIntReturnVal(1);
      return 1;
    } else {
      for (i = 0; i < 20; i++) {
        if (datGetEquipPairValue((s16)memberId, (s16)i) > 0) {
          if (index == count) {
            result = datGetEquipPairValue((s16)memberId, (s16)i);
          }
          count++;
        }
      }
      scrSetIntReturnVal(result);
    }
  } else {
    scrSetIntReturnVal(0);
  }
  return 1;
}

/* Keep the lookup index and the fallback loop index in separate lifetimes (nd 10 -> 0). */
#pragma push
#pragma opt_lifetimes on
/* Script command 338: rank (extra effect) value of the index-th collected equipment piece, 0 for item rows.
 * Equipment records: datGetEquipmentRank(pcId + 0x100, index) as u8; item rows: 0. */
// FUN_00424880
u32 Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_RANK(void)
{
    s32 result = 0;
    s32 memberId = scrGetIntPara(0);
    s32 index = scrGetIntPara(1);
    s32 count;
    s32 slot;

    if (memberId > 0 && memberId < 12) {
        count = datCountEquipments((s16)(memberId + 0x100));
        if (index < count && count > 0) {
            result = datGetEquipmentRank((s16)(memberId + 0x100), index);
            scrSetIntReturnVal((u8)result);
            return 1;
        }
        for (slot = 0; slot < 20; slot++) {
            if (datGetEquipPairValue((s16)memberId, (s16)slot) > 0) {
                result = 0;
            }
        }
        scrSetIntReturnVal(result);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}
#pragma pop

/* Script command 337: clear everything the party member has collected and reset its follower 'carries something'
 * flag. */
// FUN_004249B0
u32 Y_Misc_ScrCmd_CLEAR_MEMBER_COLLECTED_ITEMS(void)
{
    s32 pcId;
    s32 i;
    s8 cleared;
    u32 active;

    cleared = 0;
    pcId = scrGetIntPara(0);
    if (0 < pcId && pcId < 0xc) {
        for (i = 0; i < 0x14; i++) {
            datSetEquipPairId(pcId, i, 0);
            datSetEquipPairValue(pcId, i, 0);
            datSetEquipmentId((s16)(pcId + 0x100), i, 0);
        }
        active = (0 != gFldUnitsPc[1].genusBase);
        if (active) {
            active = (0 != gFldUnitsPc[1].resrc);
        }
        if (active && gFldUnitsPc[1].charId == pcId) {
            gYFollower1HasCollected = 0;
            cleared = 1;
        }
        active = (0 != gFldUnitsPc[2].genusBase);
        if (active) {
            active = (0 != gFldUnitsPc[2].resrc);
        }
        if (active && gFldUnitsPc[2].charId == pcId) {
            gYFollower2HasCollected = 0;
            cleared = 1;
        }
        active = (0 != gFldUnitsPc[3].genusBase);
        if (active) {
            active = (0 != gFldUnitsPc[3].resrc);
        }
        if (active && gFldUnitsPc[3].charId == pcId) {
            gYFollower3HasCollected = 0;
            cleared = 1;
        }
    }
    if (cleared == 0) {
        gYFollower1HasCollected = 0;
        gYFollower2HasCollected = 0;
        gYFollower3HasCollected = 0;
    }
    return 1;
}

/* measured: Y_Misc_ScrCmd_PARTY_TALK_ASK_HEAL opt_loop_invariants on 155 -> 90 diff instructions; the row test through Y_UnitRow_IsActive on the array element (unfolded compare)
 * with the row pointer assigned right before the distance call, and the block-scoped `point = K_FldFrame_CtlGetPos(...)` (call temporary, then copy) take it
 * from 33 edit instructions to 0. */
#pragma push
#pragma opt_loop_invariants on
/* Script command 394: the party talk menu's request to the party members (asks each member nearby whether it can
 * heal, returns the reply code the script picks a message from). */
// FUN_00424B60
s32 Y_Misc_ScrCmd_PARTY_TALK_ASK_HEAL(void)
{
    s16 reply;
    s16 speaker;
    s8 near[4];
    s32 k;
    s32 m;
    s32 i;
    s16 charId;
    s16 result;
    s8 found;
    s32 count;
    s32 j;
    FldUnit *row;

    result = 2;
    found = 0;
    count = 0;
    datSetAuxData(0, 0);
    charId = scrGetIntPara(0);
    for (i = 0; i < 4; i++) {
        near[i] = 0;
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && charId == gFldUnitsPc[i].charId) {
            speaker = i;
        }
    }
    for (j = 0; j < 4; j++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[j]) == 1) {
            row = &gFldUnitsPc[j];
            if (K_FldEvent_AreUnitsWithinDist(&gFldUnitsPc[speaker], row, 500.0f) == 1) {
                reply = Y_Misc_ChooseFollowerHealSkill((s8)speaker, (s8)j, 0);
                if (reply != 2) {
                    result = reply;
                }
                if (reply == 0 || reply == 1) {
                    found = 1;
                    near[j] = 1;
                } else if (reply == 5) {
                    for (k = 0; k < 4; k++) {
                        if (Y_UnitRow_IsActive(&gFldUnitsPc[k]) == 1) {
                            row = &gFldUnitsPc[k];
                            if (K_FldEvent_AreUnitsWithinDist(&gFldUnitsPc[speaker], row, 500.0f) == 1) {
                                near[k] = 1;
                                found = 1;
                            }
                        }
                    }
                }
            }
        }
    }
    for (m = 0; m < 4; m++) {
        if (near[m] == 1) {
            count++;
            {
                RwV3d point = K_FldFrame_CtlGetPos(gFldUnitsPc[m].resrc->collisCtlTask);

                K_FldFrame_QueueEplSound(K_Field_Get()->effectSoundTask, FLDBATTLEEFFECT_F_KAIFKU, &point, 3, 1);
            }
            datSetAuxData(0, count);
        }
    }
    if (found == 1 && result == 4) {
        result = 0;
    }
    if (result == 5) {
        result = 1;
    }
    scrSetIntReturnVal(result);
    return 1;
}
#pragma pop

// Provisional name: the kinds 0/1/2 and the word Box rest on FldUnit.heldItemId (0xfb5) and bit 0 of FldUnit.heldItemAmount of the script's unit, whose meaning for an opened object is unnamed
// FUN_00424F10
u32 Y_Misc_ScrCmd_GET_OPENED_BOX_KIND(void)
{
    FldUnit *userData;
    s16 kind;

    userData = scrGetUserData();
    if (userData->heldItemId == 0xfb5) {
        kind = 0;
    } else if ((userData->heldItemAmount & 1) != 0) {
        kind = 1;
    } else {
        kind = 2;
    }
    scrSetIntReturnVal(kind);
    return 1;
}

// FUN_00424F80
void Y_Misc_ScrCmd_CLEAR_FOLLOWER_MOVE_POINTS(void)
{
    FldUnit *row;
    u32 active;
    s32 slot;

    for (slot = 1; slot < 4; slot++) {
        active = 0;
        row = &gFldUnitsPc[slot];
        if (row->genusBase != NULL && row->resrc != NULL) {
            active = 1;
        }
        active = active > 0;
        if (active == 1) {
            K_FldFrame_ClearMovePoints(((YUnitWork *)row->thinkTask->workData)->body->moverTask);
        }
    }
}

// FUN_00425020
u32 Y_Misc_ScrCmd_START_STRATUM_PARTS(void)
{
    if (gSmapTask != 0) {
        gSmapTask = 0;
    }
    gSmapTask = (u32)Y_StParts_CreateStratumPartsProcTask(0, 1, 0);
    return 1;
}

// FUN_00425070
u32 Y_Misc_ScrCmd_WAIT_STRATUM_PARTS(void)
{
    if (gSmapTask != 0) {
        return 0;
    }
    Y_StParts_FreeStratumCfg();
    return 1;
}

// FUN_004250B0
u32 Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT_COUNT(void)
{
    gYStratumCfg->slotCount = scrGetIntPara(0);
    return 1;
}

// FUN_004250E0
u32 Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT(void)
{
    s8 slotIndex;
    s8 slotFlag;
    u16 slotValue;

    slotIndex = scrGetIntPara(0);
    slotFlag = scrGetIntPara(1);
    slotValue = scrGetIntPara(2);
    slotIndex--;
    gYStratumCfg->slot[slotIndex].value = slotValue;
    gYStratumCfg->slot[slotIndex].frame = 0;
    gYStratumCfg->slot[slotIndex].unused0004 = 0;
    gYStratumCfg->slotFlag[slotIndex] = slotFlag;
    return 1;
}

// FUN_00425190
u32 Y_Misc_ScrCmd_STRATUM_CFG_ADD_ENTRY(void)
{
    if (scrGetIntPara(0) != 0) {
        gYStratumCfg->entry[gYStratumCfg->entryCount].block = scrGetIntPara(0);
        gYStratumCfg->entry[gYStratumCfg->entryCount].floor = scrGetIntPara(1);
        gYStratumCfg->entryCount++;
    }
    return 1;
}

// FUN_00425220
u32 Y_Misc_ScrCmd_STRATUM_CFG_SET_SELECTION(void)
{
    gYStratumCfg->selectedBlock = scrGetIntPara(0);
    gYStratumCfg->selectedFloor = scrGetIntPara(1);
    return 1;
}

// Provisional name: runev2 (fol1-orders / fol1-blocks + the gYStratumCfg trace of probe-tp1): each Terminal Point opening calls NEW_BLOCK_FLAG then PREVIOUS_BLOCK once (both return 1) and the word at +0xac goes 0x00000101 (flip 926) -> 0x00010601 (930), i.e. +0xae = 1 and +0xaf = 0: the commands store those bytes; that +0xae is the tab the transition starts from is not witnessed: it equalled the opened block (+0xa4 = 1) and is read only in the screenMode 0 branch (y_stparts.c:915-920) which this route (screenMode 1) never reaches
// FUN_00425270
u32 Y_Misc_ScrCmd_STRATUM_CFG_SET_PREVIOUS_BLOCK(void)
{
    gYStratumCfg->previousBlock = scrGetIntPara(0);
    return 1;
}

// Provisional name: runev2 (fol1-orders / fol1-blocks + the gYStratumCfg trace of probe-tp1): called once per Terminal Point opening (returns 1) and +0xaf = 0 in every opening; '== 1 starts the unlock sequence' is not witnessed: forcing the byte to 1 changes none of 32 shots, because only the screenMode 0 screen reads it (y_stparts.c:915)
// FUN_004252A0
u32 Y_Misc_ScrCmd_STRATUM_CFG_SET_NEW_BLOCK_FLAG(void)
{
    gYStratumCfg->newBlockFlag = scrGetIntPara(0);
    return 1;
}

// FUN_004252D0
u32 Y_Misc_ScrCmd_START_STRATUM_PARTS_MODE0(void)
{
    if (gSmapTask != 0) {
        gSmapTask = 0;
    }
    gSmapTask = (u32)Y_StParts_CreateStratumPartsProcTask(0, 0, 0);
    return 1;
}

// FUN_00425320
u32 Y_Misc_ScrCmd_WAIT_STRATUM_PARTS_MODE0(void)
{
    if (gSmapTask != 0) {
        return 0;
    }
    Y_StParts_FreeStratumCfg();
    return 1;
}

// FUN_00425360
u32 Y_Misc_ScrCmd_START_KYOTO_NPC_PATROL(void)
{
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        row = &gFldUnitRows86e6a0[i];
        Y_StParts_StartKyotoNpcPatrol(row->thinkTask);
    }
    return 1;
}

// FUN_004253D0
u32 Y_Misc_ScrCmd_SET_SMAP_MARKER(void)
{
    s16 slot;

    slot = scrGetIntPara(0);
    gSmapMarkers[slot].active = scrGetIntPara(1);
    gSmapMarkers[slot].position.x = scrGetIntPara(2);
    gSmapMarkers[slot].position.z = scrGetIntPara(3);
    return 1;
}

// FUN_00425480
u32 Y_Misc_ScrCmd_CREATE_TIME_LIMIT(void)
{
    u32 time;

    time = scrGetIntPara(0);
    Y_StParts_CreateTimeLimitDrawTask(0, time);
    return 1;
}

// FUN_004254C0
u32 Y_Misc_ScrCmd_IS_TIME_LIMIT_LOADED(void)
{
    u32 result;

    result = 0;
    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    if (Y_StParts_IsTimeLimitLoaded() == 1) {
        result = 1;
    }
    scrSetIntReturnVal(result);
    return 1;
}

// FUN_00425530
u32 Y_Misc_ScrCmd_START_TIME_LIMIT(void)
{
    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    Y_StParts_RequestTimeLimitStart();
    scrSetIntReturnVal(0);
    return 1;
}

// FUN_00425580


u32 Y_Misc_ScrCmd_STOP_TIME_LIMIT(void)



{

  if (gYTimerTask == NULL) {

    scrSetIntReturnVal(-1);

  }

  Y_TimeLimit_Stop();

  scrSetIntReturnVal(0);

  return 1;

}

// FUN_004255D0
u32 Y_Misc_ScrCmd_FREEZE_TIME_LIMIT(void)
{
    s32 value;

    value = scrGetIntPara(0);
    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    Y_TimeLimit_SetFrozen((s8)value);
    scrSetIntReturnVal(0);
    return 1;
}

// FUN_00425640
u32 Y_Misc_ScrCmd_GET_TIME_LIMIT_SECONDS(void)
{
    u32 result;

    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    result = Y_TimeLimit_GetSeconds();
    scrSetIntReturnVal(result);
    return 1;
}

/* measured: Y_Misc_UpdateLmapModelProcTask nd 1 -> 0 with opt_loop_invariants on (the archive-index displacement stays in the store). */
#pragma push
#pragma opt_loop_invariants on
/* Update callback of the 'y_lmap_model proc' task: keeps the field lighting aside, uses the lmap's own light, then
 * in state 0 builds the 12 lmap models from the data archive (gLmapModelsA: 6 highlight models, gLmapModelsB: 6
 * place models), waits for their streams (1), and draws the current place model and the highlighted model by state
 * (2: both, 3: highlight only, 4: destination). */
// FUN_00425690
void *Y_Misc_UpdateLmapModelProcTask(KwlnTask *task)
{
    YLmapModelWork *work;
    ResrcLightChar *lighting;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    HCdvd *archive;
    u32 fileSize;
    s32 i;

    work = task->workData;
    lighting = (ResrcLightChar *)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame *)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), &lighting->directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &lighting->directionalMat,
                     rwCOMBINEREPLACE);
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL) {
        switch (work->state) {
        case 0:
            archive = Y_Misc_GetLmapProcDataRequest(*Y_Misc_GetLmapProcTaskSlot());
            for (i = 1; i < 7; i++) {
                gLmapModelsA[i - 1] = mdlCreateFromRmdMemory(0, 0, H_Cdvd_ArchiveGetFile(archive, i - 1, &fileSize), fileSize, 0);
            }
            for (i = 0; i < 6; i++) {
                gLmapModelsB[i] = mdlCreateFromRmdMemory(0, 0, H_Cdvd_ArchiveGetFile(archive, i + 6, &fileSize), fileSize, 0);
            }
            work->state = 1;
        case 1:
            if (mdlStreamRead(gLmapModelsB[0]) != 0 && mdlStreamRead(gLmapModelsB[1]) != 0 &&
                mdlStreamRead(gLmapModelsB[2]) != 0 && mdlStreamRead(gLmapModelsB[3]) != 0 &&
                mdlStreamRead(gLmapModelsB[4]) != 0 && mdlStreamRead(gLmapModelsB[5]) != 0 &&
                mdlStreamRead(gLmapModelsA[0]) != 0 && mdlStreamRead(gLmapModelsA[1]) != 0 &&
                mdlStreamRead(gLmapModelsA[2]) != 0 && mdlStreamRead(gLmapModelsA[3]) != 0 &&
                mdlStreamRead(gLmapModelsA[4]) != 0 && mdlStreamRead(gLmapModelsA[5]) != 0) {
                mdlAnimSet(gLmapModelsB[work->modelIdx], 0, 0, 0, 1);
                work->state = 2;
        case Y_LMAP_MODEL_READY:
                mdlDraw(gLmapModelsB[work->modelIdx]);
                mdlDraw(gLmapModelsA[work->highlightIdx]);
            }
            break;
        case 3:
            mdlDraw(gLmapModelsA[work->highlightIdx]);
            break;
        case 4:
            mdlDraw(gLmapModelsB[work->destinationIdx]);
            break;
        }
    }
    RwCameraEndUpdate(kwlnGetMainCamera());
    RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &directionalMatrix, rwCOMBINEREPLACE);
    return NULL;
}
#pragma pop

// FUN_00425BA0
void Y_Misc_DestroyLmapModelProcTask(KwlnTask *task)
{
    {
        s32 i;

        for (i = 0; i < 6; i++) {
            if (gLmapModelsB[i] != 0) {
                mdlDestroy(gLmapModelsB[i]);
            }
        }
    }
    {
        s32 i;

        for (i = 0; i < 6; i++) {
            if (gLmapModelsA[i] != 0) {
                mdlDestroy(gLmapModelsA[i]);
            }
        }
    }
    RwFree(task->workData);
}

// FUN_00425C60
KwlnTask *Y_Misc_CreateLmapModelProcTask(KwlnTask *parent, s8 modelIdx)
{
    YLmapModelWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YLmapModelWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, "y_lmap_model proc", KWLN_PRIO_LMAP_MODEL, Y_Misc_UpdateLmapModelProcTask, Y_Misc_DestroyLmapModelProcTask, work);
        work->state = 0;
        work->modelIdx = modelIdx;
        work->destinationIdx = 0;
    }
    return task;
}

// FUN_00425D10
void Y_Misc_SetLmapModelProcLocation(KwlnTask *task, s8 modelIdx)
{
    YLmapModelWork *work;

    work = task->workData;
    work->modelIdx = modelIdx;
    work->state = 1;
}

// FUN_00425D30
void Y_Misc_SetLmapModelProcRoute(KwlnTask *task, s8 modelIdx, s8 destination)
{
    YLmapModelWork *work;

    work = task->workData;
    work->modelIdx = modelIdx;
    work->destinationIdx = destination;
    sLmapModelIdx = modelIdx;
}

// FUN_00425D50
u32 Y_Misc_GetLmapModelTransitionAnim(s8 current, s8 next)
{
    u32 animation = 0;

    /* In each model, animation 0 is its idle pose. The other five
       animations switch to the remaining models in index order. */
    switch (current) {
    case 0:
        switch (next) {
        case 0:
            animation = 0;
            break;
        case 1:
            animation = 1;
            break;
        case 2:
            animation = 2;
            break;
        case 3:
            animation = 3;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 1:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 0;
            break;
        case 2:
            animation = 2;
            break;
        case 3:
            animation = 3;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 2:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 0;
            break;
        case 3:
            animation = 3;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 3:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 3;
            break;
        case 3:
            animation = 0;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 4:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 3;
            break;
        case 3:
            animation = 4;
            break;
        case 4:
            animation = 0;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 5:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 3;
            break;
        case 3:
            animation = 4;
            break;
        case 4:
            animation = 5;
            break;
        case 5:
            animation = 0;
            break;
        }
        break;
    }
    return animation;
}

// FUN_00426040
void Y_Misc_SetLmapModelProcHighlight(KwlnTask *task, s8 value)
{
    ((YLmapModelWork *)task->workData)->highlightIdx = value;
}

// FUN_00426050
void Y_Misc_ConfirmLmapModelProc(KwlnTask *task)
{
    ((YLmapModelWork *)task->workData)->state = 3;
}

// FUN_00426070
s8 Y_Misc_IsLmapModelProcBusy(KwlnTask *task)
{
    return ((YLmapModelWork *)task->workData)->state != Y_LMAP_MODEL_READY;
}

// FUN_00426090


KwlnTask ** Y_Misc_GetLmapMoveTaskSlot(void)



{

  return &gLmapMoveTask;

}

/* Update callback of the 'lmap_model_move' task: plays the place model's transition animation to the target place
 * (Y_Misc_GetLmapModelTransitionAnim) at double speed while Circle is held, switches the current place when it
 * ends and sets gYScrCmdState->phase = 1 for script command 191. */
// FUN_004260A0
void *Y_Misc_UpdateLmapModelMoveTask(KwlnTask *task)
{
    YLmapModelWork *work;
    ResrcLightChar *lighting;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;

    lighting = (ResrcLightChar *)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
    work = task->workData;
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame *)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), &lighting->directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &lighting->directionalMat,
                     rwCOMBINEREPLACE);
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL) {
        switch (work->state) {
        case 0:
            mdlAnimSet(gLmapModelsB[sLmapModelIdx], 0, (s8)Y_Misc_GetLmapModelTransitionAnim(sLmapModelIdx, work->modelIdx), 0, 0);
            work->state = 1;
            if ((s8)Y_Misc_GetLmapModelTransitionAnim(sLmapModelIdx, work->modelIdx) == 0) {
                sLmapModelIdx = work->modelIdx;
                mdlAnimSet(gLmapModelsB[sLmapModelIdx], 0, 0, 0, 0);
                work->state = 2;
            }
            break;
        case 1:
            mdlDraw(gLmapModelsB[sLmapModelIdx]);
            if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_CIRCLE) {
                mdlAnimSetSpeed(gLmapModelsB[sLmapModelIdx], 0, 2.0f);
            } else {
                mdlAnimSetSpeed(gLmapModelsB[sLmapModelIdx], 0, 1.0f);
            }
            if (gLmapModelsB[sLmapModelIdx]->animSlots[0].anim.isAnimEnd == 1) {
                work->state = 2;
                sLmapModelIdx = work->modelIdx;
                mdlAnimSet(gLmapModelsB[sLmapModelIdx], 0, 0, 0, 0);
            }
            break;
        case Y_LMAP_MODEL_READY:
            mdlDraw(gLmapModelsB[sLmapModelIdx]);
            gYScrCmdState->moveDone = 1;
            break;
        }
    }
    RwCameraEndUpdate(kwlnGetMainCamera());
    RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &directionalMatrix, rwCOMBINEREPLACE);
    return NULL;
}

// FUN_004264A0
void Y_Misc_DestroyLmapModelMoveTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_004264D0
KwlnTask *Y_Misc_CreateLmapModelMoveTask(KwlnTask *parent, s8 target)
{
    YLmapMoveWork *work;
    KwlnTask *task;

    memset(&gLmapMoveTask, 0, 4);
    work = RwCalloc(1, sizeof(YLmapMoveWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, "lmap_model_move", KWLN_PRIO_LMAP_MODEL, Y_Misc_UpdateLmapModelMoveTask, Y_Misc_DestroyLmapModelMoveTask, work);
        work->state = 0;
        work->target = target;
        gLmapMoveTask = task;
        gYScrCmdState->moveDone = 0;
    }
    return task;
}

/* measured: nd 449 -> 0 with opt_loop_invariants on, per-branch `setRenderState` pointers and per-case loop counters; the near plane is read with
 * the engine-global accessor `RwIm2DGetNearScreenZ() - work->depth` (RWSRCGLOBAL, include/rw/rwplcore.h), which loads the near-Z slot before the depth as retail does. */
#pragma push
#pragma opt_loop_invariants on
/* Update callback of the screen sprite ('tmx disp') tasks: draws one textured quad from the YSpriteWork. */
// FUN_00426590
void* Y_Misc_UpdateTmxDispProcTask(KwlnTask* task)
{
    YSpriteWork *work;
    f32 reciprocalZ;

    work = task->workData;
    if (work->renderMode == 0) {
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(0xa, 5);
        RwRenderStateSet(0xb, 6);
        RwRenderStateSet(9, 1);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(1, work->texture->raster);
        RwRenderStateSet(2, 3);
        RpSkyRenderStateSet(2, (void *)0x44);
        RpSkyRenderStateSet(3, (void *)0x717fb);
    } else if (work->renderMode == 1) {
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(0xa, 5);
        RwRenderStateSet(0xb, 6);
        RwRenderStateSet(9, 2);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(1, work->texture->raster);
        RwRenderStateSet(2, 3);
        RpSkyRenderStateSet(2, (void *)0x44);
        RpSkyRenderStateSet(3, (void *)0x717fb);
    } else if (work->renderMode == 2) {
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(0xa, 5);
        RwRenderStateSet(0xb, 6);
        RwRenderStateSet(9, 2);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(1, work->texture->raster);
        RwRenderStateSet(2, 3);
        RpSkyRenderStateSet(2, (void *)0x48);
        RpSkyRenderStateSet(3, (void *)0x71801);
    }
    if (work->hidden == 1) {
        return KWLNTASK_CONTINUE;
    }
    switch (work->state) {
    case 0:
    case 1:
        reciprocalZ = 1.0f / kwlnGetMainCamera()->nearPlane;
        switch (work->blend) {
        case 0: {
            s32 i;

            if (work->hidden == 0) {
                for (i = 0; i < 4; i++) {
                    work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                    work->vertex[i].lane[6] = reciprocalZ;
                    work->vertex[i].lane[8] = (f32)work->color[i].r;
                    work->vertex[i].lane[9] = (f32)work->color[i].g;
                    work->vertex[i].lane[10] = (f32)work->color[i].b;
                    work->vertex[i].lane[11] = (f32)work->color[i].a;
                }
            } else if (work->hidden == 1) {
                return KWLNTASK_CONTINUE;
            }
            work->vertex[0].lane[4] = work->u0;
            work->vertex[0].lane[5] = work->v0;
            work->vertex[1].lane[4] = work->u1;
            work->vertex[1].lane[5] = work->v0;
            work->vertex[2].lane[4] = work->u0;
            work->vertex[2].lane[5] = work->v1;
            work->vertex[3].lane[4] = work->u1;
            work->vertex[3].lane[5] = work->v1;
            switch (work->flip) {
            case 0:
                work->vertex[0].lane[0] = work->position.x;
                work->vertex[0].lane[1] = work->position.y;
                work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[1].lane[1] = work->position.y;
                work->vertex[2].lane[0] = work->position.x;
                work->vertex[2].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[3].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            case 1:
                work->vertex[1].lane[0] = work->position.x;
                work->vertex[1].lane[1] = work->position.y;
                work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[3].lane[1] = work->position.y;
                work->vertex[0].lane[0] = work->position.x;
                work->vertex[0].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[2].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[2].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            case 2:
                work->vertex[3].lane[0] = work->position.x;
                work->vertex[3].lane[1] = work->position.y;
                work->vertex[2].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[2].lane[1] = work->position.y;
                work->vertex[1].lane[0] = work->position.x;
                work->vertex[1].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[0].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[0].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            case 3:
                work->vertex[2].lane[0] = work->position.x;
                work->vertex[2].lane[1] = work->position.y;
                work->vertex[0].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[0].lane[1] = work->position.y;
                work->vertex[3].lane[0] = work->position.x;
                work->vertex[3].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[1].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            }
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 1: {
            s32 i;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            work->vertex[0].lane[4] = 0.0f;
            work->vertex[0].lane[5] = 0.0f;
            work->vertex[0].lane[0] = work->position.x - ((f32)work->rect.width * work->scale) / 2.0f;
            work->vertex[0].lane[1] = work->position.y - ((f32)work->rect.height * work->scale) / 2.0f;
            work->vertex[1].lane[4] = 1.0f;
            work->vertex[1].lane[5] = 0.0f;
            work->vertex[1].lane[0] = work->position.x + ((f32)work->rect.width * work->scale) / 2.0f;
            work->vertex[1].lane[1] = work->position.y - ((f32)work->rect.height * work->scale) / 2.0f;
            work->vertex[2].lane[4] = 0.0f;
            work->vertex[2].lane[5] = 1.0f;
            work->vertex[2].lane[0] = work->position.x - ((f32)work->rect.width * work->scale) / 2.0f;
            work->vertex[2].lane[1] = work->position.y + ((f32)work->rect.height * work->scale) / 2.0f;
            work->vertex[3].lane[4] = 1.0f;
            work->vertex[3].lane[5] = 1.0f;
            work->vertex[3].lane[0] = work->position.x + ((f32)work->rect.width * work->scale) / 2.0f;
            work->vertex[3].lane[1] = work->position.y + ((f32)work->rect.height * work->scale) / 2.0f;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 2: {
            s32 i;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            work->vertex[0].lane[4] = 0.0f;
            work->vertex[0].lane[5] = 0.0f;
            work->vertex[0].lane[0] = work->position.x;
            work->vertex[0].lane[1] = work->position.y;
            work->vertex[1].lane[4] = 1.0f;
            work->vertex[1].lane[5] = 0.0f;
            work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
            work->vertex[1].lane[1] = work->position.y;
            work->vertex[2].lane[4] = 0.0f;
            work->vertex[2].lane[5] = 1.0f;
            work->vertex[2].lane[0] = work->position.x;
            work->vertex[2].lane[1] = work->position.y + (f32)work->rect.height;
            work->vertex[3].lane[4] = 1.0f;
            work->vertex[3].lane[5] = 1.0f;
            work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
            work->vertex[3].lane[1] = work->position.y + (f32)work->rect.height;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 3: {
            s32 i;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            work->vertex[0].lane[4] = 0.0f;
            work->vertex[0].lane[5] = 0.0f;
            work->vertex[0].lane[0] = work->position.x;
            work->vertex[0].lane[1] = work->position.y;
            work->vertex[1].lane[4] = work->u1;
            work->vertex[1].lane[5] = 0.0f;
            work->vertex[1].lane[0] = work->position.x + work->width;
            work->vertex[1].lane[1] = work->position.y;
            work->vertex[2].lane[4] = 0.0f;
            work->vertex[2].lane[5] = work->v1;
            work->vertex[2].lane[0] = work->position.x;
            work->vertex[2].lane[1] = work->position.y + work->height;
            work->vertex[3].lane[4] = work->u1;
            work->vertex[3].lane[5] = work->v1;
            work->vertex[3].lane[0] = work->position.x + work->width;
            work->vertex[3].lane[1] = work->position.y + work->height;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 4: {
            s32 i;
            s32 line;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            for (line = 0; line < work->rect.height; line++) {
                work->vertex[0].lane[4] = 0.0f;
                work->vertex[0].lane[5] = (1.0f / (f32)work->rect.height) * (f32)line;
                work->vertex[1].lane[4] = 1.0f;
                work->vertex[1].lane[5] = (1.0f / (f32)work->rect.height) * (f32)line;
                work->vertex[2].lane[4] = 0.0f;
                work->vertex[2].lane[5] = (1.0f / (f32)work->rect.height) * (f32)(line + 1);
                work->vertex[3].lane[4] = 1.0f;
                work->vertex[3].lane[5] = (1.0f / (f32)work->rect.height) * (f32)(line + 1);
                work->vertex[0].lane[0] = work->position.x;
                work->vertex[0].lane[1] = work->position.y + (f32)line;
                work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[1].lane[1] = work->position.y + (f32)line;
                work->vertex[2].lane[0] = work->position.x;
                work->vertex[2].lane[1] = work->position.y + (f32)(line + 1);
                work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[3].lane[1] = work->position.y + (f32)(line + 1);
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            }
            break;
        }
        }
        work->state = 1;
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_00427640
void Y_Misc_DestroyTmxDispProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

#pragma push
#pragma opt_loop_invariants on
/* Create a 'y_tmx_disp_proc' sprite task (priority 0x18a7) with a texture, a variant (>= 5 selects the 37 pixel
 * cell, otherwise the 19 pixel cell of the sheet), a flip mode and u1/v1; starts hidden. */
// FUN_00427670
KwlnTask *Y_Misc_CreateTmxDispProcTask(KwlnTask *parent, RwTexture *texture, s8 variant, s8 flag, f32 u, f32 v)
{
    YSpriteWork *work;
    KwlnTask *task;
    s32 i;

    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_tmx_disp_proc", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_9, Y_Misc_UpdateTmxDispProcTask, Y_Misc_DestroyTmxDispProcTask, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        vertexColor->g = 0xff;
        vertexColor->b = 0xff;
        vertexColor->r = 0xff;
        vertexColor->a = 0xff;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position.x = 100.0f;
    work->position.y = 100.0f;
    if (variant >= 5) {
        work->u0 = 0.015625f;
        work->v0 = 0.015625f;
        work->v1 = 0.578125f;
        work->u1 = 0.578125f;
        work->rect.height = 0x25;
        work->rect.width = 0x25;
    } else {
        work->u0 = 0.03125f;
        work->v0 = 0.03125f;
        work->v1 = 0.59375f;
        work->u1 = 0.59375f;
        work->rect.height = 0x13;
        work->rect.width = 0x13;
    }
    work->depth = 5.0f;
    work->scale = 1.0f;
    work->u1 = u;
    work->v1 = v;
    work->texture = (RwTexture *)texture;
    work->flip = flag;
    work->blend = 0;
    work->hidden = 1;
    work->renderMode = 0;
    return task;
}
#pragma pop

/* Create a 'y_tmx_disp_ex_proc' sprite task at an auto priority (the floor screen's sprites). */
// FUN_00427830
KwlnTask *Y_Misc_CreateTmxDispExProcTaskAutoPriority(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth,
                       YSpriteRect *size, YSpriteRect *rect, s32 blend)
{
    YSpriteWork *work;
    KwlnTask *task;
    YSpriteRect sizeCopy;
    YSpriteRect rectCopy;
    s32 i;

    sizeCopy = *size;
    rectCopy = *rect;
    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_tmx_disp_ex_proc", Y_Misc_UpdateTmxDispProcTask,
                                          Y_Misc_DestroyTmxDispProcTask, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        *vertexColor = color;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position = position;
    work->rect = rectCopy;
    work->depth = depth;
    work->texture = (RwTexture *)texture;
    work->blend = blend;
    work->scale = 1.0f;
    work->unused0144 = (1.0f / (f32)sizeCopy.width) * (f32)rectCopy.width;
    work->unused0148 = (1.0f / (f32)sizeCopy.height) * (f32)rectCopy.height;
    work->hidden = 0;
    work->renderMode = 0;
    return task;
}

/* Create a 'y_tmx_disp_ex_proc' sprite task at priority 0x18a6. Same body as
 * Y_Misc_CreateTmxDispExProcTaskAutoPriority but kwlnTaskCreate(parent, "y_tmx_disp_ex_proc", 0x18a6, ...) with an
 * explicit priority. */
// FUN_00427a10
KwlnTask *Y_Misc_CreateTmxDispExProcTask(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth,
                       YSpriteRect *size, YSpriteRect *rect, s32 blend)
{
    YSpriteWork *work;
    KwlnTask *task;
    YSpriteRect sizeCopy;
    YSpriteRect rectCopy;
    s32 i;

    sizeCopy = *size;
    rectCopy = *rect;
    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_tmx_disp_ex_proc", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10, Y_Misc_UpdateTmxDispProcTask,
                          Y_Misc_DestroyTmxDispProcTask, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        *vertexColor = color;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position = position;
    work->rect = rectCopy;
    work->depth = depth;
    work->texture = (RwTexture *)texture;
    work->blend = blend;
    work->scale = 1.0f;
    work->unused0144 = (1.0f / (f32)sizeCopy.width) * (f32)rectCopy.width;
    work->unused0148 = (1.0f / (f32)sizeCopy.height) * (f32)rectCopy.height;
    work->hidden = 0;
    work->renderMode = 0;
    return task;
}

/* Create a 'y_tmx_disp_ex_proc' sprite task with an explicit quad size and texture extents (the floor overlay
 * tiles). */
// FUN_00427BF0
KwlnTask *Y_Misc_CreateTmxDispExSizedProcTask(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth, f32 width,
                       f32 height, f32 u1, f32 v1, YSpriteRect *rect)
{
    YSpriteWork *work;
    KwlnTask *task;
    YSpriteRect rectCopy;
    s32 i;

    rectCopy = *rect;
    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_tmx_disp_ex_proc", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_9, Y_Misc_UpdateTmxDispProcTask,
                          Y_Misc_DestroyTmxDispProcTask, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        *vertexColor = color;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position = position;
    work->rect = rectCopy;
    work->depth = depth;
    work->texture = (RwTexture *)texture;
    work->blend = 3;
    work->scale = 1.0f;
    work->hidden = 1;
    work->u1 = u1;
    work->v1 = v1;
    work->width = width;
    work->height = height;
    work->renderMode = 0;
    return task;
}

// FUN_00427DB0
void Y_Misc_SetTmxDispPosition(KwlnTask *task, YajimaVec2 position)
{
    YSpriteWork *work;

    work = task->workData;
    work->position = position;
}

// FUN_00427DE0
void Y_Misc_SetTmxDispColor(KwlnTask *task, u8 r, u8 g, u8 b, u8 a)
{
    YSpriteWork *work;
    s32 i;

    work = task->workData;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];

        vertexColor->r = r;
        vertexColor->b = b;
        vertexColor->g = g;
        vertexColor->a = a;
    }
}

// FUN_00427E20
void Y_Misc_SetTmxDispSize(f32 width, f32 height, KwlnTask *task)
{
    YSpriteWork *work;

    work = task->workData;
    work->rect.width = (s32)width;
    work->rect.height = (s32)height;
}

// FUN_00427E50
void Y_Misc_SetTmxDispHidden(KwlnTask *task, u8 value)
{
    ((YSpriteWork *)task->workData)->hidden = value;
}

// FUN_00427E60
void Y_Misc_SetTmxDispRenderMode(KwlnTask *task, u8 value)
{
    ((YSpriteWork *)task->workData)->renderMode = value;
}

/* W327 measured: opt_loop_invariants on reduces normalized_diff 574 -> 566 (object 896/896 -> 872/896). */
#pragma opt_loop_invariants on
static s8 sSmapMarkedCells[256]; // 0095c110

/* Draw the full texture over the screen rectangle at near-screen Z minus depth. The vertex tint is 0xRRGGBBAA
 * (alpha in the low byte). The raster and render states remain set. */
// FUN_00427E70
void Y_Misc_DrawTmxQuad(float depth, u32 packedRgba, float x, float y, int width, int height,
                  RwTexture *texture)
{
  YajimaVec16 vertices[4];
  float positions[4][2];
  RwCamera *camera;
  int i;
  u32 red;
  u8 green;
  u8 blue;
  u8 alpha;
  float reciprocalZ;

  camera = kwlnGetMainCamera();
  reciprocalZ = 1.0f / camera->nearPlane;
  alpha = ((packedRgba & 0xff000000) >> 24) & 0xff;
  blue = ((packedRgba & 0xff0000) >> 16) & 0xff;
  green = ((packedRgba & 0xff00) >> 8) & 0xff;
  red = packedRgba & 0xff;

  RwRenderStateSet(6, 1);
  RwRenderStateSet(7, 2);
  RwRenderStateSet(8, 1);
  RwRenderStateSet(9, 2);
  RwRenderStateSet(0xc, 1);
  RwRenderStateSet(0xb, 6);
  RwRenderStateSet(10, 5);
  RwRenderStateSet(2, 4);
  RpSkyRenderStateSet(2, (void *)0x48);
  RpSkyRenderStateSet(3, (void *)0x71801);

  positions[0][0] = x;
  positions[0][1] = y;
  positions[3][0] = x + (float)width;
  positions[3][1] = y + (float)height;
  positions[1][0] = x + (float)width;
  positions[1][1] = y;
  positions[2][0] = x;
  positions[2][1] = y + (float)height;

  for (i = 0; i < 4; i++) {
    vertices[i].lane[2] = RwIm2DGetNearScreenZ() - depth;
    vertices[i].lane[6] = reciprocalZ;
    vertices[i].lane[8] = (float)alpha;
    vertices[i].lane[9] = (float)blue;
    vertices[i].lane[10] = (float)green;
    vertices[i].lane[11] = (float)red;
    vertices[i].lane[0] = positions[i][0];
    vertices[i].lane[1] = positions[i][1];
  }

  vertices[0].lane[4] = 0.0f;
  vertices[0].lane[5] = 0.0f;
  vertices[1].lane[4] = 1.0f;
  vertices[1].lane[5] = 0.0f;
  vertices[2].lane[4] = 0.0f;
  vertices[2].lane[5] = 1.0f;
  vertices[3].lane[4] = 1.0f;
  vertices[3].lane[5] = 1.0f;
  RwRenderStateSet(1, texture->raster);
  RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)vertices, 4);
}

#pragma opt_loop_invariants reset

/* measured: opt_loop_invariants on + opt_lifetimes on take it from 894 to 323 edits before the typing pass; sweeps over
 * common_subs / dead_assignments / strength_reduction add nothing. Dropping the `scale` local (use work->scale throughout) took 103 -> 82;
 * a sprite local per colour branch 82 -> 58; tile[row][column] 58 -> 50; Y_StParts_SetIconPosition as (task, x, y) 50 -> 48 (the callee's real
 * parameter order); the start position as a block-scoped `there = Y_Misc_FindSmapStairsEntrance(task)` (call temporary, then lwc1 copy, as retail) and a
 * random local-order search 48 -> 36.
 * The frame layout (36 -> 17) follows the declaration order of the *blocks*: block locals are allocated in order of appearance and the
 * call/argument temporaries after all of them, so retail's slots (probe lowest, then mark, tilePos, offset, `there` highest) mean offset/tilePos/mark are
 * declared in the case 14 block, `there` in the case 13 block and `probe` in the final debug block, not at function scope. The tile index is the
 * flat (row * 16 + column) * 8 and sSmapMarkedCells a second `rowOffset = row * 0x10U` (17 -> 12): an unsigned product is not value-numbered with the signed
 * one, so row * 16 is formed again after kwlnTaskExists as in retail (the signed flat form keeps it in $s6 across the call: 52 edits).
 * Y_Misc_CreateSmapMaskDrawTask's char parameter is `s8` (12 -> 6): with `char` the lb of the marker slot is scheduled ahead of the struct argument's ldr/ldl at three
 * sites, with `s8` it follows them as in retail (E.6: the callee's parameter type decides the materialisation order).
 * Last 6 -> 0: opt_propagation off + opt_pulloutconstants off keep `rowOffset` where it is assigned (before the unk_150 store, as retail forms `row * 16`),
 * and the index is spelled `column + rowOffset` so the column is added to the table base first, as retail does. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Update callback of the 'y_smap draw proc' task, the Tartarus mini map. States 0-2 choose the mode, 3-11 load the
 * nine tile textures, 12-14 draw generated floors from the 16x16 dungeon cells (tiles, party, enemy, marker,
 * object and teleport symbols, discovery by Y_Misc_RevealSmapCells), 15-18 draw fixed-floor maps from
 * smap/sNNN_NNN.tmx sections, 19 ends; hides everything while Y_Misc_SetSmapDrawVisible(0). */
// FUN_004281F0
void* Y_Misc_UpdateSmapDrawProcTask(KwlnTask *task)
{
    YSmapDrawWork *work;
    YSpriteRect rect;
    YSpriteRect rect2;
    s32 active;
    RwV4d tint;
    s32 j;
    s32 i;

    work = task->workData;
    work->partyShown[0] = 0;
    work->partyShown[1] = 0;
    work->partyShown[2] = 0;
    if (work->visible == 0) {
        if (work->state == Y_SMAP_DRAW_CELLS || work->state == Y_SMAP_DRAW_FLOOR) {
            for (i = 0; i < 0x10; i++) {
                for (j = 0; j < 0x10; j++) {
                    if (work->tile[i][j].task != NULL) {
                        ((YSpriteWork *)work->tile[i][j].task->workData)->hidden = 1;
                    }
                }
            }
            active = gFldUnitsPc[0].genusBase != NULL;
            if (active) {
                active = gFldUnitsPc[0].resrc != NULL;
            }
            if (active) {
                if (work->cursorTask != 0) {
                    Y_StParts_SetIconVisible(work->cursorTask, 0);
                }
            }
            for (i = 0; i < 4; i++) {
                if (work->handle[i] != NULL) {
                    work->handle[i]->alphaCutoff = 0xFF;
                }
            }
            if (work->markTask != 0) {
                Y_Misc_HideStaireDisp(work->markTask);
            }
            return NULL;
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (work->handle[i] != NULL) {
                work->handle[i]->alphaCutoff = 0;
            }
        }
    }
    switch (work->state) {
    case 0:
        work->state = 0x13;
        if (K_Scene_IsDarkHourField() == 1) {
            if (K_Scene_IsRandomDungeonFloor() == 1) {
                work->state = 1;
            } else if (K_Scene_IsBossFloor() == 1) {
                work->state = 1;
            } else {
                work->state = 0xF;
            }
        }
        break;
    case 1:
        work->state = 2;
    case Y_SMAP_CREATE_CELL_MASK:
        work->markerTask = Y_Misc_CreateSmapMaskDrawTask(task, work->scroll, work->visibleCells, 0);
        work->state = 0xD;
        break;
    case 3: {
        u32 ready;

        work->texture[0] = hsfdAsyncTakeResult(work->fileData[0], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[0]);
            work->state = 4;
        }
        break;
    }
    case 4: {
        u32 ready;

        work->texture[1] = hsfdAsyncTakeResult(work->fileData[1], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[1]);
            work->state = 5;
        }
        break;
    }
    case 5: {
        u32 ready;

        work->texture[2] = hsfdAsyncTakeResult(work->fileData[2], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[2]);
            work->state = 6;
        }
        break;
    }
    case 6: {
        u32 ready;

        work->texture[3] = hsfdAsyncTakeResult(work->fileData[3], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[3]);
            work->state = 7;
        }
        break;
    }
    case 7: {
        u32 ready;

        work->texture[4] = hsfdAsyncTakeResult(work->fileData[4], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[4]);
            work->state = 8;
        }
        break;
    }
    case 8: {
        u32 ready;

        work->texture[5] = hsfdAsyncTakeResult(work->fileData[5], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[5]);
            work->state = 9;
        }
        break;
    }
    case 9: {
        u32 ready;

        work->texture[6] = hsfdAsyncTakeResult(work->fileData[6], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[6]);
            work->state = 10;
        }
        break;
    }
    case 10: {
        u32 ready;

        work->texture[7] = hsfdAsyncTakeResult(work->fileData[7], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[7]);
            work->state = 11;
        }
        break;
    }
    case 11: {
        u32 ready;

        work->texture[8] = hsfdAsyncTakeResult(work->fileData[8], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[8]);
            work->state = 12;
        }
        break;
    }
    case Y_SMAP_CREATE_FILL_AND_MASK: {
        KwlnTask* sprite;

        rect.width = 0x7E;
        rect.height = 0x7E;
        if (work->fillTask != NULL) {
            work->fillTask = NULL;
        }
        sprite = Y_Misc_CreateBoxfillProcTask(task, work->scroll, Y_BOXFILL_SMAP_FILL);
        work->fillTask = sprite;
        Y_Misc_SetBoxfillRect(sprite, work->scroll, rect);
        Y_Misc_SetBoxfillDepth(work->fillTask, 0xA);
        Y_Misc_SetBoxfillShown(work->fillTask, 1);
        work->markerTask = Y_Misc_CreateSmapMaskDrawTask(task, work->scroll, work->visibleCells, 0);
        work->state = 0xD;
        break;
    }
    case Y_SMAP_CREATE_CELL_SPRITES: {
        s8 scale;

        Y_Misc_CreateSmapCellTileSprites(task);
        if (work->markTask != 0) {
            work->markTask = 0;
        }
        work->markTask = Y_Misc_CreateStaireDispProcTask(task);
        Y_Misc_CreateSmapCursor(task);
        for (i = 0; i < 3; i++) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i + 1]) == 1) {
                work->partyPos[i].x = 2.0f + ((f32)(work->scale / 4) + (work->scroll.x + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0) - Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, i + 1)));
                work->partyPos[i].y = 2.0f + ((f32)(work->scale / 4) + (work->scroll.y + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0) - Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, i + 1)));
                Y_Misc_ResetSmapPartySparkles(i + 1);
            }
        }
        for (i = 0; i < 0x18; i++) {
            if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
                work->enemyPos[i].x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0) - Y_Misc_GetSmapEnemyCellOffsetX((f32)work->scale, i)))) - (f32)(work->scale * 2);
                work->enemyPos[i].y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0) - Y_Misc_GetSmapEnemyCellOffsetZ((f32)work->scale, i)))) - (f32)(work->scale * 2);
            }
            gUnitCtlState[i] = 0;
        }
        for (i = 0; i < 0x20; i++) {
            if (gFldObjects[i].active != 0) {
                work->objectPos[i].x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0) - Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gFldObjects[i].spawn.vec100)))) - (f32)(work->scale * 2);
                work->objectPos[i].y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0) - Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gFldObjects[i].spawn.vec100)))) - (f32)(work->scale * 2);
            }
        }
        if (gFldDungeonTeleport.state == 1) {
            work->markerPos.x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0) - Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)))) - (f32)(work->scale * 2);
            work->markerPos.y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0) - Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)))) - (f32)(work->scale * 2);
            work->teleportColumn = smapWorldToColumn(gFldDungeonTeleport.spawn.vec100);
            work->teleportRow = smapWorldToRow(gFldDungeonTeleport.spawn.vec100);
        }
        {
            RwV3d there = Y_Misc_FindSmapStairsEntrance(task);

            work->stairsEntranceColumn = smapWorldToColumn(there);
            work->stairsEntranceRow = smapWorldToRow(there);
        }
        Y_Misc_CreateSmapCornerSprites(task);
        work->state = 0xE;
        gSmapDrawReady = 1;
        break;
    }
    case Y_SMAP_DRAW_CELLS: {
        s32 y;
        s32 x;
        s32 column;
        s32 row;
        YSmapTile *tile;
        YajimaVec2 offset;
        YajimaVec2 tilePos;
        YajimaVec2 mark;

        for (i = 0; i < 0x10; i++) {
            for (j = 0; j < 0x10; j++) {
                YSmapTile *slot = &work->tile[i][j];

                if (kwlnTaskExists(slot->task) == 1) {
                    ((YSpriteWork *)slot->task->workData)->hidden = 1;
                }
            }
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[0]);
        if (active) {
            offset = Y_Misc_GetCenteredOffset(0, 0x7E, 0x7E, 4, 4);
            work->cursorPos.x = work->scroll.x + offset.x;
            work->cursorPos.y = work->scroll.y + offset.y;
            Y_StParts_SetIconPosition(work->cursorTask, work->cursorPos.x, work->cursorPos.y);
            Y_StParts_SetIconVisible(work->cursorTask, 1);
            Y_Misc_RevealSmapCells(task, 0, K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask));
            if (gYSmapStairsFound == 0) {
                if (work->stairsEntranceColumn == K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) && work->stairsEntranceRow == K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)) {
                    gYSmapStairsFound = 1;
                    gYSmapStairsUnusedFlag = 1;
                } else if (K_Field_Get()->dungeonCells[K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)][K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask)].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                    gYSmapStairsFound = 1;
                    gYSmapStairsUnusedFlag = 1;
                }
            }
            if (gYSmapEscapeFound == 0) {
                if (work->teleportColumn == K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask)) {
                    if (work->teleportRow == K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)) {
                        gYSmapEscapeFound = 1;
                    }
                }
            }
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[1]);
        if (active) {
            Y_Misc_RevealSmapCells(task, 1, K_FldFrame_CtlGetXGrid(gFldUnitsPc[1].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[1].resrc->collisCtlTask));
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[2]);
        if (active) {
            Y_Misc_RevealSmapCells(task, 2, K_FldFrame_CtlGetXGrid(gFldUnitsPc[2].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[2].resrc->collisCtlTask));
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[3]);
        if (active) {
            Y_Misc_RevealSmapCells(task, 3, K_FldFrame_CtlGetXGrid(gFldUnitsPc[3].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[3].resrc->collisCtlTask));
        }
        for (y = 0; y < work->visibleCells + 4; y++) {
            for (x = 0; x < work->visibleCells + 4; x++) {
                column = x + (K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) - work->visibleCells / 2) - 2;
                row = y + (K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) - work->visibleCells / 2) - 2;
                if (column >= 0 && row >= 0 && column < 0x10 && row < 0x10) {
                    if (K_Field_Get()->dungeonCells[row][column].occupied == 1 && K_Field_Get()->dungeonCells[row][column].placed == 1) {
                        tile = &work->tile[0][row * 0x10 + column];
                        if (kwlnTaskExists(tile->task) == 1) {
                            u32 rowOffset = row * 0x10U;

                            ((YSpriteWork *)tile->task->workData)->hidden = 0;
                            if (sSmapMarkedCells[column + rowOffset] == 1) {
                                YSpriteWork *sprite = tile->task->workData;

                                for (i = 0; i < 4; i++) {
                                    sprite->color[i].r = 0xFF;
                                    sprite->color[i].b = 0xFF;
                                    sprite->color[i].g = 0xFF;
                                    sprite->color[i].a = 0xFF;
                                }
                            } else {
                                YSpriteWork *sprite = tile->task->workData;

                                for (i = 0; i < 4; i++) {
                                    sprite->color[i].r = 0xFF;
                                    sprite->color[i].b = 0xFF;
                                    sprite->color[i].g = 0xFF;
                                    sprite->color[i].a = 0;
                                }
                            }
                            if (work->useFixedPosition == 0) {
                                tilePos.x = (work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0)) - (f32)(work->scale * 2);
                                tilePos.y = (work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0)) - (f32)(work->scale * 2);
                            } else {
                                tilePos.x = (work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position)) - (f32)(work->scale * 2);
                                tilePos.y = (work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position)) - (f32)(work->scale * 2);
                            }
                            ((YSpriteWork *)tile->task->workData)->position = tilePos;
                        }
                    }
                    Y_Misc_DrawSmapPartySymbol(task, 1, column, row, x, y);
                    Y_Misc_DrawSmapPartySymbol(task, 2, column, row, x, y);
                    Y_Misc_DrawSmapPartySymbol(task, 3, column, row, x, y);
                    Y_Misc_DrawSmapEnemySymbols(task, column, row, x, y);
                    Y_Misc_DrawSmapMarkers(task, column, row, x, y);
                    Y_Misc_DrawSmapObjects(task, column, row, x, y);
                    Y_Misc_DrawSmapTeleportMarker(task, column, row, x, y);
                    if (gYSmapStairsFound == 1 && K_Field_Get()->dungeonCells[row][column].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK && K_Field_Get()->dungeonCells[row][column].placed == 1) {
                        Y_Misc_GetStaireDispBox(&tint, work->markTask);
                        if (work->useFixedPosition == 0) {
                            mark.x = (work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0) - Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                            mark.y = (work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0) - Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                        } else {
                            mark.x = (work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position) - Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                            mark.y = (work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position) - Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                        }
                        Y_Misc_SetStaireDispPosition(work->markTask, mark);
                    }
                }
            }
        }
        Y_Misc_DrawSmapPartySparkles(task);
        break;
    }
    case Y_SMAP_REQUEST_FLOOR_FILES:
        work->count = Y_Misc_RequestSmapFloorFiles(task, gMtScene->fldMajorId, gMtScene->fldMinorId);
        work->state = 0x10;
        break;
    case Y_SMAP_LOAD_FLOOR_TEXTURES: {
        s32 loaded;

        i = 0;
        loaded = 0;
        for (; i < work->count; i++) {
            if (H_Cdvd_IsFileLoaded(work->cdvd[i]) == 1) {
                loaded++;
            }
        }
        if (loaded == work->count) {
            KwlnTask* sprite;

            Y_Misc_LoadSmapFloorTextures(task, gMtScene->fldMajorId, gMtScene->fldMinorId);
            rect2.width = 0x7E;
            rect2.height = 0x7E;
            if (work->fillTask != NULL) {
                work->fillTask = NULL;
            }
            sprite = Y_Misc_CreateBoxfillProcTask(task, work->scroll, Y_BOXFILL_SMAP_FILL);
            work->fillTask = sprite;
            Y_Misc_SetBoxfillRect(sprite, work->scroll, rect2);
            Y_Misc_SetBoxfillDepth(work->fillTask, 0xA);
            Y_Misc_SetBoxfillShown(work->fillTask, 1);
            for (i = 0; i < work->count; i++) {
                HCdvd **request = &work->cdvd[i];

                if (*request != NULL) {
                    H_Cdvd_Destroy(*request);
                    *request = NULL;
                }
            }
            work->state = 0x11;
        }
        break;
    }
    case Y_SMAP_CREATE_FLOOR_SPRITES:
        Y_Misc_CreateSmapFloorTileSprites(task);
        work->markerTask = Y_Misc_CreateSmapMaskDrawTask(task, work->scroll, work->visibleCells, 1);
        Y_Misc_CreateSmapFloorCursor(task);
        gSmapDrawReady = 1;
        Y_Misc_CreateSmapCornerSprites(task);
        work->state = 0x12;
        break;
    case Y_SMAP_DRAW_FLOOR:
        Y_Misc_SetBoxfillShown(work->fillTask, 1);
        active = K_FldUnit_HasResources(&gFldUnitsPc[0]);
        if (active) {
            Y_StParts_SetIconVisible(work->cursorTask, 1);
        }
        for (i = 0; i < work->count; i++) {
            ((YSpriteWork *)work->tile[0][i].task->workData)->hidden = 0;
        }
        Y_Misc_UpdateSmapFloorTilePositions(task);
        Y_Misc_DrawSmapFloorPartyArrows(task);
        Y_Misc_DrawSmapFloorEnemyArrows(task);
        break;
    case Y_SMAP_STOP:
        return KWLNTASK_STOP;
    }
    if (gPads[HPAD_PORT_2].btn.justPressedRepeat & HPAD_BTN_TRIANGLE) {
        RwV3d probe;

        probe.x = 0.0f;
        probe.y = 0.0f;
        probe.z = 0.0f;
        printf("len = %f\n", FUN_00530da0(RwV3dLength(&probe)));
    }
    return NULL;
}

#pragma pop
// FUN_00429C60
void Y_Misc_DestroySmapDrawProcTask(KwlnTask *task)
{
    YSmapDrawWork *work;
    RwTexture **texture;
    MaestroRenderNode **handle;
    s32 i;

    work = task->workData;
    for (i = 0; i < 9; i++) {
        texture = &work->texture[i];
        if (*texture != NULL) {
            RwTextureDestroy(*texture);
            *texture = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        handle = &work->handle[i];
        if (*handle != NULL) {
            campD8SubmitSprite(*handle);
            *handle = NULL;
        }
    }
    RwFree(task->workData);
}

// FUN_00429D40
KwlnTask* Y_Misc_CreateSmapDrawProcTask(KwlnTask* parent, RwV2d scroll)
{
    YSmapDrawWork* work;
    KwlnTask* task;
    s16 slot;

    if (K_Support_FieldHasMinimap() == 0) {
        return NULL;
    }
    work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_smap draw proc", Y_Misc_UpdateSmapDrawProcTask, Y_Misc_DestroySmapDrawProcTask, work);
    work->scroll = scroll;
    work->state = 0;
    work->unused09fe = 0;
    work->unused09ff = 0;
    work->visibleCells = 7;
    work->scale = 126 / work->visibleCells; /* The minimap image is 126 pixels across. */
    work->selected = -1;
    work->unused0b0a = 1;
    work->enemyPulseFrame = 0;
    for (slot = 0; slot < 3; slot++) {
        s16* timer = &work->slotTimer[slot];
        *timer = 0;
    }
    work->useFixedPosition = 0;
    work->visible = 0;
    gSmapDrawReady = 0;
    return task;
}

// FUN_00429E80
void Y_Misc_SetSmapDrawVisible(KwlnTask *task, u8 value)
{
    ((YSmapDrawWork *)task->workData)->visible = value;
}

// FUN_00429E90
void Y_Misc_SetSmapDrawFixedPosition(KwlnTask *task, u8 value)
{
    YSmapDrawWork *work;
    RwV3d pos;

    work = task->workData;
    work->useFixedPosition = value;
    pos = K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask);
    work->position = pos;
}

/* The eight cell-to-screen projections below share this tail: retail expands it inside each of them, and where it expands those
 * projections in turn (the five map-symbol drawers) the constant 2.0f is loaded after `delta` is formed, not before. */
static inline f32 Y_SmapProject(f32 size, f32 delta)
{
    f32 ratio;
    f32 half;

    ratio = size / 800.0f;
    half = size / 2.0f;
    return half + 0.0f - delta * ratio;
}

/* Retail expands these projections into the five tile-symbol drawers below (Y_Misc_DrawSmapPartySymbol, Y_Misc_DrawSmapEnemySymbols, Y_Misc_DrawSmapMarkers, Y_Misc_DrawSmapObjects, Y_Misc_DrawSmapTeleportMarker)
 * and keeps the standalone copies for the task update above, which sits before them in the unit and so still calls them. */
#pragma push
#pragma auto_inline on
// FUN_00429EF0
f32 Y_Misc_GetSmapPartyCellOffsetX(f32 cellSize, s8 partySlot)
{
    RwV3d position = K_FldFrame_CtlGetPos(gFldUnitsPc[partySlot].resrc->collisCtlTask);
    f32 cellOrigin;
    f32 offsetInCell;

    cellOrigin = (f32)K_FldFrame_CtlGetXGrid(gFldUnitsPc[partySlot].resrc->collisCtlTask) * 800.0f - 400.0f;
    offsetInCell = position.x - cellOrigin;
    return (f32)(s32)Y_SmapProject(cellSize, offsetInCell);
}

// FUN_00429FE0
f32 Y_Misc_GetSmapPartyCellOffsetZ(f32 cellSize, s8 partySlot)
{
    RwV3d position = K_FldFrame_CtlGetPos(gFldUnitsPc[partySlot].resrc->collisCtlTask);
    f32 cellOrigin;
    f32 offsetInCell;

    cellOrigin = (f32)K_FldFrame_CtlGetZGrid(gFldUnitsPc[partySlot].resrc->collisCtlTask) * 800.0f - 400.0f;
    offsetInCell = position.z - cellOrigin;
    return (f32)(s32)Y_SmapProject(cellSize, offsetInCell);
}

// FUN_0042A0D0
f32 Y_Misc_GetSmapPosCellOffsetX(f32 cellSize, const RwV3d *worldPosition)
{
    RwV3d pos;
    f32 cellOrigin;
    f32 offsetInCell;

    pos = *worldPosition;
    cellOrigin = (f32)smapWorldToColumn(pos) * 800.0f - 400.0f;
    offsetInCell = pos.x - cellOrigin;
    return (f32)(s32)Y_SmapProject(cellSize, offsetInCell);
}

// FUN_0042A180
f32 Y_Misc_GetSmapPosCellOffsetZ(f32 cellSize, const RwV3d *worldPosition)
{
    RwV3d pos;
    f32 cellOrigin;
    f32 offsetInCell;

    pos = *worldPosition;
    cellOrigin = (f32)smapWorldToRow(pos) * 800.0f - 400.0f;
    offsetInCell = pos.z - cellOrigin;
    return (f32)(s32)Y_SmapProject(cellSize, offsetInCell);
}

// FUN_0042A230
f32 Y_Misc_GetSmapEnemyCellOffsetX(f32 cellSize, s8 enemySlot)
{
    RwV3d position = K_FldFrame_CtlGetPos(gFldUnitsEc[enemySlot].resrc->collisCtlTask);
    f32 cellOrigin;
    f32 offsetInCell;

    cellOrigin = (f32)K_FldFrame_CtlGetXGrid(gFldUnitsEc[enemySlot].resrc->collisCtlTask) * 800.0f - 400.0f;
    offsetInCell = position.x - cellOrigin;
    return Y_SmapProject(cellSize, offsetInCell);
}

// FUN_0042A310
f32 Y_Misc_GetSmapEnemyCellOffsetZ(f32 cellSize, s8 enemySlot)
{
    RwV3d position = K_FldFrame_CtlGetPos(gFldUnitsEc[enemySlot].resrc->collisCtlTask);
    f32 cellOrigin;
    f32 offsetInCell;

    cellOrigin = (f32)K_FldFrame_CtlGetZGrid(gFldUnitsEc[enemySlot].resrc->collisCtlTask) * 800.0f - 400.0f;
    offsetInCell = position.z - cellOrigin;
    return Y_SmapProject(cellSize, offsetInCell);
}

// FUN_0042A3F0
f32 Y_Misc_GetSmapPosCellOffsetXExact(f32 cellSize, const RwV3d *worldPosition)
{
    RwV3d pos;
    f32 cellOrigin;
    f32 offsetInCell;

    pos = *worldPosition;
    cellOrigin = (f32)smapWorldToColumn(pos) * 800.0f - 400.0f;
    offsetInCell = pos.x - cellOrigin;
    return Y_SmapProject(cellSize, offsetInCell);
}

// FUN_0042A4A0
f32 Y_Misc_GetSmapPosCellOffsetZExact(f32 cellSize, const RwV3d *worldPosition)
{
    RwV3d pos;
    f32 cellOrigin;
    f32 offsetInCell;

    pos = *worldPosition;
    cellOrigin = (f32)smapWorldToRow(pos) * 800.0f - 400.0f;
    offsetInCell = pos.z - cellOrigin;
    return Y_SmapProject(cellSize, offsetInCell);
}
#pragma pop

/* Mark the dungeon cell a party member stands in and its connected neighbours as discovered on the mini map. Sets
 * sSmapMarkedCells (the 16x16 table of cells the map has shown) for the unit's cell (or the anchor cell of a
 * 2-wide room) and for each neighbour behind an open connection bit; a follower (slot != 0) also requests the
 * find-escape and find-stair reports, once each (gYSmapEscapeFound / gYSmapStairsFound). */
// FUN_0042A550
void Y_Misc_RevealSmapCells(KwlnTask *task, s32 slot, s8 column, s8 row)
{
    YSmapDrawWork *work;
    s32 index;

    work = task->workData;
    index = Y_Misc_GetSmapRoomAnchor(column, row) & 0xff;
    if (index == 0) {
        index = 1;
        sSmapMarkedCells[row * 0x10 + column] = 1;
    } else {
        sSmapMarkedCells[index] = 1;
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_RIGHT) {
        index = Y_Misc_GetSmapRoomAnchor(column + 1, row) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[row * 0x10 + column + 1] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_LEFT) {
        index = Y_Misc_GetSmapRoomAnchor(column - 1, row) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[row * 0x10 + column - 1] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_UP) {
        index = Y_Misc_GetSmapRoomAnchor(column, row - 1) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[(row - 1) * 0x10 + column] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_DOWN) {
        index = Y_Misc_GetSmapRoomAnchor(column, row + 1) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[(row + 1) * 0x10 + column] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if ((s8)slot != 0) {
        if ((s8)Y_Misc_IsFollowerPaused(slot) == 0) {
            if (Y_Misc_GetUnitThinkMode(&gFldUnitsPc[(s8)slot]) != Y_FOLLOWER_MODE_FOLLOW && gYSmapEscapeFound == 0 &&
                sSmapMarkedCells[work->teleportRow * 0x10 + work->teleportColumn] == 1) {
                Y_StParts_RequestReportFindEscape(slot);
                gYSmapEscapeFound = 1;
            }
            if (gYSmapStairsFound == 0) {
                if (work->stairsEntranceColumn == K_FldFrame_CtlGetXGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask) &&
                    work->stairsEntranceRow == K_FldFrame_CtlGetZGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask)) {
                    if (Y_Misc_IsFollowerFree(slot) == 1) {
                        if (Y_Misc_GetUnitThinkMode(&gFldUnitsPc[(s8)slot]) != Y_FOLLOWER_MODE_FOLLOW) {
                            Y_StParts_RequestReportFindStair(slot);
                        }
                        gYSmapStairsFound = 1;
                    }
                } else if (K_Field_Get()->dungeonCells[K_FldFrame_CtlGetZGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask)]
                                                      [K_FldFrame_CtlGetXGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask)].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                    gYSmapStairsFound = 1;
                }
            }
        }
    } else if (Y_Misc_IsAnyFollowerPaused() == 0 && gYSmapEscapeFound == 0 &&
               sSmapMarkedCells[work->teleportRow * 0x10 + work->teleportColumn] == 1) {
        gYSmapEscapeFound = 1;
    }
}

/* Y_Misc_RequestSmapFloorFiles picks the map section of a floor (major id 31.., minor id) and requests the texture of every
   section of the same category; returns how many were requested. */
#pragma push
/* measured: Y_Misc_RequestSmapFloorFiles 39 edit instructions -> 0.  opt_loop_invariants on with the plain `sSmapFloors[mapIndex]`
   at every use (122 edit instructions without it: the scaled index is formed once in the first loop's preheader, after
   `j = 0`, 0x0042aaac, and added index first); opt_lifetimes on with one counter for both section loops (24 without
   it: the second loop's counter is coloured ahead of the hoisted index, $s1/$s2). */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Request the texture files smap/sNNN_NNN.tmx of the floor's map sections (all sections of the same category as
 * the section that matches the major and minor field id); returns how many were requested, 0 when the field has no
 * entry. */
// FUN_0042AA40
s8 Y_Misc_RequestSmapFloorFiles(KwlnTask* task, s32 id, s32 minorId)
{
    YSmapDrawWork* work;
    s8 mapIndex;
    s32 i;
    s32 j;
    s32 count;
    s8 category;

    work = task->workData;
    mapIndex = id - 0x1f;
    for (i = 0; i < 10; i++) {
        work->slot[i] = -1;
    }
    work->selected = -1;
    for (j = 0; j < sSmapFloors[mapIndex].count; j++) {
        if (id == sSmapFloors[mapIndex].entry[j].primary &&
            minorId == sSmapFloors[mapIndex].entry[j].secondary) {
            work->selected = j;
        }
    }
    if (work->selected != -1) {
        category = sSmapFloors[mapIndex].entry[work->selected].category;
    } else {
        return 0;
    }
    for (j = 0, count = 0; j < sSmapFloors[mapIndex].count; j++) {
        if (category == sSmapFloors[mapIndex].entry[j].category) {
            for (i = 0; i < 0xff; i++) {
                sSmapFloorFilePath[i] = 0;
            }
            work->slot[count] = j;
            sprintf(sSmapFloorFilePath, "smap/s%03d_%03d.tmx", id, sSmapFloors[mapIndex].entry[j].secondary);
            work->cdvd[count] = H_Cdvd_Request(sSmapFloorFilePath, 0);
            count++;
        }
    }
    return count;
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop
/* Y_Misc_LoadSmapFloorTextures reads the textures Y_Misc_RequestSmapFloorFiles requested: the sections of the selected one's category, in order. */
#pragma push
/* measured: Y_Misc_LoadSmapFloorTextures 31 edit instructions without opt_loop_invariants, 0 with (the scaled floor index is formed in
   the loop's preheader).  Written like Y_Misc_RequestSmapFloorFiles, with the plain `sSmapFloors[mapIndex]` at every use; the earlier
   body reached the same bytes through three integer pointer sums. */
#pragma opt_loop_invariants on
// FUN_0042AC60
void Y_Misc_LoadSmapFloorTextures(KwlnTask* task, s32 id, s32 minorId)
{
    YSmapDrawWork* work;
    s8 mapIndex;
    s32 i;
    s32 j;
    s32 count;
    s8 category;

    work = task->workData;
    mapIndex = id - 0x1f;
    category = sSmapFloors[mapIndex].entry[work->selected].category;
    for (j = 0, count = 0; j < sSmapFloors[mapIndex].count; j++) {
        if (category == sSmapFloors[mapIndex].entry[j].category) {
            for (i = 0; i < 0xff; i++) {
                sSmapFloorTexturePath[i] = 0;
            }
            sprintf(sSmapFloorTexturePath, "smap/s%03d_%03d", id, sSmapFloors[mapIndex].entry[j].secondary);
            work->texture[count] = RwTextureRead(sSmapFloorTexturePath, 0);
            count++;
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

static const RwV3d sSmapRotationAxis = { 0.0f, 1.0f, 0.0f };
/* The party and enemy arrow drawers rotate about their own copy of the same axis (retail 006B44D0 / 006B44E0, one per drawer). */
static const RwV3d sSmapPartyArrowAxis = { 0.0f, 1.0f, 0.0f };
static const RwV3d sSmapEnemyArrowAxis = { 0.0f, 1.0f, 0.0f };

#pragma push
/* measured: Y_Misc_UpdateSmapFloorTilePositions edit instructions 1 -> 0 with opt_loop_invariants on (hoists the projection out of the tile loop). The centre is initialised
 * from the call (call temporary, then copy), which keeps the snapshot without the propagation / constant-pull pragmas an earlier form needed. */
#pragma opt_loop_invariants on
/* Scroll the fixed-floor map sprites so the hero's position stays at the centre of the map window. Rotates (hero
 * or fixed position - unk_ba4) by the floor entry's cursorRotation. */
// FUN_0042ADB0
void Y_Misc_UpdateSmapFloorTilePositions(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    YajimaVec2 projected;
    RwV3d center = K_FldFrame_CtlGetPos(gFldUnitsPc[FLDUNIT_PC_HERO].resrc->collisCtlTask);
    RwV3d axis;
    RwV3d delta;
    RwV3d transformed;
    RwMatrix *matrix;
    s32 i;
    s16 selected;
    f32 x;
    f32 y;

    axis = sSmapRotationAxis;
    if (work->useFixedPosition == 1) {
        center = work->position;
    }
    matrix = RwMatrixCreate();
    RwMatrixSetIdentity(matrix);
    RwMatrixRotate(matrix, &axis,
                   sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation,
                   rwCOMBINEPOSTCONCAT);
    delta.x = work->focusPosition.x - center.x;
    delta.y = work->focusPosition.y - center.y;
    delta.z = work->focusPosition.z - center.z;
    RwV3dTransformPoint(&transformed, &delta, matrix);
    selected = work->selected;
    x = (63.0f - (2.25f * ((work->focusPosition.x - transformed.x) -
                             sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].originX)) / 100.0f) -
        sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].textureX;
    y = (63.0f - (2.25f * ((work->focusPosition.z - transformed.z) -
                             sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].originZ)) / 100.0f) -
        sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].textureY;
    for (i = 0; i < work->count; i++) {
        YSpriteWork *sprite;

        projected.x = work->tileOffset[i].x + x;
        projected.y = work->tileOffset[i].y + y;
        sprite = work->tile[0][i].task->workData;
        sprite->position = projected;
    }
    RwMatrixDestroy(matrix);
}
#pragma pop

#pragma push
/* measured: Y_Misc_DrawSmapFloorPartyArrows edit instructions 106 -> 0 with opt_loop_invariants on (the centre z is held across the party loop). */
#pragma opt_loop_invariants on
/* Draw the party member arrows on the fixed-floor mini map. For follower slots 1..3 (active) builds a rotation by
 * the floor entry's cursorRotation, converts the member's position to map pixels (2.25 / 100 per unit). */
// FUN_0042B050
void Y_Misc_DrawSmapFloorPartyArrows(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    RwV3d center = K_FldFrame_CtlGetPos(gFldUnitsPc[FLDUNIT_PC_HERO].resrc->collisCtlTask);
    RwV3d position;
    RwV3d axis;
    RwV3d delta;
    YajimaVec2 offset;
    s32 i;
    RwMatrix *matrix;
    MaestroRenderNode *sprite;
    f32 baseX;
    f32 baseY;

    axis = sSmapPartyArrowAxis;
    if (work->useFixedPosition == 1) {
        center = work->position;
    }
    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            matrix = RwMatrixCreate();
            RwMatrixSetIdentity(matrix);
            position = K_FldFrame_CtlGetPos(gFldUnitsPc[i].resrc->collisCtlTask);
            RwMatrixRotate(matrix, &axis, sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation,
                           rwCOMBINEPOSTCONCAT);
            offset.x = work->focusPosition.x - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originX - position.x);
            offset.y = work->focusPosition.z - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originZ - position.z);
            offset.x = (2.25f * offset.x) / 100.0f;
            offset.y = (2.25f * offset.y) / 100.0f;
            baseX = 63.0f - (2.25f * offset.x) / 100.0f;
            baseY = 63.0f - (2.25f * offset.y) / 100.0f;
            delta.x = position.x - center.x;
            delta.z = position.z - center.z;
            delta.x = (2.25f * delta.x) / 100.0f;
            delta.z = (2.25f * delta.z) / 100.0f;
            delta.y = 0.0f;
            RwV3dTransformPoint(&delta, &delta, matrix);
            sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 7);
            sprite->depth = 2.0f;
            sprite->x = (delta.x + (work->scroll.x + baseX)) - campD8GetSpriteWidth(sprite) / 2.0f;
            sprite->y = (delta.z + (work->scroll.y + baseY)) - campD8GetSpriteHeight(sprite) / 2.0f;
            sprite->alphaCutoff = 0xff;
            if (work->scroll.x < 8.0f + ((delta.x + (work->scroll.x + baseX)) - campD8GetSpriteWidth(sprite) / 2.0f)) {
                if (work->scroll.y < 8.0f + ((delta.z + (work->scroll.y + baseY)) - campD8GetSpriteHeight(sprite) / 2.0f)) {
                    if (!(126.0f + work->scroll.x <= 12.0f + ((delta.x + (work->scroll.x + baseX)) - campD8GetSpriteWidth(sprite) / 2.0f))) {
                        if (!(126.0f + work->scroll.y <= 12.0f + ((delta.z + (work->scroll.y + baseY)) - campD8GetSpriteHeight(sprite) / 2.0f))) {
                            sprite->alphaCutoff = 0;
                        }
                    }
                }
            }
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            RwMatrixDestroy(matrix);
        }
    }
}
#pragma pop

#pragma push
/* measured: Y_Misc_DrawSmapFloorEnemyArrows edit instructions 106 -> 0 with opt_loop_invariants on (as Y_Misc_DrawSmapFloorPartyArrows). */
#pragma opt_loop_invariants on
/* Draw the enemy marks on the fixed-floor mini map. */
// FUN_0042B540
void Y_Misc_DrawSmapFloorEnemyArrows(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    RwV3d center = K_FldFrame_CtlGetPos(gFldUnitsPc[FLDUNIT_PC_HERO].resrc->collisCtlTask);
    RwV3d position;
    RwV3d axis;
    RwV3d delta;
    YajimaVec2 offset;
    s32 i;
    RwMatrix *matrix;
    MaestroRenderNode *sprite;
    f32 baseX;
    f32 baseY;

    axis = sSmapEnemyArrowAxis;
    if (work->useFixedPosition == 1) {
        center = work->position;
    }
    for (i = 0; i < FLDUNIT_EC_MAX; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
            matrix = RwMatrixCreate();
            RwMatrixSetIdentity(matrix);
            position = K_FldFrame_CtlGetPos(gFldUnitsEc[i].resrc->collisCtlTask);
            RwMatrixRotate(matrix, &axis, sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation,
                           rwCOMBINEPOSTCONCAT);
            offset.x = work->focusPosition.x - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originX - position.x);
            offset.y = work->focusPosition.z - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originZ - position.z);
            offset.x = (2.25f * offset.x) / 100.0f;
            offset.y = (2.25f * offset.y) / 100.0f;
            baseX = 63.0f - (2.25f * offset.x) / 100.0f;
            baseY = 63.0f - (2.25f * offset.y) / 100.0f;
            delta.x = position.x - center.x;
            delta.z = position.z - center.z;
            delta.x = (2.25f * delta.x) / 100.0f;
            delta.z = (2.25f * delta.z) / 100.0f;
            delta.y = 0.0f;
            RwV3dTransformPoint(&delta, &delta, matrix);
            sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
            sprite->depth = 2.0f;
            sprite->x = (delta.x + (work->scroll.x + baseX)) - campD8GetSpriteWidth(sprite) / 2.0f;
            sprite->y = (delta.z + (work->scroll.y + baseY)) - campD8GetSpriteHeight(sprite) / 2.0f;
            sprite->alphaCutoff = 0xff;
            if (work->scroll.x < 8.0f + ((delta.x + (work->scroll.x + baseX)) - campD8GetSpriteWidth(sprite) / 2.0f)) {
                if (work->scroll.y < 8.0f + ((delta.z + (work->scroll.y + baseY)) - campD8GetSpriteHeight(sprite) / 2.0f)) {
                    if (!(126.0f + work->scroll.x <= 12.0f + ((delta.x + (work->scroll.x + baseX)) - campD8GetSpriteWidth(sprite) / 2.0f))) {
                        if (!(126.0f + work->scroll.y <= 12.0f + ((delta.z + (work->scroll.y + baseY)) - campD8GetSpriteHeight(sprite) / 2.0f))) {
                            sprite->alphaCutoff = 0;
                        }
                    }
                }
            }
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            RwMatrixDestroy(matrix);
        }
    }
}
#pragma pop

// FUN_0042BA30


s32 Y_Misc_IsSmapDrawReady(void)



{

  return gSmapDrawReady == 1;

}

/* Y_Misc_CreateSmapFloorTileSprites creates the sprites of the floor overlay: one per texture, placed at the map scroll plus the floor
   entry's texture offset. */
#pragma push
/* measured: Y_Misc_CreateSmapFloorTileSprites 67 edit instructions without opt_loop_invariants, 0 with (`work + i * 8` is formed once per
   pass, base first, and serves the tile offset and the tile, 0x0042ba88).  The four colour bytes are one assignment:
   retail stores a, g, b, r in that order inside the loop (0x0042bb44); four statements are hoisted out of it behind a
   count test (96 edit instructions), as y_stparts.c's colour fills are written. */
#pragma opt_loop_invariants on
// FUN_0042BA50
void Y_Misc_CreateSmapFloorTileSprites(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    YSpriteRect rect;
    RwRGBA color;
    s32 i;

    for (i = 0; i < work->count; i++) {
        work->tileOffset[i].x = work->scroll.x + sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].textureX;
        work->tileOffset[i].y = work->scroll.y + sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].textureY;
        rect.height = work->texture[i]->raster->height;
        rect.width = work->texture[i]->raster->width;
        color.r = color.b = color.g = color.a = 0xff;
        work->tile[0][i].task = Y_Misc_CreateTmxDispExSizedProcTask(task, work->texture[i], work->tileOffset[i], color, 5.0f,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].width,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].height,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].width / (f32)rect.width,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].height / (f32)rect.height,
                                             &rect);
    }
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
/* Keep common dimensions and hoist the visible flag (nd 9 -> 0). */
#pragma opt_common_subs on
#pragma opt_loop_invariants on
/* Create the hero cursor of the fixed-floor mini map and place the section sprites. Creates the hero's cursor
 * (Y_StParts_CreateSmapSymbolDirpTask 32x32), gives it the floor selection and the cursorRotation (Y_StParts_SetIconUnused012c /
 * Y_StParts_SetIconRotation), zeroes unk_ba4. */
// FUN_0042BC10
void Y_Misc_CreateSmapFloorCursor(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    YajimaVec2 offset;
    s32 i;

    if (gFldUnitsPc[FLDUNIT_PC_HERO].genusBase != NULL) {
        if (work->cursorTask != NULL) {
            work->cursorTask = NULL;
        }
        offset = Y_Misc_GetCenteredOffset(0, 0x7e, 0x7e, 0x20, 0x20);
        work->cursorPos.x = work->scroll.x + offset.x;
        work->cursorPos.y = work->scroll.y + offset.y;
        work->cursorTask = Y_StParts_CreateSmapSymbolDirpTask(task, work->cursorPos.x, work->cursorPos.y, 0x20, 0x20, 1.0f);
        Y_StParts_SetIconUnused012c(work->cursorTask, work->selected);
        Y_StParts_SetIconUnused0130(work->cursorTask, work->scroll);
        Y_StParts_SetIconRotation(work->cursorTask, sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation);
        work->focusPosition.x = 0.0f;
        work->focusPosition.z = 0.0f;
        Y_Misc_UpdateSmapFloorTilePositions(task);
        for (i = 0; i < work->count; i++) {
            YSmapTile *tile = &work->tile[0][i];
            ((YSpriteWork *)tile->task->workData)->hidden = 1;
        }
    }
}
#pragma pop

/* Y_Misc_CreateSmapCellTileSprites creates the tile sprite of every placed dungeon cell of the 16x16 mini map. */
#pragma push
/* measured: Y_Misc_CreateSmapCellTileSprites 42 edit instructions -> 15 with opt_loop_invariants on, no `tile` pointer local (the tile is
   spelled `work->tile[row][column]` at each use) and `column` declared before `row`; 15 -> 0 with opt_dead_assignments off
   and the cell address the original takes without using it (below).  Without that pragma the assignment is removed
   before the index temporaries are placed (15 edits), and a bare `K_Field_Get();` statement measures 15 either way. */
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
// FUN_0042BD80
void Y_Misc_CreateSmapCellTileSprites(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    s32 column;
    s32 row;
    FieldDungeonCell *cell;

    for (row = 0; row < 0x10; row++) {
        for (column = 0; column < 0x10; column++) {
            if (K_Field_Get()->dungeonCells[row][column].occupied == 1) {
                if (K_Field_Get()->dungeonCells[row][column].placed == 1) {
                    if (work->tile[row][column].task != NULL) {
                        work->tile[row][column].task = NULL;
                    }
                    /* Unused in the original; retail keeps the call and its index: the K_Field_Get() call whose result
                       is dropped at 0x0042be44, and `column << 4` formed for it in a new register just before
                       (0x0042be40), which the pattern test and both arms then share. */
                    cell = &K_Field_Get()->dungeonCells[row][column];
                    if (K_Field_Get()->dungeonCells[row][column].patternId < DUNGEON_CELL_PATTERN_FIRST_2X2) {
                        work->tile[row][column].task = Y_Misc_CreateTmxDispProcTask(task, gSmapTexture[K_Field_Get()->dungeonCells[row][column].patternId],
                                                  K_Field_Get()->dungeonCells[row][column].patternId,
                                                  K_Field_Get()->dungeonCells[row][column].direction, 0.625f, 0.625f);
                    } else {
                        work->tile[row][column].task = Y_Misc_CreateTmxDispProcTask(task, gSmapTexture[K_Field_Get()->dungeonCells[row][column].patternId],
                                                  K_Field_Get()->dungeonCells[row][column].patternId,
                                                  K_Field_Get()->dungeonCells[row][column].direction, 0.59375f, 0.59375f);
                    }
                    ((YSpriteWork *)work->tile[row][column].task->workData)->hidden = 1;
                    work->tile[row][column].unused0004 = 0;
                }
            }
        }
    }
}
#pragma opt_loop_invariants reset
#pragma opt_dead_assignments reset
#pragma pop

// FUN_0042BFD0
void Y_Misc_CreateSmapCursor(KwlnTask *task)
{
    YSmapDrawWork *work;
    YajimaVec2 offset;
    s32 ready;

    work = task->workData;
    ready = K_FldUnit_HasResources(&gFldUnitsPc[FLDUNIT_PC_HERO]);
    if (ready) {
        if (work->cursorTask != NULL) {
            work->cursorTask = NULL;
        }
        offset = Y_Misc_GetCenteredOffset(0, 0x7e, 0x7e, 0x20, 0x20);
        work->cursorPos.x = work->scroll.x + offset.x;
        work->cursorPos.y = work->scroll.y + offset.y;
        work->cursorTask = Y_StParts_CreateSmapSymbolDirpTask(task, work->cursorPos.x, work->cursorPos.y, 0x20, 0x20, 1.0f);
    }
}

#pragma push
/* measured: Y_Misc_DrawSmapPartySymbol edit instructions 18 -> 0 with opt_lifetimes on (the sprite and position pointers take the retail registers). */
#pragma opt_lifetimes on
/* Draw one party member's arrow (or, while poisoned, a pulsing poison symbol) on the cell of the generated-floor
 * mini map. When party member `slot` stands in cell (column,row): computes its map position from the cell origin
 * (x,y), the cell shifts and the scroll, clips it to the 126-pixel window (partyShown[slot-1] = 1), then draws the
 * arrow (sprite 7), or sprites 9 and 0xa while the member is poisoned. */
// FUN_0042C0A0
void Y_Misc_DrawSmapPartySymbol(KwlnTask *task, s8 slot, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    MaestroRenderNode *sprite;
    f32 pulse;

    if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1 && column == K_FldFrame_CtlGetXGrid(gFldUnitsPc[slot].resrc->collisCtlTask) &&
        row == K_FldFrame_CtlGetZGrid(gFldUnitsPc[slot].resrc->collisCtlTask)) {
        if (work->useFixedPosition == 0) {
            work->partyPos[slot - 1].x = (f32)(work->scale / 2) +
                       (((work->scroll.x + (f32)(work->scale * x) - Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, slot) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0))) -
                        (f32)(work->scale * 2)) - 8.0f;
            work->partyPos[slot - 1].y = (f32)(work->scale / 2) +
                       (((work->scroll.y + (f32)(work->scale * y) - Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, slot) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0))) -
                        (f32)(work->scale * 2)) - 8.0f;
        } else {
            work->partyPos[slot - 1].x = (f32)(work->scale / 2) +
                       (((work->scroll.x + (f32)(work->scale * x) - Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, slot) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position))) -
                        (f32)(work->scale * 2)) - 8.0f;
            work->partyPos[slot - 1].y = (f32)(work->scale / 2) +
                       (((work->scroll.y + (f32)(work->scale * y) - Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, slot) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position))) -
                        (f32)(work->scale * 2)) - 8.0f;
        }
        if (work->scroll.x < 8.0f + work->partyPos[slot - 1].x) {
            if (work->scroll.y < 8.0f + work->partyPos[slot - 1].y) {
                if (!(126.0f + work->scroll.x <= 12.0f + work->partyPos[slot - 1].x) &&
                    !(126.0f + work->scroll.y <= 12.0f + work->partyPos[slot - 1].y)) {
                    work->partyShown[slot - 1] = 1;
                    if (datGetBadStatusNoDown(gFldUnitsPc[slot].charId) & UNIT_BADSTATUS_POISON) {
                        pulse = sinf(sPartyPulseScaleRate * (f32)work->slotTimer[slot - 1]) * -128.0f + 128.0f;
                        work->slotTimer[slot - 1]++;
                        if (work->slotTimer[slot - 1] > 0x28) {
                            work->slotTimer[slot - 1] = 0;
                        }
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xa);
                        sprite->depth = 3.0f;
                        sprite->x = 3.0f + work->partyPos[slot - 1].x;
                        sprite->y = 3.0f + work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = (u8)pulse;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 8);
                        sprite->depth = 2.0f;
                        sprite->x = work->partyPos[slot - 1].x;
                        sprite->y = work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = 0;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    } else if (datGetBadStatusNoDown(gFldUnitsPc[slot].charId) & UNIT_BADSTATUS_DEAD) {
                        pulse = sinf(sPartyPulseScaleRate * (f32)work->slotTimer[slot - 1]) * -128.0f + 128.0f;
                        work->slotTimer[slot - 1]++;
                        if (work->slotTimer[slot - 1] > 0x28) {
                            work->slotTimer[slot - 1] = 0;
                        }
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xa);
                        sprite->depth = 3.0f;
                        sprite->x = 3.0f + work->partyPos[slot - 1].x;
                        sprite->y = 3.0f + work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = (u8)pulse;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 9);
                        sprite->depth = 2.0f;
                        sprite->x = work->partyPos[slot - 1].x;
                        sprite->y = work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = 0;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    } else {
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 7);
                        sprite->depth = 2.0f;
                        sprite->x = work->partyPos[slot - 1].x;
                        sprite->y = work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = 0;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    }
                }
            }
        }
    }
}
#pragma pop


void Y_Misc_DrawSmapPartySparkle(f32 unusedNominalSize, YajimaVec2 position, s32 x, s32 y, s32 frame);

#pragma push
/* Keep the party position and strip bound outside the pulse loop. */
#pragma opt_loop_invariants on
/* Draw the five twinkling marks around a follower's mini map symbol while that follower is fighting a Shadow on
 * its own: for each follower slot whose symbol is visible (partyShown) and Y_Misc_IsFollowerInSoloBattle(slot + 1)
 * == 1 (mode 5 with the battle task running): five strips per slot. */
// FUN_0042CD80
void Y_Misc_DrawSmapPartySparkles(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    s32 slot;
    s32 sparkleIndex;

    for (slot = 0; slot < 3; slot++) {
        if (work->partyShown[slot] == 1 && Y_Misc_IsFollowerInSoloBattle(slot + 1) == 1) {
            for (sparkleIndex = slot * 5; sparkleIndex < (slot + 1) * 5; sparkleIndex++) {
                s8 *frameCounter = &work->counter[sparkleIndex];
                s16 *y = &work->offsetY[sparkleIndex];
                s16 *x = &work->offsetX[sparkleIndex];
                s8 *delayCounter;

                Y_Misc_DrawSmapPartySparkle(8.0f, work->partyPos[slot], (s8)*x, (s8)*y, *frameCounter);
                delayCounter = &work->delay[sparkleIndex];
                if (*delayCounter <= 0) {
                    work->counter[sparkleIndex]++;
                    if (work->counter[sparkleIndex] > 20) {
                        *x = 8.0f - (f32)(RpRandom() & 0xf);
                        *y = 8.0f - (f32)(RpRandom() & 0xf);
                        *frameCounter = 0;
                        *delayCounter = 4;
                    }
                } else {
                    (*delayCounter)--;
                }
            }
        }
    }
}
#pragma pop

/* measured: Y_Misc_DrawSmapEnemySymbols edit instructions 262 -> 0 with opt_loop_invariants on (the unit pointer, resource pointer and entry base stay in registers). */
#pragma opt_loop_invariants on
/* Draw the enemy marks of one cell of the generated-floor mini map. For each active gFldUnitsEc[i] standing in
 * cell (column,row): map position from the cell shifts, within 2000 units of the hero
 * (K_FldEvent_AreUnitsWithinDist) draws sprite 0xb of gSmapMiniMapSprites (pulsing alpha when enemyKind == 4). */
// FUN_0042CFC0
void Y_Misc_DrawSmapEnemySymbols(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    s32 i;
    FldUnit *unit;
    MaestroRenderNode *sprite;
    f32 pulse;

    for (i = 0; i < FLDUNIT_EC_MAX; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1 && column == K_FldFrame_CtlGetXGrid(gFldUnitsEc[i].resrc->collisCtlTask) &&
            row == K_FldFrame_CtlGetZGrid(gFldUnitsEc[i].resrc->collisCtlTask)) {
            if (work->useFixedPosition == 0) {
                work->enemyPos[i].x = (f32)(work->scale / 2) +
                           (((work->scroll.x + (f32)(work->scale * x) - Y_Misc_GetSmapEnemyCellOffsetX((f32)work->scale, i) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0))) -
                            (f32)(work->scale * 2)) - 8.0f;
                work->enemyPos[i].y = (f32)(work->scale / 2) +
                           (((work->scroll.y + (f32)(work->scale * y) - Y_Misc_GetSmapEnemyCellOffsetZ((f32)work->scale, i) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0))) -
                            (f32)(work->scale * 2)) - 8.0f;
            } else {
                work->enemyPos[i].x = (f32)(work->scale / 2) +
                           (((work->scroll.x + (f32)(work->scale * x) - Y_Misc_GetSmapEnemyCellOffsetX((f32)work->scale, i) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position))) -
                            (f32)(work->scale * 2)) - 8.0f;
                work->enemyPos[i].y = (f32)(work->scale / 2) +
                           (((work->scroll.y + (f32)(work->scale * y) - Y_Misc_GetSmapEnemyCellOffsetZ((f32)work->scale, i) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position))) -
                            (f32)(work->scale * 2)) - 8.0f;
            }
            unit = &gFldUnitsEc[i];
            if (K_FldEvent_AreUnitsWithinDist(unit, &gFldUnitsPc[0], 2000.0f) == 1) {
                if (unit->enemyKind == FLDENEMY_KIND_REAPER) {
                    pulse = sinf(sPartyPulseShadeRate * (f32)work->enemyPulseFrame) * -100.0f + 100.0f;
                    work->enemyPulseFrame++;
                    if (work->enemyPulseFrame > 0x14) {
                        work->enemyPulseFrame = 0;
                    }
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
                    sprite->depth = 2.0f;
                    sprite->x = work->enemyPos[i].x;
                    sprite->y = work->enemyPos[i].y;
                    sprite->alphaCutoff = (u8)pulse;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                } else {
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
                    sprite->depth = 2.0f;
                    sprite->x = work->enemyPos[i].x;
                    sprite->y = work->enemyPos[i].y;
                    sprite->alphaCutoff = 0;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                }
            } else if (gFldUnitsEc[i].resrc != NULL) {
                work->enemyPos[i].x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0) - Y_Misc_GetSmapEnemyCellOffsetX((f32)work->scale, i)))) - (f32)(work->scale * 2);
                work->enemyPos[i].y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0) - Y_Misc_GetSmapEnemyCellOffsetZ((f32)work->scale, i)))) - (f32)(work->scale * 2);
                gUnitCtlState[i] = 0;
            }
        }
    }
}
#pragma opt_loop_invariants reset

#pragma push
/* measured: Y_Misc_DrawSmapMarkers edit instructions 263 -> 0 with opt_loop_invariants on (the cell pointer and the sign-extended column/row are hoisted);
 * the screen position stays one YajimaVec2 so both floats take the retail registers. */
#pragma opt_loop_invariants on
/* Draw the script-placed markers (Y_Misc_ScrCmd_SET_SMAP_MARKER) that lie in one cell of the mini map. For the 8
 * gSmapMarkers (written by script command 415): when a marker lies in the cell, switch on its kind: 1 sprite 7, 2
 * sprite 0xb when within 2000 units of the hero, 3 sprite 0xc, 4 sprite 5 (3 and 4 only visible once
 * sSmapMarkedCells has the cell). */
// FUN_0042DD90
void Y_Misc_DrawSmapMarkers(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    s32 i;
    MaestroRenderNode *sprite;
    YajimaVec2 screen;
    RwV3d delta;

    for (i = 0; i < 8; i++) {
        if (gSmapMarkers[i].active != 0) {
            if (column == smapWorldToColumn(gSmapMarkers[i].position) && row == smapWorldToRow(gSmapMarkers[i].position)) {
                if (work->useFixedPosition == 0) {
                    screen.x = (f32)(work->scale / 2) +
                              (((work->scroll.x + (f32)(work->scale * x) - Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gSmapMarkers[i].position) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0))) -
                               (f32)(work->scale * 2)) - 8.0f;
                    screen.y = (f32)(work->scale / 2) +
                              (((work->scroll.y + (f32)(work->scale * y) - Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gSmapMarkers[i].position) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0))) -
                               (f32)(work->scale * 2)) - 8.0f;
                } else {
                    screen.x = (f32)(work->scale / 2) +
                              (((work->scroll.x + (f32)(work->scale * x) - Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gSmapMarkers[i].position) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position))) -
                               (f32)(work->scale * 2)) - 8.0f;
                    screen.y = (f32)(work->scale / 2) +
                              (((work->scroll.y + (f32)(work->scale * y) - Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gSmapMarkers[i].position) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position))) -
                               (f32)(work->scale * 2)) - 8.0f;
                }
                switch (gSmapMarkers[i].active) {
                case 1:
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 7);
                    sprite->depth = 2.0f;
                    sprite->x = screen.x;
                    sprite->y = screen.y;
                    sprite->alphaCutoff = 0xff;
                    if (work->scroll.x < 8.0f + screen.x) {
                        if (work->scroll.y < 8.0f + screen.y) {
                            if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                sprite->alphaCutoff = 0;
                            }
                        }
                    }
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    break;
                case 2:
                    delta.x = gSmapMarkers[i].position.x - K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask).x;
                    delta.y = gSmapMarkers[i].position.y - K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask).y;
                    delta.z = gSmapMarkers[i].position.z - K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask).z;
                    if (RwV3dLength(&delta) < 2000.0f) {
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
                        sprite->depth = 2.0f;
                        sprite->x = screen.x;
                        sprite->y = screen.y;
                        sprite->alphaCutoff = 0xff;
                        if (work->scroll.x < 8.0f + screen.x) {
                            if (work->scroll.y < 8.0f + screen.y) {
                                if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                    sprite->alphaCutoff = 0;
                                }
                            }
                        }
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    }
                    break;
                case 3:
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xc);
                    sprite->depth = 3.0f;
                    sprite->x = screen.x;
                    sprite->y = screen.y;
                    sprite->alphaCutoff = 0xff;
                    if (work->scroll.x < 8.0f + screen.x) {
                        if (work->scroll.y < 8.0f + screen.y) {
                            if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                if ((Y_Misc_GetSmapRoomAnchor(column, row) & 0xff) == 0) {
                                    if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                        sprite->alphaCutoff = 0;
                                    }
                                } else if (sSmapMarkedCells[Y_Misc_GetSmapRoomAnchor(column, row) & 0xff] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            }
                        }
                    }
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    break;
                case 4:
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 5);
                    sprite->depth = 3.0f;
                    sprite->x = screen.x;
                    sprite->y = screen.y;
                    sprite->alphaCutoff = 0xff;
                    if (work->scroll.x < 8.0f + screen.x) {
                        if (work->scroll.y < 8.0f + screen.y) {
                            if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                if ((Y_Misc_GetSmapRoomAnchor(column, row) & 0xff) == 0) {
                                    if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                        sprite->alphaCutoff = 0;
                                    }
                                } else if (sSmapMarkedCells[Y_Misc_GetSmapRoomAnchor(column, row) & 0xff] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            }
                        }
                    }
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    break;
                }
            }
        }
    }
}
#pragma pop

/* measured: Y_Misc_DrawSmapObjects edit instructions 246 -> 0 with opt_loop_invariants on (the cell pointer and the sign-extended column/row are hoisted). */
#pragma opt_loop_invariants on
/* Draw the field objects (chests etc.) that lie in one cell of the mini map. For gFldObjects[0..32) that are
 * active and whose spawn position (vec100) lies in the cell: draws sprite 0xc centred at the cell shifts, visible
 * once the cell is marked in sSmapMarkedCells. */
// FUN_0042EA60
void Y_Misc_DrawSmapObjects(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    s32 i;
    MaestroRenderNode *sprite;

    for (i = 0; i < 0x20; i++) {
        if (gFldObjects[i].active != 0) {
            if (column == smapWorldToColumn(gFldObjects[i].spawn.vec100) && row == smapWorldToRow(gFldObjects[i].spawn.vec100)) {
                sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xc);
                if (work->useFixedPosition == 0) {
                    work->objectPos[i].x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0)) -
                                 Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteWidth(sprite) / 2.0f;
                    work->objectPos[i].y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0)) -
                                 Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteHeight(sprite) / 2.0f;
                } else {
                    work->objectPos[i].x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position)) -
                                 Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteWidth(sprite) / 2.0f;
                    work->objectPos[i].y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position)) -
                                 Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteHeight(sprite) / 2.0f;
                }
                sprite->depth = 3.0f;
                sprite->x = work->objectPos[i].x;
                sprite->y = work->objectPos[i].y;
                sprite->alphaCutoff = 0xff;
                if (work->scroll.x < 8.0f + work->objectPos[i].x) {
                    if (work->scroll.y < 8.0f + work->objectPos[i].y) {
                        if (!(126.0f + work->scroll.x <= 12.0f + work->objectPos[i].x) &&
                            !(126.0f + work->scroll.y <= 12.0f + work->objectPos[i].y)) {
                            if ((Y_Misc_GetSmapRoomAnchor(column, row) & 0xff) == 0) {
                                if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            } else if (sSmapMarkedCells[Y_Misc_GetSmapRoomAnchor(column, row) & 0xff] == 1) {
                                sprite->alphaCutoff = 0;
                            }
                        }
                    }
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        }
    }
}
#pragma opt_loop_invariants reset

/* Draw the Tartarus teleport pad (gFldDungeonTeleport) on the mini map when it is in this cell. When
 * gFldDungeonTeleport.state == 1 and its spawn position (vec100) lies in the cell: draws sprite 5 at the cell
 * shifts into markerPos, visible once the cell is marked. */
// FUN_0042F440
void Y_Misc_DrawSmapTeleportMarker(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    MaestroRenderNode *sprite;

    if (gFldDungeonTeleport.state == 1) {
        if (column == smapWorldToColumn(gFldDungeonTeleport.spawn.vec100) && row == smapWorldToRow(gFldDungeonTeleport.spawn.vec100)) {
            {
                sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 5);
                if (work->useFixedPosition == 0) {
                    work->markerPos.x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPartyCellOffsetX((f32)work->scale, 0)) -
                                 Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteWidth(sprite) / 2.0f;
                    work->markerPos.y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPartyCellOffsetZ((f32)work->scale, 0)) -
                                 Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteHeight(sprite) / 2.0f;
                } else {
                    work->markerPos.x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + Y_Misc_GetSmapPosCellOffsetX((f32)work->scale, &work->position)) -
                                 Y_Misc_GetSmapPosCellOffsetXExact((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteWidth(sprite) / 2.0f;
                    work->markerPos.y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + Y_Misc_GetSmapPosCellOffsetZ((f32)work->scale, &work->position)) -
                                 Y_Misc_GetSmapPosCellOffsetZExact((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               campD8GetSpriteHeight(sprite) / 2.0f;
                }
                sprite->depth = 3.0f;
                sprite->x = work->markerPos.x;
                sprite->y = work->markerPos.y;
                sprite->alphaCutoff = 0xff;
                if (work->scroll.x < 8.0f + work->markerPos.x) {
                    if (work->scroll.y < 8.0f + work->markerPos.y) {
                        if (!(126.0f + work->scroll.x <= 12.0f + work->markerPos.x) &&
                            !(126.0f + work->scroll.y <= 12.0f + work->markerPos.y)) {
                            if ((Y_Misc_GetSmapRoomAnchor(column, row) & 0xff) == 0) {
                                if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            } else if (sSmapMarkedCells[Y_Misc_GetSmapRoomAnchor(column, row) & 0xff] == 1) {
                                sprite->alphaCutoff = 0;
                            }
                        }
                    }
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        }
    }
}

/* measured: Y_Misc_FindSmapStairsEntrance nd 40 -> 0 with opt_loop_invariants on (the row/column offsets move out of the cell walks). */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: 'Entrance': returns the marker position of the first corridor cell next to the stairs block (retail leaves it uninitialised if none); it also stores startColumn/startRow/startPos, which the name omits
// FUN_0042FD80
RwV3d Y_Misc_FindSmapStairsEntrance(KwlnTask *task)
{
    YSmapDrawWork *work;
    s32 column;
    s32 row;
    s32 stairsBlockColumn;
    s32 stairsBlockRow;
    s32 x;
    s32 y;
    YajimaVec3 position;

    /* Retail never initialises startColumn/startRow (no dungeon cell is guaranteed to be the start) or the vector
     * it copies out when no corridor leaves the start block: both are read as left in registers / stack. */
    work = task->workData;
    for (row = 0; row < 0x10; row++) {
        for (column = 0; column < 0x10; column++) {
            if (K_Field_Get()->dungeonCells[row][column].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                if (K_Field_Get()->dungeonCells[row][column].placed == 1) {
                    stairsBlockColumn = column;
                    stairsBlockRow = row;
                }
            }
        }
    }
    work->startColumn = stairsBlockColumn;
    work->startRow = stairsBlockRow;
    work->startPos.x = (f32)stairsBlockColumn * 800.0f;
    work->startPos.y = (f32)stairsBlockRow * 800.0f;
    for (x = stairsBlockColumn; x < stairsBlockColumn + 2; x++) {
        for (y = stairsBlockRow; y < stairsBlockRow + 2; y++) {
            if ((K_Field_Get()->dungeonCells[y][x].connections & DUNGEON_CELL_OPEN_UP) != 0 &&
                K_Field_Get()->dungeonCells[y - 1][x].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x, y - 1);
            }
            if ((K_Field_Get()->dungeonCells[y][x].connections & DUNGEON_CELL_OPEN_LEFT) != 0 &&
                K_Field_Get()->dungeonCells[y][x - 1].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x - 1, y);
            }
            if ((K_Field_Get()->dungeonCells[y][x].connections & DUNGEON_CELL_OPEN_DOWN) != 0 &&
                K_Field_Get()->dungeonCells[y + 1][x].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x, y + 1);
            }
            if ((K_Field_Get()->dungeonCells[y][x].connections & DUNGEON_CELL_OPEN_RIGHT) != 0 &&
                K_Field_Get()->dungeonCells[y][x + 1].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x + 1, y);
            }
        }
    }
    return position;
}
#pragma pop




#ifndef SQRT
#define SQRT(x) sqrtf(x)
#endif













// FUN_00430060
void *Y_Misc_UpdateStaireDispProcTask(KwlnTask *task)
{
    YMarkWork *work;
    MaestroRenderNode *sprite;

    work = task->workData;
    if (work->shown == 0) {
        return KWLNTASK_CONTINUE;
    }
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 4);
    work->width = (s32)campD8GetSpriteWidth(sprite);
    work->height = (s32)campD8GetSpriteHeight(sprite);
    sprite->depth = 4.0f;
    sprite->x = (f32)work->x;
    sprite->y = (f32)work->y;
    sprite->alphaCutoff = 0;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    return KWLNTASK_CONTINUE;
}

// FUN_00430150
void Y_Misc_DestroyStaireDispProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_00430180
KwlnTask *Y_Misc_CreateStaireDispProcTask(KwlnTask *parent)
{
    YMarkWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YMarkWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_staire_disp_proc", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_9, Y_Misc_UpdateStaireDispProcTask, Y_Misc_DestroyStaireDispProcTask, work);
    work->y = 0;
    work->x = 0;
    work->scale = 1.0f;
    work->shown = 0;
    return task;
}

// FUN_00430220
void Y_Misc_SetStaireDispPosition(KwlnTask *task, YajimaVec2 screenPosition)
{
    YMarkWork *work;

    work = task->workData;
    work->x = (s16)(s32)screenPosition.x;
    work->y = (s16)(s32)screenPosition.y;
    work->shown = 1;
}

// Provisional name: only the copy of YMarkWork.box (boxX/boxY/width/height) is certain; the caller names it 'tint'
// FUN_00430270
void Y_Misc_GetStaireDispBox(RwV4d *outBox, KwlnTask *task)
{
    *outBox = ((YMarkWork *)task->workData)->box;
}

// FUN_004302A0
void Y_Misc_HideStaireDisp(KwlnTask *task)
{
    ((YMarkWork *)task->workData)->shown = 0;
}

/* Load the mini map resources synchronously: the sprite set smap/i_mini_map01.spr, the nine tile textures
 * smap/smap0..8.tmx and the backdrop smap/symbol/smap_p.tmx. */
// FUN_004302B0
void Y_Misc_LoadSmapTextures(void)
{
    HCdvd* file;

    file = H_Cdvd_Request("smap/i_mini_map01.spr", 0);
    H_Cdvd_ReadSync(file);
    gSmapMiniMapSprites = campD8LoadSpritePack("smap/i_mini_map01.spr");
    do {
        campD8UpdateSpritePacks();
    } while ((campD8IsSpritePackLoaded((void *)gSmapMiniMapSprites) != 0) ^ 1);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap0.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[0] = RwTextureRead("smap/smap0.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap1.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[1] = RwTextureRead("smap/smap1.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap2.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[2] = RwTextureRead("smap/smap2.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap3.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[3] = RwTextureRead("smap/smap3.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap4.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[4] = RwTextureRead("smap/smap4.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap5.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[5] = RwTextureRead("smap/smap5.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap6.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[6] = RwTextureRead("smap/smap6.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap7.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[7] = RwTextureRead("smap/smap7.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap8.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[8] = RwTextureRead("smap/smap8.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/symbol/smap_p.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapBackdropTexture = RwTextureRead("smap/symbol/smap_p.tmx", 0);
    H_Cdvd_Destroy(file);
}

/* Create the four corner sprites of the mini map window. On the YMarkerWork of the task: four campD8 sprites
 * (gSmapMiniMapSprites 0..3) at (7,227), (95,227), (7,313), (95,313) depth 50, alphaCutoff 0xff: the four corners
 * of the map window. */
// FUN_00430630
void Y_Misc_CreateSmapCornerSprites(KwlnTask *task)
{
    YMarkerWork *work;
    MaestroRenderNode *sprite;

    work = task->workData;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0);
    work->sprite[0] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[0]->x = 7.0f;
    work->sprite[0]->y = 227.0f;
    work->sprite[0]->depth = 50.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 1);
    work->sprite[1] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[1]->x = 95.0f;
    work->sprite[1]->y = 227.0f;
    work->sprite[1]->depth = 50.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 2);
    work->sprite[2] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[2]->x = 7.0f;
    work->sprite[2]->y = 313.0f;
    work->sprite[2]->depth = 50.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 3);
    work->sprite[3] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[3]->x = 95.0f;
    work->sprite[3]->y = 313.0f;
    work->sprite[3]->depth = 50.0f;
}

#pragma push
/* The sole retail caller supplies 8.0f in f12; this routine uses the sprite's own dimensions. */
/* Draw one pulsing sparkle sprite of a follower report effect on the mini map. */
// FUN_00430780
void Y_Misc_DrawSmapPartySparkle(f32 unusedNominalSize, YajimaVec2 position, s32 x, s32 y, s32 frame)
{
    f32 scale;
    f32 intensity;
    f32 center;
    f32 extent;
    f32 fixedScale;
    MaestroRenderNode* sprite;
    const YajimaVec2* origin;

    scale = sinf(sPartyPulseScaleRate * (f32)frame) * 0.5f + 0.5f;
    intensity = sinf(sPartyPulseShadeRate * (f32)frame) * -255.0f + 255.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 13);
    sprite->depth = 1.0f;
    origin = &position;
    extent = campD8GetSpriteWidth(sprite) / 2.0f;
    center = (0.0f + origin->x) - scale * extent;
    center += campD8GetSpriteWidth(sprite) / 4.0f;
    sprite->x = (f32)x + center;
    extent = campD8GetSpriteHeight(sprite) / 2.0f;
    center = (0.0f + origin->y) - scale * extent;
    center += campD8GetSpriteHeight(sprite) / 4.0f;
    sprite->y = (f32)y + center;
    sprite->alphaCutoff = (u8)intensity;
    fixedScale = 4096.0f * scale;
    sprite->xScale = (u16)fixedScale;
    sprite->yScale = (u16)fixedScale;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

#pragma opt_loop_invariants on
// FUN_00430A40
void Y_Misc_ResetSmapPartySparkles(char slot)
{
    Field *field;
    YSmapDrawWork *work;
    s16 *offsetX;
    s16 *offsetY;
    s32 i;

    field = K_Field_Get();
    work = field->mapTask->workData;
    for (i = 0; i < 5; i++) {
        work->delay[(slot - 1) * 5 + i] = i << 2;
        work->counter[(slot - 1) * 5 + i] = 0;
        offsetX = &work->offsetX[(slot - 1) * 5 + i];
        *offsetX = (s16)(8.0f - (f32)(RpRandom() & 0xf));
        offsetY = &work->offsetY[(slot - 1) * 5 + i];
        *offsetY = (s16)(8.0f - (f32)(RpRandom() & 0xf));
    }
}

#pragma opt_loop_invariants off
/* Update callback of the 'y_smap mask draw' task: in state 0 builds the four border boxes (y_boxfill tasks, black,
 * depth 1) around the 126-pixel map window, in the small layout or in the full-screen layout (`wide`). */
// FUN_00430BB0
void* Y_Misc_UpdateSmapMaskDrawTask(KwlnTask* task)
{
    YMapFrameWork *work;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (work->wide == 0) {
            work->sprite[0] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[0].x = work->origin.x;
            work->position[0].y = work->origin.y - 76.0f;
            work->rect[0].width = 0xd3;
            work->rect[0].height = 0x4c;
            Y_Misc_SetBoxfillRect(work->sprite[0], work->position[0], work->rect[0]);
            Y_Misc_SetBoxfillColor(work->sprite[0], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[0], 1);
            work->sprite[1] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[1].x = work->origin.x - 76.0f;
            work->position[1].y = work->origin.y - 76.0f;
            work->rect[1].width = 0x4c;
            work->rect[1].height = 0xca;
            Y_Misc_SetBoxfillRect(work->sprite[1], work->position[1], work->rect[1]);
            Y_Misc_SetBoxfillColor(work->sprite[1], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[1], 1);
            work->sprite[2] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[2].x = work->origin.x - 76.0f;
            work->position[2].y = work->origin.y + 126.0f;
            work->rect[2].width = 0xca;
            work->rect[2].height = 0x4c;
            Y_Misc_SetBoxfillRect(work->sprite[2], work->position[2], work->rect[2]);
            Y_Misc_SetBoxfillColor(work->sprite[2], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[2], 1);
            work->sprite[3] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[3].x = work->origin.x + 126.0f;
            work->position[3].y = work->origin.y;
            work->rect[3].width = 0x55;
            work->rect[3].height = 0xca;
            Y_Misc_SetBoxfillRect(work->sprite[3], work->position[3], work->rect[3]);
            Y_Misc_SetBoxfillColor(work->sprite[3], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[3], 1);
        } else {
            work->sprite[0] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[0].x = work->origin.x;
            work->position[0].y = 0.0f;
            work->rect[0].width = 0x140;
            work->rect[0].height = (s32)work->origin.y;
            Y_Misc_SetBoxfillRect(work->sprite[0], work->position[0], work->rect[0]);
            Y_Misc_SetBoxfillColor(work->sprite[0], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[0], 1);
            work->sprite[1] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[1].x = work->origin.x - 76.0f;
            work->position[1].y = 0.0f;
            work->rect[1].width = 0x4c;
            work->rect[1].height = (s32)(work->origin.y + 126.0f);
            Y_Misc_SetBoxfillRect(work->sprite[1], work->position[1], work->rect[1]);
            Y_Misc_SetBoxfillColor(work->sprite[1], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[1], 1);
            work->sprite[2] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[2].x = work->origin.x - 76.0f;
            work->position[2].y = work->origin.y + 126.0f;
            work->rect[2].width = 0xca;
            work->rect[2].height = 0x4c;
            Y_Misc_SetBoxfillRect(work->sprite[2], work->position[2], work->rect[2]);
            Y_Misc_SetBoxfillColor(work->sprite[2], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[2], 1);
            work->sprite[3] = Y_Misc_CreateBoxfillProcTask(task, work->origin, Y_BOXFILL_SMAP_MASK);
            work->position[3].x = work->origin.x + 126.0f;
            work->position[3].y = work->origin.y;
            work->rect[3].width = 0x140;
            work->rect[3].height = 0xca;
            Y_Misc_SetBoxfillRect(work->sprite[3], work->position[3], work->rect[3]);
            Y_Misc_SetBoxfillColor(work->sprite[3], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[3], 1);
        }
        work->state = 1;
        break;
    case 1:
    case 2:
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_004310E0
void Y_Misc_DestroySmapMaskDrawTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_00431110
KwlnTask *Y_Misc_CreateSmapMaskDrawTask(KwlnTask *parent, YajimaVec2 position, s8 arg, u8 flag)
{
    YMarkerWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YMarkerWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, "y_smap mask draw ", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10, Y_Misc_UpdateSmapMaskDrawTask, Y_Misc_DestroySmapMaskDrawTask, work);
        work->state = 0;
        *(YajimaVec2 *)work->position = position;
        work->unused007c = arg / 2;
        work->wide = flag;
    }
    return task;
}

// FUN_004311F0

void smapCellToWorld(YVec3f *output, u32 column, u32 row)
{
    YVec3f vector;

    vector.y = 0.0f;
    vector.x = 800.0f * (f32)column;
    vector.z = 800.0f * (f32)row;
    *output = vector;
}

#pragma pop
void* Y_Misc_UpdateNpcThinkProcTask(KwlnTask* task);
/* Update callback of the 'npc think proc' task: one per follower (party slots 1..3). Returns while the unit is
 * missing or paused or has no HP, runs a requested report script, an aid or a revive approach first, then switches
 * on the think mode: 0 start, 1 follow (Y_Misc_UpdateFollowerFollowMode), 2 explore
 * (Y_Misc_UpdateFollowerExploreMode), 5 solo battle (Y_Misc_UpdateFollowerSoloBattleMode), 6 inactive. */
// FUN_004312B0
void* Y_Misc_UpdateNpcThinkProcTask(KwlnTask* task)
{
    YUnitWork* work;
    RwV3d position;

    work = task->workData;
    if (Y_UnitRow_IsActive(&gFldUnitsPc[work->unitIndex]) == 0) {
        return 0;
    }
    if (work->paused == 1) {
        return 0;
    }
    if ((u16)Y_Misc_GetFieldUnitHp((char)work->unitIndex) <= 0) {
        work->mode = Y_FOLLOWER_MODE_INACTIVE;
        return 0;
    }
    if (work->scriptRequested == 1) {
        Y_Misc_UpdateFollowerReport(task);
        return 0;
    }
    if (work->aidActive == 1) {
        Y_Misc_UpdateFollowerAid(task);
        return 0;
    }
    if (work->reviveApproachActive == 1) {
        Y_Misc_UpdateFollowerReviveApproach(task);
        return 0;
    }
    switch (work->mode) {
    case Y_FOLLOWER_MODE_INIT:
        position = FUN_004311f0(K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) & 0xff,
                                K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) & 0xff);
        work->position = position;
        work->mapX = smapWorldToColumn(work->position);
        work->mapY = smapWorldToRow(work->position);
        work->savedX = work->mapX;
        work->savedY = work->mapY;
        if (gYFollowersDispersed == 0) {
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_FOLLOW);
            work->dispersed = 0;
        } else if (gYFollowersDispersed == 1) {
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_EXPLORE);
            work->dispersed = 1;
        } else if (gYFollowersDispersed == 2) {
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_FOLLOW);
            work->dispersed = 0;
        }
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_INACTIVE);
        }
        break;
    case Y_FOLLOWER_MODE_FOLLOW:
        Y_Misc_UpdateFollowerFollowMode(task);
        work->dispersed = 0;
        break;
    case Y_FOLLOWER_MODE_EXPLORE:
        Y_Misc_UpdateFollowerExploreMode(task);
        work->dispersed = 1;
        break;
    case Y_FOLLOWER_MODE_SOLO_BATTLE:
        Y_Misc_UpdateFollowerSoloBattleMode(task);
        break;
    case Y_FOLLOWER_MODE_INACTIVE:
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 0) {
            if (gYFollowersDispersed == 0) {
                Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_FOLLOW);
            } else {
                Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_EXPLORE);
            }
        }
        break;
    }
    return 0;
}

// FUN_00431630
void Y_Misc_DestroyNpcThinkProcTask(KwlnTask *task)
{
    gUnitSlotFlag[((YUnitWork *)task->workData)->unitIndex] = 0;
    RwFree(task->workData);
}

/* Create a follower's 'npc think proc' task (priority 10): stores the hero model and the member's model, the party
 * slot, the initial search policy phase (slot 1..3 -> 0..2), the saved mode and paused byte from FldUnitSavedState
 * and the default combat order gYFollowerCombatOrder. */
// FUN_00431670
KwlnTask* Y_Misc_CreateNpcThinkProcTask(KwlnTask* parent, s8 slot, FldUnit* fieldUnit)
{
    KwlnTask* task;
    YNpcThinkWork* work;
    s8 initialMode;
    u16 resId;

    work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "npc think proc", Y_Misc_UpdateNpcThinkProcTask, Y_Misc_DestroyNpcThinkProcTask, work);
    work->heroModel = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
    resId = RESRC_MAKE_TYPEID(slot, RESRC_TYPE_MODELCHAR);
    work->mainModel = (ResrcModelChar*)MT_Scene_GetRes(resId);
    work->state = 0;
    work->followState = 0;
    work->exploreState = 0;
    work->mode = Y_FOLLOWER_MODE_INIT;
    work->unitIndex = slot;
    work->body = fieldUnit;
    switch (slot) {
    case 1:
        work->phase = 0;
        break;
    case 2:
        work->phase = 1;
        break;
    case 3:
        work->phase = 2;
        break;
    }
    work->direction = Y_DIR_UP;
    work->unused0107 = 0;
    work->unused0108 = 0;
    work->dispersed = 0;
    gUnitSlotFlag[work->unitIndex] = 0;
    work->paused = 0;
    work->combatOrder = gYFollowerCombatOrder;
    work->scriptRequested = 0;
    work->aidActive = 0;
    work->cureWaitFrames = 0;
    initialMode = gFldUnitsPc[slot].savedState.mode;
    if (initialMode != 0) {
        work->mode = initialMode;
        if (gYFollowersDispersed == 0) {
            work->dispersed = 0;
        } else if (gYFollowersDispersed == 1) {
            work->dispersed = 1;
        } else if (gYFollowersDispersed == 2) {
            work->dispersed = 0;
        }
    }
    if (gFldUnitsPc[slot].savedState.paused == 1) {
        work->paused = 1;
    }
    return task;
}

/* Count a follower's visit to its current dungeon cell and report when the cell has been visited often enough to
 * change the search. */
// Provisional name: the return value (1 on every 5th/9th visit of a pattern-3/1 cell, 3rd/4th for unit 2) has no settled meaning; 'Count' covers only the visit counter | runev1 run, still open: what the caller does with a 1 (a repeated visit)
// FUN_00431880
u32 Y_Misc_CountFollowerCellVisit(KwlnTask *task)
{
    YUnitWork *work;
    s32 y;
    s32 x;
    u8 visitsHere;
    u8 *visit;

    work = task->workData;
    work->mapX = smapWorldToColumn(work->position);
    work->mapY = smapWorldToRow(work->position);
    work->savedX = work->mapX;
    work->savedY = work->mapY;
    work->visit[work->mapY * 0x10 + work->mapX]++;
    if (work->unitIndex != 2) {
        y = work->mapY;
        x = work->mapX;
        visitsHere = work->visit[work->mapY * 0x10 + work->mapX];
        if (visitsHere % 5 == 0) {
            if (K_Field_Get()->dungeonCells[y][x].patternId == DUNGEON_CELL_PATTERN_FOUR_WAY) {
                return 1;
            }
        }
        if (work->visit[y * 0x10 + x] % 9 == 0) {
            if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId == 1) {
                return 1;
            }
        }
    } else {
        y = work->mapY;
        x = work->mapX;
        visitsHere = work->visit[work->mapY * 0x10 + work->mapX];
        if (visitsHere % 3 == 0) {
            if (K_Field_Get()->dungeonCells[y][x].patternId == DUNGEON_CELL_PATTERN_FOUR_WAY) {
                return 1;
            }
        }
        if (work->visit[y * 0x10 + x] % 4 == 0) {
            if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId == 1) {
                return 1;
            }
        }
    }
    return 0;
}

/* Next direction of a follower exploring with the left-hand rule (left, straight, right, back). For the current
 * direction (1 up, 2 left, 3 down, 4 right: connection bits 1, 2, 4, 8) it tries left turn, straight, right turn,
 * back in that order and returns the first open direction, moving savedX / savedY into that neighbour cell and
 * calling Y_Misc_FlipFollowerHandAfterRoomSteps. */
// FUN_00431AA0
u32 Y_Misc_PickFollowerDirectionLeftHand(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case Y_DIR_UP:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        break;
    case Y_DIR_LEFT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        break;
    case Y_DIR_DOWN:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        break;
    case Y_DIR_RIGHT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        break;
    }
    return 0;
}

/* Next direction of a follower exploring with the right-hand rule. */
// FUN_00432050
u32 Y_Misc_PickFollowerDirectionRightHand(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case Y_DIR_UP:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        break;
    case Y_DIR_LEFT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        break;
    case Y_DIR_DOWN:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        break;
    case Y_DIR_RIGHT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerHandAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        break;
    }
    return 0;
}

/* Next direction of a follower that keeps going straight and prefers right turns. Order straight, right turn, left
 * turn, back (heading 1: 1, 4, 2, 3), calls Y_Misc_FlipFollowerStraightSideAfterRoomSteps after each step; used for phase 2 (follower 3). */
// FUN_00432600
u32 Y_Misc_PickFollowerDirectionStraightThenRight(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case Y_DIR_UP:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        break;
    case Y_DIR_LEFT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        break;
    case Y_DIR_DOWN:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        break;
    case Y_DIR_RIGHT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        break;
    }
    return 0;
}

/* Next direction of a follower that keeps going straight and prefers left turns. Order straight, left turn, right
 * turn, back (heading 1: 1, 2, 4, 3), Y_Misc_FlipFollowerStraightSideAfterRoomSteps after each step. */
// FUN_00432BB0
u32 Y_Misc_PickFollowerDirectionStraightThenLeft(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case Y_DIR_UP:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        break;
    case Y_DIR_LEFT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        break;
    case Y_DIR_DOWN:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        break;
    case Y_DIR_RIGHT:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            work->savedX += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_RIGHT;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
            work->savedY -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_UP;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
            work->savedY += 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_DOWN;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
            work->savedX -= 1;
            Y_Misc_FlipFollowerStraightSideAfterRoomSteps(task);
            return Y_DIR_LEFT;
        }
        break;
    }
    return 0;
}

#pragma push
/* Removing this loses Y_Misc_FindFollowerUnvisitedDirection (MATCH nd0 -> MISMATCH nd123) - measured. */
#pragma opt_common_subs off
// FUN_00433160
u32 Y_Misc_FindFollowerUnvisitedDirection(KwlnTask *task)
{
    YUnitWork *work;
    u32 result;
    s32 row;
    s32 column;

    work = task->workData;
    result = 0;
    row = work->mapY;
    column = work->mapX;
    /* Check the neighboring cells in order, stopping at the first open passage. */
    do {
        if (work->visit[column + row * 0x10 + 1] == 0 &&
            (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
            result = Y_DIR_RIGHT;
        } else {
            if (work->visit[column + row * 0x10 - 1] == 0) {
                row = work->mapY;
                column = work->mapX;
                if ((K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
                    result = Y_DIR_LEFT;
                    break;
                }
            }
            if (work->visit[column + row * 0x10 - 0x10] == 0) {
                row = work->mapY;
                column = work->mapX;
                if ((K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_UP) != 0) {
                    result = Y_DIR_UP;
                    break;
                }
            }
            if (work->visit[column + row * 0x10 + 0x10] == 0 &&
                (K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
                result = Y_DIR_DOWN;
            }
        }
    } while (0);
    return result;
}

#pragma pop

// FUN_00433810
u32 Y_Misc_GetSmapRoomAnchor(s8 x, s8 y)
{
    u32 anchor;

    anchor = 0;
    if (K_Field_Get()->dungeonCells[y][x].width == 2) {
        if (K_Field_Get()->dungeonCells[y][x].placed == 1) {
            anchor = (x + y * 0x10) & 0xff;
        } else if (K_Field_Get()->dungeonCells[y - 1][x].placed == 1 &&
                   K_Field_Get()->dungeonCells[y - 1][x].width == 2) {
            anchor = (x + (y - 1) * 0x10) & 0xff;
        } else if (K_Field_Get()->dungeonCells[y][x - 1].placed == 1 &&
                   K_Field_Get()->dungeonCells[y][x - 1].width == 2) {
            anchor = (x - 1 + y * 0x10) & 0xff;
        } else if (K_Field_Get()->dungeonCells[y - 1][x - 1].placed == 1 &&
                   K_Field_Get()->dungeonCells[y - 1][x - 1].width == 2) {
            anchor = (x - 1 + (y - 1) * 0x10) & 0xff;
        }
    }
    return anchor;
}

// Provisional name: 'Hand': phase 0/1 = left/right hand rule is the earlier lane's reading of what the phase field selects
// FUN_004332F0
void Y_Misc_FlipFollowerHandAfterRoomSteps(KwlnTask *task)
{
    YUnitWork *work;
    s32 cellPattern;

    work = task->workData;
    if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].width == 2) {
        cellPattern = K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId;
        if (cellPattern == K_Field_Get()->dungeonCells[work->savedY][work->savedX].patternId) {
            work->stepCount++;
            if (work->stepCount > 8) {
                work->phase ^= 1;
                work->stepCount = 0;
            }
        } else {
            work->stepCount = 0;
        }
    }
}

// Provisional name: 'StraightSide': phase 2/3 = straight-then-right / straight-then-left is a reading of the phase field
// FUN_004333D0
void Y_Misc_FlipFollowerStraightSideAfterRoomSteps(KwlnTask *task)
{
    YUnitWork *work;
    s32 cellPattern;

    work = task->workData;
    if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].width == 2) {
        cellPattern = K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId;
        if (cellPattern == K_Field_Get()->dungeonCells[work->savedY][work->savedX].patternId) {
            work->stepCount++;
            if (work->stepCount > 8) {
                if (work->phase == Y_EXPLORE_STRAIGHT_THEN_RIGHT) {
                    work->phase = 3;
                } else {
                    work->phase = 2;
                }
                work->stepCount = 0;
            }
        } else {
            work->stepCount = 0;
        }
    }
}

/* When the follower stands in a 2-wide room, adds one visit to the other three cells of that 2x2 room in its visit[] map (the four cases cover
 * which corner of the room it stands in). */
// FUN_004334D0
void Y_Misc_MarkFollowerRoomVisited(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].width == 2) {
        if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].placed == 1) {
            work->visit[work->savedY * 0x10 + work->savedX + 0x1]++;
            work->visit[work->savedY * 0x10 + work->savedX + 0x10]++;
            work->visit[work->savedY * 0x10 + work->savedX + 0x11]++;
        } else {
            if (K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX].placed == 1 &&
                K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX].width == 2) {
                work->visit[work->savedY * 0x10 + work->savedX + 0x1]++;
                work->visit[work->savedY * 0x10 + work->savedX - 0x10]++;
                work->visit[work->savedY * 0x10 + work->savedX - 0xf]++;
            } else {
                if (K_Field_Get()->dungeonCells[work->mapY][work->mapX - 1].placed == 1 &&
                    K_Field_Get()->dungeonCells[work->mapY][work->mapX - 1].width == 2) {
                    work->visit[work->savedY * 0x10 + work->savedX - 0x1]++;
                    work->visit[work->savedY * 0x10 + work->savedX + 0x10]++;
                    work->visit[work->savedY * 0x10 + work->savedX + 0xf]++;
                } else {
                    if (K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX - 1].placed == 1 &&
                        K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX - 1].width == 2) {
                        work->visit[work->savedY * 0x10 + work->savedX - 0x1]++;
                        work->visit[work->savedY * 0x10 + work->savedX - 0x10]++;
                        work->visit[work->savedY * 0x10 + work->savedX - 0x11]++;
                    }
                }
            }
        }
    }
}


/* Retail inlines a four-times-used cell test that keeps its compare of patternId == 4 although both arms yield 0: a plain if/else, a ternary or a
 * local assignment is folded away (edit instructions 127), only a switch survives (measured). */
#pragma push
#pragma auto_inline on
/* The cell test of the four probes below.  Both results are 0 in retail, and the compare survives (`bne` over the first
   `daddu $v0,$zero,$zero` at 0x00433aa8): an early `return 0` for the stairs pattern and an int result that is still 0 at
   the end.  With two literal returns, a ternary or an s8 result b210 folds the test away (173 instead of 260 instructions);
   a switch keeps it with the branch sense reversed (4 edit instructions). */
static s8 Y_NpcCellBlocked(u8 column, u8 row)
{
    s32 result = 0;

    if (K_Field_Get()->dungeonCells[row][column].patternId == DUNGEON_CELL_PATTERN_EXIT) {
        return 0;
    }
    return result;
}

/* Direction of the least visited open neighbour cell for a follower. Among the open neighbours (connection bits 1,
 * 2, 8, 4) picks the direction with the lowest visit[] value (ties go to the later one), skipping cells whose
 * patternId is 4 (Y_NpcCellBlocked), stores it in direction and returns it. */
// Provisional name: 'LeastVisited' (visit[] is a visit counter, ties to the later direction) in the explore order case 4; never ran
// FUN_004339D0
s32 Y_Misc_PickFollowerLeastVisitedDirection(KwlnTask *task)
{
    YUnitWork *work;
    s16 lowestVisitCount;
    s32 result;

    work = task->workData;
    lowestVisitCount = work->visit[work->mapY * 0x10 + work->mapX];
    result = 0;
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_UP) != 0) {
        if (lowestVisitCount >= work->visit[work->mapX + work->mapY * 0x10 - 0x10]) {
            work->savedY--;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                lowestVisitCount = work->visit[work->mapX + work->mapY * 0x10 - 0x10];
                result = 1;
                work->direction = Y_DIR_UP;
            }
            work->savedY++;
        }
    }
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_LEFT) != 0) {
        if (lowestVisitCount >= work->visit[work->mapX + work->mapY * 0x10 - 1]) {
            work->savedX--;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                lowestVisitCount = work->visit[work->mapX + work->mapY * 0x10 - 1];
                result = 2;
                work->direction = Y_DIR_LEFT;
            }
            work->savedX++;
        }
    }
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_RIGHT) != 0) {
        if (lowestVisitCount >= work->visit[work->mapX + work->mapY * 0x10 + 1]) {
            work->savedX++;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                lowestVisitCount = work->visit[work->mapX + work->mapY * 0x10 + 1];
                result = 4;
                work->direction = Y_DIR_RIGHT;
            }
            work->savedX--;
        }
    }
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & DUNGEON_CELL_OPEN_DOWN) != 0) {
        if (lowestVisitCount >= work->visit[work->mapX + work->mapY * 0x10 + 0x10]) {
            work->savedY++;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                result = 3;
                work->direction = Y_DIR_DOWN;
            }
            work->savedY--;
        }
    }
    return result;
}
#pragma pop



/* One expansion step of the follower's breadth-first path search over the dungeon cells. */
// FUN_00433DE0
s32 Y_Misc_ExpandFollowerPathSearch(KwlnTask *task)
{
    YUnitWork *work;
    u8 goalIndex;
    u8 index;

    work = task->workData;
    goalIndex = work->goalX + work->goalY * 0x10;
    if (work->savedX == 0 && work->savedY == 0) {
        work->state = 0x20;
        return 1;
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & DUNGEON_CELL_OPEN_UP) {
        index = work->savedX + (work->savedY - 1) * 0x10;
        if (work->path[index].prevX == 0 && work->path[index].prevY == 0) {
            work->path[index].prevX = work->savedX;
            work->path[index].prevY = work->savedY - 1;
            work->path[index].nextX = work->savedX;
            work->path[index].nextY = work->savedY;
            work->queue[work->stepCount] = index;
            work->stepCount++;
            if (work->path[index].prevX == work->goalX && work->path[index].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX;
                work->path[goalIndex].nextY = work->goalY + 1;
                return 2;
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & DUNGEON_CELL_OPEN_LEFT) {
        if (work->path[work->savedX - 1 + work->savedY * 0x10].prevX == 0 &&
            work->path[work->savedX - 1 + work->savedY * 0x10].prevY == 0) {
            work->path[work->savedX - 1 + work->savedY * 0x10].prevX = work->savedX - 1;
            work->path[work->savedX - 1 + work->savedY * 0x10].prevY = work->savedY;
            work->path[work->savedX - 1 + work->savedY * 0x10].nextX = work->savedX;
            work->path[work->savedX - 1 + work->savedY * 0x10].nextY = work->savedY;
            work->queue[work->stepCount] = work->savedX - 1 + work->savedY * 0x10;
            work->stepCount++;
            if (work->path[work->savedX - 1 + work->savedY * 0x10].prevX == work->goalX &&
                work->path[work->savedX - 1 + work->savedY * 0x10].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX + 1;
                work->path[goalIndex].nextY = work->goalY;
                return 2;
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & DUNGEON_CELL_OPEN_RIGHT) {
        if (work->path[work->savedX + 1 + work->savedY * 0x10].prevX == 0 &&
            work->path[work->savedX + 1 + work->savedY * 0x10].prevY == 0) {
            work->path[work->savedX + 1 + work->savedY * 0x10].prevX = work->savedX + 1;
            work->path[work->savedX + 1 + work->savedY * 0x10].prevY = work->savedY;
            work->path[work->savedX + 1 + work->savedY * 0x10].nextX = work->savedX;
            work->path[work->savedX + 1 + work->savedY * 0x10].nextY = work->savedY;
            work->queue[work->stepCount] = work->savedX + 1 + work->savedY * 0x10;
            work->stepCount++;
            if (work->path[work->savedX + 1 + work->savedY * 0x10].prevX == work->goalX &&
                work->path[work->savedX + 1 + work->savedY * 0x10].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX - 1;
                work->path[goalIndex].nextY = work->goalY;
                return 2;
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & DUNGEON_CELL_OPEN_DOWN) {
        if (work->path[work->savedX + (work->savedY + 1) * 0x10].prevX == 0 &&
            work->path[work->savedX + (work->savedY + 1) * 0x10].prevY == 0) {
            work->path[work->savedX + (work->savedY + 1) * 0x10].prevX = work->savedX;
            work->path[work->savedX + (work->savedY + 1) * 0x10].prevY = work->savedY + 1;
            work->path[work->savedX + (work->savedY + 1) * 0x10].nextX = work->savedX;
            work->path[work->savedX + (work->savedY + 1) * 0x10].nextY = work->savedY;
            work->queue[work->stepCount] = work->savedX + (work->savedY + 1) * 0x10;
            work->stepCount++;
            if (work->path[work->savedX + (work->savedY + 1) * 0x10].prevX == work->goalX &&
                work->path[work->savedX + (work->savedY + 1) * 0x10].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX;
                work->path[goalIndex].nextY = work->goalY - 1;
                return 2;
            }
        }
    }
    return 0;
}

#pragma push
#pragma opt_loop_invariants on
/* Build the follower's route (cell list) from the path search result. Clears route[], then walks path[] from the
 * goal cell back through the .next links until the destination is reached (at most 100 steps), writing the cells
 * into route[] and the step count into stepCount. */
// FUN_004343D0
void Y_Misc_BuildFollowerRoute(KwlnTask *task)
{
    YUnitWork *work;
    YPathPoint *point;
    YPathNode *node;
    YPathNode *next;
    s32 nextX;
    s32 nextY;
    s32 rowOffset;
    s32 routeComplete;
    s32 steps;
    s32 i;

    work = task->workData;
    routeComplete = 0;
    steps = 0;
    work->stepCount = 0;
    for (i = 0; i < 0x100; i++) {
        point = &work->route[i];
        point->x = 0;
        point->y = 0;
    }
    nextX = work->goalX;
    nextY = work->goalY;
    work->route[work->stepCount].x = nextX;
    work->route[work->stepCount].y = nextY;
    do {
        point = &work->route[work->stepCount];
        rowOffset = point->y * 0x10;
        node = &work->path[point->x + rowOffset];
        nextX = node->nextX;
        nextY = node->nextY;
        work->stepCount++;
        if (nextX == work->destX && nextY == work->destY) {
            routeComplete = 1;
        } else {
            next = &work->path[nextX + nextY * 0x10];
            work->route[work->stepCount].x = next->prevX;
            work->route[work->stepCount].y = next->prevY;
        }
        steps++;
        if (steps >= 100) {
            routeComplete = 1;
        }
    } while (routeComplete == 0);
}

#pragma pop
/* The sole retail caller (0x434824) prepares a0-a3 before f12. */
/* Point a follower should walk to to stand `distance` units from the target, offset sideways by its formation
 * slot. From the point `from`, steps towards `to` until `distance` away, then adds a sideways offset (cross
 * product with the up axis) by the formation slot gUnitSlotFlag[unitIndex]: 1 -> +20, 2 -> -40, 3 -> +60 units. */
// Provisional name: run (c4-blk 16 calls, c4-pty / c4-ord 2 + 2): output = to + unit(from - to) * distance (125.0; from-to lengths 213.7..5411.8) plus a sideways offset of exactly +20.0 world units and 0 along the line in every call (formation slot 1 only), as the body reads; the -40 and +60 offsets of slots 2 / 3 were not seen, so 'Formation' (slot-dependent offsets) is witnessed for one slot
// FUN_004344F0
void Y_Misc_ComputeFollowerFormationPoint(YVec3f* output, KwlnTask* task, YVec3f* from, YVec3f* to, f32 distance)
{
    char formationSlot;
    YUnitWork *work;
    f32 distanceToCover;
    YVec3f start;
    YVec3f end;
    YVec3f delta;
    YVec3f radial;
    YVec3f resultPoint;

    start = *from;
    end = *to;
    work = task->workData;
    {
        YVec3f axis = {0.0f, 1.0f, 0.0f};

        delta.x = start.x - end.x;
        delta.y = start.y - end.y;
        delta.z = start.z - end.z;
        distanceToCover = RwV3dNormalize(&delta, &delta) - distance;
        resultPoint.x = delta.x * distanceToCover;
        resultPoint.y = delta.y * distanceToCover;
        resultPoint.z = delta.z * distanceToCover;
        resultPoint.x = start.x - resultPoint.x;
        resultPoint.z = start.z - resultPoint.z;
        radial.x = start.x - resultPoint.x;
        radial.y = start.y - resultPoint.y;
        radial.z = start.z - resultPoint.z;
        RwV3dNormalize(&radial, &radial);
        delta.x = radial.y * axis.z - radial.z * axis.y;
        delta.y = radial.z * axis.x - radial.x * axis.z;
        delta.z = radial.x * axis.y - radial.y * axis.x;
        formationSlot = gUnitSlotFlag[work->unitIndex];
        switch (formationSlot) {
        case 1:
            radial.x = delta.x * 20.0f;
            radial.y = delta.y * 20.0f;
            radial.z = delta.z * 20.0f;
            break;
        case 2:
            radial.x = delta.x * -40.0f;
            radial.y = delta.y * -40.0f;
            radial.z = delta.z * -40.0f;
            break;
        case 3:
            radial.x = delta.x * 60.0f;
            radial.y = delta.y * 60.0f;
            radial.z = delta.z * 60.0f;
            break;
        default:
            break;
        }
        resultPoint.x = resultPoint.x + radial.x;
        resultPoint.y = resultPoint.y + radial.y;
        resultPoint.z = resultPoint.z + radial.z;
        *output = resultPoint;
    }
}

/* measured: Y_Misc_MoveFollowerTowardTarget nd 8 -> 0 with common-subexpression optimization. */
#pragma push
#pragma opt_common_subs on
// FUN_00434770
u32 Y_Misc_MoveFollowerTowardTarget(KwlnTask* task, f32 reach, f32 replanDistance, const YVec3f* targetPosition)
{
    YVec3f position;
    YVec3f delta;
    YVec3f result;
    YUnitWork* work;
    u32 arrived;
    f32 length;
    f32 duration;

    position = *targetPosition;
    work = task->workData;
    arrived = 0;
    position.y = 0.0f;
    work->goal.y = 0.0f;
    delta.x = position.x - work->goal.x;
    delta.y = position.y - work->goal.y;
    delta.z = position.z - work->goal.z;
    length = RwV3dNormalize(&delta, &delta);
    delta.y = 0.0f;
    if (!(length < replanDistance)) {
        Y_Misc_ComputeFollowerFormationPoint(&result, task, &work->goal, &position, reach);
        duration = K_VPad_GetMoveSpeed();
        K_FldFrame_AddMovePoint(work->body->moverTask, &result, duration);
        work->goal = result;
    } else {
        delta.x = position.x - mdlGetMatrix(work->mainModel->mdl)->pos.x;
        delta.y = position.y - mdlGetMatrix(work->mainModel->mdl)->pos.y;
        delta.z = position.z - mdlGetMatrix(work->mainModel->mdl)->pos.z;
        length = RwV3dNormalize(&delta, &delta);
        delta.y = 0.0f; /* Retail clears the projected Y at 0x4348dc. */
        if (length < reach) {
            arrived = 1;
        }
    }
    return arrived;
}
#pragma pop
#pragma opt_common_subs reset
/* Slots 1 and 2 start 150 units toward the goal and offset by -80 and +80 respectively along the cross product
 * of the direction back to the hero with the up axis. Slot 3 uses arrivalRadius toward the goal. */
/* Requires formation slot 1, 2 or 3. Measure from the hero to the stored goal. At or beyond catchUpRadius, try to
 * queue a new formation point and save it as the goal even if queuing fails. Return 1 only if the original
 * distance is below both radii. */
// FUN_00434920
u32 Y_Misc_MoveFollowerToFormation(KwlnTask *task, const YVec3f *heroPosition, f32 arrivalRadius, f32 catchUpRadius)
{
    YVec3f position;
    YVec3f delta;
    YVec3f result;
    YVec3f radial;
    YUnitWork *work;
    u32 reached;
    f32 length;
    f32 duration;

    position = *heroPosition;
    work = task->workData;
    reached = 0;
    mdlGetMatrix(work->mainModel->mdl);
    {
        YVec3f axis = {0.0f, 1.0f, 0.0f};

        delta.x = work->goal.x - position.x;
        delta.y = work->goal.y - position.y;
        delta.z = work->goal.z - position.z;
        length = RwV3dNormalize(&delta, &delta);
        if (!(length < catchUpRadius)) {
            switch (gUnitSlotFlag[work->unitIndex]) {
            case 1:
                radial.x = 150.0f * delta.x;
                radial.y = 150.0f * delta.y;
                radial.z = 150.0f * delta.z;
                result.x = position.x + radial.x;
                result.y = position.y + radial.y;
                result.z = position.z + radial.z;
                delta.x = position.x - result.x;
                delta.y = position.y - result.y;
                delta.z = position.z - result.z;
                RwV3dNormalize(&delta, &delta);
                radial.x = delta.y * axis.z - delta.z * axis.y;
                radial.y = delta.z * axis.x - delta.x * axis.z;
                radial.z = delta.x * axis.y - delta.y * axis.x;
                radial.x = radial.x * -80.0f;
                radial.y = radial.y * -80.0f;
                radial.z = radial.z * -80.0f;
                result.x = result.x + radial.x;
                result.y = result.y + radial.y;
                result.z = result.z + radial.z;
                break;
            case 2:
                radial.x = 150.0f * delta.x;
                radial.y = 150.0f * delta.y;
                radial.z = 150.0f * delta.z;
                result.x = position.x + radial.x;
                result.y = position.y + radial.y;
                result.z = position.z + radial.z;
                delta.x = position.x - result.x;
                delta.y = position.y - result.y;
                delta.z = position.z - result.z;
                RwV3dNormalize(&delta, &delta);
                radial.x = delta.y * axis.z - delta.z * axis.y;
                radial.y = delta.z * axis.x - delta.x * axis.z;
                radial.z = delta.x * axis.y - delta.y * axis.x;
                radial.x = radial.x * 80.0f;
                radial.y = radial.y * 80.0f;
                radial.z = radial.z * 80.0f;
                result.x = result.x + radial.x;
                result.y = result.y + radial.y;
                result.z = result.z + radial.z;
                break;
            case 3:
                radial.x = delta.x * arrivalRadius;
                radial.y = delta.y * arrivalRadius;
                radial.z = delta.z * arrivalRadius;
                result.x = position.x + radial.x;
                result.y = position.y + radial.y;
                result.z = position.z + radial.z;
                break;
            }
            duration = K_VPad_GetMoveSpeed();
            K_FldFrame_AddMovePoint(work->body->moverTask, &result, duration);
            work->goal = result;
        } else if (length < arrivalRadius) {
            reached = 1;
        }
    }
    return reached;
}

#pragma push
#pragma opt_loop_invariants on
/* True when both runtime resources of a unit row exist (retail returns 1/0 and callers compare with 1). */

/* First other party row near the unit of `slot` (within 500 units) that is in state 6; 0 when there is none. */
static inline s8 Y_FindNearbyFoe(s8 slot)
{
    s32 i;
    FldUnit *self;
    FldUnit *row;

    i = 1;
    self = &gFldUnitsPc[slot];
    for (; i < 4; i++) {
        if (i != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
                row = &gFldUnitsPc[i];
                if (Y_Misc_GetUnitThinkMode(row) == Y_FOLLOWER_MODE_INACTIVE && K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                    return i;
                }
            }
        }
    }
    return 0;
}

// Provisional name: 'Queue': ids 1..3 in gYFollowerQueue[] taken as single-file order places (the proposer's UNSURE text said it ran; it never ran: case 10 of the formation update)
// FUN_00434C90
void Y_Misc_AssignFollowerQueueIndex(char slot)
{
    s32 queuedId;
    s32 i;
    s32 id;
    char idUsed;

    for (id = 1; id < 4; id++) {
        idUsed = 0;
        for (i = 0; i < 3; i++) {
            queuedId = gYFollowerQueue[i];
            if (queuedId == id) {
                idUsed = 1;
            }
        }
        if (idUsed == 0) {
            gYFollowerQueue[(char)(slot - 1)] = (u8)id;
            return;
        }
    }
}

#pragma pop
/* Order the party followers to split up (the field order menu entry whose retail messages are *_DISPERSION: spread
 * out and look for stairs, Access Points and items; script command 287 with a non-zero argument). For every
 * follower slot 1..3 with a think task whose mode (Y_Misc_GetThinkModeBySlot) is not 6, a member in mode 5 keeps its battle and
 * gets dispersed = 1, the others go to mode 2 (the explore walk) unless blocked (Y_Misc_SetFollowerMode); sets
 * gYFollowersDispersed = 1 and clears the single-file queue. */
// FUN_00434D30
void Y_Misc_DisperseFollowers(void)
{
    char state;
    s32 slot;
    s32 i;
    FldUnit *row;
    KwlnTask **unit;
    s8 *slots;

    for (slot = 1; slot < 4; slot++) {
        row = &gFldUnitsPc[slot];
        unit = &row->thinkTask;
        if (*unit != NULL) {
            state = Y_Misc_GetThinkModeBySlot(slot);
            if (state != 6) {
                state = Y_Misc_GetThinkModeBySlot(slot);
                if (state == 5) {
                    ((YUnitWork *)(*unit)->workData)->dispersed = 1;
                } else if (((YUnitWork *)(*unit)->workData)->chestSighted == 0) {
                    Y_Misc_SetFollowerMode(slot, Y_FOLLOWER_MODE_EXPLORE);
                }
            }
        }
    }
    gYFollowersDispersed = 1;
    i = 0;
    slots = gYFollowerQueue;
    for (; i < 3; i++) {
        slots[i] = 0;
    }
}
// FUN_00434E60
void Y_Misc_GatherFollowers(void)
{
    char state;
    s32 slot;
    FldUnit *row;
    KwlnTask **unit;

    for (slot = 1; slot < 4; slot++) {
        row = &gFldUnitsPc[slot];
        unit = &row->thinkTask;
        if (*unit != NULL) {
            state = Y_Misc_GetThinkModeBySlot(slot);
            if (state != 6) {
                state = Y_Misc_GetThinkModeBySlot(slot);
                if (state == 5) {
                    ((YUnitWork *)(*unit)->workData)->dispersed = 0;
                } else if (((YUnitWork *)(*unit)->workData)->chestSighted == 0) {
                    Y_Misc_SetFollowerMode(slot, Y_FOLLOWER_MODE_FOLLOW);
                }
            }
        }
    }
    gYFollowersDispersed = 0;
}

// FUN_00434F60
void Y_Misc_SetFollowerFormation(u8 formation)
{
    gYFollowerFormation = formation;
}

/* Reset the followers' order/formation state and the mini map's discovered-cell table. Resets
 * gYFollowersDispersed, the formation byte, gYFollowerQueue[], clears sSmapMarkedCells (256 cells) unless flag 0x1414
 * is set, gYEngagingEnemyRow = -1, gYEngagingTargetPc = 0, the arrived flags gYSmapStairsFound / gYSmapEscapeFound, gYFollowerCombatOrder = 1. */
// FUN_00434F70
void Y_Misc_ResetFollowerAndSmapState(void)
{
    s32 i;
    s32 flag;
    s8 *slots;
    s8 *table;
    YSmapMarker *markers;

    gYFollowersDispersed = 0;
    gYFollowerFormation = Y_FOLLOWER_FORMATION_GATHER;
    i = 0;
    slots = gYFollowerQueue;
    for (; i < 3; i++) {
        slots[i] = 0;
    }
    flag = datGetFlag(FLG_KEEP_SMAP_MARKED_CELLS);
    if (flag == 0) {
        i = 0;
        table = sSmapMarkedCells;
        for (; i < 0x100; i++) {
            table[i] = 0;
        }
    }
    gYEngagingEnemyRow = -1;
    gYEngagingTargetPc = 0;
    gYSmapStairsFound = 0;
    gYSmapEscapeFound = 0;
    gYFollowerCombatOrder = FLD_PARTY_AVOID_COMBAT;
    i = 0;
    markers = gSmapMarkers;
    for (; i < 8; i++) {
        markers[i].active = 0;
    }
    Y_StParts_ClearSavedThinkStates();
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00435060
void Y_Misc_SetFollowersPaused(s8 value)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            ((YUnitWork *)gFldUnitsPc[i].thinkTask->workData)->paused = value;
        }
    }
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
// FUN_004350E0
void Y_Misc_SetFollowersPausedExcept(char exclude, s32 value)
{
    s32 i;
    YUnitWork *work;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && exclude != i) {
            work = gFldUnitsPc[i].thinkTask->workData;
            work->paused = value;
            if ((s8)value == 1) {
                K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 1);
                if ((s16)mdlAnimGetId(work->mainModel->mdl, 0) == K_Support_GetRunAnimId(gFldUnitsPc[i].charId)) {
                    mdlAnimSet(work->mainModel->mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[i].charId), 8, 1);
                }
            } else {
                K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 0);
            }
        }
    }
}
#pragma pop

#pragma opt_loop_invariants reset
// FUN_00435260
u32 Y_Misc_IsFollowerPaused(slot)
char slot;
{
    s32 rowActive;
    u32 result;

    rowActive = Y_UnitRow_IsActive(&gFldUnitsPc[slot]);
    result = 1;
    if (rowActive == 1) {
        result = ((YUnitWork *)gFldUnitsPc[slot].thinkTask->workData)->paused;
    }
    return result;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_004352E0
u32 Y_Misc_IsAnyFollowerPaused(void)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 &&
            ((YUnitWork *)gFldUnitsPc[i].thinkTask->workData)->paused == 1) {
            return 1;
        }
    }
    return 0;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
// FUN_00435370
void Y_Misc_SetFollowersCombatOrder(s8 combatOrder)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            ((YUnitWork *)gFldUnitsPc[i].thinkTask->workData)->combatOrder = combatOrder;
        }
    }
    gYFollowerCombatOrder = combatOrder;
}
#pragma pop
/* The party unit's state byte: mode for genus 0, unk_02 for genus 1, else 0. Retail has it as a standalone function (Y_Misc_GetUnitThinkMode) and expanded into Y_Misc_FindPoisonedMemberNear and Y_Misc_FindBestStatusCureMember. */
static inline s8 Y_UnitRowMode(FldUnit *row)
{
    s8 result;

    result = 0;
    if (row->genusBase->genus == UNIT_GENUS_PC) {
        result = ((YUnitWork *)row->thinkTask->workData)->mode;
    } else if (row->genusBase->genus == UNIT_GENUS_EC) {
        result = ((YUnitWork *)row->thinkTask->workData)->enemyMode;
    }
    return result;
}

// FUN_004353F0
s8 Y_Misc_GetUnitThinkMode(FldUnit *row)
{
    return Y_UnitRowMode(row);
}

#pragma push
#pragma opt_loop_invariants on
/* Number of party members near a follower whose HP is below full. Counts the active party rows within 500 units of
 * `slot`'s unit whose HP is below their maximum (the hero via datGetHp/datGetMaxHp, followers via Y_Misc_GetFieldUnitHp). */
// Provisional name: 'Hurt' = HP below max, 'Near' = within 500 units; the count includes the follower itself; only caller is the heal chooser, never ran
// FUN_00435440
char Y_Misc_CountHurtMembersNear(char slot)
{
    s32 i;
    char count;
    s16 maxHp;
    s32 hpBelowMax;
    FldUnit *selfRow;
    FldUnit *row;

    count = 0;
    i = 0;
    selfRow = &gFldUnitsPc[slot];
    for (; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            row = &gFldUnitsPc[i];
            if (i == 0) {
                maxHp = datGetMaxHp(PC_HERO) * 100 / 100;
                hpBelowMax = datGetHp(PC_HERO) < maxHp;
                if (hpBelowMax == 1 && K_FldEvent_AreUnitsWithinDist(selfRow, row, 500.0f) == 1) {
                    count++;
                }
            } else {
                maxHp = datGetMaxHp(gFldUnitsPc[(char)i].charId) * 100 / 100;
                hpBelowMax = (u16)Y_Misc_GetFieldUnitHp((char)i) < maxHp;
                if (hpBelowMax == 1 && K_FldEvent_AreUnitsWithinDist(selfRow, row, 500.0f) == 1) {
                    count++;
                }
            }
        }
    }
    return count;
}

#pragma pop
#pragma push
#pragma opt_loop_invariants on
/* Slot of the first nearby poisoned party member, -1 when there is none. First other party row within 500 units
 * (the hero, or a follower in mode 1) with the POISON bit (datGetBadStatusNoDown & UNIT_BADSTATUS_POISON); returns
 * its slot or -1; Y_Misc_UpdateFollowerFollowMode uses it to start the cure of another member. */
// FUN_00435660
short Y_Misc_FindPoisonedMemberNear(char slot)
{
    s32 i;
    s8 state;
    FldUnit *self;
    FldUnit *row;

    i = 0;
    self = &gFldUnitsPc[slot];
    for (; i < 4; i++) {
        if (i != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
                row = &gFldUnitsPc[i];
                if (i == 0) {
                    if ((datGetBadStatusNoDown(PC_HERO) & UNIT_BADSTATUS_POISON) != 0 && K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                        return i;
                    }
                } else {
                    state = Y_UnitRowMode(&gFldUnitsPc[i]);
                    if (state == 1 && (datGetBadStatusNoDown(row->charId) & UNIT_BADSTATUS_POISON) != 0 &&
                        K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                        return i;
                    }
                }
            }
        }
    }
    return -1;
}

#pragma pop
/* measured: Y_Misc_FindBestStatusCureMember nd 42 -> 0 with the unit row spelled `gFldUnitsPc[slot]` at every use (a `row` pointer local folds the active test or recomputes the address) and the standalone Y_Misc_GetUnitThinkMode expanded by auto_inline; opt_loop_invariants on is needed for the skill walk. */
#pragma push
#pragma opt_loop_invariants on
/* The follower that is best placed to cure a status ailment (Posumudi / Amrita, most SP), -1 when none. Over
 * follower slots 1..3 in mode 1 that know SKILL_POSUMUDI or SKILL_AMRITA picks the one with the highest SP
 * (datGetSp); returns its slot or -1. */
// FUN_00435810
char Y_Misc_FindBestStatusCureMember(void)
{
    s32 slot;
    s32 i;
    s32 skillId;
    u16 *skills;
    s32 bestScore;
    char best;
    s32 score;

    bestScore = 0;
    best = -1;
    for (slot = 1; slot < 4; slot++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
            skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slot].charId);
            if (Y_UnitRowMode(&gFldUnitsPc[slot]) == 1) {
                for (i = 0; i < 8; i++) {
                    skillId = skills[i];
                    if (skillId != 0) {
                        if (skillId == SKILL_POSUMUDI) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        } else if (skillId == SKILL_AMRITA) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}
#pragma pop

/* Plan a cell route for a follower from (startX, startY) to the goal cell with a breadth-first search. Sets the
 * follower's cell and position, clears its path / queue arrays, then loops Y_Misc_ExpandFollowerPathSearch
 * (breadth-first expansion) until the goal (2) or exhaustion; on success Y_Misc_BuildFollowerRoute builds the route; returns 1
 * when a route exists. */
// FUN_004359F0
s32 Y_Misc_PlanFollowerRoute(KwlnTask *task, s32 startX, s32 startY, YVec3f *position, s8 goalX, s8 goalY)
{
    char failed;
    char result;
    s32 next;
    u32 *slot;
    s32 head;
    s32 j;
    s32 i;
    YVec3f pos;
    YPathNode *node;
    YUnitWork *work;

    pos = *position;
    work = task->workData;
    work->mapX = startX;
    work->savedX = startX;
    work->mapY = startY;
    work->savedY = startY;
    work->position.x = pos.x;
    work->position.z = pos.z;
    K_FldFrame_ClearMovePoints(work->body->moverTask);
    K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
    for (i = 0; i < 0x100; i++) {
        node = &work->path[i];
        node->prevX = 0;
        node->prevY = 0;
        node->nextX = 0;
        node->nextY = 0;
        slot = &work->queue[i];
        *slot = 0;
    }
    work->stepCount = 0;
    work->destX = startX;
    work->destY = startY;
    work->goalX = goalX;
    work->goalY = goalY;
    work->goal = pos;
    failed = 0;
    do {
        result = Y_Misc_ExpandFollowerPathSearch(task);
        work = task->workData;
        head = work->queue[0];
        work->stepCount = 0;
        for (j = 0; j < 0xff; j++) {
            slot = &work->queue[j];
            next = slot[1];
            *slot = next;
            if (next != 0) {
                work->stepCount++;
            }
        }
        node = &work->path[head];
        work->savedX = node->prevX;
        work->savedY = node->prevY;
        if (result == 1) {
            result = 2;
            failed = 1;
        }
    } while (result != 2);
    if (failed == 0) {
        Y_Misc_BuildFollowerRoute(task);
        return 1;
    }
    return 0;
}

/* measured: Y_Misc_UpdateFollowerFollowMode nd 210 -> 0 with opt_loop_invariants on */
#pragma push
#pragma opt_loop_invariants on
/* Think step of a party follower that follows the hero (mode 1). */
// FUN_00435C00
void Y_Misc_UpdateFollowerFollowMode(KwlnTask *task)
{
    YNpcThinkWork *work;
    YUnitRadius *radius;
    s32 unit;
    s8 foe;
    s8 slot;
    f32 limit;
    f32 reach;
    f32 length;
    f32 nearest;
    s32 distant;
    s32 withinHero;
    FldUnit *body;
    YVec3f goalPos;
    YVec3f cell;
    YVec3f cellRow;
    RwV3d delta13;
    RwV3d delta14;
    RwV3d best;
    RwV3d cell3;

    work = task->workData;
    radius = gUnitRadiusTable;
    if (datGetBadStatusNoDown(gFldUnitsPc[work->unitIndex].charId) != 0) {
        unit = work->unitIndex;
        if (unit == Y_Misc_FindBestStatusCureMember()) {
            Y_StParts_FollowerCureSelf(task, (s8)unit);
        }
    }
    if (Y_Misc_FindPoisonedMemberNear(work->unitIndex) != -1) {
        unit = work->unitIndex;
        if (unit == Y_Misc_FindBestStatusCureMember()) {
            work->targetSlot = Y_Misc_FindPoisonedMemberNear((s8)unit);
            Y_StParts_FollowerCureMember(task, work->unitIndex, (s8)work->targetSlot);
        }
    }
    if (Y_FindNearbyFoe(work->unitIndex) != 0) {
        if (!(Y_Misc_GetFieldUnitHp(Y_FindNearbyFoe(work->unitIndex)) & 0xFFFF)) {
            if (Y_Misc_FindSamarecarmUser(Y_FindNearbyFoe(work->unitIndex)) == 0) {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == Y_Misc_FindRecarmUser(foe)) {
                    slot = unit;
                    work->targetSlot = Y_FindNearbyFoe(slot);
                    work->reviveApproachActive = 1;
                    work->reviveApproachStep = 0;
                }
            } else {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == Y_Misc_FindSamarecarmUser(foe)) {
                    slot = unit;
                    work->targetSlot = Y_FindNearbyFoe(slot);
                    work->reviveApproachActive = 1;
                    work->reviveApproachStep = 0;
                }
            }
        }
    }
    switch (work->followState) {
    case 0:
        K_FldFrame_SetMovePathMode(work->body->moverTask, 1);
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 800.0f) == 0) {
            if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
                work->followState = 1;
            } else {
                work->followState = 0xD;
            }
        } else {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl), &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, radius->sightFov, radius->sightDist) == 1) {
                switch (gYFollowerFormation) {
                case Y_FOLLOWER_FORMATION_GATHER:
                    if (work->followState != Y_FOLLOW_GATHER_SETUP) {
                        work->followState = 7;
                        switch (work->unitIndex) {
                        case 1:
                            if (gYFollower1HasCollected == 1) {
                                Y_Misc_RequestFollowerEndGatherReport(work->unitIndex, 1);
                            }
                            break;
                        case 2:
                            if (gYFollower2HasCollected == 1) {
                                Y_Misc_RequestFollowerEndGatherReport(work->unitIndex, 1);
                            }
                            break;
                        case 3:
                            if (gYFollower3HasCollected == 1) {
                                Y_Misc_RequestFollowerEndGatherReport(work->unitIndex, 1);
                            }
                            break;
                        }
                    }
                    break;
                case Y_FOLLOWER_FORMATION_SINGLE_FILE:
                    if (work->followState < Y_FOLLOW_FILE_SETUP || work->followState > Y_FOLLOW_FILE_MOVE) {
                        work->followState = 0xA;
                    }
                    break;
                }
            } else if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
                work->followState = 1;
            } else {
                work->followState = 0xD;
            }
        }
        if (work->chestSighted == 1) {
            work->chestSighted = 0;
            break;
        }
        break;
    case Y_FOLLOW_GATHER_SETUP: {
        RwV3d delta;
        RwV3d heroPos;
        RwV3d otherPos;

        gUnitSlotFlag[work->unitIndex] = 0;
        body = work->body;
        heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
        delta.x = heroPos.x - otherPos.x;
        delta.y = heroPos.y - otherPos.y;
        delta.z = heroPos.z - otherPos.z;
        RwV3dNormalize(&delta, &delta);
        withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 800.0f) != 0;
        if (withinHero == 1) {
            K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
            gUnitSlotFlag[work->unitIndex] = work->unitIndex;
            K_FldFrame_ClearMovePoints(work->body->moverTask);
            work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
            work->followState = 8;
            break;
        }
        work->followState = 1;
        break;
    }
    case 8: {
        RwV3d delta;
        RwV3d heroPos;
        RwV3d otherPos;

        if (gYFollowersDispersed == 1) {
            Y_Misc_DisperseFollowers();
            break;
        }
        if (Y_Misc_FollowerSeesFoeNearHero(task, work->unitIndex) == 1) {
            Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_SOLO_BATTLE);
            break;
        }
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 800.0f) == 0) {
            work->followState = 1;
            break;
        }
        body = work->body;
        heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
        delta.x = heroPos.x - otherPos.x;
        delta.y = heroPos.y - otherPos.y;
        delta.z = heroPos.z - otherPos.z;
        RwV3dNormalize(&delta, &delta);
        withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
            work->followState = 9;
            break;
        }
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        break;
    }
    case Y_FOLLOW_GATHER_MOVE:
        if (gYFollowersDispersed == 1) {
            Y_Misc_DisperseFollowers();
            break;
        }
        if (Y_Misc_FollowerSeesFoeNearHero(task, work->unitIndex) == 1) {
            Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_SOLO_BATTLE);
            break;
        }
        switch (work->unitIndex) {
        case 1:
            limit = 200.0f;
            reach = 250.0f;
            break;
        case 2:
            limit = 200.0f;
            reach = 250.0f;
            break;
        case 3:
            limit = 300.0f;
            reach = 400.0f;
            break;
        }
        if (Y_Misc_MoveFollowerToFormation(task, &mdlGetMatrix(work->heroModel->mdl)->pos, limit, reach) != 0) {
            work->followState = 8;
            break;
        }
        break;
    case Y_FOLLOW_FILE_SETUP: {
        RwV3d delta;
        RwV3d heroPos;
        RwV3d otherPos;

        gUnitSlotFlag[work->unitIndex] = 0;
        body = work->body;
        heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
        delta.x = heroPos.x - otherPos.x;
        delta.y = heroPos.y - otherPos.y;
        delta.z = heroPos.z - otherPos.z;
        RwV3dNormalize(&delta, &delta);
        withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 800.0f) != 0;
        if (withinHero == 1) {
            Y_Misc_AssignFollowerQueueIndex(work->unitIndex);
            K_FldFrame_ClearMovePoints(work->body->moverTask);
            work->followState = 0xB;
        } else if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
            work->followState = 1;
        } else {
            work->followState = 0xD;
        }
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        break;
    }
    case 11:
        switch (gUnitSlotFlag[work->unitIndex]) {
        case 1: {
            RwV3d delta;
            RwV3d heroPos;
            RwV3d otherPos;

            body = work->body;
            heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            RwV3dNormalize(&delta, &delta);
            withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
                work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
                work->followState = 0xC;
                break;
            }
            K_FldFrame_ClearMovePoints(work->body->moverTask);
            break;
        }
        case 2: {
            RwV3d delta;
            RwV3d heroPos;
            RwV3d otherPos;

            body = work->body;
            heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            RwV3dNormalize(&delta, &delta);
            withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
                work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
                work->followState = 0xC;
                break;
            }
            break;
        }
        case 3: {
            RwV3d delta;
            RwV3d heroPos;
            RwV3d otherPos;

            body = work->body;
            heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            RwV3dNormalize(&delta, &delta);
            withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
                work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
                work->followState = 0xC;
                break;
            }
            break;
        }
        }
        break;
    case Y_FOLLOW_FILE_MOVE:
        switch (gUnitSlotFlag[work->unitIndex]) {
        case 1: {
            RwV3d *selfPos;
            RwV3d heroPos;
            RwV3d otherPos;
            RwV3d delta;

            if (Y_Misc_MoveFollowerTowardTarget(task, 125.0f, 200.0f, &mdlGetMatrix(work->heroModel->mdl)->pos) != 0) {
                work->followState = 0xB;
            }
            selfPos = &mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos;
            heroPos = mdlGetMatrix(work->heroModel->mdl)->pos;
            otherPos = *selfPos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            length = RwV3dNormalize(&delta, &delta);
            delta.y = 0.0f;
            distant = length >= 800.0f;
            if ((distant ^ 1) == 0) {
                if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
                    work->followState = 1;
                    break;
                }
                work->followState = 0xD;
                break;
            }
            break;
        }
        case 2: {
            RwV3d *selfPos;
            RwV3d heroPos;
            RwV3d otherPos;
            RwV3d delta;
            s8 follower;
            s32 j;
            s32 k;
            s8 leader;

            leader = 0;
            for (k = 0; k < 3; k++) {
                if (gYFollowerQueue[k] == 1) {
                    leader = k;
                }
            }
            if (Y_Misc_MoveFollowerTowardTarget(task, 125.0f, 200.0f, &mdlGetMatrix(gFldUnitsPc[(s8)(leader + 1)].mdl)->pos) != 0) {
                work->followState = 0xB;
            }
            follower = 0;
            for (j = 0; j < 3; j++) {
                if (gYFollowerQueue[j] == 1) {
                    follower = j;
                }
            }
            selfPos = &mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos;
            heroPos = mdlGetMatrix(gFldUnitsPc[(s8)(follower + 1)].mdl)->pos;
            otherPos = *selfPos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            length = RwV3dNormalize(&delta, &delta);
            delta.y = 0.0f;
            distant = length >= 800.0f;
            if ((distant ^ 1) == 0) {
                if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
                    work->followState = 1;
                    break;
                }
                work->followState = 0xD;
                break;
            }
            break;
        }
        case 3: {
            RwV3d *selfPos;
            RwV3d heroPos;
            RwV3d otherPos;
            RwV3d delta;
            s8 follower;
            s32 j;
            s32 k;
            s8 leader;

            leader = 0;
            for (k = 0; k < 3; k++) {
                if (gYFollowerQueue[k] == 2) {
                    leader = k;
                }
            }
            if (Y_Misc_MoveFollowerTowardTarget(task, 125.0f, 200.0f, &mdlGetMatrix(gFldUnitsPc[(s8)(leader + 1)].mdl)->pos) != 0) {
                work->followState = 0xB;
            }
            follower = 0;
            for (j = 0; j < 3; j++) {
                if (gYFollowerQueue[j] == 2) {
                    follower = j;
                }
            }
            selfPos = &mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos;
            heroPos = mdlGetMatrix(gFldUnitsPc[(s8)(follower + 1)].mdl)->pos;
            otherPos = *selfPos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            length = RwV3dNormalize(&delta, &delta);
            delta.y = 0.0f;
            distant = length >= 800.0f;
            if ((distant ^ 1) == 0) {
                if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
                    work->followState = 1;
                    break;
                }
                work->followState = 0xD;
                break;
            }
            break;
        }
        }
        break;
    case 1: {
        s32 startX;
        s32 startZ;
        s8 goalX;
        s32 nextX;
        s32 nextZ;

        goalPos.x = 800.0f * work->mapX;
        goalPos.z = 800.0f * work->mapY;
        work->routeViaStairs = 0;
        startX = (s8)K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask);
        startZ = (s8)K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask);
        goalX = K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask);
        if (Y_Misc_PlanFollowerRoute(task, startX, startZ, &goalPos, goalX, (s8)K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)) == 1) {
            work->followState = 3;
            break;
        }
        Y_Misc_FindNearestStairsPos(&cell, 0);
        if (K_Field_Get()->dungeonCells[K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask)][K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask)].connections == 0) {
            Y_Misc_FindNearestStairsPos(&cellRow, work->unitIndex);
            nextX = (s8)smapWorldToColumn(cellRow);
            nextZ = (s8)smapWorldToRow(cellRow);
        } else {
            nextX = (s8)K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask);
            nextZ = (s8)K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask);
        }
        if (Y_Misc_PlanFollowerRoute(task, nextX, nextZ, &goalPos, (s8)smapWorldToColumn(cell), (s8)smapWorldToRow(cell)) == 1) {
            work->followState = 3;
            work->routeViaStairs = 1;
            break;
        }
        work->followState = 5;
        break;
    }
    case Y_FOLLOW_READ_ROUTE_CELL: {
        if (work->stepCount != 0) {
            work->stepCount = work->stepCount - 1;
            work->target.x = 800.0f * work->route[work->stepCount].x;
            work->target.z = 800.0f * work->route[work->stepCount].y;
            K_FldDungeon_GetCellMarkerPos(&cell3, (u16)smapWorldToColumn(work->target), (u16)smapWorldToRow(work->target));
            work->target = cell3;
            work->followState = 4;
            break;
        }
        work->followState = 5;
        break;
    }
    case Y_FOLLOW_QUEUE_ROUTE_POINT:
        if (K_FldFrame_AddMovePoint(work->body->moverTask, &work->target, 25.6f) == 0) {
            if (K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask)) {
                if (K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask)) {
                    work->followState = 0;
                    break;
                }
            }
        } else {
            work->goal = work->target;
            work->position = work->target;
            work->followState = 3;
            work->unused00fc = 0;
            break;
        }
        break;
    case 5:
        if (K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask) &&
            K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask)) {
            work->followState = 0;
        } else if (work->goalY == K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask) &&
                   work->goalX == K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask)) {
            if (work->routeViaStairs == 0) {
                work->followState = 1;
            } else {
                K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
                if (K_FldFrame_AddMovePoint(work->body->moverTask, &mdlGetMatrix(work->heroModel->mdl)->pos, 25.6f) != 0) {
                    work->followState = 6;
                }
                break;
            }
        }
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->followState = 1;
        }
        break;
    case Y_FOLLOW_WAIT_FINAL_MOVE:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->followState = 1;
            break;
        }
        break;
    case Y_FOLLOW_APPROACH_NEAREST_MARKER: {
        ResrcVecParam *res;

        K_FldFrame_ClearMovePoints(work->body->moverTask);
        res = (ResrcVecParam *)MT_Scene_GetResListHead(RESRC_TYPE_18);
        nearest = 8000.0f;
        for (; res != NULL; res = (ResrcVecParam *)res->base.next) {
            delta13.x = res->vec100.x - mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos.x;
            delta13.y = res->vec100.y - mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos.y;
            delta13.z = res->vec100.z - mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos.z;
            length = RwV3dNormalize(&delta13, &delta13);
            if (length < nearest) {
                nearest = length;
                work->nearestMarkerPosition = res->vec100;
            }
        }
        if (K_FldFrame_AddMovePoint(work->body->moverTask, &work->nearestMarkerPosition, 25.6f) != 0) {
            work->followState = 0xE;
            break;
        }
        break;
    }
    case 14: {
        ResrcVecParam *res;
        f32 total;
        f32 distance;
        s8 order;
        s8 improved;

        res = (ResrcVecParam *)MT_Scene_GetResListHead(RESRC_TYPE_18);
        total = 8000.0f;
        order = 0;
        improved = 0;
        delta14.x = work->nearestMarkerPosition.x - mdlGetMatrix(work->heroModel->mdl)->pos.x;
        delta14.y = work->nearestMarkerPosition.y - mdlGetMatrix(work->heroModel->mdl)->pos.y;
        delta14.z = work->nearestMarkerPosition.z - mdlGetMatrix(work->heroModel->mdl)->pos.z;
        distance = RwV3dNormalize(&delta14, &delta14);
        while (res != NULL) {
            if (res->vec100.x != work->nearestMarkerPosition.x && res->vec100.z != work->nearestMarkerPosition.z) {
                f32 sideLength;
                f32 heroLength;

                delta14.x = res->vec100.x - work->nearestMarkerPosition.x;
                delta14.y = res->vec100.y - work->nearestMarkerPosition.y;
                delta14.z = res->vec100.z - work->nearestMarkerPosition.z;
                sideLength = RwV3dNormalize(&delta14, &delta14);
                delta14.x = res->vec100.x - mdlGetMatrix(work->heroModel->mdl)->pos.x;
                delta14.y = res->vec100.y - mdlGetMatrix(work->heroModel->mdl)->pos.y;
                delta14.z = res->vec100.z - mdlGetMatrix(work->heroModel->mdl)->pos.z;
                heroLength = RwV3dNormalize(&delta14, &delta14);
                if (heroLength < distance) {
                    if (sideLength + heroLength < total) {
                        best = res->vec100;
                        total = sideLength + heroLength;
                        work->nearestMarkerPosition = res->vec100;
                        work->unused1234 = order;
                        improved = 1;
                    }
                }
            }
            res = (ResrcVecParam *)res->base.next;
            order++;
        }
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 500.0f) == 1) {
            work->followState = 0xA;
            break;
        }
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            if (K_FldFrame_AddMovePoint(work->body->moverTask, &mdlGetMatrix(work->heroModel->mdl)->pos, 25.6f) != 0) {
                work->followState = 0xF;
                break;
            }
        } else if (improved != 0) {
            K_FldFrame_AddMovePoint(work->body->moverTask, &best, 25.6f);
            break;
        }
        break;
    }
    case Y_FOLLOW_WAIT_MARKER_MOVE:
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 500.0f) == 1) {
            work->followState = 0xA;
            break;
        }
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->followState = 0xE;
        }
        break;
    }
}
#pragma pop
// Provisional name: the report procedure 0 (party_end_gather) is read from the callee Y_StParts_RequestReportEndGather and the call sites in the follow update; the slot is not passed on (K&R callee); never ran
// FUN_00437E00
void Y_Misc_RequestFollowerEndGatherReport(char followerSlot, s32 unused)
{
    /* Retail calls Y_StParts_RequestReportEndGather without loading its slot argument, so the callee is K&R here. */
    Y_StParts_RequestReportEndGather();
}

// Provisional name: 'NotGathered': follow sub-states 7..12 are the formation-keeping states (7..9 gather formation, 10..12 single file from the state-0 dispatch); the name is the negation of a gloss | runev1 run, still open: the 0 case
// FUN_00437E20
u32 Y_Misc_IsFollowerNotGathered(char slot)
{
    char followState;

    followState = ((YUnitWork *)gFldUnitsPc[slot].thinkTask->workData)->followState;
    if (followState >= 7 && followState < 13) {
        return 0;
    }
    return 1;
}

#pragma push
#pragma opt_loop_invariants on
/* Marker position of the stairs-block cell nearest to the follower. Over the 16x16 dungeon cells with patternId ==
 * 8 (the stairs block) takes K_FldDungeon_GetCellMarkerPos and returns the one closest to the follower's model
 * (initial best distance 8000); used when the explore search finds no open direction. */
// FUN_00437E80
void Y_Misc_FindNearestStairsPos(YVec3f *outPosition, char slot)
{
    f32 bestDistance;
    f32 distance;
    s32 x;
    s32 y;
    FldUnit *row;
    YVec3f position;
    YVec3f delta;
    YVec3f best;

    bestDistance = 8000.0f;
    best.z = 0.0f;
    best.y = 0.0f;
    best.x = 0.0f;
    x = 0;
    row = &gFldUnitsPc[slot];
    for (; x < 0x10; x++) {
        for (y = 0; y < 0x10; y++) {
            if (K_Field_Get()->dungeonCells[y][x].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x, y);
                delta.x = position.x - mdlGetMatrix(row->mdl)->pos.x;
                delta.y = position.y - mdlGetMatrix(row->mdl)->pos.y;
                delta.z = position.z - mdlGetMatrix(row->mdl)->pos.z;
                distance = RwV3dNormalize(&delta, &delta);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = position;
                }
            }
        }
    }
    *outPosition = best;
}

#pragma pop
/* measured: Y_Misc_UpdateFollowerExploreMode nd 152 -> 0 with opt_loop_invariants on (with the case 1 loop); adding opt_dead_assignments off is nd 12 */
#pragma push
#pragma opt_loop_invariants on
// FUN_00438010
void Y_Misc_UpdateFollowerExploreMode(KwlnTask *task)
{
    YUnitWork *work;
    YUnitRadius *radius;
    s32 unit;
    s8 foe;
    s8 slot;
    s8 action;
    s32 i;
    s32 j;
    u16 itemId;
    s8 found;
    s32 amount;
    FldUnit *body;
    RwV3d here;
    RwV3d there;
    RwV3d delta;
    RwV3d aim;
    YVec3f spot;
    RwV3d cell;
    RwV3d cell2;

    work = task->workData;
    radius = gUnitRadiusTable;
    if (Y_Misc_FollowerSeesFoe(task, work->unitIndex) == 1) {
        Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_SOLO_BATTLE);
        return;
    }
    Y_Misc_CheckFollowerChestSight(work->unitIndex);
    if (datGetBadStatusNoDown(gFldUnitsPc[work->unitIndex].charId) != 0) {
        Y_StParts_FollowerCureSelf(task, work->unitIndex);
    }
    if (Y_FindNearbyFoe(work->unitIndex) != 0) {
        if (!(Y_Misc_GetFieldUnitHp(Y_FindNearbyFoe(work->unitIndex)) & 0xFFFF)) {
            if (Y_Misc_FindSamarecarmUser(Y_FindNearbyFoe(work->unitIndex)) == 0) {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == Y_Misc_FindRecarmUser(foe)) {
                    slot = unit;
                    work->targetSlot = Y_FindNearbyFoe(slot);
                    work->reviveApproachActive = 1;
                    work->reviveApproachStep = 0;
                }
            } else {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == Y_Misc_FindSamarecarmUser(foe)) {
                    slot = unit;
                    work->targetSlot = Y_FindNearbyFoe(slot);
                    work->reviveApproachActive = 1;
                    work->reviveApproachStep = 0;
                }
            }
        }
    }
    switch (work->exploreState) {
    case 0:
        K_FldFrame_SetMovePathMode(work->body->moverTask, 1);
        work->mapX = K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask);
        work->savedX = work->mapX;
        work->mapY = K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask);
        work->savedY = work->mapY;
        work->position.x = work->mapX * 800.0f;
        work->position.z = work->mapY * 800.0f;
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        switch (work->unitIndex) {
        case 1:
            work->phase = 0;
            break;
        case 2:
            work->phase = 1;
            break;
        case 3:
            work->phase = 2;
            break;
        }
        work->direction = Y_DIR_UP;
        work->exploreState = 1;
    case 1:
        /* Retail has this loop: `beqz $v0, .-87` at 0x00438a18 goes back to 0x004388bc, the head of this body, testing
         * unk_100.  It never repeats: the only way to reach the test with unk_100 still 0 is through the block below,
         * which breaks or leaves for the case 5 tail.  Without the loop the function is one word short (7 edit
         * instructions, the missing back edge); earlier lanes recorded that as the floor. */
        do {
            if (work->phase == 0) {
                action = Y_Misc_PickFollowerDirectionLeftHand(task);
                work->exploreDirection = action;
                work->direction = action;
            } else if (work->phase == 1) {
                action = Y_Misc_PickFollowerDirectionRightHand(task);
                work->exploreDirection = action;
                work->direction = action;
            } else if (work->phase == Y_EXPLORE_STRAIGHT_THEN_RIGHT) {
                action = Y_Misc_PickFollowerDirectionStraightThenRight(task);
                work->exploreDirection = action;
                work->direction = action;
            } else if (work->phase == Y_EXPLORE_STRAIGHT_THEN_LEFT) {
                action = Y_Misc_PickFollowerDirectionStraightThenLeft(task);
                work->exploreDirection = action;
                work->direction = action;
            }
            if ((s8)((YUnitWork *)task->workData)->visit[((YUnitWork *)task->workData)->savedY * 0x10 + ((YUnitWork *)task->workData)->savedX] > 0) {
                found = Y_Misc_FindFollowerUnvisitedDirection(task);
                if (found != 0) {
                    work->exploreDirection = found;
                    work->direction = found;
                    work->phase ^= 1;
                }
            }
            if (work->exploreDirection == 0) {
                K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
                K_FldFrame_ClearMovePoints(work->body->moverTask);
                Y_Misc_FindNearestStairsPos(&spot, work->unitIndex);
                if (K_FldFrame_AddMovePoint(work->body->moverTask, &spot, 25.6f) != 0) {
                    work->exploreState = 5;
                    goto waitDone; /* shared exit: case 5 tail, measured nd 16 when duplicated inline */
                }
                break;
            }
        } while (work->exploreDirection == 0);
        work->exploreState = 2;
    case Y_EXPLORE_STEP_SET_CELL_TARGET:
        K_FldDungeon_GetCellMarkerPos(&cell, smapWorldToColumn(work->position), smapWorldToRow(work->position));
        work->goal = cell;
        switch (work->exploreDirection) {
        case Y_DIR_UP:
            work->target.x = work->position.x;
            work->target.z = work->position.z - 800.0f;
            break;
        case Y_DIR_LEFT:
            work->target.x = work->position.x - 800.0f;
            work->target.z = work->position.z;
            break;
        case Y_DIR_DOWN:
            work->target.x = work->position.x;
            work->target.z = 800.0f + work->position.z;
            break;
        case Y_DIR_RIGHT:
            work->target.x = 800.0f + work->position.x;
            work->target.z = work->position.z;
            break;
        }
        K_FldDungeon_GetCellMarkerPos(&cell2, smapWorldToColumn(work->target), smapWorldToRow(work->target));
        work->target = cell2;
        work->exploreState = 3;
        return;
    case Y_EXPLORE_STEP_QUEUE_CELL_MOVE:
        if (K_FldFrame_AddMovePoint(work->body->moverTask, &work->target, 25.6f) != 0 &&
            ((s16)(RpRandom() % 100) >= 10 || K_FldFrame_AddWaitPoint(work->body->moverTask, 0x3C) != 0)) {
            work->position = work->target;
            work->exploreState = 1;
            if ((s8)Y_Misc_CountFollowerCellVisit(task) == 1) {
                work->exploreState = 4;
            }
            Y_Misc_MarkFollowerRoomVisited(task);
            work->unused00fc = 0;
            return;
        }
        break;
    case 4:
        work->exploreDirection = Y_Misc_PickFollowerLeastVisitedDirection(task);
        work->exploreState = 2;
        return;
    case Y_EXPLORE_STEP_WAIT_MOVES:
waitDone:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->exploreState = 0;
        }
        break;
    case Y_EXPLORE_STEP_APPROACH_OBJECT:
        work->collision = K_FldEvent_FindObjectWithinDist(work->body, radius->sightDist);
        if (work->collision == NULL) {
            if (gYFollowersDispersed == 0) {
                Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_FOLLOW);
                work->dispersed = 0;
            } else if (gYFollowersDispersed == 1) {
                Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_EXPLORE);
                work->dispersed = 1;
            }
            work->chestSighted = 0;
            return;
        }
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        here = mdlGetMatrix(work->body->mdl)->pos;
        there = work->collision->spawn.vec100;
        delta.x = here.x - there.x;
        delta.y = here.y - there.y;
        delta.z = here.z - there.z;
        RwV3dNormalize(&delta, &delta);
        aim.x = 200.0f * delta.x;
        aim.y = 200.0f * delta.y;
        aim.z = 200.0f * delta.z;
        aim.x = aim.x + there.x;
        aim.y = aim.y + there.y;
        aim.z = aim.z + there.z;
        K_FldFrame_AddMovePoint(work->body->moverTask, &aim, 25.6f);
        work->exploreState = 7;
    case Y_EXPLORE_STEP_HANDLE_CHEST:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            if (work->collision == NULL) {
                if (gYFollowersDispersed == 0) {
                    Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_FOLLOW);
                    work->dispersed = 0;
                } else if (gYFollowersDispersed == 1) {
                    Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_EXPLORE);
                    work->dispersed = 1;
                }
                work->chestSighted = 0;
                return;
            }
            if (work->collision->active == 0) {
                if (gYFollowersDispersed == 0) {
                    Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_FOLLOW);
                    work->dispersed = 0;
                } else if (gYFollowersDispersed == 1) {
                    Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_EXPLORE);
                    work->dispersed = 1;
                }
                work->chestSighted = 0;
                return;
            }
            if (work->collision->triggered == 1) {
                if (gYFollowersDispersed == 0) {
                    Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_FOLLOW);
                    work->dispersed = 0;
                } else if (gYFollowersDispersed == 1) {
                    Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_EXPLORE);
                    work->dispersed = 1;
                }
                work->chestSighted = 0;
                return;
            }
            Y_StParts_RequestReportOpenBox(work->unitIndex);
            if (work->treasureFreeTask != NULL) {
                work->treasureFreeTask = NULL;
            }
            work->treasureFreeTask = Y_Misc_CreateTreasureFreeProcTask(work->collision);
            itemId = work->collision->work->type;
            if (itemId != ITEM_TREASURE_BOX_CASH) {
                if (itemId < ITEM_FIRST) {
                    if (work->unitIndex == 1) {
                        gYFollower1HasCollected = 1;
                    } else if (work->unitIndex == 2) {
                        gYFollower2HasCollected = 1;
                    } else if (work->unitIndex == 3) {
                        gYFollower3HasCollected = 1;
                    }
                    datSetEquipmentRecord(gFldUnitsPc[work->unitIndex].charId + 0x100, datCountEquipments(gFldUnitsPc[work->unitIndex].charId + 0x100), &work->collision->equipment);
                } else {
                    if (work->unitIndex == 1) {
                        gYFollower1HasCollected = 1;
                    } else if (work->unitIndex == 2) {
                        gYFollower2HasCollected = 1;
                    } else if (work->unitIndex == 3) {
                        gYFollower3HasCollected = 1;
                    }
                    found = 0;
                    i = 0;
                    while (i < 0x14) {
                        itemId = work->collision->work->type;
                        if (itemId == datGetEquipPairId(gFldUnitsPc[work->unitIndex].charId, i)) {
                            datSetEquipPairId(gFldUnitsPc[work->unitIndex].charId, i, itemId);
                            amount = datGetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, i);
                            amount += work->collision->work->count;
                            if (amount > 0x63) {
                                amount = 0x63;
                            }
                            datSetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, i, amount);
                            found = 1;
                            break;
                        }
                        i++;
                    }
                    if (found == 0) {
                        j = 0;
                        while (j < 0x14) {
                            if (datGetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, j) <= 0) {
                                datSetEquipPairId(gFldUnitsPc[work->unitIndex].charId, j, work->collision->work->type);
                                datSetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, j, work->collision->work->count);
                                break;
                            }
                            j++;
                        }
                    }
                }
            }
            gFldUnitsPc[work->unitIndex].heldItemId = work->collision->work->type;
            gFldUnitsPc[work->unitIndex].heldItemAmount = work->collision->work->flags;
            work->collision->triggered = 1;
            work->exploreState = 8;
            work->chestSighted = 0;
            return;
        }
        break;
    case Y_EXPLORE_STEP_WAIT_TREASURE_FREE:
        if (kwlnTaskExists(work->treasureFreeTask) == 0) {
            if (gYFollowersDispersed == 0) {
                Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_FOLLOW);
                work->dispersed = 0;
            } else if (gYFollowersDispersed == 1) {
                Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_EXPLORE);
                work->dispersed = 1;
            }
            work->treasureFreeTask = NULL;
        }
        break;
    }
}
#pragma pop
/* Explore order: when the follower has not yet seen one (unk_1222 != 1), looks for the nearest field object within the sight distance that is not
 * yet triggered (the treasure chests) and, when the follower has a model and resource and the object is inside its line of sight (sightFov /
 * sightDist), sets unk_1222 = 1 and explore state 6 (walk to it). */
// FUN_00439400
void Y_Misc_CheckFollowerChestSight(char slot)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldObject *entry;
    s32 active;

    work = gFldUnitsPc[slot].thinkTask->workData;
    radius = gUnitRadiusTable;
    if (work->chestSighted != 1 &&
        ((entry = K_FldEvent_FindObjectWithinDist(work->body, radius->sightDist)) != NULL) &&
        entry->triggered != 1) {
        active = gFldUnitsPc[slot].genusBase != 0;
        if (active) {
            active = gFldUnitsPc[slot].resrc != 0;
        }
        if (active) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(work->body->mdl), &entry->spawn.vec100, radius->sightFov,
                             radius->sightDist) == 1) {
                work->chestSighted = 1;
                work->exploreState = 6;
            }
        }
    }
}

#pragma opt_dead_assignments reset
/* Think step of a party follower that fights a Shadow on its own (mode 5). */
// FUN_00439520
void Y_Misc_UpdateFollowerSoloBattleMode(KwlnTask *task)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldUnit *near;
    FldUnit *target;
    KwlnTask *battle;
    s32 unit;
    RwV3d resultA;
    RwV3d resultB;

    work = task->workData;
    radius = gUnitRadiusTable;
    switch (work->soloBattleState) {
    case 0:
        if (K_FldEvent_FindNearestVisibleEnemy(work->body, radius->detectRadius) != NULL) {
            work->soloBattleState = 2;
            return;
        }
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        if (gYFollowersDispersed == 0) {
            target = K_FldEvent_FindNearestVisibleEnemy(&gFldUnitsPc[0], radius->sightDist);
            if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 800.0f) == 0) {
                target = K_FldEvent_FindNearestVisibleEnemy(work->body, radius->sightDist);
            }
        } else {
            target = K_FldEvent_FindNearestVisibleEnemy(work->body, radius->sightDist);
        }
        if (target != NULL) {
            RwV3d *targetMat;
            RwV3d selfPos;
            RwV3d targetPos;
            RwV3d direction;
            RwV3d point;

            targetMat = &mdlGetMatrix(target->mdl)->pos;
            selfPos = mdlGetMatrix(work->body->mdl)->pos;
            targetPos = *targetMat;
            direction.x = selfPos.x - targetPos.x;
            direction.y = selfPos.y - targetPos.y;
            direction.z = selfPos.z - targetPos.z;
            RwV3dNormalize(&direction, &direction);
            point.x = 200.0f * direction.x;
            point.y = 200.0f * direction.y;
            point.z = 200.0f * direction.z;
            point.x = point.x + targetPos.x;
            point.y = point.y + targetPos.y;
            point.z = point.z + targetPos.z;
            resultA = point;
            K_FldFrame_AddMovePoint(work->body->moverTask, &resultA, 25.6f);
            work->soloBattleState = 1;
            return;
        }
        switch (work->dispersed) {
        case 0:
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_FOLLOW);
            return;
        case 1:
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_EXPLORE);
            return;
        }
        break;
    case 1:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            if (work->battleTask != 0) {
                work->battleTask = 0;
            }
            work->soloBattleState = 2;
            return;
        }
        break;
    case Y_SOLO_START_OR_JOIN:
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        near = K_FldEvent_FindNearestVisibleEnemy(work->body, radius->sightDist);
        if (near == NULL) {
            work->soloBattleState = 4;
            return;
        }
        if (K_FldEvent_FindNearestVisibleEnemy(work->body, radius->detectRadius) == NULL) {
            RwV3d *targetMat;
            RwV3d selfPos;
            RwV3d targetPos;
            RwV3d direction;
            RwV3d point;

            targetMat = &mdlGetMatrix(K_FldEvent_FindNearestVisibleEnemy(work->body, radius->sightDist)->mdl)->pos;
            selfPos = mdlGetMatrix(work->body->mdl)->pos;
            targetPos = *targetMat;
            direction.x = selfPos.x - targetPos.x;
            direction.y = selfPos.y - targetPos.y;
            direction.z = selfPos.z - targetPos.z;
            RwV3dNormalize(&direction, &direction);
            point.x = 200.0f * direction.x;
            point.y = 200.0f * direction.y;
            point.z = 200.0f * direction.z;
            point.x = point.x + targetPos.x;
            point.y = point.y + targetPos.y;
            point.z = point.z + targetPos.z;
            resultB = point;
            K_FldFrame_AddMovePoint(work->body->moverTask, &resultB, 25.6f);
            work->soloBattleState = 1;
            return;
        }
        if (K_Encount_FindTaskOfUnit(near) == 0) {
            work->battleTask = K_Battle_CreateBattleTask(task, work->body, near);
            work->soloBattleState = 3;
            FUN_00453490(near->thinkTask);
            if (near->enemyKind == FLDENEMY_KIND_REAPER) {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    Y_StParts_RequestReportFindDeath((s8)unit);
                }
            } else {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    Y_StParts_RequestReportStartBattle((s8)unit);
                }
            }
            Y_StParts_RequestEneEngageFollower(near, (s8)work->unitIndex);
            work->unused121a = datGetLevel(gFldUnitsPc[work->unitIndex].charId);
            return;
        }
        K_Encount_JoinBattleTask(K_Encount_FindTaskOfUnit(near), work->body, 0);
        work->battleTask = K_Encount_FindTaskOfUnit(near);
        FUN_00453490(near->thinkTask);
        work->soloBattleState = 3;
        work->unused121a = datGetLevel(gFldUnitsPc[work->unitIndex].charId);
        return;
    case Y_SOLO_WAIT_BATTLE:
        if (kwlnTaskExists(work->battleTask) == 0) {
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            work->soloBattleState = 4;
            work->paused = 0;
            if (work->chestSighted == 1) {
                work->chestSighted = 0;
            }
            if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
                work->soloBattleState = 4;
                work->mode = Y_FOLLOWER_MODE_INACTIVE;
                work->followState = 0;
                work->exploreState = 0;
                work->soloBattleState = 0;
            }
        }
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            work->soloBattleState = 4;
            work->mode = Y_FOLLOWER_MODE_INACTIVE;
            work->followState = 0;
            work->exploreState = 0;
            work->soloBattleState = 0;
            if (work->chestSighted == 1) {
                work->chestSighted = 0;
                return;
            }
        }
        break;
    case Y_SOLO_REPORT_CONDITION:
        if ((datGetPhysicalCondition(gFldUnitsPc[work->unitIndex].charId) & 0xffff) == 3) {
            Y_StParts_RequestReportTired(work->unitSlot);
        }
        if ((datGetPhysicalCondition(gFldUnitsPc[work->unitIndex].charId) & 0xffff) == 4) {
            Y_StParts_RequestReportCatchCold(work->unitSlot);
        } else if ((datGetPhysicalCondition(gFldUnitsPc[work->unitIndex].charId) & 0xffff) == 5) {
            Y_StParts_RequestReportCatchCold(work->unitSlot);
        }
        switch (work->dispersed) {
        case 0:
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_FOLLOW);
            return;
        case 1:
            Y_Misc_SetFollowerMode(work->unitSlot, Y_FOLLOWER_MODE_EXPLORE);
            return;
        }
        break;
    case Y_SOLO_FIND_EXISTING_BATTLE:
        battle = K_Encount_FindTaskOfUnit(&gFldUnitsEc[work->soloBattleFoeRow]);
        work->battleTask = battle;
        if (battle != 0) {
            work->soloBattleState = 6;
            if (gFldUnitsEc[work->soloBattleFoeRow].enemyKind == FLDENEMY_KIND_REAPER) {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    Y_StParts_RequestReportFindDeath((s8)unit);
                    return;
                }
            } else {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    Y_StParts_RequestReportStartBattle((s8)unit);
                    return;
                }
            }
        } else {
            work->soloBattleState = 4;
            return;
        }
        break;
    case Y_SOLO_WAIT_EXISTING_BATTLE:
        if (kwlnTaskExists(work->battleTask) == 0) {
            work->soloBattleState = 4;
            work->paused = 0;
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            if (work->chestSighted == 1) {
                work->chestSighted = 0;
            }
            if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
                work->soloBattleState = 4;
                work->mode = Y_FOLLOWER_MODE_INACTIVE;
                work->followState = 0;
                work->exploreState = 0;
                work->soloBattleState = 0;
            }
        }
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            work->soloBattleState = 4;
            work->mode = Y_FOLLOWER_MODE_INACTIVE;
            work->followState = 0;
            work->exploreState = 0;
            work->soloBattleState = 0;
            if (work->chestSighted == 1) {
                work->chestSighted = 0;
            }
        }
        break;
    }
}

/* True when the follower sees a foe it is allowed to engage. Nearest unit around the follower (K_FldEvent_FindNearestVisibleEnemy with
 * sightDist) in line of sight (FldEvent_HasLineOfSight with the follower's model, the unit's position and the
 * sight fov / distance); with the stance value 0 any such unit counts, otherwise only a unit already in a battle
 * (K_Encount_FindTaskOfUnit). */
// FUN_00439F60
u32 Y_Misc_FollowerSeesFoe(void *unused, char slot)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldUnit* other;

    work = gFldUnitsPc[slot].thinkTask->workData;
    radius = gUnitRadiusTable;
    other = K_FldEvent_FindNearestVisibleEnemy(work->body, radius->sightDist);
    if (work->combatOrder == FLD_PARTY_SEEK_COMBAT) {
        if (other != NULL) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(work->body->mdl),
                             &mdlGetMatrix(other->mdl)->pos, radius->sightFov,
                             radius->sightDist) == 1) {
                return 1;
            }
        }
    } else {
        if (other != NULL) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(work->body->mdl),
                             &mdlGetMatrix(other->mdl)->pos, radius->sightFov,
                             radius->sightDist) == 1) {
                if (K_Encount_FindTaskOfUnit(other) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Provisional name: returns 1 only when the follower's combat order is FLD_PARTY_SEEK_COMBAT AND a visible foe near the hero is in the follower's line of sight (the name says only the sight part); never ran
// FUN_0043A0B0
u32 Y_Misc_FollowerSeesFoeNearHero(KwlnTask *unused, char slot)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldUnit* nearestUnit;

    work = gFldUnitsPc[slot].thinkTask->workData;
    radius = gUnitRadiusTable;
    nearestUnit = K_FldEvent_FindNearestVisibleEnemy(gFldUnitsPc, radius->sightDist);
    if (work->combatOrder == FLD_PARTY_SEEK_COMBAT && nearestUnit != NULL) {
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsPc[slot].mdl),
                         &mdlGetMatrix(nearestUnit->mdl)->pos, radius->sightFov,
                         radius->sightDist) == 1) {
            return 1;
        }
    }
    return 0;
}

// FUN_0043A1A0
void Y_Misc_RequestFollowerSoloBattle(char followerSlot, char enemyRow)
{
    YUnitWork *work;

    work = gFldUnitsPc[followerSlot].thinkTask->workData;
    if (followerSlot != 0) {
        work->mode = Y_FOLLOWER_MODE_SOLO_BATTLE;
        work->soloBattleState = 5;
        work->soloBattleFoeRow = enemyRow;
        work->unused121a = FUN_0016c470(gFldUnitsPc[work->unitIndex].charId);
    }
}

// FUN_0043A230
u32 Y_Misc_IsFollowerInSoloBattle(char slot)
{
    YUnitWork *work;
    char phase;

    if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
        work = gFldUnitsPc[slot].thinkTask->workData;
        if ((s8)work->mode == Y_FOLLOWER_MODE_SOLO_BATTLE) {
            phase = work->soloBattleState;
            if (phase == 3 || phase == 6) {
                return 1;
            }
        }
    }
    return 0;
}

#pragma push
/* W380 measured Y_Misc_UpdateFollowerReport: pre-closure 1524/967; loop_invariants on 1524/967 (window 1648). Restores a setting lost when a leaked file-scope pragma was closed. */
#pragma opt_loop_invariants on
/* Run a follower's requested report script (party_end_gather / report_find_stair / ...) with the rest of the field
 * paused. */
// FUN_0043A2F0
void Y_Misc_UpdateFollowerReport(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->reportState) {
    case 0: {
        YUnitWork *other;
        s32 i;
        s8 skip;
        KwlnTask *script;

            if (work->scriptProcIndex == Y_REPORT_PROC_END_GATHER || work->scriptProcIndex == Y_REPORT_PROC_FIND_STAIR || work->scriptProcIndex == Y_REPORT_PROC_FIND_ESCAPE) {
                if (K_Field_Get()->playerPadTask != 0 && K_Field_Get()->reaperTask != 0 && K_Field_Get()->eventTask != 0) {
                    if (work->scriptTask != 0) {
                        work->scriptTask = 0;
                    }
                    work->scriptTask = scrCreateTaskFromHeader(0xA, gFldUnitsPc[work->unitIndex].scrMemory, work->scriptProcIndex);
                    scrSetUserData(work->scriptTask, &gFldUnitsPc[work->unitIndex]);
                    K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 1);
                    if ((s16)mdlAnimGetId(work->mainModel->mdl, 0) == K_Support_GetRunAnimId(gFldUnitsPc[work->unitIndex].charId)) {
                        mdlAnimSet(work->mainModel->mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[work->unitIndex].charId), 8, 1);
                    }
                    skip = work->unitIndex;
                    for (i = 1; i < 4; i++) {
                        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && skip != i) {
                            other = gFldUnitsPc[i].thinkTask->workData;
                            other->paused = 1;
                            K_FldFrame_SetMoverUpdateMode(other->body->moverTask, 1);
                            if ((s16)mdlAnimGetId(other->mainModel->mdl, 0) == K_Support_GetRunAnimId(gFldUnitsPc[i].charId)) {
                                mdlAnimSet(other->mainModel->mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[i].charId), 8, 1);
                            }
                        }
                    }
                    Y_StParts_SetEnemiesPaused(1);
                    K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                    K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                    K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                    K_Encount_SetPaused(1);
                    if (K_Field_Get()->mapTask != 0) {
                        Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                    }
                    if (K_Field_Get()->partyPanelTask != 0) {
                        h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                    }
                    if (K_Field_Get()->areaPanelTask != 0) {
                        h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                    }
                } else {
                    break;
                }
            } else {
                script = scrCreateTaskFromScriptMemory(0xA, gFldUnitsPc[work->unitIndex].scrMemory, gFldUnitsPc[work->unitIndex].scrSize, work->scriptProcIndex);
                scrSetUserData(script, &gFldUnitsPc[work->unitIndex]);
                work->scriptRequested = 0;
                return;
            }
            work->reportState = 1;
    }
    case 1: {
        YUnitWork *other;
        s32 i;
        s8 skip;

            if (kwlnTaskExists(work->scriptTask) == 0) {
                if (work->scriptProcIndex == Y_REPORT_PROC_END_GATHER) {
                    switch (work->unitIndex) {
                    case 1:
                        gYFollower1HasCollected = 0;
                        break;
                    case 2:
                        gYFollower2HasCollected = 0;
                        break;
                    case 3:
                        gYFollower3HasCollected = 0;
                        break;
                    }
                }
                if (work->scriptProcIndex == Y_REPORT_PROC_END_GATHER || work->scriptProcIndex == Y_REPORT_PROC_FIND_STAIR || work->scriptProcIndex == Y_REPORT_PROC_FIND_ESCAPE) {
                    skip = work->unitIndex;
                    for (i = 1; i < 4; i++) {
                        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && skip != i) {
                            other = gFldUnitsPc[i].thinkTask->workData;
                            other->paused = 0;
                            K_FldFrame_SetMoverUpdateMode(other->body->moverTask, 0);
                        }
                    }
                    K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 0);
                    Y_StParts_SetEnemiesPaused(0);
                    K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 0);
                    K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 0);
                    K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 0);
                    K_Encount_SetPaused(0);
                    if (K_Field_Get()->mapTask != 0) {
                        Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
                    }
                    if (K_Field_Get()->partyPanelTask != 0) {
                        h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 1);
                    }
                    if (K_Field_Get()->areaPanelTask != 0) {
                        h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 1);
                    }
                }
                work->scriptRequested = 0;
            }
            break;
    }
    case 2:
        break;
    }
}

#pragma pop
#pragma opt_loop_invariants reset

// Provisional name: 'Aid' sub-step: aidStep counts 0,1,2 then clears aidActive / aidKind / targetSlot; never ran
// FUN_0043A960
void Y_Misc_UpdateFollowerAid(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->aidStep) {
    case 0:
        work->aidStep = work->aidStep + 1;
        break;
    case 1:
        work->aidStep = work->aidStep + 1;
        break;
    case 2:
        work->aidActive = 0;
        work->aidKind = -1;
        work->targetSlot = -1;
        break;
    }
}


#define Y_HEAL_CASE(INDEX, HEAL, DIVISOR) \
    do { \
        if (datGetPcSkillUsability((s16)unit->charId, id) == 0) { \
            f32 bonus; \
            f32 amount; \
            f32 ratio; \
            f32 score; \
            datPreviewPcSkillEffect(1, 1, skillList[i], 0, &out0, &out1, &out2); \
            heal[INDEX] = (f32)(HEAL); \
            amount = (f32)(datGetPcSkillCost(1, skillList[i]) DIVISOR); \
            ratio = (f32)need / heal[INDEX]; \
            bonus = 0.0f; \
            if (ratio < 1.0f) { \
                bonus = (f32)(s16)(10.0f * (1.0f - ratio)) / 10.0f; \
            } \
            score = amount * ratio + bonus * amount; \
            if (bestSkillIndex == -1) { \
                bestScore = score; \
                bestSkillIndex = (INDEX); \
                bestSkill = *entry; \
            } else if (!(bestScore <= score)) { \
                bestScore = score; \
                bestSkillIndex = (INDEX); \
                bestSkill = *entry; \
            } \
        } \
    } while (0)

/* measured: Y_Misc_ChooseFollowerHealSkill edit instructions 107 -> 0 with opt_loop_invariants on + opt_lifetimes on; the six skill cases keep their own `skills[i]` address (a shared `skills + i` pointer merges with `entry`)
 * and `limit > hp` is the loop test (`hp < limit` takes a different compare register). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* The party member's target check, an ordinary small predicate with early returns that retail inlines: the `datUnitIsGenusDefeated == 1` exit is its own copy (`move v1,zero; b` at 0x43ab74), every
 * other failing condition (active test 0x43aba4, wounded and within-distance tests of the two slot arms 0x43ac10 / 0x43ac38 and 0x43acac / 0x43acd8) branches to one shared tail (`move v1,zero` at 0x43ace8) and the
 * successes fall into the join at 0x43acec. Measured alternatives (if/else assignments, a ternary, an `&&` chain) all cost 14 more words; only returns in an inlined function give 0 edits. */
static inline s32 Y_CanHealTarget(FldUnit *unit, s16 slot, char target)
{
    s16 limit;
    s32 wounded;
    s32 active;

    if (datUnitIsGenusDefeated(gFldUnitsPc[slot].genusBase) == 1) {
        return 0;
    }
    active = gFldUnitsPc[slot].genusBase != NULL;
    if (active != 0) {
        active = gFldUnitsPc[slot].resrc != NULL;
    }
    if (active != 0) {
        if (slot == 0) {
            limit = datGetMaxHp(PC_HERO) * 100 / 100;
            wounded = datGetHp(PC_HERO) < limit;
            if (wounded == 1 && K_FldEvent_AreUnitsWithinDist(unit, &gFldUnitsPc[0], 500.0f) == 1) {
                return 1;
            }
        } else {
            limit = datGetMaxHp(gFldUnitsPc[slot].charId) * 100 / 100;
            wounded = (u16)Y_Misc_GetFieldUnitHp(target) < limit;
            if (wounded == 1 && K_FldEvent_AreUnitsWithinDist(unit, &gFldUnitsPc[slot], 500.0f) == 1) {
                return 1;
            }
        }
    }
    return 0;
}

/* Choose the healing skill a follower would use on a party member (reply code for the party talk). Scans the 8
 * skills of the member (datPersonaGetSkillsByPcId) for SKILL 0xc0..0xc5 (Dia .. Mediarahan); no such skill -> 3. */
// Provisional name: 'ChooseHealSkill': scans the member's 8 skills for 0xc0..0xc5 (Dia..Mediarahan) and scores them; only caller is the party-talk heal request; never ran
// FUN_0043A9D0
s16 Y_Misc_ChooseFollowerHealSkill(char casterSlot, char targetSlot, char mode)
{
    u16 *entry;
    s16 result;
    u16 *skillList;
    s16 missing;
    s16 slot;
    s16 limit;
    f32 bestScore;
    s16 bestSkillIndex;
    u16 skillId;
    s16 pcId;
    s8 groupCount;
    s32 out0;
    f32 heal[6];
    s16 bestSkill;
    s32 valid;
    s16 hp;
    u16 kind;
    u16 id;
    s32 out1;
    s32 j;
    s32 out2;
    FldUnit *row;
    FldUnit *unit;
    s32 i;
    s8 found;
    s8 usedGroup;
    s32 need;
    s8 usable;

    result = -1;
    found = 0;
    groupCount = 1;
    usable = 0;
    usedGroup = 0;
    skillList = datPersonaGetSkillsByPcId(gFldUnitsPc[casterSlot].charId);
    i = 0;
    unit = &gFldUnitsPc[casterSlot];
    for (; i < 8; i++) {
        entry = skillList + i;
        id = *entry;
        if (id != 0) {
            switch (id) {
            case SKILL_DIA:
            case SKILL_DIARAMA:
            case SKILL_DIARAHAN:
            case SKILL_MEDIA:
            case SKILL_MEDIARAMA:
            case SKILL_MEDIARAHAN:
                if (datGetPcSkillUsability((s16)unit->charId, id) == 0) {
                    usable = 1;
                }
                found = 1;
                break;
            }
        }
    }
    if (found == 0) {
        return 3;
    }
    if (usable == 0) {
        return 4;
    }
    if (Y_Misc_CountHurtMembersNear(casterSlot) == 0) {
        return 2;
    }
    slot = targetSlot;
    valid = Y_CanHealTarget(unit, slot, targetSlot);
    if (valid == 0) {
        return 2;
    }
    if (mode == 1) {
        groupCount = Y_Misc_CountHurtMembersNear(casterSlot);
    }
    if (slot == 0) {
        missing = datGetMaxHp(PC_HERO) - datGetHp(PC_HERO);
        hp = datGetHp(PC_HERO);
        limit = datGetMaxHp(PC_HERO) * 100 / 100;
        pcId = 1;
    } else {
        missing = datGetMaxHp(gFldUnitsPc[targetSlot].charId) - (u16)Y_Misc_GetFieldUnitHp(targetSlot);
        hp = datGetHp(gFldUnitsPc[targetSlot].charId);
        limit = datGetMaxHp(gFldUnitsPc[targetSlot].charId) * 100 / 100;
        pcId = gFldUnitsPc[targetSlot].charId;
    }
    do {
        need = (s16)(limit - hp);
        bestSkillIndex = -1;
        i = 0;
        need = need - hp;
        for (; i < 8; i++) {
            entry = skillList + i;
            id = *entry;
            if (id != 0) {
                switch (id) {
                case SKILL_DIA:
                    Y_HEAL_CASE(Y_HEAL_SKILL_DIA, out0, );
                    break;
                case SKILL_DIARAMA:
                    Y_HEAL_CASE(Y_HEAL_SKILL_DIARAMA, out0, );
                    break;
                case SKILL_DIARAHAN:
                    Y_HEAL_CASE(Y_HEAL_SKILL_DIARAHAN, missing, );
                    break;
                case SKILL_MEDIA:
                    Y_HEAL_CASE(Y_HEAL_SKILL_MEDIA, out0, / (u32)groupCount);
                    break;
                case SKILL_MEDIARAMA:
                    Y_HEAL_CASE(Y_HEAL_SKILL_MEDIARAMA, out0, / (u32)groupCount);
                    break;
                case SKILL_MEDIARAHAN:
                    Y_HEAL_CASE(Y_HEAL_SKILL_MEDIARAHAN, missing, / (u32)groupCount);
                    break;
                }
            }
        }
        if (bestSkillIndex == -1) {
            break;
        }
        hp = (f32)hp + heal[bestSkillIndex];
        skillId = bestSkill;
        datApplyPcSkill((s16)unit->charId, pcId, skillId, 0);
        kind = datGetPcSkillCostType((s16)unit->charId, skillId);
        if (kind == 1) {
            datSetHp((s16)unit->charId, datGetHp((s16)unit->charId) - datGetPcSkillCost((s16)unit->charId, skillId));
        } else if (kind == 2) {
            datSetSp((s16)unit->charId, datGetSp((s16)unit->charId) - datGetPcSkillCost((s16)unit->charId, skillId));
        }
        switch (bestSkillIndex) {
        case Y_HEAL_SKILL_MEDIA:
        case Y_HEAL_SKILL_MEDIARAMA:
        case Y_HEAL_SKILL_MEDIARAHAN:
            for (j = 0; j < 4; j++) {
                if (j != slot) {
                    if (Y_UnitRow_IsActive(&gFldUnitsPc[j]) == 1) {
                        row = &gFldUnitsPc[j];
                        if (K_FldEvent_AreUnitsWithinDist(unit, row, 500.0f) == 1) {
                            datApplyPcSkill((s16)unit->charId, (s16)row->charId, bestSkill, 0);
                        }
                    }
                }
            }
            usedGroup = 1;
            break;
        }
        result = 1;
    } while (limit > hp);
    if (bestSkillIndex == -1) {
        result = 0;
    }
    if (result == 1 && usedGroup == 1) {
        result = 5;
    }
    return result;
}
#pragma pop

#pragma push
/* measured: Y_Misc_ChooseFollowerCureSkill edit instructions 66 -> 0 with opt_loop_invariants on, datPreviewPcSkillEffect taking the two unit ids as s16 and the 0xCA arm re-reading skills[i]. */
#pragma opt_loop_invariants on
/* Pick the cure skill (Posumudi or Amrita) a follower should cast on a member, -1 when none. Among the member's
 * skills looks for SKILL_POSUMUDI (0xca: returned at once when poison, bad status 0x80, is the target's only
 * ailment, a candidate when the target is poisoned among others) and SKILL_AMRITA (0xcb: a candidate for any
 * ailment, returned at once when the target has more than one), each only when usable (datGetPcSkillUsability);
 * returns the best candidate. */
// FUN_0043B980
short Y_Misc_ChooseFollowerCureSkill(char slotA, char slotB)
{
    s32 i;
    short best;
    u16 *skills;
    u16 *entry;
    u16 id;
    FldUnit *rowA;
    s16 pcIdB;
    s32 out0;
    s32 out1;
    s32 out2;

    best = -1;
    pcIdB = slotB == 0 ? 1 : (s16)gFldUnitsPc[slotB].charId;
    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slotA].charId);
    i = 0;
    rowA = &gFldUnitsPc[slotA];
    for (; i < 8; i++) {
        entry = skills + i;
        id = *entry;
        if (id == 0) {
            continue;
        }
        if (id == SKILL_POSUMUDI) {
            if (datGetBadStatusNoDown(pcIdB) == 0x80 && datGetPcSkillUsability((s16)rowA->charId, *entry) == 0) {
                datPreviewPcSkillEffect((s16)gFldUnitsPc[slotA].charId, pcIdB, skills[i], 0, &out0, &out1, &out2);
                return skills[i];
            }
            if (Y_Misc_CountMemberBadStatuses(slotB) > 0 && (datGetBadStatusNoDown(pcIdB) & UNIT_BADSTATUS_POISON) != 0 &&
                datGetPcSkillUsability((s16)rowA->charId, *entry) == 0) {
                datPreviewPcSkillEffect((s16)rowA->charId, pcIdB, skills[i], 0, &out0, &out1, &out2);
                best = skills[i];
            }
        } else if (id == SKILL_AMRITA) {
            if (datGetBadStatusNoDown(pcIdB) != 0 && datGetPcSkillUsability((s16)rowA->charId, *entry) == 0) {
                datPreviewPcSkillEffect((s16)rowA->charId, pcIdB, *entry, 0, &out0, &out1, &out2);
                if (Y_Misc_CountMemberBadStatuses(slotB) > 1) {
                    return *entry;
                }
                best = *entry;
            }
        }
    }
    return best;
}

#pragma pop
// FUN_0043BC20
char Y_Misc_CountMemberBadStatuses(char slot)
{
    char count;
    s16 pcId;

    count = 0;
    pcId = slot == 0 ? 1 : (s16)gFldUnitsPc[slot].charId;
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_CHARM) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_DISTRESS) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_DIZZY) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_FEAR) != 0) {
        count++;
    }
    datGetBadStatusNoDown(pcId); /* bit 0x10 is queried but never counted */
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_FREEZE) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_SHOCK) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_POISON) != 0) {
        count++;
    }
    return count;
}

#pragma push
#pragma opt_loop_invariants on
/* Pick the revive skill (Recarm or Samarecarm) a follower casts on a defeated member, -1 when none. Looks for
 * SKILL_RECARM (0xcc) and SKILL_SAMARECARM (0xcd) in the caster's skills (usable per datGetPcSkillUsability);
 * returns Samarecarm immediately, otherwise Recarm, -1 when none; caller Y_StParts_FollowerReviveMember (the
 * revive action). */
// FUN_0043BDA0
short Y_Misc_ChooseFollowerReviveSkill(char slotA, char slotB)
{
    s32 i;
    short best;
    u16 *skills;
    u16 *entry;
    u16 id;
    FldUnit *rowA;
    FldUnit *rowB;
    s32 out0;
    s32 out1;
    s32 out2;

    best = -1;
    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slotA].charId);
    i = 0;
    rowA = &gFldUnitsPc[slotA];
    rowB = &gFldUnitsPc[slotB];
    for (; i < 8; i++) {
        entry = skills + i;
        id = *entry;
        if (id == 0) {
            continue;
        }
        if (id == SKILL_RECARM) {
            if (datGetPcSkillUsability((s16)rowA->charId, id) == 0) {
                datPreviewPcSkillEffect((s16)rowA->charId, (s16)rowB->charId, *entry, 0, &out0, &out1, &out2);
                if (best != SKILL_SAMARECARM) {
                    best = *entry;
                }
            }
        } else if (id == SKILL_SAMARECARM) {
            if (datGetPcSkillUsability((s16)rowA->charId, id) == 0) {
                datPreviewPcSkillEffect((s16)gFldUnitsPc[slotA].charId, (s16)gFldUnitsPc[slotB].charId, skills[i], 0, &out0, &out1, &out2);
                return skills[i];
            }
        }
    }
    return best;
}

#pragma pop
/* Walk a follower to a defeated member and revive it. Runs while reviveApproachActive == 1: walks to a point 200
 * units from the defeated member unk_1226 (move point at speed 25.6), then calls Y_StParts_FollowerReviveMember
 * (cast the revive skill), goes back to mode 2 or 1 by gYFollowersDispersed; reviveApproachStep steps 0, 1, 2. */
// Provisional name: 'ReviveApproach': walks to 200 units from the defeated member then casts via Y_StParts_FollowerReviveMember; never ran
// FUN_0043BF50
void Y_Misc_UpdateFollowerReviveApproach(KwlnTask *task)
{
    YUnitWork *work = task->workData;

    switch (work->reviveApproachStep) {
    case 0:
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        {
            RwV3d followerPosition = mdlGetMatrix(work->body->mdl)->pos;
            RwV3d targetPosition = K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetSlot].resrc->collisCtlTask);
            RwV3d delta;
            RwV3d approachPoint;

            delta.x = followerPosition.x - targetPosition.x;
            delta.y = followerPosition.y - targetPosition.y;
            delta.z = followerPosition.z - targetPosition.z;
            RwV3dNormalize(&delta, &delta);
            approachPoint.x = 200.0f * delta.x;
            approachPoint.y = 200.0f * delta.y;
            approachPoint.z = 200.0f * delta.z;
            approachPoint.x = approachPoint.x + targetPosition.x;
            approachPoint.y = approachPoint.y + targetPosition.y;
            approachPoint.z = approachPoint.z + targetPosition.z;
            K_FldFrame_AddMovePoint(work->body->moverTask, &approachPoint, 25.6f);
        }
        work->reviveApproachStep = 1;
    case 1:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) != 0) {
            return;
        }
        Y_StParts_FollowerReviveMember(task, work->unitIndex, (s8)work->targetSlot);
        work->reviveApproachStep = 2;
        if (gYFollowersDispersed == 1) {
            Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_EXPLORE);
            return;
        } else if (gYFollowersDispersed == 0) {
            Y_Misc_SetFollowerMode(work->unitIndex, Y_FOLLOWER_MODE_FOLLOW);
            return;
        }
        break;
    case 2:
        work->reviveApproachActive = 0;
        break;
    }
}
#pragma push
#pragma opt_loop_invariants on
/* measured: Y_Misc_FindSamarecarmUser edit instructions 75 -> 0 (opt_common_subs off made the active test fold to two sltu; the row pointer is assigned just before the distance
 * call so the test and the argument share one address; the skill owner is read through gFldUnitsPc[slot] so the hoisted address is rebuilt after the call). */
/* Slot of the nearby follower that can cast Samarecarm and has the most SP (0 when none). Among the other active
 * followers within 500 units of `slotIndex` with SKILL_SAMARECARM usable, the one with the highest SP (datGetSp);
 * returns its slot or 0; callers Y_Misc_UpdateFollowerFollowMode / Y_Misc_UpdateFollowerExploreMode (to see who
 * revives a downed member). */
// FUN_0043C180
short Y_Misc_FindSamarecarmUser(char slotIndex)
{
    FldUnit *self;
    FldUnit *other;
    u16 skillId;
    s32 slot;
    s32 i;
    short best;
    u16 bestScore;
    u16 *skills;
    u16 score;

    best = 0;
    bestScore = 0;
    slot = 1;
    self = &gFldUnitsPc[slotIndex];
    for (; slot < 4; slot++) {
        if (slotIndex != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
                other = &gFldUnitsPc[slot];
                if (K_FldEvent_AreUnitsWithinDist(self, other, 500.0f) == 1) {
                    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slot].charId);
                    for (i = 0; i < 8; i++) {
                        skillId = skills[i];
                        if (skillId != 0 && skillId == SKILL_SAMARECARM && datGetPcSkillUsability((s16)gFldUnitsPc[slot].charId, skillId) == 0) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}

#pragma pop
#pragma push
#pragma opt_loop_invariants on
/* Slot of the nearby follower that can cast Recarm and has the most SP (0 when none). */
// FUN_0043C340
short Y_Misc_FindRecarmUser(char slotIndex)
{
    FldUnit *self;
    FldUnit *other;
    u16 skillId;
    s32 slot;
    s32 i;
    short best;
    u16 bestScore;
    u16 *skills;
    u16 score;

    best = 0;
    bestScore = 0;
    slot = 1;
    self = &gFldUnitsPc[slotIndex];
    for (; slot < 4; slot++) {
        if (slotIndex != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
                other = &gFldUnitsPc[slot];
                if (K_FldEvent_AreUnitsWithinDist(self, other, 500.0f) == 1) {
                    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slot].charId);
                    for (i = 0; i < 8; i++) {
                        skillId = skills[i];
                        if (skillId != 0 && skillId == SKILL_RECARM && datGetPcSkillUsability((s16)gFldUnitsPc[slot].charId, skillId) == 0) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}

#pragma pop
/* Update callback of the 'treasure free proc' task: plays the opened chest's animation (effect model 1 of the
 * object's resource) and releases the field object (K_FldObject_Destroy) when it ended, or at once when the model has no
 * animation. */
// FUN_0043C500
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task)
{
    YArgTaskWork *work;
    ResrcModelChar *resource;
    Model *object;

    work = ((KwlnTask *)task)->workData;
    switch (work->state) {
    case 0:
        resource = (ResrcModelChar *)MT_Scene_GetRes(((YUnitActorData *)work->arg)->resourceId);
        work->resource = resource;
        if (resource == NULL) {
            work->state = 2;
            break;
        }
        object = resource->effects[1];
        if (object == NULL) {
            work->state = 2;
            break;
        }
        mdlAnimSet(object, 0, 1, 0, 0);
        work->state = 1;
    case 1:
        object = work->resource->effects[1];
        if (object == NULL) {
            work->state = 2;
            K_FldObject_Destroy((FldObject*)work->arg);
        } else if ((work->resource->base.flags & RESRC_FLAG_VISIBLE) != 0) {
            if (object->animSlots[0].anim.isAnimEnd == 1) {
                K_FldObject_Destroy((FldObject*)work->arg);
                work->state = 2;
            }
        } else {
            K_FldObject_Destroy((FldObject*)work->arg);
            work->state = 2;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    case 3:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0043C660
void Y_Misc_DestroyTreasureFreeProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_0043C690
KwlnTask *Y_Misc_CreateTreasureFreeProcTask(void *arg)
{
    YArgTaskWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YArgTaskWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_GAME_ROOT_BASE, "treasure free proc", Y_Misc_UpdateTreasureFreeProcTask,
                                              Y_Misc_DestroyTreasureFreeProcTask, work);
        work->state = 0;
        work->arg = arg;
    }
    return task;
}

// Provisional name: 'Free' = no script request, aid or revive approach active; never ran
// FUN_0043C730
s32 Y_Misc_IsFollowerFree(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    if (work->scriptRequested == 1) {
        return 0;
    }
    if (work->aidActive == 1) {
        return 0;
    }
    return work->reviveApproachActive != 1;
}

// FUN_0043C7A0
void Y_Misc_SetFollowerMode(char followerSlot, u8 mode)
{
    YUnitWork *work;

    work = gFldUnitsPc[followerSlot].thinkTask->workData;
    work->mode = mode;
    work->followState = 0;
    work->unused1224 = 0;
    work->exploreState = 0;
    work->unused1221 = 0;
    work->soloBattleState = 0;
}

// FUN_0043C7F0
char Y_Misc_GetThinkModeBySlot(char unitSlot)
{
    char result;

    if (unitSlot == 0) {
        result = 0;
    } else if (unitSlot < 4) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[unitSlot]) == 0) {
            result = Y_FOLLOWER_MODE_INACTIVE;
        } else {
            result = ((YUnitWork *)gFldUnitsPc[unitSlot].thinkTask->workData)->mode;
        }
    } else {
        if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[unitSlot]) == 0) {
            result = Y_FOLLOWER_MODE_INACTIVE;
        } else {
            result = ((YUnitWork *)gFldUnitRows86e6a0[unitSlot].thinkTask->workData)->enemyMode;
        }
    }
    return result;
}

// Provisional name: whether slot 0 is the MAXIMUM hp (needs a damaged hero) and whether the name's 'Hp' fits slot 0
// FUN_0043C910
u32 Y_Misc_GetFieldUnitHp(char slot)
{
    /* retail view (config/retail_view_allowlist.txt): this unit returns the call's word unnarrowed. */
    extern u32 datGetMaxHp(s16 pcId);
    u32 result;
    s32 slotIndex = slot;

    if (slot == 0) {
        result = datGetMaxHp(PC_HERO);
    } else if (slot < 4) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[slotIndex]) == 0) {
            result = 0;
        } else {
            result = gFldUnitsPc[slotIndex].genusBase->unit->hp;
        }
    } else {
        if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[slotIndex]) == 0) {
            result = 0;
        } else {
            result = gFldUnitRows86e6a0[slotIndex].genusBase->unit->hp;
        }
    }
    return result;
}

#pragma push
#pragma opt_loop_invariants on
/* W373/W419 measured propagation off: nd34998/object43300; on: nd35860/object44904; on matches retail frame -0x1f0 vs off -0x240. */
#pragma opt_propagation on
/* W419 negative: sinking the case29 float local after Y_Misc_EaseVec2 regressed nd35564/object44892 to nd35841/object44900; reverted. */
/* W419 negative: sinking the case23 float local after Y_StParts_DrawFloorListRow regressed nd35547/object44884 to nd35927/object44900; reverted. */
/* W419 negative: reordering the case27 post-call float assignments regressed nd35547/object44884 to nd35800/object44872; reverted. */
/* W419 negative: whole float-census sink candidate (case27/case29 survivors after calls; case23 helper int) regressed nd35545/object44884 (rate .791930) to nd35785/object44864 (rate .797633); reverted. */
#pragma pop
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_common_subs reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
/* W373 singles base 2419/3208; loop 2428/3208; common 2617/3520; life 2419/3208; propagation 2363/3164; strength 2419/3208; dead 2424/3208. */
#pragma opt_propagation off
#pragma pop
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 3031/3984; loop 3031/3984; common 3342/4200; life 3032/3984; propagation 3102/3900; strength 3031/3984; dead 2995/3984. */
#pragma opt_dead_assignments off
#pragma pop

#pragma opt_dead_assignments reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma pop
/* W409 measured: baseline NONMATCHING 2080/2160 nd1425; local DAT_0086edf4 uses 2104/2160 nd1405. */
/* W409 measured: baseline NONMATCHING 1696/1760 nd1190; local DAT_0086edf4 + DAT_0086ef10 uses 1752/1760 nd1125. */
#pragma push
/* W373 singles base 4381/5952; loop 4381/5952; common 4521/6152; life 4379/5952; propagation 4377/5944; strength 4381/5952; dead 4377/5944; pair life+prop 4376/5944; life+dead 4376/5944; prop+dead 4377/5944. */
#pragma opt_lifetimes on
#pragma opt_propagation off
/* W414 YMisc negative: Y_StParts_ReplanRouteChase is present after the 0x15, 0x14, and outer Y_StParts_SwitchRouteChaseTarget paths in retail; direct-call source variants measured object 6028/5968 (over window), with no under-window shape found. */
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_propagation reset
/* Measured: propagation moves the zero initialization ahead of the work-data load (nd 8). */
#pragma push
#pragma opt_propagation off
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
/* W373 singles base 330/488; loop 330/488; common 327/500; life 330/488; propagation 330/488; strength 330/488; dead 330/488. */
#pragma pop
#pragma opt_common_subs reset
#pragma push
/* W373 singles base 398/600; loop 398/600; common 417/620; life 398/600; propagation 394/608; strength 398/600; dead 394/596; pair propagation+dead 394/608. */
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_propagation reset
#pragma opt_dead_assignments reset
#pragma push
#pragma opt_loop_invariants on
/* W212: first divergence is the prologue (ours 0x100-byte frame, retail 0x150);
 * the missing 0x50 bytes are live search-state/aggregate structure, not a transfer
 * from the scalar Y_Misc_PickFollowerDirectionLeftHand template. */
/* W373 singles base 683/912; loop 683/912; common 783/1016; life 683/912; propagation 674/908; strength 683/912; dead 674/908; pair propagation+dead 674/908. */
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_propagation reset
#pragma opt_dead_assignments reset
/* measured opt_loop_invariants on: 880/864 nd650; off: 864/864 nd109; + opt_lifetimes on: 864/864 nd77; retained */
#pragma opt_loop_invariants off
#pragma opt_lifetimes on
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop

/* W212: first divergence is offset 40 (global-base setup and saved work pointer);
 * the 260-byte object deficit confirms a full four-direction path reconstruction,
 * not the matched Y_Misc_PickFollowerDirectionLeftHand dispatch idiom. */
#pragma push
/* W373 singles base 1697/2260; loop 1697/2260; common 1909/2600; life 1697/2260; propagation 1625/2208; strength 1697/2260; dead 1713/2252. */
#pragma opt_propagation off
#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma pop
#pragma opt_propagation reset
#undef fStack_20
#undef fStack_1c
#undef fStack_18
#undef fStack_10
#undef fStack_c
#undef fStack_8
#undef fStack_90
#undef fStack_8c
#undef fStack_88

#pragma push
/* W373 singles base 432/616; loop 432/616; common 405/620; life 432/616; propagation 426/604; strength 432/616; dead 432/616; pair common+prop 405/620. */
#pragma opt_propagation off
#pragma pop
#pragma opt_common_subs reset
#pragma opt_propagation reset
#pragma push
/* W373 singles base 338/592; loop 338/592; common 500/736; life 338/592; propagation 399/596; strength 338/592; dead 113/588. */
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_dead_assignments reset
#pragma push
/* W373 singles base 2278/2876; loop 2278/2876; common 2434/3048; life 2287/2860; propagation 2261/2868; strength 2278/2876; dead 2285/2880. */
#pragma opt_propagation off
/* W212: hoisting the first-loop invariants and preserving its distinct one/five
 * values improved nd287 -> nd283 (340 -> 332 bytes).  The remaining offset-0
 * divergence is the combined retail preheader; no window growth was introduced. */
#pragma pop
#pragma opt_propagation reset
#pragma push
/* W380 measured Y_StParts_SaveThinkStates: pre-closure 336/243; loop_invariants on 336/243 (window 416). Restores a setting lost when a leaked file-scope pragma was closed. */
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_loop_invariants reset

#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 172/248; loop 172/248; common 190/284; life 152/248; propagation 168/240; strength 172/248; dead 172/248; pair life+prop 145/240. */
#pragma opt_lifetimes on
#pragma opt_propagation off

#pragma pop
#pragma opt_lifetimes reset
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 776/1060; loop 776/1060; common 803/1112; life 776/1060; propagation 768/1052; strength 776/1060; dead 754/1056; pair propagation+dead 768/1052. */
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_dead_assignments reset
#pragma push
#pragma opt_lifetimes on
#pragma pop

#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 1965/2932; loop 1965/2932; common 2111/3096; life 1965/2932; propagation 1965/2932; strength 1965/2932; dead 1964/2932. */
#pragma opt_dead_assignments off
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma pop

#pragma opt_dead_assignments reset

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

// Native `(u8)` conversion of the float local costs +4 bytes (624/608 versus 620/608); retail keeps the expanded conversion.
#pragma opt_propagation reset
#pragma push
/* W380 measured: without 632/608 nd408 (OVER window); opt_loop_invariants off 608/608 nd284.
   Restores the setting this function previously received from a leaked file-scope pragma. */

#pragma pop
#pragma opt_loop_invariants reset









// MWCC b210 floor: the sole residual is commutative addu $v0,$a0,$v0 versus retail's
// addu $v0,$v0,$a0.






#pragma opt_lifetimes reset



#pragma opt_lifetimes reset
#pragma opt_propagation reset

#pragma opt_lifetimes reset





#pragma opt_common_subs reset

#pragma opt_lifetimes reset

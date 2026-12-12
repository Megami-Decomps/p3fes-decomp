#include "Kosaka/Field/k_field.h"
#include "include_asm.h"
#include "Graphics/Model/mdlManager.h"
#include "rw/rwplcore.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_unit.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Main/g_data.h"
#include "Main/admini.h"
#include "rw/rprandom.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "h_fade.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Script/scrScriptProcess.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Yajima/y_stparts.h"
#include "Kosaka/k_vpad.h"
#include "Graphics/Model/mdlEffect.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Main/Game/game_support.h"
#include "Yajima/y_misc.h"
#include "Kosaka/k_support.h"
#include "Kosaka/k_assert.h"
#include "h_cdvd.h"
#include "g_flags.h"
#include "Yajima/y_timeLimit.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/Field/k_minorIds.h"

static RwV3d sFldCameraStartPosition = { 0.0f, 6e+01f, -1e+02f }; // 0067f5b8

extern u32 K_Scene_IsBossFloor(void);
#include "Kernel/Kwln/kwlnTask.h"
extern u32 gDungeonSequenceFlag;
#include "temporary.h"
#include "h_permixefc.h"
#include "Event/mt_evtPMFileReader.h"
#include "Event/mt_evtMain.h"
#include "rwEngineCalls.h"
extern void H_Snd_StopChannelFade10();

extern void K_Encount_ClearTasksAndFollowerState(void);
static u32 sFieldScriptPhase; // 007ce24c. Script phase of the field root: states 3 / 5 / 8 / 11 / 15 of K_Field_UpdateRootTask write 0 / 3 / 1 / 2 / 1; read by K_Field_GetScriptPhase (script command 215)


extern void K_Fldrc_RequestFldPac(s16 majorId, s16 minorId);
extern void K_FldUnit_DestroyPcMdl(s32 unitId);
extern void MT_Scene_Load(s32 majorId, s32 minorId);
extern s32 K_FldFrame_CtlGetXGrid(KwlnTask* collisCtlTask);
extern s32 K_FldFrame_CtlGetZGrid(KwlnTask* collisCtlTask);
extern void Y_TimeLimit_Stop(void);
extern void H_Snd_StopBgmFade(s16 fadeDuration);
extern u8 H_Snd_StopChannelNow(s16 channelIndex, s16 mappedChannelIndex);
extern void nowLoadingRequestFadeOut(KwlnTask* task);
extern void K_FldDungeon_DestroyBattleEffectTasks(void);
extern void fclMiscCancelActiveMessage(void);
extern void fclMiscPruneRequests(void);

extern u32 K_Data_IsSoundStreamLoaded(void);
extern HCdvd* K_VPad_RequestFieldScript(u16 majorId);
extern s32 K_VPad_InstallFieldScript(HCdvd* request, u16 majorId);
extern u32 K_FldEvent_RequestTableData(u16 majorId, u16 minorId);
extern u32 K_FldEvent_InstallTableData(void* request);
extern KwlnTask* nowLoadingCreateTask(void);
extern KwlnTask* K_FldCamera_CreateFieldCameraControlerTask(KwlnTask* parent);
extern s32 K_FldUnit_SetupPcUnits(void);
extern void K_FldFrame_StartFieldAmbience(void);
extern KwlnTask* K_FldDungeon_CreateTransWallCtlTask(KwlnTask* parentTask, KwlnTask* collisCtlTask);
extern KwlnTask* K_Support_CreateSupporterProcTask(KwlnTask* parent);
extern u32 K_Support_IsSupporterReady(KwlnTask* task);
// Provisional name: could equally be a literal aggregate {32.0f, 251.0f} in the caller (MWCC keeps such initialisers in small data); the name states the role, not the type
extern RwV2d sSmapWindowOrigin;

static Field sField; // 00869f60

// FUN_001b90f0
void K_Field_Init()
{
    memset(&sField, 0, sizeof(Field));
}

// FUN_001b9120
Field* K_Field_Get(void)
{
    return &sField;
}

// FUN_001B9130
u32 K_Field_GetScriptPhase(void)
{
    return sFieldScriptPhase;
}
/* Sets gFldPadRunSpeedScale, gFldPadDefaultMoveSpeed (128 x scale) and gFldPadCameraTurnStep: fixed values in the
 * Kyoto hot spring (0.08) and the school halls / dorm floors (0.2), otherwise 0.2 x the camera-to-hero distance
 * (clamped 720 .. 1100) / 1100. */
// FUN_001b9140
void K_Field_SetPadMoveSpeed(u16 majorId, u16 minorId)
{
    f32 scale;
    f32 distance;
    RwV3d cameraPosition;
    RwV3d delta;
    RwMatrix* cameraMatrix;

    scale = 0.0f;
    if (K_FldUnit_HasResources(&gFldUnitsPc[FLDUNIT_PC_HERO]))
    {
        cameraMatrix = RwFrameGetLTM((RwFrame*)kwlnGetMainCamera()->object.object.parent);
        cameraPosition = cameraMatrix->pos;
        delta.x = mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.x -
                  cameraPosition.x;
        delta.y = mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.y -
                  cameraPosition.y;
        delta.z = mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.z -
                  cameraPosition.z;
        distance = RwV3dLength(&delta);
        if (distance < 720.0f)
        {
            distance = 720.0f;
        }
        if (distance > 1100.0f)
        {
            distance = 1100.0f;
        }
        scale = 0.2f * (distance / 1100.0f);
    }

    if (majorId == FLD_MAJOR_GODAIGO && minorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
    {
        gFldPadRunSpeedScale = 0.08f;
        gFldPadDefaultMoveSpeed = 10.24f;
        gFldPadCameraTurnStep = 4.0f;
    }
    else if ((majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_MAIN_LOBBY) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_ENTRANCEWAY) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_HALLWAY_2F) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_HALLWAY_1F) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_HALLWAY_1F_11) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_CORRIDOR_1F) ||
             (majorId == FLD_MAJOR_SCHOOL && minorId == FLD_MINOR_SCHOOL_HALLWAY_1F_20) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_LOUNGE) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_2F) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_3F) ||
             (majorId == FLD_MAJOR_DORM && minorId == FLD_MINOR_DORM_HALLWAY_4F))
    {
        gFldPadRunSpeedScale = 0.2f;
        gFldPadDefaultMoveSpeed = 25.6f;
        gFldPadCameraTurnStep = 4.0f;
    }
    else if (scale > 0.0f)
    {
        gFldPadRunSpeedScale = scale;
        gFldPadDefaultMoveSpeed = 128.0f * scale;
        gFldPadCameraTurnStep = 4.0f;
    }
    else
    {
        gFldPadRunSpeedScale = 0.2f;
        gFldPadDefaultMoveSpeed = 25.6f;
        gFldPadCameraTurnStep = 4.0f;
    }

}
// FUN_001b9480
void* K_Field_UpdateRootTask(KwlnTask* fldRootTask)
{
    FldRootWork* work;
    s32 eventMajorId;
    s32 eventMinorId;
    s32 eventSetupId;
    s32 eventAltMinorId;
    s32 i;

    work = (FldRootWork*)fldRootTask->workData;
    switch (work->state)
    {
        case FLDROOT_STATE_READ_EVENT_FIELD:
            if (evtPMFileReaderIsReady(work->sceneResource) != 0)
            {
                if (evtPMFileReaderGetEventField(work->sceneResource, &eventMajorId, &eventMinorId, &eventSetupId,
                                  &eventAltMinorId) == 1)
                {
                    if (eventMajorId == 0)
                    {
                        K_Assert("k_field.c", 0x125);
                    }
                    work->majorId = eventMajorId;
                    work->minorId = eventMinorId;
                    work->fieldVariant = eventSetupId;
                    work->altMinorId = eventAltMinorId;
                    K_Fldrc_RequestFldPac(work->majorId, work->minorId);
                    for (i = 0; i < 4; i++)
                    {
                        K_FldUnit_DestroyPcMdl(i);
                    }
                    work->state = 2;
                }
                else
                {
                    K_Assert("k_field.c", 0x135);
                }
            }
            break;

        case FLDROOT_STATE_WAIT_SOUND_AND_EFFECTS:
            if (K_Data_IsSoundStreamLoaded() == 0 || K_Data_ChkFldBaseMdlStream() == 0 || K_FldDungeon_CreateBattleEffectTasks() == 0 ||
                K_FldDungeon_AreBattleEffectTasksLoaded() == 0)
            {
                break;
            }
            work->state++;
            // fall through
        case FLDROOT_STATE_WAIT_FIELD_PACK:
            if (K_Fldrc_IsFldPacLoaded() == 0)
            {
                break;
            }
            work->scriptRequest = K_VPad_RequestFieldScript(work->majorId);
            work->state++;
            // fall through
        case FLDROOT_STATE_INSTALL_FIELD_SCRIPT:
            if (K_VPad_InstallFieldScript(work->scriptRequest, work->majorId) == 0)
            {
                break;
            }
            work->scriptRequest = 0;
            /* States 3, 5, 8 and 11 publish phases 0, 3, 1 and 2 and may start a fresh field init task
             * (not a resume). All require fieldBuffer; 3 and 8 also require no event scene. States 3, 5
             * and 11 run a private copy, 8 runs in place. Procedure = minor - 1 except on majors 20..28
             * and 40..48: use minor - 50 for minor >= 50, skip 1..49. For minor 0 there, state 8 can run a
             * copy of the dungeon floor script and 11 runs the block script in place. Keyfree state 15
             * runs minor - 1 in place. */
            sFieldScriptPhase = FLD_SCRIPT_PHASE_BEFORE_SCENE;
            if (work->sceneResource == 0 && sField.fieldBuffer != 0)
            {
                if ((work->majorId >= 0x14 && work->majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50) ||
                    (work->majorId >= FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN && work->majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50))
                {
                    work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer,
                                                                      sField.fieldBufferSize, work->minorId - 0x32);
                }
                else if (work->majorId < 0x14 || (work->majorId > FLD_MAJOR_JOURNEY_BLOCK_LAST && work->majorId < FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN) ||
                         work->majorId > FLD_MAJOR_ANSWER_BLOCK_LAST)
                {
                    work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer,
                                                                      sField.fieldBufferSize, work->minorId - 1);
                }
            }
            work->state++;
            // fall through
        case FLDROOT_STATE_LOAD_SCENE:
            if (work->sceneResource == 0 && work->loadRequest != 0 && kwlnTaskExists(work->loadRequest) == 1)
            {
                break;
            }
            work->tableRequest = K_FldEvent_RequestTableData(work->majorId, work->minorId);
            MT_Scene_Load(work->majorId, work->minorId);
            MT_Scene_SetFieldVariant(work->fieldVariant);
            if (work->altMinorId != 0)
            {
                MT_Scene_SetAltMinorId(work->altMinorId);
            }
            else
            {
                work->altMinorId = K_Fldrc_GetAltMinorId(work->majorId, work->minorId);
                MT_Scene_SetAltMinorId(work->altMinorId);
            }
            work->nowLoadingTask = nowLoadingCreateTask();
            work->state++;
            // fall through
        case FLDROOT_STATE_WAIT_SCENE_LOADED:
            if (K_FldEvent_InstallTableData((void*)work->tableRequest) == 0)
            {
                break;
            }
            work->tableRequest = 0;
            if (MT_Scene_TryLoadFinish() == 0)
            {
                break;
            }
            sFieldScriptPhase = FLD_SCRIPT_PHASE_SCENE_LOADED;
            if (sField.fieldBuffer != 0)
            {
                if ((work->majorId >= 0x14 && work->majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50) ||
                    (work->majorId >= FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN && work->majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50))
                {
                    work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer,
                                                                      sField.fieldBufferSize, work->minorId - 0x32);
                }
                else if (work->majorId < 0x14 || (work->majorId > FLD_MAJOR_JOURNEY_BLOCK_LAST && work->majorId < FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN) ||
                         work->majorId > FLD_MAJOR_ANSWER_BLOCK_LAST)
                {
                    work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer,
                                                                      sField.fieldBufferSize, work->minorId - 1);
                }
            }
            work->state++;
            // fall through
        case FLDROOT_STATE_CREATE_CAMERA_AND_PC_UNITS:
            if (work->loadRequest != 0 && kwlnTaskExists(work->loadRequest) == 1)
            {
                break;
            }
            sField.cameraCtlTask = K_FldCamera_CreateFieldCameraControlerTask(fldRootTask);
            K_FldCamera_ApplySceneCameraResource();
            if (work->sceneResource == 0)
            {
                K_FldUnit_CreatePcUnits(work->entryId);
            }
            work->state++;
            // fall through
        case FLDROOT_STATE_SETUP_PC_UNITS:
            if (K_FldUnit_SetupPcUnits() == 0)
            {
                break;
            }
            K_FldUnit_ShowPcModels();
            if (work->sceneResource != 0)
            {
                if (datGetFlag(FLG_CLND_ACTION_RUNNING) == 1)
                {
                    break;
                }
                if (work->fadeInHold == 1)
                {
                    break;
                }
                if (evtPMFileReaderIsKnownEventKey(work->sceneResource) == 0)
                {
                    K_FldFrame_StartFieldBgm();
                }
                K_FldFrame_StartFieldAmbience();
                nowLoadingRequestFadeOut(work->nowLoadingTask);
                work->nowLoadingTask = 0;
                work->transitionTask = evtEventViewerCreateTask(fldRootTask, work->sceneResource);
                work->state = 14;
            }
            else
            {
                K_FldCamera_SetPlayerResrcByTypeid(sField.cameraCtlTask, gFldUnitsPc[0].resrc->base.resTypeId);
                K_FldCamera_CreateRotationToPlayerHeadingTask(fldRootTask, 1, -1);
                work->state++;
            }
            break;
        /* 51/4: init proc 3 here; hit row 1 selects battle proc 26. See docs/modder-joins.md#guardian-floor. */
        case FLDROOT_STATE_START_PARTY_READY_SCRIPT:
            sFieldScriptPhase = FLD_SCRIPT_PHASE_PARTY_READY;
            if (work->sceneResource == 0 && sField.fieldBuffer != 0)
            {
                if ((work->majorId >= 0x14 && work->majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50) ||
                    (work->majorId >= FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN && work->majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50))
                {
                    work->loadRequest = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer, work->minorId - 0x32);
                }
                else if (work->majorId < 0x14 || (work->majorId > FLD_MAJOR_JOURNEY_BLOCK_LAST && work->majorId < FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN) ||
                         work->majorId > FLD_MAJOR_ANSWER_BLOCK_LAST)
                {
                    work->loadRequest = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer, work->minorId - 1);
                }
                else if (work->minorId == 0)
                {
                    if (K_FldDungeon_GetScrMemory() != 0)
                    {
                        work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, K_FldDungeon_GetScrMemory(),
                                                                          K_FldDungeon_GetScrSize(), FLDDNG_PROC_FLOOR_INIT);
                    }
                    work->blockScriptRequest =
                        K_FldDungeon_RequestBlockScript(K_FldDungeon_GetCurrentFloorData()->blockId);
                }
            }
            work->state++;
            // fall through
        case FLDROOT_STATE_CREATE_FIELD_TASKS:
            if (work->sceneResource == 0 && work->loadRequest != 0 && kwlnTaskExists(work->loadRequest) == 1)
            {
                break;
            }
            sField.transWallTask = K_FldDungeon_CreateTransWallCtlTask(fldRootTask, gFldUnitsPc[0].resrc->collisCtlTask);
            datSetFlag(FLG_FIELD_SHORTEN_REAPER_LIMIT, 0);
            sField.reaperTask = K_FldUnit_CreateEnemyPopSchedulerTask(fldRootTask);
            K_FldDungeon_PlaceTeleportPad();
            K_FldObject_PlaceFloorObjects();
            sField.supporterTask = K_Support_CreateSupporterProcTask(fldRootTask);
            if (K_Support_FieldHasPartyPanel() == 1)
            {
                sField.partyPanelTask = h_permixefcCreatePartyPanelDrawProcTask(fldRootTask);
                h_permixefcSetPartyPanelVisible(sField.partyPanelTask, 0);
            }
            if (work->majorId < FLD_MAJOR_BATTLE_FIELD_BASE)
            {
                sField.areaPanelTask = h_permixefcCreateAreaPanelDrawProcTask(fldRootTask);
                K_Support_ShowAreaName(-1);
                h_permixefcSetAreaPanelVisible(sField.areaPanelTask, 0);
            }
            if (work->majorId == FLD_MAJOR_GODAIGO && work->minorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
            {
                work->spawnTask = Y_StParts_CreateKyotoNpcModeReadProcTask(fldRootTask);
            }
            sField.mapTask = Y_Misc_CreateSmapDrawProcTask(fldRootTask, sSmapWindowOrigin);
            work->state++;
            // fall through
        case FLDROOT_STATE_WAIT_READY_FADE_IN:
            if (K_FldUnit_IsEnemyPopReady(sField.reaperTask) == 0)
            {
                break;
            }
            K_FldUnit_SetEnemyPopPaused(sField.reaperTask, 1);
            Y_StParts_SetEnemiesPaused(1);
            if (K_FldDungeon_IsRequestLoaded(work->blockScriptRequest) == 0)
            {
                break;
            }
            if (K_Support_IsSupporterReady(sField.supporterTask) == 0)
            {
                break;
            }
            K_Support_SetPeriodicDisabled(sField.supporterTask, 1);
            if (K_Support_FieldHasPartyPanel() == 1)
            {
                if (h_permixefcIsPartyPanelReady(sField.partyPanelTask) == 0)
                {
                    break;
                }
                K_Support_RefreshPartyPanel();
            }
            if (work->majorId == FLD_MAJOR_GODAIGO && work->minorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING && kwlnTaskExists(work->spawnTask) == 1)
            {
                break;
            }
            if (sField.mapTask != 0 && Y_Misc_IsSmapDrawReady() == 0)
            {
                break;
            }
            if (datGetFlag(FLG_CLND_ACTION_RUNNING) == 1)
            {
                break;
            }
            if (work->fadeInHold == 1)
            {
                break;
            }
            K_FldUnit_RebuildEventGrid();
            K_FldFrame_StartFieldBgm();
            K_FldFrame_StartFieldAmbience();
            if (work->majorId == FLD_MAJOR_DUNGEON && work->minorId == FLD_MINOR_DUNGEON_FIRST_FLOOR)
            {
                clndTartarusEntranceLoadStub();
            }
            K_Field_SetPadMoveSpeed(work->majorId, work->minorId);
            nowLoadingRequestFadeOut(work->nowLoadingTask);
            work->nowLoadingTask = 0;
            H_Fade_FadeIn();
            if (work->majorId == FLD_MAJOR_DUNGEON && work->minorId == FLD_MINOR_DUNGEON_FIRST_FLOOR)
            {
                H_Fade_SetDuration(0x28);
            }
            work->state++;
            break;

        case FLDROOT_STATE_START_FIELD_SCRIPT:
            if (H_Fade_IsFadeOutDone() == 0)
            {
                break;
            }
            sFieldScriptPhase = FLD_SCRIPT_PHASE_STARTING;
            if (sField.fieldBuffer != 0)
            {
                if ((work->majorId >= 0x14 && work->majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50) ||
                    (work->majorId >= FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN && work->majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST && work->minorId >= FLD_MINOR_BLOCK_FIXED_50))
                {
                    work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer,
                                                                      sField.fieldBufferSize, work->minorId - 0x32);
                }
                else if (work->majorId >= 0x14 && work->majorId <= FLD_MAJOR_JOURNEY_BLOCK_LAST && work->minorId == 0)
                {
                    work->loadRequest = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, work->blockScriptRequest->request.fileMemory, 0);
                }
                else if (work->majorId >= FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN && work->majorId <= FLD_MAJOR_ANSWER_BLOCK_LAST && work->minorId == 0)
                {
                    work->loadRequest = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, work->blockScriptRequest->request.fileMemory, 0);
                }
                else if (work->majorId < 0x14 || (work->majorId > FLD_MAJOR_JOURNEY_BLOCK_LAST && work->majorId < FLD_MAJOR_ANSWER_BLOCK_SCRIPT_MIN) ||
                         work->majorId > FLD_MAJOR_ANSWER_BLOCK_LAST)
                {
                    work->loadRequest = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer,
                                                                      sField.fieldBufferSize, work->minorId - 1);
                }
            }
            work->state++;
            break;

        case FLDROOT_STATE_START_CONTROL:
            if (work->loadRequest != 0)
            {
                if (kwlnTaskExists(work->loadRequest) == 1)
                {
                    break;
                }
                if (work->blockScriptRequest != 0)
                {
                    H_Cdvd_Destroy(work->blockScriptRequest);
                    work->blockScriptRequest = 0;
                }
            }
            sField.playerPadTask =
                K_VPad_CreateTask(fldRootTask, gFldUnitsPc[0].resrc->collisCtlTask, gFldUnitsPc[0].mdl);
            sField.eventTask = K_FldEvent_CreateTasks(fldRootTask);
            K_FldUnit_SetEnemyPopPaused(sField.reaperTask, 0);
            K_Support_SetPeriodicDisabled(sField.supporterTask, 0);
            Y_StParts_SetEnemiesPaused(0);
            Y_Misc_SetFollowersPausedExcept(0, 0);
            if (sField.mapTask != 0 && sField.mapObjectsEnabled == 0)
            {
                Y_Misc_SetSmapDrawVisible(sField.mapTask, 1);
            }
            if (sField.partyPanelTask != 0)
            {
                h_permixefcSetPartyPanelVisible(sField.partyPanelTask, 1);
            }
            if (sField.areaPanelTask != 0)
            {
                h_permixefcSetAreaPanelVisible(sField.areaPanelTask, 1);
            }
            Y_TimeLimit_SetFrozen(0);
            Y_TimeLimit_SetPaused(0);
            work->state++;
            break;

        case FLDROOT_STATE_RUNNING:
            if (work->shouldShutdown != 0)
            {
                work->state = 0x12;
            }
            break;

        case FLDROOT_STATE_WAIT_EVENT_SCENE:
            if (kwlnTaskExists(work->transitionTask) == 1)
            {
                break;
            }
            if (evtMainIsKeyfreeSet() == 0)
            {
                work->state = 0x12;
            }
            else
            {
                K_FldFrame_StartFieldBgm();
                K_FldFrame_StartFieldAmbience();
                clndAbortAction();
                scrAllReleaseScript();
                work->entryId = evtMainGetKeyfreeStartPos();
                K_FldUnit_CreatePcUnits(work->entryId);
                K_FldCamera_ApplySceneCameraResource();
                if (work->majorId < FLD_MAJOR_BATTLE_FIELD_BASE)
                {
                    sField.areaPanelTask = h_permixefcCreateAreaPanelDrawProcTask(fldRootTask);
                    K_Support_ShowAreaName(-1);
                }
                work->state = 0xf;
            }
            break;

        case FLDROOT_STATE_SETUP_PC_AFTER_EVENT:
            if (K_FldUnit_SetupPcUnits() == 0)
            {
                break;
            }
            K_FldUnit_RebuildEventGrid();
            K_FldCamera_SetPlayerResrcByTypeid(sField.cameraCtlTask, gFldUnitsPc[0].resrc->base.resTypeId);
            K_FldCamera_CreateRotationToPlayerHeadingTask(fldRootTask, 1, -1);
            sFieldScriptPhase = FLD_SCRIPT_PHASE_PARTY_READY;
            if (sField.fieldBuffer != 0)
            {
                work->loadRequest = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, sField.fieldBuffer, work->minorId - 1);
            }
            work->state = 0x10;
            break;

        case FLDROOT_STATE_WAIT_SCRIPT_AFTER_EVENT:
            if (work->loadRequest != 0 && kwlnTaskExists(work->loadRequest) == 1)
            {
                break;
            }
            sField.transWallTask = K_FldDungeon_CreateTransWallCtlTask(fldRootTask, gFldUnitsPc[0].resrc->collisCtlTask);
            K_Field_SetPadMoveSpeed(work->majorId, work->minorId);
            H_Fade_FadeIn();
            work->state = 0xb;
            break;

        case FLDROOT_STATE_FADE_OUT_CHANGE_SEQ:
            if (H_Fade_IsFadeOutDone() == 0)
            {
                break;
            }
            adminiChangeSeq(ADMINI_SEQ_FIELD, &work->transitionMajorId, 0x1c, 0);
            work->state++;
            break;

        case FLDROOT_STATE_STOP:
            return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}



/* Destroy of the 'field root' task: asks NOW LOADING to fade out, runs the field-end cleanups, destroys all party and
 * enemy units, the event-scene task and the script / pack buffers, destroys the scene (MT_Scene_Destroy) unless the
 * next admini sequence is 2 / 3 / 5, clears gDungeonSequenceFlag and sField.rootTask and frees the work. */
// FUN_001ba3d0
void K_Field_DestroyRootTask(KwlnTask* fldRootTask)
{
    FldRootWork* work;

    work = (FldRootWork*)fldRootTask->workData;
    if (work->nowLoadingTask != 0)
    {
        nowLoadingRequestFadeOut(work->nowLoadingTask);
    }
    Y_TimeLimit_SetFrozen(1);
    Y_TimeLimit_SetPaused(1);
    fclMiscCancelActiveMessage();
    fclMiscPruneRequests();
    H_SndFieldTeardownNoop();
    H_Snd_StopChannelFade10(4, 0);
    if ((work->majorId == FLD_MAJOR_ANSWER_DORM && work->minorId == FLD_MINOR_ANSWER_DORM_LOUNGE) ||
        gDungeonSequenceFlag != 0)
    {
        K_FldUnit_ResetPcModelSlots();
    }
    K_FldUnit_DestroyAllPc();
    K_FldUnit_DestroyAllEc();
    Y_StParts_DestroyKyotoNpcRows();
    if (work->sceneResource != 0)
    {
        kwlnTaskDestroyWithHierarchy(work->sceneResource);
    }
    K_VPad_ReleaseFieldBuffer();
    K_Fldrc_DestroyFldPac();
    printf("next seq--------------------->%d\n", adminiGetNextSeqId());
    if (adminiGetNextSeqId() != ADMINI_SEQ_FIELD &&
        adminiGetNextSeqId() != ADMINI_SEQ_FIELD2 &&
        adminiGetNextSeqId() != ADMINI_SEQ_DUNGEON)
    {
        MT_Scene_Destroy();
    }
    if ((work->majorId == FLD_MAJOR_ANSWER_DORM && work->minorId == FLD_MINOR_ANSWER_DORM_LOUNGE) ||
        gDungeonSequenceFlag != 0)
    {
        MT_Scene_Destroy();
        gDungeonSequenceFlag = 0;
    }
    if (work->majorId >= 0x1e)
    {
        if (work->majorId < FLD_MAJOR_BATTLE_EFFECT_END_EXCLUSIVE &&
            K_FldDungeon_GetCurrentFloor() == 0)
        {
            K_FldDungeon_DestroyBattleEffectTasks();
        }
    }
    mdlEffectClearLayer(0);
    mdlEffectClearLayer(2);
    mdlEffectClearLayer(3);
    mdlEffectClearLayer(5);
    func_004cb930(kwlnGetMainCamera()->object.object.parent);
    sField.rootTask = NULL;
    RwFree(fldRootTask->workData);
}

/* Clears sField and creates the 'field root' task with an FldRootWork; with an eventId it starts the event reader
 * (state 0), otherwise it stores majorId / minorId / entry / setup / alt ids, the dungeon room limits and teleport
 * chance, requests the field pack and sets state 1; then resets the main camera frame and creates the effect-sound
 * task. */
// FUN_001ba5f0 MATCHING
KwlnTask* K_Field_CreateRootTask(KwlnTask* parentTask, u16 majorId, u16 minorId,
                        u16 entryId, s16 fieldVariant, s16 altMinorId, u32 flags,
                        u8 minRooms, u8 maxRooms, s16 teleportChance, s32 eventId,
                        s32 variantId, s32 subVariantId, s32 useAllocatedTables)
{
    KwlnTask* fldRootTask;
    FldRootWork* workData;
    RwCamera* camera;
    RwV3d clearColor;
    RwMatrixTolerance tolerance;
    RwMatrix* matrix;


    memset(&sField, 0, 0x1148);
    workData = RwCalloc(1, sizeof(*workData), 0x40000);
    if (workData == NULL)
    {
        return NULL;
    }

    fldRootTask = kwlnTaskCreateWithAutoPriority(
        parentTask, KWLN_PRIO_GAME_ROOT_BASE, "field root", K_Field_UpdateRootTask, K_Field_DestroyRootTask,
        workData);
    sField.rootTask = fldRootTask;
    if (eventId >= 1)
    {
        workData->sceneResource = evtPMFileReaderCreateTask(eventId, variantId, subVariantId, useAllocatedTables);
        workData->state = 0;
        workData->eventId = eventId;
    }
    else
    {
        clndAbortAction();
        scrAllReleaseScript();
        workData->majorId = majorId;
        workData->minorId = minorId;
        workData->fieldVariant = fieldVariant;
        workData->altMinorId = altMinorId;
        workData->entryId = entryId;
        sField.flags38 = flags;
        sField.dungeonMinRooms = minRooms;
        sField.dungeonMaxRooms = maxRooms;
        sField.teleportChance = (u16)teleportChance;
        K_Fldrc_RequestFldPac((s16)majorId, (s16)minorId);
        if (majorId >= 0x1e)
        {
            if (majorId < 0x28 &&
                K_FldDungeon_GetCurrentFloor() == 0)
            {
                K_FldDungeon_RequestBattleEffectArchive();
            }
        }
        workData->state = 1;
    }

    clearColor = sFldCameraStartPosition;
    camera = kwlnGetMainCamera();
    func_004cb930(camera->object.object.parent);
    camera = kwlnGetMainCamera();
    ((RwFrame*)camera->object.object.parent)->modelling.pos = clearColor;
    RwEngineGetMatrixTolerances(&tolerance);
    camera = kwlnGetMainCamera();
    matrix = &((RwFrame*)camera->object.object.parent)->modelling;
    RwMatrixOptimize(matrix, &tolerance);
    camera = kwlnGetMainCamera();
    RwFrameUpdateObjects(camera->object.object.parent);
    K_Encount_ClearTasksAndFollowerState();
    sField.effectSoundTask = K_FldFrame_CreateEplDelayTask(fldRootTask);
    return fldRootTask;
}

/* Removing this pragma leaves K_Field_RequestShutdown at normalized_diff 132 (object 372B); with it, normalized_diff 0 (object 376B) — measured W310. */
// FUN_001ba880
void K_Field_SetShouldShutdown(KwlnTask* fldRootTask, u32 shouldShutdown)
{
    FldRootWork* work;

    work = (FldRootWork*)fldRootTask->workData;
    printf("shutdown field proc\n");

    work->shouldShutdown = shouldShutdown;
}

#pragma opt_loop_invariants on
/* Hides every npc and model resource, stops the time limit, zeroes the filter and clear colour, asks the dungeon task
 * (or the root work: shouldShutdown = 1) to shut the field down, resets the party model slots and fades out the BGM
 * and two sound channels (the 'BACK TO TITLE' path). */
// FUN_001ba8d0 MATCHING
void K_Field_RequestShutdown(void)
{
    ResrcModelNpc* resource;
    Resrc* other;
    FldRootWork* workData;
    KwlnTask* rootTask;
    u32 otherFlags;

    resource = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    other = MT_Scene_GetResListHead(RESRC_TYPE_11);
    Y_TimeLimit_Stop();
    K_Scene_SetFieldResVisible(0, 1);
    while (resource != NULL)
    {
        resource->base.flags &= ~2u;
        if (resource->unkTask != NULL)
        {
            kwlnTaskEnableFlags(resource->unkTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_SELF);
        }
        resource = (ResrcModelNpc*)resource->base.next;
    }
    otherFlags = ~2u;
    while (other != NULL)
    {
        other->flags &= otherFlags;
        other = other->next;
    }
    K_Scene_SetFilterAlpha(0);
    kwlnSetClearColor(0, 0, 0, 0);
    kwlnSetFieldBaseClearColor(0, 0, 0, 0);
    if (gDungeonTask != NULL)
    {
        K_FldDungeon_RequestShutdown();
    }
    else
    {
        rootTask = sField.rootTask;
        workData = (FldRootWork*)rootTask->workData;
        printf("shutdown field proc\n");
        workData->shouldShutdown = 1;
    }
    K_FldUnit_ResetPcModelSlots();
    H_Snd_StopBgmFade(10);
    H_Snd_StopChannelNow(3, 0);
    H_Snd_StopChannelNow(4, 0);
}
#pragma opt_loop_invariants reset

// FUN_001baa50
void K_Field_SetFadeInHold(KwlnTask* fldRootTask, u32 hold)
{
    FldRootWork* work;

    work = (FldRootWork*)fldRootTask->workData;
    printf("shutdown field proc\n");
    work->fadeInHold = hold;
}

// FUN_001baaa0
void K_Field_RequestTransition(KwlnTask* fldRootTask, u16 majorId, u16 minorId, u16 entryId)
{
    FldRootWork* work = (FldRootWork*)fldRootTask->workData;

    K_FldUnit_SuspendThinkTasks();
    work->transitionMajorId = majorId;
    work->transitionMinorId = minorId;
    work->transitionEntryId = entryId;
    work->transitionFieldVariant = 0;
    work->transitionAltMinorId = 0;
    H_Fade_FadeOut();
    H_Fade_SetType(HFADE_ANMAREA);
    work->state = 0x11;
}

// FUN_001bab20. Get field major id by the root field task. Not really used that much, 'gMtScene' is used instead
u16 K_Field_GetMajorId(KwlnTask* fldRootTask)
{
    return ((FldRootWork*)fldRootTask->workData)->majorId;
}

// FUN_001bab30. Get field minor id by the root field task. Not really used that much, 'gMtScene' is used instead
u16 K_Field_GetMinorId(KwlnTask* fldRootTask)
{
    return ((FldRootWork*)fldRootTask->workData)->minorId;
}








// FUN_001bab40
u16 K_Field_GetFieldVariant(KwlnTask* task)
{
    return ((FldRootWork*)task->workData)->fieldVariant;
}

// FUN_001bab50
u16 K_Field_GetAltMinorId(KwlnTask* task)
{
    return ((FldRootWork*)task->workData)->altMinorId;
}

static inline u32 rotateNibble(u32 nibble, s32 steps)
{
    u32 shifted;

    shifted = (nibble & 0xf) << steps;
    return (shifted & 0xf) | (shifted >> 4);
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* measured: K_FldDungeon_RotatePattern edit instructions 190 -> 0 with opt_loop_invariants + opt_lifetimes (hoisted table base and row pointers) */
static const DungeonPatternCell sFldDungeonTileCells[36] = // 0067f600
{
    { 0 },
    { 85, 0, 0, 0, 0 },
    { 221, 0, 0, 0, 0 },
    { 153, 0, 0, 0, 0 },
    { 255, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0 },
    { 71, 0, 0, 0, 0 },
    { 9, 0, 0, 0, 0 },
    { 6, 0, 0, 0, 0 },
    { 12, 0, 0, 0, 0 },
    { 29, 0, 0, 0, 0 },
    { 46, 0, 0, 0, 0 },
    { 77, 0, 0, 0, 0 },
    { 23, 0, 0, 0, 0 },
    { 43, 0, 0, 0, 0 },
    { 142, 0, 0, 0, 0 },
    { 207, 0, 0, 0, 0 },
    { 111, 0, 0, 0, 0 },
    { 159, 0, 0, 0, 0 },
    { 63, 0, 0, 0, 0 },
    { 3, 0, 0, 0, 0 },
    { 79, 0, 0, 0, 0 },
    { 143, 0, 0, 0, 0 },
    { 15, 0, 0, 0, 0 },
    { 47, 0, 0, 0, 0 },
    { 31, 0, 0, 0, 0 },
    { 85, 0, 0, 0, 1 },
    { 71, 0, 0, 1, 2 },
    { 21, 0, 0, 0, 1 },
    { 6, 0, 0, 256, 1 },
    { 46, 0, 0, 0, 256 },
    { 69, 0, 0, 0, 0 },
    { 4, 0, 0, 0, 0 },
    { 8, 0, 0, 0, 0 },
    { 4, 0, 0, 0, 0 },
    { 0 },
};

/* Copies the 3 x 3 tile cells of a room pattern from sFldDungeonTileCells by tile id, then rotates the arrangement
 * (2x2 and 3x3 rings, the 1x2 to 2x1 flip) and the door nibbles of every cell by the number of quarter turns in
 * rotationMask (1 << turns). */
// FUN_001bab60
void K_FldDungeon_RotatePattern(DungeonPattern* pattern, s32 rotationMask)
{
    s32 count;
    s32 i;
    s32 row;
    s32 col;
    u8 value;
    u32 lowNibble;
    u32 highNibble;

    count = 0;
    for (row = 0; row < 3; row++)
    {
        for (col = 0; col < 3; col++)
        {
            pattern->cells[row][col] = sFldDungeonTileCells[pattern->tileIds[row][col]];
        }
    }
    for (i = 0; i < 4; i++)
    {
        if ((1 << i) == rotationMask)
        {
            count = i;
            break;
        }
    }
    if (pattern->width != 1 || pattern->height != 1)
    {
        if (pattern->width == 2 && pattern->height == 2)
        {
            DungeonPatternCell first;

            for (i = 0; i < count; i++)
            {
                first = pattern->cells[0][0];
                pattern->cells[0][0] = pattern->cells[0][1];
                pattern->cells[0][1] = pattern->cells[1][1];
                pattern->cells[1][1] = pattern->cells[1][0];
                pattern->cells[1][0] = first;
            }
        }
        else if (pattern->width == 1 && pattern->height == 2)
        {
            if (count == 1)
            {
                pattern->cells[0][1] = pattern->cells[1][0];
                pattern->cells[1][0] = sFldDungeonTileCells[0];
                pattern->width = 2;
                pattern->height = 1;
            }
            else if (count == 2)
            {
                DungeonPatternCell upper;

                upper = pattern->cells[0][0];
                pattern->cells[0][0] = pattern->cells[1][0];
                pattern->cells[1][0] = upper;
            }
            else if (count == 3)
            {
                pattern->cells[0][1] = pattern->cells[0][0];
                pattern->cells[0][0] = pattern->cells[1][0];
                pattern->cells[1][0] = sFldDungeonTileCells[0];
                pattern->width = 2;
                pattern->height = 1;
            }
        }
        else if (pattern->width == 3 && pattern->height == 3)
        {
            DungeonPatternCell corner;

            for (i = 0; i < count * 2; i++)
            {
                corner = pattern->cells[0][0];
                pattern->cells[0][0] = pattern->cells[0][1];
                pattern->cells[0][1] = pattern->cells[0][2];
                pattern->cells[0][2] = pattern->cells[1][2];
                pattern->cells[1][2] = pattern->cells[2][2];
                pattern->cells[2][2] = pattern->cells[2][1];
                pattern->cells[2][1] = pattern->cells[2][0];
                pattern->cells[2][0] = pattern->cells[1][0];
                pattern->cells[1][0] = corner;
            }
        }
    }
    for (row = 0; row < 3; row++)
    {
        for (col = 0; col < 3; col++)
        {
            value = pattern->cells[row][col].connections;
            lowNibble = rotateNibble(value & 0xf, count);
            highNibble = rotateNibble((value & 0xf0) >> 4, count);
            pattern->cells[row][col].connections = lowNibble | (highNibble << 4);
        }
    }
}
#pragma pop


/* W377: opt_propagation off improves K_FldDungeon_BuildCellRoom (nd3604 -> nd3024; object 4780/4912). */

// Residual MWCC register allocation and loop scheduling differ from retail; accepted floor.
// Candidate bounds now follow the pattern dimensions; remaining mismatch is compiler codegen.
/* W377: stacking opt_loop_invariants on and opt_propagation off improves K_FldDungeon_FindPatternPlacement (nd756 -> nd667; object 996/1168). */

/* W377: stacking opt_common_subs off and opt_lifetimes on improves K_FldDungeon_PlaceRoomsFrom (nd1569 -> nd1551; object 2384/2448). */

/* W377: opt_loop_invariants on improves K_FldDungeon_GenerateLayout (nd439 -> nd431; object 1132/1136). */


/* W377: stacking opt_loop_invariants on and opt_dead_assignments off improves K_FldDungeon_UpdateCellVisibility (nd3513 -> nd2143; object 6328/6352). */



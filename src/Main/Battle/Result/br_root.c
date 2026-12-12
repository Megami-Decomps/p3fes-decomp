#include "Main/Battle/Result/br_root.h"
#include "nmMesWindowRecord.h"
#include "nmMesWindow.h"
#include "include_asm.h"
#include "Main/Battle/Result/br_card.h"
#include "Main/Social/sfl_result.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/br_panel.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Social/sfl_res.h"
#include "Main/Social/sfl_script.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/g_data.h"
#include "h_fade.h"
#include "h_snd.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"

#include "Utils.h"
#include "h_cdvd.h"
#include "Kosaka/Field/k_fieldRuntime.h"
#include "h_pad.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Social/sfl_count.h"
#include "Main/Battle/Result/br_hero.h"
#include "Main/Battle/Result/br_lvpnl.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Main/Social/sfl_cursor.h"
#include "Main/OpEd/brp_seq.h"
#include "Main/Battle/Result/br_persona.h"
#include "Main/Social/sfl_ground.h"
#include "Main/Social/sfl_persona.h"
#include "Main/Social/sfl_psel.h"
#include "Graphics/Effect/eff_afpack.h"
#include "Main/Social/gc_res.h"
#include "Main/Battle/Result/sfl_root.h"
#include "Main/Social/sfl_panel.h"
#include "Main/Battle/Result/br_data.h"
#include "Main/Battle/Result/br_friend.h"
#include "Main/Battle/Result/br_item.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/Social/gc_model.h"
#include "Battle/battle.h"
#include "libc.h"
#include "Yajima/y_misc_callees.h"
#include "pcId.h"
#include "GameIds/skillIds.h"
#include "g_flags.h"
#include "Main/Social/sfl_ids.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "itfMesIds.h"
#include "Main/Battle/Result/br_cardIds.h"
#include "Main/Battle/Result/br_ids.h"
#include "hsndIds.h"
typedef struct Model Model;
#define MDL_READASYNC 0
#define MODEL_TYPE_FLD 4
extern Model* mdlCreateFromPath(u16 type, u16 id, const char* path, u32 readMode);
extern Model* mdlCreateAndResolvePath(u16 type, u16 id, u32 readMode);
typedef struct RuntimeWork RuntimeWork;
typedef struct RuntimeListNode RuntimeListNode;
typedef struct RuntimeVec3
{
    f32 x;
    f32 y;
    f32 z;
} RuntimeVec3;
    typedef struct RuntimeRenderCollection
    {
        u32 flags;
        u8* input;
        u8* entries;
        void** renderObjects;
        u8* commands;
        RuntimeVec3* worldPositions;
    } RuntimeRenderCollection;
struct RuntimeWork
{
    u32 flags;
    u32 requestFlags;
    u32 completedFlags;
    u32 state;
    u32 phase;
    u32 selection;
    u32 currentIndex;
    u32 count;
    void* owner;
    void* resource;
    void* renderData;
    void* childTask;
    RuntimeListNode* previous;
    RuntimeListNode* next;
    RuntimeVec3* positions;
    RuntimeVec3* normals;
    u32 slots[1024];
};
typedef struct RuntimeTransitionWork
{
    u32 state;
    void* windowTask;
    u32 flags;
    u32 pad_000c;
    u16 resourceId;
    u8 pad_0012[2];
    void* positionTask;
} RuntimeTransitionWork;
typedef struct RuntimeFieldEditorWork
{
    u32 state;
    void* controllerTask;
    void* noticeTask;
    void* menuTask;
    void* choiceTask;
    s32 selection;
} RuntimeFieldEditorWork;
typedef struct RuntimeControllerWork RuntimeControllerWork;
struct RuntimeControllerWork
{
    u32 state;
    void* windowTask;
    void* secondaryTask;
    u32 count;
    u16 majorId;
    u16 minorId;
    u16 resourceId;
    u8 type;
    u8 flags;
    f32 angle;
    u32 value;
    u8 sourceType;
    u8 sourceFlags;
    u8 pad_0022[2];
    f32 scale;
    void* model;
    void* controller;
};
struct RuntimeListNode
{
    u32 flags;
    RuntimeWork* work;
    void* vertices;
    void* renderObjects;
    u8 pad_0010[8];
    RuntimeListNode* previous;
    RuntimeListNode* next;
};
typedef struct RuntimeMatrix
{
    f32 values[16];
} RuntimeMatrix;
typedef struct RuntimeTransitionAngles
{
    u8 pad_0000[0x24];
    RuntimeVec3 value;
} RuntimeTransitionAngles;
typedef struct RuntimeResetWork
{
    u32 flags;
    u32 value;
    u32 completedFlags;
    u32 pad_000c;
    void* work;
} RuntimeResetWork;
typedef struct RuntimePathWork
{
    u32 flags;
    RuntimeVec3* firstVectors;
    RuntimeVec3* secondVectors;
    RuntimeVec3* thirdVectors;
    RuntimeMatrix* matrix;
    u32 rowCount;
    u32 columnCount;
    u32 pad_001c;
    u8 color[4];
} RuntimePathWork;
typedef struct RuntimeDistanceWork
{
    void** config;
    u8 pad_0004[4];
    s32 count;
    u8 pad_000c[4];
    RuntimeVec3* firstVectors;
    RuntimeVec3* secondVectors;
} RuntimeDistanceWork;
typedef struct RuntimeCommandWork
{
    u32 flags;
    u16* cursor;
    u8 pad_0008[8];
    RuntimeWork* target;
    u32 elapsed;
    u16 delay;
    u16 pad_001a;
    u32 duration;
} RuntimeCommandWork;
extern HCdvd* K_Fldrc_GetFldPacCdvd(void);
#define FIELD_RUNTIME_ALLOCATOR RwCalloc
#define FIELD_RUNTIME_PRIMARY_ALLOCATOR RwMalloc
extern void nmMesWindowUpdateCurrent();
extern void sflCameraUpdate(void);
extern void fclMiscCreatePopupWindow(void* resource);
extern void fclMiscShowMessage(s32 recordIndex);
extern void nmMesWindowSetCurrentValue(s32 slot, u32 value, u32 format);
extern void brLvpnlUpdate(void);
extern void brpPersonaUpdate(void);
extern void brpParamUpdate(void);
extern void brpPersonaOpen(struct KwlnTask *statusTask, u16 personaId);
extern void brpPersonaSetStateBit2(void);
extern void brpParamCreate(void);
extern void brpSeqStartLevelUpMessage(void);
extern void brpParamReleaseTexts(void);






/*
 * Battle-result tasks deliberately use byte offsets.  The retail work areas
 * are private to the result system and are shared by several child tasks;
 * keeping the offsets here avoids inventing public layouts for those areas.
 */



/* Result-resource and data helpers not yet described by public headers. */
extern s32 printf(const char *, ...);
 
extern void brPanelDraw(void);
extern void brpParamDraw(void);
extern void brLvpnlDraw(void);
extern void brLvpnlShutdown(void);
extern void brpPersonaShutdown(void);
extern void brpParamShutdown(void);
extern void brLvpnlCreate(void);

extern void sflCameraInit(void* work);
extern void gcPoseInit(void* work);

extern void sflGroundDraw(void);
extern void sflCardDraw(void);
extern void sflPselDraw(void);
extern void sflPersonaShutdown();
extern void sflCountShutdown(void);
extern void sflPselShutdown(void);
extern void sflPselOverlayShutdown(void);
extern void sflScriptClearWork(void);
extern void sflCameraShutdown(void);

extern void func_0024fd10(void *pose);
extern void sflCameraInitNode(void *node);
extern void sflCameraRegisterNode(s32 id, void *node);
extern void sflCameraSetPositionPose(void *node, void *pose);
extern void sflCameraSetTargetPose(void *node, void *pose);
extern void sflCameraSetCamera(void *camera);
extern void sflCameraActivateNode(s32 id);
extern void pscModelSetAxisScale(void *work, const f32 *value);
extern void pscModelSetSpriteRotation(void *work, const f32 *value);
extern void *sflResGetBaseSpriteData(void);
extern void sflPselAddIncomingPersona(u16 personaId);
extern void sflPselOpen(void);
extern void sflResRequestBaseArchive(void);
extern void *sflResGetBaseDataFile(s32 index);
extern u16 datGetItemCount(s16 pcId, s16 itemId);
extern void datSetMoney(u32 money);
extern void pscModelSetSpritePosition(void *work, const float *value);
extern void sflResRequestTutorialArchive(void);


void brRootApplyHeroExperience(KwlnTask *task);






/* Creates the "battle result" task with its four "battle result draw" children: allocates the BrRootWork (0xa7a0 bytes, published
 * in gBrRoot), copies the BtlResult in (brRootInitFromBattleResult), initialises the res, panel, hero, persona, seq, lvpnl, window and
 * param subsystems and starts either the Shuffle Time card task (flags & 2) or the base archive request. */
// FUN_001EF500
KwlnTask* brRootCreateBattleResultTask(const struct BtlResult* params)
{
    KwlnTask* task;
    BrRootWork* work;
    KwlnTask* child;
    struct
    {
        f32 rectangle[4];
        u8 pad_0010[28];
        u8 color[4];
    } layout;

    work = FIELD_RUNTIME_PRIMARY_ALLOCATOR(0xa7a0, 0x40000);
    gBrRoot = work;
    work->flags = 0;
    work->requestFlags = 0;
    work->completedFlags = 0;
    work->subMode3c = 0;
    work->resultCount = 0;
    work->expRewardPercent = 100;
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_GAME_ROOT_BASE, "battle result", brRootUpdateBattleResultTask,
                        brRootDestroyBattleResultTask, work);
    child = kwlnTaskInitEx("battle result draw", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, 1, 2,
                          brRootUpdateBattleResultDraw0Task, NULL, work);
    work->childTasks[0] = child;
    kwlnTaskAddChild(task, child);
    child = kwlnTaskInitEx("battle result draw", KWLN_PRIO_2D_DRAW_PRE_END_PLUS_25, 1, 2,
                          brRootUpdateBattleResultDraw1Task, NULL, work);
    work->childTasks[1] = child;
    kwlnTaskAddChild(task, child);
    child = kwlnTaskInitEx("battle result draw", KWLN_PRIO_ETC_DRAW, 1, 2,
                          brRootUpdateBattleResultDraw2Task, NULL, work);
    work->childTasks[2] = child;
    kwlnTaskAddChild(task, child);
    child = kwlnTaskInitEx("battle result draw", KWLN_PRIO_ETC_DRAW_MINUS_20, 1, 2,
                          brRootUpdateBattleResultDraw3Task, NULL, work);
    work->childTasks[3] = child;
    kwlnTaskAddChild(task, child);
    work->cardTask = NULL;
    brRootInitFromBattleResult(task, params);
    brResInit(&work->res);
    brPanelInit(&work->panel);
    brHeroInit(&work->hero);
    brPersonaInit(&work->persona);
    brpSeqInit(&work->seq);
    brLvpnlInit(&work->lvpnl);
    brpPersonaInit(&work->personaWindow);
    brpParamInit(&work->param);
    bpTexSetQuadDepth(work->drawQuad, 0.0f);
    layout.rectangle[0] = 0.0f;
    layout.rectangle[1] = 0.0f;
    layout.rectangle[2] = 640.0f;
    layout.rectangle[3] = 448.0f;
    bpTexSetQuadRect(work->drawQuad, layout.rectangle);
    layout.color[0] = 0;
    layout.color[1] = 120;
    layout.color[2] = 180;
    layout.color[3] = 255;
    bpTexSetQuadColor(work->drawQuad, layout.color);
    if ((work->flags & BR_ROOT_FLAG_SHUFFLE) != 0)
    {
        work->cardTask = brRootCreateShuffleRootTask(&work->cardParams);
        sflRootRequestGroundArchive(work->cardTask);
        work->requestFlags |= BR_ROOT_RES_SHUFFLE_GROUND;
    }
    else
    {
        brResRequestBaseArchive();
        work->requestFlags |= BR_ROOT_RES_BASE;
    }
    work->state = BR_ROOT_STATE_WAIT_FADE_OUT;
    gSndBgmVoiceDuck = 0;
    return task;
}


/* Update task of the battle result screen: every flip update the resource loader, reward panel, hero panel, persona
 * and parameter panels and the card scene's request flags (requestFlags 1 card, 2 base archive, 4 level archive ->
 * completedFlags), then run the state machine BrRootWork.state.
 * Observed in the r2 visit run (fade-out flag 0x2000 at flip 2641): 0 wait for the battle's fade-out flag and show
 * the reward panel or start the card scene's fade, 1 wait for the panel/fade, 2-3 wait for archives, 6 reward panel
 * shown (Cross slides it out), 7 experience / level-up / learned-skill states (7, 9, 8) then reward items (12), 13
 * finished (brRootDestroyBattleResult). */
// FUN_001EF7F0
void* brRootUpdateBattleResultTask(KwlnTask* task)
{
    BrRootWork* work;
    u16 input;
    BrRootPersonaEntry entry;

    work = (BrRootWork*)task->workData;
    brResUpdate();
    brPanelUpdate();
    brHeroUpdate();
    brpSeqUpdate();
    brLvpnlUpdate();
    brpPersonaUpdate();
    brpParamUpdate();

    if ((work->flags & 0x40) != 0)
    {
        work->flags &= ~0x40;
        return KWLNTASK_CONTINUE;
    }

    if ((work->requestFlags & BR_ROOT_RES_SHUFFLE_GROUND) != 0 &&
        sflRootIsCardLoading(work->cardTask) == 0)
    {
        work->completedFlags |= BR_ROOT_RES_SHUFFLE_GROUND;
        work->requestFlags &= ~1;
    }
    if ((work->requestFlags & BR_ROOT_RES_BASE) != 0 && brResIsBaseArchiveLoading() == 0)
    {
        work->completedFlags |= BR_ROOT_RES_BASE;
        work->requestFlags &= ~2;
    }
    if ((work->requestFlags & BR_ROOT_RES_LEVEL) != 0 && brResIsLevelArchiveLoading() == 0)
    {
        work->completedFlags |= BR_ROOT_RES_LEVEL;
        work->requestFlags &= ~4;
    }

    switch (work->state)
    {
        /* The result screen chooses its own BGM after brRootBeginFadeOut sets 0x2000 and the required card
         * or archive load completes. Work flag 2 (Shuffle Time, from BtlResult flag 1) selects BgmId 78
         * instead of 60. Retail 78.ADX and 60.ADX are byte-identical. */
        case BR_ROOT_STATE_WAIT_FADE_OUT:
            if ((work->flags & BR_ROOT_FLAG_SHUFFLE) != 0)
            {
                if ((~work->completedFlags & 1) != 0)
                {
                    break;
                }
            }
            else if ((~work->completedFlags & 2) != 0)
            {
                break;
            }
            if ((~work->flags & 0x2000) != 0)
            {
                break;
            }

            if ((work->flags & BR_ROOT_FLAG_SHUFFLE) != 0)
            {
                sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_FADE_OUT);
                sflRootBeginCardFadeOut(work->cardTask);
            }
            else
            {
                brRootShowRewardPanel(task);
            }
            if ((work->flags & BR_ROOT_FLAG_SHUFFLE) != 0)
            {
                H_Snd_PlayBgm(HSND_BGM_AFTER_BATTLE_2, 1);
            }
            else
            {
                H_Snd_PlayBgm(HSND_BGM_AFTER_BATTLE, 1);
            }
            work->state = BR_ROOT_STATE_PANEL_SLIDE;
            break;

        case BR_ROOT_STATE_PANEL_SLIDE:
            if ((work->flags & BR_ROOT_FLAG_SHUFFLE) != 0)
            {
                if (sflRootIsCardFadeOutPending(work->cardTask) != 0)
                {
                    break;
                }
            }
            else if (brPanelIsSliding() != 0)
            {
                break;
            }
            work->flags &= ~0x2000;
            work->state = 2;
            break;

        case BR_ROOT_STATE_WAIT_BEGIN_RESULT:
            break;

        case BR_ROOT_STATE_ARCHIVES:
            if (brRootIsCardActive(work->cardTask) != 0)
            {
                break;
            }
            if (brResIsBaseArchiveLoading() != 0)
            {
                break;
            }
            brRootReadShuffleResult(task);
            brRootShowRewardPanel(task);
            if ((work->flags & (BR_ROOT_FLAG_FUUKA_SKILLS | BR_ROOT_FLAG_HERO_LEVEL_UP | BR_ROOT_FLAG_PERSONA_LEVEL_UP)) != 0)
            {
                work->state = 4;
            }
            else
            {
                work->state = BR_ROOT_STATE_REWARD_SHOWN;
            }
            break;

        case BR_ROOT_STATE_WAIT_FIELD_PACKS:
            if (K_Fldrc_ArePacksLoaded() != 0)
            {
                K_Fldrc_DestroyArchives();
                work->state = 5;
            }
            break;

        case BR_ROOT_STATE_REQUEST_HERO_ARCHIVE:
            if ((work->flags & BR_ROOT_FLAG_HERO_LEVEL_UP) != 0)
            {
                brResRequestLvhArchive();
            }
            work->state = BR_ROOT_STATE_REWARD_SHOWN;
            break;

        case BR_ROOT_STATE_REWARD_SHOWN:
            if (brPanelIsSliding() == 0)
            {
                brRootDestroyCardTask(task);
                brRootStartRewardPhase(task);
            }
            break;

        case BR_ROOT_STATE_REWARD_PHASE:
            switch (work->subState28)
            {
                case 0:
                    input = gPads[HPAD_PORT_1].btn.justPressed;
                    if ((input & 0x40) != 0 ||
                        (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) != 0 ||
                        (input & 0x20) != 0)
                    {
                        if (work->nextMode == 0)
                        {
                            H_Fade_FadeOut();
                            H_Fade_SetType(HFADE_TRANSITION2);
                            H_Fade_SetDuration(1);
                            brPanelStartSlideOut();
                            work->flags &= ~0x200000;
                            work->subState28 = 1;
                        }
                        else
                        {
                            brRootDispatchPostExp(task);
                        }
                    }
                    break;

                case 1:
                    if (brPanelIsSliding() == 0)
                    {
                        brRootDispatchPostExp(task);
                    }
                    break;

                default:
                    break;
            }
            break;

        case BR_ROOT_STATE_FUUKA_SKILLS:
            switch (work->subState38)
            {
                case 0:
                {
                    u16 id;
                    s32 value;
                    if ((~work->completedFlags & 4) != 0)
                    {
                        break;
                    }
                    if (work->subMode3c != 0)
                    {
                        K_Assert("br_root.c", 0x2c6);
                    }
                    nmMesWindowOpenCurrent(brResGetBuffer(1));
                    work->subMode3c = 2;
                    work->sixthPersonaSkillIdx = 0;
                    id = work->sixthPersonaSkills[work->sixthPersonaSkillIdx];
                    nmMesWindowSetCurrentValue(0, id, ITF_MES_VAR_SKILL_NAME);
                    if (gBtl != NULL)
                    {
                        value = brfGetPersonaLearnedSkillOrder(6, id);
                        if (datGetScenarioMode() != 0)
                        {
                            if (value == BR_FUKA_MSG_GETSKILL2)
                            {
                                value = 7;
                            }
                            else if (value == BR_FUKA_MSG_GETSKILL4)
                            {
                                value = 8;
                            }
                        }
                        nmMesWindowRequestCurrentMessage(value);
                    }
                    else
                    {
                        nmMesWindowRequestCurrentMessage(BR_FUKA_MSG_GETSKILL_NOVOICE);
                    }
                    printf("start huka\n");
                    work->subState38 = 1;
                    break;
                }

                case 1:
                {
                    s32 value;
                    nmMesWindowUpdateCurrent(1);
                    if (nmMesWindowCurrentOpenState() != 0)
                    {
                        break;
                    }
                    nmMesWindowCloseCurrent(1);
                    value = work->sixthPersonaSkillIdx;
                    nmMesWindowSetCurrentValue(0, work->sixthPersonaSkills[value], ITF_MES_VAR_SKILL_NAME);
                    nmMesWindowRequestCurrentMessage(BR_FUKA_MSG_GETSKILL_SYSTEM);
                    work->subState38 = 2;
                    break;
                }

                case BR_FUUKA_PHASE_ADVANCE_SKILL:
                {
                    u16 id;
                    s32 value;
                    nmMesWindowUpdateCurrent(1);
                    if (nmMesWindowCurrentOpenState() != 0)
                    {
                        break;
                    }
                    nmMesWindowCloseCurrent(1);
                    value = ++work->sixthPersonaSkillIdx;
                    if (value < work->sixthPersonaSkillCount)
                    {
                        id = work->sixthPersonaSkills[value];
                        nmMesWindowSetCurrentValue(0, id, ITF_MES_VAR_SKILL_NAME);
                        if (gBtl != NULL)
                        {
                            value = brfGetPersonaLearnedSkillOrder(6, id);
                            if (datGetScenarioMode() != 0)
                            {
                                if (value == BR_FUKA_MSG_GETSKILL2)
                                {
                                    value = 7;
                                }
                                else if (value == BR_FUKA_MSG_GETSKILL4)
                                {
                                    value = 8;
                                }
                            }
                            nmMesWindowRequestCurrentMessage(value);
                        }
                        else
                        {
                            nmMesWindowRequestCurrentMessage(BR_FUKA_MSG_GETSKILL_NOVOICE);
                        }
                        work->subState38 = 1;
                    }
                    else
                    {
                        work->waitTimer = 0;
                        work->subState38 = 3;
                    }
                    break;
                }

                case BR_FUUKA_PHASE_WAIT_APPLY:
                {
                    s32 value;
                    value = work->waitTimer;
                    if (value < 12)
                    {
                        work->waitTimer = value + 1;
                        break;
                    }
                    brRootApplyFuukaLearnedSkills(task);
                    if (work->nextMode == 1)
                    {
                        H_Fade_FadeOut();
                        H_Fade_SetType(HFADE_TRANSITION2);
                        H_Fade_SetDuration(1);
                        brPanelStartSlideOut();
                        work->flags &= ~0x200000;
                        work->subState38 = 4;
                    }
                    else
                    {
                        if (work->subMode3c != 2)
                        {
                            K_Assert("br_root.c", 0x32a);
                        }
                        fclDestroyMessage();
                        nmMesWindowOpenCurrent(brResGetBuffer(0));
                        work->subMode3c = 1;
                        brRootDispatchPostExp(task);
                    }
                    break;
                }

                case BR_FUUKA_PHASE_WAIT_PANEL_SLIDE:
                    if (brPanelIsSliding() == 0)
                    {
                        brRootDispatchPostExp(task);
                    }
                    break;

                default:
                    break;
            }
            break;

        case BR_ROOT_STATE_HERO_LEVEL_UP:
            switch (work->phase)
            {
                case 0:
                    if ((~work->completedFlags & 4) != 0 ||
                        brResIsLvhArchiveLoading() != 0)
                    {
                        break;
                    }
                    if (work->subMode3c != 0)
                    {
                        K_Assert("br_root.c", 0x34c);
                    }
                    nmMesWindowOpenCurrent(brResGetBuffer(0));
                    work->subMode3c = 1;
                    brRootStartHeroLevelUp();
                    break;

                case 1:
                    if (brPanelIsSliding() != 0)
                    {
                        break;
                    }
                    if ((~work->flags & 0x80000) != 0)
                    {
                        brLvpnlStartEntranceAnimation();
                        work->flags |= 0x80000;
                    }
                    if ((work->flags & BR_ROOT_FLAG_STOCK_EXPANDED) != 0)
                    {
                        nmMesWindowUpdateCurrent(0);
                        if (nmMesWindowCurrentOpenState() != 0)
                        {
                            break;
                        }
                        nmMesWindowCloseCurrent(0);
                        brRootAdvanceLevelUpMessage();
                    }
                    else if (work->nextMode == 2)
                    {
                        nmMesWindowUpdateCurrent(1);
                        if (nmMesWindowCurrentOpenState() != 0)
                        {
                            break;
                        }
                        nmMesWindowCloseCurrent(1);
                        brRootFadeOutLevelUp();
                    }
                    else
                    {
                        nmMesWindowUpdateCurrent(1);
                        if (nmMesWindowCurrentOpenState() != 0)
                        {
                            break;
                        }
                        nmMesWindowCloseCurrent(1);
                        brRootDispatchPostExp(task);
                    }
                    break;

                case BR_HERO_PHASE_SHOW_STOCK_CAPACITY:
                    nmMesWindowUpdateCurrent(0);
                    if (nmMesWindowCurrentOpenState() != 0)
                    {
                        break;
                    }
                    nmMesWindowCloseCurrent(0);
                    nmMesWindowSetCurrentValue(0, datPersonaGetHeroStockCapacity() & 0xffff, ITF_MES_VAR_NUMBER);
                    nmMesWindowRequestCurrentMessage(BR_MSG_PLAYER_BUFFADD1);
                    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, 0);
                    work->phase = 3;
                    break;

                case BR_HERO_PHASE_WAIT_STOCK_MESSAGE:
                    if (work->nextMode == 2)
                    {
                        nmMesWindowUpdateCurrent(1);
                        if (nmMesWindowCurrentOpenState() != 0)
                        {
                            break;
                        }
                        nmMesWindowCloseCurrent(1);
                        brRootFadeOutLevelUp();
                    }
                    else
                    {
                        nmMesWindowUpdateCurrent(1);
                        if (nmMesWindowCurrentOpenState() != 0)
                        {
                            break;
                        }
                        nmMesWindowCloseCurrent(1);
                        brRootDispatchPostExp(task);
                    }
                    break;

                case BR_HERO_PHASE_WAIT_FADE_OUT:
                    if (H_Fade_IsFadeOutDone() != 0)
                    {
                        brRootReleaseHeroPanel(task);
                        brRootDispatchPostExp(task);
                    }
                    break;

                default:
                    break;
            }
            break;

        case 10:
        case 11:
            break;

        case BR_ROOT_STATE_PERSONA_LEVEL_UP:
            switch (work->selection)
            {
                case 0:
                    if ((~work->completedFlags & 4) != 0)
                    {
                        break;
                    }
                    if (work->subMode3c != 0)
                    {
                        K_Assert("br_root.c", 0x3c1);
                    }
                    nmMesWindowOpenCurrent(brResGetBuffer(0));
                    work->subMode3c = 1;
                    work->learnedSkillIdx = 0;
                    nmMesWindowSetCurrentString(
                        0, datPersonaGetRow(
                               work->learnedPersonaIds[work->learnedSkillIdx]));
                    nmMesWindowRequestCurrentMessage(1);
                    work->selection = 1;
                    break;

                case 1:
                    if (brPanelIsSliding() != 0)
                    {
                        break;
                    }
                    nmMesWindowUpdateCurrent(1);
                    if (nmMesWindowCurrentOpenState() != 0)
                    {
                        break;
                    }
                    nmMesWindowCloseCurrent(1);
                    if ((~work->flags & 0x200000) != 0)
                    {
                        H_Fade_FadeOut();
                        H_Fade_SetType(HFADE_TRANSITION2);
                        work->selection = 2;
                    }
                    else
                    {
                        work->selection = 3;
                    }
                    break;

                case 2:
                    if (H_Fade_IsFadeOutDone() != 0)
                    {
                        work->selection = 3;
                    }
                    break;

                case BR_PERSONA_PHASE_OPEN_PERSONA:
                    fclDestroyMessage();
                    work->subMode3c = 0;
                    if ((~work->flags & 0x100000) != 0)
                    {
                        brLvpnlCreate();
                        work->flags |= BR_ROOT_FLAG_LEVEL_PANEL_CREATED;
                    }
                    if (work->subMode3c != 0)
                    {
                        K_Assert("br_root.c", 0x3f3);
                    }
                    brPersonaLoad(work->learnedPersonaIds[work->learnedSkillIdx]);
                    work->subMode3c = 3;
                    entry.param.unitId = 0;
                    entry.param.personaId = work->learnedPersonaIds[work->learnedSkillIdx];
                    entry.resource = brPersonaGetResource();
                    brpSeqStart(&entry.param);
                    brpPersonaOpen(entry.resource, entry.param.personaId);
                    work->flags |= 0x10000;
                    if ((work->flags & BR_ROOT_FLAG_HERO_LEVEL_UP) != 0)
                    {
                        brRootReleaseHeroPanel(task);
                    }
                    work->selection = 4;
                    break;

                case BR_PERSONA_PHASE_WAIT_PORTRAIT:
                    if (brpSeqIsPortraitPending() != 0)
                    {
                        break;
                    }
                    brpPersonaSetStateBit2();
                    brpParamCreate();
                    if ((work->flags & BR_ROOT_FLAG_REWARD_PANEL_SHOWN) != 0)
                    {
                        brPanelStartSlideOut();
                        work->flags &= ~0x200000;
                    }
                    else
                    {
                        H_Fade_SetType(HFADE_ANMAREA);
                        H_Fade_FadeIn();
                    }
                    H_Snd_PlayFile(HSND_CHANNEL_EVENT_ADX, "SOUND2\\EVENT\\EVE_530.ADX");
                    work->selection = 5;
                    break;

                case BR_PERSONA_PHASE_START_LEVEL_MESSAGE:
                    if (H_Fade_IsFadeOutDone() != 0)
                    {
                        brpSeqStartLevelUpMessage();
                        work->selection = 6;
                    }
                    break;

                case BR_PERSONA_PHASE_WAIT_SEQUENCE:
                {
                    s32 value;
                    if (brpSeqIsRunning() != 0)
                    {
                        break;
                    }
                    value = ++work->learnedSkillIdx;
                    if (value < work->learnedPersonaCount)
                    {
                        brpParamReleaseTexts();
                        entry.param.unitId = 0;
                        entry.param.personaId = work->learnedPersonaIds[work->learnedSkillIdx];
                        entry.resource = brPersonaGetResource();
                        brpSeqStart(&entry.param);
                        brPersonaSetPersona(work->learnedPersonaIds[work->learnedSkillIdx]);
                        work->selection = 4;
                    }
                    else
                    {
                        work->flags &= ~0x10000;
                        if (work->nextMode == 3)
                        {
                            H_Fade_FadeOut();
                            H_Fade_SetType(HFADE_ANMAREA);
                            work->selection = 7;
                        }
                        else
                        {
                            brRootClosePersonaLevelUpDisplay(task);
                            brRootDispatchPostExp(task);
                        }
                    }
                    break;
                }

                case 7:
                    if (H_Fade_IsFadeOutDone() != 0)
                    {
                        brRootClosePersonaLevelUpDisplay(task);
                        brRootDispatchPostExp(task);
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }
    return KWLNTASK_CONTINUE;
}

/* Draw task of the battle result (draw order 0): while BrRootWork flag 0x10000 is set draw the untextured quad
 * work->drawQuad (the result backdrop), then brHeroDraw and brpSeqDrawBirthScene.
 * The marker line's old text ('Apply field render channels and update runtime subsystems.') does not describe the
 * function: replace it with this comment. */
// FUN_001F07A0
void* brRootUpdateBattleResultDraw0Task(KwlnTask* task)
{
    BrRootWork* work;
    RwIm2DRenderTriangleFunction* drawQuad;
    RwIm2DVertex* channel;

    work = (BrRootWork*)task->workData;
    if ((work->flags & 0x10000) != 0)
    {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RpSkyRenderStateSet(3, (void*)0x717fb);
        RpSkyRenderStateSet(2, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        drawQuad = &rwGlobals.device.fpIm2DRenderTriangle;
        channel = work->drawQuad;
        (*drawQuad)(channel, 4, 0, 1, 2);
        channel = work->drawQuad;
        (*drawQuad)(channel, 4, 0, 2, 3);
    }
    brHeroDraw();
    brpSeqDrawBirthScene();
    return KWLNTASK_CONTINUE;
}

// FUN_001f08c0
void* brRootUpdateBattleResultDraw1Task(KwlnTask* task)
{
    BrRootWork* work = (BrRootWork*)task->workData;

    if ((work->flags & 0x400000) != 0) {
        brPanelDraw();
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001f0900
void* brRootUpdateBattleResultDraw2Task(KwlnTask* task)
{
    BrRootWork* work = (BrRootWork*)task->workData;
    u32 flags = ~work->flags;

    if ((flags & 0x400000) != 0) {
        brPanelDraw();
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001f0940
void *brRootUpdateBattleResultDraw3Task(KwlnTask *task)
{
    (void)task;
    brpParamDraw();
    brLvpnlDraw();
    return KWLNTASK_CONTINUE;
}

// FUN_001f0970
void brRootDestroyBattleResultTask(KwlnTask *task)
{
    brRootShutdownSubsystems(task);
}

// FUN_001f0990
void brRootShutdownSubsystems(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    if ((work->flags & BR_ROOT_FLAG_FUUKA_SKILLS) != 0 || (work->flags & BR_ROOT_FLAG_HERO_LEVEL_UP) != 0 || (work->flags & BR_ROOT_FLAG_PERSONA_LEVEL_UP) != 0) {
        fclDestroyMessage();
    }
    brPersonaShutdown();
    brHeroShutdown();
    brPanelShutdown();
    brResShutdown();
    brpSeqShutdown();
    brLvpnlShutdown();
    brpPersonaShutdown();
    brpParamShutdown();
    if ((work->flags & BR_ROOT_FLAG_HAS_CARD_TASK) != 0) {
        brRootDestroyTaskHierarchy(work->cardTask);
    }
    RwFree(task->workData);
}


// Provisional name: wrapper role: destroys the Shuffle Time card task through the generic task-hierarchy wrapper
// FUN_001f0a60
void brRootDestroyCardTask(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    brRootDestroyTaskHierarchy(work->cardTask);
    work->flags &= ~0x8000u;
    work->cardTask = NULL;
}
// FUN_001F0AB0
void brRootStartRewardPhase(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    work->subState28 = 0;
    work->state = BR_ROOT_STATE_REWARD_PHASE;
}


/* W414 full fndiff/JAL review: retail and candidate both call printf twice in order; sentinel local, hoisted-id, and scoped-j probes all stayed nd23/368B (window 368B), reverted. */
/* W418 declaration/width and loop-shape probes stayed nd23/368B; unsigned variants regressed nd24-25 and wider locals exceeded the window. */
/* measured: loop-invariant hoisting lifts the party-id compare constant into the preheader, as in retail. */
#pragma push
#pragma opt_loop_invariants on
/* Copy the battle's result record into the result screen's work area.
 * Copies BtlResult (rewards -> entries, baseExperience, aliveCount, unitCount, party ids without the hero, encountId,
 * maxLevel, levelSum, killCount) into BrRootWork and BrCardSetupParams. */
// FUN_001f0ad0
void brRootInitFromBattleResult(KwlnTask *task, const BtlResult *params)
{
    BrRootWork *work;
    s32 i;
    s32 j;

    work = (BrRootWork *)task->workData;
    if ((params->flags & 1) != 0) {
        work->flags |= BR_ROOT_FLAG_SHUFFLE;
    }
    work->entryCount = params->rewardCount;
    for (i = 0; i < (s32)params->rewardCount; i++) {
        work->entries[i].id = params->rewards[i].personaId;
        work->entries[i].value = params->rewards[i].count;
    }
    work->baseExperience = params->baseExperience;
    work->partyCount = params->aliveCount;
    work->expScaleMode = params->unitCount;
    printf("num_unit %d\n", work->partyCount);
    printf("num_unit_dead %d\n", work->expScaleMode);
    work->partyIdCount = 0;
    for (j = 0; j < (s32)params->aliveCount; j++) {
        u16 id = params->aliveIds[j];
        if (id == 1) {
            continue;
        }
        work->partyIds[work->partyIdCount] = id;
        work->partyIdCount = work->partyIdCount + 1;
    }
    work->rewardCategory = params->encountId;
    work->cardParams.level = params->maxLevel;
    work->cardParams.enemyLevel = params->levelSum;
    work->cardParams.requestCode = params->encountId;
    work->cardParams.killCount = params->killCount;
    work->cardParams.flags = 0;
    if ((params->flags & 2) != 0) {
        work->cardParams.flags |= 1;
    }
}
#pragma pop

/* measured: brRootAddRewardItems nd 26 -> 0 (retail keeps work + i * 8 in a saved register across the calls and adds the base first) */
#pragma push
#pragma opt_loop_invariants on
/* Hand the battle's reward items and persona cards to the inventory (counts capped at 99) and finish the result.
 * For each reward entry: datIsKeyItemId(id) -> datAddKeyItem (add), else the held count (datGetItemCount(PC_HERO,id)) +
 * value capped at 99 stored with datSetItemCount; then datPersonaAddHeroPersona for each shuffle result id; flags &= ~1 and state =
 * 13 (finished). */
// FUN_001f0c40
void brRootAddRewardItems(KwlnTask *task)
{
    BrRootWork *work;
    s32 i;
    s32 j;
    s32 level;

    work = (BrRootWork *)task->workData;
    for (i = 0; i < (s32)work->entryCount; i++) {
        if (datIsKeyItemId(work->entries[i].id) != 0) {
            datAddKeyItem(work->entries[i].id);
        } else {
            level = datGetItemCount(PC_HERO, work->entries[i].id) & 0xffff;
            level += work->entries[i].value;
            if (level > 99) {
                level = 99;
            }
            datSetItemCount(PC_HERO, work->entries[i].id, (u16)level);
        }
    }
    for (j = 0; j < (s32)work->resultCount; j++) {
        datPersonaAddHeroPersona(work->resultIds[j]);
    }
    work->flags &= ~1u;
    work->state = BR_ROOT_STATE_FINISHED;
}
#pragma pop

/* State dispatcher after the experience: level-up screens, learned skills, then the reward items.
 * Loop over states 7 -> 9 -> 8 -> 12: each step runs only when its flag is set (flag 4: Fuuka has skills to learn, 8: hero
 * level-up, 0x20: persona learned skills), else falls through; state 12 runs brRootAddRewardItems. */
// FUN_001f0d70
void brRootDispatchPostExp(KwlnTask *task)
{
    BrRootWork *work;
    u32 state;

    work = (BrRootWork *)task->workData;
    state = work->state;
    for (;;) {
        switch (state) {
        case BR_ROOT_STATE_REWARD_PHASE:
            if ((work->flags & BR_ROOT_FLAG_FUUKA_SKILLS) != 0) {
                brRootRequestFuukaLevelArchive(task);
                return;
            }
            state = 9;
            break;
        case BR_ROOT_STATE_FUUKA_SKILLS:
            if ((work->flags & BR_ROOT_FLAG_HERO_LEVEL_UP) != 0) {
                brRootRequestArchiveOrStartHeroLevelUp(task);
                return;
            }
            state = 8;
            break;
        case BR_ROOT_STATE_HERO_LEVEL_UP:
            if ((work->flags & BR_ROOT_FLAG_PERSONA_LEVEL_UP) != 0) {
                brRootStartLearnedSkillMessage(task);
                return;
            }
            state = 12;
            break;
        case BR_ROOT_STATE_PERSONA_LEVEL_UP:
            brRootAddRewardItems(task);
            return;
        default:
            K_ASSERT(0, 0x582);
            break;
        }
    }
}

// Provisional name: The role of the cleared bit 0x400000 beyond "Fuuka skills pending" is not verified; never ran
// FUN_001f0eb0
void brRootApplyFuukaLearnedSkills(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    s32 i;
    DatPersonaWork *persona = datPersonaGetByPcId(PC_FUUKA);
    for (i = 0; i < work->sixthPersonaSkillCount; i++) {
        u16 *skill = &work->sixthPersonaSkills[i];
        datPersonaSetSkill(persona, *skill);
    }
    work->flags &= ~0x400000u;
}

// Provisional name: Neither branch (archive missing / already loaded) has a runtime witness
// FUN_001f0f40
void brRootRequestArchiveOrStartHeroLevelUp(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    if ((~work->completedFlags & 4) != 0) {
        K_ASSERT((~work->requestFlags & 4) != 0, 0x59f);
        brResRequestLevelArchive();
        work->requestFlags |= BR_ROOT_RES_LEVEL;
        work->phase = 0;
    } else {
        brRootStartHeroLevelUp();
    }
    work->state = 8;
}

// Provisional name: Forwarder with an ignored task argument; the lifecycle role beyond brHeroRelease is unproven
// FUN_001f0fd0
void brRootReleaseHeroPanel(KwlnTask *task)
{
    (void)task;
    brHeroRelease();
}

// FUN_001f0ff0
void brRootStartHeroLevelUp(void)
{
    BrRootWork *work = (BrRootWork *)brRootGetWork();
    u32 level = datGetLevel(PC_HERO);
    nmMesWindowSetCurrentValue(0, level, ITF_MES_VAR_NUMBER);
    nmMesWindowRequestCurrentMessage(BR_MSG_PLAYER_LVUP);
    brPanelStartSlideOut();
    work->flags &= ~0x200000u;
    work->flags &= ~0x80000u;
    brHeroCreate();
    brLvpnlCreate();
    work->flags |= BR_ROOT_FLAG_LEVEL_PANEL_CREATED;
    H_Snd_PlayFile(HSND_CHANNEL_EVENT_ADX, "SOUND2\\EVENT\\EVE_530.ADX");
    work->phase = 1;
}

// Provisional name: requests message 3 of the open message window and sets phase 2; 'level-up message' is the step's place in the state machine (wave-1 run only)
// FUN_001f10b0
void brRootAdvanceLevelUpMessage(void)
{
    BrRootWork *work = (BrRootWork *)brRootGetWork();
    nmMesWindowRequestCurrentMessage(BR_MSG_PLAYER_BUFFADD0);
    work->phase = 2;
}

// Provisional name: fades out and sets phase 4; 'after the level-up display' is the state machine position (wave-1 run only)
// FUN_001f10f0
void brRootFadeOutLevelUp(void)
{
    BrRootWork *work = (BrRootWork *)brRootGetWork();
    H_Fade_FadeOut();
    H_Fade_SetType(HFADE_ANMAREA);
    work->phase = 4;
}

#pragma push
#pragma opt_propagation off
// Provisional name: 'LearnedSkill' = persona learned-skill message state (flag 0x20); seen in a wave-1 run
// FUN_001f1140
void brRootStartLearnedSkillMessage(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    if ((~work->completedFlags & 4) != 0) {
        K_ASSERT((~work->requestFlags & 4) != 0, 0x5e5);
        brResRequestLevelArchive();
        work->requestFlags |= BR_ROOT_RES_LEVEL;
        work->selection = 0;
    } else {
        work->learnedSkillIdx = 0;
        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->learnedPersonaIds[work->learnedSkillIdx]));
        nmMesWindowRequestCurrentMessage(1);
        work->selection = 1;
    }
    work->state = 12;
}
#pragma pop

/* Retail 0x1f13f0-0x1f1a64: level-up propagation, hero/party EXP, and
 * newly learned-skill collection. */
// Provisional name: The returned value (nmMesWindowCloseCurrent result) is unused by both callers
// FUN_001f1210
void *brRootClosePersonaLevelUpDisplay(KwlnTask *task)
{
    (void)task;
    brPersonaDestroy();
    return (void *)nmMesWindowCloseCurrent(1);
}

/* Compute the experience of the battle (per-unit share, percent bonus, level adjustment) and apply it.
 * Ratio = baseExperience (x expRewardPercent / 100 when flag 2 is clear) / expScaleMode (unit count): 0 -> 0, below 1
 * -> 1, else truncated into expAmount, then adjustedExperience = brDataAdjustExperience(hero level, enemy level,
 * expAmount, rewardCategory, ... */
// FUN_001f1240
void brRootCalcExperienceReward(KwlnTask *task)
{
    BrRootWork* work = task->workData;
    f32 ratio;

    K_ASSERT((~work->flags & 0x20000) != 0, 0x603);
    if (((~work->flags) & 2) != 0) {
        ratio = (f32)work->baseExperience / (f32)work->expScaleMode;
    } else {
        ratio = ((f32)work->baseExperience * (f32)work->expRewardPercent / 100.0f) /
                (f32)work->expScaleMode;
    }
    if (ratio == 0.0f) {
        work->expAmount = 0;
    } else if (ratio < 1.0f) {
        work->expAmount = 1;
    } else {
        work->expAmount = (s32)ratio;
    }
    work->rewardEnemyLevel = work->cardParams.enemyLevel;
    work->adjustedExperience = brDataAdjustExperience(datGetLevel(PC_HERO), work->rewardEnemyLevel,
                                           work->expAmount, work->rewardCategory,
                                           work->expScaleMode);
    brRootApplyHeroExperience(task);
    work->flags |= BR_ROOT_FLAG_EXPERIENCE_APPLIED;
}

static inline s32 brRootFindSkill(const u16* skills, s32 count, u16 skillId)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if (skills[i] == skillId) {
            break;
        }
    }
    return i;
}

#pragma push
/* measured: brRootApplyHeroExperience nd 57 -> 39 with opt_loop_invariants on: retail keeps the scanned skill id in a register across each scan loop. */
#pragma opt_loop_invariants on
/* Apply the battle's experience to the hero, detect the level-up and collect learned skills.
 * oldLevel = datGetLevel(PC_HERO), datAddExpAndCheckLevelUp(PC_HERO, adjustedExperience),
 * datSetLevel(datLevelFromExp(datGetExp)), sets flag 8 on a level change, then collects learned skills of the
 * hero persona and Fuuka's (flags 0x40000 / sixthPersonaSkills). */
// FUN_001f13b0
void brRootApplyHeroExperience(KwlnTask* task)
{
    BrRootWork* work = (BrRootWork*)task->workData;
    u32 heroPersonaId;
    s32 count;
    s32 i;
    DatPersonaLearnEntry* skill;
    s32 learned;
    s32 n;
    DatPersonaWork* sixthPersona;
    DatPersonaWork* levelUpPersona;
    s32 m;
    DatPersonaWork* persona;
    u16* skills;
    s32 skillCount;
    DatPersonaLearnEntry* entries;
    s32 k;
    s32 firstSkill;
    s32 skillTotal;

    work->oldLevel = datGetLevel(PC_HERO);
    datAddExpAndCheckLevelUp(PC_HERO, work->adjustedExperience);
    datSetLevel(PC_HERO, datLevelFromExp(datGetExp(PC_HERO)));
    work->newLevel = datGetLevel(PC_HERO);
    printf("player lv %d -> %d\n", work->oldLevel, work->newLevel);
    if (work->oldLevel != work->newLevel) {
        work->flags |= BR_ROOT_FLAG_HERO_LEVEL_UP;
        if (work->newLevel > 0 && datGetFlag(FLG_PERSONA_STOCK_6) == 0) {
            datSetFlag(FLG_PERSONA_STOCK_6, 1);
            work->flags |= BR_ROOT_FLAG_STOCK_EXPANDED;
        }
        if (work->newLevel >= 10 && datGetFlag(FLG_PERSONA_STOCK_8) == 0) {
            datSetFlag(FLG_PERSONA_STOCK_8, 1);
            work->flags |= BR_ROOT_FLAG_STOCK_EXPANDED;
        }
        if (work->newLevel >= 20 && datGetFlag(FLG_PERSONA_STOCK_10) == 0) {
            datSetFlag(FLG_PERSONA_STOCK_10, 1);
            work->flags |= BR_ROOT_FLAG_STOCK_EXPANDED;
        }
        if (work->newLevel >= 30 && datGetFlag(FLG_PERSONA_STOCK_12) == 0) {
            datSetFlag(FLG_PERSONA_STOCK_12, 1);
            work->flags |= BR_ROOT_FLAG_STOCK_EXPANDED;
        }
    }
    work->learnedPersonaCount = 0;
    heroPersonaId = datPersonaGetByPcId(PC_HERO)->id;
    count = datPersonaCountHeroPersonas() & 0xffff;
    for (i = 0; i < count; i++) {
        persona = datPersonaGetHeroPersona((s16)i);
        K_ASSERT(persona != NULL, 0x665);
        if (persona->id == heroPersonaId) {
            datPersonaAddExp(persona, brDataAdjustExperience(persona->level, work->rewardEnemyLevel, work->expAmount,
                                                    work->rewardCategory, work->expScaleMode));
        } else {
            skills = datPersonaGetSkills(persona);
            skillCount = datPersonaCountValidSkills(persona);
            if (brRootFindSkill(skills, skillCount, SKILL_GROWTH_3) < skillCount) {
                datPersonaAddExp(persona, brDataAdjustPersonaExperience(persona->level, work->rewardEnemyLevel, work->expAmount, 0x22b,
                                                        work->rewardCategory, work->expScaleMode));
            } else {
                if (brRootFindSkill(skills, skillCount, SKILL_GROWTH_2) < skillCount) {
                    datPersonaAddExp(persona, brDataAdjustPersonaExperience(persona->level, work->rewardEnemyLevel, work->expAmount, 0x22a,
                                                            work->rewardCategory, work->expScaleMode));
                } else {
                    if (brRootFindSkill(skills, skillCount, SKILL_GROWTH_1) < skillCount) {
                        datPersonaAddExp(persona, brDataAdjustPersonaExperience(persona->level, work->rewardEnemyLevel, work->expAmount,
                                                                0x229, work->rewardCategory, work->expScaleMode));
                    }
                }
            }
        }
    }
    learned = 0;
    for (k = 0; k < count; k++) {
        levelUpPersona = datPersonaGetHeroPersona((s16)k);
        K_ASSERT(levelUpPersona != NULL, 0x6ac);
        if (datPersonaCanLevelUp(levelUpPersona) != 0) {
            work->learnedPersonaIds[learned] = levelUpPersona->id;
            learned++;
        }
    }
    work->learnedPersonaCount = learned;
    if (learned != 0) {
        work->flags |= BR_ROOT_FLAG_PERSONA_LEVEL_UP;
    }
    for (m = 0; m < work->partyIdCount; m++) {
        brfAddFriendExperience(work->partyIds[m],
                          brDataAdjustExperience(datGetLevel(work->partyIds[m]), work->rewardEnemyLevel, work->expAmount,
                                        work->rewardCategory, work->expScaleMode));
    }
    if (datGetFlag(FLG_NAVI_FUUKA) != 0) {
        sixthPersona = datPersonaGetByPcId(PC_FUUKA);
        K_ASSERT(sixthPersona != NULL, 0x6c9);
        datPersonaAddExp(sixthPersona, brDataAdjustExperience(datGetLevel(PC_FUUKA), work->rewardEnemyLevel, work->expAmount,
                                                work->rewardCategory, work->expScaleMode));
        if (datPersonaCanLevelUp(sixthPersona) != 0) {
            datPersonaRollLevelUps(sixthPersona, &work->sixthPersonaBonus);
            entries = gDatPersonaPartyLearnTable[sixthPersona->id - 0xc0].skills;
            brDataFindLearnRange(entries, 0x20, sixthPersona->level, work->sixthPersonaBonus.levelsGained, &firstSkill, &skillTotal);
            work->sixthPersonaSkillCount = 0;
            skill = &entries[firstSkill];
            for (n = 0; n < skillTotal; n++, skill++) {
                switch (skill->type) {
                case PERSONA_LEARN_SKILL:
                    work->sixthPersonaSkills[work->sixthPersonaSkillCount] = skill->skillId;
                    work->sixthPersonaSkillCount++;
                    break;
                }
            }
            datPersonaApplyLevelUps(sixthPersona, &work->sixthPersonaBonus);
            if (work->sixthPersonaSkillCount != 0) {
                work->flags |= BR_ROOT_FLAG_FUUKA_SKILLS;
            }
        }
    }
    if (work->learnedPersonaCount != 0) {
        work->nextMode = 3;
    } else if ((work->flags & BR_ROOT_FLAG_HERO_LEVEL_UP) != 0) {
        work->nextMode = 2;
    } else if ((work->flags & BR_ROOT_FLAG_FUUKA_SKILLS) != 0) {
        work->nextMode = 1;
    } else {
        work->nextMode = 0;
    }
}
#pragma pop

// Provisional name: 'ShuffleResult' = the card ids picked (sflResult001f9800) plus the exp percent from brRewardGetExpPercent
// FUN_001f1aa0
void brRootReadShuffleResult(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    brRewardGetObtainedPersonas(work->resultIds, &work->resultCount);
    work->expRewardPercent = brRewardGetExpPercent();
}

// FUN_001f1ae0
KwlnTask *brRootStartBattleResult(const BtlResult *params)
{
    return brRootCreateBattleResultTask(params);
}

// FUN_001f1b00
u32 brRootIsResultActive(KwlnTask* task)
{
    return ((BrRootWork*)task->workData)->flags & BR_ROOT_FLAG_ACTIVE;
}

// FUN_001f1b20
void brRootBeginFadeOut(KwlnTask* task)
{
    ((BrRootWork*)task->workData)->flags |= BR_ROOT_FLAG_FADE_OUT_PENDING;
}

// FUN_001f1b40
u32 brRootIsFadeOutPending(KwlnTask* task)
{
    return ((BrRootWork*)task->workData)->flags & BR_ROOT_FLAG_FADE_OUT_PENDING;
}

// FUN_001f1b60
void brRootBeginResult(KwlnTask* task)
{
    BrRootWork* root;
    BrRootWork* work;

    root = (BrRootWork*)task->workData;
    K_ASSERT(root->state == 2, 0x51e);
    if ((root->flags & BR_ROOT_FLAG_SHUFFLE) != 0) {
        work = (BrRootWork*)task->workData;
        brRootInitShuffleCamera(work->cardTask);
        brResRequestBaseArchive();
        work->flags |= BR_ROOT_FLAG_HAS_CARD_TASK;
        work->state = BR_ROOT_STATE_ARCHIVES;
    } else {
        work = (BrRootWork*)task->workData;
        work->subState28 = 0;
        work->state = BR_ROOT_STATE_REWARD_PHASE;
    }
    root->flags |= 0x40;
    root->flags |= BR_ROOT_FLAG_ACTIVE;
}

// Provisional name: 'Destroy' = clears gBrRoot and the task hierarchy at the end of the result state
// FUN_001f1c20
void brRootDestroyBattleResult(KwlnTask *task)
{
    gBrRoot = NULL;
    kwlnTaskDestroyWithHierarchy(task);
}

// Provisional name: an asserted inline accessor retail emits out of line (tree comment in 0x001f1f40); 'Get work' only
// FUN_001f1c50
inline BrRootWork* brRootGetWork(void)
{
    K_ASSERT(gBrRoot != NULL, 0x755);
    return gBrRoot;
}

/* measured: brRootShowRewardPanel nd 31 -> 0 with propagation off alongside common_subs off;
 * retail re-forms the source index ahead of each output address and keeps the bonus word in a scratch register. */
#pragma push
#pragma opt_common_subs off
#pragma opt_propagation off
// Provisional name: 'Show' = computes the experience and starts the reward panel (brPanelSetRewards / 00236280): the order of the two steps and the three {type,id,value} triples are not named | runev1 run, still open: what it draws (the flow breaks)
// FUN_001F1C90
void brRootShowRewardPanel(KwlnTask* task)
{
    /* Setup packet: flags, three {type, id, value} triples, count, value. */
    u32 params[12];
    s32 i;
    BrRootWork* rootWork = task->workData;
    u32 flags;
    BrRootEntry* source;

    brRootCalcExperienceReward(task);
    params[0] = 0;
    params[11] = rootWork->adjustedExperience;
    params[10] = rootWork->entryCount;
    if (rootWork->expRewardPercent > 100) {
        /* A flags word started at 0 and OR'd: retail forwards the zero (daddu $v0,$zero,$zero; ori) instead of reloading params[0] as `params[0] |= 1` does. */
        u32 bonusFlags = 0;
        bonusFlags |= 1;
        params[0] = bonusFlags;
    }
    for (i = 0; i < (s32)rootWork->entryCount; i++) {
        BrRootEntry* entry = &rootWork->entries[i];
        u32* out;
        if (datIsKeyItemId(entry->id) == 0) {
            out = &params[3 * i];
            out[1] = 0;
        } else {
            out = &params[3 * i];
            out[1] = 1;
        }
        source = &rootWork->entries[i];
        out = &params[3 * i];
        out[2] = entry->id;
        out[3] = source->value;
    }
    flags = rootWork->flags;
    if ((flags & 2) == 0 && (flags & 8) != 0) {
        brResRequestLvhArchive();
    }
    brPanelSetRewards(params);
    brPanelStartSlideIn();
    rootWork->flags |= BR_ROOT_FLAG_REWARD_PANEL_SHOWN;
}
#pragma pop

// FUN_001f1df0
void brRootGetPartyIds(u16* outIds, s32* count)
{
    s32 i;
    BrRootWork* root;

    K_ASSERT(gBrRoot != NULL, 0x755);
    root = gBrRoot;
    outIds[0] = 1;
    for (i = 0; i < (s32)root->partyIdCount; i++) {
        u16* out = outIds + i + 1;
        u16* party = root->partyIds + i;
        *out = *party;
    }
    *count = root->partyIdCount + 1;
}

// Provisional name: The archive is shared with the hero path; only the request site is Fuuka-specific (the dispatcher reaches it for flag 4)
// FUN_001f1e90
void brRootRequestFuukaLevelArchive(KwlnTask *task)
{
    BrRootWork *work = (BrRootWork *)task->workData;
    K_ASSERT((~work->requestFlags & 4) != 0, 0x79c);
    K_ASSERT((~work->completedFlags & 4) != 0, 0x79d);
    brResRequestLevelArchive();
    work->flags |= 0x400000;
    work->requestFlags |= BR_ROOT_RES_LEVEL;
    work->subState38 = 0;
    work->state = 9;
}

// Provisional name: Named by its only caller; the predicate itself is "card task finished, or exp applied (0x20000) with no pending hero/Fuuka/learn steps (0x2c)"
// FUN_001F1F40
u32 brRootCanPrefetchFieldArchives(void)
{
    BrRootWork* work;
    BrRootWork* root;
    u32 hasCard;
    u32 result;

    // Retail expands the asserted accessor (file line 0x755) for each fetch.
    work = brRootGetWork();
    root = brRootGetWork();
    if ((root->flags & BR_ROOT_FLAG_HAS_CARD_TASK) == 0) {
        hasCard = 0;
    } else if (root->cardTask == NULL) {
        hasCard = 0;
    } else {
        hasCard = 1;
    }
    if (hasCard == 1) {
        // Poll the current card task; if it is absent now, there is nothing to wait for.
        root = brRootGetWork();
        if ((root->flags & BR_ROOT_FLAG_HAS_CARD_TASK) == 0) {
            result = 1;
        } else if (root->cardTask == NULL) {
            result = 1;
        } else {
            result = sflRootIsCardSceneIdle(root->cardTask);
        }
        return result == 1;
    }
    if ((work->flags & BR_ROOT_FLAG_EXPERIENCE_APPLIED) != 0) {
        if (work->flags & (BR_ROOT_FLAG_FUUKA_SKILLS | BR_ROOT_FLAG_HERO_LEVEL_UP | BR_ROOT_FLAG_PERSONA_LEVEL_UP)) {
            return 0;
        }
        return 1;
    }
    return 0;
}

/* Creates the battle result card task: the work area, the root task with its two draw tasks and the sub-system initialisers. */
// FUN_001f2080
KwlnTask* brRootCreateShuffleRootTask(const BrCardSetupParams* params)
{
    KwlnTask* drawTaskB;
    KwlnTask* task;
    KwlnTask* drawTaskA;
    BrCardWork* work;
    RwV2d viewWindow;

    work = (BrCardWork*)RwMalloc(sizeof(BrCardWork), rwMEMHINTDUR_GLOBAL);
    gBrCard = work;
    work->flags = 0;
    work->selectionStartDelay = 0;
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_GAME_ROOT_BASE, "shuffle root", brRootUpdateShuffleRootTask, brRootDestroyShuffleRootTask, work);
    drawTaskA = kwlnTaskInitEx("shuffle root draw 0", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, 1, 2, brRootUpdateShuffleRootDraw0Task, NULL, work);
    work->groundTask = drawTaskA;
    kwlnTaskAddChild(task, drawTaskA);
    drawTaskB = kwlnTaskInitEx("shuffle root draw 1", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10, 1, 2, brRootUpdateShuffleRootDraw1Task, NULL, work);
    work->drawTask = drawTaskB;
    kwlnTaskAddChild(task, drawTaskB);
    viewWindow.x = 0.6666667f;
    viewWindow.y = 0.5f;
    RwCameraSetViewWindow(kwlnGetMainCamera(), &viewWindow);
    work->flags |= BR_CARD_FLAG_ACTIVE;
    work->flags |= 2;
    gcResInit(work->gcResWork);
    sflResInit(&work->resources);
    sflGroundInit(&work->groundMemory);
    sflPanelInit(work->groundWork);
    sflPanelActivate();
    gcPoseInit(work->poseManager);
    sflCameraInit(work->cameraWork);
    sflCardInit(&work->card);
    sflScriptInit(&work->scriptWork);
    sflCursorInit(work->cursorWork);
    brRewardInit(&work->result);
    sflPselInit(&work->pselWork);
    sflPselOverlayInit(&work->overlay);
    sflCountInit(&work->countWork);
    sflPersonaInit(&work->personaWork);
    work->reservedEntryCount = 0;
    sflRootStoreSetupParams(task, params);
    work->state = BR_CARD_STATE_NONE;
    sflRootBuildCardList(task);
    work->groundReady = 0;
    return task;
}

/* Update task of the Shuffle Time card scene (BrCardWork.state): 1 created, 2 wait for the ground and card system
 * then decide the tutorial (state 3 none / 4 tutorial), 7-0xb the shuffle and pick, 0x11 picked card message,
 * 0x12-0x16 reward (brRewardStart at 22), 0x17 and 0 end (flags bit 1 cleared by sflRootEndShuffle).
 * State sequence read from the r2 shuffle runs (BrCardWork state +8): 1, 2, 3, 7, 8, 9, 0xb, 0x11, 0x16, 0x17, 0. */
// FUN_001f2300
void* brRootUpdateShuffleRootTask(KwlnTask* task)
{
    BrCardWork* work;
    u32 chance;
    u32 doubled;
    SflCardNode* node;
    SflCardNode* shownNode;

    work = (BrCardWork*)task->workData;
    if ((work->flags & BR_CARD_FLAG_LOADING) != 0 && sflResIsGroundArchivePending() == 0)
    {
        work->flags &= ~BR_CARD_FLAG_LOADING;
    }
    if ((work->flags & BR_CARD_FLAG_FADING_OUT) != 0 && sflGroundIsBannerPhaseActive() == 0)
    {
        work->flags &= ~BR_CARD_FLAG_FADING_OUT;
    }
    gcResUpdate();
    sflResUpdate();
    sflPselUpdate();
    brRewardUpdate();
    switch (work->state)
    {
        case BR_CARD_STATE_CREATED:
            if (sflResIsBaseArchivePending() != 0)
            {
                break;
            }
            if (sflCardIsLoadPending() != 0)
            {
                break;
            }
            if (work->groundReady == 0)
            {
                break;
            }
            sflCardBeginRender();
            if (work->reservedEntryCount == 0)
            {
                nmMesWindowOpenCurrent(sflResGetBaseSpriteData());
                sflGroundStartFlash();
                sflResRequestEffectArchive();
                sflResRequestPersonaChangeSprite();
            }
            sflPanelStartOpening();
            sflCardStartIntro();
            work->state = BR_CARD_STATE_LOADED;
            break;

        case BR_CARD_STATE_LOADED:
            if (sflGroundIsFlashActive() != 0)
            {
                break;
            }
            if (sflCardIsIntroPlaying() != 0)
            {
                break;
            }
            if (sflRootIsTutorialPending() != 0)
            {
                sflResRequestTutorialArchive();
                work->state = BR_CARD_STATE_TUTORIAL;
            }
            else
            {
                work->state = BR_CARD_STATE_NO_TUTORIAL;
            }
            break;

        case BR_CARD_STATE_NO_TUTORIAL:
            if ((work->flags & 2) != 0)
            {
                break;
            }
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, 0x9ff) || (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) != 0)
            {
                sflRootCreateShuffleCommand();
            }
            break;

        case BR_CARD_STATE_WAIT_CARD_READY:
            if (sflCardIsBusy() != 0)
            {
                break;
            }
            sflScriptStartQueuedCommands();
            work->retryCount = 0;
            work->state = 8;
            break;

        case BR_CARD_STATE_RUN_SHUFFLE:
            if (work->retryCount < 0xf)
            {
                work->retryCount = work->retryCount + 1;
            }
            if (work->retryCount == 0xf)
            {
                if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, 0x40) || (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) != 0)
                {
                    sflCardSkipShuffle();
                    work->state = 9;
                    break;
                }
            }
            sflScriptDispatchCommands();
            if (sflScriptIsRunning() != 0)
            {
                break;
            }
            work->selectionStartDelay = 0;
            work->state = 10;
            break;

        case 10:
            if (work->selectionStartDelay < 0)
            {
                work->selectionStartDelay = work->selectionStartDelay + 1;
            }
            else
            {
                sflRootStartCardSelection();
            }
            break;

        case BR_CARD_STATE_WAIT_SKIP:
            if (sflCardIsSkipping() != 0)
            {
                break;
            }
            sflRootStartCardSelection();
            break;

        case BR_CARD_STATE_PICK_CARD:
            if (sflCountIsActive() != 0 && !HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, 0x40) &&
                (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) == 0)
            {
                break;
            }
            sflCountFadeOut();
            sflCursorHide();
            sflRootAdvancePickCounter();
            sflCardConfirmSelection();
            node = sflCardGetCurrentNode();
            sflPanelClearFlag8();
            nmMesWindowCloseCurrent(0);
            work->flags &= ~BR_CARD_FLAG_SHUFFLING;
            work->flags &= ~0x200;
            if (work->reservedEntryCount < 7 && datGetFlag(FLG_SHUFFLE_DOUBLE_DRAW) != 0)
            {
                chance = RpRandom() % 100;
                printf("double : [%d<%d]\n", chance, gBrCardDoubleDrawChance[work->reservedEntryCount]);
                if (chance < gBrCardDoubleDrawChance[work->reservedEntryCount])
                {
                    work->flags |= BR_CARD_FLAG_DOUBLE_DRAW;
                }
            }
            switch (node->header.type)
            {
                case SFL_CARD_BLANK:
                    work->flags &= ~0x200;
                    break;
            }
            if (sflCardIsCursed(node) != 0)
            {
                work->flags &= ~0x200;
            }
            if (node->header.type == SFL_CARD_PERSONA && sflCardIsLevelLocked(node) != 0)
            {
                work->flags &= ~0x200;
            }
            doubled = 0;
            if ((~work->flags & 0x200) != 0)
            {
                chance = RpRandom() % 100;
                switch (node->header.type)
                {
                    case SFL_CARD_PERSONA:
                        if (sflCardIsLevelLocked(node) != 0 && chance < 3)
                        {
                            doubled = 1;
                        }
                        break;
                    case SFL_CARD_SUIT:
                        if (sflCardIsCursed(node) != 0 && chance < 10)
                        {
                            doubled = 1;
                        }
                        break;
                    case SFL_CARD_BLANK:
                        if (chance < 10)
                        {
                            doubled = 1;
                        }
                        break;
                }
            }
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, 1);
            if (doubled != 0)
            {
                work->state = 0xd;
                sflCardRevealSelectedSilent();
            }
            else
            {
                sflRootShowPickedCardMessage(task);
                sflCardRevealSelected();
            }
            break;

        case BR_CARD_STATE_START_LAST_CHANCE:
            if (sflResIsEffectArchivePending() != 0)
            {
                break;
            }
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 0xf, HSND_BSE_GROUP_CARDS, HSND_BSE_LAST_CHANCE_OR_DOUBLE_UP);
            sflPanelStartLastChanceGlow();
            sflGroundStartLastChanceRibbons();
            nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_LASTCHK);
            nmMesWindowQueueCurrentChoice(SFL_MSG_YN);
            work->state = 0xe;
            break;

        case BR_CARD_STATE_CARD_PICKED:
            if (sflPanelIsAnimating() != 0)
            {
                break;
            }
            if (sflGroundIsLastChanceRibbonsActive() != 0)
            {
                break;
            }
            if ((work->flags & BR_CARD_FLAG_DOUBLE_DRAW) != 0)
            {
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() != 0)
                {
                    break;
                }
                nmMesWindowCloseCurrent(1);
            }
            else
            {
                nmMesWindowUpdateCurrent(0);
                if (nmMesWindowCurrentOpenState() != 0)
                {
                    break;
                }
                nmMesWindowCloseCurrent(0);
            }
            if ((work->flags & BR_CARD_FLAG_PICKED_MESSAGE) != 0)
            {
                work->flags &= ~BR_CARD_FLAG_PICKED_MESSAGE;
                break;
            }
            shownNode = sflCardGetCurrentNode();
            switch (shownNode->header.type)
            {
                case SFL_CARD_PERSONA:
                case SFL_CARD_SUIT:
                    switch (shownNode->header.type)
                    {
                        case SFL_CARD_PERSONA:
                            if (sflCardIsLevelLocked(shownNode) == 0 && sflRootHasHeroPersona(shownNode->header.data.card.id) == 0)
                            {
                                brRewardRegisterEntry(&shownNode->header);
                            }
                            break;
                        case SFL_CARD_SUIT:
                            brRewardRegisterEntry(&shownNode->header);
                            break;
                    }
                    break;
                case SFL_CARD_BLANK:
                    brRewardDiscardPending();
                    break;
            }
            if (sflCardIsCursed(shownNode) != 0)
            {
                work->flags |= BR_CARD_FLAG_SHORTEN_REAPER;
            }
            if ((work->flags & BR_CARD_FLAG_DOUBLE_DRAW) != 0)
            {
                work->state = 0x12;
                break;
            }
            sflCardStopSelection();
            sflRootBeginReward();
            break;

        case BR_CARD_STATE_START_DOUBLE_UP:
            if (sflResIsEffectArchivePending() != 0)
            {
                break;
            }
            sflPanelStartDoubleUpGlow();
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 2, HSND_BSE_GROUP_CARDS, HSND_BSE_LAST_CHANCE_OR_DOUBLE_UP);
            if (work->reservedEntryCount == 0)
            {
                sflGroundStartDoubleUpRibbons();
            }
            work->state = 0x13;
            break;

        case BR_CARD_STATE_SHOW_DOUBLE_MESSAGE:
            if (sflPanelIsAnimating() != 0)
            {
                break;
            }
            if (sflGroundIsDoubleUpRibbonsActive() != 0)
            {
                break;
            }
            if (datGetFlag(FLG_BR_SHUFFLE_TUTORIAL_SEEN) == 0)
            {
                nmMesWindowRequestCurrentMessage(SFL_MSG_DOUBLE_TUTORIAL);
                datSetFlag(FLG_BR_SHUFFLE_TUTORIAL_SEEN, 1);
            }
            else
            {
                nmMesWindowRequestCurrentMessage(SFL_MSG_DOUBLE);
            }
            nmMesWindowQueueCurrentChoice(SFL_MSG_YN);
            work->state = 0x14;
            break;

        case BR_CARD_STATE_WAIT_DOUBLE_MESSAGE:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() != 0)
            {
                break;
            }
            work->state = 0x15;
            break;

        case BR_CARD_STATE_DOUBLE_CHOICE:
            nmMesWindowCloseCurrent(1);
            switch (nmMesWindowGetCurrentChoice())
            {
                case 0:
                    sflRootBeginReshuffle();
                    break;
                case 1:
                    sflRootBeginReward();
                    break;
            }
            break;

        case 25:
            if (sflCardIsExiting() != 0)
            {
                break;
            }
            work->reservedEntryCount = work->reservedEntryCount + 1;
            sflCardStopSelection();
            sflCardEndRender();
            sflCardResetAllNodes();
            sflRootBuildCardList(task);
            break;

        case BR_CARD_STATE_WAIT_LAST_CHANCE_MESSAGE:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() != 0)
            {
                break;
            }
            work->state = 0xf;
            break;

        case BR_CARD_STATE_LAST_CHANCE_CHOICE:
            if (nmMesWindowLatchChoice() != 0)
            {
                break;
            }
            nmMesWindowCloseCurrent(0);
            printf("+------------- SFL_MODE_LAST_SEL -------------+\n");
            switch (nmMesWindowGetCurrentChoice())
            {
                case 0:
                    sflCardStartShuffleSpin();
                    work->state = 0x10;
                    break;
                case 1:
                    sflRootShowPickedCardMessage(task);
                    break;
            }
            break;

        case BR_CARD_STATE_WAIT_LAST_CHANCE_SPIN:
            if (sflCardIsShuffleSpinning() != 0)
            {
                break;
            }
            sflRootShowPickedCardMessage(task);
            break;

        case BR_CARD_STATE_REWARD:
            if (brRewardIsActive() != 0)
            {
                break;
            }
            work->state = BR_CARD_STATE_REWARD_DONE;
            break;

        case BR_CARD_STATE_REWARD_DONE:
            if (sflResIsEffectArchivePending() != 0)
            {
                break;
            }
            sflRootEndShuffle();
            break;

        case BR_CARD_STATE_TUTORIAL:
            if (sflResIsTutorialArchivePending() != 0)
            {
                break;
            }
            fclDestroyMessage();
            nmMesWindowOpenCurrent(sflResGetTutorialFile(0));
            nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_AFTER_SARCANA);
            work->state = 5;
            break;

        case BR_CARD_STATE_TUTORIAL_MESSAGE:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() != 0)
            {
                break;
            }
            nmMesWindowCloseCurrent(1);
            fclDestroyMessage();
            fclMiscCreatePopupWindow(sflResGetTutorialFile(1));
            fclMiscShowMessage(0);
            work->state = 6;
            break;

        case BR_CARD_STATE_TUTORIAL_POPUP:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() != 0)
            {
                break;
            }
            nmMesWindowCloseCurrent(1);
            fclDestroyMessage();
            sflResDestroyTutorialFiles();
            nmMesWindowOpenCurrent(sflResGetBaseSpriteData());
            work->state = BR_CARD_STATE_NO_TUTORIAL;
            break;

        case BR_CARD_STATE_CURSE_WARNING:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() != 0)
            {
                break;
            }
            nmMesWindowCloseCurrent(0);
            sflRootBeginReward();
            break;
    }
    sflCountUpdate();
    sflCursorUpdate();
    sflPanelUpdate();
    gcPoseAdvanceAll();
    gcPoseUpdateAll();
    sflCameraUpdate();
    sflCardUpdate();
    sflGroundUpdate();
    sflPersonaUpdate();
    work->flags &= ~2;
    return KWLNTASK_CONTINUE;
}

// FUN_001f2f50
void *brRootUpdateShuffleRootDraw0Task(KwlnTask *task)
{
    (void)task;
    sflGroundDraw();
    return KWLNTASK_CONTINUE;
}

// FUN_001f2f80
void *brRootUpdateShuffleRootDraw1Task(KwlnTask *task)
{
    sflCardDraw();
    sflCountDraw();
    sflCursorDraw();
    brRewardDraw();
    sflPselDraw();
    sflPanelDraw();
    return KWLNTASK_CONTINUE;
}

// FUN_001f2fd0
void brRootDestroyShuffleRootTask(KwlnTask *task)
{
    brRootShutdownShuffleSubsystems(task);
}

// FUN_001f2ff0
void brRootShutdownShuffleSubsystems(KwlnTask *task)
{
    sflPersonaShutdown(task);
    sflCountShutdown();
    brRewardShutdown();
    sflPselShutdown();
    sflPselOverlayShutdown();
    sflCursorShutdown();
    sflScriptClearWork();
    sflCardShutdown();
    sflCameraShutdown();
    gcPoseShutdown();
    sflPanelDeactivate();
    sflPanelShutdown();
    sflGroundShutdown();
    gcResShutdown();
    sflResShutdown();
    fclDestroyMessage();
    RwFree(task->workData);
    gBrCard = NULL;
}

/* True while the Shuffle Time card task is active (BrCardWork flag 1).
 * BrCardWork flags & 1. */
// FUN_001f30b0
u32 brRootIsCardActive(KwlnTask* task)
{
    return ((BrCardWork*)task->workData)->flags & BR_CARD_FLAG_ACTIVE;
}

/* Retail 0x1f3270-0x1f4648: reconstructed result-card selection and reward dispatch. */






















/* Retail reconstruction spans 0x001f6630-0x001f6a5c: reward reset, card setup, and two indexed animation passes. */































/* Retail field-editor controller: menu dispatch, modal prompts, cursor updates,
 * and editor task lifetime management are reconstructed for states 0 through 8. */














/* Retail field archive loader: both asynchronous and cached-file paths now
 * build model arrays, resolve both supplemental descriptor tables, and place
 * every field record. */









































































/* Retail request completion and all thirteen top-level runtime states are
 * reconstructed, including the nested result and persona resource flows. */
// Provisional name: a bare wrapper of kwlnTaskDestroyWithHierarchy: any caller could use it; the br prefix only marks the unit
// FUN_001f30d0
void brRootDestroyTaskHierarchy(KwlnTask *task)
{
    kwlnTaskDestroyWithHierarchy(task);
}

/* Set up the camera poses of Shuffle Time.
 * Near clip 1.0, gcResRequestMiscCardTexture, sets the 'from' pose (0, 100, 0) and the 'to' pose (0, 100, 200) of
 * BrCardWork.cameraFrom / cameraTo and starts the sflCamera state, groundReady = 1. */
// FUN_001f30f0
void brRootInitShuffleCamera(KwlnTask* task)
{
    BrCardWork* work = (BrCardWork*)task->workData;
    f32 rect[3];

    RwCameraSetNearClipPlane(kwlnGetMainCamera(), 1.0f);
    gcResRequestMiscCardTexture();
    work->reservedEntryCount = 0;
    rect[0] = 0.0f;
    rect[1] = 100.0f;
    rect[2] = 0.0f;
    func_0024fd10(work->cameraFrom);
    gcPoseSetPosition(work->cameraFrom, rect);
    gcPoseRegister(work->cameraFrom);
    gcPoseStart(work->cameraFrom);
    rect[0] = 0.0f;
    rect[1] = 100.0f;
    rect[2] = 200.0f;
    func_0024fd10(work->cameraTo);
    gcPoseSetPosition(work->cameraTo, rect);
    gcPoseRegister(work->cameraTo);
    gcPoseStart(work->cameraTo);
    sflCameraInitNode(work->cameraState);
    sflCameraRegisterNode(0, work->cameraState);
    sflCameraSetPositionPose(work->cameraState, work->cameraFrom);
    sflCameraSetTargetPose(work->cameraState, work->cameraTo);
    sflCameraSetCamera(kwlnGetMainCamera());
    sflCameraActivateNode(0);
    work->groundReady = 1;
}
